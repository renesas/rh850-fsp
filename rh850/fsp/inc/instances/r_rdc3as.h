/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RDC3AS_H
#define R_RDC3AS_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_rdc3as_cfg.h"
#include "r_rdc_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RDC3AS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** DSADC group delay setting */
typedef enum e_dsadc_group_delay_setting  /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    DSADC_GROUP_DELAY_SETTING_15US  = 0U, ///< 15us (F1)
    DSADC_GROUP_DELAY_SETTING_10US  = 1U, ///< 10us (F2)
    DSADC_GROUP_DELAY_SETTING_32US  = 2U, ///< 32us (F3a,F3b,F4)
    DSADC_GROUP_DELAY_SETTING_4_5US = 3U, ///< 4.5us (F5)
} dsadc_group_delay_setting_t;

/** DSADC output update frequency setting */
typedef enum e_dsadc_output_update_frequency_setting
{
    DSADC_OUTPUT_UPDATE_FREQUENCY_SETTING_100KHZ = 0U, ///< 100kHz (F1a,F3a)
    DSADC_OUTPUT_UPDATE_FREQUENCY_SETTING_200KHZ = 1U, ///< 200kHz (F1b,F3b,F2,F4)
    DSADC_OUTPUT_UPDATE_FREQUENCY_SETTING_400KHZ = 2U, ///< 400kHz (F5)
} dsadc_output_update_frequency_setting_t;

/** Cosine Angle Correction */
typedef enum e_rdc3as_angle_cosine_correction
{
    RDC3AS_ANGLE_COSINE_CORRECTION_NO_CORRECTION = 0U,    ///< Cosine Angle Correction no correction
    RDC3AS_ANGLE_COSINE_CORRECTION_MAX_POSITIVE  = 2047U, ///< Cosine Angle Correction max positive
    RDC3AS_ANGLE_COSINE_CORRECTION_MAX_NEGATIVE  = 2048U  ///< Cosine Angle Correction max negative
} rdc3as_angle_cosine_correction_t;

/** Sine Angle Correction */
typedef enum e_rdc3as_angle_sine_correction
{
    RDC3AS_ANGLE_SINE_CORRECTION_NO_CORRECTION = 0U,    ///< Sine Angle Correction no correction
    RDC3AS_ANGLE_SINE_CORRECTION_MAX_POSITIVE  = 2047U, ///< Sine Angle Correction max positive
    RDC3AS_ANGLE_SINE_CORRECTION_MAX_NEGATIVE  = 2048U  ///< Sine Angle Correction max negative
} rdc3as_angle_sine_correction_t;

/** Phase Correction Range Limit */
typedef enum e_rdc3as_phase_correction_range_limit
{
    RDC3AS_PHASE_CORRECTION_RANGE_LIMIT_3US = 0U, ///< Phase Correction Range Limit 3us
    RDC3AS_PHASE_CORRECTION_RANGE_LIMIT_1US = 1U, ///< Phase Correction Range Limit 1us
    RDC3AS_PHASE_CORRECTION_RANGE_LIMIT_6US = 2U, ///< Phase Correction Range Limit 6us
    RDC3AS_PHASE_CORRECTION_RANGE_LIMIT_0US = 3U  ///< Phase Correction Range Limit 0us
} rdc3as_phase_correction_range_limit_t;

/** Phase Correction Type Select */
typedef enum e_rdc3as_phase_correction_type
{
    RDC3AS_PHASE_CORRECTION_TYPE_NO_CORRECTION              = 0U, ///< Phase Correction Type Select no
    RDC3AS_PHASE_CORRECTION_TYPE_USE_CONTINUOUS_AUTO_CALIB  = 1U, ///< Phase Correction Type Select continuous auto
    RDC3AS_PHASE_CORRECTION_TYPE_USE_ONE_TIME_AUTO_CALIB    = 2U, ///< Phase Correction Type Select 1time auto
    RDC3AS_PHASE_CORRECTION_TYPE_USE_FIXED_VALUE_CORRECTION = 3U  ///< Phase Correction Type Select fixed value
} rdc3as_phase_correction_type_t;

/** Offset Correction Range Limit */
typedef enum e_rdc3as_offset_correction_range_limit
{
    RDC3AS_OFFSET_CORRECTION_RANGE_LIMIT_150 = 0U, ///< Offset_correction_range_limit 150mV
    RDC3AS_OFFSET_CORRECTION_RANGE_LIMIT_78  = 1U, ///< Offset_correction_range_limit 78mV
    RDC3AS_OFFSET_CORRECTION_RANGE_LIMIT_625 = 2U, ///< Offset_correction_range_limit 625mV
    RDC3AS_OFFSET_CORRECTION_RANGE_LIMIT_0   = 3U  ///< Offset_correction_range_limit 0mV
} rdc3as_offset_correction_range_limit_t;

/** Offset Correction Type Select */
typedef enum e_rdc3as_offset_correction_type
{
    RDC3AS_OFFSET_CORRECTION_TYPE_NO_CORRECTION              = 0U, ///< No correction fixed to 00
    RDC3AS_OFFSET_CORRECTION_TYPE_USE_FIXED_VALUE_CORRECTION = 1U, ///< Always use the fixed correction value
    RDC3AS_OFFSET_CORRECTION_TYPE_TYPE_FOLLOW_GAIN_TYPE      = 2U  ///< Follow gain type
} rdc3as_offset_correction_type_t;

/** Gain Correction Range Limit */
typedef enum e_rdc3as_gain_correction_range_limit
{
    RDC3AS_GAIN_CORRECTION_RANGE_LIMIT_20 = 0U, ///< Gain Correction Range Limit 20%
    RDC3AS_GAIN_CORRECTION_RANGE_LIMIT_10 = 1U, ///< Gain Correction Range Limit 10%
    RDC3AS_GAIN_CORRECTION_RANGE_LIMIT_40 = 2U, ///< Gain Correction Range Limit 40%
    RDC3AS_GAIN_CORRECTION_RANGE_LIMIT_0  = 3U  ///< Gain Correction Range Limit 0%
} rdc3as_gain_correction_range_limit_t;

/** Gain Correction Type Select */
typedef enum e_rdc3as_gain_correction_type
{
    RDC3AS_GAIN_CORRECTION_TYPE_NO_CORRECTION              = 0U, ///< No correction
    RDC3AS_GAIN_CORRECTION_TYPE_USE_FIXED_VALUE_CORRECTION = 1U, ///< Always use the fixed correction value set by GNCNM
    RDC3AS_GAIN_CORRECTION_TYPE_USE_ONE_TIME_AUTO_CALIB    = 2U, ///< Use the correction value obtained from the calculation at the time of GNCST being set
    RDC3AS_GAIN_CORRECTION_TYPE_USE_CONTINUOUS_AUTO_CALIB  = 3U  ///< Use the correction value obtained from the calculation at the time of zphase output following GNCST being set
} rdc3as_gain_correction_type_t;

