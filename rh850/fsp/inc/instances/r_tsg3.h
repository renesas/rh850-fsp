/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_TSG3_H
#define R_TSG3_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_tsg3_cfg.h"
#include "r_timer_api.h"
#include "r_ioport_api.h"

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE
 #include "r_transfer_api.h"
#endif

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define TSG3_CMPE_MASK             (0x3FFFFU) /* PRQA S 1534 EOF # Advisory R-2.5 */
#define TSG3_MAX_COMPARE_VALUE     (TSG3_CMPE_MASK)

#define TSG3_DTCW_MASK             (0x3FFU)
#define TSG3_MAX_DEADTIME_VALUE    (TSG3_DTCW_MASK)

/** Check if the operation mode is valid */
#define TSG3_IS_VALID_OPERATION_MODE(mode)                   ((mode) <= (TSG3_OPERATION_MODE_HSP_PWM)) /* PRQA S 3472 EOF # Advisory D-4.9 */

/** Check if interrupt skipping rate is valid */
#define TSG3_IS_VALID_INT_SKIPPING_RATE(rate)                ((rate) <= (TSG3_INT_SKIPPING_RATE_1_32))

/** Check if A/D trigger skipping rate is valid */
#define TSG3_IS_VALID_ADC_SKIPPING_RATE(rate)                ((rate) <= (TSG3_ADC_SKIPPING_RATE_1_8))

/** Check if carrier period is within valid range (18-bit) */
#define TSG3_IS_VALID_CARRIER_PERIOD(period_counts)          (((period_counts) > 0U) && \
                                                              ((period_counts) <= (TSG3_MAX_COMPARE_VALUE)))

/** Check if carrier period (HT-PWM mode) is within valid range (18-bit, even number only) */
#define TSG3_IS_VALID_HTPWM_CARRIER_PERIOD(period_counts)    (((period_counts) > 0U) &&                        \
                                                              ((period_counts) <= (TSG3_MAX_COMPARE_VALUE)) && \
                                                              (0U == ((period_counts) & 1U)))

/** Check if dead time is within valid range (10-bit) */
#define TSG3_IS_VALID_DEADTIME(deadtime)                     (((deadtime) <= (TSG3_MAX_DEADTIME_VALUE)))

/** Check if dead time of HT-PWM mode is within valid range (10-bit, even number only) */
#define TSG3_IS_VALID_HTPWM_DEADTIME(deadtime)               (((deadtime) <= (TSG3_MAX_DEADTIME_VALUE)) && \
                                                              (0U == ((deadtime) & 1U)))

/** Check if dead time of HSP-PWM mode is within valid range */
#define TSG3_IS_VALID_HSP_PWM_DEADTIME(period_counts, deadtime_forward, deadtime_reverse)             \
    ((((period_counts) + (deadtime_forward) + (deadtime_reverse) + 1U) < (TSG3_MAX_COMPARE_VALUE)) && \
     ((period_counts) > (3U * (deadtime_forward))) &&                                                 \
     ((period_counts) > (3U * (deadtime_reverse))) &&                                                 \
     ((0U != (deadtime_forward))) &&                                                                  \
     ((0U != (deadtime_reverse))))

/** Check if carrier and dead time combination is valid */
#define TSG3_IS_VALID_HTPWM_CONFIG(period_counts, deadtime_forward, deadtime_reverse)                                    \
    (TSG3_IS_VALID_HTPWM_CARRIER_PERIOD(period_counts) &&                                                                \
     TSG3_IS_VALID_HTPWM_DEADTIME(deadtime_forward) &&                                                                   \
     TSG3_IS_VALID_HTPWM_DEADTIME(deadtime_reverse) &&                                                                   \
     ((period_counts) > (deadtime_forward)) &&                                                                           \
     ((period_counts) > (deadtime_reverse)) &&                                                                           \
     ((period_counts) > (3U * (((deadtime_forward) > (deadtime_reverse)) ? (deadtime_forward) : (deadtime_reverse)))) && \
     (((uint32_t) (period_counts) + (uint32_t) (deadtime_forward) + (uint32_t) (deadtime_reverse)) <= 0x3FFFEU))

/** Check if A/D trigger events are valid for the specified mode */
#define TSG3_IS_VALID_ADC_TRIGGER_EVENTS(operation_mode, adc_events, deadtime_forward, deadtime_reverse) \
    (((TSG3_OPERATION_MODE_HT_PWM == (operation_mode)) ||                                                \
      (0U == ((uint16_t) (adc_events) & ((uint16_t) TSG3_ADC_TRIGGER_PEAK_SUB_DOWN |                     \
                                         (uint16_t) TSG3_ADC_TRIGGER_VALLEY_SUB_UP |                     \
                                         (uint16_t) TSG3_ADC_TRIGGER_DCMP2E_DOWN |                       \
                                         (uint16_t) TSG3_ADC_TRIGGER_DCMP1E_DOWN |                       \
                                         (uint16_t) TSG3_ADC_TRIGGER_DCMP0E_DOWN |                       \
                                         (uint16_t) TSG3_ADC_TRIGGER_VALLEY_INT)))) &&                   \
     ((TSG3_OPERATION_MODE_HT_PWM != (operation_mode)) ||                                                \
      (((0U == (deadtime_forward)) || (0U != (deadtime_reverse)) ||                                      \
        (0U == ((uint16_t) (adc_events) & ((uint16_t) TSG3_ADC_TRIGGER_PEAK_SUB_DOWN)))) &&              \
       ((0U != (deadtime_forward)) || (0U == (deadtime_reverse)) ||                                      \
        (0U == ((uint16_t) (adc_events) & ((uint16_t) TSG3_ADC_TRIGGER_VALLEY_SUB_UP)))))))

/** Check if duty cycle value (HT-PWM mode) is within valid range */
#define TSG3_IS_VALID_HTPWM_DUTY_CYCLE(duty_cycle, period_counts, deadtime_forward, deadtime_reverse) \
    ((duty_cycle) <= ((period_counts) + (deadtime_forward) + (deadtime_reverse)))

/** Check if duty cycle value (SP-PWM mode) is within valid range */
#define TSG3_IS_VALID_SP_PWM_DUTY_CYCLE(duty_cycle, shift_width) \
    (((duty_cycle) + (shift_width)) <= (TSG3_MAX_COMPARE_VALUE))

/** Check if duty cycle value (HSP-PWM mode) is within valid range */
#define TSG3_IS_VALID_HSP_PWM_DUTY_CYCLE(duty_cycle, period_counts, deadtime_forward, deadtime_reverse) \
    (((duty_cycle) <= ((period_counts) + (deadtime_forward) + (deadtime_reverse) + 1U)) &&              \
     ((duty_cycle) <= (TSG3_MAX_COMPARE_VALUE)))

/** Check if asymmetric timing values are valid (even numbers only) */
#define TSG3_IS_VALID_ASYMMETRIC_TIMING(timing_value) \
    (((timing_value) <= (TSG3_MAX_COMPARE_VALUE)) && (0U == ((timing_value) & 1U)))

