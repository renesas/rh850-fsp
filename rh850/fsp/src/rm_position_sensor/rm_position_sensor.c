/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_position_sensor.h"        /* PRQA S 0380 # DP_MSR_D-1.1_C99 & DP_MSR_D-1.1_C11 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define POSITION_SENSOR_CONTROL_OPEN                  (0x53454E53U)
#define POSITION_SENSOR_CONTROL_PM_MODE               (0x4F434F52U)
#define POSITION_SENSOR_I2C_TRANSACTION_BUSY_DELAY    (0xFFFF0U)
#define POSITION_SENSOR_WAIT_FOR_COMPLETE(p_ctrl, i2c_event, timeout_ms)         \
    while (((i2c_event) != (p_ctrl)->i2c_callback_event) && ((timeout_ms) > 0U)) \
    {                                                                            \
        (timeout_ms)--;                                                          \
    }                                                                            \
    (timeout_ms) = POSITION_SENSOR_I2C_TRANSACTION_BUSY_DELAY;                   \
    while (((timeout_ms) > 0U))                                                  \
    {                                                                            \
        (timeout_ms)--;                                                          \
    }                                                                            \


/* Magic Number*/
/* PRQA S 3472 ++ # Advisory D-4.9 */
#define POSITION_SENSOR_SET_BIT(data, bit, val) \
    (data) = (uint8_t) (((data) & (uint8_t) (~(1U << ((bit))))) | (((uint8_t) (val) & 0x1U) << ((bit))))

/* PRQA S 3472 -- */

#define POSITION_SENSOR_GET_BIT(data, bit)          (((data) >> (bit)) & 0x1U) /* PRQA S 3472 # DP_MSR_D-4.9_UC1 */

/* PRQA S 3472 ++ # Advisory D-4.9 */
#define POSITION_SENSOR_BIGENDIAN23BYTE(p_bytes)    ((((uint32_t) (p_bytes)[2]) << 16) | \
                                                     (((uint32_t) (p_bytes)[1]) << 8) | ((uint32_t) (p_bytes)[0]))

/* PRQA S 3472 -- */

#define POSITION_SENSOR_BIGENDIAN16BYTE(p_bytes)    ((((uint32_t) (p_bytes)[1]) << 8) | ((uint32_t) (p_bytes)[0])) /* PRQA S 3472 # DP_MSR_D-4.9_UC1 */
#define POSITION_SENSROR_LZ_REG_COUNT                    (24)
#define POSITION_SENSROR_NVM_REG_COUNT                   (29)
#define POSITION_SENSROR_DATA_NUMBER_SIX                 (6)
#define POSITION_SENSROR_DATA_NUMBER_THREE               (3)
#define POSITION_SENSROR_INITIALIZE_DATA                 (0)
#define POSITION_SENSOR_PM_MODE                          (0x00CA)
#define POSITION_SENSOR_FIELD_WIDTH                      (0x1U)
#define POSITION_SENSOR_TRAP_POS                         (0U)
#define POSITION_SENSOR_OUTPUT_DRIVER_UART_POS           (12U)
#define POSITION_SENSOR_ADAPT_POS                        (7U)
#define POSITION_SENSOR_ADAPT_WIDTH                      (0x1U)
#define POSITION_SENSOR_PWM_PRESCALER_POS                (8U)
#define POSITION_SENSOR_PWMO_FREQ_POS                    (5U)
#define POSITION_SENSOR_PWMO_MODE_POS                    (4U)
#define POSITION_SENSOR_PWMO_POL_SEL_POS                 (3U)
#define POSITION_SENSOR_PWMO_RES_SEL_POS                 (2U)
#define POSITION_SENSOR_PWM_DIAG_CFG_POS                 (0U)
#define POSITION_SENSOR_PWM_PRESCALER_WIDTH              (0x3U)
#define POSITION_SENSOR_PWMO_FREQ_WIDTH                  (0x7U)
#define POSITION_SENSOR_PWMO_MODE_WIDTH                  (0x1U)
#define POSITION_SENSOR_PWMO_POL_SEL_WIDTH               (0x1U)
#define POSITION_SENSOR_PWMO_RES_SEL_WIDTH               (0x1U)
#define POSITION_SENSOR_PWM_DIAG_CFG_WIDTH               (0x3U)
#define POSITION_SENSOR_TICK_PRESCALE_POS                (5U)
#define POSITION_SENSOR_SP_CFG_POS                       (1U)
#define POSITION_SENSOR_TICK_PRESCALE_WIDTH              (0x7FFU)
#define POSITION_SENSOR_SP_CFG_WIDTH                     (0x7U)
#define POSITION_SENSOR_CRC_CALC_SEL_POS                 (15U)
#define POSITION_SENSOR_PAUSE_TICKS_POS                  (5U)
#define POSITION_SENSOR_PAUSE_CFG_POS                    (3U)
#define POSITION_SENSOR_CRC_CALC_SEL_WIDTH               (0x1U)
#define POSITION_SENSOR_PAUSE_TICKS_WIDTH                (0x3FFU)
#define POSITION_SENSOR_PAUSE_CFG_WIDTH                  (0x3U)
#define POSITION_SENSOR_CRC_W_STS_NIBB_POS               (11U)
#define POSITION_SENSOR_SP_ITER_SEL_POS                  (10U)
#define POSITION_SENSOR_FST_CHNL_CFG_POS                 (7U)
#define POSITION_SENSOR_POL_SEL_POS                      (5U)
#define POSITION_SENSOR_CRC_W_STS_NIBB_WIDTH             (0x1U)
#define POSITION_SENSOR_SP_ITER_SEL_WIDTH                (0x1U)
#define POSITION_SENSOR_FST_CHNL_CFG_WIDTH               (0x7U)
#define POSITION_SENSOR_POL_SEL_WIDTH                    (0x1U)
#define POSITION_SENSOR_RX_EMC_FILT_CFG_POS              (8U)
#define POSITION_SENSOR_LC_OSCILLATOR_POS                (0U)
#define POSITION_SENSOR_RX_EMC_FILT_CFG_WIDTH            (0x3U)
#define POSITION_SENSOR_LC_OSCILLATOR_WIDTH              (0xFFU)
#define POSITION_SENSOR_FREQUENCY_LOWER_POS              (0U)
#define POSITION_SENSOR_FREQUENCY_LOWER_WIDTH            (0xFFFU)
#define POSITION_SENSOR_FREQUENCY_UPPER_POS              (0U)
#define POSITION_SENSOR_FREQUENCY_UPPER_WIDTH            (0xFFFU)
#define POSITION_SENSOR_FDT_CFG_POS                      (14U)
#define POSITION_SENSOR_VDD_CFG_POS                      (9U)
#define POSITION_SENSOR_CYBER_LOCK_POS                   (7U)
#define POSITION_SENSOR_OUTPUT_CFG_POS                   (0U)
#define POSITION_SENSOR_FDT_CFG_WIDTH                    (0x1U)
#define POSITION_SENSOR_VDD_CFG_WIDTH                    (0x1U)
#define POSITION_SENSOR_CYBER_LOCK_WIDTH                 (0x3U)
#define POSITION_SENSOR_OUTPUT_CFG_WIDTH                 (0xFU)
#define POSITION_SENSOR_MSC_FILT_COIL1_POS               (14U)
#define POSITION_SENSOR_MSC_COIL1_EN_POS                 (13U)
#define POSITION_SENSOR_ANGLE1_INIT_GAIN_POS             (1U)
#define POSITION_SENSOR_ANGLE1_AGC_EN_POS                (0U)
#define POSITION_SENSOR_MSC_FILT_COIL1_WIDTH             (0x3U)
#define POSITION_SENSOR_MSC_COIL1_EN_WIDTH               (0x1U)
#define POSITION_SENSOR_ANGLE1_INIT_GAIN_WIDTH           (0x1FU)
#define POSITION_SENSOR_ANGLE1_AGC_EN_WIDTH              (0x1U)
#define POSITION_SENSOR_OFFSET_COS_POS                   (8U)
#define POSITION_SENSOR_OFFSET_SIN_POS                   (0U)
#define POSITION_SENSOR_OFFSET_COS_WIDTH                 (0xFFU)
#define POSITION_SENSOR_OFFSET_SIN_WIDTH                 (0xFFU)
#define POSITION_SENSOR_MSC_ULMT_OFFS_PC_POS             (4U)
#define POSITION_SENSOR_MSC_LLMT_OFFS_PC_POS             (0U)
#define POSITION_SENSOR_MSC_ULMT_OFFS_PC_WIDTH           (0xFU)
#define POSITION_SENSOR_MSC_LLMT_OFFS_PC_WIDTH           (0xFU)
#define POSITION_SENSOR_ANGLE_HYST_POS                   (13U)
#define POSITION_SENSOR_LIN_CFG_POS                      (8U)
#define POSITION_SENSOR_ANGLE_HYST_WIDTH                 (0x7U)
#define POSITION_SENSOR_LIN_CFG_WIDTH                    (0x1FU)
#define POSITION_SENSOR_ANGLE1_AUTO_COMP_POS             (11U)
#define POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_POS      (9U)
#define POSITION_SENSOR_ANGLE1_DIRECTION_POS             (8U)
#define POSITION_SENSOR_ANGLE1_FILTER_EN_POS             (7U)
#define POSITION_SENSOR_ANGLE1_FILTER_DEPTH_POS          (4U)
#define POSITION_SENSOR_LIN_COEFF_Y_360_POS              (2U)
#define POSITION_SENSOR_LIN_COEFF_Y_0_POS                (1U)
#define POSITION_SENSOR_DCLAMP_PC_DIS_POS                (0U)
#define POSITION_SENSOR_ANGLE1_AUTO_COMP_WIDTH           (0x3U)
#define POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_WIDTH    (0x3U)
#define POSITION_SENSOR_ANGLE1_DIRECTION_WIDTH           (0x1U)
#define POSITION_SENSOR_ANGLE1_FILTER_EN_WIDTH           (0x1U)
#define POSITION_SENSOR_ANGLE1_FILTER_DEPTH_WIDTH        (0x7U)
#define POSITION_SENSOR_LIN_COEFF_Y_360_WIDTH            (0x1U)
#define POSITION_SENSOR_LIN_COEFF_Y_0_WIDTH              (0x1U)
#define POSITION_SENSOR_DCLAMP_PC_DIS_WIDTH              (0x1U)
#define POSITION_SENSOR_MAGN1_RPL_LIM_POS                (11U)
#define POSITION_SENSOR_MAGN1_RPL_EN_POS                 (10U)
#define POSITION_SENSOR_MAGN1_RPL_LIM_WIDTH              (0x3U)
#define POSITION_SENSOR_MAGN1_RPL_EN_WIDTH               (0x1U)
#define POSITION_SENSOR_COEFF_SIN_POS                    (0U)
#define POSITION_SENSOR_COEFF_SIN_WIDTH                  (0x7FFFU)
#define POSITION_SENSOR_COEFF_COS_POS                    (0U)
#define POSITION_SENSOR_COEFF_COS_WIDTH                  (0x7FFFU)
#define POSITION_SENSOR_ANGLE1_EN_STRAP_POS              (13U)
#define POSITION_SENSOR_ANGLE1_STRAP_SRC_POS             (12U)
#define POSITION_SENSOR_ANGLE1_WIDTH_POS                 (0U) /* PRQA S 1534 # DP_MSR_R-2.5_UC1 */
#define POSITION_SENSOR_SLAVE_ADDR_POS                   (1U)
#define POSITION_SENSOR_SLAVE_ADDR_WIDTH                 (0x7FU)
#define POSITION_SENSOR_ANGLE1_EN_STRAP_WIDTH            (0x1U)
#define POSITION_SENSOR_ANGLE1_STRAP_SRC_WIDTH           (0x1U)
#define POSITION_SENSOR_ANGLE1_WIDTH_WIDTH               (0x0FFFU)
#define POSITION_SENSOR_CLAMP_LEVEL_HIGH_POS             (0U)
#define POSITION_SENSOR_CLAMP_LEVEL_HIGH_WIDTH           (0xFFFU)
#define POSITION_SENSOR_CLAMP_LEVEL_LOW_POS              (0U)
#define POSITION_SENSOR_CLAMP_LEVEL_LOW_WIDTH            (0xFFFU)
#define POSITION_SENSOR_PRA_HIGH_POS                     (0U)
#define POSITION_SENSOR_PRA_HIGH_WIDTH                   (0xFFFU)
#define POSITION_SENSOR_PRA_LOW_POS                      (0U)
#define POSITION_SENSOR_PRA_LOW_WIDTH                    (0xFFFU)
#define POSITION_SENSOR_OUTPUT_DRIVER_I2C_POS            (13U)
#define POSITION_SENSOR_E_OUT2_DIS_UA_POS                (9U)
#define POSITION_SENSOR_AOUT_BIAS_SET_POS                (7U)
#define POSITION_SENSOR_DAC_FILT_CTRL_POS                (5U)
#define POSITION_SENSOR_OUTPUT_DRIVER_I2C_WIDTH          (0x1U)
#define POSITION_SENSOR_E_OUT2_DIS_UA_WIDTH              (0x3U)
#define POSITION_SENSOR_AOUT_BIAS_SET_WIDTH              (0x3U)
#define POSITION_SENSOR_DAC_FILT_CTRL_WIDTH              (0x3U)
#define POSITION_SENSOR_MAGNITUDE_UPPER_LIMIT_POS        (0U)
#define POSITION_SENSOR_MAGNITUDE_UPPER_LIMIT_WIDTH      (0x3FFFU)
#define POSITION_SENSOR_MAGNITUDE_LOWER_LIMIT_POS        (0U)
#define POSITION_SENSOR_MAGNITUDE_LOWER_LIMIT_WIDTH      (0x3FFFU)
#define POSITION_SENSOR_CUST_ID0_POS                     (0U) /* PRQA S 1534 # DP_MSR_R-2.5_UC1 */
#define POSITION_SENSOR_CUST_ID0_WIDTH                   (0xFFFFU)
#define POSITION_SENSOR_CUST_ID1_POS                     (0U) /* PRQA S 1534 # DP_MSR_R-2.5_UC1 */
#define POSITION_SENSOR_CUST_ID1_WIDTH                   (0xFFFFU)
#define POSITION_SENSOR_CUST_ID2_POS                     (0U) /* PRQA S 1534 # DP_MSR_R-2.5_UC1 */
#define POSITION_SENSOR_CUST_ID2_WIDTH                   (0xFFFFU)
#define POSITION_SENSOR_ANGLE1_SHIFT                     (2U)
#define POSITION_SENSOR_ANGLE1_MASK                      (0x0FFFU)
#define POSITION_SENSOR_ANGLE1_FULL_SCALE                (0x1000U)
#define POSITION_SENSOR_RESET                            (0U)
#define POSITION_SENSOR_MASK_12BIT                       (0x0FFFU)
#define POSITION_SENSOR_MASK_4BIT                        (0x000FU)
#define POSITION_SENSOR_MASK_8BIT                        (0x00FFU)
#define POSITION_SENSOR_SHIFT_0                          (0U) /* PRQA S 1534 # DP_MSR_R-2.5_UC1 */
#define POSITION_SENSOR_SHIFT_4                          (4U)
#define POSITION_SENSOR_SHIFT_8                          (8U)
#define POSITION_SENSOR_SHIFT_12                         (12U)
#define POSITION_SENSOR_CRC_POLY                         (0x05U)
#define POSITION_SENSOR_CRC_INIT                         (0x11U)
#define POSITION_SENSOR_CRC_BITLEN                       (29U)
#define POSITION_SENSOR_CRC_WIDTH                        (5U)
#define POSITION_SENSOR_CRC_MASK_5BIT                    (0x1FU)
#define POSITION_SENSOR_CRC_SHIFT_LEFT                   (5U)
#define POSITION_SENSOR_SLAVE_ADR_MASK                   (0x7F)
#define POSITION_SENSOR_DATA_CRC_POLY                    (0x05U)
#define POSITION_SENSOR_DATA_CRC_INIT                    (0x11U)
#define POSITION_SENSOR_DATA_CRC_BITLEN                  (21U)
#define POSITION_SENSOR_DATA_CRC_WIDTH                   (5U)
#define POSITION_SENSOR_DATA_CRC_MASK_5BIT               (0x1FU)
#define POSITION_SENSOR_DATA_CRC_SHIFT_LEFT              (5U)
#define POSITION_SENSOR_CMD_CRC_POLY                     (0x05U)
#define POSITION_SENSOR_CMD_CRC_INIT                     (0x11U)
#define POSITION_SENSOR_CMD_CRC_BITLEN                   (29U)
#define POSITION_SENSOR_CMD_CRC_WIDTH                    (5U)
#define POSITION_SENSOR_CMD_CRC_MASK_5BIT                (0x1FU)
#define POSITION_SENSOR_CMD_CRC_SHIFT_LEFT               (5U)
#define POSITION_SENSOR_USRCRC_POLY                      (0x080FU)
#define POSITION_SENSOR_USRCRC_SEED                      (0x0FFFU)
#define POSITION_SENSOR_USRCRC_MSB                       (11U)
#define POSITION_SENSOR_USRCRC_MASK                      (0x0FFFU)
#define POSITION_SENSOR_USRCRC_DATA_BITS                 (16U)
#define POSITION_SENSOR_NVM_USER_FIRST_ADDR              (0x0000U)
#define POSITION_SENSOR_NVM_USER_LAST_ADDR               (0x008CU)
#define POSITION_SENSOR_REG_ADDR_STEP                    (2U)
#define POSITION_SENSOR_NVM_WRITE_WAIT_MS                (6U)
#define POSITION_SENSOR_PM_ENTRY_WAIT_MS                 (10U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_write(position_sensor_ctrl_t * const p_api_ctrl,
                                          const uint8_t * const          p_src,
                                          uint32_t const                 bytes,
                                          bool const                     restart);