/** Disable/Enable Error Detection Interrupt */
typedef enum e_rdc3as_error_detection_int
{
    RDC3AS_ERROR_DETECTION_INT_DISABLE = 0U, ///< Disable Error Detection Interrupt
    RDC3AS_ERROR_DETECTION_INT_ENABLE  = 1U, ///< Enable Error Detection Interrupt
} rdc3as_error_detection_int_t;

/** Use Error Detection */
typedef enum e_rdc3as_use_error_detection
{
    RDC3AS_USE_ERROR_DETECTION_NOT_USE = 0U, ///< Not use
    RDC3AS_USE_ERROR_DETECTION_USED    = 1U, ///< Used
} rdc3as_use_error_detection_t;

/** Selects the number of excitation periods */
typedef enum e_rdc3as_err_ss_co_threshold
{
    RDC3AS_ERR_SS_CO_THRESHOLD_8_TIMES  = 0U, ///< 8 times
    RDC3AS_ERR_SS_CO_THRESHOLD_1_TIMES  = 1U, ///< 1 times
    RDC3AS_ERR_SS_CO_THRESHOLD_2_TIMES  = 2U, ///< 2 times
    RDC3AS_ERR_SS_CO_THRESHOLD_3_TIMES  = 3U, ///< 3 times
    RDC3AS_ERR_SS_CO_THRESHOLD_4_TIMES  = 4U, ///< 4 times
    RDC3AS_ERR_SS_CO_THRESHOLD_16_TIMES = 5U, ///< 16 times
    RDC3AS_ERR_SS_CO_THRESHOLD_32_TIMES = 6U, ///< 32 times
    RDC3AS_ERR_SS_CO_THRESHOLD_64_TIMES = 7U, ///< 64 times
} rdc3as_err_ss_co_threshold_t;

/** Select the error determination time for R/D conversion errors */
typedef enum e_rdc3as_err_det_time
{
    RDC3AS_ERR_DET_TIME_95_MS  = 0U,   ///< RDC error determination time is 95.8ms
    RDC3AS_ERR_DET_TIME_147_MS = 1U,   ///< RDC error determination time is 147ms
    RDC3AS_ERR_DET_TIME_5_MS   = 2U,   ///< RDC error determination time is 4.92ms
    RDC3AS_ERR_DET_TIME_7_MS   = 3U    ///< RDC error determination time is 7.37ms
} rdc3as_err_det_time_t;

/** Two Paths Conversions Error Threshold Setting */
typedef enum e_rdc3as_two_path_err_threshold
{
    RDC3AS_TWO_PATH_ERR_THRESHOLD_8LSB  = 0U, ///< +-8 LSB (12-bit resolution)
    RDC3AS_TWO_PATH_ERR_THRESHOLD_4LSB  = 1U, ///< +-4 LSB (12-bit resolution)
    RDC3AS_TWO_PATH_ERR_THRESHOLD_32LSB = 2U, ///< +-32 LSB (12-bit resolution)
    RDC3AS_TWO_PATH_ERR_THRESHOLD_64LSB = 3U  ///< +-64 LSB (12-bit resolution)
} rdc3as_two_path_err_threshold_t;

/** Disable/Enable view errors when they occur */
typedef enum e_rdc3as_view_error_sel
{
    RDC3AS_VIEW_ERROR_SEL_DISABLE = 0U, ///< Disable view errors when they occur
    RDC3AS_VIEW_ERROR_SEL_ENABLED = 1U, ///< Enable view errors when they occur
} rdc3as_view_error_sel_t;

/** Conversion Error Detection Circuit Select */
typedef enum e_rdc3as_conv_err_det_circuit
{
    RDC3AS_CONV_ERR_DET_CIRCUIT_SUPPORT_HIGH_SPEED = 0U, ///< Support high-speed rotation of the R/D conversion error detection signal
    RDC3AS_CONV_ERR_DET_CIRCUIT_NO_HIGH_SPEED      = 1U, ///< Not support high-speed rotation of the R/D conversion error detection signal
} rdc3as_conv_err_det_circuit_t;

/** RDC3AS angular velocity measuring period select */
typedef enum e_rdc3as_angvel_measure_period
{
    RDC3AS_ANGVEL_MEASURE_PERIOD_12_US  = 0U, ///< 12.8 us
    RDC3AS_ANGVEL_MEASURE_PERIOD_51_US  = 1U, ///< 51.2 us
    RDC3AS_ANGVEL_MEASURE_PERIOD_102_US = 2U, ///< 102.4 us
    RDC3AS_ANGVEL_MEASURE_PERIOD_204_US = 3U  ///< 204.8 us
} rdc3as_angvel_measure_period_t;

/** Angular Velocity Output Fixing Select */
typedef enum e_rdc3as_angvel_output
{
    RDC3AS_ANGVEL_OUTPUT_NON_FIXED = 0U, ///< Non-fixing of the angular velocity value output in OMG reg
    RDC3AS_ANGVEL_OUTPUT_FIXED     = 1U  ///< Fixing of the angular velocity value output in OMG reg
} rdc3as_angvel_output_t;

/** PHI Output Fixing Select */
typedef enum e_rdc3as_phi_output
{
    RDC3AS_PHI_OUTPUT_NON_FIXED = 0U,  ///< Non-fixing of the angular value output in PHI
    RDC3AS_PHI_OUTPUT_FIXED     = 1U   ///< Fixing of the angular value output in PHI
} rdc3as_phi_output_t;

/** PHI Output Fixing Select */
typedef enum e_rdc3as_fix_trigger_method
{
    RDC3AS_FIX_TRIGGER_METHOD_BY_SOFTWARE = 0U, ///< Fix signal by software
    RDC3AS_FIX_TRIGGER_METHOD_BY_HARDWARE = 1U  ///< Fix signal by hardware
} rdc3as_fix_trigger_method_t;

/** RDC Data Select */
typedef enum e_rdc3as_data_select
{
    RDC3AS_DATA_SELECT_NO_SELECT        = 0U,                     ///< RDC Data No Select
    RDC3AS_DATA_SELECT_SIN_OFFSET       = 28U,                    ///< Offset value of common of SINMNT
    RDC3AS_DATA_SELECT_COS_OFFSET       = 29U,                    ///< Offset value of common of COSMNT
    RDC3AS_DATA_SELECT_SQUARE_SUM_VALUE = 45U,                    ///< Square sum value
    RDC3AS_DATA_SELECT_SQUARE_SUM_AMPLITUDE_INTEGRAL_VALUE = 46U, ///< Square sum amplitude integral value
    RDC3AS_DATA_SELECT_VARIATION_VALUE   = 47U,                   ///< Control variation value
    RDC3AS_DATA_SELECT_SINE_SIGNAL       = 66U,                   ///< Sine signal obtained by DSADC
    RDC3AS_DATA_SELECT_COSINE_SIGNAL     = 67U,                   ///< Cosine signal obtained by DSADC
    RDC3AS_DATA_SELECT_EXCITATION_SIGNAL = 68U,                   ///< Excitation signal obtained by DSADC
} rdc3as_data_select_t;

