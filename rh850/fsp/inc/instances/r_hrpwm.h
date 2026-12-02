/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_HRPWM_H
#define R_HRPWM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_hrpwm_cfg.h"
#include "r_timer_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* HRPWMn Output Delay Enable */

/* PRQA S 1534 EOF # Advisory R-2.5 */
#define HRPWM_DLYEN0     (1U << 0)     // PWM Delay Circuit Channel 0 Enable
#define HRPWM_DLYEN1     (1U << 1)     // PWM Delay Circuit Channel 1 Enable
#define HRPWM_DLYEN2     (1U << 2)     // PWM Delay Circuit Channel 2 Enable
#define HRPWM_DLYEN3     (1U << 3)     // PWM Delay Circuit Channel 3 Enable
#define HRPWM_DLYEN4     (1U << 4)     // PWM Delay Circuit Channel 4 Enable
#define HRPWM_DLYEN5     (1U << 5)     // PWM Delay Circuit Channel 5 Enable
#define HRPWM_DLYEN6     (1U << 6)     // PWM Delay Circuit Channel 6 Enable
#define HRPWM_DLYEN7     (1U << 7)     // PWM Delay Circuit Channel 7 Enable
#define HRPWM_DLYEN8     (1U << 8)     // PWM Delay Circuit Channel 8 Enable
#define HRPWM_DLYEN9     (1U << 9)     // PWM Delay Circuit Channel 9 Enable
#define HRPWM_DLYEN10    (1U << 10)    // PWM Delay Circuit Channel 10 Enable
#define HRPWM_DLYEN11    (1U << 11)    // PWM Delay Circuit Channel 11 Enable
#define HRPWM_DLYEN12    (1U << 12)    // PWM Delay Circuit Channel 12 Enable
#define HRPWM_DLYEN13    (1U << 13)    // PWM Delay Circuit Channel 13 Enable
#define HRPWM_DLYEN14    (1U << 14)    // PWM Delay Circuit Channel 14 Enable
#define HRPWM_DLYEN15    (1U << 15)    // PWM Delay Circuit Channel 15 Enable

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup HRPWM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** HRPWM Function */
typedef enum e_hrpwm_function          /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    HRPWM_FUNCTION_GTM_SOMP   = 0,     ///< ATOM signal Output Mode PWM
    HRPWM_FUNCTION_TSG3_HTPWM = 1,     ///< HT-PWM
    HRPWM_FUNCTION_TSG3_SPPWM = 2,     ///< SP-PWM
} hrpwm_function_t;

/** PWM Delay Circuit Channel */
typedef enum e_hrpwm_pwm_circuit_channel
{
    HRPWM_PWM_CIRCUIT_CHANNEL_DISABLE = 0, ///< Disabled (the PWM delay circuit is to be bypassed).
    HRPWM_PWM_CIRCUIT_CHANNEL_ENABLE  = 1, ///< Enabled (the PWM delay circuit is to be used).
} hrpwm_pwm_circuit_channel_t;

/** Output Delay Rising or Falling (TSG3 Only) */
typedef enum e_hrpwm_output_delay
{
    HRPWM_OUTPUT_DELAY_RISING  = 0,    ///< Output Delay Rising.
    HRPWM_OUTPUT_DELAY_FALLING = 1,    ///< Output Delay Falling.
    HRPWM_OUTPUT_DELAY_BOTH    = 2,    ///< Output Both Delay Falling and Rising.
} hrpwm_output_delay_t;