/** Check if asymmetric duty cycle configuration is valid for HT-PWM mode */
#define TSG3_IS_VALID_ASYMMETRIC_DUTY_CONFIG(cmp_odd_timing,             \
                                             cmp_even_timing,            \
                                             period_counts,              \
                                             deadtime_forward,           \
                                             deadtime_reverse)           \
    (TSG3_IS_VALID_ASYMMETRIC_TIMING(cmp_odd_timing) &&                  \
     TSG3_IS_VALID_ASYMMETRIC_TIMING(cmp_even_timing) &&                 \
     (((deadtime_forward) + (deadtime_reverse)) <= (cmp_odd_timing)) &&  \
     ((cmp_odd_timing) <= (period_counts)) &&                            \
     (((deadtime_forward) + (deadtime_reverse)) <= (cmp_even_timing)) && \
     ((cmp_even_timing) <= (period_counts)))

/** Check if compare register is in range (1-12) */
#define TSG3_IS_VALID_COMPARE_REGISTER(cmp_reg)    ((0U != (cmp_reg)) && (0U == ((cmp_reg) & ~0x1FFEU)))

/** Check if compare value is within valid range (18-bit) */
#define TSG3_IS_VALID_COMPARE_VALUE(value)         ((value) <= (TSG3_MAX_COMPARE_VALUE))

/** Check if compare value (120-DC mode) is within valid range */
#define TSG3_IS_VALID_120_DC_COMPARE_VALUE(value, period_counts) \
    (((value) <= (uint32_t) (period_counts + 1U)) &&             \
     ((value) <= (TSG3_MAX_COMPARE_VALUE)))

/** Check if PWM shift width (HSP-PWM) is within valid range */
#define TSG3_IS_VALID_HSP_PWM_SHIFT_WIDTH(shift_width, period_counts) \
    ((shift_width) <= (period_counts))

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup TSG3
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** TSG3 Operation Mode */
typedef enum e_tsg3_operation_mode     /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    TSG3_OPERATION_MODE_PWM     = 0U,  ///< Standard PWM mode
    TSG3_OPERATION_MODE_HT_PWM  = 1U,  ///< High accuracy Triangular PWM mode
    TSG3_OPERATION_MODE_SP_PWM  = 2U,  ///< Shifted-Pulse PWM mode
    TSG3_OPERATION_MODE_120_DC  = 3U,  ///< 120 Degree Control mode
    TSG3_OPERATION_MODE_HSP_PWM = 4U,  ///< High accuracy Shifted-Pulse PWM mode
} tsg3_operation_mode_t;

/** TSG3 Unit */
typedef enum e_tsg3_unit
{
    TSG3_UNIT_0 = 0U,                  ///< TSG3 Unit 0 (TSG30)
    TSG3_UNIT_1 = 1U,                  ///< TSG3 Unit 1 (TSG31)
    TSG3_UNIT_2 = 2U,                  ///< TSG3 Unit 2 (TSG32)
} tsg3_unit_t;

/** TSG3 PWM Output Pins Name */
typedef enum e_tsg3_pwm_pin_name
{
    TSG3_PWM_PIN_NAME_O1 = 0U,         ///< PWM Output pin name is TSG3nO1
    TSG3_PWM_PIN_NAME_O2 = 1U,         ///< PWM Output pin name is TSG3nO2
    TSG3_PWM_PIN_NAME_O3 = 2U,         ///< PWM Output pin name is TSG3nO3
    TSG3_PWM_PIN_NAME_O4 = 3U,         ///< PWM Output pin name is TSG3nO4
    TSG3_PWM_PIN_NAME_O5 = 4U,         ///< PWM Output pin name is TSG3nO5
    TSG3_PWM_PIN_NAME_O6 = 5U,         ///< PWM Output pin name is TSG3nO6
} tsg3_pwm_pin_name_t;

/** TSG3 Output Pins Level */
typedef enum e_tsg3_pin_level
{
    TSG3_PIN_LEVEL_LOW  = 0U,          ///< Output pin level is low
    TSG3_PIN_LEVEL_HIGH = 1U,          ///< Output pin level is high
} tsg3_pin_level_t;

/** TSG3 Count Clock */
typedef enum e_tsg3_count_clock
{
    TSG3_COUNT_CLOCK_PCLK = 0U,                   ///< Selects PCLK as a count clock
    TSG3_COUNT_CLOCK_PCLK_WHEN_ENABLE_INPUT = 1U, ///< Counted by PCLK when clock enable input (TSG3nCLKI) is high level
} tsg3_count_clock_t;

/** TSG3 120-DC Mode Pattern output trigger */
typedef enum e_tsg3_pattern_output_trigger
{
    TSG3_PATTERN_OUTPUT_TRIGGER_DISABLE = 0U, ///< Disables the TSG3nPTSI0 to TSG3nPTSI2 and TSG3nOPCI0, and TSG3nOPCI1 inputs.
    TSG3_PATTERN_OUTPUT_TRIGGER_ENABLE  = 1U, ///< Enables TSG3nPTSI0 to TSG3nPTSI2 and TSG3nOPCI0, and TSG3nOPCI1 inputs.
} tsg3_pattern_output_trigger_t;

/** TSG3 120-DC Mode Control Method */
typedef enum e_tsg3_control_method
{
    TSG3_PATTERN_SWITCH_METHOD = 0U,   ///< 120-DC Mode Pattern switch method, switches the output pattern by the external pattern input pins (TSG3nPTSI0 to TSG3nPTSI2)
    TSG3_TRIGGER_SWITCH_METHOD = 1U,   ///< 120-DC Mode Trigger switch method, switches the output pattern by the rising edge of the TSG3nOPCI0 and TSG3nOPCI1
} tsg3_control_method_t;

/** TSG3 120-DC Mode Output Switch Timing (TSG3nCTL8.TSG3nS120DCO bit) */
typedef enum e_tsg3_output_switch_timing
{
    TSG3_OUTPUT_SWITCH_TIMING_IMMEDIATELY = 0U, ///< When input patterns are changed, the main counter (TSG3nCNTE) is cleared and the change of patterns is immediately reflected to timer output.
    TSG3_OUTPUT_SWITCH_TIMING_NEXT_CYCLE  = 1U, ///< When input patterns are changed, the change of input patterns is reflected to timer output at the next timer cycle (after a match of the main counter (TSG3nCNTE) with TSG3nCMP0E).
} tsg3_output_switch_timing_t;

/** TSG3 Pattern Output Order */
typedef enum e_tsg3_pattern_output_order
{
    TSG3_PATTERN_OUTPUT_ORDER_NORMAL  = 0U, ///< Switches the timer output (TSG3nO1 to TSG3nO6) in the normal rotation.
    TSG3_PATTERN_OUTPUT_ORDER_REVERSE = 1U, ///< Switches the timer output (TSG3nO1 to TSG3nO6) in the reverse rotation.
} tsg3_pattern_output_order_t;

/** TSG3 Output Electric Current Direction */
typedef enum e_tsg3_output_electric_current_direction
{
    TSG3_OUTPUT_ELECTRIC_CURRENT_DIRECTION_NORMAL  = 0U, ///< Normal electric current direction.
    TSG3_OUTPUT_ELECTRIC_CURRENT_DIRECTION_REVERSE = 1U, ///< Reverse electric current direction.
} tsg3_output_electric_current_direction_t;

