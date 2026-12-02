/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_DFE_H
#define R_DFE_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup DFE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_dfe_cfg.h"
#include "r_dfe_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "DFE" in ASCII, used to determine if channel is open. */
#define DFE_OPEN                                   (0x44534645U)
#define DFE_CLOSE                                  (0x00000000U)

#define DFE_UNIT_0                                 (0U)
#define DFE_UNIT_1                                 (1U) /* PRQA S 1534 EOF # Advisory R-2.5 */

#define DFE_CHANNEL_0                              (0U)
#define DFE_CHANNEL_1                              (1U)
#define DFE_CHANNEL_2                              (2U)
#define DFE_CHANNEL_3                              (3U)
#define DFE_CHANNEL_4                              (4U)
#define DFE_CHANNEL_5                              (5U)
#define DFE_CHANNEL_6                              (6U)
#define DFE_CHANNEL_7                              (7U)
#define DFE_CHANNEL_8                              (8U)
#define DFE_CHANNEL_9                              (9U)
#define DFE_CHANNEL_10                             (10U)
#define DFE_CHANNEL_11                             (11U)
#define DFE_CHANNEL_12                             (12U)
#define DFE_CHANNEL_13                             (13U)
#define DFE_CHANNEL_14                             (14U)
#define DFE_CHANNEL_15                             (15U)

#define DFE_MAX_SUB_CIRCUIT                        (3U)
#define DFE_MAX_CAPTURE_CIRCUIT                    (3U)
#define DFE_MAX_BUFFER_A                           (8U)

#define DFE_REG_BASE_ADDR_OFFSET                   (0x00018000U)
#define DFE_MAX_IIR_STAGE                          (3U)
#define DFE_MAX_FIR_COEFF                          (64U)

#define DFE_COMPARISON_TARGET_SELECT_CP0_OR_CPA    ((uint32_t) (((uint32_t) 0U << 10U) | ((uint32_t) 0UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP1_OR_CPB    ((uint32_t) ((1U << 10U) | (0UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP2_OR_CPC    ((uint32_t) ((2U << 10U) | (0UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP3_OR_CPD    ((uint32_t) ((3U << 10U) | (0UL << 30U)))

#define DFE_COMPARISON_TARGET_SELECT_CP4           ((uint32_t) ((0U << 10U) | (1UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP5           ((uint32_t) ((1U << 10U) | (1UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP6           ((uint32_t) ((2U << 10U) | (1UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP7           ((uint32_t) ((3U << 10U) | (1UL << 30U)))

#define DFE_COMPARISON_TARGET_SELECT_CP8           ((uint32_t) ((0U << 10U) | (2UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP9           ((uint32_t) ((1U << 10U) | (2UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP10          ((uint32_t) ((2U << 10U) | (2UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP11          ((uint32_t) ((3U << 10U) | (2UL << 30U)))

#define DFE_COMPARISON_TARGET_SELECT_CP12          ((uint32_t) ((0U << 10U) | (3UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP13          ((uint32_t) ((1U << 10U) | (3UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP14          ((uint32_t) ((2U << 10U) | (3UL << 30U)))
#define DFE_COMPARISON_TARGET_SELECT_CP15          ((uint32_t) ((3U << 10U) | (3UL << 30U)))

/** Accumulation Circuit Processing Select  */
typedef enum e_dfe_accumulation_processing_select                            /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    DFE_ACCUMULATION_PROCESSING_SELECT_NOT_EXECUTED = 0,                     ///< Neither accumulation processing nor decimation processing is executed. (value after a reset)
    DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED = 1, ///< Accumulation processing is executed
    DFE_ACCUMULATION_PROCESSING_SELECT_DECIMATION_PROCESSING_EXECUTED   = 2, ///< Decimation processing is executed.
} dfe_accumulation_processing_select_t;

/** Absolute Value Calculation */
typedef enum e_dfe_absolute_value_calculation
{
    DFE_ABSOLUTE_VALUE_CALCULATION_NOT_PERFORMED = 0, ///< Absolute value calculation for the filter result is not performed.(value after a reset)
    DFE_ABSOLUTE_VALUE_CALCULATION_PERFORMED     = 1, ///< Absolute value calculation for the filter result is performed.
} dfe_absolute_value_calculation_t;

/** Peak-Hold Circuit Processing Select */
typedef enum e_dfe_accumulation_decimation_select
{
    DFE_ACCUMULATION_DECIMATION_SELECT_AC0_OR_ACA = ((0U << 4U) | (0UL << 28U)), ///< DFEjAC0 (DFEjACA) value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC1_OR_ACB = ((0U << 4U) | (1UL << 28U)), ///< DFEjAC1 (DFEjACB) value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC2_OR_ACC = ((0U << 4U) | (2UL << 28U)), ///< DFEjAC2 (DFEjACC) value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC3_OR_ACD = ((0U << 4U) | (3UL << 28U)), ///< DFEjAC3 (DFEjACD) value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC4        = ((1U << 4U) | (0UL << 28U)), ///< DFEjAC4  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC5        = ((1U << 4U) | (1UL << 28U)), ///< DFEjAC5  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC6        = ((1U << 4U) | (2UL << 28U)), ///< DFEjAC6  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC7        = ((1U << 4U) | (3UL << 28U)), ///< DFEjAC7  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC8        = ((2U << 4U) | (0UL << 28U)), ///< DFEjAC8  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC9        = ((2U << 4U) | (1UL << 28U)), ///< DFEjAC9  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC10       = ((2U << 4U) | (2UL << 28U)), ///< DFEjAC10  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC11       = ((2U << 4U) | (3UL << 28U)), ///< DFEjAC11  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC12       = ((3U << 4U) | (0UL << 28U)), ///< DFEjAC12  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC13       = ((3U << 4U) | (1UL << 28U)), ///< DFEjAC13  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC14       = ((3U << 4U) | (2UL << 28U)), ///< DFEjAC14  value is selected for the accumulation/decimation count
    DFE_ACCUMULATION_DECIMATION_SELECT_AC15       = ((3U << 4U) | (3UL << 28U)), ///< DFEjAC15  value is selected for the accumulation/decimation count
} dfe_accumulation_decimation_select_t;