/** Output delay register m (TSG3 Only) */
typedef enum e_hrpwm_output_delay_register
{
    HRPWM_OUTPUT_DELAY_REGISTER0  = 0,  ///< Output Delay Register 0.
    HRPWM_OUTPUT_DELAY_REGISTER1  = 1,  ///< Output Delay Register 1.
    HRPWM_OUTPUT_DELAY_REGISTER2  = 2,  ///< Output Delay Register 2.
    HRPWM_OUTPUT_DELAY_REGISTER3  = 3,  ///< Output Delay Register 3.
    HRPWM_OUTPUT_DELAY_REGISTER4  = 4,  ///< Output Delay Register 4.
    HRPWM_OUTPUT_DELAY_REGISTER5  = 5,  ///< Output Delay Register 5.
    HRPWM_OUTPUT_DELAY_REGISTER6  = 6,  ///< Output Delay Register 6.
    HRPWM_OUTPUT_DELAY_REGISTER7  = 7,  ///< Output Delay Register 7.
    HRPWM_OUTPUT_DELAY_REGISTER8  = 8,  ///< Output Delay Register 8.
    HRPWM_OUTPUT_DELAY_REGISTER9  = 9,  ///< Output Delay Register 9.
    HRPWM_OUTPUT_DELAY_REGISTER10 = 10, ///< Output Delay Register 10.
    HRPWM_OUTPUT_DELAY_REGISTER11 = 11, ///< Output Delay Register 11.
} hrpwm_output_delay_register_t;

/** Rising Output Delay (TSG3 Only) */
typedef enum e_hrpwm_rising_output_delay
{
    HRPWM_RISING_OUTPUT_DELAY0  = 0,   ///< No delay in rising edges
    HRPWM_RISING_OUTPUT_DELAY1  = 1,   ///< Append a delay of 1/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY2  = 2,   ///< Append a delay of 2/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY3  = 3,   ///< Append a delay of 3/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY4  = 4,   ///< Append a delay of 4/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY5  = 5,   ///< Append a delay of 5/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY6  = 6,   ///< Append a delay of 6/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY7  = 7,   ///< Append a delay of 7/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY8  = 8,   ///< Append a delay of 8/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY9  = 9,   ///< Append a delay of 9/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY10 = 10,  ///< Append a delay of 10/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY11 = 11,  ///< Append a delay of 11/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY12 = 12,  ///< Append a delay of 12/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY13 = 13,  ///< Append a delay of 13/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY14 = 14,  ///< Append a delay of 14/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY15 = 15,  ///< Append a delay of 15/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY16 = 16,  ///< Append a delay of 16/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY17 = 17,  ///< Append a delay of 17/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY18 = 18,  ///< Append a delay of 18/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY19 = 19,  ///< Append a delay of 19/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY20 = 20,  ///< Append a delay of 20/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY21 = 21,  ///< Append a delay of 21/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY22 = 22,  ///< Append a delay of 22/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY23 = 23,  ///< Append a delay of 23/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY24 = 24,  ///< Append a delay of 24/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY25 = 25,  ///< Append a delay of 25/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY26 = 26,  ///< Append a delay of 26/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY27 = 27,  ///< Append a delay of 27/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY28 = 28,  ///< Append a delay of 28/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY29 = 29,  ///< Append a delay of 29/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY30 = 30,  ///< Append a delay of 30/32 of HRPWM_CLK.
    HRPWM_RISING_OUTPUT_DELAY31 = 31,  ///< Append a delay of 31/32 of HRPWM_CLK.
} hrpwm_rising_output_delay_t;

