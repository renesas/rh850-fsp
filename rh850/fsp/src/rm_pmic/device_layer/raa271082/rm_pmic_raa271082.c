/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_pmic.h"                   /* PRQA S 0380 # Required R-1.1-C99 */
#include "rm_pmic_raa271082.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "PMIC" in ASCII, used to determine if channel is open. */
#define PMIC_RAA271082_OPEN                            (0x504D4943U)

/* ---- Pin level / port helpers ---- */
#define PMIC_RAA271082_STANDBY_PIN_LEVEL_HIGH          (0x1000U)
#define PMIC_RAA271082_STANDBY_PIN_LEVEL_LOW           (0x0010U)
#define PMIC_RAA271082_RESET_PIN_LEVEL_HIGH            (0x1000U)
#define PMIC_RAA271082_RESET_PIN_LEVEL_LOW             (0x0000U)
#define PMIC_RAA271082_PORT                            (0xFFFFFF00U)
#define PMIC_RAA271082_PIN_HIGH_LEVEL                  (1U)
#define PMIC_RAA271082_PIN_LOW_LEVEL                   (0U)

/* ---- Numeric constants ---- */
#define PMIC_RAA271082_ZERO                            (0U)
#define PMIC_RAA271082_ONE                             (1U)
#define PMIC_RAA271082_TWO                             (2U)
#define PMIC_RAA271082_THREE                           (3U)
#define PMIC_RAA271082_FOUR                            (4U)
#define PMIC_RAA271082_FIVE                            (5U)
#define PMIC_RAA271082_SIX                             (6U)
#define PMIC_RAA271082_EIGHT                           (8U)
#define PMIC_RAA271082_RESET_VALUE                     (0x00U)
#define PMIC_RAA271082_BYTE_MASK                       (0xFFU)

/* ---- Wait time constants (in ms) ---- */
#define PMIC_RAA271082_WAIT_EN_FALL                    (1U)       /* EN pin fall to shutdown threshold (~300us, rounded up) */
#define PMIC_RAA271082_WAIT_EN_ON                      (1U)       /* Init + BIST completion delay (~1ms) */
#define PMIC_RAA271082_WAIT_4BUCK_STARTUP              (32U * 4U) /* 4 bucks max start-up delay (~128ms) */
#define PMIC_RAA271082_WAIT_VOUT1_SOFTSTART            (7U)       /* VOUT1 soft-start (~6.19ms max) */
#define PMIC_RAA271082_WAIT_TIME_IGNORE_EN             (200U)     /* 200ms restart lockout */
#define PMIC_RAA271082_WAIT_FULL_SHUTDOWN_BUCKS        (200U)     /* Full shutdown wait for 3 bucks */
#define PMIC_RAA271082_WAIT_CRC_RECAL_MS               (10U)      /* CRC recalculation wait */
#define PMIC_RAA271082_MS_TO_US                        (1000U)    /* Millisecond-to-microsecond conversion */

/* ---- Protocol address range ---- */
#define PMIC_RAA271082_PROTOCOL_ADDR_MAX               (0xFEU)    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271082_PROTOCOL_ADDR_MIN               (0x60U)    /* PRQA S 1534 # Advisory R-2.5 */

/* ---- Driver-internal limits ---- */
#define PMIC_RAA271082_NUM_GPIO_FAULT_EN_REGS          (3U)       /* FLT_GPIO_EN1..3 */
#define PMIC_RAA271082_NUM_RAILS                       (4U)       /* LDO1..LDO4 */
#define PMIC_RAA271082_CRC_RECAL_MAX_RETRIES           (5U)       /* Bounded retry for STANDBY_DISABLE */
#define PMIC_RAA271082_TX_BUF_SIZE                     (2U)       /* [reg, value] */

/* ---- I2C transfer lengths ---- */
#define PMIC_RAA271082_I2C_WRITE_LEN                   (2U)       /* reg(1) + data(1) */    /* PRQA S 2053 # Advisory R-4.4 */
#define PMIC_RAA271082_I2C_REG_ADDR_LEN                (1U)
#define PMIC_RAA271082_I2C_READ_DATA_LEN               (1U)

/* ---- Bit-mask helpers ---- */
#define PMIC_RAA271082_MASK_BIT0                       (0x01U)
#define PMIC_RAA271082_LIST_MASK_1_ID                  (0x01U)
#define PMIC_RAA271082_LIST_MASK_2_IDS                 (0x03U)
#define PMIC_RAA271082_LIST_MASK_3_IDS                 (0x07U)

/* ---- WDT-related ---- */
#define PMIC_RAA271082_WDT_TICK_MAX                    (16U)                                    /* 4-bit tick counter range */    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271082_FLT_STATUS_4_CRC_RECHECK_BIT    (RAA271082_FLT_STATUS_4_CRC_RECHECK_Msk) /* 0x10 */
#define PMIC_RAA271082_FLT_STATUS_4_CRC_BIT_SHIFT      (4U)

/* ---- Voltage output default codes (when register reads 0) ---- ref [4] */
#define PMIC_RAA271082_VOUT1_DEFAULT_CODE              (0x0EU)                                  /* 3.60V default */
#define PMIC_RAA271082_VOUT2_DEFAULT_CODE              (0x13U)                                  /* 1.80V default */
#define PMIC_RAA271082_VOUT3_DEFAULT_CODE              (0x07U)                                  /* 1.20V default */
#define PMIC_RAA271082_VOUT4_DEFAULT_CODE              (0x0AU)                                  /* 3.30V default */

#define PMIC_RAA271082_LDO_OV_ID_OFFSET                (4U)

/* Number of GPIO modes defined in pmic_raa271082_gpio_mode_t. */
#define PMIC_RAA271082_GPIO_MODE_COUNT                 (6U)    /* PRQA S 1534 # Advisory R-2.5 */

#define PMIC_RAA271082_PULLDOWN_VALID_MASK             (0x3FU) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271082_WAIT_TIMEOUT_MARGIN_MS          (2U)
#define PMIC_RAA271082_WAIT_POLL_US                    (1U)

/* Each rail uses 2 bits in pmic_output_pull_down_cfg_t */
#define PMIC_RAA271082_PULLDOWN_FIELD_MASK             (0x03U)
#define PMIC_RAA271082_PULLDOWN_VOUT3_SHIFT            (2U)
#define PMIC_RAA271082_PULLDOWN_VOUT4_SHIFT            (4U)
#define PMIC_RAA271082_INIT_REG_INFO \
    {                                \
        .reg   = 0U,                 \
        .mask  = 0U,                 \
        .value = 0U,                 \
    }
#define PMIC_RAA271082_INIT_LIST_ID \
    {                               \
        .p_list_id = NULL,          \
        .mask      = 0U,            \
    }

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* PRQA S 1710 ++ # Advisory R-4.5 */
static fsp_err_t rm_pmic_raa271082_write(pmic_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const value);
static fsp_err_t rm_pmic_raa271082_read(pmic_ctrl_t * const p_api_ctrl, uint8_t const reg, uint8_t * const p_value);
static fsp_err_t rm_pmic_raa271082_crc_recal(pmic_ctrl_t * const p_api_ctrl);

static fsp_err_t rm_pmic_raa271082_config_gpio(pmic_ctrl_t * const p_api_ctrl, const pmic_raa271082_gpio_mode_t level);

static void      rm_pmic_raa271082_pincfg(bsp_io_port_pin_t pin, uint32_t cfg);
static fsp_err_t rm_pmic_raa271082_wait(pmic_ctrl_t * const p_api_ctrl, volatile uint8_t delay_ms);
static fsp_err_t rm_pmic_raa271082_state(pmic_device_ctrl_t * const     p_api_ctrl,
                                         pmic_state_cfg_t const * const p_config);
static fsp_err_t rm_pmic_raa271082_sequence_opt_set(pmic_raa271082_instance_ctrl_t * p_ctrl,
                                                    pmic_raa271082_power_seq_t       power_seq,
                                                    pmic_raa271082_delay_t           ton_delay,
                                                    pmic_raa271082_delay_t           toff_delay);
static void rm_pmic_raa271082_open_cleanup(pmic_raa271082_instance_ctrl_t * const  p_ctrl,
                                           pmic_transport_instance_t const * const p_transfer,
                                           timer_instance_t const * const          p_timer,
                                           bool const                              transport_open,
                                           bool const                              timer_open);
static fsp_err_t rm_pmic_raa271082_clearall_fault(pmic_device_ctrl_t * const p_api_ctrl);
static void      rm_pmic_raa271082_timer_callback(timer_callback_args_t * p_args);
static bool      rm_pmic_raa271082_pull_down(uint32_t value);

/* PRQA S 1710 -- */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* PMIC interface */
pmic_device_api_t const g_pmic_device_on_raa271082 =            /* PRQA S 1502 # Published middleware */
{
    .open               = RM_PMIC_RAA271082_Open,               /* PRQA S 3635 # Advisory R-13.4 */
    .close              = RM_PMIC_RAA271082_Close,              /* PRQA S 3635 # Advisory R-13.4 */
    .write              = RM_PMIC_RAA271082_Write,              /* PRQA S 3635 # Advisory R-13.4 */
    .read               = RM_PMIC_RAA271082_Read,               /* PRQA S 3635 # Advisory R-13.4 */
    .outputVoltageSet   = RM_PMIC_RAA271082_OutputVoltageSet,   /* PRQA S 3635 # Advisory R-13.4 */
    .outputVoltageGet   = RM_PMIC_RAA271082_OutputVoltageGet,   /* PRQA S 3635 # Advisory R-13.4 */
    .faultStatusGet     = RM_PMIC_RAA271082_FaultStatusGet,     /* PRQA S 3635 # Advisory R-13.4 */
    .faultClear         = RM_PMIC_RAA271082_ClearFaultsStatus,  /* PRQA S 3635 # Advisory R-13.4 */
    .wdtConfigure       = RM_PMIC_RAA271082_ConfigureWDT,       /* PRQA S 3635 # Advisory R-13.4 */
    .wdtRefresh         = RM_PMIC_RAA271082_TriggerWWDT,        /* PRQA S 3635 # Advisory R-13.4 */
    .spreadSpectrumSet  = RM_PMIC_RAA271082_SpreadSpectrumSet,  /* PRQA S 3635 # Advisory R-13.4 */
    .outputPullDownSet  = RM_PMIC_RAA271082_OutputPullDownSet,  /* PRQA S 3635 # Advisory R-13.4 */
    .stateSet           = RM_PMIC_RAA271082_StateSet,           /* PRQA S 3635 # Advisory R-13.4 */
    .pinCfgSet          = RM_PMIC_RAA271082_PinConfig,          /* PRQA S 3635 # Advisory R-13.4 */
    .thresholdSet       = RM_PMIC_RAA271082_ThresholdSet,       /* PRQA S 3635 # Advisory R-13.4 */
    .pinStatusGet       = RM_PMIC_RAA271082_PinStatusGet,       /* PRQA S 3635 # Advisory R-13.4 */
    .amuxGet            = RM_PMIC_RAA271082_AMUXGet,            /* PRQA S 3635 # Advisory R-13.4 */
    .powerGoodStatusGet = RM_PMIC_RAA271082_PowerGoodStatusGet, /* PRQA S 3635 # Advisory R-13.4 */
    .stateGet           = RM_PMIC_RAA271082_StateGet,           /* PRQA S 3635 # Advisory R-13.4 */
};