/** PHI Fixing Selection on Error */
typedef enum e_rdc3as_phi_error_lock_sel
{
    RDC3AS_PHI_ERROR_LOCK_SEL_NOT_FIXED = 0U, ///< The PHI and Angular Velocity output are not fixed
    RDC3AS_PHI_ERROR_LOCK_SEL_FIXED     = 1U  ///< The PHI and Angular Velocity output are fixed at the time of an error.
} rdc3as_phi_error_lock_sel_t;

/** AGC low gain limit setting when the 12-level or 7-level AGC is used */
typedef enum e_rdc3as_agc_low_gain_limit
{
    RDC3AS_AGC_LOW_GAIN_LIMIT_X64    = 1U,  ///< AGC low gain limit x64
    RDC3AS_AGC_LOW_GAIN_LIMIT_X32    = 2U,  ///< AGC low gain limit x32
    RDC3AS_AGC_LOW_GAIN_LIMIT_X16    = 3U,  ///< AGC low gain limit x16
    RDC3AS_AGC_LOW_GAIN_LIMIT_X8     = 4U,  ///< AGC low gain limit x8
    RDC3AS_AGC_LOW_GAIN_LIMIT_X4     = 5U,  ///< AGC low gain limit x4
    RDC3AS_AGC_LOW_GAIN_LIMIT_X2     = 6U,  ///< AGC low gain limit x2
    RDC3AS_AGC_LOW_GAIN_LIMIT_X1     = 7U,  ///< AGC low gain limit x1
    RDC3AS_AGC_LOW_GAIN_LIMIT_X05    = 8U,  ///< AGC low gain limit x0.5
    RDC3AS_AGC_LOW_GAIN_LIMIT_X025   = 9U,  ///< AGC low gain limit x0.25
    RDC3AS_AGC_LOW_GAIN_LIMIT_X0125  = 10U, ///< AGC low gain limit x0.125
    RDC3AS_AGC_LOW_GAIN_LIMIT_X00625 = 11U  ///< AGC low gain limit x0.0625
} rdc3as_agc_low_gain_limit_t;

/** AGC high gain limit setting when the 12-level or 7-level AGC is used */
typedef enum e_rdc3as_agc_high_gain_limit
{
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X64    = 1U,  ///< AGC high gain limit x64
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X32    = 2U,  ///< AGC high gain limit x32
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X16    = 3U,  ///< AGC high gain limit x16
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X8     = 4U,  ///< AGC high gain limit x8
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X4     = 5U,  ///< AGC high gain limit x4
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X2     = 6U,  ///< AGC high gain limit x2
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X1     = 7U,  ///< AGC high gain limit x1
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X05    = 8U,  ///< AGC high gain limit x0.5
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X025   = 9U,  ///< AGC high gain limit x0.25
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X0125  = 10U, ///< AGC high gain limit x0.125
    RDC3AS_AGC_HIGH_GAIN_LIMIT_X00625 = 11U  ///< AGC high gain limit x0.0625
} rdc3as_agc_high_gain_limit_t;

/** Restricts the AGC Kv gain from going high */
typedef enum e_rdc3as_agc_kv_gain_trans_restrict
{
    RDC3AS_AGC_KV_GAIN_TRANS_RESTRICT_ENABLE  = 0U, ///< Kv goes high on recovery from resolver signal error
    RDC3AS_AGC_KV_GAIN_TRANS_RESTRICT_DISABLE = 1U  ///< Kv does not go high on recovery from resolver signal error
} rdc3as_agc_kv_gain_trans_restrict_t;

/** Sets the initial value for the Kv gain on transitions to the AGCON state */
typedef enum e_rdc3as_short_bist_initial_agc_gain
{
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X4     = 0U,  ///< Initial Kv gain value for short BIST recovery AGCON is x4
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X00625 = 1U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.0625
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X0125  = 2U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.125
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X025   = 3U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.25
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X05    = 4U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.5
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X1     = 5U,  ///< Initial Kv gain value for short BIST recovery AGCON is x1
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X2     = 6U,  ///< Initial Kv gain value for short BIST recovery AGCON is x2
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X8     = 8U,  ///< Initial Kv gain value for short BIST recovery AGCON is x8
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X16    = 9U,  ///< Initial Kv gain value for short BIST recovery AGCON is x16
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X32    = 10U, ///< Initial Kv gain value for short BIST recovery AGCON is x32
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X64    = 11U, ///< Initial Kv gain value for short BIST recovery AGCON is x64
    RDC3AS_SHORT_BIST_INITIAL_AGC_GAIN_X128   = 12U  ///< Initial Kv gain value for short BIST recovery AGCON is x128
} rdc3as_short_bist_initial_agc_gain_t;

/** Set Forced gain control (AGCON) enable or disable */
typedef enum e_rdc3as_agcon_function
{
    RDC3AS_AGCON_FUNCTION_ENABLE  = 0U, ///< The AGCON function is enabled
    RDC3AS_AGCON_FUNCTION_DISABLE = 1U  ///< The AGCON function is disabled
} rdc3as_agcon_function_t;

/** Set Short-Period BIST Recovery AGCON enable or disable */
typedef enum e_rdc3as_short_bist_recovery
{
    RDC3AS_SHORT_BIST_RECOVERY_ENABLE  = 0U, ///< The short BIST recovery agcon function is enabled
    RDC3AS_SHORT_BIST_RECOVERY_DISABLE = 1U  ///< The short BIST recovery agcon function is disabled
} rdc3as_short_bist_recovery_t;

/** Select the noise filter for the excitation component extraction circuit. */
typedef enum e_rdc3as_exc_extraction_noise_filter
{
    RDC3AS_EXC_EXTRACTION_NOISE_FILTER_DISABLE = 0U, ///< The noise filter is disabled
    RDC3AS_EXC_EXTRACTION_NOISE_FILTER_ENABLE  = 1U  ///< The noise filter is enabled
} rdc3as_exc_extraction_noise_filter_t;

/** RDC3AS excitation component extraction enable or disable */
typedef enum e_rdc3as_exc_component_extraction
{
    RDC3AS_EXC_COMPONENT_EXTRACTION_DISABLE = 0U, ///< Excitation component extraction function is disabled
    RDC3AS_EXC_COMPONENT_EXTRACTION_ENABLE  = 1U  ///< Excitation component extraction function is enabled
} rdc3as_exc_component_extraction_t;

typedef enum e_rdc3as_encoder_pulse_uvw_sel
{
    RDC3AS_ENCODER_PULSE_UVW_SEL_DISABLE = 0U, ///< Encoder Pulse UVW Sellect Disable
    RDC3AS_ENCODER_PULSE_UVW_SEL_ENABLE  = 1U  ///< Encoder Pulse UVW Sellect Enable
} rdc3as_encoder_pulse_uvw_sel_t;

typedef enum e_rdc3as_encoder_pulse_z_sel
{
    RDC3AS_ENCODER_PULSE_Z_SEL_DISABLE = 0U, ///< Encoder Pulse Z Sellect Disable
    RDC3AS_ENCODER_PULSE_Z_SEL_ENABLE  = 1U  ///< Encoder Pulse Z Sellect Enable
} rdc3as_encoder_pulse_z_sel_t;