/** Peak-Hold Index Register Control Select*/
typedef enum e_dfe_peak_hold_index
{
    DFE_PEAK_HOLD_INDEX_UPDATING_MODE = 0, ///< Peak-hold index updating mode (value after a reset)
    DFE_PEAK_HOLD_RETENTION_MODE      = 1, ///< Peak-hold index-retention mode
} dfe_peak_hold_index_t;

/** Intermediate Values Output Register Floating-Point Conversion */
typedef enum e_dfe_floating_point_conversion
{
    DFE_FLOATING_POINT_CONVERSION_NOT_EXECUTED = 0, ///< Floating-point conversion is not executed
    DFE_FLOATING_POINT_CONVERSION_EXECUTED     = 1, ///< Floating-point conversion is executed.
} dfe_floating_point_conversion_t;

/** Peak-Hold Circuit Processing Select */
typedef enum e_dfe_peak_hold_circuit_select
{
    DFE_PEAK_HOLD_CIRCUIT_SELECT_NOT_EXECUTED = 0,                    ///< Neither peak-hold processing nor comparison calculation processing is executed
    DFE_PEAK_HOLD_CIRCUIT_SELECT_EXECUTED     = 1,                    ///< Peak-hold processing is executed
    DFE_PEAK_HOLD_CIRCUIT_SELECT_COMPARISON_CALCULATION_EXECUTED = 2, ///< Comparison calculation processing is executed.
    DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED = 3,                    ///< Peak-Hold and comparison are executed simultaneously
} dfe_peak_hold_circuit_select_t;

/** Comparison Target Register Select */
typedef enum e_dfe_peak_hold_init_value_select
{
    DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIA = 0U, ///< DFEPHIA value is selected for the initial value of peak-hold processing
    DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIB = 1U, ///< DFEPHIB value is selected for the initial value of peak-hold processing
    DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIC = 2U, ///< DFEPHIC value is selected for the initial value of peak-hold processing
    DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHID = 3U, ///< DFEPHID value is selected for the initial value of peak-hold processing
} dfe_peak_hold_init_value_select_t;

/** Output Data Register Floating-Point Conversion */
typedef enum e_dfe_comparison_calculation_select
{
    DFE_COMPARISON_CALCULATION_SELECT_EQUAL_TO = 0U,              ///< Equal to (==)" is selected. Calculation of "equal to (==)" for the comparison target register selected by DFEjCTLBCHn.SELB1/SELB1U and peak-hold circuit input data is performed: Value after a reset.

    /* PRQA S 0288 ++ # DP_MSR_D-1.1_UC1 */
    DFE_COMPARISON_CALCULATION_SELECT_EQUAL_TO_OR_LESS_THAN = 1U, ///< Equal to or less than (<=)” is selected. Calculation of “equal to or less than (<=)” for the comparison target register selected by DFEjCTLBCHn.SELB1/SELB1U and peak-hold circuit input data is performed

    /* PRQA S 0288 -- */

    DFE_COMPARISON_CALCULATION_SELECT_EQUAL_TO_OR_MORE_THAN = 2U, ///< Equal to or more than (>=)” is selected. Calculation of “equal to or more than (>=)” for the comparison target register selected by DFEjCTLBCHn.SELB1/SELB1U and peak-hold circuit input data is performed.
    DFE_COMPARISON_CALCULATION_SELECT_LESS_THAN             = 3U, ///< Less than (<)” is selected. Calculation of “less than (<)” for the comparison target register selected by DFEjCTLBCHn.SELB1/SELB1U and peak-hold circuit input data is performed.
    DFE_COMPARISON_CALCULATION_SELECT_MORE_THAN             = 4U, ///< More than (>)” is selected. Calculation of “more than (>)” for the comparison target register selected by DFEjCTLBCHn.SELB1/SELB1U and peak-hold circuit input data is performed.
} dfe_comparison_calculation_select_t;

/** Accumulation/Decimation Processing Disable */
typedef enum e_dfe_accumulation_decimation_processing
{
    DFE_ACCUMULATION_DECIMATION_PROCESSING_ENABLE  = 0, ///< Indicates that accumulation/decimation processing is in progress or accumulation/decimation processing is enabled
    DFE_ACCUMULATION_DECIMATION_PROCESSING_DISABLE = 1, ///< Indicates that accumulation/decimation processing is disabled
} dfe_accumulation_decimation_processing_t;

