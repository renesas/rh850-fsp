/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RDC3AL_H
#define R_RDC3AL_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_rdc3al_cfg.h"
#include "r_rdc_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RDC3AL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** RDC3AL status */
typedef enum  e_rdc3al_status          /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    RDC3AL_STATUS_STOP = 0,            ///< Stop mode
    RDC3AL_STATUS_RUN  = 1,            ///< Run mode
} rdc3al_status_t;

/** Use ADC Software BIST */
typedef enum e_rdc3al_use_adc_software_bist
{
    RDC3AL_USE_ADC_SOFTWARE_BIST_NOT_USE = 0U, ///< Not use
    RDC3AL_USE_ADC_SOFTWARE_BIST_USED    = 1U, ///< Use ADC software BIST
} rdc3al_use_adc_software_bist_t;

/** Use BIST */
typedef enum e_rdc3al_use_bist
{
    RDC3AL_USE_BIST_NOT_USE = 0U,      ///< Not use
    RDC3AL_USE_BIST_USED    = 1U,      ///< Use BIST
} rdc3al_use_bist_t;

/** Built-in Self-Test config */
typedef struct st_rdc3al_bist_cfg
{
    rdc3al_use_bist_t              use_bist;              ///< Use BIST
    rdc3al_use_adc_software_bist_t use_adc_software_bist; ///< Use ADC software BIST
    uint16_t long_bist_event;                             ///< Long BIST event
    uint16_t short_bist_event;                            ///< Long BIST event
    uint16_t adc_bist_value;                              ///< ADC software BIST value
} rdc3al_bist_cfg_t;

/** ET Excitation Source */
typedef enum e_rdc3al_zero_excitation_source
{
    RDC3AL_ZERO_EXCITATION_SOURCE_ANALOG    = 0U, ///< Zero-crossing excitation from analog comparator
    RDC3AL_ZERO_EXCITATION_SOURCE_EXTRACTED = 1U, ///< Zero-crossing excitation from extracted
} rdc3al_zero_excitation_source_t;

/** Excitation zero-crossing interrupt */
typedef enum e_rdc3al_zero_crossing_int
{
    RDC3AL_ZERO_CROSSING_INT_DISABLE = 0U, ///< Excitation zero-crossing interrupt disable
    RDC3AL_ZERO_CROSSING_INT_ENABLE  = 1U, ///< Excitation zero-crossing interrupt enable
} rdc3al_zero_crossing_int_t;

/** ET signal generate */
typedef enum e_rdc3al_et_signal_generate
{
    RDC3AL_ET_SIGNAL_GENERATE_NO_SIGNAL   = 0U, ///< ET signal generate no signal
    RDC3AL_ET_SIGNAL_GENERATE_AD_TRIGGER  = 1U, ///< ET signal generate ad trigger
    RDC3AL_ET_SIGNAL_GENERATE_DMA_REQUEST = 2U, ///< ET signal generate dma request
} rdc3al_et_signal_generate_t;

/** ET Compare interrupt */
typedef enum e_rdc3al_et_compare_int
{
    RDC3AL_ET_COMPARE_INT_DISABLE = 0U, ///< ET Compare interrupt disable
    RDC3AL_ET_COMPARE_INT_ENABLE  = 1U, ///< ET Compare interrupt enable
} rdc3al_et_compare_int_t;

/** ET Compare match select */
typedef enum e_rdc3al_et_compare_match
{
    RDC3AL_ET_COMPARE_MATCH_DISABLE = 0U, ///< ET Compare match disable
    RDC3AL_ET_COMPARE_MATCH_ENABLE  = 1U, ///< ET Compare match enable
} rdc3al_et_compare_match_t;

/** Use excitation timer */
typedef enum e_rdc3al_use_excitation_timer
{
    RDC3AL_USE_EXCITATION_TIMER_NOT_USE = 0U, ///< Not use excitation timer
    RDC3AL_USE_EXCITATION_TIMER_USED    = 1U, ///< Use Excitation timer
} rdc3al_use_excitation_timer_t;

/** Excitation Timer config */
typedef struct st_rdc3al_excitation_timer_cfg
{
    rdc3al_use_excitation_timer_t   use_excitation_timer;   ///< Use excitation timer
    rdc3al_et_compare_match_t       et_compare_match;       ///< ET Compare match select
    rdc3al_et_compare_int_t         et_compare_int;         ///< ET Compare interrupt
    rdc3al_et_signal_generate_t     et_signal_generate;     ///< ET signal generate
    rdc3al_zero_crossing_int_t      zero_crossing_int;      ///< Excitation zero-crossing interrupt
    rdc3al_zero_excitation_source_t zero_excitation_source; ///< ET Excitation Source
    uint16_t et_compare_value;                              ///< ET Compare value
    uint16_t et_reload_time;                                ///< ET Reload
} rdc3al_excitation_timer_cfg_t;

/** Cosine Angle Correction */
typedef enum e_rdc3al_angle_cosine_correction
{
    RDC3AL_ANGLE_COSINE_CORRECTION_NO_CORRECTION = 0U,    ///< Cosine Angle Correction no correction
    RDC3AL_ANGLE_COSINE_CORRECTION_MAX_POSITIVE  = 2047U, ///< Cosine Angle Correction max positive
    RDC3AL_ANGLE_COSINE_CORRECTION_MAX_NEGATIVE  = 2048U  ///< Cosine Angle Correction max negative
} rdc3al_angle_cosine_correction_t;

/** Sine Angle Correction */
typedef enum e_rdc3al_angle_sine_correction
{
    RDC3AL_ANGLE_SINE_CORRECTION_NO_CORRECTION = 0U,    ///< Sine Angle Correction no correction
    RDC3AL_ANGLE_SINE_CORRECTION_MAX_POSITIVE  = 2047U, ///< Sine Angle Correction max positive
    RDC3AL_ANGLE_SINE_CORRECTION_MAX_NEGATIVE  = 2048U  ///< Sine Angle Correction max negative
} rdc3al_angle_sine_correction_t;

/** Phase Correction Range Limit */
typedef enum e_rdc3al_phase_correction_range_limit
{
    RDC3AL_PHASE_CORRECTION_RANGE_LIMIT_3US = 0U, ///< Phase Correction Range Limit 3us
    RDC3AL_PHASE_CORRECTION_RANGE_LIMIT_1US = 1U, ///< Phase Correction Range Limit 1us
    RDC3AL_PHASE_CORRECTION_RANGE_LIMIT_6US = 2U, ///< Phase Correction Range Limit 6us
    RDC3AL_PHASE_CORRECTION_RANGE_LIMIT_0US = 3U  ///< Phase Correction Range Limit 0us
} rdc3al_phase_correction_range_limit_t;

/** Enable/Disable Phase Correction */
typedef enum e_rdc3al_phase_correction
{
    RDC3AL_PHASE_CORRECTION_DISABLE = 0U, ///< Disable Phase Correction
    RDC3AL_PHASE_CORRECTION_ENABLE  = 1U, ///< Enable Phase Correction
} rdc3al_phase_correction_t;

/** Phase Correction Type Select */
typedef enum e_rdc3al_phase_correction_type
{
    RDC3AL_PHASE_CORRECTION_TYPE_NO_CORRECTION              = 0U, ///< Phase Correction Type Select no
    RDC3AL_PHASE_CORRECTION_TYPE_USE_CONTINUOUS_AUTO_CALIB  = 1U, ///< Phase Correction Type Select continuous auto
    RDC3AL_PHASE_CORRECTION_TYPE_USE_ONE_TIME_AUTO_CALIB    = 2U, ///< Phase Correction Type Select 1time auto
    RDC3AL_PHASE_CORRECTION_TYPE_USE_FIXED_VALUE_CORRECTION = 3U  ///< Phase Correction Type Select fixed value
} rdc3al_phase_correction_type_t;