typedef enum e_rdc3as_encoder_pulse_ab_sel
{
    RDC3AS_ENCODER_PULSE_AB_SEL_DISABLE = 0U, ///< Encoder Pulse AB Sellect Disable
    RDC3AS_ENCODER_PULSE_AB_SEL_ENABLE  = 1U  ///< Encoder Pulse AB Sellect Enable
} rdc3as_encoder_pulse_ab_sel_t;

typedef enum e_rdc3as_encoder_pulse_pole_sel
{
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X1X1X1  = 1U, ///< Encoder Pulse POLE Sellect UVM X1X1X1
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X2X2X2  = 2U, ///< Encoder Pulse POLE Sellect UVM X2X2X2
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X3X3X3  = 3U, ///< Encoder Pulse POLE Sellect UVM X3X3X3
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X4X4X4  = 4U, ///< Encoder Pulse POLE Sellect UVM X4X4X4
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X5X1X1  = 5U, ///< Encoder Pulse POLE Sellect UVM X5X1X1
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X6X1X1  = 6U, ///< Encoder Pulse POLE Sellect UVM X6X1X1
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X8X1X1  = 8U, ///< Encoder Pulse POLE Sellect UVM X8X1X1
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X9X1X1  = 9U, ///< Encoder Pulse POLE Sellect UVM X9X1X1
    RDC3AS_ENCODER_PULSE_POLE_SEL_UVW_X10X1X1 = 10U ///< Encoder Pulse POLE Sellect UVM X10X1X1
} rdc3as_encoder_pulse_pole_sel_t;

/** Hysteresis output */
typedef enum e_rdc3as_hysteresis_output
{
    RDC3AS_HYSTERESIS_OUTPUT_ENABLE  = 0U, ///< Hysteresis circuit enable
    RDC3AS_HYSTERESIS_OUTPUT_DISABLE = 1U  ///< Hysteresis circuit disable
} rdc3as_hysteresis_output_t;

/** Match interrupt type */
typedef enum e_rdc3as_match_interrupt_type
{
    RDC3AS_MATCH_INTERRUPT_TYPE_MATCHING = 0U, ///< Angle compare match interrupt type matching
    RDC3AS_MATCH_INTERRUPT_TYPE_LATCHING = 1U  ///< Angle compare match interrupt type latching
} rdc3as_match_interrupt_type_t;

/** Select Match interrupt  */
typedef enum e_rdc3as_compare_match_int_sel
{
    RDC3AS_COMPARE_MATCH_INT_SEL_DISABLE = 0U, ///< Compare match interrupt feature is disabled
    RDC3AS_COMPARE_MATCH_INT_SEL_ENABLE  = 1U  ///< Compare match interrupt feature is enabled
} rdc3as_compare_match_int_sel_t;

/** Set the maximum angular velocity */
typedef enum e_rdc3as_max_angular_veloc
{
    RDC3AS_MAX_ANGULAR_VELOC_120000_RPM = 0U, ///< Maximum angular velocity 120000 rpm
    RDC3AS_MAX_ANGULAR_VELOC_240000_RPM = 1U, ///< Maximum angular velocity 240000 rpm
    RDC3AS_MAX_ANGULAR_VELOC_480000_RPM = 2U, ///< Maximum angular velocity 480000 rpm
    RDC3AS_MAX_ANGULAR_VELOC_960000_RPM = 3U, ///< Maximum angular velocity 960000 rpm
    RDC3AS_MAX_ANGULAR_VELOC_15000_RPM  = 4U, ///< Maximum angular velocity  15000 rpm
    RDC3AS_MAX_ANGULAR_VELOC_60000_RPM  = 5U  ///< Maximum angular velocity  60000 rpm
} rdc3as_max_angular_veloc_t;

/** Setting the PI compensator bandwidth */
typedef enum e_rdc3as_pi_compensator_bandwidth
{
    RDC3AS_PI_COMPENSATOR_BANDWIDTH_800HZ       = 0U, ///< PI compensator bandwidth 800Hz
    RDC3AS_PI_COMPENSATOR_BANDWIDTH_1500HZ      = 3U, ///< PI compensator bandwidth 1500Hz
    RDC3AS_PI_COMPENSATOR_BANDWIDTH_1000HZ      = 4U, ///< PI compensator bandwidth 1000Hz
    RDC3AS_PI_COMPENSATOR_BANDWIDTH_500HZ       = 5U, ///< PI compensator bandwidth 500Hz
    RDC3AS_PI_COMPENSATOR_BANDWIDTH_200HZ       = 6U, ///< PI compensator bandwidth 200Hz
    RDC3AS_PI_COMPENSATOR_BANDWIDTH_AUTO_ADJUST = 7U  ///< PI compensator bandwidth auto adjustment
} rdc3as_pi_compensator_bandwidth_t;

/** Set the Higher Kv side when fixed Kv or 2-level AGC method is used */
typedef enum e_rdc3as_high_kv_gain_sel
{
    RDC3AS_HIGH_KV_GAIN_SEL_X32    = 0U,  ///< Low Kv gain x32
    RDC3AS_HIGH_KV_GAIN_SEL_X00625 = 1U,  ///< Low Kv gain x0.0625
    RDC3AS_HIGH_KV_GAIN_SEL_X0125  = 2U,  ///< Low Kv gain x0.125
    RDC3AS_HIGH_KV_GAIN_SEL_X025   = 3U,  ///< Low Kv gain x0.25
    RDC3AS_HIGH_KV_GAIN_SEL_X05    = 4U,  ///< Low Kv gain x0.5
    RDC3AS_HIGH_KV_GAIN_SEL_X1     = 5U,  ///< Low Kv gain x1
    RDC3AS_HIGH_KV_GAIN_SEL_X2     = 6U,  ///< Low Kv gain x2
    RDC3AS_HIGH_KV_GAIN_SEL_X4     = 7U,  ///< Low Kv gain x4
    RDC3AS_HIGH_KV_GAIN_SEL_X8     = 8U,  ///< Low Kv gain x8
    RDC3AS_HIGH_KV_GAIN_SEL_X16    = 9U,  ///< Low Kv gain x16
    RDC3AS_HIGH_KV_GAIN_SEL_X64    = 11U, ///< Low Kv gain x64
    RDC3AS_HIGH_KV_GAIN_SEL_X128   = 12U  ///< Low Kv gain x128
} rdc3as_high_kv_gain_sel_t;

