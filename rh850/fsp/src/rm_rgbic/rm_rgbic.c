/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdint.h>
#include "bsp_pin_cfg.h"               /* PRQA S 0380 # Required R-1.1-C99 */
#include "r_ioport.h"
#include "rm_rgbic.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Open ASCII Code for 'RGBI' */
#define RGBIC_OPEN                       (0x82716673U)
#define RGBIC_CLOSE                      (0x00U)

/*VOLTAGE BIT */
#define RGBIC_VOLTAGE_LSB_REG(index)           (0x19U + index)
#define RGBIC_VOLTAGE_MSB_REG            (0x1DU)
#define RGBIC_VOLTAGE_LSB_STATUS_REG(index)    (0x25U + index)
#define RGBIC_VOLTAGE_MSB_STATUS_REG     (0x29U)

/*CURRENT BIT */
#define RGBIC_CURRENT_LSB_REG(index)           (0x13U + index)
#define RGBIC_CURRENT_MSB_REG            (0x17U)
#define RGBIC_CURRENT_LSB_STATUS_REG(index)    (0x20U + index)
#define RGBIC_CURRENT_MSB_STATUS_REG     (0x24U)

/*OPTICAL REF BIT */
#define RGBIC_OPTICAL_REF_LSB_REG(index)       (0x0DU + index)
#define RGBIC_OPTICAL_REF_MSB_REG        (0x12U)

/* NUMBER OF BYTE */
#define RGBIC_ZERO_BYTE                  0x00U
#define RGBIC_ONE_BYTE                   0x01U
#define RGBIC_TWO_BYTES                  0x02U
#define RGBIC_THREE_BYTES                0x03U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_FOUR_BYTES                 0x04U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_FIVE_BYTES                 0x05U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SIX_BYTES                  0x06U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SEVEN_BYTES                0x07U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_EIGHT_BYTES                0x08U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_NINE_BYTES                 0x09U                              /* PRQA S 1534 # Advisory R-2.5 */

/* BIT SHIFT */
#define RGBIC_SHIFT_ONE_BIT              0x01U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SHIFT_TWO_BIT              0x02U
#define RGBIC_SHIFT_THREE_BIT            0x03U
#define RGBIC_SHIFT_FOUR_BIT             0x04U
#define RGBIC_SHIFT_FIVE_BIT             0x05U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SHIFT_SIX_BIT              0x06U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SHIFT_SEVEN_BIT            0x07U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SHIFT_EIGHT_BIT            0x08U
#define RGBIC_SHIFT_NINE_BIT             0x09U                              /* PRQA S 1534 # Advisory R-2.5 */

/* ONE BIT MASK */
#define RGBIC_0_BIT_MASK                 0x01U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_1_BIT_MASK                 0x02U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_2_BIT_MASK                 0x04U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_3_BIT_MASK                 0x08U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_4_BIT_MASK                 0x10U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_5_BIT_MASK                 0x20U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_6_BIT_MASK                 0x40U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_7_BIT_MASK                 0x80U                              /* PRQA S 1534 # Advisory R-2.5 */

/* TWO BIT MASK */
#define RGBIC_FOURTH_BITS_LSB_MASK       0x0FU                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_UPPER_TWO_BIT_LSB_MASK     0x0CU                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_FOURTH_BITS_MSB_MASK       0xF0U                              /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_UPPER_TWO_BIT_MSB_MASK     0xC0U                              /* PRQA S 1534 # Advisory R-2.5 */

/* FOURTH BIT MASK */
#define RGBIC_MSB_REG_SHIFT(index)    (6U - (index * 2U))
#define RGBIC_MSB_REG_MASK(index)     (0x03U << RGBIC_MSB_REG_SHIFT(index)) /* PRQA S 3472 # Advisory R-4.9 */
#define RGBIC_TWO_BITS_MSB_MASK          (0x300U)
#define RGBIC_EIGHT_BITS_LSB_MASK        0xFFU

/*Specific Mask bit */
#define RGBIC_AUTOVOLTAGE_MSK            0x04U
#define RGBIC_PFM_MODE_MSK               0x20U /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_ADC_ENABLE_MSK             0x10U /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_SLEEP_ENABLE_MSK           0x01U /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_ADC_SAMPLE_MSK             0x04U /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_OPTICAL_LOOP_ENABLE_MSK    0x08U /* PRQA S 1534 # Advisory R-2.5 */
#define RGBIC_DUAL_GREEN_GAIN_MSK        0x04U /* PRQA S 1534 # Advisory R-2.5 */

/* Max Duty Cycle */
#define RGBIC_DUTY_MAX                   556U

/* Max 10-bit ADC Value */
#define RGBIC_ADC_VALUE_MAX              0x3FFU

/* Timeout Value */
#define RGBIC_TIMEOUT_MAX                0xFFFFFU

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void      rm_setportpin(bsp_io_port_pin_t pin, bsp_io_level_t level);
void             rm_rgbic_iic_master_callback(i2c_master_callback_args_t * p_args);
void             rm_rgbic_timer_callback(timer_callback_args_t * p_args);
static void      rm_reset_port(rgbic_ctrl_t * const p_ctrl);
static void      rm_init_portpin_led(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, bsp_io_port_pin_t pin);
static void      rm_set_portpin_led(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led);
static fsp_err_t rm_rgbic_read(rgbic_ctrl_t * const p_ctrl, uint8_t * const p_address, uint8_t * const p_dest);
static fsp_err_t rm_rgbic_write(rgbic_ctrl_t * const p_ctrl, uint8_t * const p_src, uint32_t const bytes);
static void      rm_rgbic_wait(rgbic_ctrl_t * const p_api_ctrl, volatile uint16_t delay_us);
static fsp_err_t rm_handle_function_enable(rgbic_ctrl_t * const    p_ctrl,
                                           rgbic_function_enable_t function,
                                           rgbic_mode_status_t     status);