/** Offset Correction Range Limit */
typedef enum e_rdc3al_offset_correction_range_limit
{
    RDC3AL_OFFSET_CORRECTION_RANGE_LIMIT_150 = 0U, ///< Offset_correction_range_limit 150mV
    RDC3AL_OFFSET_CORRECTION_RANGE_LIMIT_78  = 1U, ///< Offset_correction_range_limit 78mV
    RDC3AL_OFFSET_CORRECTION_RANGE_LIMIT_625 = 2U, ///< Offset_correction_range_limit 625mV
    RDC3AL_OFFSET_CORRECTION_RANGE_LIMIT_0   = 3U  ///< Offset_correction_range_limit 0mV
} rdc3al_offset_correction_range_limit_t;

/** Offset Correction Type Select */
typedef enum e_rdc3al_offset_correction_type
{
    RDC3AL_OFFSET_CORRECTION_TYPE_NO_CORRECTION              = 0U, ///< No correction fixed to 00
    RDC3AL_OFFSET_CORRECTION_TYPE_USE_FIXED_VALUE_CORRECTION = 1U, ///< Always use the fixed correction value
    RDC3AL_OFFSET_CORRECTION_TYPE_TYPE_FOLLOW_GAIN_TYPE      = 2U  ///< Follow gain type
} rdc3al_offset_correction_type_t;

/** Gain Correction Range Limit */
typedef enum e_rdc3al_gain_correction_range_limit
{
    RDC3AL_GAIN_CORRECTION_RANGE_LIMIT_20 = 0U, ///< Gain Correction Range Limit 20%
    RDC3AL_GAIN_CORRECTION_RANGE_LIMIT_10 = 1U, ///< Gain Correction Range Limit 10%
    RDC3AL_GAIN_CORRECTION_RANGE_LIMIT_40 = 2U, ///< Gain Correction Range Limit 40%
    RDC3AL_GAIN_CORRECTION_RANGE_LIMIT_0  = 3U  ///< Gain Correction Range Limit 0%
} rdc3al_gain_correction_range_limit_t;

/** Gain Correction Type Select */
typedef enum e_rdc3al_gain_correction_type
{
    RDC3AL_GAIN_CORRECTION_TYPE_NO_CORRECTION              = 0U, ///< No correction
    RDC3AL_GAIN_CORRECTION_TYPE_USE_FIXED_VALUE_CORRECTION = 1U, ///< Always use the fixed correction value set by GNCNM
    RDC3AL_GAIN_CORRECTION_TYPE_USE_ONE_TIME_AUTO_CALIB    = 2U, ///< Use the correction value obtained from the calculation at the time of GNCST being set
    RDC3AL_GAIN_CORRECTION_TYPE_USE_CONTINUOUS_AUTO_CALIB  = 3U  ///< Use the correction value obtained from the calculation at the time of zphase output following GNCST being set
} rdc3al_gain_correction_type_t;

/** Enable/Disable Gain and Noise correction */
typedef enum e_rdc3al_gain_noise_correction
{
    RDC3AL_GAIN_NOISE_CORRECTION_DISABLE = 0U, ///< Disable Gain and Noise correction
    RDC3AL_GAIN_NOISE_CORRECTION_ENABLE  = 1U  ///< Enable Gain and Noise correction
} rdc3al_gain_noise_correction_t;

/** Selects the noise elimination target */
typedef enum e_rdc3al_noise_elimination_target
{
    RDC3AL_NOISE_ELIMINATION_TARGET_ONLY_CORRECTION_BLOCK               = 0U, ///< Use filter only for correction block
    RDC3AL_NOISE_ELIMINATION_TARGET_BOTH_CORRECTION_AND_ANGLE_CAL_BLOCK = 1U  ///< Use filter for both correction and angle calculation block
} rdc3al_noise_elimination_target_t;

/** Selects the noise elimination comparison */
typedef enum e_rdc3al_noise_elimination_compare
{
    RDC3AL_NOISE_ELIMINATION_COMPARE_WITH_LAST_PREVIOUS  = 0U, ///< Compare with last and previous AD conversion results
    RDC3AL_NOISE_ELIMINATION_COMPARE_WITH_LAST_2PREVIOUS = 1U  ///< Compare with last and two previous AD conversion results
} rdc3al_noise_elimination_compare_t;

/** Set threshold ADC noise elimination */
typedef enum e_rdc3al_noise_elimination_threshold
{
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_128  = 0U, ///< Threshold for noise 156mV
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_32   = 1U, ///< Threshold for noise 39mV
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_64   = 2U, ///< Threshold for noise 78mV
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_256  = 4U, ///< Threshold for noise 313mV
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_512  = 5U, ///< Threshold for noise 625mV
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_1024 = 6U, ///< Threshold for noise 1250mV
    RDC3AL_NOISE_ELIMINATION_THRESHOLD_2048 = 7U  ///< Threshold for noise 2500mV
} rdc3al_noise_elimination_threshold_t;

/** Enable/Disable ADC stucking detection */
typedef enum e_rdc3al_stucking_detection
{
    RDC3AL_STUCKING_DETECTION_ENABLE  = 0U, ///< Stucking detector is enabled
    RDC3AL_STUCKING_DETECTION_DISABLE = 1U  ///< Stucking detector is disabled
} rdc3al_stucking_detection_t;

/** Enable/Disable ADC noise elimination */
typedef enum e_rdc3al_noise_elimination
{
    RDC3AL_NOISE_ELIMINATION_ENABLE  = 0U, ///< Noise eliminator is enabled
    RDC3AL_NOISE_ELIMINATION_DISABLE = 1U  ///< Noise eliminator is disabled
} rdc3al_noise_elimination_t;

/** Sine and Cosine Correction Setting */
typedef struct st_rdc3al_sin_cos_correction_cfg
{
    rdc3al_noise_elimination_t           adc_noise_elimination_select;      ///< Enable/Disable ADC noise elimination
    rdc3al_stucking_detection_t          adc_stucking_detection_select;     ///< Enable/Disable ADC stucking detection
    rdc3al_noise_elimination_threshold_t adc_noise_elimination_threshold;   ///< Set threshold ADC noise elimination
    rdc3al_noise_elimination_compare_t   adc_noise_elimination_compare_sel; ///< Selects the noise elimination comparison
    rdc3al_noise_elimination_target_t    adc_noise_elimination_target_sel;  ///< Selects the noise elimination target
    rdc3al_gain_noise_correction_t       gain_noise_correction_select;      ///< Enable/Disable Gain and Noise correction
    rdc3al_gain_correction_type_t        gain_correction_type_sel;          ///< Gain Correction Type Select
    uint16_t gain_correction_fixed_value;                                   ///< Gain Correction Fixed Value
    rdc3al_gain_correction_range_limit_t gain_correction_range_limit;       ///< Gain Correction Range Limit
    rdc3al_offset_correction_type_t      offset_correction_type_sel;        ///< Offset Correction Type Select
    uint16_t offset_sine_fixed_value;                                       ///< Sine Side Common Off-set Correction Fixed Value Setting
    uint16_t offset_cosine_fixed_value;                                     ///< Cosine Side Common Off-set Correction Fixed Value Setting
    rdc3al_offset_correction_range_limit_t offset_correction_range_limit;   ///< Offset Correction Range Limit
    rdc3al_phase_correction_t              phase_correction_select;         ///< Enable/Disable Phase correction
    rdc3al_phase_correction_type_t         phase_correction_type_sel;       ///< Phase Correction Type Select
    uint16_t phase_sine_fixed_value;                                        ///< Sine Side Phase Correction Fixed Value
    uint16_t phase_cosine_fixed_value;                                      ///< Cosine Side Phase Correction Fixed Value
    rdc3al_phase_correction_range_limit_t phase_correction_range_limit;     ///< Phase Correction Range Limit
    rdc3al_angle_sine_correction_t        angle_sine_correction;            ///< Sine Angle Correction
    rdc3al_angle_cosine_correction_t      angle_cosine_correction;          ///< Cosine Angle Correction
} rdc3al_sin_cos_correction_cfg_t;