/** Set the lower Kv side when fixed Kv or 2-level AGC method is used */
typedef enum e_rdc3as_low_kv_gain_sel
{
    RDC3AS_LOW_KV_GAIN_SEL_X1     = 0U,  ///< Low Kv gain x1
    RDC3AS_LOW_KV_GAIN_SEL_X00625 = 1U,  ///< Low Kv gain x0.0625
    RDC3AS_LOW_KV_GAIN_SEL_X0125  = 2U,  ///< Low Kv gain x0.125
    RDC3AS_LOW_KV_GAIN_SEL_X025   = 3U,  ///< Low Kv gain x0.25
    RDC3AS_LOW_KV_GAIN_SEL_X05    = 4U,  ///< Low Kv gain x0.5
    RDC3AS_LOW_KV_GAIN_SEL_X2     = 6U,  ///< Low Kv gain x2
    RDC3AS_LOW_KV_GAIN_SEL_X4     = 7U,  ///< Low Kv gain x4
    RDC3AS_LOW_KV_GAIN_SEL_X8     = 8U,  ///< Low Kv gain x8
    RDC3AS_LOW_KV_GAIN_SEL_X16    = 9U,  ///< Low Kv gain x16
    RDC3AS_LOW_KV_GAIN_SEL_X32    = 10U, ///< Low Kv gain x32
    RDC3AS_LOW_KV_GAIN_SEL_X64    = 11U, ///< Low Kv gain x64
    RDC3AS_LOW_KV_GAIN_SEL_X128   = 12U  ///< Low Kv gain x128
} rdc3as_low_kv_gain_sel_t;

/** Select the clock period used for determining the control variation. The timming value is when CCLK is
 * running at 40MHz */
typedef enum e_rdc3as_ctrl_var_determin_clk
{
    RDC3AS_CTRL_VAR_DETERMIN_CLK_50US  = 0U, ///< 50us clock period
    RDC3AS_CTRL_VAR_DETERMIN_CLK_100US = 1U, ///< 100us clock period
    RDC3AS_CTRL_VAR_DETERMIN_CLK_200US = 2U, ///< 200us clock period
    RDC3AS_CTRL_VAR_DETERMIN_CLK_25US  = 3U, ///< 25us clock period
    RDC3AS_CTRL_VAR_DETERMIN_CLK_400US = 4U, ///< 400us clock period
    RDC3AS_CTRL_VAR_DETERMIN_CLK_800US = 5U  ///< 800us clock period
} rdc3as_ctrl_var_determin_clk_t;

/** Selects the Ki gain in the PI compensator */
typedef enum e_rdc3as_ki_gain_sel
{
    RDC3AS_KI_GAIN_SEL_X1    = 0U,     ///< Ki gain x1
    RDC3AS_KI_GAIN_SEL_X0125 = 1U,     ///< Ki gain x0.125
    RDC3AS_KI_GAIN_SEL_X025  = 2U,     ///< Ki gain x0.25
    RDC3AS_KI_GAIN_SEL_X05   = 3U,     ///< Ki gain x0.5
    RDC3AS_KI_GAIN_SEL_X2    = 4U,     ///< Ki gain x2
    RDC3AS_KI_GAIN_SEL_X4    = 5U,     ///< Ki gain x4
    RDC3AS_KI_GAIN_SEL_X8    = 6U,     ///< Ki gain x8
    RDC3AS_KI_GAIN_SEL_X16   = 7U      ///< Ki gain x16
} rdc3as_ki_gain_sel_t;

/** Kp Gain Quadruple */
typedef enum e_rdc3as_kp_gain_quad
{
    RDC3AS_KP_GAIN_QUAD_X1 = 0U,       ///< Kp gain is not quadrupled (x1)
    RDC3AS_KP_GAIN_QUAD_X4 = 1U,       ///< Kp gain is quadrupled (x4)
} rdc3as_kp_gain_quad_t;

/** Selects the Kp gain in the PI compensator */
typedef enum e_rdc3as_kp_gain_sel
{
    RDC3AS_KP_GAIN_SEL_X1   = 0U,      ///< Kp gain x1
    RDC3AS_KP_GAIN_SEL_X025 = 1U,      ///< Kp gain x0.25
    RDC3AS_KP_GAIN_SEL_X05  = 2U,      ///< Kp gain x0.5
    RDC3AS_KP_GAIN_SEL_X2   = 3U       ///< Kp gain x2
} rdc3as_kp_gain_sel_t;

/** Selects weighting of ERR deviation */
typedef enum e_rdc3as_err_deviation_weight
{
    RDC3AS_ERR_DEVIATION_WEIGHT_X1 = 0U, ///< Error deviation weight x1
    RDC3AS_ERR_DEVIATION_WEIGHT_X3 = 1U, ///< Error deviation weight x3
    RDC3AS_ERR_DEVIATION_WEIGHT_X5 = 2U, ///< Error deviation weight x5
    RDC3AS_ERR_DEVIATION_WEIGHT_X7 = 3U  ///< Error deviation weight x7
} rdc3as_err_deviation_weight_t;

/** Select the Kv gain method */
typedef enum e_rdc3as_kv_gain_method
{
    RDC3AS_KV_GAIN_METHOD_AGC_12_STEP = 0U, ///< 1 step shifted 12-level AGC
    RDC3AS_KV_GAIN_METHOD_AGC_7_STEP  = 1U, ///< 1 step shifted 7-level AGC
    RDC3AS_KV_GAIN_METHOD_AGC_2_STEP  = 2U, ///< 1 step shifted 2-level AGC
    RDC3AS_KV_GAIN_METHOD_FIXED_KV    = 3U  ///< Fixed Kv
} rdc3as_kv_gain_method_t;

/** Select the PI compensator setting method */
typedef enum e_rdc3as_pi_compensator_method
{
    RDC3AS_PI_COMPENSATOR_METHOD_MANUAL_SET_COEF = 0U, ///< Manually set the coefficients
    RDC3AS_PI_COMPENSATOR_METHOD_AUTO_SET_COEF   = 1U  ///< Auto set the coefficients through loop gain
} rdc3as_pi_compensator_method_t;

/** Select the required sensor */
typedef enum e_rdc3as_sens_cfg
{
    RDC3AS_SENS_CFG_DC_RESOLVER = 0U,  ///< Use DC Resolver
    RDC3AS_SENS_CFG_VR_RESOLVER = 1U   ///< Use VR Resolver
} rdc3as_sens_cfg_t;

/** Input excitation phase signal selection bit */
typedef enum e_rdc3as_input_excitation_phase_signal
{
    RDC3AS_INPUT_EXCITATION_PHASE_SIGNAL_FROM_ADC = 0U, ///< Select excitation phase signal from excitation-ADC.
    RDC3AS_INPUT_EXCITATION_PHASE_SIGNAL_FROM_LSI = 1U, ///< Select excitation phase signal from timer in LSI.
    RDC3AS_INPUT_EXCITATION_PHASE_SIGNAL_FROM_PIN = 2U, ///< Select excitation phase signal from external PIN.
} rdc3as_input_excitation_phase_signal_t;

/** Excitation phase signal shape selection bit */
typedef enum e_rdc3as_excitation_phase_signal_shape
{
    RDC3AS_EXCITATION_PHASE_SIGNAL_SHAPE_SQUARE_WAVE = 0U, ///< Excitation period square wave.
    RDC3AS_EXCITATION_PHASE_SIGNAL_SHAPE_H_PULSE     = 1U, ///< Excitation period H pulse.
} rdc3as_excitation_phase_signal_shape_t;

