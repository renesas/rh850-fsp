/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RGBIC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_RGBIC_H
#define RM_RGBIC_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_rgbic_api.h"
#include "rm_rgbic_cfg.h"
#include "r_ioport.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** RGBIC register list */
typedef enum e_rgbic_register                      /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_FUNCTION_ENABLE           = 0x02U,       ///< Function Use Case
    RGBIC_CLK_CONTROLLER            = 0x04U,       ///< Clock Control
    RGBIC_HEADROOM_WINDOW           = 0x05U,       ///< Configuration Headroom Value
    RGBIC_ADC_CONFIGURATION1        = 0x06U,       ///< ADC1 Configuration
    RGBIC_ADC_CONFIGURATION2        = 0x07U,       ///< ADC2 Configuration
    RGBIC_ADC_LOW_BYTE              = 0x08U,       ///< Store ADC Value with 3 bit LSB (read only)
    RGBIC_ADC_HIGH_BYTE             = 0x09U,       ///< Store ADC Value with 7 bit MSB (read only)
    RGBIC_OPTICAL_REFERENCE_DELTA1  = 0x0AU,       ///< Optical Delta for LED1-2
    RGBIC_OPTICAL_REFERENCE_DELTA2  = 0x0BU,       ///< Optical Delta for LED3-4
    RGBIC_OPTICAL_REFERENCE_DELTA3  = 0x0CU,       ///< Optical Delta for LED5 and LED5 Ref MSB
    RGBIC_LED1_OPTICAL_REFERENCE    = 0x0DU,       ///< LED1 OPTICAL REFERENCE
    RGBIC_LED2_OPTICAL_REFERENCE    = 0x0EU,       ///< LED2 OPTICAL REFERENCE
    RGBIC_LED3_OPTICAL_REFERENCE    = 0x0FU,       ///< LED3 OPTICAL REFERENCE
    RGBIC_LED4_OPTICAL_REFERENCE    = 0x10U,       ///< LED4 OPTICAL REFERENCE
    RGBIC_LED5_OPTICAL_REFERENCE    = 0x11U,       ///< LED5 OPTICAL REFERENCE
    RGBIC_OPTICAL_REFERENCE_MSB     = 0x12U,       ///< OPTICAL REFERENCE MSB
    RGBIC_LED1_OPTICAL_GAIN         = 0x13U,       ///< LED1 OPTICAL GAIN LSB
    RGBIC_LED2_OPTICAL_GAIN         = 0x14U,       ///< LED2 OPTICAL GAIN LSB
    RGBIC_LED3_OPTICAL_GAIN         = 0x15U,       ///< LED3 OPTICAL GAIN LSB
    RGBIC_LED4_OPTICAL_GAIN         = 0x16U,       ///< LED4 OPTICAL GAIN LSB
    RGBIC_OPTICAL_GAIN_MSB          = 0x17U,       ///< LEDx OPTICAL GAIN MSB
    RGBIC_BLANKING_TIME_VOLTAGE     = 0x18U,       ///< BLANKING TIME VOLTAGE
    RGBIC_LED1_VOLTAGE              = 0x19U,       ///< LED1 VOLTAGE LSB
    RGBIC_LED2_VOLTAGE              = 0x1AU,       ///< LED2 VOLTAGE LSB
    RGBIC_LED3_VOLTAGE              = 0x1BU,       ///< LED3 VOLTAGE LSB
    RGBIC_LED4_VOLTAGE              = 0x1CU,       ///< LED4 VOLTAGE LSB
    RGBIC_LEDX_VOLTAGE_MSB          = 0x1DU,       ///< LEDx VOLTAGE MSB
    RGBIC_BLANKING_TIME_VOLTAGE_MSB = 0x1EU        ///< Blanking time voltage MSB(read only)
} rgbic_register_t;                                /* PRQA S 1535 # Advisory R-2.3 */

/** Slew Rate block */
typedef enum e_rgbic_slew_rate                     /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_SLEW_RATE_FASTEST = 0x00U,               ///< Slew Rate Fastest
    RGBIC_SLEW_RATE_FAST    = 0x01U,               ///< Slew Rate Fast
    RGBIC_SLEW_RATE_SLOW    = 0x02U,               ///< Slew Rate Slow
    RGBIC_SLEW_RATE_SLOWEST = 0x03U                ///< Slew Rate Slowest
} rgbic_slew_rate_t;                               /* PRQA S 1535 # Advisory R-2.3 */