static fsp_err_t rm_handle_clock_control(rgbic_ctrl_t * const p_ctrl);
static fsp_err_t rm_handle_adc_cfg1(rgbic_ctrl_t * const p_ctrl);
static fsp_err_t rm_handle_adc_cfg2(rgbic_ctrl_t * const p_ctrl);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* RGBIC interface */
const rgbic_api_t g_rgbic_on_rgbic =                             /* PRQA S 1502 # Advisory R-2.8 */
{
    .open   = RM_RGBIC_Open,                                     /* PRQA S 3635 # Advisory R-17.12 */
    .close  = RM_RGBIC_Close,                                    /* PRQA S 3635 # Advisory R-17.12 */
    .write  = RM_RGBIC_I2CPerformWrite,                          /* PRQA S 3635 # Advisory R-17.12 */
    .read   = RM_RGBIC_I2CPerformRead,                           /* PRQA S 3635 # Advisory R-17.12 */
    .ledCfg = RM_RGBIC_LedCfg,                                   /* PRQA S 3635 # Advisory R-17.12 */
    .setLEDxOpticalReference = RM_RGBIC_SetLEDxOpticalReference, /* PRQA S 3635 # Advisory R-17.12 */
    .getLEDxOpticalReference = RM_RGBIC_GetLEDxOpticalReference, /* PRQA S 3635 # Advisory R-17.12 */
    .setOnOffFunction        = RM_RGBIC_SetOnOffFunction,        /* PRQA S 3635 # Advisory R-17.12 */
    .getOnOffFunction        = RM_RGBIC_GetOnOffFunction,        /* PRQA S 3635 # Advisory R-17.12 */
    .setLEDxOutputVoltage    = RM_RGBIC_SetLEDxOutputVoltage,    /* PRQA S 3635 # Advisory R-17.12 */
    .getLEDxOutputVoltage    = RM_RGBIC_GetLEDxOutputVoltage,    /* PRQA S 3635 # Advisory R-17.12 */
    .setLEDxCurrent          = RM_RGBIC_SetLEDxCurrent,          /* PRQA S 3635 # Advisory R-17.12 */
    .getLEDxCurrent          = RM_RGBIC_GetLEDxCurrent,          /* PRQA S 3635 # Advisory R-17.12 */
    .setColor                = RM_RGBIC_SetColor,                /* PRQA S 3635 # Advisory R-17.12 */
    .setDynamicHeadroom      = RM_RGBIC_SetDynamicHeadroom,      /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RGBIC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Initialize the RGBIC module. Implements @ref rgbic_api_t::open.
 *
 * @param[in]  p_ctrl  Pointer to control block.
 * @param[in]  p_cfg   Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS              RGBIC is successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_Open (rgbic_ctrl_t * const p_ctrl, rgbic_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */
    p_instance_ctrl->p_cfg = p_cfg;
    timer_cfg_t  * p_cfg_timer  = (timer_cfg_t *) p_cfg->p_timer->p_cfg;               /* PRQA S 0311, 3678 # Required R-11.8, Advisory R-8.13 */
    timer_ctrl_t * p_ctrl_timer = p_cfg->p_timer->p_ctrl;

#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg_timer);
    FSP_ASSERT(NULL != p_ctrl_timer);
    FSP_ERROR_RETURN(RGBIC_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initialize I2C Module */
    err =
        p_cfg->i2c_master_instance_control->p_api->open((p_cfg->i2c_master_instance_control->p_ctrl),
                                                        (p_cfg->i2c_master_instance_control->p_cfg));

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set callback for I2C module */
    err = p_cfg->i2c_master_instance_control->p_api->callbackSet(p_cfg->i2c_master_instance_control->p_ctrl,
                                                                 rm_rgbic_iic_master_callback, /* PRQA S 3635 # Advisory R-17.12 */
                                                                 p_ctrl,
                                                                 NULL);
    p_instance_ctrl->g_rgbic_event = I2C_MASTER_EVENT_ABORTED;

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Reset register value to default */
    rm_setportpin(p_instance_ctrl->reset_pin, BSP_IO_LEVEL_HIGH);

    /* Wait time for changing pin level */
    volatile uint32_t timeout = RGBIC_TIMEOUT_MAX;
    while (timeout-- > 0)              /* PRQA S 1842, 3387, 3440 # Required R-10.4, Advisory R-13.3, Advisory R-13.3 */
    {
        /* Wait for pin level change */
        NOP();                         /* PRQA S 3469 # Advisory R-4.9 */
    }

    /* Initialize timer Module */
    err = p_cfg->p_timer->p_api->open(p_ctrl_timer, p_cfg_timer);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set callback for timer Module */
    err = p_cfg->p_timer->p_api->callbackSet(p_ctrl_timer, rm_rgbic_timer_callback, p_ctrl, NULL); /* PRQA S 3635 # Advisory R-17.12 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Handle value for clock control register */
    err = rm_handle_clock_control(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Handle value for ADC configuration 1 register */
    err = rm_handle_adc_cfg1(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Handle value for ADC configuration 2 register */
    err = rm_handle_adc_cfg2(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Update open status of RGBIC */
    p_instance_ctrl->open = RGBIC_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Close the RGBIC module. Implements @ref rgbic_api_t::close.
 *
 * @param[in]  p_ctrl  Pointer to control block.
 *
 * @retval FSP_SUCCESS              RGBIC is successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_NOT_OPEN         Module is not opened.  This module can not be closed once.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_Close (rgbic_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err             = FSP_SUCCESS;
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(RGBIC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset register value to default */
    rm_setportpin(p_instance_ctrl->reset_pin, BSP_IO_LEVEL_LOW);

    /* Close I2C Module */
    err =
        p_instance_ctrl->p_cfg->i2c_master_instance_control->p_api->close((p_instance_ctrl->p_cfg->
                                                                           i2c_master_instance_control
                                                                           ->p_ctrl));
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Close timer module */
    err = p_instance_ctrl->p_cfg->p_timer->p_api->close(p_instance_ctrl->p_cfg->p_timer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Restore p_ctrl to null */
    p_instance_ctrl->p_cfg = NULL;

    /* Update status of RGBIC */
    p_instance_ctrl->open = RGBIC_CLOSE;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a write to the I2C device. Implements @ref rgbic_api_t::write.
 *
 * @param[in]  p_ctrl  Pointer to control block.
 * @param[in]  p_src   Pointer to source.
 * @param[in]  bytes   Number of bytes.
 *
 * @retval FSP_SUCCESS              RGBIC performs I2C write successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_I2CPerformWrite (rgbic_ctrl_t * const p_ctrl, uint8_t * const p_src, uint32_t const bytes) /* PRQA S 1505 # Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                               /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_src);
#endif

    return rm_rgbic_write(p_instance_ctrl, p_src, bytes);
}

/*******************************************************************************************************************//**
 * @brief Performs a read to the I2C device. Implements @ref rgbic_api_t::read.
 *
 * @param[in]  p_ctrl    Pointer to control block.
 * @param[in]  p_address Pointer to address.
 * @param[in]  p_dest    Pointer to destination.
 *
 * @retval FSP_SUCCESS              RGBIC performs I2C read successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_I2CPerformRead (rgbic_ctrl_t * const p_ctrl, uint8_t * const p_address, uint8_t * const p_dest) /* PRQA S 1505 # Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                                    /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_dest);
    FSP_ASSERT(NULL != p_address);
#endif

    return rm_rgbic_read(p_instance_ctrl, p_address, p_dest);
}

/*******************************************************************************************************************//**
 * @brief Set Led Configuration. Implements @ref rgbic_api_t::ledCfg.
 *
 * @param[in]  p_ctrl  Pointer to control block.
 * @param[in]  led     Select LED using.
 * @param[in]  pin     Select pin to use.
 *
 * @retval FSP_SUCCESS              RGBIC configurates LED pin successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_LedCfg (rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, bsp_io_port_pin_t pin) /* PRQA S 1505 # Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */

#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif

    /* Initialize for LED pin and reset pin */
    rm_init_portpin_led(p_instance_ctrl, led, pin);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Performs a set value for optical reference. Implements @ref rgbic_api_t::setLEDxOpticalReference.
 *
 * @param[in]  p_ctrl         Pointer to control block.
 * @param[in]  led_index      Number of led need to process.
 * @param[in]  opt_ref_value  DAC value input.
 *
 * @retval FSP_SUCCESS              RGBIC sets LED optical reference successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_SetLEDxOpticalReference (rgbic_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                            rgbic_led_index_t    led_index,
                                            uint16_t             opt_ref_value)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif

    /* Check error if ref value out of rage */
    if (RGBIC_ADC_VALUE_MAX < opt_ref_value)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    if (RGBIC_LED_RESET == led_index)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    uint8_t reg_data      = 0x00U;
    uint8_t data_to_write = 0x00U;
    uint8_t msb_data[2]   = {RGBIC_OPTICAL_REF_MSB_REG, 0x00U};
    uint8_t lsb_data[2]   =
    {
        RGBIC_OPTICAL_REF_LSB_REG(led_index), /* PRQA S 3432, 4461, 4521 # Required R-20.7, Required R-10.3, Required R-10.1 */
        ((uint8_t) (opt_ref_value & RGBIC_EIGHT_BITS_LSB_MASK))
    };

    /* Read data from MSB register*/
    err = rm_rgbic_read(p_instance_ctrl, &msb_data[0], &msb_data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Filter data need to write by specific LED */
    data_to_write = (uint8_t) ((opt_ref_value & RGBIC_TWO_BITS_MSB_MASK) >>
                               RGBIC_SHIFT_EIGHT_BIT);
    reg_data &= ~(uint8_t) (data_to_write << RGBIC_MSB_REG_SHIFT(led_index)); /* PRQA S 3432, 4521 # Required R-20.7, Required R-10.1 */
    reg_data |= (data_to_write << RGBIC_MSB_REG_SHIFT(led_index));            /* PRQA S 3432, 4521 # Required R-20.7, Required R-10.1 */

    /* Update value for MSB data need to be write */
    msb_data[1] = reg_data;

    /* Write LSB data*/
    err = rm_rgbic_write(p_instance_ctrl, &lsb_data[0], RGBIC_TWO_BYTES);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Write MSB data */
    err = rm_rgbic_write(p_instance_ctrl, &msb_data[0], RGBIC_TWO_BYTES);

    return err;
}

/*******************************************************************************************************************//**
 * @brief  Performs a reading value for voltage target. Implements @ref rgbic_api_t::getLEDxOpticalReference.
 *
 * @param[in]     p_ctrl        Pointer to control block.
 * @param[inout]  p_value       Pointer used to input and get the value out
 * @param[in]     led_index     Number of led need to process.
 *
 * @retval FSP_SUCCESS              RGBIC gets LED optical reference successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_GetLEDxOpticalReference (rgbic_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                            uint16_t           * p_value,
                                            rgbic_led_index_t    led_index)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_value);
#endif
    uint16_t dac_value   = 0U;
    uint8_t  data_msb[2] = {RGBIC_OPTICAL_REF_MSB_REG, 0x00U};
    uint8_t  data_lsb[2] = {RGBIC_OPTICAL_REF_LSB_REG(led_index), 0x00U}; /* PRQA S 3432, 4461, 4521 # Required R-20.7, Required R-10.3, Required R-10.1 */

    if (RGBIC_LED_RESET == led_index)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Read LSB data */
    err = rm_rgbic_read(p_instance_ctrl, &data_lsb[0], &data_lsb[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Read MSB data */
    err = rm_rgbic_read(p_instance_ctrl, &data_msb[0], &data_msb[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Update DAC value and record it */
    dac_value = (uint16_t) ((((data_msb[1] & RGBIC_MSB_REG_MASK(led_index)) >> /* PRQA S 3432, 3469, 4391, 4521 # Required R-20.7, Advisory R-4.9, Required R-10.8, Required R-10.1 */
                              RGBIC_MSB_REG_SHIFT(led_index))) <<              /* PRQA S 3432, 4521, 0499 # Required R-20.7, Required R-10.1, DP_MSR_R-12.2_UC1 */
                            RGBIC_SHIFT_EIGHT_BIT) | data_lsb[1];
    p_instance_ctrl->led[led_index].optical_ref = dac_value;
    *p_value = p_instance_ctrl->led[led_index].optical_ref;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a setting for function enable. Implements @ref rgbic_api_t::setOnOffFunction.
 *
 * @param[in]  p_ctrl        Pointer to control block.
 * @param[in]  function      Function need to be access.
 * @param[in]  status        Enable or disable function.
 *
 * @retval FSP_SUCCESS              RGBIC sets on / off function successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_SetOnOffFunction (rgbic_ctrl_t * const    p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                     rgbic_function_enable_t function,
                                     rgbic_mode_status_t     status)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif

    /* Process to handle function enable or disable */
    err = rm_handle_function_enable(p_instance_ctrl, function, status);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a reading for function enable. Implements @ref rgbic_api_t::getOnOffFunction.
 *
 * @param[in]     p_ctrl        Pointer to control block.
 * @param[inout]  p_value        Pointer use to input and get the value out
 *
 * @retval FSP_SUCCESS              RGBIC gets on / off function successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_GetOnOffFunction (rgbic_ctrl_t * const p_ctrl, uint8_t * p_value) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_value);
#endif
    uint8_t data[2] = {RGBIC_FUNCTION_ENABLE, 0x00U}; /* PRQA S 4424 # Required R-10.3 */

    /* Perform read register value and record register data */
    err = rm_rgbic_read(p_ctrl, &data[0], &data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    p_instance_ctrl->register_data = data[1];
    *p_value = p_instance_ctrl->register_data;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a set value for voltage target. Implements @ref rgbic_api_t::setLEDxOutputVoltage.
 *
 * @param[in]  p_ctrl         Pointer to control block.
 * @param[in]  led_index      Number of led need to process.
 * @param[in]  dac_value      DAC value input.
 *
 * @retval FSP_SUCCESS              RGBIC sets LED output voltage successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_SetLEDxOutputVoltage (rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index, uint16_t dac_value) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                                        /* PRQA S 0316 # Advisory R-11.5 */

#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif
    if (RGBIC_ADC_VALUE_MAX < dac_value)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    if (RGBIC_LED_RESET == led_index)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    uint8_t reg_data      = 0x00U;
    uint8_t data_to_write = 0x00U;
    uint8_t msb_data[2]   = {RGBIC_VOLTAGE_MSB_REG, 0x00U};
    uint8_t lsb_data[2]   =
    {
        RGBIC_VOLTAGE_LSB_REG(led_index), /* PRQA S 3432, 4461, 4521 # Required R-20.7, Required R-10.3, Required R-10.1 */
        ((uint8_t) (dac_value & RGBIC_EIGHT_BITS_LSB_MASK))
    };

    /* Read data from MSB register*/
    err = rm_rgbic_read(p_instance_ctrl, &msb_data[0], &msb_data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Filter data need to write by specific LED */
    data_to_write = (uint8_t) ((dac_value & RGBIC_TWO_BITS_MSB_MASK) >> RGBIC_SHIFT_EIGHT_BIT);
    reg_data     &= ~(uint8_t) (data_to_write << RGBIC_MSB_REG_SHIFT(led_index)); /* PRQA S 3432, 4521 # Required R-20.7, Required R-10.1 */
    reg_data     |= (data_to_write << RGBIC_MSB_REG_SHIFT(led_index));            /* PRQA S 3432, 4521 # Required R-20.7, Required R-10.1 */

    /* Update value for MSB data need to be write */
    msb_data[1] = reg_data;

    /* Write LSB data*/
    err = rm_rgbic_write(p_instance_ctrl, &lsb_data[0], RGBIC_TWO_BYTES);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Write MSB data*/
    err = rm_rgbic_write(p_instance_ctrl, &msb_data[0], RGBIC_TWO_BYTES);

    return err;
}

/*******************************************************************************************************************//**
 * @brief  Performs a reading value for voltage target. Implements @ref rgbic_api_t::getLEDxOutputVoltage.
 *
 * @param[in]     p_ctrl        Pointer to control block.
 * @param[inout]  p_value       Pointer used to input and get the value out
 * @param[in]     led_index     Number of led need to process.
 *
 * @retval FSP_SUCCESS              RGBIC gets LED output voltage successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_GetLEDxOutputVoltage (rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                                        /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_value);
#endif
    uint16_t dac_value   = 0U;
    uint8_t  data_msb[2] = {RGBIC_VOLTAGE_MSB_STATUS_REG, 0x00U};
    uint8_t  data_lsb[2] = {RGBIC_VOLTAGE_LSB_STATUS_REG(led_index), 0x00U}; /* PRQA S 3432, 4461, 4521 # Required R-20.7, Required R-10.3, Required R-10.1 */

    if (RGBIC_LED_RESET == led_index)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Read LSB data */
    err = rm_rgbic_read(p_instance_ctrl, &data_lsb[0], &data_lsb[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Read MSB data */
    err = rm_rgbic_read(p_instance_ctrl, &data_msb[0], &data_msb[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Update DAC value and record it */
    dac_value = (uint16_t) ((((data_msb[1] & RGBIC_MSB_REG_MASK(led_index)) >> /* PRQA S 3432, 3469, 4391, 4521 # Required R-20.7, Advisory R-4.9, Required R-10.8, Required R-10.1 */
                              RGBIC_MSB_REG_SHIFT(led_index))) <<              /* PRQA S 3432, 4521, 0499 # Required R-20.7, Required R-10.1, DP_MSR_R-12.2_UC1 */
                            RGBIC_SHIFT_EIGHT_BIT) | data_lsb[1];
    p_instance_ctrl->led[led_index].voltage_value = dac_value;
    *p_value = p_instance_ctrl->led[led_index].voltage_value;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a set value for current target. Implements @ref rgbic_api_t::setLEDxCurrent.
 *
 * @param[in]  p_ctrl         Pointer to control block.
 * @param[in]  led_index      Number of led need to process.
 * @param[in]  dac_value      DAC value input.
 *
 * @retval FSP_SUCCESS              RGBIC sets LED current successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_SetLEDxCurrent (rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index, uint16_t dac_value) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                                  /* PRQA S 0316 # Advisory R-11.5 */
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif
    if (RGBIC_ADC_VALUE_MAX < dac_value)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    if (RGBIC_LED_RESET == led_index)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    uint8_t reg_data      = 0x00U;
    uint8_t data_to_write = 0x00U;
    uint8_t data_msb[2]   = {RGBIC_CURRENT_MSB_REG, 0x00U};
    uint8_t data_lsb[2]   =
    {
        RGBIC_CURRENT_LSB_REG(led_index), /* PRQA S 3432, 4461, 4521 # Required R-20.7, Required R-10.3, Required R-10.1 */
        ((uint8_t) (dac_value & RGBIC_EIGHT_BITS_LSB_MASK))
    };

    /* Read data from MSB register*/
    err = rm_rgbic_read(p_instance_ctrl, &data_msb[0], &data_msb[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Filter data need to write by specific LED */
    data_to_write = (uint8_t) ((dac_value & RGBIC_TWO_BITS_MSB_MASK) >>
                               RGBIC_SHIFT_EIGHT_BIT);
    reg_data &= ~(uint8_t) (data_to_write << RGBIC_MSB_REG_SHIFT(led_index)); /* PRQA S 3432, 4521 # Required R-20.7, Required R-10.1 */
    reg_data |= (data_to_write << RGBIC_MSB_REG_SHIFT(led_index));            /* PRQA S 3432, 4521 # Required R-20.7, Required R-10.1 */

    /* Update value for MSB data need to be write */
    data_msb[1] = reg_data;

    /* Write LSB data*/
    err = rm_rgbic_write(p_instance_ctrl, &data_lsb[0], RGBIC_TWO_BYTES);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Write MSB data*/
    err = rm_rgbic_write(p_instance_ctrl, &data_msb[0], RGBIC_TWO_BYTES);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a reading value for current target. Implements @ref rgbic_api_t::getLEDxCurrent.
 *
 * @param[in]     p_ctrl        Pointer to control block.
 * @param[inout]  p_value       Pointer used to input and get the value out
 * @param[in]     led_index     Number of led need to process.
 *
 * @retval FSP_SUCCESS              RGBIC gets LED current successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_GetLEDxCurrent (rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                                  /* PRQA S 0316 # Advisory R-11.5 */

#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_value);
#endif
    if (RGBIC_LED_RESET == led_index)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    uint16_t dac_value   = 0U;
    uint8_t  msb_data[2] = {RGBIC_CURRENT_MSB_STATUS_REG, 0x00U};
    uint8_t  lsb_data[2] = {RGBIC_CURRENT_LSB_STATUS_REG(led_index), 0x00U}; /* PRQA S 3432, 4461, 4521 # Required R-20.7, Required R-10.3, Required R-10.1 */

    /* Read LSB data */
    err = rm_rgbic_read(p_instance_ctrl, &lsb_data[0], &lsb_data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Read MSB data */
    err = rm_rgbic_read(p_instance_ctrl, &msb_data[0], &msb_data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Update DAC value and record it */
    dac_value = (uint16_t) ((((msb_data[1] & RGBIC_MSB_REG_MASK(led_index)) >> /* PRQA S 3432, 3469, 4391, 4521 # Required R-20.7, Advisory R-4.9, Required R-10.8, Required R-10.1 */
                              RGBIC_MSB_REG_SHIFT(led_index))) <<              /* PRQA S 3432, 4521, 0499 # Required R-20.7, Required R-10.1, DP_MSR_R-12.2_UC1 */
                            RGBIC_SHIFT_EIGHT_BIT) | lsb_data[1];
    p_instance_ctrl->led[led_index].current_value = dac_value;
    *p_value = p_instance_ctrl->led[led_index].current_value;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a set specific target color for specific LEDx. Implements @ref rgbic_api_t::setColor.
 *
 * @param[in]     p_ctrl      Pointer to control block.
 * @param[in]     led         Specific LED to process
 * @param[in]     duty        Duty cycle.
 *
 * @retval FSP_SUCCESS              RGBIC sets color successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_UNSUPPORTED      The input is not supported.
 * @retval FSP_ERR_INVALID_DATA     The input is not valid.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_SetColor (rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, uint16_t duty) /* PRQA S 1505 # Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err             = FSP_SUCCESS;
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif

    if (RGBIC_LED_RESET == led)
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Duty is checked valid or not */
    if (RGBIC_DUTY_MAX < duty)
    {
        err = FSP_ERR_INVALID_DATA;
    }
    else
    {
        /* Set duty for specific LED */
        p_instance_ctrl->led[led].duty = duty;

        /* Set Port Enable for specific LED */
        rm_set_portpin_led(p_instance_ctrl, led);

        /* Wait time for high cycle duty */
        rm_rgbic_wait(p_ctrl, duty);

        /* Disable all enable LED */
        rm_reset_port(p_instance_ctrl);

        /* Wait time for low cycle duty */
        rm_rgbic_wait(p_ctrl, RGBIC_DUTY_MAX - duty);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Performs a set headroom value. Implements @ref rgbic_api_t::setDynamicHeadroom.
 *
 * @param[in]     p_ctrl      Pointer to control block.
 * @param[in]     step_value  Step value use to process headroom
 *
 * @retval FSP_SUCCESS              RGBIC sets dynamic headroom successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_INVALID_MODE     The precondition is wrong.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_SetDynamicHeadroom (rgbic_ctrl_t * const p_ctrl, uint8_t step_value) /* PRQA S 1505 # Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err             = FSP_SUCCESS;
#if RGBIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
#endif
    uint8_t data_transmit[2] = {RGBIC_HEADROOM_WINDOW, step_value}; /* PRQA S 4424 # Required R-10.3 */
    uint8_t data[2]          = {RGBIC_FUNCTION_ENABLE, 0x00U};      /* PRQA S 4424 # Required R-10.3 */

    /* Read data from register FUNCTION ENABLE */
    err = rm_rgbic_read(p_ctrl, &data[0], &data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Get value of Auto voltage from register FUNCTION ENABLE */
    data[1] = data[1] & RGBIC_AUTOVOLTAGE_MSK;

    /* Check if Auto voltage function is used */
    if (RGBIC_AUTOVOLTAGE_MSK == data[1])
    {
        /* Write headroom value */
        err = rm_rgbic_write(p_instance_ctrl, &data_transmit[0], RGBIC_TWO_BYTES);
    }
    else
    {
        err = FSP_ERR_INVALID_MODE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RGBIC)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initial port for each used LED
 * This function is called to set port status for each enable led
 *
 * @param[in] p_ctrl  Pointer to control block.
 * @param[in] led     Select enable LED
 * @param[in] pin     Select port pin
 **********************************************************************************************************************/
static void rm_init_portpin_led (rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, bsp_io_port_pin_t pin)
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    if (led != RGBIC_LED_RESET)
    {
        /* Set enable pin for specific LED*/
        p_instance_ctrl->led[led].led_index  = led;
        p_instance_ctrl->led[led].enable_pin = pin;
    }
    else
    {
        /* Set reset pin for RGBIC and initialize pin level*/
        p_instance_ctrl->reset_pin = pin;
    }
}

/*******************************************************************************************************************//**
 * Set port high low for each enable LED case
 * This function is called to set port status for each enable led
 *
 * @param[in] p_ctrl  Pointer to control block.
 * @param[in] led     Select enable LED
 **********************************************************************************************************************/
static void rm_set_portpin_led (rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led) /* PRQA S 3673 # Advisory R-8.13 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    /* Set pin level for each LED period */
    switch (led)
    {
        case RGBIC_LED1:
        {
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED1].enable_pin, BSP_IO_LEVEL_HIGH);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED2].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED3].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED4].enable_pin, BSP_IO_LEVEL_LOW);
            break;
        }

        case RGBIC_LED2:
        {
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED1].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED2].enable_pin, BSP_IO_LEVEL_HIGH);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED3].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED4].enable_pin, BSP_IO_LEVEL_LOW);
            break;
        }

        case RGBIC_LED3:
        {
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED1].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED2].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED3].enable_pin, BSP_IO_LEVEL_HIGH);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED4].enable_pin, BSP_IO_LEVEL_LOW);
            break;
        }

        case RGBIC_LED4:
        {
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED1].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED2].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED3].enable_pin, BSP_IO_LEVEL_LOW);
            rm_setportpin(p_instance_ctrl->led[RGBIC_LED4].enable_pin, BSP_IO_LEVEL_HIGH);
            break;
        }

        default:                       /* PRQA S 2016 # Required R-16.4 */
        {
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Reset port pin setting for 4 LED.
 * This function is called to clear high status of each pin
 *
 * @param[in] p_ctrl  Pointer to control block.
 **********************************************************************************************************************/
static void rm_reset_port (rgbic_ctrl_t * const p_ctrl)                         /* PRQA S 3673 # Advisory R-8.13 */
{
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    /* Set pin to low level when out of LED period */
    rm_setportpin(p_instance_ctrl->led[RGBIC_LED1].enable_pin, BSP_IO_LEVEL_LOW);
    rm_setportpin(p_instance_ctrl->led[RGBIC_LED2].enable_pin, BSP_IO_LEVEL_LOW);
    rm_setportpin(p_instance_ctrl->led[RGBIC_LED3].enable_pin, BSP_IO_LEVEL_LOW);
    rm_setportpin(p_instance_ctrl->led[RGBIC_LED4].enable_pin, BSP_IO_LEVEL_LOW);
}

/*******************************************************************************************************************//**
 * Callback for transfer complete event.
 * This function is called when the transfer is complete.
 * It updates the counter in the control structure.
 *
 * @param[in] p_args  Pointer to the transfer callback arguments.
 **********************************************************************************************************************/
void rm_rgbic_iic_master_callback (i2c_master_callback_args_t * p_args)           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_ctrl = (rgbic_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    p_ctrl->g_rgbic_event = p_args->event;
}

/*******************************************************************************************************************//**
 * Callback for timer complete event.
 * This function is called when the timer is complete.
 * It updates the counter in the control structure.
 *
 * @param[in] p_args  Pointer to the timer callback arguments.
 **********************************************************************************************************************/
void rm_rgbic_timer_callback (timer_callback_args_t * p_args)                     /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    rgbic_instance_ctrl_t * p_ctrl = (rgbic_instance_ctrl_t *) p_args->p_context; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */
    if (TIMER_EVENT_CYCLE_END == p_args->event)
    {
        p_ctrl->tick++;                                                           /* PRQA S 3387 # Advisory R-13.3 */
    }
}

/*******************************************************************************************************************//**
 * Wait time for timer
 * This function is used to set wait time for RGBIC
 *
 * @param[in] p_api_ctrl  Pointer to API block.
 * @param[in] delay_us    Wait time for RGBIC
 **********************************************************************************************************************/
static void rm_rgbic_wait (rgbic_ctrl_t * const p_api_ctrl, volatile uint16_t delay_us)
{
    rgbic_instance_ctrl_t * p_ctrl       = (rgbic_instance_ctrl_t *) p_api_ctrl;                /* PRQA S 0316 # Advisory R-11.5 */
    timer_instance_t      * g_timer_ctrl = (timer_instance_t *) p_ctrl->p_cfg->p_timer->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    uint16_t delay = delay_us;

    /* Start timer*/
    p_ctrl->p_cfg->p_timer->p_api->start(g_timer_ctrl);
    p_ctrl->tick = 0U;
    while (p_ctrl->tick < delay)
    {
        ;
    }

    /* Stop timer*/
    p_ctrl->p_cfg->p_timer->p_api->stop(g_timer_ctrl);
}

/*******************************************************************************************************************//**
 * Set pin level
 * This function is used to set pin level
 *
 * @param[in] pin            Select pin
 * @param[in] level          Set level
 **********************************************************************************************************************/
static void rm_setportpin (bsp_io_port_pin_t pin, bsp_io_level_t level)
{
    /* Enable access pin */
    R_BSP_PinAccessEnable();

    /* Configured and write to pin */
    R_BSP_PinCfg(pin, IOPORT_CFG_PORT_DIRECTION_OUTPUT); /* PRQA S 4424 # Required R-10.3 */
    R_BSP_PinWrite(pin, level);

    /* Disable access pin */
    R_BSP_PinAccessDisable();
}

/*******************************************************************************************************************//**
 * Process function enable
 * This function is called to process function enable register
 *
 * @param[in] p_ctrl       Pointer to control block.
 * @param[in] function     Select function to enable/disable.
 * @param[in] status       Select function static.
 *
 * @retval FSP_SUCCESS              RGBIC successfully configured.
 * @retval FSP_ERR_ABORTED          Transmit/receive is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_handle_function_enable (rgbic_ctrl_t * const    p_ctrl,
                                            rgbic_function_enable_t function,
                                            rgbic_mode_status_t     status)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t                 tx_data[2]      = {RGBIC_FUNCTION_ENABLE, RGBIC_ZERO_BYTE}; /* PRQA S 4424 # Required R-10.3 */

    /* Read data of FUNCTION ENABLE register */
    err = rm_rgbic_read(p_instance_ctrl, &tx_data[0], &tx_data[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check status then set enable/disable function */
    if (RGBIC_SET_TO_ZERO == status)
    {
        tx_data[1] &= ~((uint8_t) function);
    }
    else
    {
        tx_data[1] |= ((uint8_t) function);
    }

    /* Perform write to FUNCTION ENABLE register */
    err = rm_rgbic_write(p_instance_ctrl, &tx_data[0], RGBIC_TWO_BYTES);

    return err;
}

/*******************************************************************************************************************//**
 * Perform I2C Write
 * This function is called to perform I2C write
 *
 * @param[in] p_ctrl    Pointer to control block.
 * @param[in] p_src     Pointer to source block.
 * @param[in] bytes     Number of bytes to write.
 *
 * @retval FSP_SUCCESS              Transmit successfully.
 * @retval FSP_ERR_ABORTED          Transmit is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_rgbic_write (rgbic_ctrl_t * const p_ctrl, uint8_t * const p_src, uint32_t const bytes)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    p_instance_ctrl->g_rgbic_event = I2C_MASTER_EVENT_ABORTED;
    volatile uint32_t timeout = RGBIC_TIMEOUT_MAX;

    /* Perform write api of I2C */
    err =
        p_instance_ctrl->p_cfg->i2c_master_instance_control->p_api->write((p_instance_ctrl->p_cfg->
                                                                           i2c_master_instance_control
                                                                           ->p_ctrl),
                                                                          p_src,
                                                                          bytes,
                                                                          false);

    /* Check return status of write API */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Wait time for event TX Complete */
    while ((I2C_MASTER_EVENT_TX_COMPLETE != p_instance_ctrl->g_rgbic_event) && (timeout-- > 0)) /* PRQA S 1842, 3387, 3415, 3440 # Required R-10.4, Advisory R-13.3, Required R-13.5, Advisory R-13.3 */
    {
    }

    /* Check the result status */
    FSP_ERROR_RETURN((I2C_MASTER_EVENT_TX_COMPLETE == p_instance_ctrl->g_rgbic_event), FSP_ERR_ABORTED);

    return err;
}

/*******************************************************************************************************************//**
 * Perform I2C Read
 * This function is called to perform I2C Read
 *
 * @param[in] p_ctrl      Pointer to control block.
 * @param[in] p_address   Pointer to address block.
 * @param[in] p_dest      Pointer to destination block.
 *
 * @retval FSP_SUCCESS              Transmit successfully.
 * @retval FSP_ERR_ABORTED          Transmit is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_rgbic_read (rgbic_ctrl_t * const p_ctrl, uint8_t * const p_address, uint8_t * const p_dest)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    p_instance_ctrl->g_rgbic_event = I2C_MASTER_EVENT_ABORTED;
    volatile uint32_t timeout = RGBIC_TIMEOUT_MAX;

    /* Perform write api of I2C */
    err =
        p_instance_ctrl->p_cfg->i2c_master_instance_control->p_api->write((p_instance_ctrl->p_cfg->
                                                                           i2c_master_instance_control
                                                                           ->p_ctrl),
                                                                          p_address,
                                                                          RGBIC_ONE_BYTE,
                                                                          true);

    /* Check return status of write API */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    timeout = RGBIC_TIMEOUT_MAX;

    /* Wait time for event TX Complete */
    while ((I2C_MASTER_EVENT_TX_COMPLETE != p_instance_ctrl->g_rgbic_event) && (timeout-- > 0)) /* PRQA S 1842, 3387, 3415, 3440 # Required R-10.4, Advisory R-13.3, Required R-13.5, Advisory R-13.3 */
    {
    }

    /* Check the result status */
    FSP_ERROR_RETURN((I2C_MASTER_EVENT_TX_COMPLETE == p_instance_ctrl->g_rgbic_event), FSP_ERR_ABORTED);

    /* Perform read api of I2C */
    err =
        p_instance_ctrl->p_cfg->i2c_master_instance_control->p_api->read((p_instance_ctrl->p_cfg->
                                                                          i2c_master_instance_control
                                                                          ->p_ctrl),
                                                                         p_dest,
                                                                         RGBIC_ONE_BYTE,
                                                                         false);

    /* Check return status of write API */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_instance_ctrl->g_rgbic_event = I2C_MASTER_EVENT_ABORTED;
    timeout = RGBIC_TIMEOUT_MAX;

    /* Wait time for event TX Complete */
    while ((I2C_MASTER_EVENT_RX_COMPLETE != p_instance_ctrl->g_rgbic_event) && (timeout-- > 0)) /* PRQA S 1842, 3387, 3415, 3440 # Required R-10.4, Advisory R-13.3, Required R-13.5, Advisory R-13.3 */
    {
    }

    /* Check the result status */
    FSP_ERROR_RETURN((I2C_MASTER_EVENT_RX_COMPLETE == p_instance_ctrl->g_rgbic_event), FSP_ERR_ABORTED);

    return err;
}

/*******************************************************************************************************************//**
 * Process clock control register
 * This function is called to process initialization status for clock control
 *
 * @param[in] p_ctrl  Pointer to control block.
 *
 * @retval FSP_SUCCESS              Transmit successfully.
 * @retval FSP_ERR_ABORTED          Transmit is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_handle_clock_control (rgbic_ctrl_t * const p_ctrl)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */
    rgbic_extended_cfg_t  * p_extend        =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                              (rgbic_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint8_t tx_data[2]        = {RGBIC_CLK_CONTROLLER, 0U};                                              /* PRQA S 4424 # Required R-10.3 */
    uint8_t adc_sample_period = 0x00U;
    uint8_t adc_ref_sel       = 0x00U;

    /* Get clock control register value from configuration */
    adc_sample_period =
        (uint8_t) (p_extend->clk_ctrl.adc_sam_period << RGBIC_SHIFT_TWO_BIT);
    adc_ref_sel = p_extend->clk_ctrl.adc_ref_sel;

    /* Merge all bit of clock control register to be write */
    tx_data[1] = adc_sample_period | adc_ref_sel;

    /* Perform write to RGBIC_CLK_CONTROLLER */
    err = rm_rgbic_write(p_instance_ctrl, &tx_data[0], RGBIC_TWO_BYTES);

    return err;
}

/*******************************************************************************************************************//**
 * Process ADC configuration 1
 * This function is called to process initialization status for ADC configuration 1
 *
 * @param[in] p_ctrl  Pointer to control block.
 *
 * @retval FSP_SUCCESS              Transmit successfully.
 * @retval FSP_ERR_ABORTED          Transmit is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_handle_adc_cfg1 (rgbic_ctrl_t * const p_ctrl)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */
    rgbic_extended_cfg_t  * p_extend        =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                              (rgbic_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */
    uint8_t tx_data[2]        = {RGBIC_ADC_CONFIGURATION1, 0U};                                          /* PRQA S 4424 # Required R-10.3 */
    uint8_t ledx_sample       = 0x00U;
    uint8_t optical_enable    = 0x00U;
    uint8_t dual_green_status = 0x00U;
    uint8_t dual_green_config = 0x00U;

    /* Get ADC Configuration 1 register value from configuration */
    ledx_sample = (uint8_t) (p_extend->adc_configuration1.ledx_sample_enable <<
                             RGBIC_SHIFT_FOUR_BIT);
    optical_enable = (uint8_t) (p_extend->adc_configuration1.optical_loop <<
                                RGBIC_SHIFT_THREE_BIT);
    dual_green_status = (uint8_t) (p_extend->adc_configuration1.dual_green_gain <<
                                   RGBIC_SHIFT_TWO_BIT);
    dual_green_config = p_extend->adc_configuration1.dual_green_cfg;

    /* Merge all bit of ADC Configuration 1 register to be write */
    tx_data[1] = (ledx_sample | optical_enable | dual_green_status |
                  dual_green_config);

    /* Perform write to RGBIC_ADC_CONFIGURATION1 */
    err = rm_rgbic_write(p_instance_ctrl, &tx_data[0], RGBIC_TWO_BYTES);

    return err;
}

/*******************************************************************************************************************//**
 * Process ADC configuration 2
 * This function is called to process initialization status for ADC configuration 2
 *
 * @param[in] p_ctrl  Pointer to control block.
 *
 * @retval FSP_SUCCESS              Transmit successfully.
 * @retval FSP_ERR_ABORTED          Transmit is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_handle_adc_cfg2 (rgbic_ctrl_t * const p_ctrl)
{
    fsp_err_t               err             = FSP_SUCCESS;
    rgbic_instance_ctrl_t * p_instance_ctrl = (rgbic_instance_ctrl_t *) p_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */
    rgbic_extended_cfg_t  * p_extend        =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                              (rgbic_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */
    uint8_t tx_data[2]   = {RGBIC_ADC_CONFIGURATION2, 0U};                                               /* PRQA S 4424 # Required R-10.3 */
    uint8_t adc_delay    = 0x00U;
    uint8_t frame_sample = 0x00U;

    /* Get ADC Configuration 2 register value from configuration */
    adc_delay = (uint8_t) (p_extend->adc_configuration2.adc_delay_sample <<
                           RGBIC_SHIFT_FOUR_BIT);
    frame_sample = p_extend->adc_configuration2.frame_sample;

    /* Merge all bit of ADC Configuration 2 register to be write */
    tx_data[1] = (adc_delay | frame_sample);

    /* Perform write to RGBIC_ADC_CONFIGURATION2 */
    err = rm_rgbic_write(p_instance_ctrl, &tx_data[0], RGBIC_TWO_BYTES);

    return err;
}