/** PGA Inversion config */
typedef enum e_rdc3al_pga_inversion
{
    RDC3AL_PGA_INVERSION_NO_INVERSION         = 0U, ///< No PGA Inversion
    RDC3AL_PGA_INVERSION_AFTER_EXCITATION     = 1U, ///< PGA Inversion after excition
    RDC3AL_PGA_INVERSION_AFTER_SIN_COS_SWITCH = 2U, ///< PGA Inversion after sin/cos switch
    RDC3AL_PGA_INVERSION_AFTER_BOTH           = 3U, ///< PGA Inversion after both
} rdc3al_pga_inversion_t;

/** Enable/Disable Automatic ROM Table Correction */
typedef enum e_rdc3al_rom_tbl_auto_correction
{
    RDC3AL_ROM_TBL_AUTO_CORRECTION_DISABLE = 0U, ///< Automatic ROM Table Correction is disabled
    RDC3AL_ROM_TBL_AUTO_CORRECTION_ENABLE  = 1U  ///< Automatic ROM Table Correction is enabled
} rdc3al_rom_tbl_auto_correction_t;

/** Excitation Amplitude Automatic Adjustment Stop Setting */
typedef enum e_rdc3al_exc_ampli_auto_adj_stop
{
    RDC3AL_EXC_AMPLI_AUTO_ADJ_STOP_DISABLE = 0U, ///< Automatic adjustment is not stopped when error occured
    RDC3AL_EXC_AMPLI_AUTO_ADJ_STOP_ENABLE  = 1U  ///< Automatic adjustment is stopped when error occured
} rdc3al_exc_ampli_auto_adj_stop_t;

/** Excitation Amplitude Sum-of-Squares Judgment Time Select */
typedef enum e_rdc3al_exc_ampli_squar_jud_time
{
    RDC3AL_EXC_AMPLI_SQUAR_JUD_TIME_1MS  = 0U, ///< Adjust every 1 ms
    RDC3AL_EXC_AMPLI_SQUAR_JUD_TIME_10MS = 1U  ///< Adjust every 10 ms
} rdc3al_exc_ampli_squar_jud_time_t;

/** Excitation Output Value Setting */
typedef enum e_rdc3al_exc_manual_out_val
{
    RDC3AL_EXC_MANUAL_OUT_VAL_TYP_MINUS_40 = 0U, ///< excitation output value TYP - 40%
    RDC3AL_EXC_MANUAL_OUT_VAL_TYP_MINUS_20 = 1U, ///< excitation output value TYP - 20%
    RDC3AL_EXC_MANUAL_OUT_VAL_TYP_0        = 2U, ///< excitation output value TYP 0%
    RDC3AL_EXC_MANUAL_OUT_VAL_TYP_PLUS_20  = 3U  ///< excitation output value TYP + 20%
} rdc3al_exc_manual_out_val_t;

/** Excitation Output Amplitude Mode Setting */
typedef enum e_rdc3al_exc_output_mode
{
    RDC3AL_EXC_OUTPUT_MODE_MANUAL_SET  = 0U, ///< The excitation output automatic manually set by manual_exc_out_val
    RDC3AL_EXC_OUTPUT_MODE_AUTO_ADJUST = 1U  ///< The value set for the excitation output automatic adjustment.
} rdc3al_exc_output_mode_t;

/** Excitation Amplitude Automatic Adjustment Order Select */
typedef enum e_rdc3al_exc_adj_order
{
    RDC3AL_EXC_ADJ_ORDER_OUTPUT_FIRST = 0U, ///< Adjust excitation output first, then input gain resistance
    RDC3AL_EXC_ADJ_ORDER_GAIN_FIRST   = 1U  ///< Adjust input gain resistance first, then excitation output
} rdc3al_exc_adj_order_t;

/** Setting the input gain resistance (RF) value */
typedef enum e_rdc3al_input_gain_res_val
{
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_MINUS_40 = 0U, ///< input gain resistance value TYP - 40%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_MINUS_30 = 1U, ///< input gain resistance value TYP - 30%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_MINUS_20 = 2U, ///< input gain resistance value TYP - 20%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_MINUS_10 = 3U, ///< input gain resistance value TYP - 10%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_0        = 4U, ///< input gain resistance value TYP +- 0%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_PLUS_10  = 5U, ///< input gain resistance value TYP + 10%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_PLUS_20  = 6U, ///< input gain resistance value TYP + 20%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_PLUS_30  = 7U, ///< input gain resistance value TYP + 30%
    RDC3AL_INPUT_GAIN_RES_VAL_TYP_PLUS_40  = 8U  ///< input gain resistance value TYP + 40%
} rdc3al_input_gain_res_val_t;

/** Select type of the Input Gain Resistance Value */
typedef enum e_rdc3al_input_gain_res_type
{
    RDC3AL_INPUT_GAIN_RES_TYPE_FROM_FLASH_TRIM  = 0U, ///< Use value trimmed from flash memory
    RDC3AL_INPUT_GAIN_RES_TYPE_FROM_IRSC_DIRECT = 1U, ///< Use value from IRSC[3:0]
    RDC3AL_INPUT_GAIN_RES_TYPE_RES_AUTO_ADJUST  = 3U  ///< Use auto-adjusted gain resistance
} rdc3al_input_gain_res_type_t;

/** PGA Gain config */
typedef enum e_rdc3al_pga_gain
{
    RDC3AL_PGA_GAIN_NORMAL = 0U,       ///< PGA Gain Normal
    RDC3AL_PGA_GAIN_X1     = 1U,       ///< PGA Gain X1
} rdc3al_pga_gain_t;

/** Automatic Amplitude Adjustment Setting */
typedef struct st_rdc3al_auto_ampli_adj_cfg_t
{
    rdc3al_pga_gain_t                 pga_gain;                    ///< PGA gain
    rdc3al_input_gain_res_type_t      input_gain_res_type_sel;     ///< Input gain resistance type selection
    rdc3al_input_gain_res_val_t       input_gain_res_val;          ///< Input gain resistance value setting
    rdc3al_exc_adj_order_t            exc_ampli_auto_adj_ord_sel;  ///< Excitation Amplitude Automatic Adjustment Order Select
    rdc3al_exc_output_mode_t          exc_out_mode;                ///< Excitation Output Amplitude Mode Setting
    rdc3al_exc_manual_out_val_t       manual_exc_out_val;          ///< Manual Excitation Output Value Setting
    rdc3al_exc_ampli_squar_jud_time_t exc_ampli_squar_jud_time;    ///< Excitation Amplitude sum of Squares judge Time Select
    rdc3al_exc_ampli_auto_adj_stop_t  exc_ampli_auto_adj_stop_set; ///< Excitation Amplitude Automatic Adjustment Stop Setting
} rdc3al_auto_ampli_adj_cfg_t;