/***********************************************************************************************************************
 * Const data
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # Required R-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_RAA271082
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the RAA271082 device driver. Implements @ref pmic_api_t::open.
 *
 * Opens the configured PMIC transport and timer instances, installs the RAA271082 timer callback, writes the
 * configured GPIO fault enable registers, and verifies each GPIO fault enable write by readback.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_cfg        Pointer to PMIC configuration structure.
 *
 * @retval FSP_SUCCESS           PMIC transport, timer, and GPIO fault enable configuration completed successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer or invalid configuration.
 * @retval FSP_ERR_ALREADY_OPEN  PMIC device instance is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT Generated GPIO fault configuration is invalid.
 * @retval FSP_ERR_IN_USE        GPIO fault enable readback verification failed.
 * @return                       Lower-layer transport, timer, register-map, read, or write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_Open (pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg) /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                    /* PRQA S 0316 # Advisory R-11.5 */

    /* Parameter checking */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg);                                                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg->p_extend != NULL);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(((pmic_raa271082_extend_t const *) p_cfg->p_extend)->p_transport_instance != NULL);              /* PRQA S 3432, 0316 # Advisory R-11.5 */
    FSP_ASSERT(((pmic_raa271082_extend_t const *) p_cfg->p_extend)->p_timer_instance != NULL);                  /* PRQA S 3432, 0316 # Advisory R-11.5 */