/** Comparison Value Type Select */
typedef enum e_dfe_comparison_value_type_select
{
    DFE_COMPARISON_VALUE_TYPE_SELECT_SRC_CP = 0, ///< DFEjCPA to DFEjCPD is selected by DFEjCTLBCHn.SELB1/SELB1U.
    DFE_COMPARISON_VALUE_TYPE_SELECT_SRC_PH = 1, ///< DFEjPHCHn is used for calculating the comparison target value.
} dfe_comparison_value_type_select_t;

/** Peak-Hold Peak Type Select */
typedef enum e_dfe_ph_processing_detects_select
{
    DFE_PH_PROCESSING_DETECTS_SELECT_UPPER_LIMIT = 0, ///< The PH processing detects upper-limit peaks (value after a reset).
    DFE_PH_PROCESSING_DETECTS_SELECT_LOWER_LIMIT = 1, ///< The PH processing detects lower-limit peaks.
} dfe_ph_processing_detects_select_t;

/** Peak-Hold Processing Disable */
typedef enum e_dfe_ph_processing
{
    DFE_PH_PROCESSING_ENABLE  = 0,     ///< Peak-hold processing is enabled.
    DFE_PH_PROCESSING_DISABLE = 1,     ///< Peak-hold processing is disabled.
} dfe_ph_processing_t;

/** Comparison Offset Value anpha Selection */
typedef enum e_dfe_comparison_offset_value_select
{
    DFE_COMPARISON_OFFSET_VALUE_SELECT_CPOFST0 = 0, ///< DFEjCPOFST0 register value is selected for the comparison offset value anpha.
    DFE_COMPARISON_OFFSET_VALUE_SELECT_CPOFST1 = 1, ///< DFEjCPOFST1 register value is selected for the comparison offset value anpha.
    DFE_COMPARISON_OFFSET_VALUE_SELECT_CPOFST2 = 2, ///< DFEjCPOFST2 register value is selected for the comparison offset value anpha
} dfe_comparison_offset_value_select_t;

/** Filter Processing Select */
typedef enum e_dfe_filter_select
{
    DFE_FILTER_SELECT_FIR_8_TAP        = 0x00U, ///< 8-TAP FIR Filter
    DFE_FILTER_SELECT_FIR_16_TAP       = 0x01U, ///< 16-TAP FIR Filter
    DFE_FILTER_SELECT_FIR_24_TAP       = 0x02U, ///< 24-TAP FIR Filter
    DFE_FILTER_SELECT_FIR_32_TAP       = 0x03U, ///< 32-TAP FIR Filter
    DFE_FILTER_SELECT_FIR_64_TAP       = 0x07U, ///< 64-TAP FIR Filter
    DFE_FILTER_SELECT_IIR_1_STAGE      = 0x08U, ///< One-Stage IIR
    DFE_FILTER_SELECT_IIR_2_STAGE      = 0x09U, ///< Two-Stage IIR
    DFE_FILTER_SELECT_IIR_3_STAGE      = 0x0AU, ///< Three-Stage IIR
    DFE_FILTER_SELECT_IIR_2_STAGE_GAIN = 0x0DU, ///< Two-Stage IIR with Gain Adjustment Function
    DFE_FILTER_SELECT_IIR_3_STAGE_GAIN = 0x0EU, ///< Three-Stage IIR with Gain Adjustment Function
} dfe_filter_select_t;

/** Taps of FIR filter */
typedef enum e_dfe_fir_tap
{
    DFE_FIR_8_TAP  = 8U,               ///< Configuration 8-TAP FIR Filter
    DFE_FIR_16_TAP = 16U,              ///< Configuration 16-TAP FIR Filter
    DFE_FIR_24_TAP = 24U,              ///< Configuration 24-TAP FIR Filter
    DFE_FIR_32_TAP = 32U,              ///< Configuration 32-TAP FIR Filter
    DFE_FIR_64_TAP = 64U,              ///< Configuration 64-TAP FIR Filter
} dfe_fir_tap_t;

/** Taps of IIR filter */
typedef enum e_dfe_iir_stage
{
    DFE_IIR_1_STAGE = 1U,              ///< Configuration One-Stage IIR
    DFE_IIR_2_STAGE = 2U,              ///< Configuration Two-Stage IIR
    DFE_IIR_3_STAGE = 3U,              ///< Configuration Three-Stage IIR
} dfe_iir_stage_t;

/** PH2/PH3 Result Register Update Notification Select */
typedef enum e_dfe_ph23_result_update_notification_select
{
    DFE_PH23_RESULT_UPDATE_NOTIFICATION_SELECT_PH2 = 0, ///< Notify when the PH2 result register has been updated.
    DFE_PH23_RESULT_UPDATE_NOTIFICATION_SELECT_PH3 = 1, ///< Notify when the PH3 result register has been updated.
} dfe_ph23_result_update_notification_select_t;

/** PH2/PH3 Result Register Update Notification Select Enable */
typedef enum e_dfe_ph23_result_update_notification_enable
{
    DFE_PH23_RESULT_UPDATE_NOTIFICATION_ENABLE_PH   = 0, ///< It is a notification target that peak-hold result register n (n = 0 to 15 for DFE0, n =0 to 3 for DFE1) has been updated
    DFE_PH23_RESULT_UPDATE_NOTIFICATION_ENABLE_PH23 = 1, ///< It is a notification target that PH2/PH3 result register has been updated.
} dfe_ph23_result_update_notification_enable_t;