/** Disable/Enable Error Detection Interrupt */
typedef enum e_rdc3al_error_detection_int
{
    RDC3AL_ERROR_DETECTION_INT_DISABLE = 0U, ///< Disable Error Detection Interrupt
    RDC3AL_ERROR_DETECTION_INT_ENABLE  = 1U, ///< Enable Error Detection Interrupt
} rdc3al_error_detection_int_t;

/** Use Error Detection */
typedef enum e_rdc3al_use_error_detection
{
    RDC3AL_USE_ERROR_DETECTION_NOT_USE = 0U, ///< Not use
    RDC3AL_USE_ERROR_DETECTION_USED    = 1U, ///< Used
} rdc3al_use_error_detection_t;

/** Selects the number of excitation periods */
typedef enum e_rdc3al_err_ss_co_threshold
{
    RDC3AL_ERR_SS_CO_THRESHOLD_8_TIMES  = 0U, ///< 8 times
    RDC3AL_ERR_SS_CO_THRESHOLD_1_TIMES  = 1U, ///< 1 times
    RDC3AL_ERR_SS_CO_THRESHOLD_2_TIMES  = 2U, ///< 2 times
    RDC3AL_ERR_SS_CO_THRESHOLD_3_TIMES  = 3U, ///< 3 times
    RDC3AL_ERR_SS_CO_THRESHOLD_4_TIMES  = 4U, ///< 4 times
    RDC3AL_ERR_SS_CO_THRESHOLD_16_TIMES = 5U, ///< 16 times
    RDC3AL_ERR_SS_CO_THRESHOLD_32_TIMES = 6U, ///< 32 times
    RDC3AL_ERR_SS_CO_THRESHOLD_64_TIMES = 7U, ///< 64 times
} rdc3al_err_ss_co_threshold_t;

/** Timing to start detection of a power/ground short error */
typedef enum e_rdc3al_err_short_circuit_timing
{
    RDC3AL_ERR_SHORT_CIRCUIT_TIMING_NO_DETECT = 0U, ///< Power/Ground short error no detection
    RDC3AL_ERR_SHORT_CIRCUIT_TIMING_VGST_BIT  = 1U, ///< Power/Ground short error write VGST
    RDC3AL_ERR_SHORT_CIRCUIT_TIMING_10MS      = 2U, ///< Power/Ground short error every 10ms
} rdc3al_err_short_circuit_timing_t;

/** Select the error determination time for R/D conversion errors */
typedef enum e_rdc3al_err_det_time
{
    RDC3AL_ERR_DET_TIME_95_MS  = 0U,   ///< RDC error determination time is 95.8ms
    RDC3AL_ERR_DET_TIME_147_MS = 1U,   ///< RDC error determination time is 147ms
    RDC3AL_ERR_DET_TIME_5_MS   = 2U,   ///< RDC error determination time is 4.92ms
    RDC3AL_ERR_DET_TIME_7_MS   = 3U    ///< RDC error determination time is 7.37ms
} rdc3al_err_det_time_t;

/** Two Paths Conversions Error Threshold Setting */
typedef enum e_rdc3al_two_path_err_threshold
{
    RDC3AL_TWO_PATH_ERR_THRESHOLD_8LSB  = 0U, ///< +-8 LSB (12-bit resolution)
    RDC3AL_TWO_PATH_ERR_THRESHOLD_4LSB  = 1U, ///< +-4 LSB (12-bit resolution)
    RDC3AL_TWO_PATH_ERR_THRESHOLD_32LSB = 2U, ///< +-32 LSB (12-bit resolution)
    RDC3AL_TWO_PATH_ERR_THRESHOLD_64LSB = 3U  ///< +-64 LSB (12-bit resolution)
} rdc3al_two_path_err_threshold_t;

/** Disable/Enable view errors when they occur */
typedef enum e_rdc3al_view_error_sel
{
    RDC3AL_VIEW_ERROR_SEL_DISABLE = 0U, ///< Disable view errors when they occur
    RDC3AL_VIEW_ERROR_SEL_ENABLED = 1U, ///< Enable view errors when they occur
} rdc3al_view_error_sel_t;

/** Error detection setting */
typedef struct st_rdc3al_err_detection_cfg
{
    rdc3al_view_error_sel_t         view_error_sel;                ///< Disable/Enable view errors when they occur
    rdc3al_two_path_err_threshold_t two_paths_conv_err_threshold;  ///< Two paths conversion error threshold setting
    uint8_t                           rsv_sign_err_threshold;      ///< Resolver singal error comparison threshold
    uint16_t                          disconnect_err_vr_threshold; ///< Disconnect error threshold for VR resolver
    uint16_t                          disconnect_err_dc_threshold; ///< Disconnect error threshold for DC resolver
    uint16_t                          conv_err_det_circuit;        ///< Conversion error detection circuit setting
    rdc3al_err_det_time_t             conv_err_det_time;           ///< Conversion error determination time setting
    rdc3al_err_short_circuit_timing_t short_circuit_timing;        ///< Timing to start detection of a power/ground short error
    uint16_t                          ss_up_threshold;             ///< Sum-of-Squares Amplitude Upper Threshold
    uint16_t                          ss_lo_threshold;             ///< Sum-of-Squares Amplitude Lower Threshold
    rdc3al_err_ss_co_threshold_t      ss_co_threshold;             ///< Sum-of-Squares Amplitude Error Excitation Counts Threshold
    rdc3al_use_error_detection_t      use_error_detection;         ///< Use error detection
    rdc3al_error_detection_int_t      error_detection_int;         ///< Disable/Enable Error Detection Interrupt
} rdc3al_err_detection_cfg_t;

/** Sinmnt/Cosmnt External Pin Setting */
typedef enum e_rdc3al_sin_cos_monitor_pins
{
    RDC3AL_SIN_COS_MONITOR_PINS_OPEN   = 0U, ///< Output pins left open-circuit (no signal output)
    RDC3AL_SIN_COS_MONITOR_PINS_OUTPUT = 1U  ///< sinmnt and cosmnt signals output to external pins
} rdc3al_sin_cos_monitor_pins_t;

/** RDC3AL angular velocity measuring period select */
typedef enum e_rdc3al_angvel_measure_period
{
    RDC3AL_ANGVEL_MEASURE_PERIOD_12_US  = 0U, ///< 12.8 us
    RDC3AL_ANGVEL_MEASURE_PERIOD_51_US  = 1U, ///< 51.2 us
    RDC3AL_ANGVEL_MEASURE_PERIOD_102_US = 2U, ///< 102.4 us
    RDC3AL_ANGVEL_MEASURE_PERIOD_204_US = 3U  ///< 204.8 us
} rdc3al_angvel_measure_period_t;

/** Angular Velocity Output Fixing Select */
typedef enum e_rdc3al_angvel_output
{
    RDC3AL_ANGVEL_OUTPUT_NON_FIXED = 0U, ///< Non-fixing of the angular velocity value output in OMG reg
    RDC3AL_ANGVEL_OUTPUT_FIXED     = 1U  ///< Fixing of the angular velocity value output in OMG reg
} rdc3al_angvel_output_t;

/** PHI Output Fixing Select */
typedef enum e_rdc3al_phi_output
{
    RDC3AL_PHI_OUTPUT_NON_FIXED = 0U,  ///< Non-fixing of the angular value output in PHI
    RDC3AL_PHI_OUTPUT_FIXED     = 1U   ///< Fixing of the angular value output in PHI
} rdc3al_phi_output_t;

/** PHI Output Fixing Select */
typedef enum e_rdc3al_fix_trigger_method
{
    RDC3AL_FIX_TRIGGER_METHOD_BY_SOFTWARE = 0U, ///< Fix signal by software
    RDC3AL_FIX_TRIGGER_METHOD_BY_HARDWARE = 1U  ///< Fix signal by hardware
} rdc3al_fix_trigger_method_t;