/** BIST executed setting */
typedef enum e_rdc3as_bist_executed_setting
{
    RDC3AS_BIST_EXECUTED_SETTING_DISABLED         = 0U,  ///< Disabled
    RDC3AS_BIST_EXECUTED_SETTING_ERR_SS_LOW       = 2U,  ///< Error detection BIST:  Square-sum low side
    RDC3AS_BIST_EXECUTED_SETTING_ERR_SS_HIGH      = 3U,  ///< Error detection BIST:  Square-sum high side
    RDC3AS_BIST_EXECUTED_SETTING_ANGLE_CONV_0     = 5U,  ///< Angle conversion BIST: Target angle 0
    RDC3AS_BIST_EXECUTED_SETTING_ANGLE_CONV_45    = 6U,  ///< Angle conversion BIST: Target angle 45
    RDC3AS_BIST_EXECUTED_SETTING_ANGLE_CONV_270   = 7U,  ///< Angle conversion BIST: Target angle 270
    RDC3AS_BIST_EXECUTED_SETTING_ERR_SIG          = 9U,  ///< Error detection BIST: Resolver signal error detection BIST
    RDC3AS_BIST_EXECUTED_SETTING_ERR_SIG_DISC_COS = 10U, ///< Error detection BIST: Resolver signal disconnection detection BIST (cosine side)
    RDC3AS_BIST_EXECUTED_SETTING_ERR_SIG_DISC_SIN = 11U, ///< Error detection BIST: Resolver signal disconnection detection BIST (sine side)
    RDC3AS_BIST_EXECUTED_SETTING_ERR_CONV         = 12U, ///< Error detection BIST: Conversion error BIST
} rdc3as_bist_executed_setting_t;

/** Use BIST */
typedef enum e_rdc3as_use_bist
{
    RDC3AS_USE_BIST_NOT_USE = 0U,      ///< Not use
    RDC3AS_USE_BIST_USED    = 1U,      ///< Use BIST
} rdc3as_use_bist_t;

/** Type BIST */
typedef enum e_rdc3as_bist_type
{
    RDC3AS_BIST_SHORT_PERIOD = 0U,     ///< Short-period
    RDC3AS_BIST_LONG_PERIOD  = 1U,     ///< Long-period
} rdc3as_bist_type_t;

/** Excitation Zero-Crossing Pulse Select */
typedef enum e_rdc3as_zero_excitation_pulse_select
{
    RDC3AS_ZERO_EXCITATION_PULSE_SELECT_BOTH_EDGE    = 0U, ///< Rising and falling edges
    RDC3AS_ZERO_EXCITATION_PULSE_SELECT_RISING_EDGE  = 1U, ///< Rising edges
    RDC3AS_ZERO_EXCITATION_PULSE_SELECT_FALLING_EDGE = 2U, ///< Falling edges
    RDC3AS_ZERO_EXCITATION_PULSE_SELECT_NO_PULSE     = 3U, ///< No pulse signals are output
} rdc3as_zero_excitation_pulse_select_t;

/** Excitation Zero-Crossing Select */
typedef enum e_rdc3as_zero_excitation_source
{
    RDC3AS_ZERO_EXCITATION_SOURCE_SELECTED_BY_REFINSL = 0U, ///< The excitation zero-cross signal selected by REFINSL bit
    RDC3AS_ZERO_EXCITATION_SOURCE_EXTRACTED           = 1U, ///< Zero-crossing excitation from extracted
} rdc3as_zero_excitation_source_t;

/** ET Software Trigger */
typedef enum e_rdc3as_et_software_trigger
{
    RDC3AS_ET_SOFTWARE_TRIGGER_NO_OPERATION   = 0U, ///< No operation
    RDC3AS_ET_SOFTWARE_TRIGGER_OUTPUT_TRIGGER = 1U, ///< Outputs a trigger
} rdc3as_et_software_trigger_t;

/** Excitation zero-crossing interrupt */
typedef enum e_rdc3as_zero_crossing_int
{
    RDC3AS_ZERO_CROSSING_INT_DISABLE = 0U, ///< Excitation zero-crossing interrupt disable
    RDC3AS_ZERO_CROSSING_INT_ENABLE  = 1U, ///< Excitation zero-crossing interrupt enable
} rdc3as_zero_crossing_int_t;

/** DMA Request */
typedef enum e_rdc3as_et_dma_request
{
    RDC3AS_ET_DMA_REQUEST_DISABLE = 0U, ///< Disables the A/D conversion start trigger
    RDC3AS_ET_DMA_REQUEST_ENABLE  = 1U, ///< Enables the A/D conversion start trigger
} rdc3as_et_dma_request_t;

/** A/D Conversion Start Trigger Enable */
typedef enum e_rdc3as_et_adconversion_start_trigger
{
    RDC3AS_ET_ADCONVERSION_START_TRIGGER_DISABLE = 0U, ///< Disables the A/D conversion start trigger
    RDC3AS_ET_ADCONVERSION_START_TRIGGER_ENABLE  = 1U, ///< Enables the A/D conversion start trigger
} rdc3as_et_adconversion_start_trigger_t;

/** ET Compare interrupt */
typedef enum e_rdc3as_et_compare_int
{
    RDC3AS_ET_COMPARE_INT_DISABLE = 0U, ///< Disables the output of interrupt
    RDC3AS_ET_COMPARE_INT_ENABLE  = 1U, ///< Enables the output of interrupt
} rdc3as_et_compare_int_t;

/** ET Compare match select */
typedef enum e_rdc3as_et_compare_match
{
    RDC3AS_ET_COMPARE_MATCH_DISABLE = 0U, ///< Disables the compare match function
    RDC3AS_ET_COMPARE_MATCH_ENABLE  = 1U, ///< Enables the compare match function
} rdc3as_et_compare_match_t;

/** ET Zero-Crossing Signal Edge Select */
typedef enum e_rdc3as_et_zero_signal_edge_select
{
    RDC3AS_ET_ZERO_SIGNAL_EDGE_SELECT_RISING  = 0U, ///< Detects the rising edge on the zero-crossing signal
    RDC3AS_ET_ZERO_SIGNAL_EDGE_SELECT_FALLING = 1U, ///< Detects the falling edge on the zero-crossing signal
} rdc3as_et_zero_signal_edge_select_t;

/** Use excitation timer */
typedef enum e_rdc3as_use_excitation_timer
{
    RDC3AS_USE_EXCITATION_TIMER_NOT_USE = 0U, ///< Not use excitation timer
    RDC3AS_USE_EXCITATION_TIMER_USED    = 1U, ///< Use Excitation timer
} rdc3as_use_excitation_timer_t;

/** RDC3AS excitation signal source configuration */
typedef struct st_rdc3as_exc_signal_cfg
{
    rdc3as_input_excitation_phase_signal_t input_excitation_phase_signal; ///< Input excitation phase signal selection bit
    rdc3as_excitation_phase_signal_shape_t excitation_phase_signal_shape; ///< Excitation phase signal shape selection bit
    uint16_t exc_delay_counter;                                           ///< Excitation phase signal delay adjustment counter setting
} rdc3as_exc_signal_cfg_t;