/** Cascade setting */
typedef enum e_dfe_cascade_config
{
    DFE_CASCADE_CONFIG_DISABLE_AND_WRITE_DATA                     = ((0UL << 23U) | (0UL << 24U)), ///< Internal /External Cascades are disabled. Subtraction result data of the subtraction circuit is written to the output data register.
    DFE_CASCADE_CONFIG_INTERNAL_CASCADE_ENABLE_AND_WRITE_DATA     = ((0UL << 23U) | (2UL << 24U)), ///< Internal Cascade is enabled. Subtraction result data of the subtraction circuit is written to the output data register together with cascade
    DFE_CASCADE_CONFIG_INTERNAL_CASCADE_ENABLE_AND_NOT_WRITE_DATA = ((0UL << 23U) | (3UL << 24U)), ///< Internal Cascade is enabled. Subtraction result data of the subtraction circuit is not written to the output data register together with cascade
    DFE_CASCADE_CONFIG_EXTERNAL_CASCADE_ENABLE_AND_WRITE_DATA     = ((0UL << 23U) | (0UL << 24U)), ///< External Cascade is enabled. Subtraction result data of the subtraction circuit is written to the output data register together with cascade
    DFE_CASCADE_CONFIG_EXTERNAL_CASCADE_ENABLE_AND_NOT_WRITE_DATA = ((1UL << 23U) | (1UL << 24U)), ///< External Cascade is enabled. Subtraction result data of the subtraction circuit is not written to the output data register together with cascade
    DFE_CASCADE_CONFIG_BOTH_CASCADE_ENABLE_AND_WRITE_DATA         = ((1UL << 23U) | (2UL << 24U)), ///< Internal/External Cascades are enabled. Subtraction result data of the subtraction circuit is written to the output data register together with cascade
    DFE_CASCADE_CONFIG_BOTH_CASCADE_ENABLE_AND_NOT_WRITE_DATA     = ((1UL << 23U) | (3UL << 24U)), ///< Internal/External Cascades are enabled. Subtraction result data of the subtraction circuit is not written to the output data register together with cascade
} dfe_cascade_config_t;

typedef enum e_dfe_init_flag_trigger
{
    DFE_INIT_FLAG_TRIGGER_NOT_GENERATED                = 0U, ///< The filter initialization flag is not generated
    DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 = 1U, ///< The filter initialization flag is generated by a timer trigger. (Timer triggers 0 to 3)
    DFE_INIT_FLAG_TRIGGER_GENERATED_BY_SOFTWARE        = 2U, ///< The filter initialization flag is generated by a software trigger
    DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 = 3U, ///< The filter initialization flag is generated by a timer trigger (Timer triggers 0 to 5 )
} dfe_init_flag_trigger_t;

typedef enum e_dfe_flag_trigger
{
    DFE_FLAG_TRIGGER_NOT_GENERATED         = 0U, ///< The filter flag is not generated.
    DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER  = 1U, ///< The filter flag is generated by a timer trigger.
    DFE_FLAG_TRIGGER_GENERATED_BY_SOFTWARE = 2U, ///< The filter flag is generated by a software trigger.
} dfe_flag_trigger_t;

typedef enum e_dfe_flag_timer_trigger
{
    DFE_FLAG_TIMER_TRIGGER_0 = 0U,     ///< Timer trigger 0
    DFE_FLAG_TIMER_TRIGGER_1 = 1U,     ///< Timer trigger 1
    DFE_FLAG_TIMER_TRIGGER_2 = 2U,     ///< Timer trigger 2
    DFE_FLAG_TIMER_TRIGGER_3 = 3U,     ///< Timer trigger 3
    DFE_FLAG_TIMER_TRIGGER_4 = 4U,     ///< Timer trigger 4
    DFE_FLAG_TIMER_TRIGGER_5 = 5U,     ///< Timer trigger 5
} dfe_flag_timer_trigger_t;

typedef enum e_dfe_flag_sub_timer_trigger
{
    DFE_FLAG_SUB_TIMER_TRIGGER_0 = 0U, ///< Timer trigger 0
    DFE_FLAG_SUB_TIMER_TRIGGER_1 = 1U, ///< Timer trigger 1
    DFE_FLAG_SUB_TIMER_TRIGGER_2 = 2U, ///< Timer trigger 2
} dfe_flag_sub_timer_trigger_t;

typedef enum e_dfe_timer_trigger_select
{
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A0_B0   = 0U,  ///< Uses compare A0/B0
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A1_B1   = 1U,  ///< Uses compare A1/B1
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A2_B2   = 2U,  ///< Uses compare A2/B2
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A3_B3   = 3U,  ///< Uses compare A3/B3
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A4_B4   = 4U,  ///< Uses compare A4/B4
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A5_B5   = 5U,  ///< Uses compare A5/B5
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A6_B6   = 6U,  ///< Uses compare A6/B6
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A7_B7   = 7U,  ///< Uses compare A7/B7
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A8_B8   = 8U,  ///< Uses compare A8/B8
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A9_B9   = 9U,  ///< Uses compare A9/B9
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A10_B10 = 10U, ///< Uses compare A10/B10
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A11_B11 = 11U, ///< Uses compare A11/B11
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A12_B12 = 12U, ///< Uses compare A12/B12
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A13_B13 = 13U, ///< Uses compare A13/B13
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A14_B14 = 14U, ///< Uses compare A14/B14
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A15_B15 = 15U, ///< Uses compare A15/B15
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A16_B16 = 16U, ///< Uses compare A16/B16
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A17_B17 = 17U, ///< Uses compare A17/B17
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A18_B18 = 18U, ///< Uses compare A18/B18
    DFE_TIMER_TRIGGER_SELECT_USES_COMPARE_A19_B19 = 19U, ///< Uses compare A19/B19
} dfe_timer_trigger_select_t;