/** RDC Data Select */
typedef enum e_rdc3al_data_select
{
    RDC3AL_DATA_SELECT_NO_SELECT            = 0U,  ///< RDC Data No Select
    RDC3AL_DATA_SELECT_SINE_ADC             = 25U, ///< Sine signal acquired by ADC
    RDC3AL_DATA_SELECT_COS_ADC              = 26U, ///< Cosine signal acquired by ADC
    RDC3AL_DATA_SELECT_SIN_OFFSET           = 28U, ///< Offset value of SINMNT
    RDC3AL_DATA_SELECT_COS_OFFSET           = 29U, ///< Offset value of COSMNT
    RDC3AL_DATA_SELECT_SS_1US               = 45U, ///< Square sum value updated every 1us
    RDC3AL_DATA_SELECT_SS_EXCITATION_PERIOD = 46U, ///< Square sum value updated every excitation period
    RDC3AL_DATA_SELECT_VARIATION_VALUE      = 47U, ///< Control variation value
    RDC3AL_DATA_SELECT_ADC_SOFTWARE_BIST    = 59U, ///< ADC Software BIST
} rdc3al_data_select_t;

/** Select AFCVCC */
typedef enum e_rdc3al_afcvcc_select
{
    RDC3AL_AFCVCC_SELECT_3V3 = 0U,     ///< Select AFCVCC 3V3
    RDC3AL_AFCVCC_SELECT_5V  = 1U      ///< Select AFCVCC 5V
} rdc3al_afcvcc_select_t;

/** RDC3AL monitor function configuration */
typedef struct st_rdc3al_monitor_func_cfg
{
    rdc3al_sin_cos_monitor_pins_t  sin_cos_monitor_pins;    ///< Sine Cosine monitor pins setting
    rdc3al_angvel_measure_period_t angvel_measure_period;   ///< Angular Velocity Measuring Period Select
    rdc3al_angvel_output_t         angvel_output_fixed_sel; ///< Angular Velocity Output Fixing Select
    rdc3al_fix_trigger_method_t    angvel_trigger_method;   ///< Method Trigger Fixing Angular Velocity
    rdc3al_phi_output_t            phi_output_fixed_sel;    ///< PHI Output Fixing Select
    rdc3al_fix_trigger_method_t    phi_trigger_method;      ///< Method Trigger Fixing PHI
    rdc3al_data_select_t           data_select;             ///< RDC Data Select
    rdc3al_afcvcc_select_t         afcvcc_select;           ///< Select AFCVCC
} rdc3al_monitor_func_cfg_t;

/** AGC low gain limit setting when the 12-level or 7-level AGC is used */
typedef enum e_rdc3al_agc_low_gain_limit
{
    RDC3AL_AGC_LOW_GAIN_LIMIT_X64    = 1U,  ///< AGC low gain limit x64
    RDC3AL_AGC_LOW_GAIN_LIMIT_X32    = 2U,  ///< AGC low gain limit x32
    RDC3AL_AGC_LOW_GAIN_LIMIT_X16    = 3U,  ///< AGC low gain limit x16
    RDC3AL_AGC_LOW_GAIN_LIMIT_X8     = 4U,  ///< AGC low gain limit x8
    RDC3AL_AGC_LOW_GAIN_LIMIT_X4     = 5U,  ///< AGC low gain limit x4
    RDC3AL_AGC_LOW_GAIN_LIMIT_X2     = 6U,  ///< AGC low gain limit x2
    RDC3AL_AGC_LOW_GAIN_LIMIT_X1     = 7U,  ///< AGC low gain limit x1
    RDC3AL_AGC_LOW_GAIN_LIMIT_X05    = 8U,  ///< AGC low gain limit x0.5
    RDC3AL_AGC_LOW_GAIN_LIMIT_X025   = 9U,  ///< AGC low gain limit x0.25
    RDC3AL_AGC_LOW_GAIN_LIMIT_X0125  = 10U, ///< AGC low gain limit x0.125
    RDC3AL_AGC_LOW_GAIN_LIMIT_X00625 = 11U  ///< AGC low gain limit x0.0625
} rdc3al_agc_low_gain_limit_t;

/** AGC high gain limit setting when the 12-level or 7-level AGC is used */
typedef enum e_rdc3al_agc_high_gain_limit
{
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X64    = 1U,  ///< AGC high gain limit x64
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X32    = 2U,  ///< AGC high gain limit x32
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X16    = 3U,  ///< AGC high gain limit x16
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X8     = 4U,  ///< AGC high gain limit x8
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X4     = 5U,  ///< AGC high gain limit x4
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X2     = 6U,  ///< AGC high gain limit x2
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X1     = 7U,  ///< AGC high gain limit x1
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X05    = 8U,  ///< AGC high gain limit x0.5
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X025   = 9U,  ///< AGC high gain limit x0.25
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X0125  = 10U, ///< AGC high gain limit x0.125
    RDC3AL_AGC_HIGH_GAIN_LIMIT_X00625 = 11U  ///< AGC high gain limit x0.0625
} rdc3al_agc_high_gain_limit_t;

/** Restricts the AGC Kv gain from going high */
typedef enum e_rdc3al_agc_kv_gain_trans_restrict
{
    RDC3AL_AGC_KV_GAIN_TRANS_RESTRICT_ENABLE  = 0U, ///< Kv goes high on recovery from resolver signal error
    RDC3AL_AGC_KV_GAIN_TRANS_RESTRICT_DISABLE = 1U  ///< Kv does not go high on recovery from resolver signal error
} rdc3al_agc_kv_gain_trans_restrict_t;

/** Sets the initial value for the Kv gain on transitions to the AGCON state */
typedef enum e_rdc3al_short_bist_initial_agc_gain
{
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X4     = 0U,  ///< Initial Kv gain value for short BIST recovery AGCON is x4
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X00625 = 1U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.0625
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X0125  = 2U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.125
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X025   = 3U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.25
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X05    = 4U,  ///< Initial Kv gain value for short BIST recovery AGCON is x0.5
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X1     = 5U,  ///< Initial Kv gain value for short BIST recovery AGCON is x1
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X2     = 6U,  ///< Initial Kv gain value for short BIST recovery AGCON is x2
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X8     = 8U,  ///< Initial Kv gain value for short BIST recovery AGCON is x8
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X16    = 9U,  ///< Initial Kv gain value for short BIST recovery AGCON is x16
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X32    = 10U, ///< Initial Kv gain value for short BIST recovery AGCON is x32
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X64    = 11U, ///< Initial Kv gain value for short BIST recovery AGCON is x64
    RDC3AL_SHORT_BIST_INITIAL_AGC_GAIN_X128   = 12U  ///< Initial Kv gain value for short BIST recovery AGCON is x128
} rdc3al_short_bist_initial_agc_gain_t;

/** Set Forced gain control (AGCON) enable or disable */
typedef enum e_rdc3al_agcon_function
{
    RDC3AL_AGCON_FUNCTION_ENABLE  = 0U, ///< The AGCON function is enabled
    RDC3AL_AGCON_FUNCTION_DISABLE = 1U  ///< The AGCON function is disabled
} rdc3al_agcon_function_t;

/** Set Short-Period BIST Recovery AGCON enable or disable */
typedef enum e_rdc3al_short_bist_recovery
{
    RDC3AL_SHORT_BIST_RECOVERY_ENABLE  = 0U, ///< The short BIST recovery agcon function is enabled
    RDC3AL_SHORT_BIST_RECOVERY_DISABLE = 1U  ///< The short BIST recovery agcon function is disabled
} rdc3al_short_bist_recovery_t;