/** Falling Output Delay (TSG3 Only)*/
typedef enum e_hrpwm_falling_output_delay
{
    HRPWM_FALLING_OUTPUT_DELAY0  = 0,  ///< No delay in falling edges
    HRPWM_FALLING_OUTPUT_DELAY1  = 1,  ///< Append a delay of 1/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY2  = 2,  ///< Append a delay of 2/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY3  = 3,  ///< Append a delay of 3/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY4  = 4,  ///< Append a delay of 4/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY5  = 5,  ///< Append a delay of 5/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY6  = 6,  ///< Append a delay of 6/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY7  = 7,  ///< Append a delay of 7/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY8  = 8,  ///< Append a delay of 8/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY9  = 9,  ///< Append a delay of 9/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY10 = 10, ///< Append a delay of 10/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY11 = 11, ///< Append a delay of 11/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY12 = 12, ///< Append a delay of 12/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY13 = 13, ///< Append a delay of 13/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY14 = 14, ///< Append a delay of 14/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY15 = 15, ///< Append a delay of 15/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY16 = 16, ///< Append a delay of 16/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY17 = 17, ///< Append a delay of 17/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY18 = 18, ///< Append a delay of 18/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY19 = 19, ///< Append a delay of 19/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY20 = 20, ///< Append a delay of 20/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY21 = 21, ///< Append a delay of 21/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY22 = 22, ///< Append a delay of 22/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY23 = 23, ///< Append a delay of 23/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY24 = 24, ///< Append a delay of 24/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY25 = 25, ///< Append a delay of 25/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY26 = 26, ///< Append a delay of 26/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY27 = 27, ///< Append a delay of 27/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY28 = 28, ///< Append a delay of 28/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY29 = 29, ///< Append a delay of 29/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY30 = 30, ///< Append a delay of 30/32 of HRPWM_CLK.
    HRPWM_FALLING_OUTPUT_DELAY31 = 31, ///< Append a delay of 31/32 of HRPWM_CLK.
} hrpwm_falling_output_delay_t;

/** HRPWMn High/Low Fix Value Control (TSG3 Only)*/
typedef enum e_hrpwm_high_low_fix_value_control
{
    HRPWM_HIGH_LOW_FIX_VALUE_CONTROL_DISABLE = 0, ///< Disable PWM output value control when over current value is detected
    HRPWM_HIGH_LOW_FIX_VALUE_CONTROL_ENABLE  = 1, ///< Enable PWM output value control when over current value is detected
} hrpwm_high_low_fix_value_control_t;

/** HRPWMn High/Low Fix Value (TSG3 Only)*/
typedef enum e_hrpwm_high_low_fix_value
{
    HRPWM_HIGH_LOW_FIX_VALUE_LOW  = 0, ///< Low value is output when over current value is detected
    HRPWM_HIGH_LOW_FIX_VALUE_HIGH = 1, ///< High value is output when over current value is detected
} hrpwm_high_low_fix_value_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_hrpwm_instance_ctrl
{
    uint32_t            open;          ///< Whether or not channel is open
    const timer_cfg_t * p_cfg;         ///< Pointer to initial configurations
    R_HRPWM0_Type     * p_reg;         ///< Base register for this channel
    void const        * p_context;     ///< Pointer to context to be passed into callback function
} hrpwm_instance_ctrl_t;

/** Optional HRPWM extension data structure.*/
typedef struct st_hrpwm_extended_cfg
{
    hrpwm_pwm_circuit_channel_t pwm_circuit_channel;               ///< Controls enabling/disabling PWM Delay Circuit Channel
    hrpwm_function_t            hrpwm_function;                    ///< HRPWM Functions
    uint32_t                           output_channel;             ///< PWM Delay Circuit Channel Enable
    hrpwm_output_delay_t               output_delay;               ///< Output delay rising or falling
    hrpwm_output_delay_register_t      output_delay_register;      ///< Output Delay Register
    hrpwm_rising_output_delay_t        rising_output_delay;        ///< Rising Output Delay
    hrpwm_falling_output_delay_t       falling_output_delay;       ///< Falling Output Delay
    hrpwm_high_low_fix_value_control_t high_low_fix_value_control; ///< HRPWMn High/Low Fix Value Control
    hrpwm_high_low_fix_value_t         high_low_fix_value;         ///< HRPWMn High/Low Fix Value Control
} hrpwm_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_hrpwm;

/** @endcond */

fsp_err_t R_HRPWM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_HRPWM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_HRPWM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_HRPWM_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_HRPWM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_HRPWM_ClearRsf(timer_ctrl_t * const p_ctrl);
fsp_err_t R_HRPWM_PwmDelayValueSetting(timer_ctrl_t * const p_ctrl);
fsp_err_t R_HRPWM_ConfigOverCurrentDetection(timer_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup HRPWM)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */

FSP_FOOTER

#endif                                 /* R_HRPWM_H */