static fsp_err_t rm_position_sensor_read(position_sensor_ctrl_t * const p_api_ctrl,
                                         uint8_t * const                p_reg,
                                         const uint8_t * const          p_src);
void            rm_iic_master_position_sensor_callback(i2c_master_callback_args_t * p_args);
static uint32_t rm_position_sensor_cal_crc(uint32_t      data,
                                           const uint8_t polynomial,
                                           const uint8_t seed,
                                           const uint8_t dataWidth,
                                           const uint8_t crcWidth);
static fsp_err_t rm_position_sensor_write_register(position_sensor_ctrl_t * const p_api_ctrl,
                                                   uint16_t                       address,
                                                   uint16_t                       value);

static fsp_err_t rm_position_sensor_read_register(position_sensor_ctrl_t * const p_api_ctrl,
                                                  uint16_t                       address,
                                                  uint16_t                     * p_value);
static fsp_err_t rm_position_sensor_write_nvm_register(position_sensor_ctrl_t * const p_api_ctrl,
                                                       uint16_t                       address,
                                                       uint16_t                       value);
static uint16_t  rm_position_sensor_cal_usrcrc(uint16_t crc, uint16_t data);
static fsp_err_t rm_position_sensor_update_usrcrc(position_sensor_ctrl_t * const p_api_ctrl);
static fsp_err_t rm_position_sensor_set_zero_position(position_sensor_ctrl_t * const p_api_ctrl);
static fsp_err_t rm_position_sensor_set_lin_cfg(position_sensor_ctrl_t * const p_api_ctrl,
                                                position_sensor_lin_cfg_t      lin_cfg);
static fsp_err_t rm_position_sensor_set_angle_hyst(position_sensor_ctrl_t * const p_api_ctrl,
                                                   position_sensor_angle_hyst_t   angle_hyst);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
position_sensor_api_t const g_position_sensor_api =           /* PRQA S 1502 # DP_MSR_R-2.8_UC1 */
{
    .open             = RM_POSITION_SENSOR_Open,              /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .close            = RM_POSITION_SENSOR_Close,             /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .write            = RM_POSITION_SENSOR_PerformI2CWrite,   /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .read             = RM_POSITION_SENSOR_PerformI2CRead,    /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .nvmCfgSet        = RM_POSITION_SENSOR_NVM_Configuration, /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .positionRead     = RM_POSITION_SENSOR_ReadPosition,      /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .zeroPositionSet  = RM_POSITION_SENSOR_SetZeroPosition,   /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .linearizationSet = RM_POSITION_SENSOR_SetLinearization,  /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
};

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* Set up register for NVM Configuration */
const uint16_t g_position_sensor_ctrl_nvm_reg_address[POSITION_SENSROR_NVM_NUM_REGS] =                           /* PRQA S 1514 # DP_MSR_R-8.7_UC1 */
{
    SENSOR_CTRL_REG_IO_CFG0,              SENSOR_CTRL_REG_IO_CFG1, SENSOR_CTRL_REG_PWMIO_CFG,                    /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_SENT_CFG0,                                                                                   /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_SENT_CFG1,            SENSOR_CTRL_REG_SENT_CFG2, SENSOR_CTRL_REG_LC_OSC_CFG,                 /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LC_OSC_FRQ_LL,                                                                               /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LC_OSC_FRQ_UL,        SENSOR_CTRL_REG_SYS_CFG0, SENSOR_CTRL_REG_ANGLE1_AGC,                  /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_ANGLE1_COIL_OFFS,     SENSOR_CTRL_REG_AGC_MSC_CFG, SENSOR_CTRL_REG_DATA_PATH_CTRL0,          /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_DATA_PATH_CTRL1,      SENSOR_CTRL_REG_DATA_PATH_CTRL2, SENSOR_CTRL_REG_AMPL_CORR_SIN_ANGLE1, /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_AMPL_CORR_COS_ANGLE1, SENSOR_CTRL_REG_ZERO_POS_ANGLE1,                                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_AOUT_DIGOUT_CFG0,     SENSOR_CTRL_REG_AOUT_CFG1, SENSOR_CTRL_REG_PRA_HIGH,                   /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_PRA_LOW,                                                                                     /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_AFE_ADC_HK_CFG,       SENSOR_CTRL_REG_AFE_REF_MAGN_UL, SENSOR_CTRL_REG_AFE_REF_MAGN_LL,      /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_CUST_ID0,             SENSOR_CTRL_REG_CUST_ID1, SENSOR_CTRL_REG_CUST_ID2                     /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
};