/** TSG3 120-DC Mode Pattern Output Control */
typedef enum e_tsg3_pattern_output_control
{
    TSG3_PATTERN_OUTPUT_CONTROL_0 = (uint32_t) 0U, ///< Fixed low level
    TSG3_PATTERN_OUTPUT_CONTROL_1 = (uint32_t) 1U, ///< PWM output set by TSG3nCMP1E (odd pins) or TSG3nCMP3E (even pins)
    TSG3_PATTERN_OUTPUT_CONTROL_2 = (uint32_t) 2U, ///< PWM output set by TSG3nCMP2E (odd pins) or TSG3nCMP4E (even pins)
    TSG3_PATTERN_OUTPUT_CONTROL_3 = (uint32_t) 3U, ///< PWM output set by TSG3nCMP5E (odd pins) or TSG3nCMP7E (even pins)
    TSG3_PATTERN_OUTPUT_CONTROL_4 = (uint32_t) 4U, ///< PWM output set by TSG3nCMP6E (odd pins) or TSG3nCMP8E (even pins)
    TSG3_PATTERN_OUTPUT_CONTROL_5 = (uint32_t) 5U, ///< PWM output set by TSG3nCMP9E (odd pins) or TSG3nCMP11E (even pins)
    TSG3_PATTERN_OUTPUT_CONTROL_6 = (uint32_t) 6U, ///< PWM output set by TSG3nCMP10E (odd pins) or TSG3nCMP12E (even pins)
    TSG3_PATTERN_OUTPUT_CONTROL_7 = (uint32_t) 7U, ///< Fixed high level
} tsg3_pattern_output_control_t;                   /* PRQA S 1535 # Advisory R-2.3 */

/** TSG3 Output Pins Active Level */
typedef enum e_tsg3_active_level
{
    TSG3_ACTIVE_LEVEL_HIGH = 0U,       ///< Output pin active level is high
    TSG3_ACTIVE_LEVEL_LOW  = 1U,       ///< Output pin active level is low
} tsg3_active_level_t;

/** TSG3 Output Pins Latch Level */
typedef enum e_tsg3_latch_level
{
    TSG3_LATCH_LEVEL_LOW  = 0U,        ///< Output pin latch level is low
    TSG3_LATCH_LEVEL_HIGH = 1U,        ///< Output pin latch level is high
} tsg3_latch_level_t;

/** TSG3 Output Pin Control */
typedef enum e_tsg3_output_control
{
    TSG3_OUTPUT_CONTROL_ENABLE  = 0U,  ///< Output pin control is enabled
    TSG3_OUTPUT_CONTROL_DISABLE = 1U,  ///< Output pin control is disabled
} tsg3_output_control_t;

/** TSG3 Output Level */
typedef enum e_tsg3_output_level
{
    TSG3_OUTPUT_LEVEL_NORMAL   = 0U,   ///< Output pin normal level
    TSG3_OUTPUT_LEVEL_REVERSED = 1U,   ///< Output pin reversed level
} tsg3_output_level_t;

/** TSG3 PWM Phase Selection for duty cycle setting */
typedef enum e_tsg3_pwm_phase
{
    TSG3_PWM_PHASE_U = 0U,             ///< U Phase (TSG3nO1/TSG3nO2) - Motor control U phase
    TSG3_PWM_PHASE_V = 1U,             ///< V Phase (TSG3nO3/TSG3nO4) - Motor control V phase
    TSG3_PWM_PHASE_W = 2U,             ///< W Phase (TSG3nO5/TSG3nO6) - Motor control W phase
} tsg3_pwm_phase_t;

/** Diagnostic output pulse width selection */
typedef enum e_tsg3_diagnostic_pulse_width
{
    TSG3_DIAGNOSTIC_PULSE_WIDTH_8_CLOCK  = 0U, ///< The diagnostic output pulse width is set to 8 clocks
    TSG3_DIAGNOSTIC_PULSE_WIDTH_16_CLOCK = 1U, ///< The diagnostic output pulse width is set to 16 clocks
} tsg3_diagnostic_pulse_width_t;

/** Output Signal Selection for TSG3nO7 */
typedef enum e_tsg3_o7_signal
{
    TSG3_O7_SIGNAL_ADC_TRIGGER = 0U,   ///< A/D conversion trigger output
    TSG3_O7_SIGNAL_DIAGNOSTIC  = 1U,   ///< Diagnostic output
} tsg3_o7_signal_t;

/** Counter Selection for TSG3nO0 Signal */
typedef enum e_tsg3_o0_signal
{
    TSG3_O0_SIGNAL_18BIT_COUNTER     = 0U, ///< Up/down count flag of 18-bit counter (valid only in HT-PWM mode)
    TSG3_O0_SIGNAL_18BIT_SUB_COUNTER = 1U, ///< Up/down count flag of 18-bit sub-counter (valid only in HT-PWM mode)
} tsg3_o0_signal_t;

/** TSG3 Interrupt Control */
typedef enum e_tsg3_interrupt_control
{
    TSG3_INTERRUPT_CONTROL_DISABLE = 0U, ///< Interrupt is disabled
    TSG3_INTERRUPT_CONTROL_ENABLE  = 1U, ///< Interrupt is enabled
} tsg3_interrupt_control_t;

/** TSG3 Rewrite Trigger Method */
typedef enum e_tsg3_rewrite_trigger
{
    TSG3_REWRITE_TRIGGER_BY_CMP_REG_1 = 0U, ///< Rewrite compare registers except compare register 1 will not enable reload.
    TSG3_REWRITE_TRIGGER_INDEPENDENCE = 1U, ///< Rewrite any compare registers will enable reload, only perform once rewrite per period.
} tsg3_rewrite_trigger_t;

/** TSG3 Rewrite Mode Method Selection */
typedef enum e_tsg3_rewrite_mode
{
    TSG3_REWRITE_MODE_SIMULTANEOUS = 0U, ///< Simultaneous rewrite mode (reload)
    TSG3_REWRITE_MODE_ANYTIME      = 1U, ///< Anytime rewrite mode
} tsg3_rewrite_mode_t;

/** TSG3 Reload Request Status */
typedef enum e_tsg3_reload_request
{
    TSG3_RELOAD_REQUEST_COMPLETED = 0U, ///< No reload request or reload has completed
    TSG3_RELOAD_REQUEST_PENDING   = 1U, ///< There is a reload request
} tsg3_reload_request_t;

/** TSG3 Reload Timing Selection */
typedef enum e_tsg3_reload_timing
{
    TSG3_RELOAD_TIMING_PEAK_VALLEY     = 0U, ///< Peak and Valley Reload Timing
    TSG3_RELOAD_TIMING_PEAK_VALLEY_INT = 1U, ///< Peak and Valley Interrupt Timing
} tsg3_reload_timing_t;

/** TSG3 Reload Control */
typedef enum e_tsg3_reload_control
{
    TSG3_RELOAD_CONTROL_DISABLE = 0U,  ///< Reload operation disabled
    TSG3_RELOAD_CONTROL_ENABLE  = 1U,  ///< Reload operation enabled
} tsg3_reload_control_t;