typedef enum e_dfe_condition_match_intterrupt_01
{
    DFE_CONDITION_MATCH_INTTERRUPT_01_CND0_COMPARISON_MATCH_INTERRUPT = 0U, ///< INT_DFE_CND0: Selects a comparison match interrupt request and INT_DFE_CND1: Selects a PH end interrupt request.
    DFE_CONDITION_MATCH_INTTERRUPT_01_CND0_PH_END_INTERRUPT           = 1U, ///< INT_DFE_CND0: Selects a PH end interrupt request and INT_DFE_CND1: Selects a comparison match interrupt request.
} dfe_condition_match_intterrupt_01_t;

typedef enum e_dfe_fir_input_data_format
{
    DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT     = 0U, ///< FIR input data uses signed 16-bit fixed-point format.
    DFE_FIR_INPUT_DATA_FORMAT_16_BIT_INTEGER_POINT = 1U, ///< FIR input data uses signed 16-bit integer format.
} dfe_fir_input_data_format_t;

typedef struct st_dfe_fir_coeff
{
    uint16_t      p_coeff[DFE_MAX_FIR_COEFF]; ///< FIR coefficient values.
    dfe_fir_tap_t fir_tap;                    ///< Number of FIR filter taps.
} dfe_fir_coeff_t;

typedef struct st_dfe_iir_coeff_stage
{
    uint16_t feedforward_0;            ///< Feed-forward coefficient 0.
    uint16_t feedforward_1;            ///< Feed-forward coefficient 1.
    uint16_t feedforward_2;            ///< Feed-forward coefficient 2.
    uint16_t feedback_1;               ///< Feedback coefficient 1.
    uint16_t feedback_2;               ///< Feedback coefficient 2.
} dfe_iir_coeff_stage_t;

typedef struct st_dfe_iir_coeff
{
    uint16_t              input_gain;               ///< IIR input gain.
    dfe_iir_coeff_stage_t stage[DFE_MAX_IIR_STAGE]; ///< IIR coefficient settings for each stage.
    dfe_iir_stage_t       iif_stage;                ///< Number of IIR filter stages.
} dfe_iir_coeff_t;

typedef struct st_dfe_coeff
{
    dfe_iir_coeff_t iir;               ///< IIR coefficient configuration.
    dfe_fir_coeff_t fir;               ///< FIR coefficient configuration.
} dfe_coeff_t;

typedef struct st_dfe_enable_ad_input
{
    bool ad_input_sadc0;               ///< SAR-ADC0 AD input
    bool ad_input_sadc1;               ///< SAR-ADC1 AD input
    bool ad_input_sadc2;               ///< SAR-ADC2 AD input
    bool ad_input_sadc3;               ///< SAR-ADC3 AD input
    bool ad_input_dsmif00;             ///< DSMIF0 channel 0 input
    bool ad_input_dsmif01;             ///< DSMIF0 channel 1 input
    bool ad_input_dsmif10;             ///< DSMIF1 channel 0 input
    bool ad_input_dsmif11;             ///< DSMIF1 channel 1 input
    bool ad_input_dsadc0;              ///< DS-ADC0 AD input
    bool ad_input_dsadc1;              ///< DS-ADC1 AD input
    bool ad_input_dsadc2;              ///< DS-ADC2 AD input
    bool ad_input_dsadc3;              ///< DS-ADC3 AD input
    bool ad_input_dsadc4;              ///< DS-ADC4 AD input
    bool ad_input_dsadc5;              ///< DS-ADC5 AD input
    bool ad_input_dsadc6;              ///< DS-ADC6 AD input
    bool ad_input_dsadc7;              ///< DS-ADC7 AD input
    bool ad_input_dsadc8;              ///< DS-ADC8 AD input
    bool ad_input_dsadc9;              ///< DS-ADC9 AD input
    bool ad_input_cadc;                ///< Cyclic-ADC AD input
} dfe_enable_ad_input_t;

typedef struct st_dfe_ph_update_notification
{
    bool ph_result_update_notification;                  ///< Enable peak-hold result update notification.
    dfe_ph23_result_update_notification_select_t ph23sl; ///< Select the PH/PH23 notification source.
    dfe_ph23_result_update_notification_enable_t ph23e;  ///< Select the PH/PH23 notification target.
} dfe_ph_update_notification_t;

typedef struct st_dfe_ph23_common
{
    bool ph23_function_enable;                                      ///< Enable PH2/PH3 functions.
    dfe_floating_point_conversion_t ph23_floating_point_conversion; ///< Configure PH2/PH3 floating-point conversion.
} dfe_ph23_common_t;

typedef struct st_dfe_ph2_control
{
    dfe_comparison_calculation_select_t  ph23_comparison_calculation_select;  ///< Select the PH2/PH3 comparison calculation.
    dfe_ph_processing_detects_select_t   ph23_peak_type_select;               ///< Select upper- or lower-limit peak detection.
    dfe_comparison_offset_value_select_t ph23_comparison_offset_value_select; ///< Select the PH2/PH3 comparison offset source.
} dfe_ph23_control_t;