/** Exication component extraction function setting */
typedef struct st_rdc3as_exc_component_extraction_cfg
{
    rdc3as_exc_component_extraction_t    exc_comp_extract;         ///< Excitation component extraction function
    rdc3as_exc_extraction_noise_filter_t exc_extract_noise_filter; ///< Excitation component extraction function
} rdc3as_exc_component_extraction_cfg_t;

/** PI compensator setting configuration */
typedef struct st_rdc3as_pi_compensator_cfg
{
    rdc3as_pi_compensator_method_t    pi_compensator_method;    ///< PI compensator setting method
    rdc3as_kv_gain_method_t           kv_gain_method_sel;       ///< Kv gain method selection
    rdc3as_err_deviation_weight_t     err_deviation_weight;     ///< ERR deviation weighting
    rdc3as_kp_gain_sel_t              kp_gain_sel;              ///< Kp gain selection
    rdc3as_kp_gain_quad_t             kp_gain_quad;             ///< Kp Gain Quadruple
    rdc3as_ki_gain_sel_t              ki_gain_sel;              ///< Ki gain selection
    rdc3as_ctrl_var_determin_clk_t    ctrl_var_determin_clk;    ///< Control variation determination clock
    rdc3as_low_kv_gain_sel_t          low_kv_gain_sel;          ///< Low Kv gain selection
    rdc3as_high_kv_gain_sel_t         high_kv_gain_sel;         ///< High Kv gain selection
    rdc3as_pi_compensator_bandwidth_t pi_compensator_bandwidth; ///< PI compensator bandwidth
    uint32_t settling_time;                                     ///< Settling time in milliseconds.
} rdc3as_pi_compensator_cfg_t;

/** Compare angle degree */
typedef struct st_rdc3as_compare_angle_degree
{
    uint16_t compare_angle_degree0;    ///< Angle compare degree0
    uint16_t compare_angle_degree1;    ///< Angle compare degree1
    uint16_t compare_angle_degree2;    ///< Angle compare degree2
} rdc3as_compare_angle_degree_t;

/** Compare match interrupt */
typedef struct st_rdc3as_compare_match_int_cfg
{
    rdc3as_compare_match_int_sel_t compare_match_int_en; ///< Angle compare match interrupt select
    rdc3as_match_interrupt_type_t  match_interrupt_type; ///< Angle compare match interrupt type
    rdc3as_hysteresis_output_t     hysteresis_output;    ///< Hysteresis circuit select
    rdc3as_compare_angle_degree_t  compare_angle_degree; ///< Angle compare degree
} rdc3as_compare_match_int_cfg_t;

typedef struct st_rdc3as_encoder_pulse_output_cfg
{
    rdc3as_encoder_pulse_pole_sel_t encoder_pulse_pole_sel;
    rdc3as_encoder_pulse_ab_sel_t   encoder_pulse_ab_sel;
    rdc3as_encoder_pulse_z_sel_t    encoder_pulse_z_sel;
    rdc3as_encoder_pulse_uvw_sel_t  encoder_pulse_uvw_sel;
} rdc3as_encoder_pulse_output_cfg_t;

/** Forced gain control setting */
typedef struct st_rdc3as_agcon_cfg
{
    rdc3as_short_bist_recovery_t         short_bist_recover;          ///< Short-Period BIST recovery AGCON setting
    rdc3as_agcon_function_t              agcon_func_setting;          ///< AGCON function setting
    rdc3as_short_bist_initial_agc_gain_t short_bist_initial_agc_gain; ///< Short-Period BIST recovery AGCON setting
    rdc3as_agc_kv_gain_trans_restrict_t  agc_kv_gain_trans_restrict;  ///< AGC Kv gain transition restriction
    rdc3as_agc_high_gain_limit_t         agc_high_gain_limit;         ///< AGC high gain limit
    rdc3as_agc_low_gain_limit_t          agc_low_gain_limit;          ///< AGC low gain limit
} rdc3as_agcon_cfg_t;

/** RDC3AS monitor function configuration */
typedef struct st_rdc3as_monitor_func_cfg
{
    rdc3as_angvel_measure_period_t angvel_measure_period;   ///< Angular Velocity Measuring Period Select
    rdc3as_angvel_output_t         angvel_output_fixed_sel; ///< Angular Velocity Output Fixing Select
    rdc3as_fix_trigger_method_t    angvel_trigger_method;   ///< Method Trigger Fixing Angular Velocity
    rdc3as_phi_output_t            phi_output_fixed_sel;    ///< PHI Output Fixing Select
    rdc3as_fix_trigger_method_t    phi_trigger_method;      ///< Method Trigger Fixing PHI
    rdc3as_data_select_t           data_select;             ///< RDC Data Select
    rdc3as_phi_error_lock_sel_t    phi_error_lock_sel;      ///< PHI Fixing Selection on Error
} rdc3as_monitor_func_cfg_t;

/** Error detection setting */
typedef struct st_rdc3as_err_detection_cfg
{
    rdc3as_view_error_sel_t         view_error_sel;               ///< Disable/Enable view errors when they occur
    rdc3as_two_path_err_threshold_t two_paths_conv_err_threshold; ///< Two paths conversion error threshold setting
    rdc3as_conv_err_det_circuit_t   conv_err_det_circuit;         ///< Conversion Error Detection Circuit Select
    rdc3as_err_det_time_t           conv_err_det_time;            ///< Conversion error determination time setting
    rdc3as_err_ss_co_threshold_t    ss_co_threshold;              ///< Sum-of-Squares Amplitude Error Excitation Counts Threshold
    rdc3as_use_error_detection_t    use_error_detection;          ///< Use error detection
    rdc3as_error_detection_int_t    error_detection_int;          ///< Disable/Enable Error Detection Interrupt
    uint16_t disconnect_err_vr_threshold;                         ///< Disconnect error threshold for VR resolver
    uint16_t disconnect_err_dc_threshold;                         ///< Disconnect error threshold for DC resolver
    uint16_t ss_up_threshold;                                     ///< Sum-of-Squares Amplitude Upper Threshold
    uint16_t ss_lo_threshold;                                     ///< Sum-of-Squares Amplitude Lower Threshold
    uint8_t  rsv_sign_err_threshold;                              ///< Resolver singal error comparison threshold
} rdc3as_err_detection_cfg_t;

/** Sine and Cosine Correction Setting */
typedef struct st_rdc3as_sin_cos_correction_cfg
{
    rdc3as_gain_correction_type_t          gain_correction_type_sel;      ///< Gain Correction Type Select
    rdc3as_gain_correction_range_limit_t   gain_correction_range_limit;   ///< Gain Correction Range Limit
    rdc3as_offset_correction_type_t        offset_correction_type_sel;    ///< Offset Correction Type Select
    rdc3as_offset_correction_range_limit_t offset_correction_range_limit; ///< Offset Correction Range Limit
    rdc3as_phase_correction_type_t         phase_correction_type_sel;     ///< Phase Correction Type Select
    rdc3as_phase_correction_range_limit_t  phase_correction_range_limit;  ///< Phase Correction Range Limit
    rdc3as_angle_sine_correction_t         angle_sine_correction;         ///< Sine Angle Correction
    rdc3as_angle_cosine_correction_t       angle_cosine_correction;       ///< Cosine Angle Correction
    uint16_t offset_sine_fixed_value;                                     ///< Sine Side Common Off-set Correction Fixed Value Setting
    uint16_t offset_cosine_fixed_value;                                   ///< Cosine Side Common Off-set Correction Fixed Value Setting
    uint16_t gain_correction_fixed_value;                                 ///< Gain Correction Fixed Value
    uint16_t phase_sine_fixed_value;                                      ///< Sine Side Phase Correction Fixed Value
    uint16_t phase_cosine_fixed_value;                                    ///< Cosine Side Phase Correction Fixed Value
} rdc3as_sin_cos_correction_cfg_t;