/** TSG3 Warning interrupt detection */
typedef enum e_tsg3_warning_detection
{
    TSG3_WARNING_DETECTION_ABNORMAL_TOGGLE_DISABLE  = 0x00U, ///< Disables detection of an abnormal toggle of the TSG3nPTSI2-0 pins.
    TSG3_WARNING_DETECTION_ABNORMAL_TOGGLE_ENABLE   = 0x02U, ///< Enables detection of an abnormal toggle of the TSG3nPTSI2-0 pins.
    TSG3_WARNING_DETECTION_ABNORMAL_TOGGLE_AUTO     = 0x03U, ///< When an abnormal toggle is detected, the pattern output switch trigger is automatically switched from trigger switch to pattern switch
    TSG3_WARNING_DETECTION_REVERSE_PATTERN          = 0x04U, ///< Indicates whether reversal of the TSG3nPTSI0 to TSG3nPTSI2 input order is detected
    TSG3_WARNING_DETECTION_NOISE_GENERATION         = 0x08U, ///< Indicates whether noise on TSG3nPTSI0 to TSG3nPTSI2 is detected.
    TSG3_WARNING_DETECTION_SIMULTANEOUS_TRIGGER     = 0x10U, ///< Indicates whether simultaneous generation of the TSG3nOPCI0 and TSG3nOPCI1 triggers is detected.
    TSG3_WARNING_DETECTION_PATTERN_ERROR            = 0x20U, ///< Indicates whether an abnormal input (000B or 111B is input to TSG3nPTSI0 to TSG3nPTSI2) is detected
    TSG3_WARNING_DETECTION_PATTERN_PHASE_DIFFERENCE = 0x40U, ///< Detection of the pattern phase difference between the TSG3nPTSI2-0 and TSG3nOPF2-0
} tsg3_warning_detection_t;

/** TSG3 Interrupt Skipping Rate */
typedef enum e_tsg3_int_skipping_rate
{
    TSG3_INT_SKIPPING_RATE_1_1  = 0x00U, ///< Skipping Disabled (00000)
    TSG3_INT_SKIPPING_RATE_1_2  = 0x01U, ///< Skipping rate: 1/2 (00001)
    TSG3_INT_SKIPPING_RATE_1_3  = 0x02U, ///< Skipping rate: 1/3 (00010)
    TSG3_INT_SKIPPING_RATE_1_4  = 0x03U, ///< Skipping rate: 1/4 (00011)
    TSG3_INT_SKIPPING_RATE_1_5  = 0x04U, ///< Skipping rate: 1/5 (00100)
    TSG3_INT_SKIPPING_RATE_1_6  = 0x05U, ///< Skipping rate: 1/6 (00101)
    TSG3_INT_SKIPPING_RATE_1_7  = 0x06U, ///< Skipping rate: 1/7 (00110)
    TSG3_INT_SKIPPING_RATE_1_8  = 0x07U, ///< Skipping rate: 1/8 (00111)
    TSG3_INT_SKIPPING_RATE_1_9  = 0x08U, ///< Skipping rate: 1/9 (01000)
    TSG3_INT_SKIPPING_RATE_1_10 = 0x09U, ///< Skipping rate: 1/10 (01001)
    TSG3_INT_SKIPPING_RATE_1_11 = 0x0AU, ///< Skipping rate: 1/11 (01010)
    TSG3_INT_SKIPPING_RATE_1_12 = 0x0BU, ///< Skipping rate: 1/12 (01011)
    TSG3_INT_SKIPPING_RATE_1_13 = 0x0CU, ///< Skipping rate: 1/13 (01100)
    TSG3_INT_SKIPPING_RATE_1_14 = 0x0DU, ///< Skipping rate: 1/14 (01101)
    TSG3_INT_SKIPPING_RATE_1_15 = 0x0EU, ///< Skipping rate: 1/15 (01110)
    TSG3_INT_SKIPPING_RATE_1_16 = 0x0FU, ///< Skipping rate: 1/16 (01111)
    TSG3_INT_SKIPPING_RATE_1_17 = 0x10U, ///< Skipping rate: 1/17 (10000)
    TSG3_INT_SKIPPING_RATE_1_18 = 0x11U, ///< Skipping rate: 1/18 (10001)
    TSG3_INT_SKIPPING_RATE_1_19 = 0x12U, ///< Skipping rate: 1/19 (10010)
    TSG3_INT_SKIPPING_RATE_1_20 = 0x13U, ///< Skipping rate: 1/20 (10011)
    TSG3_INT_SKIPPING_RATE_1_21 = 0x14U, ///< Skipping rate: 1/21 (10100)
    TSG3_INT_SKIPPING_RATE_1_22 = 0x15U, ///< Skipping rate: 1/22 (10101)
    TSG3_INT_SKIPPING_RATE_1_23 = 0x16U, ///< Skipping rate: 1/23 (10110)
    TSG3_INT_SKIPPING_RATE_1_24 = 0x17U, ///< Skipping rate: 1/24 (10111)
    TSG3_INT_SKIPPING_RATE_1_25 = 0x18U, ///< Skipping rate: 1/25 (11000)
    TSG3_INT_SKIPPING_RATE_1_26 = 0x19U, ///< Skipping rate: 1/26 (11001)
    TSG3_INT_SKIPPING_RATE_1_27 = 0x1AU, ///< Skipping rate: 1/27 (11010)
    TSG3_INT_SKIPPING_RATE_1_28 = 0x1BU, ///< Skipping rate: 1/28 (11011)
    TSG3_INT_SKIPPING_RATE_1_29 = 0x1CU, ///< Skipping rate: 1/29 (11100)
    TSG3_INT_SKIPPING_RATE_1_30 = 0x1DU, ///< Skipping rate: 1/30 (11101)
    TSG3_INT_SKIPPING_RATE_1_31 = 0x1EU, ///< Skipping rate: 1/31 (11110)
    TSG3_INT_SKIPPING_RATE_1_32 = 0x1FU, ///< Skipping rate: 1/32 (11111)
} tsg3_int_skipping_rate_t;

/** TSG3 A/D Conversion Trigger Event */
typedef enum e_tsg3_adc_trigger
{
    TSG3_ADC_TRIGGER_NONE          = 0x000U, ///< No ADC trigger event is selected
    TSG3_ADC_TRIGGER_VALLEY_INT    = 0x001U, ///< ATx0: Valley interrupt timing for counter during up counting
    TSG3_ADC_TRIGGER_PEAK_INT      = 0x002U, ///< ATx1: Peak interrupt timing for counter during down counting
    TSG3_ADC_TRIGGER_DCMP0E_UP     = 0x004U, ///< ATx2: Match timing with DCMP0E for counter during up counting
    TSG3_ADC_TRIGGER_DCMP0E_DOWN   = 0x008U, ///< ATx3: Match timing with DCMP0E for counter during down counting
    TSG3_ADC_TRIGGER_DCMP1E_UP     = 0x010U, ///< ATx4: Match timing with DCMP1E for counter during up counting
    TSG3_ADC_TRIGGER_DCMP1E_DOWN   = 0x020U, ///< ATx5: Match timing with DCMP1E for counter during down counting
    TSG3_ADC_TRIGGER_DCMP2E_UP     = 0x040U, ///< ATx6: Match timing with DCMP2E for counter during up counting
    TSG3_ADC_TRIGGER_DCMP2E_DOWN   = 0x080U, ///< ATx7: Match timing with DCMP2E for counter during down counting
    TSG3_ADC_TRIGGER_VALLEY_SUB_UP = 0x100U, ///< ATx8: Valley timing for sub-counter during up counting
    TSG3_ADC_TRIGGER_PEAK_SUB_DOWN = 0x200U, ///< ATx9: Peak timing for sub-counter during down counting
} tsg3_adc_trigger_t;

/** TSG3 A/D Conversion Trigger Skipping Rate */
typedef enum e_tsg3_adc_skipping_rate
{
    TSG3_ADC_SKIPPING_RATE_1_1 = 0x00U, ///< Skipping Disabled (1/1 - no skipping)
    TSG3_ADC_SKIPPING_RATE_1_2 = 0x01U, ///< Skipping rate: 1/2
    TSG3_ADC_SKIPPING_RATE_1_4 = 0x02U, ///< Skipping rate: 1/4
    TSG3_ADC_SKIPPING_RATE_1_8 = 0x03U, ///< Skipping rate: 1/8
} tsg3_adc_skipping_rate_t;