typedef struct st_dfe_ph_circuit
{
    dfe_data_format_type_t       ph_init_value;                 ///< Peak-hold initial value.
    dfe_data_format_type_t       ph_compare_value;              ///< Peak-hold comparison value.
    dfe_ph_update_notification_t dfe_ph_update_notification[4]; ///< Peak-hold update notification settings.
    dfe_ph23_common_t            ph23_common_config;            ///< Common PH2/PH3 configuration.
    dfe_ph23_control_t           ph2_control;                   ///< Peak-hold 2 control settings.
    dfe_ph23_control_t           ph3_control;                   ///< Peak-hold 3 control settings.
    dfe_data_format_type_t       ph_compare_offset_value;       ///< Peak-hold comparison offset value.
    dfe_data_format_type_t       ph2_compare_offset_value;      ///< Peak-hold 2 comparison offset value.
    dfe_data_format_type_t       ph3_compare_offset_value;      ///< Peak-hold 3 comparison offset value.
} dfe_ph_circuit_t;

typedef struct st_dfe_sub_circuit
{
    uint8_t                         catag;                                ///< Cascade tag value.
    dfe_cascade_config_t            cascade_config;                       ///< Cascade configuration.
    uint8_t                         minuend_channel;                      ///< Minuend input channel.
    uint8_t                         subtrahend_channel;                   ///< Subtrahend input channel.
    dfe_floating_point_conversion_t sub_result_floating_point_conversion; ///< Configure subtraction-result floating-point conversion.
    bool sub_error_interrupt_req;                                         ///< Enable subtraction error interrupt request.
    bool sub_output_interrupt_req;                                        ///< Enable subtraction output interrupt request.
    bool sub_channel_enable;                                              ///< Enable the subtraction channel.
} dfe_sub_circuit_t;

typedef struct st_dfe_capture_circuit
{
    bool capture_error_interrupt_req;  ///< Enable capture error interrupt request.
    bool capture_channel_enable;       ///< Enable the capture channel.
} dfe_capture_circuit_t;

typedef struct st_dfe_filter_trigger
{
    dfe_init_flag_trigger_t    filter_trigger_source;       ///< Select the filter initialization trigger source.
    dfe_flag_timer_trigger_t   filter_timer_trigger;        ///< Select the filter timer trigger.
    dfe_timer_trigger_select_t filter_timer_trigger_select; ///< Select the filter timer comparison source.
} dfe_filter_trigger_t;

typedef struct st_dfe_acc_dec_init_trigger
{
    dfe_init_flag_trigger_t    acc_dec_init_trigger_source; ///< Select the accumulation/decimation initialization trigger source.
    dfe_flag_timer_trigger_t   acc_dec_init_timer_trigger;  ///< Select the accumulation/decimation initialization timer trigger.
    dfe_timer_trigger_select_t acc_dec_init_trigger_select; ///< Select the accumulation/decimation initialization comparison source.
} dfe_acc_dec_init_trigger_t;

typedef struct st_dfe_acc_dec_disable_trigger
{
    dfe_flag_trigger_t         acc_dec_disable_trigger_source;        ///< Select the accumulation/decimation disable trigger source.
    dfe_flag_timer_trigger_t   acc_dec_disable_timer_trigger_0_to_3;  ///< Select disable timer trigger 0 to 3.
    dfe_flag_timer_trigger_t   acc_dec_disable_timer_trigger_0_to_5;  ///< Select disable timer trigger 0 to 5.
    dfe_timer_trigger_select_t acc_dec_disable_trigger_select_0_to_3; ///< Select disable comparison source for timers 0 to 3.
    dfe_timer_trigger_select_t acc_dec_disable_trigger_select_0_to_5; ///< Select disable comparison source for timers 0 to 5.
} dfe_acc_dec_disable_trigger_t;

typedef struct st_dfe_ph_init_trigger
{
    dfe_init_flag_trigger_t    ph_init_trigger_source; ///< Select the peak-hold initialization trigger source.
    dfe_flag_timer_trigger_t   ph_init_timer_trigger;  ///< Select the peak-hold initialization timer trigger.
    dfe_timer_trigger_select_t ph_init_trigger_select; ///< Select the peak-hold initialization comparison source.
} dfe_ph_init_trigger_t;

typedef struct st_dfe_ph_end_trigger
{
    dfe_flag_trigger_t         ph_end_trigger_source;        ///< Select the peak-hold end trigger source.
    dfe_flag_timer_trigger_t   ph_end_timer_trigger_0_to_3;  ///< Select the peak-hold end timer trigger 0 to 3.
    dfe_flag_timer_trigger_t   ph_end_timer_trigger_0_to_5;  ///< Select the peak-hold end timer trigger 0 to 5.
    dfe_timer_trigger_select_t ph_end_trigger_select_0_to_3; ///< Select peak-hold end comparison source for timers 0 to 3.
    dfe_timer_trigger_select_t ph_end_trigger_select_0_to_5; ///< Select peak-hold end comparison source for timers 0 to 5.
} dfe_ph_end_trigger_t;