#endif
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);                                /* PRQA S 3432 # Advisory R-20.7 */

    pmic_raa271082_extend_t const   * p_extend         = (pmic_raa271082_extend_t const *) p_cfg->p_extend;     /* PRQA S 0316 # Advisory R-11.5 */
    pmic_transport_instance_t const * p_transfer       = p_extend->p_transport_instance;
    timer_instance_t const          * p_timer          = p_extend->p_timer_instance;
    fsp_err_t                 err                      = FSP_SUCCESS;
    uint8_t                   data[PMIC_RAA271082_TWO] = {PMIC_RAA271082_RESET_VALUE, PMIC_RAA271082_RESET_VALUE};
    pmic_raa271082_id_field_t reg_info                 = PMIC_RAA271082_INIT_REG_INFO;
    uint8_t                   check_data               = PMIC_RAA271082_RESET_VALUE;
    bool transport_open = false;
    bool timer_open     = false;

    /* initialize transfer device */
    err = p_transfer->p_api->open(p_transfer->p_ctrl, p_transfer->p_cfg);
    if (FSP_SUCCESS != err)
    {
        rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

        return err;
    }

    transport_open = true;

    /* initialize timer */
    err = p_timer->p_api->open(p_timer->p_ctrl, p_timer->p_cfg);
    if (FSP_SUCCESS != err)
    {
        rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

        return err;
    }

    timer_open = true;

    err = p_timer->p_api->callbackSet(p_timer->p_ctrl, rm_pmic_raa271082_timer_callback, p_ctrl, NULL); /* PRQA S 3635 # Advisory R-13.4 */
    if (FSP_SUCCESS != err)
    {
        rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

        return err;
    }

    /* Register access helpers use p_cfg to reach the configured transport. */
    p_ctrl->p_cfg = p_cfg;

    for (uint8_t i = PMIC_RAA271082_ZERO; i < PMIC_RAA271082_NUM_GPIO_FAULT_EN_REGS; i++) /* PRQA S 1710 # Advisory R-4.5 */
    {
        /* Get PMIC_REG_FLT_GPIO_EN1 register */
        err = rm_pmic_find_only_reg((pmic_group_id_t) (PMIC_GROUP_ID_GPIO_MODE_FAULT), i, &reg_info);
        if (FSP_SUCCESS != err)
        {
            rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

            return err;
        }

        /* Write GPIO fault enable configuration to PMIC_REG_FLT_GPIO_ENx */
        data[PMIC_RAA271082_ZERO] = (uint8_t) reg_info.reg;
        data[PMIC_RAA271082_ONE]  = (uint8_t) ((p_extend->gpio_fault_en >> (i * PMIC_RAA271082_EIGHT)) &
                                               (PMIC_RAA271082_BYTE_MASK));
        err = rm_pmic_raa271082_write(p_ctrl, data[PMIC_RAA271082_ZERO], data[PMIC_RAA271082_ONE]);
        if (FSP_SUCCESS != err)
        {
            rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

            return err;
        }

        /* Read the value to verify if the read operation was successful.*/
        err = rm_pmic_raa271082_read(p_ctrl, data[PMIC_RAA271082_ZERO], &check_data);
        if (FSP_SUCCESS != err)
        {
            rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

            return err;
        }

        if (data[PMIC_RAA271082_ONE] != check_data)
        {
            rm_pmic_raa271082_open_cleanup(p_ctrl, p_transfer, p_timer, transport_open, timer_open);

            return FSP_ERR_IN_USE;
        }
    }

    p_ctrl->open = PMIC_RAA271082_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Closes the RAA271082 device driver. Implements @ref pmic_api_t::close.
 *
 * Closes the configured PMIC transport and timer instances. If standby was enabled by a state transition, the standby
 * pin is driven low and checked before the driver is marked closed.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 *
 * @retval FSP_SUCCESS           PMIC successfully closed.
 * @retval FSP_ERR_ASSERTION     Null pointer or invalid control block.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_IN_USE        Standby pin level check failed.
 * @return                       Lower-layer transport or timer close error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_Close (pmic_device_ctrl_t * const p_api_ctrl)                                     /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);                                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg != NULL);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg->p_extend != NULL);                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(((pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend)->p_transport_instance != NULL);    /* PRQA S 3432, 0316 # Advisory R-11.5 */
    FSP_ASSERT(((pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend)->p_timer_instance != NULL);        /* PRQA S 3432, 0316 # Advisory R-11.5 */
#endif

    pmic_raa271082_extend_t const   * p_extend   = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_transport_instance_t const * p_transfer = p_extend->p_transport_instance;
    timer_instance_t const          * p_timer    = p_extend->p_timer_instance;
    fsp_err_t err = FSP_SUCCESS;

    /* Drive the standby pin low before releasing lower-layer resources so a failure leaves the instance open. */
    if (p_ctrl->standby_en == true)    /* PRQA S 1881 # Advisory R-10.6 */
    {
        rm_pmic_raa271082_pincfg(p_ctrl->standby_pin, PMIC_RAA271082_STANDBY_PIN_LEVEL_LOW);
        uint32_t level = R_BSP_PinRead(p_ctrl->standby_pin);

        FSP_ERROR_RETURN(level == PMIC_RAA271082_PIN_LOW_LEVEL, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

        p_ctrl->standby_en = false;                                              /* PRQA S 4420 # Advisory R-10.6 */
    }

    /* Close the transfer API */
    err = p_transfer->p_api->close(p_transfer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Close the timer API */
    err = p_timer->p_api->close(p_timer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* The device is now considered closed */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write one byte to an RAA271082 register.
 *
 * This function writes one device register through the configured PMIC transport and active protocol settings.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA271082 control block.
 * @param[in]  reg                     Register address to write.
 * @param[in]  data                    Register value to write.
 *
 * @retval FSP_SUCCESS                 Register was written successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Register address is outside the RAA271082 protocol address range.
 * @return                            Other transport-specific FSP error code.
 *
 * @warning This API provides raw register access. The caller must not write reserved bits unless the selected
 *          register definition explicitly allows it.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_Write (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data) /* PRQA S 1505, 1710 # Published middleware, Advisory R-4.5 */
{
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                               /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                      /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(reg <= PMIC_RAA271082_PROTOCOL_ADDR_MAX, FSP_ERR_INVALID_ARGUMENT);                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(reg >= PMIC_RAA271082_PROTOCOL_ADDR_MIN, FSP_ERR_INVALID_ARGUMENT);                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    return rm_pmic_raa271082_write(p_ctrl, reg, data);
}

/*******************************************************************************************************************//**
 * @brief Read one byte from an RAA271082 register.
 *
 * @warning Raw register access. The caller must interpret the register contents.
 *
 * @param[in]   p_api_ctrl             Pointer to the RAA271082 control block.
 * @param[in]   reg                    Register address to read.
 * @param[out]  p_data                 Pointer to store the register value.
 *
 * @retval FSP_SUCCESS                 Register was read successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Register address is outside the RAA271082 protocol address range.
 * @return                            Other transport-specific FSP error code.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_Read (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data) /* PRQA S 1505 # Published middleware */
{
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_data);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(reg <= PMIC_RAA271082_PROTOCOL_ADDR_MAX, FSP_ERR_INVALID_ARGUMENT);                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(reg >= PMIC_RAA271082_PROTOCOL_ADDR_MIN, FSP_ERR_INVALID_ARGUMENT);                             /* PRQA S 3432 # Advisory R-20.7 */
#endif

    return rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg, p_data);
}

/*******************************************************************************************************************//**
 * @brief Set the output voltage of the PMIC.
 *        Implements @ref pmic_device_api_t::outputVoltageSet.
 *
 * @details Writes the voltage level for each specified rail into the
 *          corresponding VOUTx_VOLTAGE_OPT register.
 *
 * @param[in] p_api_ctrl  Pointer to RAA271082 control block.
 * @param[in] p_config    Pointer to output voltage configuration.
 *
 * @retval FSP_SUCCESS              Voltage levels written successfully.
 * @retval FSP_ERR_ASSERTION        p_api_ctrl, p_config, or p_config->p_rails is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Rail index or voltage level is out of range.
 * @return                          Register-map or transport write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_OutputVoltageSet (pmic_device_ctrl_t * const              p_api_ctrl, /* PRQA S 1505 # Published middleware */
                                              pmic_output_voltage_cfg_t const * const p_config)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config->p_rails);                                                                /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t                 err      = FSP_SUCCESS;
    uint8_t                   rail_cur = PMIC_RAA271082_RESET_VALUE;
    uint8_t                   rail     = PMIC_RAA271082_RESET_VALUE;
    uint8_t                   level    = PMIC_RAA271082_RESET_VALUE;
    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id  = PMIC_RAA271082_INIT_LIST_ID;

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE

    /* Maximum valid level index for each rail */
    static const uint8_t max_level[PMIC_RAA271082_FOUR] =
    {
        [PMIC_RAA271082_TARGET_RAIL_1] = (uint8_t) PMIC_RAA271082_RAIL1_V5_05, /* 18 */
        [PMIC_RAA271082_TARGET_RAIL_2] = (uint8_t) PMIC_RAA271082_RAIL2_V3_30, /* 33 */
        [PMIC_RAA271082_TARGET_RAIL_3] = (uint8_t) PMIC_RAA271082_RAIL3_V3_30, /* 33 */
        [PMIC_RAA271082_TARGET_RAIL_4] = (uint8_t) PMIC_RAA271082_RAIL4_V3_40, /* 12 */
    };

    for (rail_cur = PMIC_RAA271082_RESET_VALUE;
         rail_cur < p_config->rail_count;
         rail_cur++)
    {
        /* Check rail index is valid */
        FSP_ERROR_RETURN(p_config->p_rails[rail_cur].rail <= (uint8_t) PMIC_RAA271082_TARGET_RAIL_4,       /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);

        /* Check level does not exceed maximum for this rail */
        FSP_ERROR_RETURN(p_config->p_rails[rail_cur].level <= max_level[p_config->p_rails[rail_cur].rail], /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif
    for (rail_cur = PMIC_RAA271082_RESET_VALUE;
         rail_cur < p_config->rail_count;
         rail_cur++)
    {
        /* Get the rail and level from the configuration entry */
        rail  = p_config->p_rails[rail_cur].rail;
        level = p_config->p_rails[rail_cur].level;

        /* Look up the register field for this rail and level */
        list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
        list_id.p_list_id = &level;

        err = rm_pmic_reg_map_find((pmic_group_id_t) PMIC_GROUP_ID_LDO, rail, &list_id, &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Write the voltage level */
        err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, reg_info.value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get the output voltage configuration of the PMIC.
 * Implements @ref pmic_api_t::outputVoltageGet.
 *
 * Reads each requested rail voltage register and returns the implemented RAA271082 voltage level index. A register value
 * of zero is reported as the device default level for the requested rail.
 *
 * @param[in]  p_api_ctrl   Pointer to PMIC control block.
 * @param[out] p_config     Pointer to store output voltage configuration.
 *
 * @retval FSP_SUCCESS           Voltage retrieved successfully.
 * @retval FSP_ERR_ASSERTION     p_api_ctrl, p_config, or p_config->p_rails is NULL.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Rail configuration is invalid for the requested readback operation.
 * @return                       Register-map or transport read error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_OutputVoltageGet (pmic_device_ctrl_t * const        p_api_ctrl,  /* PRQA S 1505 # Published middleware */
                                              pmic_output_voltage_cfg_t * const p_config)    /* PRQA S 3673 # Advisory R-8.13: non-const due to shared struct definition with call sites. */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config->p_rails);                                                           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   rail_cur = PMIC_RAA271082_RESET_VALUE;
    uint8_t   rail     = PMIC_RAA271082_RESET_VALUE;
    uint8_t   data     = PMIC_RAA271082_RESET_VALUE;

    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;

    static const uint8_t default_vout_code[PMIC_RAA271082_NUM_RAILS] =
    {
        [PMIC_RAA271082_TARGET_RAIL_1] = PMIC_RAA271082_VOUT1_DEFAULT_CODE,
        [PMIC_RAA271082_TARGET_RAIL_2] = PMIC_RAA271082_VOUT2_DEFAULT_CODE,
        [PMIC_RAA271082_TARGET_RAIL_3] = PMIC_RAA271082_VOUT3_DEFAULT_CODE,
        [PMIC_RAA271082_TARGET_RAIL_4] = PMIC_RAA271082_VOUT4_DEFAULT_CODE,
    };
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE

    /* Validate all rail indices before reading */
    for (rail_cur = PMIC_RAA271082_RESET_VALUE;
         rail_cur < p_config->rail_count;
         rail_cur++)
    {
        FSP_ERROR_RETURN(p_config->p_rails[rail_cur].rail <= (uint8_t) PMIC_RAA271082_TARGET_RAIL_4, /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif
    for (rail_cur = PMIC_RAA271082_RESET_VALUE;
         rail_cur < p_config->rail_count;
         rail_cur++)
    {
        rail = p_config->p_rails[rail_cur].rail;

        /* Get the voltage register address for this rail */
        err = rm_pmic_find_only_reg((pmic_group_id_t) PMIC_GROUP_ID_LDO, rail, &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Read the current register value */
        err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        if (PMIC_RAA271082_ZERO == data)
        {
            p_config->p_rails[rail_cur].level = default_vout_code[rail];
        }
        else
        {
            p_config->p_rails[rail_cur].level = (uint8_t) (data - PMIC_RAA271082_ONE);
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set UV/OV warning and severe thresholds for one or more LDO rails.
 *        Implements @ref pmic_device_api_t::thresholdSet.
 *
 * @details Writes the under-voltage (UV) and over-voltage (OV) warning and severe thresholds for each specified rail
 *          into the corresponding VOUTx_THRESH_OPT register via a read-modify-write operation.
 *
 * @param[in] p_api_ctrl  Pointer to RAA271082 control block.
 * @param[in] p_list      Pointer to threshold list configuration.
 *
 * @retval FSP_SUCCESS              All thresholds written successfully.
 * @retval FSP_ERR_ASSERTION        p_api_ctrl, p_list, or p_list->p_thresholds is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Rail index or threshold value is out of range.
 * @return                          Register-map or transport read/write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_ThresholdSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_list) /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_list);                                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_list->p_thresholds);                                                                                   /* PRQA S 3432 # Advisory R-20.7 */

    /* Validate all entries before writing */
    for (uint8_t i = PMIC_RAA271082_RESET_VALUE; i < p_list->rail_count; i++)
    {
        FSP_ERROR_RETURN(p_list->p_thresholds[i].rail <= (uint8_t) PMIC_RAA271082_TARGET_RAIL_4,       /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_list->p_thresholds[i].warn_uv <= (uint8_t) PMIC_RAA271082_THRESH_12PCT,     /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_list->p_thresholds[i].warn_ov <= (uint8_t) PMIC_RAA271082_THRESH_12PCT,     /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_list->p_thresholds[i].sev_uv <= (uint8_t) PMIC_RAA271082_RAIL_THRESH_12PCT, /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_list->p_thresholds[i].sev_ov <= (uint8_t) PMIC_RAA271082_RAIL_THRESH_12PCT, /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif

    fsp_err_t                 err          = FSP_SUCCESS;
    uint8_t                   rail_cur     = PMIC_RAA271082_RESET_VALUE;
    pmic_raa271082_id_field_t reg_info     = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id      = PMIC_RAA271082_INIT_LIST_ID;
    uint8_t                   reg_val      = PMIC_RAA271082_RESET_VALUE;
    uint8_t                   data_list[2] =
    {
        PMIC_RAA271082_RESET_VALUE,
        PMIC_RAA271082_RESET_VALUE,
    };

    for (rail_cur = PMIC_RAA271082_RESET_VALUE; rail_cur < p_list->rail_count; rail_cur++)
    {
        uint8_t rail    = p_list->p_thresholds[rail_cur].rail;
        uint8_t warn_uv = p_list->p_thresholds[rail_cur].warn_uv;
        uint8_t warn_ov = p_list->p_thresholds[rail_cur].warn_ov;

        /* Build the UV and OV field list */
        data_list[PMIC_RAA271082_ZERO] = warn_uv;
        data_list[PMIC_RAA271082_ONE]  = (uint8_t) (warn_ov + PMIC_RAA271082_LDO_OV_ID_OFFSET);

        list_id.mask      = PMIC_RAA271082_LIST_MASK_2_IDS;
        list_id.p_list_id = &data_list[PMIC_RAA271082_ZERO];

        /* Lookup combined (reg, mask, value) for this rail [2] */
        err = rm_pmic_reg_map_find((pmic_group_id_t) PMIC_GROUP_ID_LDO_THRESHOLD, rail, &list_id, &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Update the UV and OV bits with read-modify-write */
        err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &reg_val);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        reg_val &= (uint8_t) (~reg_info.mask);
        reg_val |= (uint8_t) (reg_info.value & reg_info.mask);

        err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, reg_val);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set the PMIC state.
 * Implements @ref pmic_api_t::stateSet.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_config     Pointer to state configuration.
 *
 * @retval FSP_SUCCESS           State set successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Sequence option configuration is invalid.
 * @retval FSP_ERR_TIMEOUT       State transition wait timed out.
 * @retval FSP_ERR_WRITE_FAILED      Failed to write to the device.
 * @retval FSP_ERR_IN_USE            Resource is currently in use.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_StateSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config) /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                                             /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa271082_extend_t const * p_extend = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend;             /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;
    if (p_ctrl->standby_en == (bool) PMIC_RAA271082_STB_EN)                                                           /* PRQA S 1881, 4320 # Advisory R-10.6, Advisory R-10.5 */
    {
        err = rm_pmic_raa271082_sequence_opt_set(p_ctrl,
                                                 p_extend->power_seq_order,
                                                 p_extend->ton_delay,
                                                 p_extend->toff_delay);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return rm_pmic_raa271082_state(p_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * @brief Configure PMIC pins.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_config     Pointer to pin configuration.
 *
 * @retval FSP_SUCCESS           Pin configured successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT GPIO pin configuration is invalid.
 * @retval FSP_ERR_IN_USE        Verification failed or pin in use.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_PinConfig (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_config) /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                                               /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa271082_extend_t const * p_extend  = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend;              /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t                   data_rst_faults = p_extend->reset_rstb_en;
    uint8_t                   data_check      = PMIC_RAA271082_RESET_VALUE;
    pmic_pin_t                pin             = p_config->pin;
    pmic_raa271082_id_field_t reg_info        = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id         = PMIC_RAA271082_INIT_LIST_ID;
    fsp_err_t                 err             = FSP_SUCCESS;
    uint8_t                   data[2]         = {PMIC_RAA271082_ID_RSTB_MOE_FAULT, PMIC_RAA271082_ID_RSTB_MOE_TRIGGER};
    if (PMIC_PIN_RSTB == pin)
    {
        pmic_raa271082_rstb_mode_t config = (pmic_raa271082_rstb_mode_t) p_config->value; /* PRQA S 4342 # Advisory R-10.5 */
        if (PMIC_RAA271082_RSTB_MODE_RST_FAULT == config)
        {
            /* Get RAA271082_REG_FLT_RSTB_EN register */
            err = rm_pmic_find_only_reg((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_PIN), PMIC_RAA271082_ONE, &reg_info);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                       /* PRQA S 3432 # Advisory R-20.7 */

            /* Configure RSTB to handle reset only on fault detection */
            err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data_rst_faults);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                       /* PRQA S 3432 # Advisory R-20.7 */

            err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data_check);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                       /* PRQA S 3432 # Advisory R-20.7 */
            FSP_ERROR_RETURN(data_rst_faults == data_check, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */
        }
        else if (PMIC_RAA271082_RSTB_MODE_RST_TRIGGER == config)
        {
            /* Accessing RSTB low directly triggers an immediate reset */
            list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
            list_id.p_list_id = &data[PMIC_RAA271082_ONE];
            err               =
                rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_PIN), PMIC_RAA271082_TWO, &list_id,
                                     &reg_info);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
            err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, reg_info.value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
        }
        else
        {
            return FSP_ERR_IN_USE;
        }
    }
    else if (PMIC_PIN_GPIO == pin)
    {
        pmic_raa271082_gpio_mode_t config = (pmic_raa271082_gpio_mode_t) p_config->value; /* PRQA S 4342 # Advisory R-10.5 */
        err = rm_pmic_raa271082_config_gpio(p_ctrl, config);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                        /* PRQA S 3432 # Advisory R-20.7 */
    }
    else
    {
        return FSP_ERR_IN_USE;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Pin status readback is not supported by the RAA271082.
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271082 control block (not used).
 * @param[in,out] p_status    Pin status query (not used, not written).
 *
 * @retval FSP_ERR_UNSUPPORTED  Not supported by RAA271082.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_PinStatusGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Published middleware */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Offset correction readback is not supported by the RAA271082.
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271082 control block (not used).
 * @param[in,out] p_amux      Offset query (not used, not written).
 *
 * @retval FSP_ERR_UNSUPPORTED  Not supported by RAA271082.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_AMUXGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux) /* PRQA S 3673, 1505 # Advisory R-8.13, Published middleware */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_amux);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Power-good status readback is not supported by the RAA271082.
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271082 control block (not used).
 * @param[in,out] p_status    Power-good status query (not used, not written).
 *
 * @retval FSP_ERR_UNSUPPORTED  Not supported by RAA271082.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_PowerGoodStatusGet (pmic_device_ctrl_t * const       p_api_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Published middleware */
                                                pmic_power_good_status_t * const p_status)   /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Operational state readback is not supported by the RAA271082.
 *
 * @param[in]  p_api_ctrl  Pointer to the RAA271082 control block (not used).
 * @param[out] p_state     State output (not used, not written).
 *
 * @retval FSP_ERR_UNSUPPORTED  Not supported by RAA271082.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_StateGet (pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state) /* PRQA S 3673, 1505 # Advisory R-8.13, Published middleware */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_state);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Get selected RAA271082 fault status bits.
 *
 * Each fault entry selects a device fault register through its fault ID. The selected register is read and the caller's
 * fault mask is applied before storing the current fault value.
 *
 * @param[in]  p_api_ctrl   Pointer to PMIC control block.
 * @param[out] p_status     Pointer to store fault status.
 *
 * @retval FSP_SUCCESS           Fault status retrieved successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid fault status entry.
 * @return                       Register-map or transport read error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_FaultStatusGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13: non-const due to shared struct definition with call sites., Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_status);                                                                                                /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status->p_fault_info);                                                                          /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t i = PMIC_RAA271082_RESET_VALUE; i < p_status->fault_count; i++)
    {
        FSP_ERROR_RETURN(p_status->p_fault_info[i].fault_status <= (uint16_t) PMIC_RAA271082_FAULT_STATUS_4,             /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif
    fsp_err_t err         = FSP_SUCCESS;
    uint8_t   fault_count = PMIC_RAA271082_RESET_VALUE;
    pmic_fault_status_device_t * fault_status = NULL;
    pmic_raa271082_id_field_t    reg_info     = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t     list_id      = PMIC_RAA271082_INIT_LIST_ID;
    uint8_t status_data = PMIC_RAA271082_RESET_VALUE;

    for (fault_count = PMIC_RAA271082_RESET_VALUE; fault_count < p_status->fault_count; fault_count++)
    {
        status_data  = PMIC_RAA271082_RESET_VALUE;
        fault_status = &p_status->p_fault_info[fault_count];
        pmic_raa271082_id_t fault_reg_id = (pmic_raa271082_id_t) fault_status->fault_status;

        list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
        list_id.p_list_id = &fault_reg_id; /* PRQA S 32171, 3217 # Advisory R-18.6, Required R-18.6 */
        err               = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_FAULT),
                                                 PMIC_RAA271082_ZERO,
                                                 &list_id,
                                                 &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
        err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &status_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        fault_status->fault_current = (uint8_t) (status_data & fault_status->fault_status_mask);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Clear selected RAA271082 fault status bits.
 *
 * Each fault entry selects a device fault register through its fault ID. The implementation writes the inverse of the
 * caller's fault mask to clear the selected bits, then reads the register back into the fault entry.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_status     Pointer to fault status to clear.
 *
 * @retval FSP_SUCCESS           Fault status cleared successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid fault status entry.
 * @return                       Register-map or transport read/write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_ClearFaultsStatus (pmic_device_ctrl_t * const  p_api_ctrl,                       /* PRQA S 1505 # Published middleware */
                                               pmic_fault_status_t * const p_status)                         /* PRQA S 3673 # Advisory R-8.13: non-const due to shared struct definition with call sites. */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_status);                                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status->p_fault_info);                                                              /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t i = PMIC_RAA271082_RESET_VALUE; i < p_status->fault_count; i++)
    {
        FSP_ERROR_RETURN(p_status->p_fault_info[i].fault_status <= (uint16_t) PMIC_RAA271082_FAULT_STATUS_4, /* PRQA S 3432 # Advisory R-20.7 */
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif

    fsp_err_t err         = FSP_SUCCESS;
    uint8_t   fault_count = PMIC_RAA271082_RESET_VALUE;
    pmic_fault_status_device_t * fault_status = NULL;
    pmic_raa271082_id_field_t    reg_info     = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t     list_id      = PMIC_RAA271082_INIT_LIST_ID;
    uint8_t status_data = PMIC_RAA271082_RESET_VALUE;

    for (fault_count = PMIC_RAA271082_RESET_VALUE; fault_count < p_status->fault_count; fault_count++)
    {
        status_data  = PMIC_RAA271082_RESET_VALUE;
        fault_status = &p_status->p_fault_info[fault_count];
        pmic_raa271082_id_t fault_reg_id = (pmic_raa271082_id_t) fault_status->fault_status;

        list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
        list_id.p_list_id = &fault_reg_id; /* PRQA S 3217 # Required R-18.6 */
        err               = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_FAULT),
                                                 PMIC_RAA271082_ZERO,
                                                 &list_id,
                                                 &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        status_data = (uint8_t) (~fault_status->fault_status_mask);
        err         = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, status_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
        err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &status_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        fault_status->fault_current = status_data;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure the RAA271082 window watchdog timer.
 *
 * The watchdog is disabled first. If enabled, the full configuration is applied and verified by readback.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_config     Pointer to WDT configuration.
 *
 * @retval FSP_SUCCESS           WDT configured successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT GPIO kick pin configuration is invalid.
 * @retval FSP_ERR_IN_USE        Invalid timing, kick mode, shutdown mode, or readback verification failed.
 * @return                       Register-map, GPIO configuration, or transport read/write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_ConfigureWDT (pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_config) /* PRQA S 3673, 1505 # Advisory R-8.13: non-const due to shared struct definition with call sites., Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);                                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                       /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg);                                                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg->p_extend);                                                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa271082_extend_t const * p_extend = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend;          /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE

    /* Timing parameters are only applied when the watchdog is enabled, so validate them only in that case. */
    if (true == p_config->enable_wdt)
    {
        FSP_ERROR_RETURN((p_config->slow_count_tick < PMIC_RAA271082_WDT_TICK_MAX), FSP_ERR_IN_USE);                /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN((p_config->fast_count_tick < PMIC_RAA271082_WDT_TICK_MAX), FSP_ERR_IN_USE);                /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN((p_extend->wdt_timing_slow_kick_mode <= PMIC_WDT_TIMING_MODE_1S_TICK), FSP_ERR_IN_USE);    /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN((p_extend->wdt_timing_fast_kick_mode <= PMIC_WDT_TIMING_MODE_100MS_TICK), FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */
    }
#endif
    fsp_err_t                 err      = FSP_SUCCESS;
    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id  = PMIC_RAA271082_INIT_LIST_ID;

    uint8_t data_wdt_cfg[2]          = {PMIC_RAA271082_ID_WDT_CFG_ENABLE, PMIC_RAA271082_RESET_VALUE};
    uint8_t data_wdt_slow_setting[2] = {PMIC_RAA271082_RESET_VALUE, PMIC_RAA271082_RESET_VALUE};
    uint8_t data_wdt_fast_setting[2] = {PMIC_RAA271082_RESET_VALUE, PMIC_RAA271082_RESET_VALUE};
    uint8_t data_check               = PMIC_RAA271082_RESET_VALUE;
    uint8_t wdt_cfg_en_mask          = PMIC_RAA271082_RESET_VALUE;

    /* Disables the WWDT and resets all parameters before configuration.*/
    list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id = &data_wdt_cfg[PMIC_RAA271082_ZERO];
    err               = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_WDT_SERVICE),
                                             PMIC_RAA271082_SUB_GROUP_ID_WDT_CFG, /* PRQA S 4424 # Required R-10.3 */
                                             &list_id,
                                             &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                    /* PRQA S 3432 # Advisory R-20.7 */

    data_wdt_cfg[PMIC_RAA271082_ZERO] = (uint8_t) reg_info.reg;
    wdt_cfg_en_mask = reg_info.mask;

    err = rm_pmic_raa271082_write(p_ctrl, data_wdt_cfg[PMIC_RAA271082_ZERO], PMIC_RAA271082_RESET_VALUE);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    if (true == p_config->enable_wdt)
    {
        /* Select the kick to use for the WWDT. The kick can be supplied through the GPIO pin or using periodic I2C register */
        if (p_extend->wdt_kick_select_mode == (uint8_t) PMIC_RAA271082_WDT_GPIO_FALLING_MODE)
        {
            /* Handle operation in Falling mode */
            data_wdt_cfg[PMIC_RAA271082_ONE] |= (uint8_t) PMIC_RAA271082_WDT_GPIO_FALLING_MODE;

            err = rm_pmic_raa271082_config_gpio(p_ctrl, PMIC_RAA271082_GPIO_MODE_IN_KICK_WWDT_MODE);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
        }
        else if (p_extend->wdt_kick_select_mode == (uint8_t) PMIC_RAA271082_WDT_GPIO_RISING_MODE)
        {
            /* Handle operation in Rising mode */
            data_wdt_cfg[PMIC_RAA271082_ONE] |= (uint8_t) PMIC_RAA271082_WDT_GPIO_RISING_MODE;

            err = rm_pmic_raa271082_config_gpio(p_ctrl, PMIC_RAA271082_GPIO_MODE_IN_KICK_WWDT_MODE);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
        }
        else if (p_extend->wdt_kick_select_mode == (uint8_t) PMIC_RAA271082_WDT_IIC_KICK_MODE)
        {
            /* Handle operation in IIC Kick mode */
            data_wdt_cfg[PMIC_RAA271082_ONE] |= (uint8_t) PMIC_RAA271082_WDT_IIC_KICK_MODE;
        }
        else
        {
            return FSP_ERR_IN_USE;
        }

        err = rm_pmic_raa271082_write(p_ctrl, data_wdt_cfg[PMIC_RAA271082_ZERO], data_wdt_cfg[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Select the WWDT timing parameters */
        /* Too-fast setting */

        /* Handle as a fast fault condition with selection tick mode */
        data_wdt_fast_setting[PMIC_RAA271082_ONE] |=
            (uint8_t) ((uint32_t) p_extend->wdt_timing_fast_kick_mode << PMIC_RAA271082_FOUR);

        /* Bits 3:0 set the tick count. */
        data_wdt_fast_setting[PMIC_RAA271082_ONE] |= p_config->fast_count_tick;

        err = rm_pmic_find_only_reg((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_WDT_SERVICE),
                                    PMIC_RAA271082_SUB_GROUP_ID_WDT_LLW, /* PRQA S 4424 # Required R-10.3 */
                                    &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                       /* PRQA S 3432 # Advisory R-20.7 */
        data_wdt_fast_setting[PMIC_RAA271082_ZERO] = (uint8_t) reg_info.reg;

        err =
            rm_pmic_raa271082_write(p_ctrl, data_wdt_fast_setting[PMIC_RAA271082_ZERO],
                                    data_wdt_fast_setting[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Select the WWDT timing parameters */
        /* Too-low setting */
        err = rm_pmic_find_only_reg((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_WDT_SERVICE),
                                    PMIC_RAA271082_SUB_GROUP_ID_WDT_ULW, /* PRQA S 4424 # Required R-10.3 */
                                    &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                       /* PRQA S 3432 # Advisory R-20.7 */
        data_wdt_slow_setting[PMIC_RAA271082_ZERO] = (uint8_t) reg_info.reg;

        /* Handle as a low fault condition with the selected tick mode */
        data_wdt_slow_setting[PMIC_RAA271082_ONE] |=
            (uint8_t) ((uint32_t) p_extend->wdt_timing_slow_kick_mode << PMIC_RAA271082_FOUR);

        /* Bits 3:0 set the tick count. */
        data_wdt_slow_setting[PMIC_RAA271082_ONE] |= p_config->slow_count_tick;

        err =
            rm_pmic_raa271082_write(p_ctrl, data_wdt_slow_setting[PMIC_RAA271082_ZERO],
                                    data_wdt_slow_setting[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /*  Select which WWDT faults create a shutdown, using register PMIC_WWDT_CFG - 0xA0 Bits 6:4. */
        /* Bit 4 = 1: Enables shutdown on too-fast fault */
        if (p_extend->wdt_fast_fault_shutdown)
        {
            data_wdt_cfg[PMIC_RAA271082_ONE] |= (uint8_t) (PMIC_RAA271082_ONE << PMIC_RAA271082_FOUR);
        }

        /* Bit 5 = 1: Enables shutdown on too-slow fault. */
        if (p_extend->wdt_slow_fault_shutdown)
        {
            data_wdt_cfg[PMIC_RAA271082_ONE] |= (uint8_t) (PMIC_RAA271082_ONE << PMIC_RAA271082_FIVE);
        }

        /* Bit 6 = 1: Enables shutdown on restart fault. */
        if (p_extend->wdt_restart_fault_shutdown)
        {
            data_wdt_cfg[PMIC_RAA271082_ONE] |= (uint8_t) (PMIC_RAA271082_ONE << PMIC_RAA271082_SIX);
        }

        err = rm_pmic_raa271082_write(p_ctrl, data_wdt_cfg[PMIC_RAA271082_ZERO], data_wdt_cfg[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Select which outputs to shut down upon WWDT fault, using register PMIC_WWDT_CFG - 0xA0 Bit 3. */
        if ((p_extend->wdt_select_shutdown_mode == (uint8_t) PMIC_WDT_OUTPUT_SHUTDOWN_ALL) ||
            (p_extend->wdt_select_shutdown_mode == (uint8_t) PMIC_WDT_OUTPUT_SHUTDOWN_LV))
        {
            data_wdt_cfg[PMIC_RAA271082_ONE] |=
                (uint8_t) ((uint32_t) p_extend->wdt_select_shutdown_mode << PMIC_RAA271082_THREE);
        }
        else
        {
            return FSP_ERR_IN_USE;
        }

        err = rm_pmic_raa271082_write(p_ctrl, data_wdt_cfg[PMIC_RAA271082_ZERO], data_wdt_cfg[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        /* Enable the WWDT by changing PMIC_WWDT_CFG - 0xA0 Bit 7 from 0 to 1 */
        if (true == p_extend->wdt_lock_param_config)
        {
            data_wdt_cfg[PMIC_RAA271082_ONE] |= RAA271082_WWDT_CFG_WWDT_LOCKOUT_Msk;
        }

        data_wdt_cfg[PMIC_RAA271082_ONE] |= wdt_cfg_en_mask;
        err = rm_pmic_raa271082_write(p_ctrl, data_wdt_cfg[PMIC_RAA271082_ZERO], data_wdt_cfg[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        if (false == p_extend->wdt_lock_param_config)
        {
            /* Verify data */
            err = rm_pmic_raa271082_read(p_ctrl, data_wdt_cfg[PMIC_RAA271082_ZERO], &data_check);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                        /* PRQA S 3432 # Advisory R-20.7 */
            FSP_ERROR_RETURN(data_wdt_cfg[PMIC_RAA271082_ONE] == data_check, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Trigger the RAA271082 window watchdog timer in I2C kick mode.
 *
 * This function is valid only when the generated watchdog kick mode is configured for I2C kick.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 *
 * @retval FSP_SUCCESS           WWDT triggered successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT WDT kick register mapping is invalid.
 * @retval FSP_ERR_IN_USE        Invalid WDT kick mode.
 * @return                       Transport write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_TriggerWWDT (pmic_device_ctrl_t * const p_api_ctrl)                           /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;              /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);                                                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg != NULL);                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg->p_extend != NULL);                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa271082_extend_t const * p_extend = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t                 err            = FSP_SUCCESS;
    pmic_raa271082_id_field_t reg_info       = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id        = PMIC_RAA271082_INIT_LIST_ID;
    uint8_t data_wdt_cfg = PMIC_RAA271082_ID_WDT_CFG_KICK_SELECT;

    /* Only use WDT IIC KICK */
    FSP_ERROR_RETURN(p_extend->wdt_kick_select_mode == (uint8_t) PMIC_RAA271082_WDT_IIC_KICK_MODE, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

    list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id = &data_wdt_cfg;
    err               = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_WDT_SERVICE),
                                             PMIC_RAA271082_SUB_GROUP_ID_WDT_KICK, /* PRQA S 4424 # Required R-10.3 */
                                             &list_id,
                                             &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                     /* PRQA S 3432 # Advisory R-20.7 */

    /* Write value 0x2A into PMIC_KICK_REG */
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, reg_info.value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                     /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set the RAA271082 spread spectrum mode.
 *
 * Writes the requested mode value to the spread spectrum configuration register and verifies the write by readback.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] mode         Spread spectrum algorithm mode.
 *
 * @retval FSP_SUCCESS           Mode set successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Spread-spectrum register mapping is invalid.
 * @retval FSP_ERR_IN_USE        Verification failed.
 * @return                       Register-map or transport read/write error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_SpreadSpectrumSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_algorithm_t mode) /* PRQA S 1505 # Published middleware */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                 /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t                 err      = FSP_SUCCESS;
    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;
    uint8_t data_spread_ctrl[2]        = {PMIC_RAA271082_RESET_VALUE, PMIC_RAA271082_RESET_VALUE};
    uint8_t data_check                 = PMIC_RAA271082_RESET_VALUE;

    err = rm_pmic_find_only_reg((pmic_group_id_t) (PMIC_GROUP_ID_SPREAD_SPECTRUM), PMIC_RAA271082_ZERO, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Update write buffer with desired mode */
    data_spread_ctrl[PMIC_RAA271082_ZERO] = (uint8_t) reg_info.reg;
    data_spread_ctrl[PMIC_RAA271082_ONE]  = (uint8_t) mode;

    /* Write to PMIC register */
    err = rm_pmic_raa271082_write(p_ctrl, data_spread_ctrl[PMIC_RAA271082_ZERO], data_spread_ctrl[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                            /* PRQA S 3432 # Advisory R-20.7 */

    /* Read back to verify */
    err = rm_pmic_raa271082_read(p_ctrl, data_spread_ctrl[PMIC_RAA271082_ZERO], &data_check);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                            /* PRQA S 3432 # Advisory R-20.7 */

    /* Verify written value */
    FSP_ERROR_RETURN(data_spread_ctrl[PMIC_RAA271082_ONE] == data_check, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure output pull-down settings.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] config       Encoded pull-down configuration value.
 *
 * @retval FSP_SUCCESS           Configuration set successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Pull-down configuration contains unsupported bits.
 * @retval FSP_ERR_IN_USE        Verification failed.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271082_OutputPullDownSet (pmic_device_ctrl_t * const        p_api_ctrl,                       /* PRQA S 1505 # Published middleware */
                                               pmic_output_pull_down_cfg_t const config)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                       /* PRQA S 3432 # Advisory R-20.7 */

    FSP_ERROR_RETURN((config & (~(uint32_t) PMIC_RAA271082_PULLDOWN_VALID_MASK)) == 0U, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # Advisory R-20.7 */

    /* Reject invalid 2-bit encoding 0b11 for VOUT2 / VOUT3 / VOUT4 */
    FSP_ERROR_RETURN((config & PMIC_RAA271082_PULLDOWN_FIELD_MASK) != PMIC_RAA271082_PULLDOWN_FIELD_MASK,          /* PRQA S 3432 # Advisory R-20.7 */
                     FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(((config >> PMIC_RAA271082_PULLDOWN_VOUT3_SHIFT) & PMIC_RAA271082_PULLDOWN_FIELD_MASK) !=     /* PRQA S 3432 # Advisory R-20.7 */
                     PMIC_RAA271082_PULLDOWN_FIELD_MASK,
                     FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(((config >> PMIC_RAA271082_PULLDOWN_VOUT4_SHIFT) & PMIC_RAA271082_PULLDOWN_FIELD_MASK) !=     /* PRQA S 3432 # Advisory R-20.7 */
                     PMIC_RAA271082_PULLDOWN_FIELD_MASK,
                     FSP_ERR_IN_USE);
#endif
    fsp_err_t                 err      = FSP_SUCCESS;
    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id  = PMIC_RAA271082_INIT_LIST_ID;

    bool vout2_pulldown_mode = rm_pmic_raa271082_pull_down(config & PMIC_RAA271082_PULLDOWN_FIELD_MASK);
    bool vout3_pulldown_mode = rm_pmic_raa271082_pull_down(
        (config >> PMIC_RAA271082_PULLDOWN_VOUT3_SHIFT) & PMIC_RAA271082_PULLDOWN_FIELD_MASK);
    bool vout4_pulldown_mode = rm_pmic_raa271082_pull_down(
        (config >> PMIC_RAA271082_PULLDOWN_VOUT4_SHIFT) & PMIC_RAA271082_PULLDOWN_FIELD_MASK);
    uint8_t data_pulldown[2] = {PMIC_RAA271082_RESET_VALUE, PMIC_RAA271082_RESET_VALUE};
    uint8_t data[3]          =
    {
        PMIC_RAA271082_ID_PULLDOWN_LDO2, PMIC_RAA271082_ID_PULLDOWN_LDO3, PMIC_RAA271082_ID_PULLDOWN_LDO4
    };
    uint8_t data_check = PMIC_RAA271082_RESET_VALUE;

    list_id.mask      = PMIC_RAA271082_LIST_MASK_3_IDS;
    list_id.p_list_id = &data[PMIC_RAA271082_ZERO];
    err               = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PULLDOWN),
                                             PMIC_RAA271082_ZERO,
                                             &list_id,
                                             &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    data_pulldown[PMIC_RAA271082_ZERO] = (uint8_t) reg_info.reg;

    err = rm_pmic_raa271082_read(p_ctrl, data_pulldown[PMIC_RAA271082_ZERO], &data_pulldown[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                                                 /* PRQA S 3432 # Advisory R-20.7 */

    data_pulldown[PMIC_RAA271082_ONE] &= (uint8_t) (~reg_info.mask);
    data_pulldown[PMIC_RAA271082_ONE] |= (uint8_t) (((uint32_t) vout2_pulldown_mode << PMIC_RAA271082_ONE) |   /* PRQA S 4304 # Advisory R-10.5 */
                                                    ((uint32_t) vout3_pulldown_mode << PMIC_RAA271082_TWO) |   /* PRQA S 4304 # Advisory R-10.5 */
                                                    ((uint32_t) vout4_pulldown_mode << PMIC_RAA271082_THREE)); /* PRQA S 4304 # Advisory R-10.5 */

    /* Write to PMIC register */
    err = rm_pmic_raa271082_write(p_ctrl, data_pulldown[PMIC_RAA271082_ZERO], data_pulldown[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                                                 /* PRQA S 3432 # Advisory R-20.7 */

    /* Read back to verify */
    err = rm_pmic_raa271082_read(p_ctrl, data_pulldown[PMIC_RAA271082_ZERO], &data_check);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                                                 /* PRQA S 3432 # Advisory R-20.7 */

    /* Verify written value */
    FSP_ERROR_RETURN(data_pulldown[PMIC_RAA271082_ONE] == (data_check & reg_info.mask), FSP_ERR_IN_USE);       /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_PMIC_RAA271082)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Cleans up resources opened during RAA271082 Open failure handling.
 *
 * @param[in,out] p_ctrl          Pointer to PMIC control block.
 * @param[in]     p_transfer      Pointer to PMIC transport instance.
 * @param[in]     p_timer         Pointer to timer instance.
 * @param[in]     transport_open  True if the PMIC transport instance was opened.
 * @param[in]     timer_open      True if the timer instance was opened.
 **********************************************************************************************************************/
static void rm_pmic_raa271082_open_cleanup (pmic_raa271082_instance_ctrl_t * const  p_ctrl,
                                            pmic_transport_instance_t const * const p_transfer,
                                            timer_instance_t const * const          p_timer,
                                            bool const                              transport_open,
                                            bool const                              timer_open)
{
    if (timer_open)
    {
        (void) p_timer->p_api->close(p_timer->p_ctrl);
    }

    if (transport_open)
    {
        (void) p_transfer->p_api->close(p_transfer->p_ctrl);
    }

    p_ctrl->open        = 0U;
    p_ctrl->p_cfg       = NULL;
    p_ctrl->timer_count = 0U;
}

/*******************************************************************************************************************//**
 * Performs a write to the device.
 *
 * @param      p_api_ctrl      Pointer to control block
 * @param[in]  reg             Register address to write to.
 * @param[in]  value           Value to write to the register.
 *
 * @retval FSP_SUCCESS           Write performed successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_write (pmic_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const value) /* PRQA S 3673 # Advisory R-8.13: non-const due to shared struct definition with call sites. */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);                                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg != NULL);                                                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg->p_extend != NULL);                                                                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Declare local variables. */
    pmic_raa271082_extend_t const   * p_extend   = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend;      /* PRQA S 0316 # Advisory R-11.5 */
    pmic_transport_instance_t const * p_transfer = p_extend->p_transport_instance;
    fsp_err_t err = FSP_SUCCESS;
    uint8_t   data[PMIC_RAA271082_TX_BUF_SIZE] = {(uint8_t) reg, value};                                           /* PRQA S 3678 # Advisory R-8.13 */
    err = p_transfer->p_api->transfer(p_transfer->p_ctrl,
                                      &data[PMIC_RAA271082_ZERO],
                                      PMIC_RAA271082_I2C_WRITE_LEN,
                                      NULL,
                                      PMIC_RAA271082_ZERO);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Performs a read from the device.
 *
 * @param      p_api_ctrl      Pointer to control block
 * @param[in]  reg             Register address to read from.
 * @param[out] p_value         Pointer to store the read value.
 *
 * @retval FSP_SUCCESS               Operation performed successfully.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_read (pmic_ctrl_t * const p_api_ctrl, uint8_t const reg, uint8_t * const p_value) /* PRQA S 3673 # Advisory R-8.13: non-const due to shared struct definition with call sites. */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg != NULL);                                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg->p_extend != NULL);                                                                     /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Declare local variables. */
    pmic_raa271082_extend_t const   * p_extend   = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend;        /* PRQA S 0316 # Advisory R-11.5 */
    pmic_transport_instance_t const * p_transfer = p_extend->p_transport_instance;
    fsp_err_t err  = FSP_SUCCESS;
    uint8_t   data = (uint8_t) reg;

    err = p_transfer->p_api->transfer(p_transfer->p_ctrl,
                                      &data,
                                      PMIC_RAA271082_I2C_REG_ADDR_LEN,
                                      p_value,
                                      PMIC_RAA271082_I2C_READ_DATA_LEN);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Configure PMIC related pin settings.
 *
 * This function applies the specified configuration to the given I/O port pin.
 *
 * @param[in]  pin   I/O port pin to be configured.
 * @param[in]  cfg   Pin configuration value
 *
 **********************************************************************************************************************/
static void rm_pmic_raa271082_pincfg (bsp_io_port_pin_t pin, uint32_t cfg)
{
    uint32_t port = PMIC_RAA271082_PORT & (uint32_t) pin;

    /* Enable the protected port */
    R_BSP_PinAccessEnable();
    R_BSP_PortWriteEnable((bsp_io_port_t) port); /* PRQA S 4342 # Advisory R-10.5 */

    /* Set the configuration pin. */
    R_BSP_PinCfg(pin, cfg);

    /* Disable the protected port */
    R_BSP_PortWriteDisable((bsp_io_port_t) port); /* PRQA S 4342 # Advisory R-10.5 */
    R_BSP_PinAccessDisable();
}

/*******************************************************************************************************************//**
 * @brief Configure PMIC GPIO pins.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] level        GPIO mode to set.
 *
 * @retval FSP_SUCCESS           Pin configured successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer or invalid control block.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT GPIO mode mapping is invalid.
 * @retval FSP_ERR_IN_USE        Verification failed.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_config_gpio (pmic_ctrl_t * const p_api_ctrl, const pmic_raa271082_gpio_mode_t level)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(((uint32_t) level < PMIC_RAA271082_GPIO_MODE_COUNT), FSP_ERR_IN_USE);   /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id  = PMIC_RAA271082_INIT_LIST_ID;
    uint8_t   data_check               = PMIC_RAA271082_RESET_VALUE;
    fsp_err_t err = FSP_SUCCESS;

    /* Copy the mode into a modifiable ID object: the lookup list takes a non-const pmic_raa271082_id_t pointer. */
    pmic_raa271082_id_t gpio_mode_id = (pmic_raa271082_id_t) level;

    list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id = &gpio_mode_id;
    err               = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_PIN),
                                             PMIC_RAA271082_ZERO,
                                             &list_id,
                                             &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                        /* PRQA S 3432 # Advisory R-20.7 */
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, reg_info.value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                        /* PRQA S 3432 # Advisory R-20.7 */

    /* Read back to verify */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data_check);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(reg_info.value == (data_check & reg_info.mask), FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

    return err;
}

/*******************************************************************************************************************//**
 * @brief Recalculate PMIC CRC.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 *
 * @retval FSP_SUCCESS           CRC recalculated successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer or invalid control block.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT CRC register mapping is invalid.
 * @retval FSP_ERR_TIMEOUT       CRC recalculation wait timed out.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_crc_recal (pmic_ctrl_t * const p_api_ctrl)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # Advisory R-20.7 */
#endif
    fsp_err_t                 err         = FSP_SUCCESS;
    uint8_t                   data[2]     = {PMIC_RAA271082_RESET_VALUE, PMIC_RAA271082_RESET_VALUE};
    uint8_t                   data_cal_lo = PMIC_RAA271082_RESET_VALUE;
    uint8_t                   data_cal_hi = PMIC_RAA271082_RESET_VALUE;
    pmic_raa271082_id_list_t  list_id     = PMIC_RAA271082_INIT_LIST_ID;
    pmic_raa271082_id_field_t reg_info    = PMIC_RAA271082_INIT_REG_INFO;

    /* Write 0 to trim_CRC registers 0x7E (Bit 7 only) */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_TRIM_CRC_LOW;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_CRC_CHECK), PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data[PMIC_RAA271082_ONE] &= (uint8_t) (~reg_info.mask);
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Write 0 to trim_CRC registers 0x7F */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_TRIM_CRC_HIGH;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_CRC_CHECK), PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data[PMIC_RAA271082_ONE] = PMIC_RAA271082_RESET_VALUE & reg_info.mask;
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Wait 10ms. The device calculates a new CRC_result */
    err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_CRC_RECAL_MS);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /*Sets the CRC_fault bit high in register 0x83, Bit 4 */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_FLT_STATUS_4;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_FAULT), PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data[PMIC_RAA271082_ONE] |= PMIC_RAA271082_FLT_STATUS_4_CRC_RECHECK_BIT;
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /*  Read the auto-calculated PMIC_CRC_RESULT_LO_BIT (register 0xB6) */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_CRC_RESULT_LO_BIT;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_CRC_CHECK), PMIC_RAA271082_ONE, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data_cal_lo = data[PMIC_RAA271082_ONE];

    /*  Read the auto-calculated crc_result_hi_bit (register 0xB7) */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_CRC_RESULT_HI_BIT;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_CRC_CHECK), PMIC_RAA271082_ONE, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data_cal_hi = data[PMIC_RAA271082_ONE];

    /* Write data_cal_lo to trim_CRC registers 0x7E */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_TRIM_CRC_LOW;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_CRC_CHECK), PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data[PMIC_RAA271082_ONE] |= (data_cal_lo & (reg_info.mask));
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Write data_cal_hi to trim_CRC registers 0x7F */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_TRIM_CRC_HIGH;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_CRC_CHECK), PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data[PMIC_RAA271082_ONE] = data_cal_hi;
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Wait 10ms. The device calculates a new CRC_result */
    err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_CRC_RECAL_MS);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* The CRC Check fault should clear (0x83 Bit 4 should now be zero) */
    /* Write 0 to trim_CRC registers 0x7E */
    data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_FLT_STATUS_4;
    list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
    err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_FAULT), PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    data[PMIC_RAA271082_ONE] &= (uint8_t) (~PMIC_RAA271082_FLT_STATUS_4_CRC_RECHECK_BIT);
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Wait 10ms. The device calculates a new CRC_result */
    err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_CRC_RECAL_MS);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &data[PMIC_RAA271082_ONE]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    if (PMIC_RAA271082_ZERO == ((data[PMIC_RAA271082_ONE] & PMIC_RAA271082_FLT_STATUS_4_CRC_RECHECK_BIT) >>
                                PMIC_RAA271082_FLT_STATUS_4_CRC_BIT_SHIFT))
    {
        /* After performing CRC checking, the device is stable and clears the error status */
        data[PMIC_RAA271082_ZERO] = PMIC_RAA271082_ID_FLT_STATUS_1;
        list_id.mask              = PMIC_RAA271082_LIST_MASK_1_ID;
        list_id.p_list_id         = &data[PMIC_RAA271082_ZERO];
        err = rm_pmic_reg_map_find((pmic_group_id_t) (PMIC_GROUP_ID_PMIC_FAULT),
                                   PMIC_RAA271082_ZERO,
                                   &list_id,
                                   &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
        data[PMIC_RAA271082_ONE] = PMIC_RAA271082_RESET_VALUE;

        /*clear ot_fault bit. */
        err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, data[PMIC_RAA271082_ONE]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);          /* PRQA S 3432 # Advisory R-20.7 */

        p_ctrl->standby_en = (bool) PMIC_RAA271082_STB_DIS; /* PRQA S 4420, 4320 # Advisory R-10.6, Advisory R-10.5 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Timer callback function for PMIC operations.
 *
 * @param[in]  p_args  Pointer to timer callback arguments.
 *
 **********************************************************************************************************************/
static void rm_pmic_raa271082_timer_callback (timer_callback_args_t * p_args)                       /* PRQA S 3673 # Advisory R-8.13: non-const due to shared struct definition with call sites. */
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_args->p_context; /* PRQA S 0311, 0316 # Advisory R-11.8, Advisory R-11.5 */
    /* Check for timer cycle end event */
    if (TIMER_EVENT_CYCLE_END == p_args->event)
    {
        /* Increment timer counter on each completed timer cycle. */
        /* PRQA S 3217 1 # Advisory R-18.6: p_ctrl is valid for the lifetime of the callback; address does not escape. */
        p_ctrl->timer_count += 1U;     /* PRQA S 3387 # Advisory R-13.3 */
    }
}

/*******************************************************************************************************************//**
 * Wait for a specified time period in milliseconds.
 *
 * @param[in]  p_api_ctrl  Pointer to PMIC control block.
 * @param[in]  delay_ms   Delay time in milliseconds
 *
 * @retval FSP_SUCCESS           Wait completed successfully.
 * @retval FSP_ERR_TIMEOUT       Timer count did not reach the target before the guard timeout.
 * @return                       Timer start or stop error.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_wait (pmic_ctrl_t * const p_api_ctrl, volatile uint8_t delay_ms)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl   = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa271082_extend_t const  * p_extend = (pmic_raa271082_extend_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    timer_instance_t const         * p_timer  = p_extend->p_timer_instance;
    uint32_t const target_us  = (uint32_t) delay_ms * PMIC_RAA271082_MS_TO_US;
    uint32_t const timeout_us = target_us + (PMIC_RAA271082_WAIT_TIMEOUT_MARGIN_MS * PMIC_RAA271082_MS_TO_US);
    uint32_t       elapsed_us = PMIC_RAA271082_RESET_VALUE;
    fsp_err_t      err        = FSP_SUCCESS;

    /* Start Timer */
    p_ctrl->timer_count = 0U;
    err                 = p_timer->p_api->start(p_timer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    while ((p_ctrl->timer_count < target_us) && (elapsed_us < timeout_us))
    {
        R_BSP_SoftwareDelay(PMIC_RAA271082_WAIT_POLL_US, BSP_DELAY_UNITS_MICROSECONDS);
        elapsed_us += PMIC_RAA271082_WAIT_POLL_US;
    }

    if (p_ctrl->timer_count < target_us)
    {
        (void) p_timer->p_api->stop(p_timer->p_ctrl);
        p_ctrl->timer_count = 0U;

        return FSP_ERR_TIMEOUT;
    }

    p_ctrl->timer_count = 0U;
    err                 = p_timer->p_api->stop(p_timer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Decode pull-down setting for one output rail.
 *
 * Interprets a 2-bit pull-down field and returns the corresponding enable state.
 * Bit0 selects pull-down disable, bit1 selects pull-down enable. If neither bit is set,
 * the function returns false.
 *
 * @param[in] value        Encoded 2-bit pull-down field value.
 *
 * @retval true            Pull-down enabled.
 * @retval false           Pull-down disabled or invalid field encoding.
 **********************************************************************************************************************/
static bool rm_pmic_raa271082_pull_down (uint32_t value)
{
    bool output = false;
    if ((value & PMIC_RAA271082_MASK_BIT0) != 0U)
    {
        /* Bit0 (pull-down disable) selected: report pull-down disabled. */
        output = false;
    }
    else if (((value >> PMIC_RAA271082_ONE) & PMIC_RAA271082_MASK_BIT0) != 0U)
    {
        /* Bit1 (pull-down enable) selected: report pull-down enabled. */
        output = true;
    }
    else
    {
        /* No field bit set: default to pull-down disabled. */
        output = false;
    }

    return output;
}

/*******************************************************************************************************************//**
 * @brief Set the PMIC state internally.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_config     State configuration.
 *
 * @retval FSP_SUCCESS           State set successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Fault clear register mapping is invalid.
 * @retval FSP_ERR_TIMEOUT       State transition wait timed out.
 * @retval FSP_ERR_IN_USE        Pin level check failed.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_state (pmic_device_ctrl_t * const     p_api_ctrl,         /* PRQA S 3673 # Advisory R-8.13 */
                                          pmic_state_cfg_t const * const p_config)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl = (pmic_raa271082_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
    pmic_raa271082_state_t           state  = (pmic_raa271082_state_t) p_config->state;      /* PRQA S 4342 # Advisory R-10.5 */
    bsp_io_port_pin_t                pin    = (bsp_io_port_pin_t) p_config->pin;             /* PRQA S 4342 # Advisory R-10.5 */
    uint32_t  level = PMIC_RAA271082_RESET_VALUE;
    fsp_err_t err   = FSP_SUCCESS;

    switch (state)                                                                           /* PRQA S 2004 # Advisory R-15.7 */
    {
        case PMIC_RAA271082_STATE_STANDBY_DISABLE:
        {
            uint8_t retries = 0U;

            while ((bool) PMIC_RAA271082_STB_EN == p_ctrl->standby_en)                             /* PRQA S 1881, 4320 # Advisory R-10.6, Advisory R-10.5 */
            {
                FSP_ERROR_RETURN(retries < PMIC_RAA271082_CRC_RECAL_MAX_RETRIES, FSP_ERR_TIMEOUT); /* PRQA S 3432 # Advisory R-20.7 */
                err = rm_pmic_raa271082_crc_recal(p_ctrl);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                         /* PRQA S 3432 # Advisory R-20.7 */

                retries += 1U;                                                                     /* PRQA S 3387 # Advisory R-13.3 */
            }

            /* PRQA S 3217 1 # Advisory R-18.6: standby_pin is a stored member; address does not escape beyond this function. */
            rm_pmic_raa271082_pincfg(p_ctrl->standby_pin, PMIC_RAA271082_STANDBY_PIN_LEVEL_LOW);
            level = R_BSP_PinRead(p_ctrl->standby_pin);

            /* From Shutdown, the device first runs the Standby steps. Initialization and BIST take about 1 ms. */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_EN_ON);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);     /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait for soft-start VOUT1 */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_VOUT1_SOFTSTART);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);     /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait for startup delay with 3 bucks */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_4BUCK_STARTUP);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);     /* PRQA S 3432 # Advisory R-20.7 */

            FSP_ERROR_RETURN(level == 0U, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

            err = rm_pmic_raa271082_clearall_fault(p_ctrl);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);     /* PRQA S 3432 # Advisory R-20.7 */

            break;
        }

        case PMIC_RAA271082_STATE_STANDBY_ENABLE:
        {
            FSP_ERROR_RETURN((bool) PMIC_RAA271082_STB_DIS == p_ctrl->standby_en, FSP_ERR_IN_USE); /* PRQA S 3432, 1881, 4320 # Advisory R-10.6, Advisory R-10.5 */

            rm_pmic_raa271082_pincfg(pin, PMIC_RAA271082_STANDBY_PIN_LEVEL_HIGH);
            level = R_BSP_PinRead(pin);
            FSP_ERROR_RETURN(level == PMIC_RAA271082_PIN_HIGH_LEVEL, FSP_ERR_IN_USE);              /* PRQA S 3432 # Advisory R-20.7 */

            /* The EN pin falls to the Shutdown threshold for 300us */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_EN_FALL);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                             /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait until the device goes into full shutdown for three bucks */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_FULL_SHUTDOWN_BUCKS);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                             /* PRQA S 3432 # Advisory R-20.7 */

            /*  After Buck1 has shut down, if VIN remains above the VIN UVLO threshold (3.5V typical)
             * the BYP regulator remains on for 200ms and the EN input is ignored during this time */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_TIME_IGNORE_EN);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                             /* PRQA S 3432 # Advisory R-20.7 */

            p_ctrl->standby_en  = (bool) PMIC_RAA271082_STB_EN;                                    /* PRQA S 4420, 4320 # Advisory R-10.6, Advisory R-10.5 */
            p_ctrl->standby_pin = pin;
            break;
        }

        case PMIC_RAA271082_STATE_RESET:
        {
            /* enable reset pin to EN Pin set 0 */
            rm_pmic_raa271082_pincfg(pin, PMIC_RAA271082_RESET_PIN_LEVEL_HIGH);
            level = R_BSP_PinRead(pin);
            FSP_ERROR_RETURN(level == PMIC_RAA271082_PIN_HIGH_LEVEL, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

            /* The EN pin falls to the Shutdown threshold for 300us */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_EN_FALL);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait the device goes into full shutdown for three buck */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_4BUCK_STARTUP);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                /* PRQA S 3432 # Advisory R-20.7 */

            /*  After Buck1 has shut down, if VIN remains above the VIN UVLO threshold (3.5V typical)
             * the BYP regulator remains on for 200ms and the EN input is ignored during this time */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_TIME_IGNORE_EN);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait the device goes into full shutdown for three buck */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_4BUCK_STARTUP);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                /* PRQA S 3432 # Advisory R-20.7 */

            /* Disable reset pin to EN return previous state */
            rm_pmic_raa271082_pincfg(pin, PMIC_RAA271082_RESET_PIN_LEVEL_LOW);
            level = R_BSP_PinRead(pin);
            FSP_ERROR_RETURN(level == PMIC_RAA271082_PIN_LOW_LEVEL, FSP_ERR_IN_USE); /* PRQA S 3432 # Advisory R-20.7 */

            /* From Shutdown, the device first runs the Standby steps. Initialization and BIST take about 1 ms. */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_EN_ON);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                               /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait for soft-start VOUT1 */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_VOUT1_SOFTSTART);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                               /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait for start up delay with 3 buck */
            err = rm_pmic_raa271082_wait(p_ctrl, PMIC_RAA271082_WAIT_4BUCK_STARTUP);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                               /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        default:                                                                     /* PRQA S 2024 # Required R-16.3 */
        {
            return FSP_ERR_IN_USE;                                                   /* PRQA S 2024 # Advisory R-16.5 */
            /* No break needed after return */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure PMIC sequence options.
 *
 * @param[in] p_ctrl       Pointer to PMIC control block.
 * @param[in] power_seq    Power sequence selection.
 * @param[in] ton_delay    Turn-on delay.
 * @param[in] toff_delay   Turn-off delay.
 *
 * @retval FSP_SUCCESS           Sequence options configured successfully.
 * @retval FSP_ERR_ASSERTION     Null pointer.
 * @retval FSP_ERR_INVALID_ARGUMENT Sequence option mapping is invalid.
 * @retval FSP_ERR_WRITE_FAILED  Verification failed.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_sequence_opt_set (pmic_raa271082_instance_ctrl_t * p_ctrl, /* PRQA S 3217 # Advisory R-18.6 */
                                                     pmic_raa271082_power_seq_t       power_seq,
                                                     pmic_raa271082_delay_t           ton_delay,
                                                     pmic_raa271082_delay_t           toff_delay)
{
    fsp_err_t                 err       = FSP_SUCCESS;
    uint8_t                   reg_val   = PMIC_RAA271082_RESET_VALUE;
    uint8_t                   read_back = PMIC_RAA271082_RESET_VALUE;
    pmic_raa271082_id_list_t  list_id   = PMIC_RAA271082_INIT_LIST_ID;
    pmic_raa271082_id_field_t reg_info  = PMIC_RAA271082_INIT_REG_INFO;

    /* Map the input parameters to sequence field IDs */
    uint8_t data[3] =
    {
        (pmic_raa271082_id_t) power_seq,                                                /* PRQA S 4424 # Advisory R-10.6 */
        (pmic_raa271082_id_t) (PMIC_RAA271082_ID_TON_DELAY_0MS + (uint8_t) ton_delay),  /* PRQA S 4424, 4461 # Advisory R-10.6, Advisory R-10.7 */
        (pmic_raa271082_id_t) (PMIC_RAA271082_ID_TOFF_DELAY_0MS + (uint8_t) toff_delay) /* PRQA S 4424, 4461 # Advisory R-10.6, Advisory R-10.7 */
    };

    /* Step 1: read the current SEQUENCE_OPT value */
    list_id.mask      = PMIC_RAA271082_LIST_MASK_3_IDS;
    list_id.p_list_id = &data[PMIC_RAA271082_ZERO];

    err =
        rm_pmic_reg_map_find((pmic_group_id_t) PMIC_GROUP_ID_PMIC_SEQ_STATUS, PMIC_RAA271082_ZERO, &list_id, &reg_info);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    /* Read current register value */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &reg_val);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

    reg_val &= (uint8_t) (~reg_info.mask);
    reg_val |= (uint8_t) (reg_info.value & reg_info.mask);

    /* Step 5: write the final SEQUENCE_OPT value */
    err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, reg_val);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                          /* PRQA S 3432 # Advisory R-20.7 */

    /* Step 6: read back and verify, ignoring the reserved bit */
    err = rm_pmic_raa271082_read(p_ctrl, (uint8_t) reg_info.reg, &read_back);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                          /* PRQA S 3432 # Advisory R-20.7 */

    FSP_ERROR_RETURN((reg_val) == (read_back & (reg_info.mask)), FSP_ERR_WRITE_FAILED); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Clear all fault records.
 *
 * @param[in]  p_api_ctrl              Pointer to PMIC control block.
 *
 * @retval FSP_SUCCESS                 Fault records cleared successfully.
 * @retval FSP_ERR_ASSERTION           Null pointer.
 * @retval FSP_ERR_NOT_OPEN            Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Fault clear register mapping is invalid.
 * @return                             Register write error code on failure.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_raa271082_clearall_fault (pmic_device_ctrl_t * const p_api_ctrl)
{
    pmic_raa271082_instance_ctrl_t * p_ctrl =
        (pmic_raa271082_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271082_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_RAA271082_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err         = FSP_SUCCESS;
    uint8_t   fault_count = PMIC_RAA271082_RESET_VALUE;

    pmic_raa271082_id_field_t reg_info = PMIC_RAA271082_INIT_REG_INFO;
    pmic_raa271082_id_list_t  list_id  = PMIC_RAA271082_INIT_LIST_ID;
    uint8_t fault_reg_id               = PMIC_RAA271082_RESET_VALUE; /* Fault register ID used as lookup key. */

    list_id.mask      = PMIC_RAA271082_LIST_MASK_1_ID;
    list_id.p_list_id = &fault_reg_id;

    for (fault_count = PMIC_RAA271082_RESET_VALUE;
         fault_count < PMIC_RAA271082_FOUR;
         fault_count++)
    {
        fault_reg_id = fault_count;

        err =
            rm_pmic_reg_map_find((pmic_group_id_t) PMIC_GROUP_ID_PMIC_FAULT, PMIC_RAA271082_ZERO, &list_id, &reg_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */

        err = rm_pmic_raa271082_write(p_ctrl, reg_info.reg, PMIC_RAA271082_RESET_VALUE);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}