/** TSG3 Status Flag Positions */
typedef enum e_tsg3_flags_pos
{
    TSG3_OPERATION_STATUS_FLAG_POS                                    = 0U,  ///< Operation status flag (TSG3nTE)
    TSG3_RELOAD_REQUEST_FLAG_POS                                      = 1U,  ///< Reload request flag (TSG3nRSF)
    TSG3_SUB_COUNTER_COUNT_DIRECTION_FLAG_POS                         = 2U,  ///< Sub counter up count flag (TSG3nSUF)
    TSG3_MAIN_COUNTER_COUNT_DIRECTION_FLAG_POS                        = 3U,  ///< Main counter up count flag (TSG3nCUF)
    TSG3_TIMER_OUTPUT_PATTERN_FLAG_POS                                = 8U,  ///< Timer output pattern flag (TSG3nOPF[2:0])
    TSG3_PATTERN_ORDER_DETECTION_FLAG_POS                             = 11U, ///< Pattern order detection flag (TSG3nTSF)
    TSG3_PIN_ABNORMAL_TOGGLE_DETECTION_FLAG_POS                       = 17U, ///< TSG3nPTSI2 to TSG3nPTSI0 pin abnormal toggle detection flag (TSG3nPTF)
    TSG3_PATTERN_REVERSAL_DETECTION_FLAG_POS                          = 18U, ///< Pattern reversal detection flag (TSG3nPRF)
    TSG3_NOISE_DETECTION_FLAG_POS                                     = 19U, ///< Noise Detection Flag (TSG3nNDF)
    TSG3_SIGNAL_SIMULTANEOUS_TRIGGER_DETECTION_FLAG_POS               = 20U, ///< TSG3nOPCI0 and TSG3nOPCI1 signal simultaneous trigger detection flag (TSG3nTDF)
    TSG3_PATTERN_ERROR_DETECTION_FLAG_POS                             = 21U, ///< Pattern error detection flag (TSG3nPEF)
    TSG3_PATTERN_PHASE_DIFFERENCE_DETECTION_FLAG_POS                  = 22U, ///< Pattern phase difference detection flag (TSG3nPPF)
    TSG3_PATTERN_U_PHASE_SIMULTANEOUS_ACTIVE_STATE_DETECTION_FLAG_POS = 23U, ///< Positive phase and inverse phase simultaneous active state detection flag of TSG3nO1 and TSG3nO2 (TSG3nTBF0)
    TSG3_PATTERN_V_PHASE_SIMULTANEOUS_ACTIVE_STATE_DETECTION_FLAG_POS = 24U, ///< Positive phase and inverse phase simultaneous active state detection flag of TSG3nO3 and TSG3nO4 (TSG3nTBF1)
    TSG3_PATTERN_W_PHASE_SIMULTANEOUS_ACTIVE_STATE_DETECTION_FLAG_POS = 25U, ///< Positive phase and inverse phase simultaneous active state detection flag of TSG3nO5 and TSG3nO6 (TSG3nTBF2)
} tsg3_flags_pos_t;                                                          /* PRQA S 1535 # Advisory R-2.3 */

/** TSG3 Status Flag Bitmasks */
typedef enum e_tsg3_flags_msk
{
    TSG3_OPERATION_STATUS_FLAG_MSK                                    = 0x00000001U, ///< Operation status flag (TSG3nTE)
    TSG3_RELOAD_REQUEST_FLAG_MSK                                      = 0x00000002U, ///< Reload request flag (TSG3nRSF)
    TSG3_SUB_COUNTER_COUNT_DIRECTION_FLAG_MSK                         = 0x00000004U, ///< Sub counter up count flag (TSG3nSUF)
    TSG3_MAIN_COUNTER_COUNT_DIRECTION_FLAG_MSK                        = 0x00000008U, ///< Main counter up count flag (TSG3nCUF)
    TSG3_TIMER_OUTPUT_PATTERN_FLAG_MSK                                = 0x00000700U, ///< Timer output pattern flag (TSG3nOPF[2:0])
    TSG3_PATTERN_ORDER_DETECTION_FLAG_MSK                             = 0x00000800U, ///< Pattern order detection flag (TSG3nTSF)
    TSG3_PIN_ABNORMAL_TOGGLE_DETECTION_FLAG_MSK                       = 0x00020000U, ///< TSG3nPTSI2 to TSG3nPTSI0 pin abnormal toggle detection flag (TSG3nPTF)
    TSG3_PATTERN_REVERSAL_DETECTION_FLAG_MSK                          = 0x00040000U, ///< Pattern reversal detection flag (TSG3nPRF)
    TSG3_NOISE_DETECTION_FLAG_MSK                                     = 0x00080000U, ///< Noise Detection Flag (TSG3nNDF)
    TSG3_SIGNAL_SIMULTANEOUS_TRIGGER_DETECTION_FLAG_MSK               = 0x00100000U, ///< TSG3nOPCI0 and TSG3nOPCI1 signal simultaneous trigger detection flag (TSG3nTDF)
    TSG3_PATTERN_ERROR_DETECTION_FLAG_MSK                             = 0x00200000U, ///< Pattern error detection flag (TSG3nPEF)
    TSG3_PATTERN_PHASE_DIFFERENCE_DETECTION_FLAG_MSK                  = 0x00400000U, ///< Pattern phase difference detection flag (TSG3nPPF)
    TSG3_PATTERN_U_PHASE_SIMULTANEOUS_ACTIVE_STATE_DETECTION_FLAG_MSK = 0x00800000U, ///< Positive phase and inverse phase simultaneous active state detection flag of TSG3nO1 and TSG3nO2 (TSG3nTBF0)
    TSG3_PATTERN_V_PHASE_SIMULTANEOUS_ACTIVE_STATE_DETECTION_FLAG_MSK = 0x01000000U, ///< Positive phase and inverse phase simultaneous active state detection flag of TSG3nO3 and TSG3nO4 (TSG3nTBF1)
    TSG3_PATTERN_W_PHASE_SIMULTANEOUS_ACTIVE_STATE_DETECTION_FLAG_MSK = 0x02000000U, ///< Positive phase and inverse phase simultaneous active state detection flag of TSG3nO5 and TSG3nO6 (TSG3nTBF2)
} tsg3_flags_msk_t;                                                                  /* PRQA S 1535 # Advisory R-2.3 */

/** TSG3 Terminal Control Method */
typedef enum e_tsg3_terminal_control_method
{
    TSG3_TERMINAL_CONTROL_METHOD_SCI = 0U, ///< Set and Clear Input terminal control
    TSG3_TERMINAL_CONTROL_METHOD_PI  = 1U, ///< Phase Input terminal control
} tsg3_terminal_control_method_t;