/** Forced gain control setting */
typedef struct st_rdc3al_agcon_cfg
{
    rdc3al_short_bist_recovery_t         short_bist_recover;          ///< Short-Period BIST recovery AGCON setting
    rdc3al_agcon_function_t              agcon_func_setting;          ///< AGCON function setting
    rdc3al_short_bist_initial_agc_gain_t short_bist_initial_agc_gain; ///< Short-Period BIST recovery AGCON setting
    rdc3al_agc_kv_gain_trans_restrict_t  agc_kv_gain_trans_restrict;  ///< AGC Kv gain transition restriction
    rdc3al_agc_high_gain_limit_t         agc_high_gain_limit;         ///< AGC high gain limit
    rdc3al_agc_low_gain_limit_t          agc_low_gain_limit;          ///< AGC low gain limit
} rdc3al_agcon_cfg_t;

/** Select the noise filter for the excitation component extraction circuit. */
typedef enum e_rdc3al_exc_extraction_noise_filter
{
    RDC3AL_EXC_EXTRACTION_NOISE_FILTER_DISABLE = 0U, ///< The noise filter is disabled
    RDC3AL_EXC_EXTRACTION_NOISE_FILTER_ENABLE  = 1U  ///< The noise filter is enabled
} rdc3al_exc_extraction_noise_filter_t;

/** RDC3AL excitation component extraction enable or disable */
typedef enum e_rdc3al_exc_component_extraction
{
    RDC3AL_EXC_COMPONENT_EXTRACTION_DISABLE = 0U, ///< Excitation component extraction function is disabled
    RDC3AL_EXC_COMPONENT_EXTRACTION_ENABLE  = 1U  ///< Excitation component extraction function is enabled
} rdc3al_exc_component_extraction_t;

/** Exication component extraction function setting */
typedef struct st_rdc3al_exc_component_extraction_cfg
{
    rdc3al_exc_component_extraction_t    exc_comp_extract;         ///< Excitation component extraction function
    rdc3al_exc_extraction_noise_filter_t exc_extract_noise_filter; ///< Excitation component extraction function
} rdc3al_exc_component_extraction_cfg_t;

typedef enum e_rdc3al_encoder_pulse_uvw_sel
{
    RDC3AL_ENCODER_PULSE_UVW_SEL_DISABLE = 0U,
    RDC3AL_ENCODER_PULSE_UVW_SEL_ENABLE  = 1U
} rdc3al_encoder_pulse_uvw_sel_t;

typedef enum e_rdc3al_encoder_pulse_z_sel
{
    RDC3AL_ENCODER_PULSE_Z_SEL_DISABLE = 0U,
    RDC3AL_ENCODER_PULSE_Z_SEL_ENABLE  = 1U
} rdc3al_encoder_pulse_z_sel_t;

typedef enum e_rdc3al_encoder_pulse_ab_sel
{
    RDC3AL_ENCODER_PULSE_AB_SEL_DISABLE = 0U,
    RDC3AL_ENCODER_PULSE_AB_SEL_ENABLE  = 1U
} rdc3al_encoder_pulse_ab_sel_t;

typedef enum e_rdc3al_encoder_pulse_pole_sel
{
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X1X1X1  = 1U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X2X2X2  = 2U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X3X3X3  = 3U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X4X4X4  = 4U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X5X1X1  = 5U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X6X1X1  = 6U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X8X1X1  = 8U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X9X1X1  = 9U,
    RDC3AL_ENCODER_PULSE_POLE_SEL_UVW_X10X1X1 = 10U
} rdc3al_encoder_pulse_pole_sel_t;

typedef struct st_rdc3al_encoder_pulse_output_cfg
{
    rdc3al_encoder_pulse_pole_sel_t encoder_pulse_pole_sel;
    rdc3al_encoder_pulse_ab_sel_t   encoder_pulse_ab_sel;
    rdc3al_encoder_pulse_z_sel_t    encoder_pulse_z_sel;
    rdc3al_encoder_pulse_uvw_sel_t  encoder_pulse_uvw_sel;
} rdc3al_encoder_pulse_output_cfg_t;

/** Compare angle degree */
typedef struct st_rdc3al_compare_angle_degree
{
    uint16_t compare_angle_degree0;    ///< Angle compare degree0
    uint16_t compare_angle_degree1;    ///< Angle compare degree1
    uint16_t compare_angle_degree2;    ///< Angle compare degree2
} rdc3al_compare_angle_degree_t;

/** Hysteresis output */
typedef enum e_rdc3al_hysteresis_output
{
    RDC3AL_HYSTERESIS_OUTPUT_ENABLE  = 0U, ///< Hysteresis circuit enable
    RDC3AL_HYSTERESIS_OUTPUT_DISABLE = 1U  ///< Hysteresis circuit disable
} rdc3al_hysteresis_output_t;

/** Match interrupt type */
typedef enum e_rdc3al_match_interrupt_type
{
    RDC3AL_MATCH_INTERRUPT_TYPE_MATCHING = 0U, ///< Angle compare match interrupt type matching
    RDC3AL_MATCH_INTERRUPT_TYPE_LATCHING = 1U  ///< Angle compare match interrupt type latching
} rdc3al_match_interrupt_type_t;

/** Select Match interrupt  */
typedef enum e_rdc3al_compare_match_int_sel
{
    RDC3AL_COMPARE_MATCH_INT_SEL_DISABLE = 0U, ///< Compare match interrupt feature is disabled
    RDC3AL_COMPARE_MATCH_INT_SEL_ENABLE  = 1U  ///< Compare match interrupt feature is enabled
} rdc3al_compare_match_int_sel_t;

/** Compare match interrupt */
typedef struct st_rdc3al_compare_match_int_cfg
{
    rdc3al_compare_match_int_sel_t compare_match_int_en; ///< Angle compare match interrupt select
    rdc3al_match_interrupt_type_t  match_interrupt_type; ///< Angle compare match interrupt type
    rdc3al_hysteresis_output_t     hysteresis_output;    ///< Hysteresis circuit select
    rdc3al_compare_angle_degree_t  compare_angle_degree; ///< Angle compare degree
} rdc3al_compare_match_int_cfg_t;

/** Set the maximum angular velocity */
typedef enum e_rdc3al_max_angular_veloc
{
    RDC3AL_MAX_ANGULAR_VELOC_120000_RPM = 0U, ///< Maximum angular velocity 120000 rpm
    RDC3AL_MAX_ANGULAR_VELOC_240000_RPM = 1U, ///< Maximum angular velocity 240000 rpm
    RDC3AL_MAX_ANGULAR_VELOC_480000_RPM = 2U, ///< Maximum angular velocity 480000 rpm
    RDC3AL_MAX_ANGULAR_VELOC_960000_RPM = 3U, ///< Maximum angular velocity 960000 rpm
    RDC3AL_MAX_ANGULAR_VELOC_15000_RPM  = 4U, ///< Maximum angular velocity  15000 rpm
    RDC3AL_MAX_ANGULAR_VELOC_60000_RPM  = 5U  ///< Maximum angular velocity  60000 rpm
} rdc3al_max_angular_veloc_t;