/* Set up register for Linearization */
const uint16_t g_position_sensor_ctrl_linearization_reg_address[POSITION_SENSROR_LZ_NUM_REGS] =                  /* PRQA S 1514 # DP_MSR_R-8.7_UC1 */
{
    /* X register addresses */
    SENSOR_CTRL_REG_LIN_X01_X02, SENSOR_CTRL_REG_LIN_X02_X03, SENSOR_CTRL_REG_LIN_X03_X04,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LIN_X05_X06, SENSOR_CTRL_REG_LIN_X06_X07, SENSOR_CTRL_REG_LIN_X07_X08,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LIN_X09_X10, SENSOR_CTRL_REG_LIN_X10_X11, SENSOR_CTRL_REG_LIN_X11_X12,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LIN_X13_X14, SENSOR_CTRL_REG_LIN_X14_X15, SENSOR_CTRL_REG_LIN_X15_X16,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */

    /* Y register addresses */
    SENSOR_CTRL_REG_LIN_Y01_Y02, SENSOR_CTRL_REG_LIN_Y02_Y03, SENSOR_CTRL_REG_LIN_Y03_Y04,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LIN_Y05_Y06, SENSOR_CTRL_REG_LIN_Y06_Y07, SENSOR_CTRL_REG_LIN_Y07_Y08,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LIN_Y09_Y10, SENSOR_CTRL_REG_LIN_Y10_Y11, SENSOR_CTRL_REG_LIN_Y11_Y12,                       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    SENSOR_CTRL_REG_LIN_Y13_Y14, SENSOR_CTRL_REG_LIN_Y14_Y15, SENSOR_CTRL_REG_LIN_Y15_Y16                        /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup POSITION_SENSOR
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the POSITION_SENSOR. Implements @ref position_sensor_api_t::open.
 *
 * @retval FSP_SUCCESS              POSITION_SENSOR successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_Open (position_sensor_ctrl_t * const p_api_ctrl, position_sensor_cfg_t const * const p_cfg) /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl;                           /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE

    /* Validate input pointers */
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);

    /* Prevent opening an already opened instance */
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Extract I2C configuration and control structures */
    i2c_master_ctrl_t * p_ctrl_i2c = p_cfg->p_transfer->p_ctrl;
    i2c_master_cfg_t  * p_cfg_i2c  = (i2c_master_cfg_t *) p_cfg->p_transfer->p_cfg; /* PRQA S 0311, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-8.13_UC1 */

    fsp_err_t err = FSP_SUCCESS;

    /* Save user config for later use */
    p_ctrl->p_cfg              = p_cfg;
    p_ctrl->i2c_callback_event = I2C_MASTER_EVENT_ABORTED;

    /* Initialize I2C master device */
    err = p_cfg->p_transfer->p_api->open(p_ctrl_i2c, p_cfg_i2c);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set up I2C callback */
    err = p_cfg->p_transfer->p_api->callbackSet(p_ctrl_i2c, rm_iic_master_position_sensor_callback, p_api_ctrl, NULL); /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Mark instance as opened */
    p_ctrl->open = POSITION_SENSOR_CONTROL_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Closes and configures the POSITION_SENSOR. Implements @ref position_sensor_api_t::close.
 *
 * @retval FSP_SUCCESS              POSITION_SENSOR successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_Close (position_sensor_ctrl_t * const p_api_ctrl)                 /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE

    /* Validate input control structure and ensure it's open */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_ctrl->p_cfg);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Extract I2C control structure */
    i2c_master_ctrl_t * p_ctrl_i2c = p_ctrl->p_cfg->p_transfer->p_ctrl;
    fsp_err_t           err        = FSP_SUCCESS;

    /* Close I2C connection  */
    err = p_ctrl->p_cfg->p_transfer->p_api->close(p_ctrl_i2c);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Mark device as closed */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Performs a write to the I2C device. Implements @ref position_sensor_api_t::write.
 * The caller will be notified when the operation has completed (successfully) by an
 * I2C_MASTER_EVENT_TX_COMPLETE in the callback.
 * @retval  FSP_SUCCESS           Function executed without issue.
 * @retval  FSP_ERR_ASSERTION     p_api_ctrl or p_src is NULL.
 * @retval  FSP_ERR_IN_USE        Bus busy condition. Another transfer was in progress.
 * @retval  FSP_ERR_NOT_OPEN      Handle is not initialized.  Call to initialize the control block.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_PerformI2CWrite (position_sensor_ctrl_t * const p_api_ctrl, /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
                                              const uint8_t * const          p_src,
                                              uint32_t const                 bytes,
                                              bool const                     restart)
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(p_ctrl->open == POSITION_SENSOR_CONTROL_OPEN, FSP_ERR_NOT_OPEN);
#endif

    /*declare local variable*/
    fsp_err_t err_api = FSP_SUCCESS;

    /*Invoke I2C write API to write data of register*/
    err_api = rm_position_sensor_write(p_ctrl, (uint8_t *) p_src, bytes, restart); /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Performs a read to the I2C device. Implements @ref position_sensor_api_t::read.
 * The caller will be notified when the operation has completed (successfully) by an
 * I2C_MASTER_EVENT_TX_COMPLETE and I2C_MASTER_EVENT_RX_COMPLETE in the callback.
 *
 * @retval  FSP_SUCCESS           Function executed without issue.
 * @retval  FSP_ERR_ASSERTION     p_api_ctrl or p_src is NULL.
 * @retval  FSP_ERR_IN_USE        Bus busy condition. Another transfer was in progress.
 * @retval  FSP_ERR_NOT_OPEN      Handle is not initialized.  Call to initialize the control block.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_PerformI2CRead (position_sensor_ctrl_t * const p_api_ctrl,        /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
                                             uint8_t * const                p_reg,
                                             const uint8_t * const          p_src)
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /*declare local variable*/
    fsp_err_t err_api = FSP_SUCCESS;

    /*Invoke I2C read API to read data of register*/
    err_api = rm_position_sensor_read(p_ctrl, p_reg, p_src);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set NVM configuration to register. Implements @ref position_sensor_api_t::nvmCfgSet.
 * The caller will be notified when the operation has completed (successfully) by an
 * I2C_MASTER_EVENT_TX_COMPLETE in the callback.
 * @retval  FSP_SUCCESS           Function executed without issue.
 * @retval  FSP_ERR_ASSERTION     p_api_ctrl or p_src is NULL.
 * @retval  FSP_ERR_IN_USE        Bus busy condition. Another transfer was in progress.
 * @retval  FSP_ERR_NOT_OPEN      Handle is not initialized.  Call to initialize the control block.
 * @retval  FSP_ERR_INVALID_MODE  The sensor did not enter programming mode.
 * @retval  FSP_ERR_ABORTED       The user NVM checksum does not match the calculated value.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_NVM_Configuration (position_sensor_ctrl_t * const p_api_ctrl)     /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(p_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Initialize variable */
    fsp_err_t        err_api = FSP_SUCCESS;
    uint16_t         reg_value[POSITION_SENSROR_NVM_NUM_REGS] = {POSITION_SENSROR_INITIALIZE_DATA};           /* PRQA S 0686 # DP_MSR_R-9.3_UC1 */
    const uint16_t * reg_address = g_position_sensor_ctrl_nvm_reg_address;

    position_sensor_extended_cfg_t * p_extend = ((position_sensor_extended_cfg_t *) p_ctrl->p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* Enter to programming mode */
    err_api = rm_position_sensor_write_register(p_ctrl, SENSOR_CTRL_PM_MODE, POSITION_SENSOR_PM_MODE);        /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Wait for the programming mode entry to complete */
    R_BSP_SoftwareDelay(POSITION_SENSOR_PM_ENTRY_WAIT_MS, BSP_DELAY_UNITS_MILLISECONDS);

    /* Confirm programming mode (a successful read alone is not enough) */
    uint16_t value = 0;
    err_api = rm_position_sensor_read_register(p_ctrl, SENSOR_CTRL_PM_MODE, &value); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    FSP_ERROR_RETURN((uint16_t) POSITION_SENSOR_PM_MODE == value, FSP_ERR_INVALID_MODE);

    /* Collect current register value */
    for (uint16_t i = 0U; i < POSITION_SENSROR_NVM_REG_COUNT; i++) /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        err_api = rm_position_sensor_read_register(p_ctrl, reg_address[i], &reg_value[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    }

    /* Set configuration to register*/
    reg_value[0] &= (uint16_t) ~((POSITION_SENSOR_FIELD_WIDTH << POSITION_SENSOR_OUTPUT_DRIVER_UART_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_SLAVE_ADDR_WIDTH << POSITION_SENSOR_SLAVE_ADDR_POS) |
                                 (POSITION_SENSOR_FIELD_WIDTH << POSITION_SENSOR_TRAP_POS));

    reg_value[0] |=
        (uint16_t) (((p_extend->position_sensor_output_driver_uart & POSITION_SENSOR_FIELD_WIDTH) <<               /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_OUTPUT_DRIVER_UART_POS) |
                    ((p_ctrl->p_cfg->p_transfer->p_cfg->slave & POSITION_SENSOR_SLAVE_ADDR_WIDTH) <<
                     POSITION_SENSOR_SLAVE_ADDR_POS) |
                    ((p_extend->position_sensor_trap & POSITION_SENSOR_FIELD_WIDTH) << POSITION_SENSOR_TRAP_POS)); /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */

    reg_value[1] &= (uint16_t) ~(POSITION_SENSOR_ADAPT_WIDTH << POSITION_SENSOR_ADAPT_POS);
    reg_value[1] |= (uint16_t) ((p_extend->position_sensor_adapt & POSITION_SENSOR_ADAPT_WIDTH) <<                 /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                                POSITION_SENSOR_ADAPT_POS);

    reg_value[2] &= (uint16_t) ~((POSITION_SENSOR_PWM_PRESCALER_WIDTH << POSITION_SENSOR_PWM_PRESCALER_POS) |      /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_PWMO_FREQ_WIDTH << POSITION_SENSOR_PWMO_FREQ_POS) |
                                 (POSITION_SENSOR_PWMO_MODE_WIDTH << POSITION_SENSOR_PWMO_MODE_POS) |
                                 (POSITION_SENSOR_PWMO_POL_SEL_WIDTH << POSITION_SENSOR_PWMO_POL_SEL_POS) |
                                 (POSITION_SENSOR_PWMO_RES_SEL_WIDTH << POSITION_SENSOR_PWMO_RES_SEL_POS) |
                                 (POSITION_SENSOR_PWM_DIAG_CFG_WIDTH << POSITION_SENSOR_PWM_DIAG_CFG_POS));
    reg_value[2] |=
        (uint16_t) (((p_extend->position_sensor_pwm_prescaler & POSITION_SENSOR_PWM_PRESCALER_WIDTH) << /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PWM_PRESCALER_POS) |
                    ((p_extend->position_sensor_pwmo_freq & POSITION_SENSOR_PWMO_FREQ_WIDTH) <<         /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PWMO_FREQ_POS) |
                    ((p_extend->position_sensor_pwmo_mode & POSITION_SENSOR_PWMO_MODE_WIDTH) <<         /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PWMO_MODE_POS) |
                    ((p_extend->position_sensor_pwmo_pol_sel & POSITION_SENSOR_PWMO_POL_SEL_WIDTH) <<   /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PWMO_POL_SEL_POS) |
                    ((p_extend->position_sensor_pwmo_res_sel & POSITION_SENSOR_PWMO_RES_SEL_WIDTH) <<   /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PWMO_RES_SEL_POS) |
                    ((p_extend->position_sensor_pwm_diag_cfg & POSITION_SENSOR_PWM_DIAG_CFG_WIDTH) <<   /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PWM_DIAG_CFG_POS));

    reg_value[3] &= (uint16_t) ~((POSITION_SENSOR_TICK_PRESCALE_WIDTH << POSITION_SENSOR_TICK_PRESCALE_POS) |
                                 (POSITION_SENSOR_SP_CFG_WIDTH << POSITION_SENSOR_SP_CFG_POS));
    reg_value[3] |=
        (uint16_t) (((p_extend->position_sensor_tick_prescale & POSITION_SENSOR_TICK_PRESCALE_WIDTH) <<                 /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_TICK_PRESCALE_POS) |
                    ((p_extend->position_sensor_sp_cfg & POSITION_SENSOR_SP_CFG_WIDTH) << POSITION_SENSOR_SP_CFG_POS)); /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */

    reg_value[4] &= (uint16_t) ~((POSITION_SENSOR_CRC_CALC_SEL_WIDTH << POSITION_SENSOR_CRC_CALC_SEL_POS) |             /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_PAUSE_TICKS_WIDTH << POSITION_SENSOR_PAUSE_TICKS_POS) |
                                 (POSITION_SENSOR_PAUSE_CFG_WIDTH << POSITION_SENSOR_PAUSE_CFG_POS));
    reg_value[4] |=
        (uint16_t) (((p_extend->position_sensor_crc_calc_sel & POSITION_SENSOR_CRC_CALC_SEL_WIDTH) <<                   /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_CRC_CALC_SEL_POS) |                                                                /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */
                    ((p_extend->position_sensor_pause_ticks & POSITION_SENSOR_PAUSE_TICKS_WIDTH) <<
                     POSITION_SENSOR_PAUSE_TICKS_POS) |
                    ((p_extend->position_sensor_pause_cfg & POSITION_SENSOR_PAUSE_CFG_WIDTH) <<                         /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_PAUSE_CFG_POS));

    reg_value[5] &= (uint16_t) ~((POSITION_SENSOR_CRC_W_STS_NIBB_WIDTH << POSITION_SENSOR_CRC_W_STS_NIBB_POS) |         /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_SP_ITER_SEL_WIDTH << POSITION_SENSOR_SP_ITER_SEL_POS) |               /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_FST_CHNL_CFG_WIDTH << POSITION_SENSOR_FST_CHNL_CFG_POS) |
                                 (POSITION_SENSOR_POL_SEL_WIDTH << POSITION_SENSOR_POL_SEL_POS));
    reg_value[5] |=
        (uint16_t) (((p_extend->position_sensor_crc_w_sts_nibb & POSITION_SENSOR_CRC_W_STS_NIBB_WIDTH) <<               /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_CRC_W_STS_NIBB_POS) |
                    ((p_extend->position_sensor_sp_iter_sel & POSITION_SENSOR_SP_ITER_SEL_WIDTH) <<                     /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_SP_ITER_SEL_POS) |
                    ((p_extend->position_sensor_fst_chnl_cfg & POSITION_SENSOR_FST_CHNL_CFG_WIDTH) <<                   /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_FST_CHNL_CFG_POS) |
                    ((p_extend->position_sensor_pol_sel & POSITION_SENSOR_POL_SEL_WIDTH) <<                             /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_POL_SEL_POS));

    reg_value[6] &= (uint16_t) ~((POSITION_SENSOR_RX_EMC_FILT_CFG_WIDTH << POSITION_SENSOR_RX_EMC_FILT_CFG_POS) |       /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_LC_OSCILLATOR_WIDTH << POSITION_SENSOR_LC_OSCILLATOR_POS));
    reg_value[6] |=
        (uint16_t) (((p_extend->position_sensor_rx_emc_filt_cfg & POSITION_SENSOR_RX_EMC_FILT_CFG_WIDTH) <<             /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_RX_EMC_FILT_CFG_POS) |                                                             /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */
                    ((p_extend->position_sensor_lc_oscillator & POSITION_SENSOR_LC_OSCILLATOR_WIDTH) <<
                     POSITION_SENSOR_LC_OSCILLATOR_POS));

    reg_value[7] &= (uint16_t) ~(POSITION_SENSOR_FREQUENCY_LOWER_WIDTH << POSITION_SENSOR_FREQUENCY_LOWER_POS);
    reg_value[7] |= (uint16_t) ((p_extend->position_sensor_frequency_lower & POSITION_SENSOR_FREQUENCY_LOWER_WIDTH) <<
                                POSITION_SENSOR_FREQUENCY_LOWER_POS);

    reg_value[8] &= (uint16_t) ~(POSITION_SENSOR_FREQUENCY_UPPER_WIDTH << POSITION_SENSOR_FREQUENCY_UPPER_POS);
    reg_value[8] |= (uint16_t) ((p_extend->position_sensor_frequency_upper & POSITION_SENSOR_FREQUENCY_UPPER_WIDTH) <<
                                POSITION_SENSOR_FREQUENCY_UPPER_POS);

    reg_value[9] &= (uint16_t) ~((POSITION_SENSOR_FDT_CFG_WIDTH << POSITION_SENSOR_FDT_CFG_POS) |                /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_VDD_CFG_WIDTH << POSITION_SENSOR_VDD_CFG_POS) |                /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                 (POSITION_SENSOR_CYBER_LOCK_WIDTH << POSITION_SENSOR_CYBER_LOCK_POS) |
                                 (POSITION_SENSOR_OUTPUT_CFG_WIDTH << POSITION_SENSOR_OUTPUT_CFG_POS));
    reg_value[9] |=
        (uint16_t) (((p_extend->position_sensor_fdt_cfg & POSITION_SENSOR_FDT_CFG_WIDTH) <<                      /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_FDT_CFG_POS) |
                    ((p_extend->position_sensor_vdd_cfg & POSITION_SENSOR_VDD_CFG_WIDTH) <<                      /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_VDD_CFG_POS) |
                    ((p_extend->position_sensor_cyber_lock & POSITION_SENSOR_CYBER_LOCK_WIDTH) <<                /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_CYBER_LOCK_POS) |
                    ((p_ctrl->p_cfg->position_sensor_output_cfg & POSITION_SENSOR_OUTPUT_CFG_WIDTH) <<           /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_OUTPUT_CFG_POS));

    reg_value[10] &= (uint16_t) ~((POSITION_SENSOR_MSC_FILT_COIL1_WIDTH << POSITION_SENSOR_MSC_FILT_COIL1_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_MSC_COIL1_EN_WIDTH << POSITION_SENSOR_MSC_COIL1_EN_POS) |     /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_ANGLE1_INIT_GAIN_WIDTH << POSITION_SENSOR_ANGLE1_INIT_GAIN_POS) |
                                  (POSITION_SENSOR_ANGLE1_AGC_EN_WIDTH << POSITION_SENSOR_ANGLE1_AGC_EN_POS));
    reg_value[10] |=
        (uint16_t) (((p_extend->position_sensor_msc_filt_coil1 & POSITION_SENSOR_MSC_FILT_COIL1_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_MSC_FILT_COIL1_POS) |
                    ((p_extend->position_sensor_msc_coil1_en & POSITION_SENSOR_MSC_COIL1_EN_WIDTH) <<            /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_MSC_COIL1_EN_POS) |
                    ((p_extend->position_sensor_angle1_init_gain &                                               /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_ANGLE1_INIT_GAIN_WIDTH) << POSITION_SENSOR_ANGLE1_INIT_GAIN_POS) |
                    ((p_extend->position_sensor_angle1_agc_en & POSITION_SENSOR_ANGLE1_AGC_EN_WIDTH) <<          /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_ANGLE1_AGC_EN_POS));

    reg_value[11] &= (uint16_t) ~((POSITION_SENSOR_OFFSET_COS_WIDTH << POSITION_SENSOR_OFFSET_COS_POS) |         /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_OFFSET_SIN_WIDTH << POSITION_SENSOR_OFFSET_SIN_POS));
    reg_value[11] |=
        (uint16_t) (((p_extend->position_sensor_offset_cos & POSITION_SENSOR_OFFSET_COS_WIDTH) <<
                     POSITION_SENSOR_OFFSET_COS_POS) |
                    ((p_extend->position_sensor_offset_sin & POSITION_SENSOR_OFFSET_SIN_WIDTH) <<
                     POSITION_SENSOR_OFFSET_SIN_POS));

    reg_value[12] &= (uint16_t) ~((POSITION_SENSOR_MSC_ULMT_OFFS_PC_WIDTH << POSITION_SENSOR_MSC_ULMT_OFFS_PC_POS) |
                                  (POSITION_SENSOR_MSC_LLMT_OFFS_PC_WIDTH << POSITION_SENSOR_MSC_LLMT_OFFS_PC_POS));
    reg_value[12] |=
        (uint16_t) (((p_extend->position_sensor_msc_ulmt_offs_pc & POSITION_SENSOR_MSC_ULMT_OFFS_PC_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_MSC_ULMT_OFFS_PC_POS) |
                    ((p_extend->position_sensor_msc_llmt_offs_pc &                                                   /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_MSC_LLMT_OFFS_PC_WIDTH) << POSITION_SENSOR_MSC_LLMT_OFFS_PC_POS));

    reg_value[13] &= (uint16_t) ~((POSITION_SENSOR_ANGLE_HYST_WIDTH << POSITION_SENSOR_ANGLE_HYST_POS) |             /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_LIN_CFG_WIDTH << POSITION_SENSOR_LIN_CFG_POS));                   /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    reg_value[13] |=
        (uint16_t) (((p_extend->position_sensor_angle_hyst & POSITION_SENSOR_ANGLE_HYST_WIDTH) <<                    /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_ANGLE_HYST_POS) |
                    ((p_extend->position_sensor_lin_cfg & POSITION_SENSOR_LIN_CFG_WIDTH) <<                          /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_LIN_CFG_POS));

    reg_value[14] &= (uint16_t) ~((POSITION_SENSOR_ANGLE1_AUTO_COMP_WIDTH << POSITION_SENSOR_ANGLE1_AUTO_COMP_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_WIDTH <<                                  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                   POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_POS) |
                                  (POSITION_SENSOR_ANGLE1_DIRECTION_WIDTH << POSITION_SENSOR_ANGLE1_DIRECTION_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_ANGLE1_FILTER_EN_WIDTH << POSITION_SENSOR_ANGLE1_FILTER_EN_POS) |
                                  (POSITION_SENSOR_ANGLE1_FILTER_DEPTH_WIDTH <<
                                   POSITION_SENSOR_ANGLE1_FILTER_DEPTH_POS) |
                                  (POSITION_SENSOR_LIN_COEFF_Y_360_WIDTH << POSITION_SENSOR_LIN_COEFF_Y_360_POS) |
                                  (POSITION_SENSOR_LIN_COEFF_Y_0_WIDTH << POSITION_SENSOR_LIN_COEFF_Y_0_POS) |
                                  (POSITION_SENSOR_DCLAMP_PC_DIS_WIDTH << POSITION_SENSOR_DCLAMP_PC_DIS_POS));
    reg_value[14] |=
        (uint16_t) (((p_extend->position_sensor_angle1_auto_comp & POSITION_SENSOR_ANGLE1_AUTO_COMP_WIDTH) <<  /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_ANGLE1_AUTO_COMP_POS) |
                    ((p_extend->position_sensor_angle1_auto_comp_filter &                                      /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_WIDTH) << POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_POS) |
                    ((p_extend->position_sensor_angle1_direction &                                             /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_ANGLE1_DIRECTION_WIDTH) << POSITION_SENSOR_ANGLE1_DIRECTION_POS) |
                    ((p_extend->position_sensor_angle1_filter_en &                                             /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_ANGLE1_FILTER_EN_WIDTH) << POSITION_SENSOR_ANGLE1_FILTER_EN_POS) |
                    ((p_extend->position_sensor_angle1_filter_depth &                                          /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_ANGLE1_FILTER_DEPTH_WIDTH) << POSITION_SENSOR_ANGLE1_FILTER_DEPTH_POS) |
                    ((p_extend->position_sensor_lin_coeff_y_360 &                                              /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                      POSITION_SENSOR_LIN_COEFF_Y_360_WIDTH) << POSITION_SENSOR_LIN_COEFF_Y_360_POS) |
                    ((p_extend->position_sensor_lin_coeff_y_0 & POSITION_SENSOR_LIN_COEFF_Y_0_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_LIN_COEFF_Y_0_POS) |
                    ((p_extend->position_sensor_dclamp_pc_dis & POSITION_SENSOR_DCLAMP_PC_DIS_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_DCLAMP_PC_DIS_POS));

    reg_value[15] &= (uint16_t) ~((POSITION_SENSOR_MAGN1_RPL_LIM_WIDTH << POSITION_SENSOR_MAGN1_RPL_LIM_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_MAGN1_RPL_EN_WIDTH << POSITION_SENSOR_MAGN1_RPL_EN_POS));   /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    reg_value[15] |=
        (uint16_t) (((p_extend->position_sensor_magn1_rpl_lim & POSITION_SENSOR_MAGN1_RPL_LIM_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_MAGN1_RPL_LIM_POS) |
                    ((p_extend->position_sensor_magn1_rpl_en & POSITION_SENSOR_MAGN1_RPL_EN_WIDTH) <<          /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_MAGN1_RPL_EN_POS));

    reg_value[16] &= (uint16_t) ~(POSITION_SENSOR_COEFF_SIN_WIDTH << POSITION_SENSOR_COEFF_SIN_POS);
    reg_value[16] |=
        (uint16_t) ((p_extend->position_sensor_coefficient_value_sin & POSITION_SENSOR_COEFF_SIN_WIDTH) <<
                    POSITION_SENSOR_COEFF_SIN_POS);

    reg_value[17] &= (uint16_t) ~(POSITION_SENSOR_COEFF_COS_WIDTH << POSITION_SENSOR_COEFF_COS_POS);
    reg_value[17] |=
        (uint16_t) ((p_extend->position_sensor_coefficient_value_cos & POSITION_SENSOR_COEFF_COS_WIDTH) <<
                    POSITION_SENSOR_COEFF_COS_POS);

    reg_value[18] &= (uint16_t) ~((POSITION_SENSOR_ANGLE1_EN_STRAP_WIDTH << POSITION_SENSOR_ANGLE1_EN_STRAP_POS) |   /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_ANGLE1_STRAP_SRC_WIDTH << POSITION_SENSOR_ANGLE1_STRAP_SRC_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  POSITION_SENSOR_ANGLE1_WIDTH_WIDTH);
    reg_value[18] |=
        (uint16_t) (((p_extend->position_sensor_angle1_en_strap & POSITION_SENSOR_ANGLE1_EN_STRAP_WIDTH) <<          /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_ANGLE1_EN_STRAP_POS) |
                    ((p_extend->position_sensor_angle1_strap_src & POSITION_SENSOR_ANGLE1_STRAP_SRC_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_ANGLE1_STRAP_SRC_POS));

    /*70h*/
    reg_value[19] &= (uint16_t) ~(POSITION_SENSOR_CLAMP_LEVEL_HIGH_WIDTH << POSITION_SENSOR_CLAMP_LEVEL_HIGH_POS);
    reg_value[19] |=
        (uint16_t) ((p_extend->position_sensor_clamp_level_high & POSITION_SENSOR_CLAMP_LEVEL_HIGH_WIDTH) <<
                    POSITION_SENSOR_CLAMP_LEVEL_HIGH_POS);

    reg_value[20] &= (uint16_t) ~(POSITION_SENSOR_CLAMP_LEVEL_LOW_WIDTH << POSITION_SENSOR_CLAMP_LEVEL_LOW_POS);
    reg_value[20] |=
        (uint16_t) ((p_extend->position_sensor_clamp_level_low & POSITION_SENSOR_CLAMP_LEVEL_LOW_WIDTH) <<
                    POSITION_SENSOR_CLAMP_LEVEL_LOW_POS);

    reg_value[21] &= (uint16_t) ~(POSITION_SENSOR_PRA_HIGH_WIDTH << POSITION_SENSOR_PRA_HIGH_POS);
    reg_value[21] |=
        (uint16_t) ((p_extend->position_sensor_pra_high & POSITION_SENSOR_PRA_HIGH_WIDTH) <<
                    POSITION_SENSOR_PRA_HIGH_POS);

    reg_value[22] &= (uint16_t) ~(POSITION_SENSOR_PRA_LOW_WIDTH << POSITION_SENSOR_PRA_LOW_POS);
    reg_value[22] |=
        (uint16_t) ((p_extend->position_sensor_pra_low & POSITION_SENSOR_PRA_LOW_WIDTH) << POSITION_SENSOR_PRA_LOW_POS);

    reg_value[23] &= (uint16_t) ~((POSITION_SENSOR_OUTPUT_DRIVER_I2C_WIDTH << POSITION_SENSOR_OUTPUT_DRIVER_I2C_POS) | /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_E_OUT2_DIS_UA_WIDTH << POSITION_SENSOR_E_OUT2_DIS_UA_POS) |         /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
                                  (POSITION_SENSOR_AOUT_BIAS_SET_WIDTH << POSITION_SENSOR_AOUT_BIAS_SET_POS) |
                                  (POSITION_SENSOR_DAC_FILT_CTRL_WIDTH << POSITION_SENSOR_DAC_FILT_CTRL_POS));
    reg_value[23] |=
        (uint16_t) (((p_extend->position_sensor_output_driver_i2c & POSITION_SENSOR_OUTPUT_DRIVER_I2C_WIDTH) <<        /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_OUTPUT_DRIVER_I2C_POS) |
                    ((p_extend->position_sensor_e_out2_dis_ua & POSITION_SENSOR_E_OUT2_DIS_UA_WIDTH) <<                /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_E_OUT2_DIS_UA_POS) |
                    ((p_extend->position_sensor_aout_bias_set & POSITION_SENSOR_AOUT_BIAS_SET_WIDTH) <<                /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_AOUT_BIAS_SET_POS) |
                    ((p_extend->position_sensor_dac_filt_ctrl & POSITION_SENSOR_DAC_FILT_CTRL_WIDTH) <<                /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
                     POSITION_SENSOR_DAC_FILT_CTRL_POS));

    reg_value[24] &=
        (uint16_t) ~(POSITION_SENSOR_MAGNITUDE_UPPER_LIMIT_WIDTH << POSITION_SENSOR_MAGNITUDE_UPPER_LIMIT_POS);
    reg_value[24] |=
        (uint16_t) ((p_extend->position_sensor_magnutide_upper_limit & POSITION_SENSOR_MAGNITUDE_UPPER_LIMIT_WIDTH) <<
                    POSITION_SENSOR_MAGNITUDE_UPPER_LIMIT_POS);

    reg_value[25] &=
        (uint16_t) ~(POSITION_SENSOR_MAGNITUDE_LOWER_LIMIT_WIDTH << POSITION_SENSOR_MAGNITUDE_LOWER_LIMIT_POS);
    reg_value[25] |=
        (uint16_t) ((p_extend->position_sensor_magnutide_lower_limit & POSITION_SENSOR_MAGNITUDE_LOWER_LIMIT_WIDTH) <<
                    POSITION_SENSOR_MAGNITUDE_LOWER_LIMIT_POS);

    reg_value[26] = (uint16_t) (p_extend->position_sensor_cust_id0 & POSITION_SENSOR_CUST_ID0_WIDTH);

    reg_value[27] = (uint16_t) (p_extend->position_sensor_cust_id1 & POSITION_SENSOR_CUST_ID1_WIDTH);

    reg_value[28] = (uint16_t) (p_extend->position_sensor_cust_id2 & POSITION_SENSOR_CUST_ID2_WIDTH);

    /* Write register */
    for (uint16_t i = 0U; i < POSITION_SENSROR_NVM_REG_COUNT; i++) /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        err_api = rm_position_sensor_write_nvm_register(p_ctrl, reg_address[i], reg_value[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    }

    /* Update the user NVM checksum after the NVM content changed */
    err_api = rm_position_sensor_update_usrcrc(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Mark instance as PM mode */
    p_ctrl->setNVMcfg = POSITION_SENSOR_CONTROL_PM_MODE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read the current position angle and angle gain from the position sensor.
 * Implements @ref position_sensor_api_t::positionRead.
 *
 * @param[in]  p_api_ctrl   Pointer to control block of the position sensor.
 * @param[out] p_angle        Pointer to store the measured angle (in degrees or raw counts depending on configuration).
 * @param[out] p_angle_gain   Pointer to store the angle gain (scaling factor or calibration value).
 *
 * @retval FSP_SUCCESS              Position successfully read.
 * @retval FSP_ERR_NOT_OPEN         Module not opened.
 * @retval FSP_ERR_ASSERTION        Null pointer passed.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_ReadPosition (position_sensor_ctrl_t * const p_api_ctrl,          /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
                                           uint16_t                     * p_angle,
                                           uint16_t                     * p_angle_gain)
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_angle);
    FSP_ASSERT(NULL != p_angle_gain);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    fsp_err_t err_api = FSP_SUCCESS;
    uint16_t  mem_address_value;
    uint16_t  angle1      = 0;
    uint16_t  angle1_gain = 0;

    /*  Read angle1  */
    mem_address_value = SENSOR_CTRL_ANGLE1; /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */

    err_api = rm_position_sensor_read_register(p_ctrl, mem_address_value, &angle1);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    *p_angle = angle1;

    /*  Read angle1_gain  */
    mem_address_value = SENSOR_CTRL_ANGLE1_GAIN; /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */

    err_api = rm_position_sensor_read_register(p_ctrl, mem_address_value, &angle1_gain);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    *p_angle_gain = angle1_gain;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set sensor position to zero. Implements @ref position_sensor_api_t::zeroPositionSet.
 *
 * This function writes to a register in the sensor using the protocol defined 3 byte address and 3 byte data format,
 * each with an appended CRC5 checksum. It must be called after the sensor driver is opened using
 * RM_POSITION_SENSOR_Open().
 *
 * @param[in]  p_api_ctrl   Pointer to the sensor control instance.
 *
 * @retval     FSP_SUCCESS       Register write completed successfully.
 * @retval     FSP_ERR_ASSERTION p_api_ctrl is NULL.
 * @retval     FSP_ERR_NOT_OPEN  The module is not initialized. Call RM_POSITION_SENSOR_Open() first.
 * @retval     FSP_ERR_IN_USE    I2C bus is busy or another transfer is in progress.
 * @retval     FSP_ERR_ABORTED   I2C transaction was aborted or failed.
 * @retval     FSP_ERR_WRITE_FAILED The zero position was not reset.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_SetZeroPosition (position_sensor_ctrl_t * const p_api_ctrl)       /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    fsp_err_t err_api = FSP_SUCCESS;

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_PM_MODE == p_ctrl->setNVMcfg, FSP_ERR_NOT_OPEN);
#endif

    /* Set zero position */
    err_api = rm_position_sensor_set_zero_position(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Update the user NVM checksum after the NVM content changed */
    err_api = rm_position_sensor_update_usrcrc(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return err_api;
}

/*******************************************************************************************************************//**
 * @brief Configure linearization values for the position sensor.
 * Implements @ref position_sensor_api_t::linearizationSet.
 *
 * Disables linearization, sets the zero position, programs the coefficients, then enables linearization.
 *
 * @param[in] p_api_ctrl  Pointer to the control block for this position sensor instance.
 * @param[in] p_value_x    Pointer to an array of X-axis calibration values.
 * @param[in] p_value_y    Pointer to an array of Y-axis calibration values.
 *
 * @retval FSP_SUCCESS              Operation successful.
 * @retval FSP_ERR_ASSERTION        Null pointer passed.
 * @retval FSP_ERR_NOT_OPEN         Module not opened.
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_SetLinearization (position_sensor_ctrl_t * const p_api_ctrl,      /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
                                               uint16_t                     * p_value_x,       /* PRQA S 1330, 3673 # DP_MSR_R-8.3_UC1, DP_MSR_R-8.13_UC1 */
                                               uint16_t                     * p_value_y)       /* PRQA S 1330, 3673 # DP_MSR_R-8.3_UC1, DP_MSR_R-8.13_UC1 */
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_value_x);
    FSP_ASSERT(NULL != p_value_y);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_PM_MODE == p_ctrl->setNVMcfg, FSP_ERR_NOT_OPEN);
#endif

    /* Initialize variable */
    fsp_err_t        err_api = FSP_SUCCESS;
    uint16_t         reg_val[POSITION_SENSROR_LZ_NUM_REGS] = {POSITION_SENSROR_INITIALIZE_DATA}; /* PRQA S 0686 # DP_MSR_R-9.3_UC1 */
    const uint16_t * reg_add = g_position_sensor_ctrl_linearization_reg_address;

    /* Disable linearization */
    err_api = rm_position_sensor_set_lin_cfg(p_ctrl, POSITION_SENSOR_LIN_CFG_DISABLE);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Set zero position */
    err_api = rm_position_sensor_set_zero_position(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Reset linearization register value */
    for (uint16_t i = 0U; i < POSITION_SENSROR_LZ_REG_COUNT; i++)                                   /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        err_api = rm_position_sensor_write_nvm_register(p_ctrl, reg_add[i], POSITION_SENSOR_RESET); /* PRQA S 2053 # Advisory D-4.4 */
        FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    }

    /* Pack X axis linearization values into registers */
    reg_val[0] = (uint16_t) (((p_value_x[1] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                             (p_value_x[0] & POSITION_SENSOR_MASK_12BIT));
    reg_val[1] = (uint16_t) (((p_value_x[2] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                             ((p_value_x[1] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[2] = (uint16_t) (((p_value_x[2] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                             ((p_value_x[3] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    reg_val[3] = (uint16_t) (((p_value_x[5] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                             (p_value_x[4] & POSITION_SENSOR_MASK_12BIT));
    reg_val[4] = (uint16_t) (((p_value_x[6] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                             ((p_value_x[5] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[5] = (uint16_t) (((p_value_x[6] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                             ((p_value_x[7] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    reg_val[6] = (uint16_t) (((p_value_x[9] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                             (p_value_x[8] & POSITION_SENSOR_MASK_12BIT));
    reg_val[7] = (uint16_t) (((p_value_x[10] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                             ((p_value_x[9] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[8] = (uint16_t) (((p_value_x[10] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                             ((p_value_x[11] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    reg_val[9] = (uint16_t) (((p_value_x[13] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                             (p_value_x[12] & POSITION_SENSOR_MASK_12BIT));
    reg_val[10] = (uint16_t) (((p_value_x[14] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                              ((p_value_x[13] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT)); /* PRQA S 2053 # Advisory D-4.4 */
    reg_val[11] = (uint16_t) (((p_value_x[14] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                              ((p_value_x[15] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    /* Pack Y axis linearization values into registers */
    reg_val[12] = (uint16_t) (((p_value_y[1] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                              (p_value_y[0] & POSITION_SENSOR_MASK_12BIT));
    reg_val[13] = (uint16_t) (((p_value_y[2] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                              ((p_value_y[1] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[14] = (uint16_t) (((p_value_y[2] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                              ((p_value_y[3] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    reg_val[15] = (uint16_t) (((p_value_y[5] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                              (p_value_y[4] & POSITION_SENSOR_MASK_12BIT));
    reg_val[16] = (uint16_t) (((p_value_y[6] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                              ((p_value_y[5] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[17] = (uint16_t) (((p_value_y[6] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                              ((p_value_y[7] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    reg_val[18] = (uint16_t) (((p_value_y[9] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                              (p_value_y[8] & POSITION_SENSOR_MASK_12BIT));
    reg_val[19] = (uint16_t) (((p_value_y[10] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                              ((p_value_y[9] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[20] = (uint16_t) (((p_value_y[10] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                              ((p_value_y[11] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    reg_val[21] = (uint16_t) (((p_value_y[13] & POSITION_SENSOR_MASK_4BIT) << POSITION_SENSOR_SHIFT_12) |
                              (p_value_y[12] & POSITION_SENSOR_MASK_12BIT));
    reg_val[22] = (uint16_t) (((p_value_y[14] & POSITION_SENSOR_MASK_8BIT) << POSITION_SENSOR_SHIFT_8) |
                              ((p_value_y[13] >> POSITION_SENSOR_SHIFT_4) & POSITION_SENSOR_MASK_8BIT));
    reg_val[23] = (uint16_t) (((p_value_y[14] >> POSITION_SENSOR_SHIFT_8) & POSITION_SENSOR_MASK_4BIT) |
                              ((p_value_y[15] & POSITION_SENSOR_MASK_12BIT) << POSITION_SENSOR_SHIFT_4));

    /* Write register */
    for (uint16_t i = 0U; i < POSITION_SENSROR_LZ_REG_COUNT; i++) /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        err_api = rm_position_sensor_write_nvm_register(p_ctrl, reg_add[i], reg_val[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    }

    /* Enable linearization */
    err_api = rm_position_sensor_set_lin_cfg(p_ctrl, POSITION_SENSOR_LIN_CFG_16POINT);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Update the user NVM checksum after the NVM content changed */
    err_api = rm_position_sensor_update_usrcrc(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return err_api;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup POSITION_SENSOR)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Write a 16 bit value to a sensor register at the specified address.
 *
 * This function writes to a register in the sensor using the protocol defined 3 byte address and 3 byte data format,
 * each with an appended CRC5 checksum. It must be called after the sensor driver is opened using
 * RM_POSITION_SENSOR_Open().
 *
 * @retval     FSP_SUCCESS       Register write completed successfully.
 * @retval     FSP_ERR_ASSERTION p_api_ctrl is NULL.
 * @retval     FSP_ERR_NOT_OPEN  The module is not initialized. Call RM_POSITION_SENSOR_Open() first.
 * @retval     FSP_ERR_IN_USE    I2C bus is busy or another transfer is in progress.
 * @retval     FSP_ERR_ABORTED   I2C transaction was aborted or failed.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_write_register (position_sensor_ctrl_t * const p_api_ctrl,
                                                    uint16_t                       address,
                                                    uint16_t                       value)
{
    /* Cast the generic control pointer to the specific sensor control instance */
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE

    /* Check for valid control pointer and module open flag */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    fsp_err_t err_api = FSP_SUCCESS;

    /* Prepare I2C write frame with address, data, and device I2C address */
    uint8_t data[POSITION_SENSROR_DATA_NUMBER_SIX] = {POSITION_SENSROR_INITIALIZE_DATA}; /* PRQA S 0686 # DP_MSR_R-9.3_UC1 */

    position_sensor_i2c_write_command_frame_t request_command =                          /* PRQA S 0759 # DP_MSR_R-19.2_UC1 */
    {
        .fields      =
        {
            .REG     = address,
            .devAddr = (uint8_t) (p_ctrl->p_cfg->p_transfer->p_cfg->slave) & (uint8_t) POSITION_SENSOR_SLAVE_ADR_MASK
        }
    };

    position_sensor_i2c_write_data_frame_t request_data = /* PRQA S 0759 # DP_MSR_R-19.2_UC1 */
    {
        .fields      =
        {
            .DATA    = value,
            .devAddr = (uint8_t) (p_ctrl->p_cfg->p_transfer->p_cfg->slave) & (uint8_t) POSITION_SENSOR_SLAVE_ADR_MASK
        }
    };

    /* Calculate 5-bit CRC for the 3-byte command portion */
    uint32_t cmd_crc_input = ((uint32_t) POSITION_SENSOR_BIGENDIAN23BYTE(request_command.cmdData)) << /* PRQA S 3469 # DP_MSR_D-4.9_UC1 */
                             POSITION_SENSOR_CRC_SHIFT_LEFT;
    uint8_t cmd_crc_poly   = POSITION_SENSOR_CRC_POLY;
    uint8_t cmd_crc_init   = POSITION_SENSOR_CRC_INIT;
    uint8_t cmd_crc_bitlen = POSITION_SENSOR_CRC_BITLEN;
    uint8_t cmd_crc_width  = POSITION_SENSOR_CRC_WIDTH;

    data[2] =                          /* PRQA S 4461 # DP_MSR_R-10.3_UC1 */
              rm_position_sensor_cal_crc(cmd_crc_input, cmd_crc_poly, cmd_crc_init, cmd_crc_bitlen,
                                         cmd_crc_width) & POSITION_SENSOR_CRC_MASK_5BIT;

    /* Calculate 5-bit CRC for the 2-byte data portion */
    uint32_t data_crc_input = ((uint32_t) POSITION_SENSOR_BIGENDIAN16BYTE(request_data.dataData)) << /* PRQA S 3469 # DP_MSR_D-4.9_UC1 */
                              POSITION_SENSOR_DATA_CRC_SHIFT_LEFT;
    uint8_t data_crc_poly   = POSITION_SENSOR_DATA_CRC_POLY;
    uint8_t data_crc_init   = POSITION_SENSOR_DATA_CRC_INIT;
    uint8_t data_crc_bitlen = POSITION_SENSOR_DATA_CRC_BITLEN;
    uint8_t data_crc_width  = POSITION_SENSOR_DATA_CRC_WIDTH;

    data[5] =                          /* PRQA S 4461 # DP_MSR_R-10.3_UC1 */
              rm_position_sensor_cal_crc(data_crc_input, data_crc_poly, data_crc_init, data_crc_bitlen,
                                         data_crc_width) & POSITION_SENSOR_DATA_CRC_MASK_5BIT;

    /* Prepare data write to sensor */
    data[0] = request_command.cmdData[1];
    data[1] = request_command.cmdData[0];
    data[3] = request_data.dataData[1];
    data[4] = request_data.dataData[0];

    /* Perform I2C write of the complete 6 byte frame to the sensor */
    err_api = rm_position_sensor_write(p_ctrl, data, POSITION_SENSROR_DATA_NUMBER_SIX, false);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Write a 16 bit value to a sensor NVM register and wait for the NVM programming time.
 *
 * After writing to an NVM register, a programming time of minimum 6 ms is required before a new command can be sent.
 *
 * @retval     FSP_SUCCESS       Register write completed successfully.
 * @retval     Other             Error code returned by rm_position_sensor_write_register().
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_write_nvm_register (position_sensor_ctrl_t * const p_api_ctrl,
                                                        uint16_t                       address,
                                                        uint16_t                       value)
{
    /* Write the NVM register */
    fsp_err_t err_api = rm_position_sensor_write_register(p_api_ctrl, address, value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Wait for the NVM programming time before the next command can be sent */
    R_BSP_SoftwareDelay(POSITION_SENSOR_NVM_WRITE_WAIT_MS, BSP_DELAY_UNITS_MILLISECONDS);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set lin_cfg, other bits unchanged.
 *
 * @param[in]  p_api_ctrl   Pointer to the sensor control instance.
 * @param[in]  lin_cfg      Linearization configuration to program.
 *
 * @retval     FSP_SUCCESS       lin_cfg programmed.
 * @retval     Other             Error code returned by the register read/write functions.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_set_lin_cfg (position_sensor_ctrl_t * const p_api_ctrl,
                                                 position_sensor_lin_cfg_t      lin_cfg)
{
    /* Read the current value to keep the bits that are not changed */
    uint16_t  value   = 0U;
    fsp_err_t err_api = rm_position_sensor_read_register(p_api_ctrl, SENSOR_CTRL_REG_DATA_PATH_CTRL0, &value); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Replace the lin_cfg field */
    value &= (uint16_t) ~(POSITION_SENSOR_LIN_CFG_WIDTH << POSITION_SENSOR_LIN_CFG_POS);                       /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    value |= (uint16_t) (((uint16_t) lin_cfg & POSITION_SENSOR_LIN_CFG_WIDTH) << POSITION_SENSOR_LIN_CFG_POS);

    /* Write the value back to the NVM */
    err_api = rm_position_sensor_write_nvm_register(p_api_ctrl, SENSOR_CTRL_REG_DATA_PATH_CTRL0, value);       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set angle_hyst, other bits unchanged.
 *
 * @param[in]  p_api_ctrl   Pointer to the sensor control instance.
 * @param[in]  angle_hyst   Angle hysteresis to program.
 *
 * @retval     FSP_SUCCESS       angle_hyst programmed.
 * @retval     Other             Error code returned by the register read/write functions.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_set_angle_hyst (position_sensor_ctrl_t * const p_api_ctrl,
                                                    position_sensor_angle_hyst_t   angle_hyst)
{
    /* Read the current value to keep the bits that are not changed */
    uint16_t  value   = 0U;
    fsp_err_t err_api = rm_position_sensor_read_register(p_api_ctrl, SENSOR_CTRL_REG_DATA_PATH_CTRL0, &value); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Replace the angle_hyst field */
    value &= (uint16_t) ~(POSITION_SENSOR_ANGLE_HYST_WIDTH << POSITION_SENSOR_ANGLE_HYST_POS);                 /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    value |= (uint16_t) (((uint16_t) angle_hyst & POSITION_SENSOR_ANGLE_HYST_WIDTH) << POSITION_SENSOR_ANGLE_HYST_POS);

    /* Write the value back to the NVM */
    err_api = rm_position_sensor_write_nvm_register(p_api_ctrl, SENSOR_CTRL_REG_DATA_PATH_CTRL0, value);       /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set zero position. Shared by SetZeroPosition and SetLinearization. The caller updates the NVM CRC.
 *
 * Follows the zero position procedure of the programming manual: disable hysteresis, disable linearisation, read
 * angle1, then program the zero position into both the SRB and the NVM.
 *
 * @param[in]  p_api_ctrl   Pointer to the sensor control instance.
 *
 * @retval     FSP_SUCCESS          Zero position programmed.
 * @retval     FSP_ERR_WRITE_FAILED The zero position was not reset.
 * @retval     Other                Error code returned by the register read/write functions.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_set_zero_position (position_sensor_ctrl_t * const p_api_ctrl)
{
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    fsp_err_t err_api = FSP_SUCCESS;

    /* Disable hysteresis (angle_hyst = 0) */
    err_api = rm_position_sensor_set_angle_hyst(p_ctrl, POSITION_SENSOR_HYST_NO_HYST);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Disable linearisation (lin_cfg = 0) */
    err_api = rm_position_sensor_set_lin_cfg(p_ctrl, POSITION_SENSOR_LIN_CFG_DISABLE);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Read zero_pos_angle1*/
    uint16_t zero_pos_angle1 = 0x0000;
    uint16_t current_value   = 0x000;
    err_api = rm_position_sensor_read_register(p_ctrl, SENSOR_CTRL_REG_ZERO_POS_ANGLE1, &current_value);             /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Reset */
    err_api = rm_position_sensor_write_nvm_register(p_ctrl, SENSOR_CTRL_REG_ZERO_POS_ANGLE1, POSITION_SENSOR_RESET); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Perform NVM zero_pos_angle1 is 0*/
    err_api = rm_position_sensor_read_register(p_ctrl, SENSOR_CTRL_REG_ZERO_POS_ANGLE1, &current_value);             /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    FSP_ERROR_RETURN(POSITION_SENSOR_RESET == current_value, FSP_ERR_WRITE_FAILED);

    /* Read zero_pos_angle1 in SRB */
    err_api = rm_position_sensor_read_register(p_ctrl, SENSOR_CTRL_SRB_ZERO_POS_ANGLE1, &current_value);         /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Reset SRB */
    err_api = rm_position_sensor_write_register(p_ctrl, SENSOR_CTRL_SRB_ZERO_POS_ANGLE1, POSITION_SENSOR_RESET); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Perform SRB zero_pos_angle1 is 0*/
    err_api = rm_position_sensor_read_register(p_ctrl, SENSOR_CTRL_SRB_ZERO_POS_ANGLE1, &current_value);         /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);
    FSP_ERROR_RETURN(POSITION_SENSOR_RESET == current_value, FSP_ERR_WRITE_FAILED);

    /* Read angle1*/
    uint16_t angle1 = 0;
    err_api = rm_position_sensor_read_register(p_ctrl, SENSOR_CTRL_ANGLE1, &angle1); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Shift angle1 right by 2 bits */
    uint16_t shifted_angle1 = angle1 >> POSITION_SENSOR_ANGLE1_SHIFT;

    /* Calculate zero_pos_angle1 ensuring it stays within 12 bits */
    zero_pos_angle1 = ((uint16_t) (POSITION_SENSOR_ANGLE1_FULL_SCALE - shifted_angle1)) & POSITION_SENSOR_ANGLE1_MASK;

    /* Write to zero_pos_angle1 to set zero position*/
    err_api = rm_position_sensor_write_nvm_register(p_ctrl, SENSOR_CTRL_REG_ZERO_POS_ANGLE1, zero_pos_angle1); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Write to zero_pos_angle1 in SRB so the new zero position takes effect without POR */
    err_api = rm_position_sensor_write_register(p_ctrl, SENSOR_CTRL_SRB_ZERO_POS_ANGLE1, zero_pos_angle1);     /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Feed one 16 bit data word into the 12 bit user NVM CRC (direct algorithm).
 *
 * Polynomial x^12 + x^11 + x^3 + x^2 + x + 1 (0x80F), seed 0xFFF, data processed from MSB to LSB.
 *
 * @param[in] crc    Current CRC value (POSITION_SENSOR_USRCRC_SEED for the first word).
 * @param[in] data   16 bit data word to add to the CRC.
 *
 * @return The updated 12 bit CRC value.
 **********************************************************************************************************************/
static uint16_t rm_position_sensor_cal_usrcrc (uint16_t crc, uint16_t data)
{
    uint16_t lfsr = crc;

    /* Process the data bits from MSB to LSB */
    for (uint8_t i = POSITION_SENSOR_USRCRC_DATA_BITS; i != 0U; i--)
    {
        uint16_t inv = (uint16_t) (((uint16_t) (lfsr >> POSITION_SENSOR_USRCRC_MSB) ^ (uint16_t) (data >> (i - 1U))) &
                                   0x1U);

        /* Shift the CRC left and keep it 12 bits wide */
        lfsr = (uint16_t) ((uint16_t) (lfsr << 1) & POSITION_SENSOR_USRCRC_MASK);

        /* XOR the polynomial if the CRC MSB and the data bit differ */
        if (0U != inv)
        {
            lfsr ^= POSITION_SENSOR_USRCRC_POLY;
        }
    }

    return lfsr;
}

/*******************************************************************************************************************//**
 * Calculate the CRC of the user NVM space and program it as the user NVM checksum.
 *
 * The CRC is calculated over the whole user NVM space read back from the sensor (71 words of 16 bits, first word
 * first). If the checksum is not correct, the IC enters Diagnostic state at the next power-up.
 *
 * @retval     FSP_SUCCESS       Checksum programmed and verified.
 * @retval     FSP_ERR_ABORTED   The checksum read back does not match the calculated CRC.
 * @retval     Other             Error code returned by the register read/write functions.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_update_usrcrc (position_sensor_ctrl_t * const p_api_ctrl)
{
    fsp_err_t err_api = FSP_SUCCESS;
    uint16_t  crc     = POSITION_SENSOR_USRCRC_SEED;
    uint16_t  value   = 0U;

    /* Read the user NVM space word by word and add each word to the CRC */
    for (uint16_t addr = POSITION_SENSOR_NVM_USER_FIRST_ADDR;
         addr <= POSITION_SENSOR_NVM_USER_LAST_ADDR;
         addr = (uint16_t) (addr + POSITION_SENSOR_REG_ADDR_STEP))
    {
        err_api = rm_position_sensor_read_register(p_api_ctrl, addr, &value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

        crc = rm_position_sensor_cal_usrcrc(crc, value);
    }

    /* Program the calculated CRC */
    err_api = rm_position_sensor_write_nvm_register(p_api_ctrl, SENSOR_CTRL_REG_USRCRC, crc); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Read back and verify */
    err_api = rm_position_sensor_read_register(p_api_ctrl, SENSOR_CTRL_REG_USRCRC, &value);   /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* The checksum is 12 bits, ignore the upper bits */
    FSP_ERROR_RETURN(crc == (value & POSITION_SENSOR_USRCRC_MASK), FSP_ERR_ABORTED);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read a 16 bit value from a sensor register at the specified address.
 *
 * This function reads from a register in the sensor using the protocol defined 3 byte address (with CRC5),
 * followed by reading the 3 byte register data (2 data bytes + CRC5).
 *
 * @retval     FSP_SUCCESS       Register read completed successfully.
 * @retval     FSP_ERR_ASSERTION p_api_ctrl or p_value is NULL.
 * @retval     FSP_ERR_NOT_OPEN  The module is not initialized. Call RM_POSITION_SENSOR_Open() first.
 * @retval     FSP_ERR_IN_USE    I2C bus is busy or another transfer is in progress.
 * @retval     FSP_ERR_ABORTED   I2C transaction was aborted or failed.
 * @retval     FSP_ERR_CRC       CRC mismatch occurred on received data.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_read_register (position_sensor_ctrl_t * const p_api_ctrl,
                                                   uint16_t                       address,
                                                   uint16_t                     * p_value)
{
    /* Cast the generic control pointer to the specific sensor control instance */
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE

    /* Validate pointers and module open state */

    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    fsp_err_t err_api = FSP_SUCCESS;

    /* Prepare I2C read frame request with target register and slave address */
    position_sensor_i2c_read_frame_response_t response;                                    /* PRQA S 0759 # DP_MSR_R-19.2_UC1 */
    uint8_t data[POSITION_SENSROR_DATA_NUMBER_THREE] = {POSITION_SENSROR_INITIALIZE_DATA}; /* PRQA S 0686 # DP_MSR_R-9.3_UC1 */

    position_sensor_i2c_read_frame_request_t request =                                     /* PRQA S 0759 # DP_MSR_R-19.2_UC1 */
    {
        .fields      =
        {
            .REG     = address,
            .devAddr = (uint8_t) (p_ctrl->p_cfg->p_transfer->p_cfg->slave & POSITION_SENSOR_SLAVE_ADR_MASK) /* PRQA S 4522, 1841, 4542 # DP_MSR_R-10.1_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
        }
    };

    /* Calculate 5 bit CRC for the 3 byte command portion (29 bits left shifted to CRC position) */
    uint32_t cmd_crc_input = ((uint32_t) POSITION_SENSOR_BIGENDIAN23BYTE(request.cmdData)) << /* PRQA S 3469 # DP_MSR_D-4.9_UC1 */
                             POSITION_SENSOR_CMD_CRC_SHIFT_LEFT;
    uint8_t cmd_crc_poly   = POSITION_SENSOR_CMD_CRC_POLY;
    uint8_t cmd_crc_init   = POSITION_SENSOR_CMD_CRC_INIT;
    uint8_t cmd_crc_bitlen = POSITION_SENSOR_CMD_CRC_BITLEN;
    uint8_t cmd_crc_width  = POSITION_SENSOR_CMD_CRC_WIDTH;

    /* Prepare data for sensor response */
    data[2] =                          /* PRQA S 4461 # DP_MSR_R-10.3_UC1 */
              rm_position_sensor_cal_crc(cmd_crc_input, cmd_crc_poly, cmd_crc_init, cmd_crc_bitlen,
                                         cmd_crc_width) & POSITION_SENSOR_CMD_CRC_MASK_5BIT;
    data[1] = request.cmdData[0];
    data[0] = request.cmdData[1];
    uint8_t read_data[POSITION_SENSROR_DATA_NUMBER_THREE] = {0}; /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */

    /* Send read command and receive response */
    err_api = rm_position_sensor_read(p_ctrl, data, read_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    response.data[0] = read_data[1];
    response.data[1] = read_data[0];
    response.data[2] = read_data[2];

    /* Extract 16 bit data from response if CRC is valid */
    *p_value = response.DATA;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Writes data to the sensor using the I2C master interface.
 *
 * @param[in] p_api_ctrl   Pointer to the generic sensor control structure.
 * @param[in] p_src        Pointer to the data buffer to be transmitted.
 * @param[in] bytes        Number of bytes to transmit.
 * @param[in] restart      Whether to send a restart condition after transmission.
 *
 * @retval FSP_SUCCESS         Write operation completed successfully.
 * @retval FSP_ERR_NOT_OPEN    Module not open.
 * @retval FSP_ERR_IN_USE      Transmission did not complete.
 * @retval Other               I2C write API returned an error.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_write (position_sensor_ctrl_t * const p_api_ctrl,
                                           const uint8_t * const          p_src,
                                           uint32_t const                 bytes,
                                           bool const                     restart)
{
    /* Cast the generic control pointer to the instance specific type */
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE

    /* Validate input parameters */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_ctrl->p_cfg);
    FSP_ERROR_RETURN((POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Extract I2C master control structure from the transfer configuration */
    i2c_master_ctrl_t * p_ctrl_i2c = p_ctrl->p_cfg->p_transfer->p_ctrl;

    /* Prepare for I2C transaction */
    volatile uint32_t timeout_ms = POSITION_SENSOR_I2C_TRANSACTION_BUSY_DELAY;
    fsp_err_t         err_api    = FSP_SUCCESS;
    p_ctrl->i2c_callback_event = I2C_MASTER_EVENT_ABORTED;

    /* Initiate I2C write operation */
    err_api = p_ctrl->p_cfg->p_transfer->p_api->write(p_ctrl_i2c, (uint8_t *) p_src, bytes, restart); /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err_api, err_api);

    /* Wait for TX_COMPLETE event from the callback function */
    POSITION_SENSOR_WAIT_FOR_COMPLETE(p_ctrl, I2C_MASTER_EVENT_TX_COMPLETE, timeout_ms);              /* PRQA S 3415, 3387 # DP_MSR_R-13.5_UC1, DP_MSR_R-13.3_UC1 */

    /* Ensure the transmission completed successfully */
    FSP_ERROR_RETURN((I2C_MASTER_EVENT_TX_COMPLETE == p_ctrl->i2c_callback_event), FSP_ERR_IN_USE);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads data from a specific register of the sensor using the I2C master interface.
 *
 * @param[in]  p_api_ctrl   Pointer to the generic sensor control structure.
 * @param[in]  p_reg        Pointer to the register address to read from.
 * @param[out] p_src        Pointer to the buffer to store the read data.
 *
 * @retval FSP_SUCCESS         Read operation completed successfully.
 * @retval FSP_ERR_NOT_OPEN    Module not open.
 * @retval FSP_ERR_IN_USE      Transaction did not complete correctly.
 * @retval Other               I2C read/write API returned an error.
 **********************************************************************************************************************/
static fsp_err_t rm_position_sensor_read (position_sensor_ctrl_t * const p_api_ctrl,
                                          uint8_t * const                p_reg,
                                          const uint8_t * const          p_src)
{
    /* Cast the generic control pointer to the instance specific structure */
    position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

#if POSITION_SENSOR_CFG_PARAM_CHECKING_ENABLE

    /* Parameter validation */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_ctrl->p_cfg);
    FSP_ERROR_RETURN((POSITION_SENSOR_CONTROL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Extract I2C master control handle */
    i2c_master_ctrl_t * p_ctrl_i2c = p_ctrl->p_cfg->p_transfer->p_ctrl;

    volatile uint32_t timeout_ms = POSITION_SENSOR_I2C_TRANSACTION_BUSY_DELAY;
    fsp_err_t         err_api    = FSP_SUCCESS;

    /* Step 1: Write the target register address */
    p_ctrl->i2c_callback_event = I2C_MASTER_EVENT_ABORTED;

    err_api = p_ctrl->p_cfg->p_transfer->p_api->write(p_ctrl_i2c, p_reg, POSITION_SENSROR_DATA_NUMBER_THREE, true);
    FSP_ERROR_RETURN((FSP_SUCCESS == err_api), err_api);

    /* Wait for TX_COMPLETE event from callback */
    POSITION_SENSOR_WAIT_FOR_COMPLETE(p_ctrl, I2C_MASTER_EVENT_TX_COMPLETE, timeout_ms); /* PRQA S 3415, 3387 # DP_MSR_R-13.5_UC1, DP_MSR_R-13.3_UC1 */

    FSP_ERROR_RETURN((I2C_MASTER_EVENT_TX_COMPLETE == p_ctrl->i2c_callback_event), FSP_ERR_IN_USE);

    /* Step 2: Read data from the register */
    p_ctrl->i2c_callback_event = I2C_MASTER_EVENT_ABORTED;
    timeout_ms                 = POSITION_SENSOR_I2C_TRANSACTION_BUSY_DELAY;

    err_api = p_ctrl->p_cfg->p_transfer->p_api->read(p_ctrl_i2c,
                                                     (uint8_t *) p_src, /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
                                                     POSITION_SENSROR_DATA_NUMBER_THREE,
                                                     false);
    FSP_ERROR_RETURN((FSP_SUCCESS == err_api), err_api);

    /* Wait for RX_COMPLETE event from callback */
    POSITION_SENSOR_WAIT_FOR_COMPLETE(p_ctrl, I2C_MASTER_EVENT_RX_COMPLETE, timeout_ms); /* PRQA S 3415, 3387 # DP_MSR_R-13.5_UC1, DP_MSR_R-13.3_UC1 */
    FSP_ERROR_RETURN((I2C_MASTER_EVENT_RX_COMPLETE == p_ctrl->i2c_callback_event), FSP_ERR_IN_USE);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * I2C Master callback function for sensor control module.
 *
 * This function is called by the I2C driver when an I2C event occurs (e.g., TX complete, RX complete, error).
 * It records the event into the control structure so that read/write operations can detect completion.
 *
 * @param[in] p_args   Pointer to I2C master callback arguments provided by the driver.
 **********************************************************************************************************************/
void rm_iic_master_position_sensor_callback (i2c_master_callback_args_t * p_args) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    if ((NULL != p_args->p_context))
    {
        /* Cast the context pointer back to the sensor control instance control structure */
        position_sensor_instance_ctrl_t * p_ctrl = (position_sensor_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

        /* Store the I2C event into the control structure for the main thread to check */
        p_ctrl->i2c_callback_event = p_args->event;
    }
}

/*******************************************************************************************************************//**
 * @brief Generic CRC implementation.
 * @param data The data word to calculate the CRC from
 * @param polynomial The CRC polynonmial.
 * @param seed The initial CRC seed value.
 * @param dataWidth The width of the data word.
 * @param crcWidth The width of the CRC polynomial.
 * @return The CRC value.
 **********************************************************************************************************************/
static uint32_t rm_position_sensor_cal_crc (uint32_t      data,
                                            const uint8_t polynomial,
                                            const uint8_t seed,
                                            const uint8_t dataWidth,
                                            const uint8_t crcWidth)
{
    /* Lookup table for conditional XOR with polynomial */
    const uint8_t crcTbl[2] = {0x0, polynomial};
    uint8_t       lfsr      = seed;

    /* Iterate through each bit of input data from MSB to LSB */
    for (int16_t i = (int16_t) dataWidth - 1; i >= 0; i--)
    {
        /* Shift LFSR left by 1 bit */
        lfsr = (uint8_t) (lfsr << 1);

        /* Insert current data bit into LSB of LFSR */
        POSITION_SENSOR_SET_BIT(lfsr, 0, POSITION_SENSOR_GET_BIT(data, (uint32_t) i)); /* PRQA S 3473 # DP_MSR_D-4.9_UC1 */

        /* Perform conditional XOR */
        lfsr ^= crcTbl[POSITION_SENSOR_GET_BIT(lfsr, crcWidth) & 0x1U];                /* PRQA S 3469 # DP_MSR_D-4.9_UC1 */
    }

    /* Mask LFSR to CRC width and return final CRC value */
    return (uint8_t) (lfsr & (uint8_t) (((1U << crcWidth) - 1)));                      /* PRQA S 1840 # DP_MSR_R-10.4_UC1 */
}