/** Voltage select block */
typedef enum e_rgbic_voltage_sel                   /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_VOLTAGE_LOWEST  = 0x00U,                 ///< Voltage set as 0.765V
    RGBIC_VOLTAGE_LOW     = 0x01U,                 ///< Voltage set as 1.05V
    RGBIC_VOLTAGE_MEDIUM  = 0x02U,                 ///< Voltage set as 1.53V
    RGBIC_VOLTAGE_HIGHEST = 0x03U                  ///< Voltage set as 2.04V
} rgbic_voltage_sel_t;                             /* PRQA S 1535 # Advisory R-2.3 */

/** Dual Green Select block */
typedef enum e_rgbic_dual_tie                      /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_DISABLE_TIED = 0x00U,                    ///< Dual Green tied disable
    RGBIC_EN4_EN1_TIED = 0x01U,                    ///< Dual Green EN4, EN1 tied
    RGBIC_EN4_EN2_TIED = 0x02U,                    ///< Dual Green EN4, EN2 tied
    RGBIC_EN4_EN3_TIED = 0x03U                     ///< Dual Green EN4, EN3 tied
} rgbic_dual_tie_t;                                /* PRQA S 1535 # Advisory R-2.3 */

/** Bit Sample block */
typedef enum e_rgbic_sample_bit                    /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_SAMPLE_9_BIT  = 0x00U,                   ///< ADC 9 bit sample
    RGBIC_SAMPLE_10_BIT = 0x01U                    ///< ADC 10 bit sample
} rgbic_sample_bit_t;                              /* PRQA S 1535 # Advisory R-2.3 */

/** Dual Green block */
typedef enum e_rgbic_dual_green                    /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_DUAL_GREEN_SELECT = 0x00U,               ///< Dual Green Select Sample
    RGBIC_DUAL_GREEN_TIED   = 0x01U                ///< Dual Green Tie EN4/ENx
} rgbic_dual_green_t;                              /* PRQA S 1535 # Advisory R-2.3 */

/** Optical Loop block */
typedef enum e_rgbic_optical_loop                  /* PRQA S 1536 # Advisory R-2.4 */
{
    RGBIC_DISABLE_OPTICAL_LOOP = 0x00U,            ///< Disable Optical Loop
    RGBIC_ENABLE_OPTICAL_LOOP  = 0x01U             ///< Enable Optical Loop
} rgbic_optical_loop_t;                            /* PRQA S 1535 # Advisory R-2.3 */

/** Clock controller block */
typedef struct st_rgbic_clk_ctrl                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t adc_sam_period;                        ///< ADC Sample Period
    uint8_t adc_ref_sel;                           ///< ADC Reference Selection
} rgbic_clk_ctrl_t;

/** ADC2 Configuration block */
typedef struct st_rgbic_adc_configuration2         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t adc_delay_sample;                      ///< ADC Delay Sample Time
    uint8_t frame_sample;                          ///< ADC Frame Sample
} rgbic_adc_configuration2_t;

/** ADC1 Configuration block */
typedef struct st_rgbic_adc_configuration1         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t ledx_sample_enable;                    ///< LEDx Enable to sample
    uint8_t optical_loop;                          ///< Enable close loop control,use in conjunction with Voltage Adjust Enable
    uint8_t dual_green_gain;                       ///< Dual Green Configuration: tied or sample
    uint8_t dual_green_cfg;                        ///< Dual Green Tie EN4/ENx
} rgbic_adc_configuration1_t;

/** Delta reference block */
typedef struct st_rgbic_optical_delta              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t led1_delta_ref;                        ///< Optical Reference Delta LED1
    uint8_t led2_delta_ref;                        ///< Optical Reference Delta LED2
    uint8_t led3_delta_ref;                        ///< Optical Reference Delta LED3
    uint8_t led4_delta_ref;                        ///< Optical Reference Delta LED4
    uint8_t led5_delta_ref;                        ///< Optical Reference Delta LED5
} rgbic_optical_delta_t;