/** Setting the PI compensator bandwidth */
typedef enum e_rdc3al_pi_compensator_bandwidth
{
    RDC3AL_PI_COMPENSATOR_BANDWIDTH_800HZ       = 0U, // PI compensator bandwidth 800Hz
    RDC3AL_PI_COMPENSATOR_BANDWIDTH_1500HZ      = 3U, // PI compensator bandwidth 1500Hz
    RDC3AL_PI_COMPENSATOR_BANDWIDTH_1000HZ      = 4U, // PI compensator bandwidth 1000Hz
    RDC3AL_PI_COMPENSATOR_BANDWIDTH_500HZ       = 5U, // PI compensator bandwidth 500Hz
    RDC3AL_PI_COMPENSATOR_BANDWIDTH_200HZ       = 6U, // PI compensator bandwidth 200Hz
    RDC3AL_PI_COMPENSATOR_BANDWIDTH_AUTO_ADJUST = 7U  // PI compensator bandwidth auto adjustment
} rdc3al_pi_compensator_bandwidth_t;

/** Set the Higher Kv side when fixed Kv or 2-level AGC method is used */
typedef enum e_rdc3al_high_kv_gain_sel
{
    RDC3AL_HIGH_KV_GAIN_SEL_X32    = 0U,  ///< Low Kv gain x32
    RDC3AL_HIGH_KV_GAIN_SEL_X00625 = 1U,  ///< Low Kv gain x0.0625
    RDC3AL_HIGH_KV_GAIN_SEL_X0125  = 2U,  ///< Low Kv gain x0.125
    RDC3AL_HIGH_KV_GAIN_SEL_X025   = 3U,  ///< Low Kv gain x0.25
    RDC3AL_HIGH_KV_GAIN_SEL_X05    = 4U,  ///< Low Kv gain x0.5
    RDC3AL_HIGH_KV_GAIN_SEL_X1     = 5U,  ///< Low Kv gain x1
    RDC3AL_HIGH_KV_GAIN_SEL_X2     = 6U,  ///< Low Kv gain x2
    RDC3AL_HIGH_KV_GAIN_SEL_X4     = 7U,  ///< Low Kv gain x4
    RDC3AL_HIGH_KV_GAIN_SEL_X8     = 8U,  ///< Low Kv gain x8
    RDC3AL_HIGH_KV_GAIN_SEL_X16    = 9U,  ///< Low Kv gain x16
    RDC3AL_HIGH_KV_GAIN_SEL_X64    = 11U, ///< Low Kv gain x64
    RDC3AL_HIGH_KV_GAIN_SEL_X128   = 12U  ///< Low Kv gain x128
} rdc3al_high_kv_gain_sel_t;

/** Set the lower Kv side when fixed Kv or 2-level AGC method is used */
typedef enum e_rdc3al_low_kv_gain_sel
{
    RDC3AL_LOW_KV_GAIN_SEL_X1     = 0U,  ///< Low Kv gain x1
    RDC3AL_LOW_KV_GAIN_SEL_X00625 = 1U,  ///< Low Kv gain x0.0625
    RDC3AL_LOW_KV_GAIN_SEL_X0125  = 2U,  ///< Low Kv gain x0.125
    RDC3AL_LOW_KV_GAIN_SEL_X025   = 3U,  ///< Low Kv gain x0.25
    RDC3AL_LOW_KV_GAIN_SEL_X05    = 4U,  ///< Low Kv gain x0.5
    RDC3AL_LOW_KV_GAIN_SEL_X2     = 6U,  ///< Low Kv gain x2
    RDC3AL_LOW_KV_GAIN_SEL_X4     = 7U,  ///< Low Kv gain x4
    RDC3AL_LOW_KV_GAIN_SEL_X8     = 8U,  ///< Low Kv gain x8
    RDC3AL_LOW_KV_GAIN_SEL_X16    = 9U,  ///< Low Kv gain x16
    RDC3AL_LOW_KV_GAIN_SEL_X32    = 10U, ///< Low Kv gain x32
    RDC3AL_LOW_KV_GAIN_SEL_X64    = 11U, ///< Low Kv gain x64
    RDC3AL_LOW_KV_GAIN_SEL_X128   = 12U  ///< Low Kv gain x128
} rdc3al_low_kv_gain_sel_t;

/** Select the clock period used for determining the control variation. The timming value is when CCLK is
 * running at 40MHz */
typedef enum e_rdc3al_ctrl_var_determin_clk
{
    RDC3AL_CTRL_VAR_DETERMIN_CLK_50US  = 0U, // 50us clock period
    RDC3AL_CTRL_VAR_DETERMIN_CLK_100US = 1U, // 100us clock period
    RDC3AL_CTRL_VAR_DETERMIN_CLK_200US = 2U, // 200us clock period
    RDC3AL_CTRL_VAR_DETERMIN_CLK_25US  = 3U, // 25us clock period
    RDC3AL_CTRL_VAR_DETERMIN_CLK_400US = 4U, // 400us clock period
    RDC3AL_CTRL_VAR_DETERMIN_CLK_800US = 5U  // 800us clock period
} rdc3al_ctrl_var_determin_clk_t;

/** Selects the Ki gain in the PI compensator */
typedef enum e_rdc3al_ki_gain_sel
{
    RDC3AL_KI_GAIN_SEL_X1    = 0U,     ///< Ki gain x1
    RDC3AL_KI_GAIN_SEL_X0125 = 1U,     ///< Ki gain x0.125
    RDC3AL_KI_GAIN_SEL_X025  = 2U,     ///< Ki gain x0.25
    RDC3AL_KI_GAIN_SEL_X05   = 3U,     ///< Ki gain x0.5
    RDC3AL_KI_GAIN_SEL_X2    = 4U,     ///< Ki gain x2
    RDC3AL_KI_GAIN_SEL_X4    = 5U,     ///< Ki gain x4
    RDC3AL_KI_GAIN_SEL_X8    = 6U,     ///< Ki gain x8
    RDC3AL_KI_GAIN_SEL_X16   = 7U      ///< Ki gain x16
} rdc3al_ki_gain_sel_t;

/** Kp Gain Quadruple */
typedef enum e_rdc3al_kp_gain_quad
{
    RDC3AL_KP_GAIN_QUAD_X1 = 0U,       ///< Kp gain is not quadrupled (x1)
    RDC3AL_KP_GAIN_QUAD_X4 = 1U,       ///< Kp gain is quadrupled (x4)
} rdc3al_kp_gain_quad_t;

/** Selects the Kp gain in the PI compensator */
typedef enum e_rdc3al_kp_gain_sel
{
    RDC3AL_KP_GAIN_SEL_X1   = 0U,      ///< Kp gain x1
    RDC3AL_KP_GAIN_SEL_X025 = 1U,      ///< Kp gain x0.25
    RDC3AL_KP_GAIN_SEL_X05  = 2U,      ///< Kp gain x0.5
    RDC3AL_KP_GAIN_SEL_X2   = 3U       ///< Kp gain x2
} rdc3al_kp_gain_sel_t;

/** Selects weighting of ERR deviation */
typedef enum e_rdc3al_err_deviation_weight
{
    RDC3AL_ERR_DEVIATION_WEIGHT_X1 = 0U, ///< Error deviation weight x1
    RDC3AL_ERR_DEVIATION_WEIGHT_X3 = 1U, ///< Error deviation weight x3
    RDC3AL_ERR_DEVIATION_WEIGHT_X5 = 2U, ///< Error deviation weight x5
    RDC3AL_ERR_DEVIATION_WEIGHT_X7 = 3U  ///< Error deviation weight x7
} rdc3al_err_deviation_weight_t;

/** Select the Kv gain method */
typedef enum e_rdc3al_kv_gain_method
{
    RDC3AL_KV_GAIN_METHOD_AGC_12_STEP = 0U, ///< 1 step shifted 12-level AGC
    RDC3AL_KV_GAIN_METHOD_AGC_7_STEP  = 1U, ///< 1 step shifted 7-level AGC
    RDC3AL_KV_GAIN_METHOD_AGC_2_STEP  = 2U, ///< 1 step shifted 2-level AGC
    RDC3AL_KV_GAIN_METHOD_FIXED_KV    = 3U  ///< Fixed Kv
} rdc3al_kv_gain_method_t;