/** TSG3 Software Output Control Pattern Selection */
typedef enum e_tsg3_software_output_pattern
{
    TSG3_SOFTWARE_OUTPUT_PATTERN_101 = 0x05U, ///< Pattern 101 (TSG3nOPF2-0 = 101)
    TSG3_SOFTWARE_OUTPUT_PATTERN_100 = 0x04U, ///< Pattern 100 (TSG3nOPF2-0 = 100)
    TSG3_SOFTWARE_OUTPUT_PATTERN_110 = 0x06U, ///< Pattern 110 (TSG3nOPF2-0 = 110)
    TSG3_SOFTWARE_OUTPUT_PATTERN_010 = 0x02U, ///< Pattern 010 (TSG3nOPF2-0 = 010)
    TSG3_SOFTWARE_OUTPUT_PATTERN_011 = 0x03U, ///< Pattern 011 (TSG3nOPF2-0 = 011)
    TSG3_SOFTWARE_OUTPUT_PATTERN_001 = 0x01U, ///< Pattern 001 (TSG3nOPF2-0 = 001)
    TSG3_SOFTWARE_OUTPUT_PATTERN_000 = 0x00U, ///< Pattern 000 (TSG3nOPF2-0 = 000)
    TSG3_SOFTWARE_OUTPUT_PATTERN_111 = 0x07U, ///< Pattern 111 (TSG3nOPF2-0 = 111)
} tsg3_software_output_pattern_t;

/** TSG3 Software Output Control Direction */
typedef enum e_tsg3_software_output_direction
{
    TSG3_SOFTWARE_OUTPUT_DIRECTION_NORMAL   = 0U, ///< Normal current direction (TSG3nIDC = 0)
    TSG3_SOFTWARE_OUTPUT_DIRECTION_REVERSED = 1U, ///< Reversed current direction (TSG3nIDC = 1)
} tsg3_software_output_direction_t;

/** TSG3 Triangular Wave Control Mode */
typedef enum e_tsg3_triangular_wave
{
    TSG3_TRIANGULAR_WAVE_SYMMETRIC  = 0U, ///< Symmetric triangular wave control
    TSG3_TRIANGULAR_WAVE_ASYMMETRIC = 1U, ///< Asymmetric triangular wave control
} tsg3_triangular_wave_t;

/** TSG3 Output Pin Configuration */
typedef struct st_tsg3_output_pin_cfg
{
    tsg3_output_control_t output_control; ///< Output control enable/disable
    tsg3_output_level_t   output_level;   ///< Output level normal/reversed
    tsg3_active_level_t   active_level;   ///< Active level high/low
    tsg3_latch_level_t    latch_level;    ///< Latch level high/low
} tsg3_output_pin_cfg_t;

/** TSG3 Compare Match Values Configuration */
typedef struct st_tsg3_compare_match_cfg
{
    uint32_t cmp1e_value;              ///< TSG3nCMP1E compare value (generates INTTSG3nI1)
    uint32_t cmp2e_value;              ///< TSG3nCMP2E compare value (generates INTTSG3nI2)
    uint32_t cmp3e_value;              ///< TSG3nCMP3E compare value (generates INTTSG3nI3)
    uint32_t cmp4e_value;              ///< TSG3nCMP4E compare value (generates INTTSG3nI4)
    uint32_t cmp5e_value;              ///< TSG3nCMP5E compare value (generates INTTSG3nI5)
    uint32_t cmp6e_value;              ///< TSG3nCMP6E compare value (generates INTTSG3nI6)
    uint32_t cmp7e_value;              ///< TSG3nCMP7E compare value (generates INTTSG3nI7)
    uint32_t cmp8e_value;              ///< TSG3nCMP8E compare value (generates INTTSG3nI8)
    uint32_t cmp9e_value;              ///< TSG3nCMP9E compare value (generates INTTSG3nI9)
    uint32_t cmp10e_value;             ///< TSG3nCMP10E compare value (generates INTTSG3nI10)
    uint32_t cmp11e_value;             ///< TSG3nCMP11E compare value (generates INTTSG3nI11)
    uint32_t cmp12e_value;             ///< TSG3nCMP12E compare value (generates INTTSG3nI12)
} tsg3_compare_match_cfg_t;

/** TSG3 120-DC Mode Output Pattern */
typedef struct st_tsg3_120_dc_mode_output_pattern
{
    uint32_t pat0 : 3;                 ///< PAT0T (odd pins) or PAT0B (even pins)
    uint32_t pat1 : 3;                 ///< PAT1T (odd pins) or PAT1B (even pins)
    uint32_t pat2 : 3;                 ///< PAT2T (odd pins) or PAT2B (even pins)
    uint32_t pat3 : 3;                 ///< PAT3T (odd pins) or PAT3B (even pins)
    uint32_t pat4 : 3;                 ///< PAT4T (odd pins) or PAT4B (even pins)
    uint32_t pat5 : 3;                 ///< PAT5T (odd pins) or PAT5B (even pins)
} tsg3_120_dc_mode_output_pattern_t;

/** TSG3 Asymmetric Duty Cycle Configuration for individual phases */
typedef struct st_tsg3_asymmetric_duty_cfg
{
    uint32_t cmp_odd_timing;           ///< Timing value for odd compare register (TSG3nCMP1E, CMP5E, CMP9E)
    uint32_t cmp_even_timing;          ///< Timing value for even compare register (TSG3nCMP2E, CMP6E, CMP10E)
} tsg3_asymmetric_duty_cfg_t;

/** TSG3 Interrupt Configuration Entry */
typedef struct st_tsg3_interrupt_cfg
{
    IRQn_Type irq;                     ///< Interrupt vector number
    uint8_t   ipl;                     ///< Interrupt priority level
} tsg3_interrupt_cfg_t;

/** TSG3 Error interrupt infomation */
typedef struct st_tsg3_error_status    /* PRQA S 0635 EOF # DP_MSR_R-6.1_UC1 & DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
{
    uint8_t error_on_phase_u : 1;      ///< Positive phase (TSG3nO1) and inverse phase (TSG3nO2) are active simultaneously
    uint8_t error_on_phase_v : 1;      ///< Positive phase (TSG3nO3) and inverse phase (TSG3nO4) are active simultaneously
    uint8_t error_on_phase_w : 1;      ///< Positive phase (TSG3nO5) and inverse phase (TSG3nO6) are active simultaneously
} tsg3_error_status_t;

/** TSG3 Warning interrupt infomation */
typedef struct st_tsg3_warning_status
{
    uint8_t                          : 1; ///< Reserved bit
    uint8_t abnormal_toggle          : 1; ///< detection of an abnormal toggle of the TSG3nPTSI2-0 pins
    uint8_t reverse_pattern          : 1; ///< Indicates whether reversal of the TSG3nPTSI0 to TSG3nPTSI2 input order is detected
    uint8_t noise_detected           : 1; ///< Indicates whether noise on TSG3nPTSI0 to TSG3nPTSI2 is detected.
    uint8_t simultaneous_trigger     : 1; ///< Indicates whether simultaneous generation of the TSG3nOPCI0 and TSG3nOPCI1 triggers is detected.
    uint8_t pattern_error            : 1; ///< Indicates whether an abnormal input (000B or 111B is input to TSG3nPTSI0 to TSG3nPTSI2) is detected
    uint8_t pattern_phase_difference : 1; ///< Detection of the pattern phase difference between the TSG3nPTSI2-0 and TSG3nOPF2-0
} tsg3_warning_status_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_tsg3_instance_ctrl
{
    uint32_t            open;                                                   ///< Whether or not channel is open
    const timer_cfg_t * p_cfg;                                                  ///< Pointer to initial configurations
    R_TSG31_Type      * p_reg;                                                  ///< Base register for this channel

    tsg3_error_status_t   error_status;                                         ///< Store TSG3 error status when an error interrupt occured
    tsg3_warning_status_t warning_status;                                       ///< Store TSG3 warning status when a warning interrupt occured

    void (* p_callback)(timer_callback_args_t * p_arg);                         ///< Pointer to callback
    timer_callback_args_t * p_callback_memory;                                  ///< Pointer to pre-allocated callback argument
    void const            * p_context;                                          ///< Pointer to context to be passed into callback function
} tsg3_instance_ctrl_t;