/** Led Configuration Block */
typedef struct st_rgbic_led_configuration          /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile uint32_t          dac_value;          ///< DAC 10-bit value stored in 32-bit field
    volatile uint32_t          duty;               ///< Duty cycle for LEDx
    volatile bsp_io_port_pin_t enable_pin;         ///< Enable Pin for LEDx
    volatile rgbic_led_index_t led_index;          ///< LED index for LEDx
    volatile uint16_t          voltage_value;      ///< Voltage read from LEDx
    volatile uint16_t          current_value;      ///< Current read from LEDx
    volatile uint16_t          optical_ref;        ///< Optical Reference Read from LEDx
} rgbic_led_configuration_t;

/** RGBIC Instance Block */
typedef struct st_rgbic_instance_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                    open;              ///< Open status.
    rgbic_cfg_t const         * p_cfg;             ///< RGBIC Configuration Pointer.
    rgbic_led_configuration_t   led[4];            ///< LEDx configuration.
    volatile uint8_t            register_data;     ///< Data return from reading.
    bsp_io_port_pin_t           reset_pin;         ///< Reset pin.
    volatile uint32_t           tick;              ///< Variable use to count the cycle end event
    volatile i2c_master_event_t g_rgbic_event;     ///< I2C callback event.
} rgbic_instance_ctrl_t;

/** RGBIC extended configuration */
typedef struct st_rgbic_extended_cfg               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                    slew_rate;          ///< Slew Rate Control
    rgbic_clk_ctrl_t           clk_ctrl;           ///< Clock control.
    rgbic_adc_configuration1_t adc_configuration1; ///< ADC1 Configuration.
    rgbic_adc_configuration2_t adc_configuration2; ///< ADC2 Configuration.
    rgbic_optical_delta_t      optical_delta_ref;  ///< Optical Delta Reference Value.
} rgbic_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const rgbic_api_t g_rgbic_on_rgbic;

/** @endcond */

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_RGBIC_Open(rgbic_ctrl_t * const p_ctrl, rgbic_cfg_t const * const p_cfg);
fsp_err_t RM_RGBIC_LedCfg(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, bsp_io_port_pin_t pin);
fsp_err_t RM_RGBIC_Close(rgbic_ctrl_t * const p_ctrl);
fsp_err_t RM_RGBIC_SetOnOffFunction(rgbic_ctrl_t * const    p_ctrl,
                                    rgbic_function_enable_t function,
                                    rgbic_mode_status_t     status);
fsp_err_t RM_RGBIC_GetOnOffFunction(rgbic_ctrl_t * const p_ctrl, uint8_t * p_value);
fsp_err_t RM_RGBIC_I2CPerformWrite(rgbic_ctrl_t * const p_ctrl, uint8_t * const p_src, uint32_t const bytes);
fsp_err_t RM_RGBIC_I2CPerformRead(rgbic_ctrl_t * const p_ctrl, uint8_t * const p_address, uint8_t * const p_dest);
fsp_err_t RM_RGBIC_SetLEDxOpticalReference(rgbic_ctrl_t * const p_ctrl,
                                           rgbic_led_index_t    led_index,
                                           uint16_t             opt_ref_value);
fsp_err_t RM_RGBIC_GetLEDxOpticalReference(rgbic_ctrl_t * const p_ctrl, uint16_t * p_value,
                                           rgbic_led_index_t led_index);
fsp_err_t RM_RGBIC_SetLEDxOutputVoltage(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index, uint16_t dac_value);
fsp_err_t RM_RGBIC_GetLEDxOutputVoltage(rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index);
fsp_err_t RM_RGBIC_SetLEDxCurrent(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index, uint16_t dac_value);
fsp_err_t RM_RGBIC_GetLEDxCurrent(rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index);
fsp_err_t RM_RGBIC_SetColor(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, uint16_t duty);
fsp_err_t RM_RGBIC_SetDynamicHeadroom(rgbic_ctrl_t * const p_ctrl, uint8_t step_value);

#endif                                 /* RM_RGBIC_H */

/*******************************************************************************************************************//**
 * @} (end defgroup RGBIC)
 **********************************************************************************************************************/