typedef struct st_dfe_ph_mask_start_trigger
{
    dfe_flag_trigger_t         ph_mask_start_trigger_source; ///< Select the peak-hold mask start trigger source.
    dfe_flag_timer_trigger_t   ph_mask_start_timer_trigger;  ///< Select the peak-hold mask start timer trigger.
    dfe_timer_trigger_select_t ph_mask_start_trigger_select; ///< Select the peak-hold mask start comparison source.
} dfe_ph_mask_start_trigger_t;

typedef struct st_dfe_ph_mask_end_trigger
{
    dfe_flag_trigger_t         ph_mask_end_trigger_source; ///< Select the peak-hold mask end trigger source.
    dfe_flag_timer_trigger_t   ph_mask_end_timer_trigger;  ///< Select the peak-hold mask end timer trigger.
    dfe_timer_trigger_select_t ph_mask_end_trigger_select; ///< Select the peak-hold mask end comparison source.
} dfe_ph_mask_end_trigger_t;

typedef struct st_dfe_sub_start_trigger
{
    dfe_flag_trigger_t           ph_sub_start_trigger_source; ///< Select the subtraction start trigger source.
    dfe_flag_sub_timer_trigger_t ph_sub_start_timer_trigger;  ///< Select the subtraction start timer trigger.
    dfe_timer_trigger_select_t   ph_sub_start_trigger_select; ///< Select the subtraction start comparison source.
} dfe_sub_start_trigger_t;

typedef struct st_dfe_ph_sub_start_end_trigger
{
    dfe_sub_start_trigger_t ph_sub_start_trigger;      ///< Subtraction start trigger settings.
    dfe_flag_trigger_t      ph_sub_end_trigger_source; ///< Select the subtraction end trigger source.
} dfe_ph_sub_start_end_trigger_t;

typedef struct st_dfe_buffer_a_common
{
    bool buffer_a_data_update_flag_enable; ///< Enable Buffer A data update flag.
    bool buffer_a_error_data_int_req;      ///< Enable Buffer A error interrupt request.
    bool buffer_a_output_data_int_req;     ///< Enable Buffer A output interrupt request.
    bool buffer_a_enable;                  ///< Enable Buffer A.
} dfe_buffer_a_common_t;

typedef struct st_dfe_buffer_a
{
    dfe_buffer_a_common_t buffer_a_common;            ///< Common Buffer A configuration.
    bool buffer_a_channel_n_enable[DFE_MAX_BUFFER_A]; ///< Enable each Buffer A channel.
} dfe_buffer_a_t;

typedef struct st_dfe_buffer_b
{
    bool buffer_b_error_data_int_req;  ///< Enable Buffer B error interrupt request.
    bool buffer_b_output_data_int_req; ///< Enable Buffer B output interrupt request.
    bool buffer_b_enable;              ///< Enable Buffer B.
} dfe_buffer_b_t;

typedef struct st_dfe_buffer
{
    dfe_buffer_a_t buffer_a_setting;   ///< Buffer A settings.
    dfe_buffer_b_t buffer_b_setting;   ///< Buffer B settings.
} dfe_buffer_t;

typedef struct st_dfe_trigger_config
{
    bool software_trigger;                                                     ///< Enable software trigger operation.
    dfe_ph_sub_start_end_trigger_t sub_start_end_trigger[DFE_MAX_SUB_CIRCUIT]; ///< Subtraction start/end trigger settings.
    dfe_ph_mask_end_trigger_t      ph_mask_end_trigger;                        ///< Peak-hold mask end trigger settings.
    dfe_ph_mask_start_trigger_t    ph_mask_start_trigger;                      ///< Peak-hold mask start trigger settings.
    dfe_ph_end_trigger_t           ph_end_trigger;                             ///< Peak-hold end trigger settings.
    dfe_ph_init_trigger_t          ph_init_trigger;                            ///< Peak-hold initialization trigger settings.
    dfe_acc_dec_disable_trigger_t  acc_dec_disable_trigger;                    ///< Accumulation/decimation disable trigger settings.
    dfe_acc_dec_init_trigger_t     acc_dec_init_trigger;                       ///< Accumulation/decimation initialization trigger settings.
    dfe_filter_trigger_t           filter_init_trigger;                        ///< Filter initialization trigger settings.
} dfe_trigger_config_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref dfe_api_t::open is called. */
typedef struct st_dfe_instance_ctrl
{
    uint32_t open;                                     ///< Driver open state.

    const dfe_cfg_t * p_cfg;                           ///< Pointer to the channel configuration.
    R_DFE0_Type     * p_regs_dfe0;                     ///< Pointer to the DFE0 register block.
    R_DFE1_Type     * p_regs_dfe1;                     ///< Pointer to the DFE1 register block.
    R_DFE_FIFO_Type * p_regs_fifo;                     ///< Pointer to the DFE FIFO register block.

    void (* p_callback)(dfe_callback_args_t * p_args); ///< Pointer to callback.
    dfe_callback_args_t * p_callback_memory;           ///< Pointer to pre-allocated callback argument.
    void                * p_context;                   ///< Pointer to context to be passed into callback function.
} dfe_instance_ctrl_t;