/** Select the PI compensator setting method */
typedef enum e_rdc3al_pi_compensator_method
{
    RDC3AL_PI_COMPENSATOR_METHOD_MANUAL_SET_COEF = 0U, ///< Manually set the coefficients
    RDC3AL_PI_COMPENSATOR_METHOD_AUTO_SET_COEF   = 1U  ///< Auto set the coefficients through loop gain
} rdc3al_pi_compensator_method_t;

/** PI compensator setting configuration */
typedef struct st_rdc3al_pi_compensator_cfg
{
    rdc3al_pi_compensator_method_t    pi_compensator_method;    ///< PI compensator setting method
    rdc3al_kv_gain_method_t           kv_gain_method_sel;       ///< Kv gain method selection
    rdc3al_err_deviation_weight_t     err_deviation_weight;     ///< ERR deviation weighting
    rdc3al_kp_gain_sel_t              kp_gain_sel;              ///< Kp gain selection
    rdc3al_kp_gain_quad_t             kp_gain_quad;             ///< Kp Gain Quadruple
    rdc3al_ki_gain_sel_t              ki_gain_sel;              ///< Ki gain selection
    rdc3al_ctrl_var_determin_clk_t    ctrl_var_determin_clk;    ///< Control variation determination clock
    rdc3al_low_kv_gain_sel_t          low_kv_gain_sel;          ///< Low Kv gain selection
    rdc3al_high_kv_gain_sel_t         high_kv_gain_sel;         ///< High Kv gain selection
    rdc3al_pi_compensator_bandwidth_t pi_compensator_bandwidth; ///< PI compensator bandwidth
    uint32_t settling_time;                                     ///< Settling time
} rdc3al_pi_compensator_cfg_t;

/** Select the required sensor */
typedef enum e_rdc3al_sens_cfg
{
    RDC3AL_SENS_CFG_DC_RESOLVER = 0U,  ///< Use DC Resolver
    RDC3AL_SENS_CFG_VR_RESOLVER = 1U   ///< Use VR Resolver
} rdc3al_sens_cfg_t;

/** RSO and COM pins signal selection */
typedef enum e_rdc3al_exc_signal_source
{
    RDC3AL_EXC_SIGNAL_SOURCE_EXTERNAL = 0U, ///< Excitation signal input from outside
    RDC3AL_EXC_SIGNAL_SOURCE_INTERNAL = 1U  ///< Excitation voltage output
} rdc3al_exc_signal_source_t;

/** RDC3AL excitation signal source configuration */
typedef struct st_rdc3al_exc_signal_cfg
{
    rdc3al_exc_signal_source_t rso_com_pins_signal_sel; ///< RSO/COM pins signal selection

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float exc_signal_frequency;                         ///< Excitation signal frequency

    /* PRQA S 5209 -- */
    uint8_t exfs;                                       ///< EXFS bit
    uint8_t exfs2;                                      ///< EXFS2 bit
} rdc3al_exc_signal_cfg_t;

/** Extended configuration structure for RDC3AL. This structure contains RDC3AL specific configurations */
typedef struct st_rdc3al_extended_cfg
{
    rdc3al_exc_signal_cfg_t               excitation_signal_cfg;     ///< Excitation signal source configuration
    rdc3al_sens_cfg_t                     req_sens_selection;        ///< Required sensor selection
    rdc3al_pi_compensator_cfg_t           pi_compensator_cfg;        ///< PI compensator bandwidth setting
    rdc3al_max_angular_veloc_t            max_angular_veloc;         ///< Maximum angular velocity setting
    rdc3al_compare_match_int_cfg_t        compare_match_int_cfg;     ///< Compare match interrupt configuration
    rdc3al_encoder_pulse_output_cfg_t     encoder_pulse_output_cfg;  ///< Encoder Pulse Output configuration
    rdc3al_exc_component_extraction_cfg_t exc_component_extract_cfg; ///< Excitation component extraction configuration
    rdc3al_agcon_cfg_t                    agcon_cfg;                 ///< Forced gain control (AGCON) configuration
    rdc3al_monitor_func_cfg_t             monitor_func_cfg;          ///< Monitor function configuration
    rdc3al_err_detection_cfg_t            err_detect_cfg;            ///< Error detection configuration
    rdc3al_auto_ampli_adj_cfg_t           auto_ampli_adj_cfg;        ///< Automatic amplitude adjustment
    rdc3al_rom_tbl_auto_correction_t      rom_tbl_auto_correction;   ///< Automatic ROM Table Correction enable/disable
    rdc3al_pga_inversion_t                pga_inversion;             ///< PGA Inversion config
    rdc3al_sin_cos_correction_cfg_t       sin_cos_correction_cfg;    ///< Sine and Cosine Correction setting
    rdc3al_excitation_timer_cfg_t         excitation_timer_cfg;      ///< Excitation Timer config
    rdc3al_bist_cfg_t                     bist_cfg;                  ///< Built-in Self-Test config
} rdc3al_extended_cfg_t;

/** RDC3AL instance control block. DO NOT INITIALIZE.  Initialized in @ref rdc_api_t::open() */
typedef struct st_rdc3al_instance_ctrl
{
    uint32_t          open;                            ///< Whether or not channel is open
    bool              start_completed;                 ///< Whether or not module is started
    rdc3al_status_t   module_status;                   ///< The current module status
    const rdc_cfg_t * p_cfg;                           ///< Pointer to initial configurations
    R_RDC3AL1_Type  * p_reg;                           ///< Base register for this channel

    void (* p_callback)(rdc_callback_args_t * p_args); ///< Pointer to callback
    rdc_callback_args_t * p_callback_memory;           ///< Pointer to pre-allocated callback argument
    void const          * p_context;                   ///< Pointer to context to be passed into callback function
} rdc3al_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this instance. */
extern const rdc_api_t g_rdc_on_rdc3al;

/** @endcond */

fsp_err_t R_RDC3AL_Open(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg);
fsp_err_t R_RDC3AL_Start(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg);
fsp_err_t R_RDC3AL_PosSpdCalc(rdc_ctrl_t * const        p_ctrl,
                              rdc_cfg_t const * const   p_cfg,
                              rdc_result_data_t * const p_conversion_data);
fsp_err_t R_RDC3AL_ErrorGet(rdc_ctrl_t * const p_ctrl, rdc_error_status_t * const p_error_status);
fsp_err_t R_RDC3AL_InfoGet(rdc_ctrl_t * const p_ctrl, rdc_info_t * const p_info);
fsp_err_t R_RDC3AL_SelfDiagnosis(rdc_ctrl_t * const p_ctrl, rdc_short_bist_event_t bist_event);
fsp_err_t R_RDC3AL_CaptureCountRead(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_ParameterGet(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_ParameterUpdate(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_CompensationParameterUpdate(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_Stop(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_Close(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_CallbackSet(rdc_ctrl_t * const          p_ctrl,
                               void (                    * p_callback)(rdc_callback_args_t * p_args),
                               void const * const          p_context,
                               rdc_callback_args_t * const p_callback_memory);
fsp_err_t R_RDC3AL_Reset(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_SinCosCalibration(rdc_ctrl_t * const p_ctrl);
fsp_err_t R_RDC3AL_TestbusRead(rdc_ctrl_t * const p_ctrl, rdc3al_data_select_t data_select, int32_t * const p_data);

/*******************************************************************************************************************//**
 * @} (end addtogroup RDC3AL)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_RDC3AL_H */