/** Optional TSG3 extension data structure.*/
typedef struct st_tsg3_extended_cfg                                             /* PRQA S 3630 # Advisory D-4.8 */
{
    tsg3_unit_t           unit;                                                 ///< TSG3 unit number
    tsg3_operation_mode_t operation_mode;                                       ///< TSG3 operation mode
    tsg3_count_clock_t    count_clock;                                          ///< TSG3 count clock

    uint32_t period_counts;                                                     ///< Carrier period in PCLK counts (TSG3nCMP0E)
    uint16_t deadtime_forward;                                                  ///< Dead time forward switching in PCLK counts (TSG3nDTC0) - 10-bit, even value required in HT-PWM mode
    uint16_t deadtime_reverse;                                                  ///< Dead time reverse switching in PCLK counts (TSG3nDTC1) - 10-bit, even value required in HT-PWM mode

    /* 120-DC mode Configuration */
    tsg3_pattern_output_trigger_t            pattern_control_trigger_enable;    ///< Enables or disables control by the pattern output trigger from input pins - valid only in 120-DC mode and software output control function
    tsg3_control_method_t                    control_method;                    ///< Control method - valid only in 120-DC mode
    tsg3_output_switch_timing_t              output_switch_timing;              ///< Output switch timing - valid only in 120-DC mode
    tsg3_pattern_output_order_t              pattern_output_order;              ///< Pattern output order - valid only in 120-DC mode
    tsg3_output_electric_current_direction_t output_electric_current_direction; ///< Output electric current direction
    tsg3_120_dc_mode_output_pattern_t        odd_output_pattern;                ///< Output pattern for odd pins (TSG3nO1, TSG3nO3, TSG3nO5) - valid only in 120-DC mode
    tsg3_120_dc_mode_output_pattern_t        even_output_pattern;               ///< Output pattern for even pins (TSG3nO2, TSG3nO4, TSG3nO6) - valid only in 120-DC mode

    /* Output Pin Configuration */
    tsg3_output_pin_cfg_t output_pin_o6;                                        ///< TSG3nO6 output pin configuration
    tsg3_output_pin_cfg_t output_pin_o5;                                        ///< TSG3nO5 output pin configuration
    tsg3_output_pin_cfg_t output_pin_o4;                                        ///< TSG3nO4 output pin configuration
    tsg3_output_pin_cfg_t output_pin_o3;                                        ///< TSG3nO3 output pin configuration
    tsg3_output_pin_cfg_t output_pin_o2;                                        ///< TSG3nO2 output pin configuration
    tsg3_output_pin_cfg_t output_pin_o1;                                        ///< TSG3nO1 output pin configuration

    /* Special Output Pin Configuration (TSG3nO7 and TSG3nO0) */
    tsg3_o7_signal_t              output_pin_o7_adc_signal;                     ///< TSG3nO7 ADC signal selection
    tsg3_o0_signal_t              output_pin_o0_counter_signal;                 ///< TSG3nO0 counter signal selection
    tsg3_diagnostic_pulse_width_t diagnostic_output_pulse_width;                ///< Diagnostic output pulse width selection

    /* Error/Warning Interrupt Configuration */
    tsg3_interrupt_control_t error_interrupt_enable;                            ///< Error interrupt generation control
    tsg3_interrupt_control_t warning_interrupt_enable;                          ///< Warning interrupt generation control
    tsg3_warning_detection_t warning_interrupt_detection;                       ///< Warning interrupt events
    tsg3_interrupt_control_t o5_o6_simultaneous_active_detection;               ///< TSG3nO5 and TSG3nO6 simultaneous active states detection
    tsg3_interrupt_control_t o3_o4_simultaneous_active_detection;               ///< TSG3nO3 and TSG3nO4 simultaneous active states detection
    tsg3_interrupt_control_t o1_o2_simultaneous_active_detection;               ///< TSG3nO1 and TSG3nO2 simultaneous active states detection

    /* Peak/Valley Interrupt Configuration */
    tsg3_interrupt_control_t peak_interrupt_enable;                             ///< Peak interrupt timing enable
    tsg3_interrupt_control_t valley_interrupt_enable;                           ///< Valley interrupt timing enable - valid only in HT-PWM mode
    tsg3_int_skipping_rate_t peak_valley_int_skipping_rate;                     ///< Interrupt skipping rate for peak/valley interrupts

    /* Rewrite Mode Configuration */
    tsg3_rewrite_trigger_t rewrite_trigger;                                     ///< Factor to trigger reload new value to compare registers
    tsg3_rewrite_mode_t    rewrite_method_selection;                            ///< Rewrite mode method selection
    tsg3_reload_timing_t   reload_timing_selection;                             ///< Reload timing selection
    tsg3_reload_control_t  peak_reload_enable;                                  ///< Peak reload timing enable
    tsg3_reload_control_t  valley_reload_enable;                                ///< Valley reload timing enable - valid only in HT-PWM mode

    /* A/D Conversion Trigger Configuration */
    tsg3_adc_trigger_t       adc_trigger_0_events;                              ///< A/D Conversion Trigger 0 event selection
    tsg3_adc_trigger_t       adc_trigger_1_events;                              ///< A/D Conversion Trigger 1 event selection
    tsg3_adc_skipping_rate_t adc_trigger_0_skipping_rate;                       ///< A/D Conversion Trigger 0 skipping rate
    tsg3_adc_skipping_rate_t adc_trigger_1_skipping_rate;                       ///< A/D Conversion Trigger 1 skipping rate
    uint32_t                 dcmp0e_value;                                      ///< DCMP0E compare value for A/D trigger
    uint32_t                 dcmp1e_value;                                      ///< DCMP1E compare value for A/D trigger
    uint32_t                 dcmp2e_value;                                      ///< DCMP2E compare value for A/D trigger

    /* Compare Match Configuration */
    tsg3_compare_match_cfg_t compare_match_values;                              ///< Compare match values for TSG3nCMP1E-12E registers

    /* Duty Cycle Configuration */
    uint32_t u_phase_duty_cycle;                                                ///< U Phase duty cycle value (symmetric mode)
    uint32_t v_phase_duty_cycle;                                                ///< V Phase duty cycle value (symmetric mode)
    uint32_t w_phase_duty_cycle;                                                ///< W Phase duty cycle value (symmetric mode)

    /* Shift width */
    uint32_t u_phase_shift_width;                                               ///< U Phase shift width
    uint32_t v_phase_shift_width;                                               ///< V Phase shift width
    uint32_t w_phase_shift_width;                                               ///< W Phase shift width

    /* Triangular Wave Control Mode Configuration */
    tsg3_triangular_wave_t triangular_wave_mode;                                ///< Triangular wave control mode selection

    /* Asymmetric Duty Cycle Configuration (used when triangular_wave_mode = asymmetric) */
    tsg3_asymmetric_duty_cfg_t u_phase_asymmetric_duty;                         ///< U Phase asymmetric duty cycle configuration
    tsg3_asymmetric_duty_cfg_t v_phase_asymmetric_duty;                         ///< V Phase asymmetric duty cycle configuration
    tsg3_asymmetric_duty_cfg_t w_phase_asymmetric_duty;                         ///< W Phase asymmetric duty cycle configuration

    /* Compare Match Interrupt Skipping Configuration */
    tsg3_int_skipping_rate_t compare_match_i3_skipping_rate;                    ///< Compare Match Interrupt 3 (INTTSG3nI3) skipping rate - HT-PWM mode only
    tsg3_int_skipping_rate_t compare_match_i4_skipping_rate;                    ///< Compare Match Interrupt 4 (INTTSG3nI4) skipping rate - HT-PWM mode only

    /* Interrupt Priority Level Configuration */
    uint8_t cmp_match_0_ipl;                                                    ///< Period/Compare Match 0 interrupt priority
    uint8_t cmp_match_1_ipl;                                                    ///< Compare Match 1 interrupt priority
    uint8_t cmp_match_2_ipl;                                                    ///< Compare Match 2 interrupt priority
    uint8_t cmp_match_3_ipl;                                                    ///< Compare Match 3 interrupt priority
    uint8_t cmp_match_4_ipl;                                                    ///< Compare Match 4 interrupt priority
    uint8_t cmp_match_5_ipl;                                                    ///< Compare Match 5 interrupt priority
    uint8_t cmp_match_6_ipl;                                                    ///< Compare Match 6 interrupt priority
    uint8_t cmp_match_7_ipl;                                                    ///< Compare Match 7 interrupt priority
    uint8_t cmp_match_8_ipl;                                                    ///< Compare Match 8 interrupt priority
    uint8_t cmp_match_9_ipl;                                                    ///< Compare Match 9 interrupt priority
    uint8_t cmp_match_10_ipl;                                                   ///< Compare Match 10 interrupt priority
    uint8_t cmp_match_11_ipl;                                                   ///< Compare Match 11 interrupt priority
    uint8_t cmp_match_12_ipl;                                                   ///< Compare Match 12 interrupt priority
    uint8_t peak_ipl;                                                           ///< Peak interrupt priority
    uint8_t valley_ipl;                                                         ///< Valley interrupt priority - valid only in HT-PWM mode
    uint8_t error_ipl;                                                          ///< Error interrupt priority
    uint8_t warning_ipl;                                                        ///< Warning interrupt priority

    /* Interrupt Mapping Number Configuration */
    IRQn_Type cmp_match_0_irq;                                                  ///< Period/Compare Match 0 interrupt
    IRQn_Type cmp_match_1_irq;                                                  ///< Period/Compare Match 1 interrupt
    IRQn_Type cmp_match_2_irq;                                                  ///< Period/Compare Match 2 interrupt
    IRQn_Type cmp_match_3_irq;                                                  ///< Period/Compare Match 3 interrupt
    IRQn_Type cmp_match_4_irq;                                                  ///< Period/Compare Match 4 interrupt
    IRQn_Type cmp_match_5_irq;                                                  ///< Period/Compare Match 5 interrupt
    IRQn_Type cmp_match_6_irq;                                                  ///< Period/Compare Match 6 interrupt
    IRQn_Type cmp_match_7_irq;                                                  ///< Period/Compare Match 7 interrupt
    IRQn_Type cmp_match_8_irq;                                                  ///< Period/Compare Match 8 interrupt
    IRQn_Type cmp_match_9_irq;                                                  ///< Period/Compare Match 9 interrupt
    IRQn_Type cmp_match_10_irq;                                                 ///< Period/Compare Match 10 interrupt
    IRQn_Type cmp_match_11_irq;                                                 ///< Period/Compare Match 11 interrupt
    IRQn_Type cmp_match_12_irq;                                                 ///< Period/Compare Match 12 interrupt
    IRQn_Type peak_irq;                                                         ///< Peak interrupt
    IRQn_Type valley_irq;                                                       ///< Valley interrupt - valid only in HT-PWM mode
    IRQn_Type error_irq;                                                        ///< Error interrupt
    IRQn_Type warning_irq;                                                      ///< Warning interrupt

    ioport_instance_t const * p_ioport;                                         ///< IO Port instance that used for enable noise filter

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE
    transfer_instance_t const * p_transfer;                                     ///< DMA instance that used for feature reload compare register via DMA
#endif
} tsg3_extended_cfg_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_tsg3;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/