/** Optional FCMP extension data structure. */
typedef struct st_dfe_extended_cfg
{
    dfe_coeff_t coeff;                                                                ///< Coefficient memory
    uint16_t    gain2;                                                                ///< Gain 2 Coefficient Data
    uint16_t    gain3;                                                                ///< Gain 3 Coefficient Data

    dfe_accumulation_processing_select_t accumulation_processing;                     ///< Accumulation Circuit Processing Select
    dfe_absolute_value_calculation_t     absolute_value_calculation;                  ///< Absolute Value Calculation
    dfe_floating_point_conversion_t      ph_result_point_conversion;                  ///< PH Result Register Floating-Point Conversion Execution
    dfe_peak_hold_index_t                peak_hold_index;                             ///< Peak-Hold Index Register Control Select
    dfe_floating_point_conversion_t      intermediate_values_output_conversion;       ///< Intermediate Values Output Register Floating-Point Conversion
    dfe_peak_hold_circuit_select_t       peak_hold_circuit_select;                    ///< Peak-Hold Circuit Processing Select
    dfe_accumulation_decimation_select_t accumulation_decimation_select;              ///< Accumulation/Decimation Count Register Select
    uint32_t comparison_target_select;                                                ///< Comparison Target Register Select
    dfe_peak_hold_init_value_select_t        ph_init_value_select;                    ///< Peak-Hold Initialization Value Register Select
    dfe_comparison_calculation_select_t      comparison_calculation_select;           ///< Comparison Calculation Select
    dfe_floating_point_conversion_t          output_data_floating_point_conversion;   ///< Intermediate Values Output Register Floating-Point Conversion
    dfe_accumulation_decimation_processing_t accumulation_decimation_processing;      ///< Accumulation/Decimation Processing Disable
    dfe_comparison_value_type_select_t       comparison_value_type_select;            ///< Comparison Value Type Select
    dfe_ph_processing_detects_select_t       ph_processing_detects_select;            ///< Peak-Hold Peak Type
    dfe_comparison_offset_value_select_t     comparison_offset_value_select;          ///< Comparison Offset Value anpha Selection
    dfe_ph_processing_t ph_processing;                                                ///< Peak-Hold Processing

    dfe_enable_ad_input_t enable_ad_input;                                            ///< Select AD input
    uint16_t              acc_dec_count;                                              ///< The accumulation processing count

    dfe_ph_circuit_t ph_circuit_config;                                               ///< Set the Peak-Hold circuit

    dfe_sub_circuit_t sub_circuit[DFE_MAX_SUB_CIRCUIT];                               ///< Set the subtraction circuit

    dfe_capture_circuit_t capture_circuit[DFE_MAX_CAPTURE_CIRCUIT];                   ///< Set the capture_circuit

    dfe_trigger_config_t trigger_config;                                              ///< Config the trigger

    dfe_buffer_t buffer_config;                                                       ///< Config

    /* Control Register A */
    uint8_t                             catag;                                        ///< Cascade tag value.
    dfe_cascade_config_t                cascade_config;                               ///< Cascade configuration.
    uint8_t                             tag;                                          ///< Configure tag.
    dfe_filter_select_t                 filter_select;                                ///< Filter Processing Select
    bool                                filter_processing_interrupt_req;              ///< Configure filter processing interrupt req.
    dfe_fir_input_data_format_t         fir_input_data_format;                        ///< Configure fir input data format.
    bool                                ph_end_interrupt_req;                         ///< Configure ph end interrupt req.
    bool                                error_interrupt_req;                          ///< Configure error interrupt req.
    bool                                condition_match_interrupt_req;                ///< Configure condition match interrupt req.
    bool                                output_data_interrupt_data_req;               ///< Configure output data interrupt data req.
    dfe_condition_match_intterrupt_01_t condition_match_interrupt_01_function_select; ///< Configure condition match interrupt 01 function select.
    bool                                cnsl_enable;                                  ///< Configure cnsl enable.
    bool                                automatic_init_enable;                        ///< Configure automatic init enable.
} dfe_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const dfe_api_t g_dfe_on_dfe;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_DFE_Open(dfe_ctrl_t * const p_ctrl, dfe_cfg_t const * const p_cfg);
fsp_err_t R_DFE_Close(dfe_ctrl_t * const p_ctrl);
fsp_err_t R_DFE_Start(dfe_ctrl_t * const p_ctrl);
fsp_err_t R_DFE_Stop(dfe_ctrl_t * const p_ctrl);
fsp_err_t R_DFE_SoftwareInput(dfe_ctrl_t * const p_ctrl, dfe_sw_data_input_t data);
fsp_err_t R_DFE_StartSoftwareTrigger(dfe_ctrl_t * const p_ctrl);
fsp_err_t R_DFE_StopSoftwareTrigger(dfe_ctrl_t * const p_ctrl);
fsp_err_t R_DFE_SetPHInitValue(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t data);
fsp_err_t R_DFE_SetComparisonValue(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t data);
fsp_err_t R_DFE_OutputGet(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_output);
fsp_err_t R_DFE_GetStatus(dfe_ctrl_t * const p_ctrl, dfe_get_status_t * get_status);
fsp_err_t R_DFE_PHResultGet(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_ph_result);
fsp_err_t R_DFE_BufferBDataGet(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_bufferb_output);
fsp_err_t R_DFE_IntermediateDataGet(dfe_ctrl_t * const p_ctrl, dfe_intermediate_output_t * p_intermediate_output);
fsp_err_t R_DFE_CallbackSet(dfe_ctrl_t * const          p_api_ctrl,
                            void (                    * p_callback)(dfe_callback_args_t * p_args),
                            void * const                p_context,
                            dfe_callback_args_t * const p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end addtogroup DFE)
 **********************************************************************************************************************/

#endif                                 /* R_DFE_H */