/** Excitation Timer config */
typedef struct st_rdc3as_excitation_timer_cfg
{
    rdc3as_use_excitation_timer_t          use_excitation_timer;          ///< Use excitation timer
    rdc3as_zero_excitation_pulse_select_t  zero_excitation_pulse_select;  ///< Excitation Zero-Crossing Pulse Select
    rdc3as_et_software_trigger_t           et_software_trigger;           ///< ET Software Trigger
    rdc3as_et_compare_match_t              et_compare_match;              ///< ET Compare match select
    rdc3as_et_compare_int_t                et_compare_int;                ///< ET Compare interrupt
    rdc3as_et_dma_request_t                et_dma_request;                ///< DMA Request
    rdc3as_et_adconversion_start_trigger_t et_adconversion_start_trigger; ///< DMA Request
    rdc3as_et_zero_signal_edge_select_t    et_zero_signal_edge_select;    ///< ET Zero-Crossing Signal Edge Select
    rdc3as_zero_crossing_int_t             zero_crossing_int;             ///< Excitation zero-crossing interrupt
    rdc3as_zero_excitation_source_t        zero_excitation_source;        ///< ET Excitation Source
    uint16_t et_compare_value;                                            ///< ET Compare value
    uint16_t et_reload_counter;                                           ///< ET Reload
} rdc3as_excitation_timer_cfg_t;

/** Built-in Self-Test config */
typedef struct st_rdc3as_bist_cfg
{
    rdc3as_use_bist_t              use_bist;              ///< Use BIST
    rdc3as_bist_type_t             bist_type;             ///< Use BIST Type
    rdc3as_bist_executed_setting_t bist_executed_setting; ///< BIST executed setting
} rdc3as_bist_cfg_t;

/** ET Capture */
typedef struct st_rdc_et_value
{
    uint16_t cap;                      ///< ET Capture
    uint16_t cmp;                      ///< ET Compare
} rdc_et_value_t;

/** ET Counter */
typedef struct st_rdc_et_counter
{
    uint16_t et_counter_register;         ///< ET Counter Register
    uint16_t zero_period_measure_counter; ///< Zero-Crossing Period Measurement Counter
} rdc_et_counter_t;

/** Extended configuration structure for RDC3AS. This structure contains RDC3AS specific configurations */
typedef struct st_rdc3as_extended_cfg
{
    dsadc_group_delay_setting_t             group_delay_setting;             ///< DSADC group delay setting
    dsadc_output_update_frequency_setting_t output_update_frequency_setting; ///< DSADC output update frequency setting
    rdc3as_exc_signal_cfg_t                 excitation_signal_cfg;           ///< Excitation signal source configuration
    rdc3as_sens_cfg_t req_sens_selection;                                    ///< Required sensor selection
    rdc3as_exc_component_extraction_cfg_t exc_component_extract_cfg;         ///< Excitation component extraction configuration
    rdc3as_pi_compensator_cfg_t           pi_compensator_cfg;                ///< PI compensator bandwidth setting
    rdc3as_max_angular_veloc_t            max_angular_veloc;                 ///< Maximum angular velocity setting
    rdc3as_compare_match_int_cfg_t        compare_match_int_cfg;             ///< Compare match interrupt configuration
    rdc3as_encoder_pulse_output_cfg_t     encoder_pulse_output_cfg;          ///< Encoder Pulse Output configuration
    rdc3as_agcon_cfg_t              agcon_cfg;                               ///< Forced gain control (AGCON) configuration
    rdc3as_monitor_func_cfg_t       monitor_func_cfg;                        ///< Monitor function configuration
    rdc3as_err_detection_cfg_t      err_detect_cfg;                          ///< Error detection configuration
    rdc3as_sin_cos_correction_cfg_t sin_cos_correction_cfg;                  ///< Sine and Cosine Correction setting
    rdc3as_excitation_timer_cfg_t   excitation_timer_cfg;                    ///< Excitation Timer config
    rdc3as_bist_cfg_t               bist_cfg;                                ///< Built-in Self-Test config
} rdc3as_extended_cfg_t;

/** RDC3AS instance control block. DO NOT INITIALIZE.  Initialized in @ref rdc_api_t::open() */
typedef struct st_rdc3as_instance_ctrl
{
    uint32_t          open;                           ///< Whether or not channel is open
    uint32_t          start;                          ///< Whether or not channel is start
    const rdc_cfg_t * p_cfg;                          ///< Pointer to initial configurations
    R_RDC3ASn_Type  * p_reg;                          ///< Base register for this channel

    volatile R_RDC3ASn_CLS_Type * p_rdc3as_cls;       ///< Cached pointer to RDC3AS register block for the configured unit.

    void (* p_callback)(rdc_callback_args_t * p_arg); ///< Pointer to callback
    rdc_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument
    void const          * p_context;                  ///< Pointer to context to be passed into callback function
} rdc3as_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this instance. */
extern const rdc_api_t g_rdc_on_rdc3as;

/** @endcond */

fsp_err_t R_RDC3AS_Open(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg);
fsp_err_t R_RDC3AS_Start(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg);
fsp_err_t R_RDC3AS_PosSpdCalc(rdc_ctrl_t * const        p_ctrl,
                              rdc_cfg_t const * const   p_cfg,
                              rdc_result_data_t * const p_conversion_data);
fsp_err_t R_RDC3AS_ErrorGet(rdc_ctrl_t * const p_ctrl, rdc_error_status_t * const p_error_status);
fsp_err_t R_RDC3AS_InfoGet(rdc_ctrl_t * const p_ctrl, rdc_info_t * const p_info);
fsp_err_t R_RDC3AS_CompensationParameterUpdate(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AS_EtValueGet(rdc_ctrl_t * const p_ctrl, rdc_et_value_t * const p_value);
fsp_err_t R_RDC3AS_EtCounterGet(rdc_ctrl_t * const p_ctrl, rdc_et_counter_t * const p_counter);
fsp_err_t R_RDC3AS_CallbackSet(rdc_ctrl_t * const          p_ctrl,
                               void (                    * p_callback)(rdc_callback_args_t * p_args),
                               void const * const          p_context,
                               rdc_callback_args_t * const p_callback_memory);
fsp_err_t R_RDC3AS_Reset(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AS_Stop(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AS_Close(rdc_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end addtogroup RDC3AS)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_RDC3AS_H */