fsp_err_t R_TSG3_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_TSG3_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_TSG3_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_TSG3_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                 uint32_t const              compare_match_value,
                                 timer_compare_match_t const match_channel);
fsp_err_t R_TSG3_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_TSG3_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_TSG3_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                             void (                      * p_callback)(timer_callback_args_t * p_arg),
                             void * const                  p_context,
                             timer_callback_args_t * const p_callback_memory);

/* Extra function APIs */
fsp_err_t R_TSG3_DeadTimeReWrite(timer_ctrl_t * const p_ctrl,
                                 uint32_t const       deadtime_forward,
                                 uint32_t const       deadtime_reverse);
fsp_err_t R_TSG3_OutputActiveLevelSet(timer_ctrl_t * const      p_ctrl,
                                      tsg3_pwm_pin_name_t const pin,
                                      tsg3_pin_level_t const    pin_level);
fsp_err_t R_TSG3_AsymmetricDutyCycleSet(timer_ctrl_t * const p_ctrl,
                                        uint32_t const       cmp_odd_timing,
                                        uint32_t const       cmp_even_timing,
                                        uint32_t const       pin);
fsp_err_t R_TSG3_ShiftWidthSet(timer_ctrl_t * const p_ctrl, uint32_t const shift_width, tsg3_pwm_phase_t const phase);
fsp_err_t R_TSG3_StatusFlagsGet(timer_ctrl_t * const p_ctrl, uint32_t * const flags);

/* Software Output Control API */
fsp_err_t R_TSG3_SoftwareOutputControl(timer_ctrl_t * const                   p_ctrl,
                                       tsg3_software_output_direction_t const direction,
                                       tsg3_software_output_pattern_t const   pattern);
fsp_err_t R_TSG3_SoftwareOutputControlRelease(timer_ctrl_t * const p_ctrl);

/* 120-DC Mode APIs */
fsp_err_t R_TSG3_OutputPatternSet(timer_ctrl_t * const p_ctrl, tsg3_software_output_pattern_t const output_pattern);
fsp_err_t R_TSG3_ElectricCurrentDirectionSet(timer_ctrl_t * const                           p_ctrl,
                                             tsg3_output_electric_current_direction_t const output_electric_current_direction);
fsp_err_t R_TSG3_ControlMethodSet(timer_ctrl_t * const p_ctrl, tsg3_control_method_t const control_method);
fsp_err_t R_TSG3_PatternOutputOrderSet(timer_ctrl_t * const              p_ctrl,
                                       tsg3_pattern_output_order_t const pattern_output_order);

/* ESW Function APIs */
fsp_err_t R_TSG3_ESWFunctionEnable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TSG3_ESWFunctionDisable(timer_ctrl_t * const p_ctrl);

/* Terminal Control Function */
fsp_err_t R_TSG3_TerminalControlEnable(timer_ctrl_t * const                 p_ctrl,
                                       tsg3_terminal_control_method_t const terminal_control_method);
fsp_err_t R_TSG3_TerminalControlDisable(timer_ctrl_t * const p_ctrl);

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE

/* DMA reload function */
fsp_err_t R_TSG3_TriggerDmaReload(timer_ctrl_t * const p_ctrl, transfer_info_t * p_info);

#endif

/*******************************************************************************************************************//**
 * @} (end defgroup TSG3)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_TSG3_H */
