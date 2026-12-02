/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_EMU3S_API_H
#define R_EMU3S_API_H

/*******************************************************************************************************************//**
 * @defgroup EMU3S_API EMU3S Interface
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @brief Interface for Enhanced Motor Control Unit 3 S functions.
 *
 * @section EMU3S_API_SUMMARY Summary
 * The Enhanced Motor Control Unit 3 S (EMU3S) is a set of motor control accelerator engines.
 *
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define EMU3S_IP3_ZONE_NUM    (32U)
#define EMU3S_PHASE_NUM       (3U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** PI Gain Controller value select. */
typedef enum e_emu3s_pi_gain_select
{
    EMU3S_PI_GAIN_SOURCE_AUTO   = 0U,  ///< Use auto-calculated value from motor parameters.
    EMU3S_PI_GAIN_SOURCE_MANUAL = 1U,  ///< Use user-defined value.
} emu3s_pi_gain_select_t;

/** EMU3S state. */
typedef enum e_emu3s_state
{
    EMU3S_STATE_ACTIVE   = 0U,         ///< Module EMU3S is running. Generate an A/D startup trigger at the timing specified in EMU3nSMCTR.
    EMU3S_STATE_INACTIVE = 1U,         ///< Module EMU3S is stopping. Not generate an A/D startup trigger.
} emu3s_state_t;

/**********************************************************************************************************************/
/*****************************************************General/Common***************************************************/
/**********************************************************************************************************************/

/*****************************************************EMU3nIPTRG*******************************************************/
/** EMU3S Input IP Startup Trigger Select. */
typedef enum e_emu3s_input_ip_startup_trigger
{
    EMU3S_INPUT_IP_STARTUP_TRIGGER_SOFTWARE                 = 0U, ///< Input IP startup trigger select at software (EMU3nIPSFT.INIPSFT bit).
    EMU3S_INPUT_IP_STARTUP_TRIGGER_AD_CONVERSION_COMPLETION = 2U, ///< Input IP startup trigger select at A/D conversion completion.
} emu3s_input_ip_startup_trigger_t;

/** EMU3S PI Control IP Startup Trigger Select. */
typedef enum e_emu3s_pi_control_ip_startup_trigger
{
    EMU3S_PI_CONTROL_IP_STARTUP_TRIGGER_SOFTWARE = 0U, ///< PI Control IP startup trigger select at software (EMU3nIPSFT.PIIPSFT bit).
    EMU3S_PI_CONTROL_IP_STARTUP_TRIGGER_HARDWARE = 1U, ///< PI Control IP startup trigger select at input IP or completion of the IIR filter.
} emu3s_pi_control_ip_startup_trigger_t;

/** EMU3S PWM IP Startup Trigger Select. */
typedef enum e_emu3s_pwm_ip_startup_trigger
{
    EMU3S_PWM_IP_STARTUP_TRIGGER_SOFTWARE              = 0U, ///< PWM IP startup trigger select at software (EMU3nIPSFT.PWMIPSFT bit).
    EMU3S_PWM_IP_STARTUP_TRIGGER_PI_CONTROL_COMPLETION = 1U, ///< PWM IP startup trigger select at PI Control completion.
} emu3s_pwm_ip_startup_trigger_t;

/** EMU3S Rectangle Startup Trigger Select. */
typedef enum e_emu3s_rectangle_startup_trigger
{
    EMU3S_RECTANGLE_STARTUP_TRIGGER_SOFTWARE    = 0U, ///< Rectangle startup trigger select at software (EMU3nIPSFT.RECTIPSFT bit).
    EMU3S_RECTANGLE_STARTUP_TRIGGER_COMP0_MATCH = 1U, ///< Rectangle startup trigger select at detection of a match in angle comparison 0.
} emu3s_rectangle_startup_trigger_t;

/** EMU3S IP Startup Trigger Control. */
typedef enum e_emu3s_ip_startup_trigger_skip_en
{
    EMU3S_IP_STARTUP_TRIGGER_SKIP_DISABLE = 0U, ///< Disable Skip control (IP starts every time).
    EMU3S_IP_STARTUP_TRIGGER_SKIP_ENABLE  = 1U, ///< Enable Skip control by the EMU3nIPTRGNUM register.
} emu3s_ip_startup_trigger_skip_en_t;

/****************************************************** Error Detection and Function Safety Notification ******************************************************/
typedef enum e_emu3s_edc_control
{
    EMU3S_EDC_ENABLE  = 0U,
    EMU3S_EDC_DISABLE = 1U,
} emu3s_edc_control_t;
typedef enum e_emu3s_func_safety_notify
{
    EMU3S_ERR_NOTIFY_DISABLE = 0U,
    EMU3S_ERR_NOTIFY_ENABLE  = 1U,
} emu3s_func_safety_notify_t;

typedef enum e_emu3s_err_flag
{
    EMU3S_ERR_NOT_OCCURRED = 0U,
    EMU3S_ERR_OCCURRED     = 1U,
} emu3s_err_flag_t;

typedef struct st_emu3s_err_status
{
    emu3s_err_flag_t edc_1bit_error;
    emu3s_err_flag_t edc_2bit_error;
} emu3s_err_status_t;

/******************************************************EMU3nIPSFT******************************************************/
typedef enum e_emu3s_software_startup
{
    EMU3S_SOFTWARE_STARTUP_INPUT_IP     = 0U, ///< Start the Input IP by software
    EMU3S_SOFTWARE_STARTUP_PI_IP        = 1U, ///< Start the PI control IP by software
    EMU3S_SOFTWARE_STARTUP_PWM_IP       = 2U, ///< Start the PWM IP by software
    EMU3S_SOFTWARE_STARTUP_RECTANGLE_IP = 3U, ///< Start the Rectangle IP by software
} emu3s_software_startup_t;

/*******************************************************EMU3nPRT*******************************************************/
/** EMU3S Write Protection. */
typedef enum e_emu3s_write_protection
{
    EMU3S_WRITE_PROTECTION_SET     = 0U, ///< Sets protection of a register with write protection.
    EMU3S_WRITE_PROTECTION_RELEASE = 1U, ///< Releases protection of a register with write protection.
} emu3s_write_protection_t;

/** EMU3S Table Address Transfer. */
typedef enum e_emu3s_table_address_transfer
{
    EMU3S_TABLE_ADDRESS_TRANSFER_DISABLE = 0U, ///< Table address transfer disable.
    EMU3S_TABLE_ADDRESS_TRANSFER_ENABLE  = 1U, ///< Table address transfer enable.
} emu3s_table_address_transfer_t;

/** ADC input channel selection */
typedef enum e_emu3s_adc_input
{
    EMU3S_ADC_INPUT_CH0 = 0,           ///< ADC channel 0 for EMU3S0, ADC channel 1 for EMU3S1
    EMU3S_ADC_INPUT_CH1 = 1,           ///< ADC channel 2
} emu3s_adc_input_t;

/** RDC input channel selection */
typedef enum e_emu3s_rdc_input
{
    EMU3S_RDC_INPUT_CH0 = 0,           ///< RDC channel 0
    EMU3S_RDC_INPUT_CH1 = 1,           ///< RDC channel 1
} emu3s_rdc_input_t;

/*******************************************************EMU3nCTR*******************************************************/
/** EMU3S Operation. */
typedef enum e_emu3s_operation
{
    EMU3S_OPERATION_RESET = 0U,        ///< Resets the EMU.
    EMU3S_OPERATION_RUN   = 1U,        ///< Runs the EMU.
} emu3s_operation_t;

/**********************************************************************************************************************/
/*********************************************A/D Conversion control***************************************************/
/**********************************************************************************************************************/

/*****************************************************EMU3nADTRG*******************************************************/
/** EMU3S A/D Start Trigger Source Enable. */
typedef enum e_emu3s_ad_start_trigger_source
{
    EMU3S_AD_START_TRIGGER_SOURCE_DISABLE = 0U, ///< Disable A/D conversion start trigger source.
    EMU3S_AD_START_TRIGGER_SOURCE_ENABLE  = 1U, ///< Enable A/D conversion start trigger source.
} emu3s_ad_start_trigger_source_t;

/** EMU3S Carrier Peak Timing Select. */
typedef enum e_emu3s_carrier_peak_timing
{
    EMU3S_CARRIER_PEAK_TIMING_AT_PEAK_CARRIER_SIGNAL = 0U, ///< Carrier peak timing at peak of carrier signal.
    EMU3S_CARRIER_PEAK_TIMING_AT_OUTPUT_TSTADT0_TSG3 = 1U, ///< Carrier peak timing at output TSTADT0 pin of TSG3.
} emu3s_carrier_peak_timing_t;

/** EMU3S Carrier Trough Timing Select. */
typedef enum e_emu3s_carrier_trough_timing
{
    EMU3S_CARRIER_TROUGH_TIMING_AT_TROUGH_CARRIER_SIGNAL = 0U, ///< Carrier trough timing at trough of carrier signal.
    EMU3S_CARRIER_TROUGH_TIMING_AT_OUTPUT_TSTADT1_TSG3   = 1U, ///< Carrier trough timing at output TSTADT1 pin of TSG3.
} emu3s_carrier_trough_timing_t;

/** EMU3S A/D Conversion Start Trigger IP3 Phase Select. */
typedef enum e_emu3s_ad_conversion_start_trigger_ip3_phase
{
    EMU3S_AD_CONVERSION_START_TRIGGER_U_PHASE_DISABLE = 0U, ///< Not allow A/D conversion start trigger U phase.
    EMU3S_AD_CONVERSION_START_TRIGGER_U_PHASE_ENABLE  = 1U, ///< Allow A/D conversion start trigger U phase.
    EMU3S_AD_CONVERSION_START_TRIGGER_V_PHASE_DISABLE = 0U, ///< Not allow A/D conversion start trigger V phase.
    EMU3S_AD_CONVERSION_START_TRIGGER_V_PHASE_ENABLE  = 1U, ///< Allow A/D conversion start trigger V phase.
    EMU3S_AD_CONVERSION_START_TRIGGER_W_PHASE_DISABLE = 0U, ///< Not allow A/D conversion start trigger W phase.
    EMU3S_AD_CONVERSION_START_TRIGGER_W_PHASE_ENABLE  = 1U, ///< Allow A/D conversion start trigger W phase.
} emu3s_ad_conversion_start_trigger_ip3_phase_t;

/****************************************************EMU3nSMCTR*******************************************************/
/** EMU3S A/D Sampling Start Control. */
typedef enum e_emu3s_ad_sampling_start_ctrl
{
    EMU3S_AD_CARRIER_SAMPLING_STARTUP_DISABLE = 0U, ///< Sampling startup is not allowed.
    EMU3S_AD_CARRIER_SAMPLING_STARTUP_ENABLE  = 1U, ///< Sampling startup is allowed.
} emu3s_ad_sampling_start_ctrl_t;

/****************************************************EMU3nADTRGM*******************************************************/
/** EMU3S A/D Startup Trigger Skip Control. */
typedef enum e_emu3s_ad_startup_trigger_mask_control
{
    EMU3S_AD_STARTUP_TRIGGER_SKIP_DISABLE = 0U, ///< Don't skip. Generate A/D startup trigger.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ENABLE  = 1U, ///< Skip. Do not generate A/D startup trigger.
} emu3s_ad_startup_trigger_mask_control_t;

/** EMU3S A/D Startup Trigger Skip. */
typedef enum e_emu3s_ad_startup_trigger_skip_mask
{
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_1  = 1U, ///< 1st startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_2  = 1U, ///< 2nd startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_3  = 1U, ///< 3rd startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_4  = 1U, ///< 4th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_5  = 1U, ///< 5th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_6  = 1U, ///< 6th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_7  = 1U, ///< 7th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_8  = 1U, ///< 8th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_9  = 1U, ///< 9th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_10 = 1U, ///< 10th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_11 = 1U, ///< 11th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_12 = 1U, ///< 12th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_13 = 1U, ///< 13th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_14 = 1U, ///< 14th startup trigger skip.
    EMU3S_AD_STARTUP_TRIGGER_SKIP_ROUND_15 = 1U, ///< 15th startup trigger skip.
} emu3s_ad_startup_trigger_skip_mask_t;

/****************************************************EMU3nCTRINMD*******************************************************/
/** EMU3S Electrical Angle Data Select EMU3nCTRINMD.FREGIN */
typedef enum e_emu3s_input_ip_elec_angle_input
{
    EMU3S_ELECTRICAL_ANGLE_DATA_SOFTWARE_INPUT = 0U, ///< Select electrical angle from EMU3nTHTESFT (software input).
    EMU3S_ELECTRICAL_ANGLE_DATA_ANGLE_GEN_IP   = 1U, ///< Select electrical angle from EMU3nTHTEIBUF (angle generation input).
} emu3s_input_ip_elec_angle_input_t;

/** EMU3S Kirchhoff's current law violation detection setting EMU3nCTRINMD.KCL */
typedef enum e_emu3s_kirchhoff_select
{
    EMU3S_KIRCHHOFF_DISABLE = 0U,      ///< Disables the Kirchhoff's current law violation detection processing.
    EMU3S_KIRCHHOFF_ENABLE  = 1U,      ///< Enables the Kirchhoff's current law violation detection processing.
} emu3s_kirchhoff_select_t;

/** EMU3S Phase Measure Select EMU3nCTRINMD.CMES */
typedef enum e_emu3s_phase_measure_select
{
    EMU3S_PHASE_MEASURE_GIVEN_V_W_Phase = 0U, ///< Measures 2 given phases (V-phase, W-phase).
    EMU3S_PHASE_MEASURE_EXTENDED_PHASE  = 1U, ///< Choose to measure extended phases.
} emu3s_phase_measure_select_t;

/** EMU3S Extended Phase Measure Select EMU3nCTRINMD.CMUVW */
typedef enum e_emu3s_extended_phase_measure_select
{
    EMU3S_EXTENDED_PHASE_MEASURE_U_V_W_Phase = 0U, ///< Extended measures 3 phases (U-phase, V-phase, W-phase).
    EMU3S_EXTENDED_PHASE_MEASURE_V_W_Phase   = 1U, ///< Extended measures 2 phases (V-phase, W-phase).
    EMU3S_EXTENDED_PHASE_MEASURE_U_W_Phase   = 2U, ///< Extended measures 2 phases (U-phase, W-phase).
    EMU3S_EXTENDED_PHASE_MEASURE_U_V_Phase   = 4U, ///< Extended measures 2 phases (U-phase, V-phase).
} emu3s_extended_phase_measure_select_t;

/** EMU3S AD Conversion completion timing for input IP EMU3nCTRINMD.INSTCTR */
typedef enum e_emu3s_ad_conversion_completion_timing
{
    EMU3S_AD_CONVERSION_COMPLETION_ALL_CHANNEL  = 0U, ///< A/D conversion completion timing for all channels.
    EMU3S_AD_CONVERSION_COMPLETION_AD_CHANNEL_0 = 1U, ///< A/D conversion completion timing for AD channel 0.
    EMU3S_AD_CONVERSION_COMPLETION_AD_CHANNEL_1 = 2U, ///< A/D conversion completion timing for AD channel 1.
    EMU3S_AD_CONVERSION_COMPLETION_AD_CHANNEL_2 = 3U, ///< A/D conversion completion timing for AD channel 2.
} emu3s_ad_conversion_completion_timing_t;

/** EMU3S Input IP IIR filter select EMU3nCTRINMD.IIRDQ */
typedef enum e_emu3s_input_ip_iir_filter_select
{
    EMU3S_INPUT_IP_IIR_FILTER_APPLY_AD_VALUE         = 0U, ///< Applies the IIR filter to the AD value.
    EMU3S_INPUT_IP_IIR_FILTER_APPLY_DQ_CURRENT_VALUE = 1U, ///< Applies the IIR filter to the DQ current value.
} emu3s_input_ip_iir_filter_select_t;

/****************************************************EMU3nADCTR*******************************************************/
/** EMU3S AD Completion Resume Select EMU3nADCTR.ADRM */
typedef enum e_emu3s_ad_completion_resume_select
{
    EMU3S_AD_COMPLETION_RESUME_AD_CONVERTER_COMPLETED_SIGNAL = 0U, ///< Resumes A/D conversion when the A/D converter completed signal is set.
    EMU3S_AD_COMPLETION_RESUME_TSG3_INT = 1U,                      ///< Resumes A/D conversion when the TSG3 interrupt is set.
} emu3s_ad_completion_resume_select_t;

/** EMU3S INTTSG3nI3 Select EMU3nADCTR.IE3 */
typedef enum e_emu3s_inttsg3ni3_select
{
    EMU3S_INTTSG3nI3_DISABLE = 0U,     ///< Disables the INTTSG3nI3 interrupt.
    EMU3S_INTTSG3nI3_ENABLE  = 1U,     ///< Enables the INTTSG3nI3 interrupt.
} emu3s_inttsg3ni3_select_t;

/** EMU3S INTTSG3nI3 Select EMU3nADCTR.IE4 */
typedef enum e_emu3s_inttsg3ni4_select
{
    EMU3S_INTTSG3nI4_DISABLE = 0U,     ///< Disables the INTTSG3nI4 interrupt.
    EMU3S_INTTSG3nI4_ENABLE  = 1U,     ///< Enables the INTTSG3nI4 interrupt.
} emu3s_inttsg3ni4_select_t;

/****************************************************EMU3nADEDM*******************************************************/
/** EMU3S A/D Completion Trigger Control. */
typedef enum e_emu3s_ad_completion_trigger_control
{
    EMU3S_AD_COMPLETION_TRIGGER_CONTROL_DISABLE = 0U, ///< No completion trigger control.
    EMU3S_AD_COMPLETION_TRIGGER_CONTROL_ENABLE  = 1U, ///< Completion trigger control.
} emu3s_ad_completion_trigger_control_t;

/** EMU3S A/D Completion Trigger Skip. */
typedef enum emu3s_ad_completion_trigger_skip_mask
{
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_1  = 1U, ///< 1st completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_2  = 1U, ///< 2nd completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_3  = 1U, ///< 3rd completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_4  = 1U, ///< 4th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_5  = 1U, ///< 5th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_6  = 1U, ///< 6th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_7  = 1U, ///< 7th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_8  = 1U, ///< 8th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_9  = 1U, ///< 9th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_10 = 1U, ///< 10th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_11 = 1U, ///< 11th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_12 = 1U, ///< 12th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_13 = 1U, ///< 13th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_14 = 1U, ///< 14th completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ROUND_15 = 1U, ///< 15th completion trigger skip.
} emu3s_ad_completion_trigger_skip_mask_t;

/****************************************************EMU3nTRGGCM*******************************************************/
/** EMU3S ADTRG0 Trigger source select. */
typedef enum e_emu3s_adtrg0_trigger_source_use
{
    EMU3S_ADTRG0_TRIGGER_SOURCE_USE_AD_COMPLETION_TRIGGER = 0U,                            ///< ADTRG0 which is generated through the A/D conversion completion trigger division circuit.
    EMU3S_ADTRG0_TRIGGER_SOURCE_USE_BOTH_ADTRG0_ADTRG1_THROUGH_AD_COMPLETION_TRIGGER = 1U, ///< Both ADTRG0 and ADTRG1 triggers which are generated through the A/D conversion completion trigger division circuit.
} emu3s_adtrg0_trigger_source_use_t;

/** EMU3S A/D Completion Trigger output. */
typedef enum e_emu3s_ad_completion_trigger_output
{
    EMU3S_AD_COMPLETION_TRIGGER_OUTPUT_ADTRG0_AFTER_SKIPPING = 0U,                           ///< No A/D completion trigger output.
    EMU3S_AD_COMPLETION_TRIGGER_OUTPUT_ADTRG1_AFTER_SKIPPING = 1U,                           ///< A/D completion trigger output.
    EMU3S_AD_COMPLETION_TRIGGER_OUTPUT_ADTRG0_AND_ADTRG1_THROUGH_AD_COMPLETION_TRIGGER = 2U, ///< A/D completion trigger output for both ADTRG0 and ADTRG1.
    EMU3S_AD_COMPLETION_TRIGGER_OUTPUT_AD_COMPLETION_TRIGGER_AFTER_MASKING             = 3U, ///< A/D completion trigger output after masking specified by the EMU3nADEDM register.
} emu3s_ad_completion_trigger_output_t;

/****************************************************EMU3nADTRGCTR*******************************************************/
/** EMU3S A/D Completion Trigger skip control. */
typedef enum e_emu3s_ad_completion_trigger_skip
{
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_DISABLE = 0U, ///< Disable A/D completion trigger skip.
    EMU3S_AD_COMPLETION_TRIGGER_SKIP_ENABLE  = 1U, ///< Enable A/D completion trigger skip.
} emu3s_ad_completion_trigger_skip_t;

/**********************************************************************************************************************/
/************************************************Angle Generation IP***************************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nANGCTR*******************************************************/
/** EMU3S Angle Information select. */
typedef enum e_emu3s_angle_info_select
{
    EMU3S_ANGLE_INFO_SELECT_RESOLVER       = 0U, ///< Select angle from resolver.
    EMU3S_ANGLE_INFO_SELECT_SOFTWARE_INPUT = 1U, ///< Select angle from software (EMU3nRESTHSFT register).
    EMU3S_ANGLE_INFO_SELECT_ABZ_COUNTER    = 2U, ///< Select angle from ABZ counter.
} emu3s_angle_info_select_t;

/** EMU3S Angle Information. */
typedef struct st_emu3s_angle_gen_data_get
{
    uint16_t input_angle_cnt_raw;      ///< Input raw angle to Angle Generation IP [raw count 0..4095].
    uint16_t mech_angle_cnt;           ///< Mechanical angle with offset in count of Angle Generation IP [raw count 0..4095].

    float mech_angle_rad;              ///< Mechanical angle in rad of Angle Generation IP [rad].

    float elec_angle_rad;              ///< Electrical angle in rad of Angle Generation IP [rad].
} emu3s_angle_gen_data_get_t;

/**********************************************************************************************************************/
/********************************************************Input IP******************************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nADENDCTR*****************************************************/
/** EMU3S Input IP Startup Trigger select. */
typedef enum e_emu3s_input_ip_startup_trigger_timing
{
    EMU3S_INPUT_IP_STARTUP_TRIGGER_AT_AD_CONVERSION_COMPLETION = 0U, ///< Startup trigger select at A/D conversion completion.
    EMU3S_INPUT_IP_STARTUP_TRIGGER_AT_IIR_CH0_COMPLETION       = 1U, ///< Startup trigger select at IIR CH0 completion.
    EMU3S_INPUT_IP_STARTUP_TRIGGER_AT_IIR_CH1_COMPLETION       = 2U, ///< Startup trigger select at IIR CH1 completion.
    EMU3S_INPUT_IP_STARTUP_TRIGGER_AT_IIR_CH2_COMPLETION       = 3U, ///< Startup trigger select at IIR CH2 completion.
} emu3s_input_ip_startup_trigger_timing_t;

/****************************************************EMU3nADBUFSEL*****************************************************/
/** EMU3S AD data 0 input select. */
typedef enum e_emu3s_ad_data0_input
{
    EMU3S_AD_DATA_0_INPUT_SELECT_AD0_DATA     = 0U, ///< Select AD0_DATA as the data input.
    EMU3S_AD_DATA_0_INPUT_SELECT_IIR_CH0_DATA = 1U, ///< Select IIR CH0 as the data input.
} emu3s_ad_data0_input_t;

/** EMU3S AD data 1 input select. */
typedef enum e_emu3s_ad_data1_input
{
    EMU3S_AD_DATA_1_INPUT_SELECT_AD1_DATA     = 0U, ///< Select AD1_DATA as the data input.
    EMU3S_AD_DATA_1_INPUT_SELECT_IIR_CH1_DATA = 2U, ///< Select IIR CH1 as the data input.
} emu3s_ad_data1_input_t;

/** EMU3S AD data 2 input select. */
typedef enum e_emu3s_ad_data2_input
{
    EMU3S_AD_DATA_2_INPUT_SELECT_AD2_DATA     = 0U, ///< Select AD2_DATA as the data input.
    EMU3S_AD_DATA_2_INPUT_SELECT_IIR_CH2_DATA = 3U, ///< Select IIR CH2 as the data input.
} emu3s_ad_data2_input_t;

/**********************************************************************************************************************/
/*****************************************************PI Control IP****************************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nPICTR*****************************************************/
/** EMU3S d/q axis integral value select. */
typedef enum e_emu3s_integral_value
{
    EMU3S_INTEGRAL_VALUE_FROM_SOFTWARE_INPUT = 0U, ///< Select software input value as the d/q axis integral value.
    EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP  = 1U, ///< Select value produced in the PI control IP as the d/q axis integral value.
} emu3s_integral_value_t;

/** EMU3S d/q axis input current value select. */
typedef enum e_emu3s_input_current_value
{
    EMU3S_INPUT_CURRENT_VALUE_FROM_INPUT_IP   = 0U, ///< Input current value is selected from the input IP.
    EMU3S_INPUT_CURRENT_VALUE_FROM_IIR_FILTER = 1U, ///< Input current value is selected from the IIR filter.
} emu3s_input_current_value_t;

/** EMU3S PI control IP internal buffer enable. */
typedef enum e_emu3s_pi_control_ip_buffer_select
{
    EMU3S_PI_CONTROL_IP_BUFFER_ENABLE  = 0U, ///< Enable internal buffer.
    EMU3S_PI_CONTROL_IP_BUFFER_DISABLE = 1U, ///< Disable internal buffer.
} emu3s_pi_control_ip_buffer_en_t;

/**********************************************************************************************************************/
/********************************************************PWM IP********************************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nPWMCTR*****************************************************/
/** EMU3S comparision value select. */
typedef enum e_emu3s_comparision_value_select
{
    EMU3S_COMPARISION_VALUE_BY_SOFTWARE_INPUT = 0U, ///< Uses the values of the EMU3nPWMU, EMU3nPWMV, and EMU3nPWMW registers.
    EMU3S_COMPARISION_VALUE_BY_PWM_IP         = 1U, ///< Uses the values of the EMU3nPWMUIP, EMU3nPWMVIP, and EMU3nPWMWIP registers that are calculated by the PWM IP.
} emu3s_pwm_compare_value_select_t;

/** EMU3S PWM modulation mode select. */
typedef enum e_emu3s_pwm_modulation_mode_select
{
    EMU3S_PWM_MODULATION_THROUGH_MODE                         = 0U, ///< Applies the through mode.
    EMU3S_PWM_MODULATION_MIDDLE_POINT_METHOD                  = 1U, ///< Applies the middle point method.
    EMU3S_PWM_MODULATION_PWM_2_PHASE_MODULATION               = 2U, ///< Applies the 2-phase modulation.
    EMU3S_PWM_MODULATION_DISCONTINUOUS_PWM_MODULATION_SCHEME0 = 3U, ///< Applies the discontinuous PWM modulation scheme 0 (DPWM0).
    EMU3S_PWM_MODULATION_DISCONTINUOUS_PWM_MODULATION_SCHEME1 = 4U, ///< Applies the discontinuous PWM modulation scheme 1 (DPWM1).
    EMU3S_PWM_MODULATION_DISCONTINUOUS_PWM_MODULATION_SCHEME2 = 5U, ///< Applies the discontinuous PWM modulation scheme 2 (DPWM2).
    EMU3S_PWM_MODULATION_DISCONTINUOUS_PWM_MODULATION_SCHEME3 = 6U, ///< Applies the discontinuous PWM modulation scheme 3 (DPWM3).
    EMU3S_PWM_MODULATION_THIRD_HARMONIC_WAVE_CONVOLUTION      = 7U, ///< Applies the third harmonic wave convolution.
} emu3s_pwm_modulation_mode_select_t;

/** EMU3S Electrical angle for PWM IP select. */
typedef enum e_emu3s_pwm_ip_elec_angle_select
{
    EMU3S_PWM_IP_ELEC_ANGLE_FROM_SOFTWARE_INPUT      = 0U, ///< Selects the electrical angle from the software input.
    EMU3S_PWM_IP_ELEC_ANGLE_FROM_INPUT_IP            = 1U, ///< Selects the electrical angle from the input IP.
    EMU3S_PWM_IP_ELEC_ANGLE_FROM_ANGLE_GENERATION_IP = 2U, ///< Selects the electrical angle from the angle generation IP.
} emu3s_pwm_ip_elec_angle_select_t;

/** EMU3S PWM compare value shift select. */
typedef enum e_emu3s_pwm_compare_value_shift_select
{
    EMU3S_PWM_COMPARE_VALUE_SHIFT_NO_SHIFT         = 0U, ///< Outputs the carrier cycle value and the PWM compare value to the TSG3 without shifts.
    EMU3S_PWM_COMPARE_VALUE_SHIFT_SHIFT_LEFT_1_BIT = 1U, ///< Outputs the carrier cycle value and the PWM compare value that shifted 1 bit to the left (doubling).
} emu3s_pwm_compare_value_shift_select_t;

/** EMU3S PWM arithmetic ref value select. */
typedef enum e_emu3s_pwm_ref_select
{
    EMU3S_PWM_ON_CARRIER_CYCLE              = 0U, ///< Selects the PWM arithmetic reference value from the carrier cycle register.
    EMU3S_PWM_ON_CARRIER_CYCLE_AND_DEADTIME = 1U, ///< Selects the PWM arithmetic reference value from the carrier cycle register and deadtime register.
} emu3s_pwm_ref_select_t;

/** EMU3S dq-axis voltage input select. */
typedef enum e_emu3s_dq_axis_voltage_input_select
{
    EMU3S_DQ_AXIS_VOLTAGE_INPUT_FROM_DQ_VOLTAGE                = 0U, ///< Selects the dq-axis voltage input from the dq voltage for PWM IP.
    EMU3S_DQ_AXIS_VOLTAGE_INPUT_FROM_DQ_VOLTAGE_AND_PHASE_DIFF = 1U, ///< Selects the dq-axis voltage input from the dq voltage and phase difference for PWM IP.
} emu3s_dq_axis_voltage_input_select_t;

/** EMU3S angle velocity select. */
typedef enum e_emu3s_pwm_ip_angle_velocity_input
{
    EMU3S_ANGLE_VELOCITY_FROM_SOFTWARE_INPUT = 0U, ///< Selects the angle velocity from the software input.
    EMU3S_ANGLE_VELOCITY_FROM_RDC            = 1U, ///< Selects the angle velocity from the RDC.
} emu3s_pwm_ip_angle_velocity_input_t;

/** EMU3S decoupling voltage dq-axis current select. */
typedef enum e_emu3s_decoupling_voltage_dq_axis_current_input
{
    EMU3S_DECOUPLING_VOLTAGE_DQ_AXIS_CURRENT_FROM_SOFTWARE_INPUT = 0U, ///< Selects current from the software input for the decoupling voltage dq-axis.
    EMU3S_DECOUPLING_VOLTAGE_DQ_AXIS_CURRENT_FROM_INPUT_IP       = 1U, ///< Selects current from the input IP for the decoupling voltage dq-axis.
    EMU3S_DECOUPLING_VOLTAGE_DQ_AXIS_CURRENT_FROM_REF_CURRENT    = 2U, ///< Selects current from the reference current for the decoupling voltage dq-axis.
} emu3s_decoupling_voltage_dq_axis_current_input_t;

/** EMU3S decoupling control select. */
typedef enum e_emu3s_decoupling_control_select
{
    EMU3S_DECOUPLING_CONTROL_DISABLE = 0U, ///< Disables the decoupling control.
    EMU3S_DECOUPLING_CONTROL_ENABLE  = 1U, ///< Enables the decoupling control.
} emu3s_decoupling_control_select_t;

/** EMU3S directive value operation select. */
typedef enum e_emu3s_directive_value_operation_select
{
    EMU3S_HALF_DUTY_PLUS_VOL_DIRECTIVE_VAL  = 0U, ///< PWM 50% duty + voltage directive value.
    EMU3S_HALF_DUTY_MINUS_VOL_DIRECTIVE_VAL = 1U, ///< PWM 50% duty - voltage directive value.
    EMU3S_VOL_DIRECTIVE_VAL                 = 2U, ///< Voltage directive value.
} emu3s_pwm_directive_val_select_t;

/** EMU3S deadtime compensation set. */
typedef enum e_emu3s_deadtime_compensation
{
    EMU3S_DEADTIME_COMPENSATION_DISABLE = 0U, ///< Disables the deadtime compensation.
    EMU3S_DEADTIME_COMPENSATION_ENABLE  = 1U, ///< Enables the deadtime compensation.
} emu3s_pwm_deadtime_compensation_t;

/** EMU3S PWM IP internal buffer enable. */
typedef enum e_emu3s_pwm_ip_internal_buffer_enable
{
    EMU3S_PWM_IP_INTERNAL_BUFFER_ENABLE  = 0U, ///< Enable internal buffer.
    EMU3S_PWM_IP_INTERNAL_BUFFER_DISABLE = 1U, ///< Disable internal buffer.
} emu3s_pwm_ip_internal_buffer_en_t;

/****************************************************EMU3nREFCTR*****************************************************/
/** EMU3S PWM IP value reflection. */
typedef enum e_emu3s_pwm_ip_value_reflection
{
    EMU3S_PWM_IP_VALUE_REFLECTION_DISABLE = 0U, ///< Disable PWM IP value reflection.
    EMU3S_PWM_IP_VALUE_REFLECTION_ENABLE  = 1U, ///< Enable PWM IP value reflection.
} emu3s_pwm_ip_value_reflection_t;

/**********************************************************************************************************************/
/***************************************************ABZ Encoder counter************************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nABZSEL*****************************************************/
/** EMU3S ABZ signal select. */
typedef enum e_emu3s_abz_signal_select
{
    EMU3S_ABZ_SIGNAL_FROM_EXTERNAL_PORT = 0U, ///< Selects ABZ signal from external port.
    EMU3S_ABZ_SIGNAL_FROM_RDC           = 1U, ///< Selects ABZ signal from RDC.
} emu3s_abz_signal_select_t;

/**********************************************************************************************************************/
/*********************************************Resolver Angle Measure Timer*********************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nPMT2CTR******************************************************/
/** EMU3S Resolver Angle Measure Timer Counting Control. */
typedef enum e_emu3s_resolver_measure_timer_counting_control
{
    EMU3S_RESOLVER_ANGLE_MEASURE_TIMER_COUNTING_STOP  = 0U, ///< Stops counting by the counter.
    EMU3S_RESOLVER_ANGLE_MEASURE_TIMER_COUNTING_START = 1U, ///< Starts counting by the counter.
} emu3s_resolver_measure_timer_counting_control_t;

/****************************************************EMU3nPMT2INVL*****************************************************/
/** EMU3S Resolver Angle Measure Timer Interval Setting. */
typedef enum e_emu3s_resolver_timer_interval_cfg
{
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_1H   = 0x00, ///< Captures every time the resolver angle passes the value which can be divided by 1H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_2H   = 0x01, ///< Captures every time the resolver angle passes the value which can be divided by 2H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_4H   = 0x02, ///< Captures every time the resolver angle passes the value which can be divided by 4H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_8H   = 0x03, ///< Captures every time the resolver angle passes the value which can be divided by 8H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_10H  = 0x04, ///< Captures every time the resolver angle passes the value which can be divided by 10H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_20H  = 0x05, ///< Captures every time the resolver angle passes the value which can be divided by 20H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_40H  = 0x06, ///< Captures every time the resolver angle passes the value which can be divided by 40H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_80H  = 0x07, ///< Captures every time the resolver angle passes the value which can be divided by 80H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_100H = 0x08, ///< Captures every time the resolver angle passes the value which can be divided by 100H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_200H = 0x09, ///< Captures every time the resolver angle passes the value which can be divided by 200H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_400H = 0x0A, ///< Captures every time the resolver angle passes the value which can be divided by 400H.
    EMU3S_CAPTURE_ANGLE_DIVISIBLE_BY_800H = 0x0B, ///< Captures every time the resolver angle passes the value which can be divided by 800H.

    EMU3S_CAPTURE_ANGLE_PASS_0H  = 0x10,          ///< Captures every time the resolver angle passes 0H.
    EMU3S_CAPTURE_RISING_Z_PHASE = 0x1F,          ///< Captures every rising on Z-phase signal.
} emu3s_resolver_timer_interval_cfg_t;

/** EMU3S Resolver Angle Measurement Timer Status. */
typedef struct st_emu3s_rslv_status
{
    emu3s_resolver_measure_timer_counting_control_t counter_status; ///< Resolver Angle Measurement Timer counter status
    uint32_t captured_counter_value;                                ///< Resolver Angle Measurement Timer captured value
} emu3s_rslv_status_t;

/**********************************************************************************************************************/
/********************************************************IIR Filter****************************************************/
/**********************************************************************************************************************/

/****************************************************EMU3nIIRCTRk*****************************************************/

/**
 * Apply IIR filter to the input value for use in A/D conversion.
 * EMU3S IIR filter data select.
 */
typedef enum e_emu3s_iir_filter_ad_data_select
{
    EMU3S_IIR_FILTER_DATA_AD_SW_INPUT_CHk              = 0U,  ///< Software-input data of IIR filter channel k.
    EMU3S_IIR_FILTER_DATA_AD_FROM_SOFTWARE_INPUT_DATA0 = 2U,  ///< Software-input 0 data.
    EMU3S_IIR_FILTER_DATA_AD_FROM_AD_DATA_CH0          = 4U,  ///< A/D data channel 0.
    EMU3S_IIR_FILTER_DATA_AD_FROM_AD_DATA_CH1          = 5U,  ///< A/D data channel 1.
    EMU3S_IIR_FILTER_DATA_AD_FROM_AD_DATA_CH2          = 6U,  ///< A/D data channel 2.
    EMU3S_IIR_FILTER_DATA_AD_ARITH_RESULT_CH0          = 8U,  ///< Arithmetic operation result data of IIR filter channel 0.
    EMU3S_IIR_FILTER_DATA_AD_ARITH_RESULT_CH1          = 9U,  ///< Arithmetic operation result data of IIR filter channel 1.
    EMU3S_IIR_FILTER_DATA_AD_ARITH_RESULT_CH2          = 10U, ///< Arithmetic operation result data of IIR filter channel 2.
} emu3s_iir_filter_ad_data_select_t;

/** EMU3S IIR filter startup trigger select. */
typedef enum e_emu3s_iir_filter_ad_startup_trigger_select
{
    EMU3S_IIR_FILTER_AD_STARTUP_SOFTWARE_OF_IIR_FILTER = 0U,  ///< Software startup of IIR filter (channel k).
    EMU3S_IIR_FILTER_AD_STARTUP_INPUT_IP_COMPLETION    = 4U,  ///< Startup on completion of an INPUT IP (from A/D conversion).
    EMU3S_IIR_FILTER_AD_STARTUP_IIR_CH0_COMPLETION     = 8U,  ///< Startup on completion of IIR filter channel 0.
    EMU3S_IIR_FILTER_AD_STARTUP_IIR_CH1_COMPLETION     = 9U,  ///< Startup on completion of IIR filter channel 1.
    EMU3S_IIR_FILTER_AD_STARTUP_IIR_CH2_COMPLETION     = 10U, ///< Startup on completion of IIR filter channel 2.
} emu3s_iir_filter_ad_startup_trigger_select_t;

/**
 * Apply IIR filter to d-axis and q-axis current values.
 * EMU3S IIR filter data select k = 0.
 */
typedef enum e_emu3s_iir_filter_ch0_currents_data_select
{
    EMU3S_IIR_FILTER_CURRENTS_DATA_SW_INPUT_CH0              = 0U, ///< Software-input data of IIR filter channel 0.
    EMU3S_IIR_FILTER_CURRENTS_DATA_FROM_SOFTWARE_INPUT_DATA0 = 2U, ///< Software-input 0 data.
    EMU3S_IIR_FILTER_CURRENTS_DATA_FROM_D_AXIS_CURRENT       = 4U, ///< d-axis current data.
} emu3s_iir_filter_ch0_currents_data_select_t;

/** EMU3S IIR filter startup trigger select k = 0. */
typedef enum e_emu3s_iir_filter_ch0_currents_startup_trigger_select
{
    EMU3S_IIR_FILTER_CH0_STARTUP_SOFTWARE_OF_IIR_FILTER = 0U, ///< Software startup of IIR filter (channel 0).
    EMU3S_IIR_FILTER_CH0_STARTUP_INPUT_IP_COMPLETION    = 4U, ///< Startup on completion of an INPUT IP (from A/D conversion).
} emu3s_iir_filter_ch0_currents_startup_trigger_select_t;

/** EMU3S IIR filter data select k = 1. */
typedef enum e_emu3s_iir_filter_ch1_currents_data_select
{
    EMU3S_IIR_FILTER_CURRENTS_DATA_SW_INPUT_CH1              = 0U, ///< Software-input data of IIR filter (channel 1).
    EMU3S_IIR_FILTER_CURRENTS_DATA_FROM_SOFTWARE_INPUT_DATA1 = 2U, ///< Software-input 0 data.
    EMU3S_IIR_FILTER_CURRENTS_DATA_FROM_Q_AXIS_CURRENT       = 4U, ///< q-axis current data.
} emu3s_iir_filter_ch1_currents_data_select_t;

/** EMU3S IIR filter startup trigger select k = 1. */
typedef enum e_emu3s_iir_filter_ch1_currents_startup_trigger_select
{
    EMU3S_IIR_FILTER_CH1_STARTUP_SOFTWARE_OF_IIR_FILTER = 0U, ///< Software startup of IIR filter (channel 1).
    EMU3S_IIR_FILTER_CH1_STARTUP_IIR_CH0_COMPLETED      = 4U, ///< Startup on completion of IIR filter channel 0.
} emu3s_iir_filter_ch1_currents_startup_trigger_select_t;

/****************************************************EMU3nIIRINIT*****************************************************/
/** EMU3S IIR filter channel 0 initialization. */
typedef enum e_emu3s_iir_filter_ch0_initialization
{
    EMU3S_IIR_FILTER_CH0_DELAY1_AND_DELAY2_DATA_NOT_INITIALIZED = 0U, ///< Initializes IIR filter channel 0 from software input.
    EMU3S_IIR_FILTER_CH0_DELAY1_AND_DELAY2_DATA_INITIALIZED     = 1U, ///< Initializes IIR filter channel 0 from A/D data channel 0.
} emu3s_iir_filter_ch0_initialization_t;

/** EMU3S IIR filter channel 1 initialization. */
typedef enum e_emu3s_iir_filter_ch1_initialization
{
    EMU3S_IIR_FILTER_CH1_DELAY1_AND_DELAY2_DATA_NOT_INITIALIZED = 0U, ///< Initializes IIR filter channel 1 from software input.
    EMU3S_IIR_FILTER_CH1_DELAY1_AND_DELAY2_DATA_INITIALIZED     = 1U, ///< Initializes IIR filter channel 1 from A/D data channel 1.
} emu3s_iir_filter_ch1_initialization_t;

/** EMU3S IIR filter channel 2 initialization. */
typedef enum e_emu3s_iir_filter_ch2_initialization
{
    EMU3S_IIR_FILTER_CH2_DELAY1_AND_DELAY2_DATA_NOT_INITIALIZED = 0U, ///< Initializes IIR filter channel 2 from software input.
    EMU3S_IIR_FILTER_CH2_DELAY1_AND_DELAY2_DATA_INITIALIZED     = 1U, ///< Initializes IIR filter channel 2 from A/D data channel 2.
} emu3s_iir_filter_ch2_initialization_t;

/** EMU3S IIR Filter output data. */
typedef struct st_emu3s_iir_data_get
{
    float f_data_ch0;                  ///< Filtered value from IIR Filter channel 0

    float f_data_ch1;                  ///< Filtered value from IIR Filter channel 1

    float f_data_ch2;                  ///< Filtered value from IIR Filter channel 2
} emu3s_iir_data_get_t;

/** EMU3S IIR Filter startup option */
typedef enum e_emu3s_iir_filter_software_startup_option
{
    EMU3S_IIR_FILTER_DISABLE_SOFTWARE_STARTUP = 0U, ///< Disable software startup
    EMU3S_IIR_FILTER_ENABLE_SOFTWARE_STARTUP,       ///< Enable software startup
} emu3s_iir_filter_software_startup_option_t;

/** EMU3S IIR Filter channel option */
typedef enum e_emu3s_iir_filter_channel
{
    EMU3S_IIR_FILTER_CHANNEL_0 = 0U,   ///< IIR Filter channel 0
    EMU3S_IIR_FILTER_CHANNEL_1,        ///< IIR Filter channel 1
    EMU3S_IIR_FILTER_CHANNEL_2,        ///< IIR Filter channel 2
} emu3s_iir_filter_channel_t;

/** EMU3S IIR Filter coefficient reload option */
typedef enum e_emu3s_iir_filter_reload_option
{
    EMU3S_IIR_FILTER_NO_RELOAD_COEFFICIENT = 0U, ///< No reload coefficient.
    EMU3S_IIR_FILTER_RELOAD_COEFFICIENT,         ///< Reload coefficient.
} emu3s_iir_filter_reload_option_t;

/** EMU3S IIR Filter configuration data structure. */
typedef struct st_emu3s_iir_params
{
    uint32_t iir_input_coefficient;               ///< IIR filter input coefficient.
    uint16_t iir_input_feedforward_coefficient_0; ///< IIR filter feedforward coefficient for current input value.
    uint16_t iir_input_feedforward_coefficient_1; ///< IIR filter feedforward coefficient for previous input value (z^-1).
    uint16_t iir_input_feedforward_coefficient_2; ///< IIR filter feedforward coefficient for previous input value (z^-2).
    uint16_t iir_input_feedback_coefficient_0;    ///< IIR filter feedback coefficient for previous input value (z^-1).
    uint16_t iir_input_feedback_coefficient_1;    ///< IIR filter feedback coefficient for previous input value (z^-2).
    uint32_t iir_output_coefficient;              ///< IIR filter output coefficient.
} emu3s_iir_params_t;

/**********************************************************************************************************************/
/*********************************************Interrupts/Error Detection***********************************************/
/**********************************************************************************************************************/
typedef union
{
    uint16_t all;                                   ///< Full 16-bit register
    struct
    {
        unsigned int arithmetic_overflow       : 1; ///< Bit 0
        unsigned int division_by_zero          : 1; ///< Bit 1
        unsigned int                           : 2; ///< Bits 2-3
        unsigned int resolver_timer_overflow   : 1; ///< Bit 4
        unsigned int kirchhoff_violation       : 1; ///< Bit 5
        unsigned int ad_overlap_request        : 1; ///< Bit 6
        unsigned int ad_sampling_overlap       : 1; ///< Bit 7
        unsigned int                           : 4; ///< Bits 8-11
        unsigned int independent_rectangle_ip3 : 1; ///< Bit 12
        unsigned int                           : 3; ///< Bits 13-15
    } bits;
} emu3s_err_t;

typedef enum e_emu3s_overflow_err
{
    ERR_OVERFLOW_NOT_DECTECTED = 0x00, ///< Not detected
    ERR_OVERFLOW_INPUT_1       = 0x11, ///< Electrical angle source select
    ERR_OVERFLOW_INPUT_2       = 0x12, ///< Motor current value calculation
    ERR_OVERFLOW_INPUT_3       = 0x13, ///< dq axis current conversion
    ERR_OVERFLOW_PI_1          = 0x21, ///< pi control
    ERR_OVERFLOW_PWM_1         = 0x31, ///< dq-axis voltage correction (non-interference control)
    ERR_OVERFLOW_PWM_2         = 0x32, ///< Electrical angle offset processing
    ERR_OVERFLOW_PWM_3         = 0x33, ///< 2-phase-to-3-phase conversion
    ERR_OVERFLOW_PWM_4         = 0x34, ///< PWM modulation
    ERR_OVERFLOW_PWM_5         = 0x35, ///< Duty cycle calculation
    ERR_OVERFLOW_PWM_6         = 0x36, ///< Offset addition
    ERR_OVERFLOW_PWM_7         = 0x37, ///< limit processing
    ERR_OVERFLOW_PWM_8         = 0x38, ///< PWM value calculation
    ERR_OVERFLOW_PWM_9         = 0x39, ///< Dead time compensation
    ERR_OVERFLOW_PWM_10        = 0x3A, ///< PWM value limit processing
    ERR_OVERFLOW_IIR_0         = 0x40, ///< IIR filter channel 0
    ERR_OVERFLOW_IIR_1         = 0x41, ///< IIR filter channel 1
    ERR_OVERFLOW_IIR_2         = 0x42, ///< IIR filter channel 2
} emu3s_overflow_err_t;

typedef enum e_emu3s_zero_div_err
{
    ERR_ZERO_DIV_NOT_DECTECTED = 0x00, ///< Not detected
    ERR_ZERO_DIV_INPUT_1       = 0x11, ///< Electrical angle source select
    ERR_ZERO_DIV_INPUT_2       = 0x12, ///< Motor current value calculation
    ERR_ZERO_DIV_INPUT_3       = 0x13, ///< dq axis current conversion
    ERR_ZERO_DIV_PI_1          = 0x21, ///< pi control
    ERR_ZERO_DIV_PWM_1         = 0x31, ///< dq-axis voltage correction (non-interference control)
    ERR_ZERO_DIV_PWM_2         = 0x32, ///< Electrical angle offset processing
    ERR_ZERO_DIV_PWM_3         = 0x33, ///< 2-phase-to-3-phase conversion
    ERR_ZERO_DIV_PWM_4         = 0x34, ///< PWM modulation
    ERR_ZERO_DIV_PWM_5         = 0x35, ///< Duty cycle calculation
    ERR_ZERO_DIV_PWM_6         = 0x36, ///< Offset addition
    ERR_ZERO_DIV_PWM_7         = 0x37, ///< limit processing
    ERR_ZERO_DIV_PWM_8         = 0x38, ///< PWM value calculation
    ERR_ZERO_DIV_PWM_9         = 0x39, ///< Dead time compensation
    ERR_ZERO_DIV_PWM_10        = 0x3A, ///< PWM value limit processing
    ERR_ZERO_DIV_IIR_0         = 0x40, ///< IIR filter channel 0
    ERR_ZERO_DIV_IIR_1         = 0x41, ///< IIR filter channel 1
    ERR_ZERO_DIV_IIR_2         = 0x42, ///< IIR filter channel 2
} emu3s_zero_div_err_t;

/** IP3 zone. */
typedef enum e_emu3s_ip3_src
{
    EMU3S_IP3_ZONE_0  = 0,
    EMU3S_IP3_ZONE_1  = 1,
    EMU3S_IP3_ZONE_2  = 2,
    EMU3S_IP3_ZONE_3  = 3,
    EMU3S_IP3_ZONE_4  = 4,
    EMU3S_IP3_ZONE_5  = 5,
    EMU3S_IP3_ZONE_6  = 6,
    EMU3S_IP3_ZONE_7  = 7,
    EMU3S_IP3_ZONE_8  = 8,
    EMU3S_IP3_ZONE_9  = 9,
    EMU3S_IP3_ZONE_10 = 10,
    EMU3S_IP3_ZONE_11 = 11,
    EMU3S_IP3_ZONE_12 = 12,
    EMU3S_IP3_ZONE_13 = 13,
    EMU3S_IP3_ZONE_14 = 14,
    EMU3S_IP3_ZONE_15 = 15,
    EMU3S_IP3_ZONE_16 = 16,
    EMU3S_IP3_ZONE_17 = 17,
    EMU3S_IP3_ZONE_18 = 18,
    EMU3S_IP3_ZONE_19 = 19,
    EMU3S_IP3_ZONE_20 = 20,
    EMU3S_IP3_ZONE_21 = 21,
    EMU3S_IP3_ZONE_22 = 22,
    EMU3S_IP3_ZONE_23 = 23,
    EMU3S_IP3_ZONE_24 = 24,
    EMU3S_IP3_ZONE_25 = 25,
    EMU3S_IP3_ZONE_26 = 26,
    EMU3S_IP3_ZONE_27 = 27,
    EMU3S_IP3_ZONE_28 = 28,
    EMU3S_IP3_ZONE_29 = 29,
    EMU3S_IP3_ZONE_30 = 30,
    EMU3S_IP3_ZONE_31 = 31,

    EMU3S_IP3_ZONE_32 = 32,
    EMU3S_IP3_ZONE_33 = 33,
    EMU3S_IP3_ZONE_34 = 34,
    EMU3S_IP3_ZONE_35 = 35,
    EMU3S_IP3_ZONE_36 = 36,
    EMU3S_IP3_ZONE_37 = 37,
    EMU3S_IP3_ZONE_38 = 38,
    EMU3S_IP3_ZONE_39 = 39,
    EMU3S_IP3_ZONE_40 = 40,
    EMU3S_IP3_ZONE_41 = 41,
    EMU3S_IP3_ZONE_42 = 42,
    EMU3S_IP3_ZONE_43 = 43,
    EMU3S_IP3_ZONE_44 = 44,
    EMU3S_IP3_ZONE_45 = 45,
    EMU3S_IP3_ZONE_46 = 46,
    EMU3S_IP3_ZONE_47 = 47,
    EMU3S_IP3_ZONE_48 = 48,
    EMU3S_IP3_ZONE_49 = 49,
    EMU3S_IP3_ZONE_50 = 50,
    EMU3S_IP3_ZONE_51 = 51,
    EMU3S_IP3_ZONE_52 = 52,
    EMU3S_IP3_ZONE_53 = 53,
    EMU3S_IP3_ZONE_54 = 54,
    EMU3S_IP3_ZONE_55 = 55,
    EMU3S_IP3_ZONE_56 = 56,
    EMU3S_IP3_ZONE_57 = 57,
    EMU3S_IP3_ZONE_58 = 58,
    EMU3S_IP3_ZONE_59 = 59,
    EMU3S_IP3_ZONE_60 = 60,
    EMU3S_IP3_ZONE_61 = 61,
    EMU3S_IP3_ZONE_62 = 62,
    EMU3S_IP3_ZONE_63 = 63,

    EMU3S_IP3_ZONE_64 = 64,
    EMU3S_IP3_ZONE_65 = 65,
    EMU3S_IP3_ZONE_66 = 66,
    EMU3S_IP3_ZONE_67 = 67,
    EMU3S_IP3_ZONE_68 = 68,
    EMU3S_IP3_ZONE_69 = 69,
    EMU3S_IP3_ZONE_70 = 70,
    EMU3S_IP3_ZONE_71 = 71,
    EMU3S_IP3_ZONE_72 = 72,
    EMU3S_IP3_ZONE_73 = 73,
    EMU3S_IP3_ZONE_74 = 74,
    EMU3S_IP3_ZONE_75 = 75,
    EMU3S_IP3_ZONE_76 = 76,
    EMU3S_IP3_ZONE_77 = 77,
    EMU3S_IP3_ZONE_78 = 78,
    EMU3S_IP3_ZONE_79 = 79,
    EMU3S_IP3_ZONE_80 = 80,
    EMU3S_IP3_ZONE_81 = 81,
    EMU3S_IP3_ZONE_82 = 82,
    EMU3S_IP3_ZONE_83 = 83,
    EMU3S_IP3_ZONE_84 = 84,
    EMU3S_IP3_ZONE_85 = 85,
    EMU3S_IP3_ZONE_86 = 86,
    EMU3S_IP3_ZONE_87 = 87,
    EMU3S_IP3_ZONE_88 = 88,
    EMU3S_IP3_ZONE_89 = 89,
    EMU3S_IP3_ZONE_90 = 90,
    EMU3S_IP3_ZONE_91 = 91,
    EMU3S_IP3_ZONE_92 = 92,
    EMU3S_IP3_ZONE_93 = 93,
    EMU3S_IP3_ZONE_94 = 94,
    EMU3S_IP3_ZONE_95 = 95,

    EMU3S_IP3_NONE = 96
} emu3s_ip3_src_t;

/** Event info. */
typedef struct st_emu3s_ip3_event_info
{
    emu3s_ip3_src_t phase_u;           ///< 0-31 valid when independent mode, 0-95 valid when common mode
    emu3s_ip3_src_t phase_v;           ///< 0-31 valid when independent mode, 0-95 valid when common mode
    emu3s_ip3_src_t phase_w;           ///< 0-31 valid when independent mode, 0-95 valid when common mode
} emu3s_ip3_event_info_t;

/** Event type. */
typedef struct st_emu3s_ip3_event
{
    emu3s_ip3_event_info_t interrupt;  ///< interrupt event (U/V/W + UVW)
    emu3s_ip3_event_info_t ad_startup; ///< startup trigger event (U/V/W + UVW)
} emu3s_ip3_event_t;

typedef enum
{
    EMU3S_AD_TRIG_NOT_OCCURRED = 0,    ///< Trigger has not occurred
    EMU3S_AD_TRIG_OCCURRED     = 1,    ///< Trigger has occurred
} emu3s_ad_start_trig_t;

typedef enum
{
    INT_NOT_GENERATED = 0,             ///< An interrupt source is not generated
    INT_GENERATED     = 1,             ///< An interrupt source is generated
} emu3s_int_flag_t;

typedef union
{
    uint32_t all;                                ///< Full bitmask for fast check
    struct
    {
        unsigned int input_complete         : 1; ///< Completion of processing by the input IP
        unsigned int pi_complete            : 1; ///< Completion of processing by the PI control IP
        unsigned int pwm_complete           : 1; ///< Completion of processing by the PWM IP
        unsigned int rectangle_complete     : 1; ///< Completion of processing by the rectangle IP
        unsigned int cbuf_complete          : 1; ///< Completion of buffering for verification
        unsigned int carrier_peak           : 1; ///< Carrier counter peak
        unsigned int carrier_trough         : 1; ///< Carrier counter trough
        unsigned int cmp0_match             : 1; ///< Detection of comparison 0 match
        unsigned int cmp1_match             : 1; ///< Detection of comparison 1 match
        unsigned int error_detected         : 1; ///< Detection of an error source
        unsigned int input_start_trigger    : 1; ///< Input IP start trigger
        unsigned int resolver_capture       : 1; ///< Capturing by resolver angle measurement timer
        unsigned int ad_conversion          : 1; ///< A/D conversion completion
        unsigned int ad_trough_complete     : 1; ///< Completion of A/D conversion at carrier counter trough
        unsigned int ad_peak_complete       : 1; ///< Completion of A/D conversion at carrier counter peak
        unsigned int sampling_area_switched : 1; ///< Switching of the A/D sampling area
        unsigned int iir0_complete          : 1; ///< Completion of processing by IIR filter channel 0
        unsigned int iir1_complete          : 1; ///< Completion of processing by IIR filter channel 1
        unsigned int iir2_complete          : 1; ///< Completion of processing by IIR filter channel 2
        unsigned int irec3_u_match          : 1; ///< Detection of comparison match on U phase of independent rectangle IP3
        unsigned int irec3_v_match          : 1; ///< Detection of comparison match on V phase of independent rectangle IP3
        unsigned int irec3_w_match          : 1; ///< Detection of comparison match on W phase of independent rectangle IP3
        unsigned int wait_entry_any         : 1; ///< Detection of any of input IP, PI control IP, or PWM IP entering WAIT state
    } bits;
} emu3s_event_t;

typedef union
{
    uint16_t all;

    struct
    {
        unsigned int carrier_peak   : 1; ///< Carrier peak trigger occurred
        unsigned int carrier_trough : 1; ///< Carrier trough trigger occurred
        unsigned int compare_match  : 1; ///< Compare match trigger occurred
        unsigned int software_trig  : 1; ///< Software trigger occurred

        unsigned int            : 4;
        unsigned int ip3_u_trig : 1;     ///< IP3 U-phase trigger occurred
        unsigned int ip3_v_trig : 1;     ///< IP3 V-phase trigger occurred
        unsigned int ip3_w_trig : 1;     ///< IP3 W-phase trigger occurred

        unsigned int : 5;
    } bits;
} emu3s_ad_start_event_t;

/** EMU3S error source select. */
typedef enum e_emu3s_error_source
{
    EMU3S_ERROR_SOURCE_ARITHMETIC_CALCULATION_OVERFLOW_DISABLE   = 0U, ///< Disable Arithmetic calculation overflow error.
    EMU3S_ERROR_SOURCE_ARITHMETIC_CALCULATION_OVERFLOW_ENABLE    = 1U, ///< Enable Arithmetic calculation overflow error.
    EMU3S_ERROR_SOURCE_DIVISION_BY_ZERO_DISABLE                  = 0U, ///< Disable Division by zero error.
    EMU3S_ERROR_SOURCE_DIVISION_BY_ZERO_ENABLE                   = 1U, ///< Enable Division by zero error.
    EMU3S_ERROR_SOURCE_RESOLVER_ANGLE_MEA_TIMER_OVERFLOW_DISABLE = 0U, ///< Disable Resolver angle measurement timer overflow error.
    EMU3S_ERROR_SOURCE_RESOLVER_ANGLE_MEA_TIMER_OVERFLOW_ENABLE  = 1U, ///< Enable Resolver angle measurement timer overflow error.
    EMU3S_ERROR_SOURCE_KCL_VIOLATION_DETECTED_DISABLE            = 0U, ///< Disable Kirchhoff's current law violation detected.
    EMU3S_ERROR_SOURCE_KCL_VIOLATION_DETECTED_ENABLE             = 1U, ///< Enable Kirchhoff's current law violation detected.
    EMU3S_ERROR_SOURCE_AD_START_REQUEST_OVERLAP_DISABLE          = 0U, ///< Disable A/D start request overlap error.
    EMU3S_ERROR_SOURCE_AD_START_REQUEST_OVERLAP_ENABLE           = 1U, ///< Enable A/D start request overlap error.
    EMU3S_ERROR_SOURCE_AD_SAMPLING_AREA_OVERLAP_DISABLE          = 0U, ///< Disable A/D sampling area overlap error.
    EMU3S_ERROR_SOURCE_AD_SAMPLING_AREA_OVERLAP_ENABLE           = 1U, ///< Enable A/D sampling area overlap error.
    EMU3S_ERROR_SOURCE_IP3_ERROR_DETECTED_DISABLE                = 0U, ///< Disable IP3 error.
    EMU3S_ERROR_SOURCE_IP3_ERROR_DETECTED_ENABLE                 = 1U, ///< Enable IP3 error.
} emu3s_error_source_t;

/** EMU3S interrupt event. */
typedef enum e_emu3s_interrupt_event
{
    EMU3S_INTERRUPT_SOURCE_INPUT_IP_COMPLETED                = ((uint32_t) 1U << 0U),  ///< Input IP completed interrupt.
    EMU3S_INTERRUPT_SOURCE_PI_CONTROL_PI_COMPLETED           = ((uint32_t) 1U << 1U),  ///< PI control completed interrupt.
    EMU3S_INTERRUPT_SOURCE_PWM_PI_COMPLETED                  = ((uint32_t) 1U << 2U),  ///< PWM completed interrupt.
    EMU3S_INTERRUPT_SOURCE_RECTANGLE_IP_COMPLETED            = ((uint32_t) 1U << 3U),  ///< Rectangle IP completed interrupt.
    EMU3S_INTERRUPT_SOURCE_BUFFER_COMPLETE                   = ((uint32_t) 1U << 4U),  ///< Buffering complete interrupt.
    EMU3S_INTERRUPT_SOURCE_CARRIER_COUNTER_TROUGH            = ((uint32_t) 1U << 5U),  ///< Carrier counter trough interrupt.
    EMU3S_INTERRUPT_SOURCE_CARRIER_COUNTER_PEAK              = ((uint32_t) 1U << 6U),  ///< Carrier counter peak interrupt.
    EMU3S_INTERRUPT_SOURCE_ANGLE_COMP0                       = ((uint32_t) 1U << 7U),  ///< Angle comparator 0 interrupt.
    EMU3S_INTERRUPT_SOURCE_ANGLE_COMP1                       = ((uint32_t) 1U << 8U),  ///< Angle comparator 1 interrupt.
    EMU3S_INTERRUPT_SOURCE_ERROR_SOURCE_DETECTED             = ((uint32_t) 1U << 9U),  ///< Error source detected interrupt.
    EMU3S_INTERRUPT_SOURCE_INPUT_IP_STARTUP                  = ((uint32_t) 1U << 10U), ///< Input IP startup interrupt.
    EMU3S_INTERRUPT_SOURCE_RD_ANGLE_MEA_TIMER_CAPTURED       = ((uint32_t) 1U << 11U), ///< RD angle measurement timer captured interrupt.
    EMU3S_INTERRUPT_SOURCE_AD_CONVERSION_COMPLETED           = ((uint32_t) 1U << 12U), ///< A/D conversion completed interrupt.
    EMU3S_INTERRUPT_SOURCE_AD_CONVERSION_COMPLETED_AT_TROUGH = ((uint32_t) 1U << 13U), ///< A/D conversion completed at carrier counter trough interrupt.
    EMU3S_INTERRUPT_SOURCE_AD_CONVERSION_COMPLETED_AT_PEAK   = ((uint32_t) 1U << 14U), ///< A/D conversion completed at carrier counter peak interrupt.
    EMU3S_INTERRUPT_SOURCE_AD_SAMPLING_AREA_SWITCH           = ((uint32_t) 1U << 15U), ///< A/D sampling area switch interrupt.
    EMU3S_INTERRUPT_SOURCE_IIR_CH0_PROCESSING_COMPLETED      = ((uint32_t) 1U << 16U), ///< IIR channel 0 processing completed interrupt.
    EMU3S_INTERRUPT_SOURCE_IIR_CH1_PROCESSING_COMPLETED      = ((uint32_t) 1U << 17U), ///< IIR channel 1 processing completed interrupt.
    EMU3S_INTERRUPT_SOURCE_IIR_CH2_PROCESSING_COMPLETED      = ((uint32_t) 1U << 18U), ///< IIR channel 2 processing completed interrupt.
    EMU3S_INTERRUPT_SOURCE_U_PHASE_AREA_TRANSITION_DETECTED  = ((uint32_t) 1U << 19U), ///< U-phase area transition detected interrupt.
    EMU3S_INTERRUPT_SOURCE_V_PHASE_AREA_TRANSITION_DETECTED  = ((uint32_t) 1U << 20U), ///< V-phase area transition detected interrupt.
    EMU3S_INTERRUPT_SOURCE_W_PHASE_AREA_TRANSITION_DETECTED  = ((uint32_t) 1U << 21U), ///< W-phase area transition detected interrupt.
    EMU3S_INTERRUPT_SOURCE_WAIT_STATE_DETECTED               = ((uint32_t) 1U << 22U), ///< Wait state detected interrupt.
} emu3s_interrupt_event_t;

/** EMU3S HW Core interrupt source. */
typedef enum e_emu3s_hw_core_interrupt_src
{
    EMU3S_HW_CORE_INTERRUPT_SRC_0 = 0U, ///< Hardware core interrupt source 0.
    EMU3S_HW_CORE_INTERRUPT_SRC_1 = 1U, ///< Hardware core interrupt source 1.
    EMU3S_HW_CORE_INTERRUPT_SRC_2 = 2U, ///< Hardware core interrupt source 2.
    EMU3S_HW_CORE_INTERRUPT_SRC_3 = 3U, ///< Hardware core interrupt source 3.
    EMU3S_HW_CORE_INTERRUPT_SRC_4 = 4U, ///< Hardware core interrupt source 4.
    EMU3S_HW_CORE_INTERRUPT_SRC_5 = 5U, ///< Hardware core interrupt source 5.
    EMU3S_HW_CORE_INTERRUPT_SRC_6 = 6U, ///< Hardware core interrupt source 6.
    EMU3S_HW_CORE_INTERRUPT_SRC_7 = 7U, ///< Hardware core interrupt source 7.
} emu3s_hw_core_interrupt_src_t;

/** EMU3S HW Core error source. */
typedef enum e_emu3s_hw_core_error_src
{
    EMU3S_HW_CORE_ERROR_SRC_0 = 0U,    ///< Hardware core error source 0.
    EMU3S_HW_CORE_ERROR_SRC_1 = 1U,    ///< Hardware core error source 1.
    EMU3S_HW_CORE_ERROR_SRC_2 = 2U,    ///< Hardware core error source 2.
    EMU3S_HW_CORE_ERROR_SRC_3 = 3U,    ///< Hardware core error source 3.
    EMU3S_HW_CORE_ERROR_SRC_4 = 4U,    ///< Hardware core error source 4.
    EMU3S_HW_CORE_ERROR_SRC_5 = 5U,    ///< Hardware core error source 5.
    EMU3S_HW_CORE_ERROR_SRC_6 = 6U,    ///< Hardware core error source 6.
    EMU3S_HW_CORE_ERROR_SRC_7 = 7U,    ///< Hardware core error source 7.
} emu3s_hw_core_error_src_t;

/** EMU3S error event. */
typedef enum e_emu3s_error_event
{
    EMU3S_ERROR_SOURCE_ARITHMETIC_CALCULATION_OVERFLOW   = ((uint32_t) 1U << 0U),  ///< Arithmetic calculation overflow error.
    EMU3S_ERROR_SOURCE_DIVISION_BY_ZERO                  = ((uint32_t) 1U << 1U),  ///< Division by zero error.
    EMU3S_ERROR_SOURCE_RESOLVER_ANGLE_MEA_TIMER_OVERFLOW = ((uint32_t) 1U << 4U),  ///< Resolver angle measurement timer overflow error.
    EMU3S_ERROR_SOURCE_KCL_VIOLATION_DETECTED            = ((uint32_t) 1U << 5U),  ///< Kirchhoff's current law violation detected.
    EMU3S_ERROR_SOURCE_AD_START_REQUEST_OVERLAP          = ((uint32_t) 1U << 6U),  ///< A/D start request overlap error.
    EMU3S_ERROR_SOURCE_AD_SAMPLING_AREA_OVERLAP          = ((uint32_t) 1U << 7U),  ///< A/D sampling area overlap error.
    EMU3S_ERROR_SOURCE_IP3_ERROR_DETECTED                = ((uint32_t) 1U << 12U), ///< IP3 error.
} emu3s_error_event_t;

typedef enum e_emu3s_ip_err
{
    EMU3S_ERR_IP_NOT_DETECTED = 0U,    ///< Not detected.
    EMU3S_ERR_INPUT           = 1U,    ///< Input IP.
    EMU3S_ERR_PI              = 2U,    ///< PI control IP.
    EMU3S_ERR_PWM             = 3U,    ///< PWM IP.
    EMU3S_ERR_IIR             = 4U,    ///< IIR filter.
} emu3s_ip_err_t;

typedef enum e_emu3s_hw_block_err
{
    EMU3S_ERR_BLOCK_NOT_DETECTED = 0U, ///< Not detected.

    /* Input IP functions */
    EMU3S_ERR_INPUT_1 = 0x11U,         ///< Electrical angle source select
    EMU3S_ERR_INPUT_2 = 0x12U,         ///< Motor current value calculation
    EMU3S_ERR_INPUT_3 = 0x13U,         ///< dq axis current conversion

    /* PI control IP functions */
    EMU3S_ERR_PI_1 = 0x21U,            ///< pi control

    /* PWM IP functions */
    EMU3S_ERR_PWM_1  = 0x31U,          ///< dq-axis voltage correction (non-interference control)
    EMU3S_ERR_PWM_2  = 0x32U,          ///< Electrical angle offset processing
    EMU3S_ERR_PWM_3  = 0x33U,          ///< 2-phase-to-3-phase conversion
    EMU3S_ERR_PWM_4  = 0x34U,          ///< PWM modulation
    EMU3S_ERR_PWM_5  = 0x35U,          ///< Duty cycle calculation
    EMU3S_ERR_PWM_6  = 0x36U,          ///< Offset addition
    EMU3S_ERR_PWM_7  = 0x37U,          ///< limit processing
    EMU3S_ERR_PWM_8  = 0x38U,          ///< PWM value calculation
    EMU3S_ERR_PWM_9  = 0x39U,          ///< Dead time compensation
    EMU3S_ERR_PWM_10 = 0x3AU,          ///< PWM value limit processing
    EMU3S_ERR_IIR_0  = 0x40U,          ///< IIR filter channel 0
    EMU3S_ERR_IIR_1  = 0x41U,          ///< IIR filter channel 1
    EMU3S_ERR_IIR_2  = 0x42U,          ///< IIR filter channel 2
} emu3s_hw_block_err_t;

typedef struct st_emu3s_zero_devision_detection
{
    emu3s_ip_err_t       ip;           ///< Function IP zero_devision
    emu3s_hw_block_err_t hw_block;     ///< Hardware arithmetic block zero_devision
} emu3s_zero_devision_detection_t;

typedef struct st_emu3s_overflow_detection
{
    emu3s_ip_err_t       ip;           ///< Function IP overflow
    emu3s_hw_block_err_t hw_block;     ///< Hardware arithmetic block overflow
} emu3s_overflow_detection_t;

/** EMU3S Error Status */
typedef struct st_emu3s_error_status
{
    emu3s_overflow_detection_t      overflow_status;      ///< Overflow
    emu3s_zero_devision_detection_t zero_devision_status; ///< Zero devision
} emu3s_error_status_t;

/**********************************************************************************************************************/
/*************************************************Verification Buffers*************************************************/
/**********************************************************************************************************************/

/*******************************************************EMU3nCBCTR0****************************************************/
/** EMU3S buffering type. */
typedef enum e_emu3s_buffering_type
{
    EMU3S_BUFFERING_ENABLE_BUFFERING_BY_CBEN0      = 0U, ///< Buffering is enabled by CBEN0.
    EMU3S_BUFFERING_ENABLE_ALWAYS_ENABLE_BUFFERING = 1U, ///< Buffering is always enabled.
} emu3s_buffering_type_t;

/*******************************************************EMU3nCBTIM****************************************************/
/** EMU3S buffering timing select. */
typedef enum e_emu3s_buffering_timing_select
{
    EMU3S_BUFFERING_TIMING_SELECT_INPUT_IP_COMPLETED_DISABLE           = 0U, ///< Disable buffering timing select at input IP completed.
    EMU3S_BUFFERING_TIMING_SELECT_INPUT_IP_COMPLETED_ENABLE            = 1U, ///< Enable buffering timing select at input IP completed.
    EMU3S_BUFFERING_TIMING_SELECT_PWM_IP_COMPLETED_DISABLE             = 0U, ///< Disable buffering timing select at PWM IP completed.
    EMU3S_BUFFERING_TIMING_SELECT_PWM_IP_COMPLETED_ENABLE              = 1U, ///< Enable buffering timing select at PWM IP completed.
    EMU3S_BUFFERING_TIMING_SELECT_COMP0_MATCH_DISABLE                  = 0U, ///< Disable buffering timing select at COMP0 match completed.
    EMU3S_BUFFERING_TIMING_SELECT_COMP0_MATCH_ENABLE                   = 1U, ///< Enable buffering timing select at COMP0 match completed.
    EMU3S_BUFFERING_TIMING_SELECT_ANGLE_COMP_MATCH_U_PHASE_IP3_DISABLE = 0U, ///< Disable buffering timing select at angle COMP match U phase IP3 completed.
    EMU3S_BUFFERING_TIMING_SELECT_ANGLE_COMP_MATCH_U_PHASE_IP3_ENABLE  = 1U, ///< Enable buffering timing select at angle COMP match U phase IP3 completed.
    EMU3S_BUFFERING_TIMING_SELECT_ANGLE_COMP_MATCH_V_PHASE_IP3_DISABLE = 0U, ///< Disable buffering timing select at angle COMP match V phase IP3 completed.
    EMU3S_BUFFERING_TIMING_SELECT_ANGLE_COMP_MATCH_V_PHASE_IP3_ENABLE  = 1U, ///< Enable buffering timing select at angle COMP match V phase IP3 completed.
    EMU3S_BUFFERING_TIMING_SELECT_ANGLE_COMP_MATCH_W_PHASE_IP3_DISABLE = 0U, ///< Disable buffering timing select at angle COMP match W phase IP3 completed.
    EMU3S_BUFFERING_TIMING_SELECT_ANGLE_COMP_MATCH_W_PHASE_IP3_ENABLE  = 1U, ///< Enable buffering timing select at angle COMP match W phase IP3 completed.
} emu3s_buffering_timing_select_t;

/** EMU3S buffering timing select. */
typedef enum e_emu3s_buffering_state
{
    EMU3S_BUFFERING_COMPLETED_OR_IDLING = 0U, ///< Buffering process is completed or idling.
    EMU3S_BUFFERING_WAITING_FOR_COMPLETION,   ///< Buffering process is in action and waiting for completion.
} emu3s_buffering_state_t;

/* EMU3S buffering option. */
typedef enum e_emu3s_buffering_option
{
    EMU3S_DISABLE_BUFFERING = 0U,      ///< Disable buffering process.
    EMU3S_ENABLE_BUFFERING,            ///< Enable buffering process.
} emu3s_buffering_option_t;

/** EMU3S buffering timing event. */
typedef enum e_emu3s_buffering_timing_event
{
    EMU3S_BUFFERING_TIMING_EVENT_INPUT_IP_COMPLETED = 0U,
    EMU3S_BUFFERING_TIMING_EVENT_PWM_IP_COMPLETED,
    EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP0_DETECTED,
    EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP_MATCH_IP3_U_PHASE_DETECTED,
    EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP_MATCH_IP3_V_PHASE_DETECTED,
    EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP_MATCH_IP3_W_PHASE_DETECTED,
} emu3s_buffering_timing_event_t;

/** EMU3S buffered data structure. */
typedef struct st_emu3s_buffered_data
{
    uint16_t u2_buffered_ad0_data;                              ///< Buffered data from EMU3nAD0IBUF register.
    uint16_t u2_buffered_ad1_data;                              ///< Buffered data from EMU3nAD1IBUF register.
    uint16_t u2_buffered_ad2_data;                              ///< Buffered data from EMU3nAD2IBUF register.

    uint16_t u2_buffered_resolver_angle_data;                   ///< Buffered data from EMU3nTHTRESFIXIN register.

    int32_t s4_buffered_d_axis_data;                            ///< Buffered data from EMU3nIDFIXOBUF register.
    int32_t s4_buffered_q_axis_data;                            ///< Buffered data from EMU3nIQFIXOBUF register.

    uint32_t u4_buffered_u_phase_compare_data;                  ///< Buffered data from U-phase PWM comparison value output on the pin.
    uint32_t u4_buffered_v_phase_compare_data;                  ///< Buffered data from V-phase PWM comparison value output on the pin.
    uint32_t u4_buffered_w_phase_compare_data;                  ///< Buffered data from W-phase PWM comparison value output on the pin.

    uint8_t u1_buffered_batch_rectangle_pattern_data;           ///< Buffered data from U/V/W-phase batch rectangle output pattern value.

    uint8_t u1_buffered_independent_rectangle_IP3_pattern_data; ///< Buffered data from U/V/W-phase independent rectangle IP3 output pattern value
} emu3s_buffered_data_t;

/* EMU3S buffering status structure. */
typedef struct st_emu3s_buffering_status
{
    emu3s_buffering_state_t buffering_state; ///< Verification Buffers status
} emu3s_buffering_status_t;

/**********************************************************************************************************************/
/***********************************************Memory Write Interface*************************************************/
/**********************************************************************************************************************/

/***************************************************EMU3nADMWCTR*******************************************************/
/** EMU3S Memory Write Interface Memory Write Option. */
typedef enum e_emu3s_memory_write_option
{
    EMU3S_MEMORY_WRITE_DISABLE = 0U,   ///< Disables writing to memory
    EMU3S_MEMORY_WRITE_ENABLE  = 1U,   ///< Enables writing to memory
} emu3s_memory_write_option_t;

/** EMU3S Memory Write Interface Memory Write Trigger Source. */
typedef enum e_emu3s_memory_write_trigger
{
    EMU3S_MEMORY_WRITE_TRIGGER_ALL_AD_CONVERSION_COMPLETED    = 0U, ///< All of the A/D conversion completion acceptance triggers
    EMU3S_MEMORY_WRITE_TRIGGER_MASKED_AD_CONVERSION_COMPLETED = 1U, ///< Only the A/D conversion completion acceptance triggers that have been enabled by the A/D conversion completed trigger mask register (EMU3nADEDM)
} emu3s_memory_write_trigger_t;

/** EMU3S Memory Write Interface Angle Select. */
typedef enum e_emu3s_memory_write_angle_select
{
    EMU3S_MEMORY_WRITE_RESOLVER_ANGLE   = 0U, ///< Resolver angle. (EMU3nTHTR)
    EMU3S_MEMORY_WRITE_ELECTRICAL_ANGLE = 1U, ///< Electrical angle. (EMU3nTHTE)
} emu3s_memory_write_angle_select_t;

/***************************************************EMU3nADMNMON*******************************************************/
/** EMU3S Memory Write Interface Sampling Memory Select Monitoring. */
typedef enum e_emu3s_memory_write_area
{
    EMU3S_MEMORY_WRITE_REGION_AREA0            = 0U, ///< Writing is active in Area 0. (Sampling area 1)
    EMU3S_MEMORY_WRITE_REGION_AREA0_AND_OFFSET = 1U, ///< Writing is active in Area 0 and Offset Area. (Sampling area 2)
} emu3s_memory_write_area_t;

/** Memory Write Interface Status */
typedef struct st_emu3s_memory_write_status
{
    emu3s_memory_write_area_t area_in_progress; ///< Current sampling memory area being written.
    uint16_t write_count;                       ///< Number of times samples have been written to memory.
} emu3s_memory_write_status_t;

/** Memory Write Interface Written Data Struct*/
typedef struct st_emu3s_memory_write_data
{
    uint16_t ad0_written_data;         ///< EMU3nAD0 written data
    uint16_t ad1_written_data;         ///< EMU3nAD1 written data
    uint16_t ad2_written_data;         ///< EMU3nAD2 written data
    uint16_t angle_written_data;       ///< EMU3nTHTR or EMU3nTHTE written data
} emu3s_memory_write_data_t;

/**********************************************************************************************************************/
/*********************************************Rectangle IP/ Batch Rectangle********************************************/
/**********************************************************************************************************************/
/** Rotation direction */
typedef enum e_emu3s_rectangle_rotation_direction
{
    EMU3S_RECTANGLE_POSITIVE_ROTATION = 0U, ///< Positive rotation
    EMU3S_RECTANGLE_NEGATIVE_ROTATION = 1U, ///< Negative rotation
} emu3s_rectangle_rotation_direction_t;

/** Switch instruction select */
typedef enum e_emu3s_rectangle_switch_source
{
    EMU3S_RECTANGLE_SWITCH_BY_HARDWARE = 0U, ///< Uses the value produced in the rectangle IP
    EMU3S_RECTANGLE_SWITCH_BY_SOFTWARE = 1U, ///< Uses the value of the EMU3nPSWSFT register
} emu3s_rectangle_switch_source_t;

/** Angle comparison 0 value source select */
typedef enum e_emu3s_rectangle_compare0_source
{
    EMU3S_RECTANGLE_CMP0_SOURCE_SOFTWARE = 0U, ///< Uses the value of the EMU3nCMP0 register
    EMU3S_RECTANGLE_CMP0_SOURCE_HARDWARE = 1U, ///< Uses the value produced in the rectangle IP
} emu3s_rectangle_compare0_source_t;

/** Batch rectangle select */
typedef enum e_emu3s_rectangle_batch_select
{
    EMU3S_RECTANGLE_BATCH_BY_SOFTWARE = 0U, ///< Uses the value of the EMU3nPTNN register
    EMU3S_RECTANGLE_BATCH_BY_HARDWARE = 1U, ///< Uses the value selected by the rectangle IP
} emu3s_rectangle_batch_select_t;

/** Rectangle control configuration */
typedef struct st_emu3s_rectangle_control
{
    emu3s_rectangle_rotation_direction_t rotation_dir;  ///< Rotation direction
    emu3s_rectangle_switch_source_t      switch_source; ///< Switch instruction select
    emu3s_rectangle_compare0_source_t    cmp0_source;   ///< Angle comparison 0 value source select
    emu3s_rectangle_batch_select_t       batch_select;  ///< Batch rectangle select
} emu3s_rectangle_control_t;

/** Rectangle wave pattern */
typedef enum e_emu3s_rect_wave_pattern
{
    EMU3S_RECTANGLE_LOW_LEVEL  = 0U,   ///< Low level
    EMU3S_RECTANGLE_HIGH_LEVEL = 1U,   ///< High level
} emu3s_rect_wave_pattern_t;

/** Output Software Control Pattern */
typedef struct st_emu3s_rect_pattern
{
    emu3s_rect_wave_pattern_t u_phase; ///< W-phase
    emu3s_rect_wave_pattern_t v_phase; ///< V-phase
    emu3s_rect_wave_pattern_t w_phase; ///< U-phase
} emu3s_rect_pattern_t;

/** Rectangle pattern table */
typedef struct st_emu3s_rect_pattern_table
{
    emu3s_rect_pattern_t pattern_a;    ///< Pattern A
    emu3s_rect_pattern_t pattern_b;    ///< Pattern B
    emu3s_rect_pattern_t pattern_c;    ///< Pattern C
    emu3s_rect_pattern_t pattern_d;    ///< Pattern D
    emu3s_rect_pattern_t pattern_e;    ///< Pattern E
    emu3s_rect_pattern_t pattern_f;    ///< Pattern F
} emu3s_rect_pattern_table_t;

/** Switch instruction software value */
typedef enum e_emu3s_switch_instrucion
{
    EMU3S_RECTANGLE_SWITCH_0 = 0U,
    EMU3S_RECTANGLE_SWITCH_1 = 1U,
    EMU3S_RECTANGLE_SWITCH_2 = 2U,
    EMU3S_RECTANGLE_SWITCH_3 = 3U,
    EMU3S_RECTANGLE_SWITCH_4 = 4U,
    EMU3S_RECTANGLE_SWITCH_5 = 5U,
} emu3s_switch_instrucion_t;

/**  Rectangle wave control mode */
typedef enum e_emu3s_rectangle_control_mode
{
    EMU3S_RECTANGLE_WAVE_OUTPUT_BATCH_RECTANGLE       = 0U,
    EMU3S_RECTANGLE_WAVE_OUTPUT_INDEPENDENT_RECTANGLE = 1U,
} emu3s_rectangle_control_mode_t;

/**********************************************************************************************************************/
/*********************************************Independent Rectangle IP3************************************************/
/**********************************************************************************************************************/

/** IP3 compare value set mode (3-phase common/independent). */
typedef enum e_emu3s_ip3_operation
{
    EMU3S_IP3_STOP = 0,                ///< Stopped
    EMU3S_IP3_RUN  = 1                 ///< Running
} emu3s_ip3_operation_t;

/** Rotational direction. */
typedef enum e_emu3s_ip3_direction
{
    EMU3S_IP3_DIRECTION_POSITIVE = 0,  ///< Positive rotation
    EMU3S_IP3_DIRECTION_NEGATIVE = 1   ///< Negative rotation
} emu3s_ip3_direction_t;

/** Zone setting. */
typedef enum e_emu3s_ip3_zone_setting
{
    EMU3S_IP3_ZONE_DISABLE = 0,        ///< Disables the zone
    EMU3S_IP3_ZONE_ENABLE  = 1         ///< Enables the zone
} emu3s_ip3_zone_setting_t;

typedef struct st_emu3s_ip3_zone_cfg
{
    emu3s_ip3_zone_setting_t zone[EMU3S_IP3_ZONE_NUM];
} emu3s_ip3_zone_cfg_t;

/** Phase selection. */
typedef enum e_emu3s_ip3_phase
{
    EMU3S_IP3_PHASE_U              = 0, ///< U phase
    EMU3S_IP3_PHASE_V              = 1, ///< V phase
    EMU3S_IP3_PHASE_W              = 2, ///< W phase
    EMU3S_IP3_PHASE_UVW            = 3, ///< UVW phase
    EMU3S_IP3_PHASE_UVW_ZONE_0_31  = 4, ///< UVW phase zone 0-31
    EMU3S_IP3_PHASE_UVW_ZONE_32_63 = 5, ///< UVW phase zone 32-63
    EMU3S_IP3_PHASE_UVW_ZONE_64_95 = 6  ///< UVW phase zone 64-95
} emu3s_ip3_phase_t;

/** Offset value setting. */
typedef struct st_emu3s_ip3_offset_cfg
{
    int16_t u_offset;                  ///< Offset for U phase
    int16_t v_offset;                  ///< Offset for V phase
    int16_t w_offset;                  ///< Offset for W phase
    int16_t common_offset;             ///< Offset for all phases
} emu3s_ip3_offset_cfg_t;

/* Compare entry */
typedef struct st_emu3s_ip3_cmp_entry
{
    uint16_t cmp;                      ///< 12-bit compare value
    emu3s_rect_wave_pattern_t level;   ///< Output level
} emu3s_ip3_cmp_entry_t;

typedef struct st_emu3s_ip3_cmp_table
{
    emu3s_ip3_cmp_entry_t phase_entry[EMU3S_IP3_ZONE_NUM];                    ///< 32 zones per phase
    emu3s_ip3_cmp_entry_t common_entry[EMU3S_PHASE_NUM * EMU3S_IP3_ZONE_NUM]; ///< All 96 zones (U,V,W) for common mode
} emu3s_ip3_cmp_table_t;

/* Valid zone */
typedef struct st_emu3s_ip3_valid_zone
{
    uint16_t common_zone_num;          ///< Valid zone number (common mode).
    uint8_t  u_phase_valid_zone_num;   ///< Valid zone number for U phase (independent mode).
    uint8_t  v_phase_valid_zone_num;   ///< Valid zone number for V phase (independent mode).
    uint8_t  w_phase_valid_zone_num;   ///< Valid zone number for W phase (independent mode).
} emu3s_ip3_valid_zone_t;

/** IP3 compare value set mode (3-phase common/independent). */
typedef enum e_emu3s_ip3_compare_mode
{
    EMU3S_IP3_COMPARE_MODE_COMMON      = 0, ///< 3-phase common mode
    EMU3S_IP3_COMPARE_MODE_INDEPENDENT = 1  ///< 3-phase independent mode
} emu3s_ip3_compare_mode_t;

/** Zone transition detection (inverse rotation) */
typedef enum e_emu3s_ip3_zone_transition_inv_detect
{
    EMU3S_IP3_ZONE_TRANSITION_INV_DETECT_ENABLE  = 0, ///< Enable zone transition detection (inverse rotation)
    EMU3S_IP3_ZONE_TRANSITION_INV_DETECT_DISABLE = 1  ///< Disable zone transition detection (inverse rotation)
} emu3s_ip3_zone_transition_inv_detect_t;

/** Transfer Mode */
typedef enum e_emu3s_ip3_transfer_mode
{
    EMU3S_IP3_TRANSFER_MODE_BATCH     = 0, ///< Batch transfer mode
    EMU3S_IP3_TRANSFER_MODE_IMMEDIATE = 1  ///< Immediate transfer mode
} emu3s_ip3_transfer_mode_t;

/**********************************************************************************************************************/
/*************************************************Handshake Registers*************************************************/
/**********************************************************************************************************************/
/** Handshake data set index (k = 0 to 5). */
typedef enum e_emu3s_handshake_set
{
    EMU3S_HANDSHAKE_SET_0 = 0U,
    EMU3S_HANDSHAKE_SET_1 = 1U,
    EMU3S_HANDSHAKE_SET_2 = 2U,
    EMU3S_HANDSHAKE_SET_3 = 3U,
    EMU3S_HANDSHAKE_SET_4 = 4U,
    EMU3S_HANDSHAKE_SET_5 = 5U,
} emu3s_handshake_set_t;

/** Handshake slot index within a data set (j = 0 to 3). */
typedef enum e_emu3s_handshake_slot
{
    EMU3S_HANDSHAKE_SLOT_0 = 0U,
    EMU3S_HANDSHAKE_SLOT_1 = 1U,
    EMU3S_HANDSHAKE_SLOT_2 = 2U,
    EMU3S_HANDSHAKE_SLOT_3 = 3U,
} emu3s_handshake_slot_t;

typedef enum e_emu3s_handshake_trigger_type
{
    EMU3S_HANDSHAKE_TRIGGER_WRITE = 0, ///< Trigger write buffer
    EMU3S_HANDSHAKE_TRIGGER_READ  = 1, ///< Trigger read buffer
} emu3s_handshake_trigger_type_t;

/**********************************************************************************************************************/
/*************************************************Interlinked Operation*************************************************/
/**********************************************************************************************************************/
/** Software startup enable */
typedef enum e_sw_startup_select
{
    EMU3S_SW_STARTUP_DISABLE = 0U,     ///< Disable software startup.
    EMU3S_SW_STARTUP_ENABLE  = 1U,     ///< Enable software startup.
} emu3s_sw_startup_select_t;

/**  Startup IP specification enable */
typedef enum e_emu3s_specify_block_enable
{
    EMU3S_SPECIFY_BLOCK_DISABLE = 0U,  ///< Disables specifying the block.
    EMU3S_SPECIFY_BLOCK_ENABLE  = 1U,  ///< Enables specifying the block.
} emu3s_specify_block_enable_t;

/** IP select */
typedef enum e_emu3s_idle_state_ip_select
{
    EMU3S_IDLE_INPUT_IP      = 0U,     ///< Select Input IP.
    EMU3S_IDLE_PI_CONTROL_IP = 1U,     ///< Select PI Control IP
    EMU3S_IDLE_PWM_IP        = 2U,     ///< Select PWM IP.
} emu3s_ip_idle_state_select_t;

/** IP select */
typedef enum e_emu3s_wait_state_ip_select
{
    EMU3S_WAIT_DISABLE       = 0U,     ///< Disable.
    EMU3S_WAIT_INPUT_IP      = 1U,     ///< Select Input IP.
    EMU3S_WAIT_PI_CONTROL_IP = 2U,     ///< Select PI Control IP
    EMU3S_WAIT_PWM_IP        = 3U,     ///< Select PWM IP.
} emu3s_ip_wait_state_select_t;

/** IP select */
typedef enum e_emu3s_trans_ip_select
{
    EMU3S_TRANS_INPUT_IP      = 0U,    ///< Select Input IP.
    EMU3S_TRANS_PI_CONTROL_IP = 1U,    ///< Select PI Control IP
    EMU3S_TRANS_PWM_IP        = 2U,    ///< Select PWM IP.
} emu3s_ip_trans_select_t;

/** Arithmetic block select in Input IP */
typedef enum e_emu3s_input_ip_arithmetic_idle_block_select
{
    EMU3S_IDLE_INPUT_0 = 0U,           ///< No operation.
    EMU3S_IDLE_INPUT_1 = 1U,           ///< Electrical angle source select.
    EMU3S_IDLE_INPUT_2 = 2U,           ///< Motor current value calculation.
    EMU3S_IDLE_INPUT_3 = 3U,           ///< dq axis current conversion.
} emu3s_input_ip_arithmetic_idle_block_select_t;

/** Arithmetic block select in PI Control IP */
typedef enum e_emu3s_pi_control_ip_arithmetic_idle_block_select
{
    EMU3S_IDLE_PI_0 = 0U,              ///< No operation.
    EMU3S_IDLE_PI_1 = 1U,              ///< Pi control.
} emu3s_pi_control_ip_arithmetic_idle_block_select_t;

/** Arithmetic block select in PWM IP */
typedef enum e_emu3s_pwm_ip_arithmetic_idle_block_select
{
    EMU3S_IDLE_PWM_0  = 0U,            ///< No operation.
    EMU3S_IDLE_PWM_1  = 1U,            ///< dq-axis voltage correction (non-interference control).
    EMU3S_IDLE_PWM_2  = 2U,            ///< Electrical angle offset processing.
    EMU3S_IDLE_PWM_3  = 3U,            ///< 2-phase-to-3-phase conversion.
    EMU3S_IDLE_PWM_4  = 4U,            ///< PWM modulation.
    EMU3S_IDLE_PWM_5  = 5U,            ///< Duty cycle calculation.
    EMU3S_IDLE_PWM_6  = 6U,            ///< Offset addition.
    EMU3S_IDLE_PWM_7  = 7U,            ///< Limit processing.
    EMU3S_IDLE_PWM_8  = 8U,            ///< PWM value calculation.
    EMU3S_IDLE_PWM_9  = 9U,            ///< Dead time compensation.
    EMU3S_IDLE_PWM_10 = 10U,           ///< PWM value limit processing.
} emu3s_pwm_ip_arithmetic_idle_block_select_t;

/** Arithmetic block select in Input IP */
typedef enum e_emu3s_input_ip_arithmetic_wait_block_select
{
    EMU3S_WAIT_INPUT_0        = 0U,    ///< No operation.
    EMU3S_WAIT_INPUT_1        = 1U,    ///< Electrical angle source select.
    EMU3S_WAIT_INPUT_2        = 2U,    ///< Motor current value calculation.
    EMU3S_WAIT_INPUT_3        = 3U,    ///< dq axis current conversion.
    EMU3S_WAIT_INPUT_COMPLETE = 7U,    ///< Input IP processing completed.
} emu3s_input_ip_arithmetic_wait_block_select_t;

/** Arithmetic block select in PI Control IP */
typedef enum e_emu3s_pi_control_ip_arithmetic_wait_block_select
{
    EMU3S_WAIT_PI_0        = 0U,       ///< No operation.
    EMU3S_WAIT_PI_1        = 1U,       ///< PI control.
    EMU3S_WAIT_PI_COMPLETE = 2U,       ///< PI control IP processing completed.
} emu3s_pi_control_ip_arithmetic_wait_block_select_t;

/** Arithmetic block select in PWM IP */
typedef enum e_emu3s_pwm_ip_arithmetic_wait_block_select
{
    EMU3S_WAIT_PWM_0        = 0U,      ///< No operation.
    EMU3S_WAIT_PWM_1        = 1U,      ///< dq-axis voltage correction (non-interference control).
    EMU3S_WAIT_PWM_2        = 2U,      ///< Electrical angle offset processing.
    EMU3S_WAIT_PWM_3        = 3U,      ///< 2-phase-to-3-phase conversion
    EMU3S_WAIT_PWM_4        = 4U,      ///< PWM modulation.
    EMU3S_WAIT_PWM_5        = 5U,      ///< Duty cycle calculation.
    EMU3S_WAIT_PWM_6        = 6U,      ///< Offset addition.
    EMU3S_WAIT_PWM_7        = 7U,      ///< Limit processing.
    EMU3S_WAIT_PWM_8        = 8U,      ///< PWM value calculation.
    EMU3S_WAIT_PWM_9        = 9U,      ///< Dead time compensation.
    EMU3S_WAIT_PWM_10       = 10U,     ///< PWM value limit processing.
    EMU3S_WAIT_PWM_COMPLETE = 13U,     ///< PWM IP processing completed.
} emu3s_pwm_ip_arithmetic_wait_block_select_t;

typedef enum e_emu3s_block_transition
{
    EMU3S_BLOCK_TRANS_NEXT = 0U,       ///< Move to next H/W block.
    EMU3S_BLOCK_TRANS_IDLE = 1U,       ///< Move to IDLE state.
    EMU3S_BLOCK_TRANS_WAIT = 2U,       ///< Move to WAIT state.
} emu3s_block_transition_t;

/** Idle block configurations */
typedef struct st_emu3s_ip_idle_block
{
    emu3s_input_ip_arithmetic_idle_block_select_t      input_block; ///< Input IP block.
    emu3s_pi_control_ip_arithmetic_idle_block_select_t pi_block;    ///< PI control IP block.
    emu3s_pwm_ip_arithmetic_idle_block_select_t        pwm_block;   ///< PWM IP block.
    uint8_t reserved;                                               ///< Padding.
} emu3s_ip_idle_block_t;

/** Wait block configurations */
typedef struct st_emu3s_ip_wait_block
{
    emu3s_input_ip_arithmetic_wait_block_select_t      input_block; ///< Input IP block.
    emu3s_pi_control_ip_arithmetic_wait_block_select_t pi_block;    ///< PI control IP block.
    emu3s_pwm_ip_arithmetic_wait_block_select_t        pwm_block;   ///< PWM IP block.
    uint8_t reserved;                                               ///< Padding.
} emu3s_ip_wait_block_t;

typedef enum e_emu3s_func_completed
{
    EMU3S_COMPLETED_BLOCK_NONE = 0x0U, ///< None function block completed

    /* Input IP functions */
    EMU3S_COMPLETED_INPUT_0 = 0x0100U, ///< No operation
    EMU3S_COMPLETED_INPUT_1 = 0x0101U, ///< Electrical angle source select
    EMU3S_COMPLETED_INPUT_2 = 0x0102U, ///< Motor current value calculation
    EMU3S_COMPLETED_INPUT_3 = 0x0103U, ///< dq axis current conversion

    /* PI control IP functions */
    EMU3S_COMPLETED_PI_0 = 0x0200U,    ///< No operation
    EMU3S_COMPLETED_PI_1 = 0x0201U,    ///< PI control

    /* PWM IP functions */
    EMU3S_COMPLETED_PWM_0  = 0x0300U,  ///< No operation
    EMU3S_COMPLETED_PWM_1  = 0x0301U,  ///< dq-axis voltage correction (non-interference control)
    EMU3S_COMPLETED_PWM_2  = 0x0302U,  ///< Electrical angle offset processing
    EMU3S_COMPLETED_PWM_3  = 0x0303U,  ///< 2-phase-to-3-phase conversion
    EMU3S_COMPLETED_PWM_4  = 0x0304U,  ///< PWM modulation
    EMU3S_COMPLETED_PWM_5  = 0x0305U,  ///< Duty cycle calculation
    EMU3S_COMPLETED_PWM_6  = 0x0306U,  ///< Offset addition
    EMU3S_COMPLETED_PWM_7  = 0x0307U,  ///< Limit processing
    EMU3S_COMPLETED_PWM_8  = 0x0308U,  ///< PWM value calculation
    EMU3S_COMPLETED_PWM_9  = 0x0309U,  ///< Dead time compensation
    EMU3S_COMPLETED_PWM_10 = 0x030AU   ///< PWM value limit processing
} emu3s_func_completed_t;

typedef enum e_emu3s_input_ip_block_transition
{
    EMU3S_TRANS_INPUT_0 = 0U,          ///< No operation.
    EMU3S_TRANS_INPUT_1 = 2U,          ///< Electrical angle source select.
    EMU3S_TRANS_INPUT_2 = 4U,          ///< Motor current value calculation.
    EMU3S_TRANS_INPUT_3 = 6U,          ///< dq axis current conversion.
} emu3s_input_ip_block_transition_t;

typedef enum e_emu3s_pi_control_ip_block_transition
{
    EMU3S_TRANS_PI_0 = 0U,             ///< No operation.
    EMU3S_TRANS_PI_1 = 2U,             ///< Pi control.
} emu3s_pi_control_ip_block_transition_t;

typedef enum e_emu3s_pwm_ip_block_transition
{
    EMU3S_TRANS_PWM_0  = 0U,           ///< No operation.
    EMU3S_TRANS_PWM_1  = 2U,           ///< dq-axis voltage correction (non-interference control).
    EMU3S_TRANS_PWM_2  = 4U,           ///< Electrical angle offset processing.
    EMU3S_TRANS_PWM_3  = 6U,           ///< 2-phase-to-3-phase conversion.
    EMU3S_TRANS_PWM_4  = 8U,           ///< PWM modulation.
    EMU3S_TRANS_PWM_5  = 10U,          ///< Duty cycle calculation.
    EMU3S_TRANS_PWM_6  = 12U,          ///< Offset addition.
    EMU3S_TRANS_PWM_7  = 14U,          ///< Limit processing.
    EMU3S_TRANS_PWM_8  = 16U,          ///< PWM value calculation.
    EMU3S_TRANS_PWM_9  = 18U,          ///< Dead time compensation.
    EMU3S_TRANS_PWM_10 = 20U,          ///< PWM value limit processing.
} emu3s_pwm_ip_block_transition_t;

/** Transition block configurations */
typedef struct st_emu3s_ip_block_transition
{
    emu3s_input_ip_block_transition_t      input_block; ///< Input IP block.
    emu3s_pi_control_ip_block_transition_t pi_block;    ///< PI control IP block.
    emu3s_pwm_ip_block_transition_t        pwm_block;   ///< PWM IP block.
    uint8_t reserved;                                   ///< Padding.
} emu3s_ip_block_transition_t;

/** EMU3S Active IP determination (EMU3nFSMSTGRPA[17:16]) */
typedef enum e_emu3s_ip_active
{
    EMU3S_IP_ACTIVE_NONE  = 0x0U,      ///< All IPs are in IDLE
    EMU3S_IP_ACTIVE_INPUT = 0x1U,      ///< Input IP is running
    EMU3S_IP_ACTIVE_PI    = 0x2U,      ///< PI control IP is running
    EMU3S_IP_ACTIVE_PWM   = 0x3U,      ///< PWM IP is running
} emu3s_ip_active_t;

/** EMU3S WAIT state flag (EMU3nFSMSTGRPA[8]) */
typedef enum e_emu3s_ip_wait_state
{
    EMU3S_IP_NOT_WAIT = 0U,            ///< Not in WAIT state (IDLE or BUSY)
    EMU3S_IP_WAIT     = 1U,            ///< In WAIT state
} emu3s_ip_wait_state_t;

/** EMU3S BUSY state flag (EMU3nFSMSTGRPA[0]) */
typedef enum e_emu3s_ip_busy_state
{
    EMU3S_IP_NOT_BUSY = 0U,            ///< Not in BUSY state (IDLE or WAIT)
    EMU3S_IP_BUSY     = 1U,            ///< In BUSY state
} emu3s_ip_busy_state_t;

/** EMU3S IP status structure (from EMU3nFSMSTGRPA register) */
typedef struct st_emu3s_ip_status
{
    emu3s_ip_active_t     active_ip;   ///< Active IP determination (which IP is currently running)
    emu3s_ip_wait_state_t wait_state;  ///< WAIT state flag
    emu3s_ip_busy_state_t busy_state;  ///< BUSY state flag
} emu3s_ip_status_t;

/** IP completed */
typedef enum e_emu3s_ip_completed
{
    EMU3S_COMPLETED_NONE       = 0U,   ///< None
    EMU3S_COMPLETED_INPUT_IP   = 1U,   ///< Input IP
    EMU3S_COMPLETED_PI_CONTROL = 2U,   ///< PI control IP
    EMU3S_COMPLETED_PWM_IP     = 3U,   ///< PWM IP
} emu3s_ip_completed_t;

/** EMU3S H/W Arithmetic Block Completion Status (from EMU3nFUNCFINGRPA) */
typedef struct st_emu3s_hw_block_completion_status
{
    emu3s_ip_completed_t   completed_ip;    ///< IP whose state changed to IDLE/WAIT after completion
    emu3s_func_completed_t completed_block; ///< Completed H/W arithmetic block
} emu3s_hw_block_completion_status_t;

/** EMU3S Overall Operation Status */
typedef struct st_emu3s_operation_status
{
    emu3s_ip_status_t ip;                        ///< Function IP status (from EMU3nFSMSTGRPA)
    emu3s_hw_block_completion_status_t hw_block; ///< Hardware arithmetic block completion status (from EMU3nFUNCFINGRPA)
} emu3s_operation_status_t;

/**********************************************************************************************************************/
/***********************************************General infomations****************************************************/
/**********************************************************************************************************************/

/** EMU3S active flag. */
typedef struct e_emu3s_status
{
    emu3s_state_t state;
} emu3s_status_t;

/** EMU3S PI data structure. */
typedef struct st_emu3s_pi_params
{
    float d_axis_kp0;                  ///< d-axis proportional gain 0.
    float d_axis_kp;                   ///< d-axis proportional gain.
    float d_axis_ki;                   ///< d-axis integral gain.
    float q_axis_kp0;                  ///< q-axis proportional gain 0.
    float q_axis_kp;                   ///< q-axis proportional gain.
    float q_axis_ki;                   ///< q-axis integral gain.

    uint32_t d_axis_max_integral;      ///< d-axis max integral value.
    uint32_t q_axis_max_integral;      ///< q-axis max integral value.
    uint32_t d_axis_max_voltage;       ///< Max Vd voltage command value.
    uint32_t q_axis_max_voltage;       ///< Max Vq voltage command value.
} emu3s_pi_params_t;

/** EMU3S information structure to store various information for an EMU3S resource. */
typedef struct st_emu3s_info
{
    float iu_fb;                                          ///< U phase current feedback.
    float iv_fb;                                          ///< V phase current feedback.
    float iw_fb;                                          ///< W phase current feedback.

    float id_fb;                                          ///< d-axis current feedback.
    float iq_fb;                                          ///< q-axis current feedback.
    float id_filt_fb;                                     ///< d-axis current feedback after using IIR filter.
    float iq_filt_fb;                                     ///< q-axis current feedback after using IIR filter.

    float u_voltage;                                      ///< U phase voltage.
    float v_voltage;                                      ///< V phase voltage.
    float w_voltage;                                      ///< W phase voltage.
    float vd_reference;                                   ///< d-axis reference voltage.
    float vq_reference;                                   ///< q-axis reference voltage.

    uint16_t theta_e;                                     ///< Electrical angle value.
    uint32_t angle_cnt_per_rev;                           ///< Angle count per a mechanical revolution.
    emu3s_pwm_compare_value_select_t compare_output_mode; ///< Compare value output mode.
    uint32_t u_duty_count_hw;                             ///< Duty cycle count of phase U output from PWM IP.
    uint32_t v_duty_count_hw;                             ///< Duty cycle count of phase V output from PWM IP.
    uint32_t w_duty_count_hw;                             ///< Duty cycle count of phase W output from PWM IP.
    uint32_t u_duty_count_sw;                             ///< Duty cycle count of phase U output from software input.
    uint32_t v_duty_count_sw;                             ///< Duty cycle count of phase V output from software input.
    uint32_t w_duty_count_sw;                             ///< Duty cycle count of phase W output from software input.

    emu3s_pi_params_t * p_pi_params;                      ///< PI controller parameters
} emu3s_info_t;

/** Counter skip startup trigger. */
typedef struct st_emu3s_ip_skip_status
{
    uint8_t pwm_trg;                   ///< PWM trigger counter
    uint8_t pi_trg;                    ///< PI control trigger counter.
    uint8_t input_trg;                 ///< Input trigger counter.
    uint8_t ad_trg;                    ///< A/D startup trigger counter.
} emu3s_ip_skip_status_t;

/** EMU3S current data. */
typedef struct st_emu3s_current_get
{
    float f_iu_ad;                     ///< U phase current [A].
    float f_iv_ad;                     ///< V phase current [A].
    float f_iw_ad;                     ///< W phase current [A].

    float f_id_ad;                     ///< d-axis current after Clarke-Park conversion [A].
    float f_iq_ad;                     ///< q-axis current after Clarke-Park conversion [A].
} emu3s_current_get_t;

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/** EMU3S Callback parameter definition. */
typedef struct st_emu3s_callback_args
{
    emu3s_event_t          interrupt_event;    ///< Interrupt event code.
    emu3s_err_t            error_event;        ///< Error event code.
    emu3s_overflow_err_t   overflow_detection; ///< Overflow error event code.
    emu3s_zero_div_err_t   zero_div_detection; ///< Zero devision error event code.
    emu3s_ip3_event_t      ip3_event;          ///< IP3 interrupt event code.
    emu3s_ad_start_event_t ad_trig_event;      ///< A/D startup trigger event code.
    void const           * p_context;          ///< Context provided to user during callback.
} emu3s_callback_args_t;

/** EMU3S Interrupt Configuration. */
typedef struct st_emu3s_interrupt_cfg
{
    /** EMU3S generic configuration. */
    uint8_t   cycle_end_ipl;                             ///< Cycle end interrupt priority.
    IRQn_Type cycle_end_irq;                             ///< Cycle end interrupt.

    /** Configuration for EMU3S Event processing. */
    void (* p_callback)(emu3s_callback_args_t * p_args); ///< Pointer to callback function.
    void const * p_context;                              ///< User defined context passed into callback function.
} emu3s_interrupt_cfg_t;

/** EMU3S Unit Source. */
typedef enum e_emu3s_unit_source
{
    EMU3S_UNIT0 = 0,
    EMU3S_UNIT1 = 1
} emu3s_unit_source_t;

/** EMU3S Configuration. */
typedef struct st_emu3s_cfg
{
    emu3s_unit_source_t unit;                ///< EMU3S unit configured.

    /** EMU3S interrupt source 0..7. */
    emu3s_interrupt_cfg_t * p_interrupt_cfg; ///< EMU3S interrupt source 0..7 configuration.

    /** Pointer to EMU3S peripheral specific configuration. */
    void const * p_extend;                   ///< EMU3S hardware dependent configuration.
} emu3s_cfg_t;

/** EMU3S control block. Allocate an instance specific control block to pass into the EMU3S API calls. */
typedef void emu3s_ctrl_t;

/** Shared Interface definition for EMU3S. */
typedef struct st_emu3s_api
{
    /** Initializes the EMU3S module instance.
     *
     * @param[in]      p_ctrl   Pointer to EMU3S instance.
     * @param[in]      p_cfg    Pointer to EMU3S configuration structure.
     */
    fsp_err_t (* open)(emu3s_ctrl_t * const p_ctrl, emu3s_cfg_t const * const p_cfg);

    /** Close module EMU3S. Set control register to reset mode.
     *
     * @param[in] p_ctrl   Pointer to EMU3S instance.
     */
    fsp_err_t (* close)(emu3s_ctrl_t * const p_ctrl);

    /** Start module EMU3S. Start the operation of EMU3S module.
     *
     * @param[in]   p_ctrl      Pointer to EMU3S instance.
     */
    fsp_err_t (* start)(emu3s_ctrl_t * const p_ctrl);

    /** Stop module EMU3S. Stop the operation of EMU3S module.
     *
     * @param[in]   p_ctrl      Pointer to EMU3S instance.
     */
    fsp_err_t (* stop)(emu3s_ctrl_t * const p_ctrl);

    /**
     * Updates the user callback with the option to provide memory for the callback argument structure.
     *
     * @param[in] p_ctrl                     Pointer to EMU3S instance.
     * @param[in] interrupt_line             The target interrupt source.
     * @param[in] p_callback                 The callback function.
     * @param[in] p_context                  The context of the callback function.
     * @param[in] p_callback_memory          The callback memory of the callback function.
     */
    fsp_err_t (* callbackSet)(emu3s_ctrl_t * const p_ctrl, emu3s_hw_core_interrupt_src_t interrupt_line,
                              void (* p_callback)(emu3s_callback_args_t * p_arg), void const * const p_context,
                              emu3s_callback_args_t * const p_callback_memory);

    /** Get status of module EMU3S.
     *
     * @param[in]   p_ctrl     Pointer to EMU3S instance.
     * @param[out]  p_status   Pointer to store EMU3S status.
     */
    fsp_err_t (* statusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_status_t * const p_status);

    /** Get EMU3S error status.
     *
     * @param[in]   p_ctrl     Pointer to EMU3S instance.
     * @param[out]  p_status   Pointer to store error status.
     */
    fsp_err_t (* errStatusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_err_status_t * const p_status);

    /** Get EMU3S information.
     *
     * @param[in]   p_ctrl     Pointer to EMU3S instance.
     * @param[out]  p_info     Pointer to store EMU3S information.
     */
    fsp_err_t (* infoGet)(emu3s_ctrl_t * const p_ctrl, emu3s_info_t * const p_info);

    /** Get number of skip startup trigger.
     *
     * @param[in]   p_ctrl     Pointer to EMU3S instance.
     * @param[out]  p_status   Pointer to structure to store counter values.
     */
    fsp_err_t (* ipSkipStatusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip_skip_status_t * p_status);

    /** Disable an interrupt source in an interrupt line.
     *
     * @param[in] p_ctrl                     Pointer to EMU3S instance.
     * @param[in] interrupt_line             The target interrupt line to disable.
     * @param[in] source                     The target interrupt source to disable.
     */
    fsp_err_t (* disableInterrupt)(emu3s_ctrl_t * const p_ctrl, emu3s_hw_core_interrupt_src_t interrupt_line,
                                   emu3s_interrupt_event_t source);

    /** Enable an interrupt source in an interrupt line.
     *
     * @param[in] p_ctrl                     Pointer to EMU3S instance.
     * @param[in] interrupt_line             The target interrupt line to enable.
     * @param[in] source                     The target interrupt source to enable.
     */
    fsp_err_t (* enableInterrupt)(emu3s_ctrl_t * const p_ctrl, emu3s_hw_core_interrupt_src_t interrupt_line,
                                  emu3s_interrupt_event_t source);

    /** Disable an error source in an error line.
     *
     * @param[in] p_ctrl                     Pointer to EMU3S instance.
     * @param[in] error_line                 The target error line to disable.
     * @param[in] source                     The target error source to disable.
     */
    fsp_err_t (* disableErrDetection)(emu3s_ctrl_t * const p_ctrl, emu3s_hw_core_error_src_t error_line,
                                      emu3s_error_event_t source);

    /** Enable an error source in an error line.
     *
     * @param[in] p_ctrl                     Pointer to EMU3S instance.
     * @param[in] error_line                 The target error line to enable.
     * @param[in] source                     The target error source to enable.
     */
    fsp_err_t (* enableErrDetection)(emu3s_ctrl_t * const p_ctrl, emu3s_hw_core_error_src_t error_line,
                                     emu3s_error_event_t source);

    /** Set ADC and RDC input channel.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] adc_input       ADC channel selection.
     * @param[in] rdc_input       RDC channel selection.
     */
    fsp_err_t (* inputSelectionSet)(emu3s_ctrl_t * const p_ctrl, emu3s_adc_input_t adc_input,
                                    emu3s_rdc_input_t rdc_input);

    /** Get output current values of Input IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[out] p_current      Pointer to store EMU3S current values.
     */
    fsp_err_t (* inputCurrentGet)(emu3s_ctrl_t * const p_ctrl, emu3s_current_get_t * const p_current);

    /** Set A/D correction values for Input IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in]  f_offset_iu             A/D offset value to applied to EMU3nAD2OFS.
     * @param[in]  f_offset_iv             A/D offset value to applied to EMU3nAD0OFS.
     * @param[in]  f_offset_iw             A/D offset value to applied to EMU3nAD1OFS.
     */
    fsp_err_t (* inputCurrentOffsetSet)(emu3s_ctrl_t * const p_ctrl, int16_t s2_offset_iu, int16_t s2_offset_iv,
                                        int16_t s2_offset_iw);

    /** Set multiplication coefficient for 3-phase current values.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] f_curr_gain     Multiplication coefficient to be applied to each of the 3-phase current values
     *                            (-32768 to 32767.9999847412).
     */
    fsp_err_t (* inputCurrentConvGainSet)(emu3s_ctrl_t * const p_ctrl, float f_curr_gain);

    /** Selects the electrical angle to be used by the Input IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] mode            Type of angle input as software input or hardware input.
     */
    fsp_err_t (* inputAngleDataSelect)(emu3s_ctrl_t * const p_ctrl, emu3s_input_ip_elec_angle_input_t mode);

    /** Set Input IP electrical angle software values.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] f_angle         Electrical angle.
     */
    fsp_err_t (* inputSwAngleSet)(emu3s_ctrl_t * const p_ctrl, float f_angle);

    /** Set the electrical angle offset value for Input IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] angle_offset    The offset value to be applied to the electrical angle (raw count, 0 - 4095).
     */
    fsp_err_t (* inputElecAngleOffsetSet)(emu3s_ctrl_t * const p_ctrl, uint16_t angle_offset);

    /** Set resolver angle software input value for Angle Generation IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] angle           Input value of resolver angle (0 - 4095).
     */
    fsp_err_t (* angGenRslvSWAngleSet)(emu3s_ctrl_t * const p_ctrl, uint16_t angle);

    /** Set resolver angle offset value for Angle Generation IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] offset          Input value of resolver angle offset (-2048 ... +2047).
     */
    fsp_err_t (* angGenRslvAngleOffsetSet)(emu3s_ctrl_t * const p_ctrl, int16_t offset);

    /** Angle data source select.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] src             Angle information select value.
     */
    fsp_err_t (* angleGenDataSelect)(emu3s_ctrl_t * const p_ctrl, emu3s_angle_info_select_t src);

    /** Angle comparison value setting.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] cmp0_val        Angle comparison value.
     */
    fsp_err_t (* angleCmp0Set)(emu3s_ctrl_t * const p_ctrl, uint16_t cmp0_val);

    /** Set resolver angle value from Angle Generation IP.
     *
     * @param[in]  p_ctrl          Pointer to EMU3S instance.
     * @param[out] p_angle         Pointer to contain resolver angle value.
     */
    fsp_err_t (* angleGenDataGet)(emu3s_ctrl_t * const p_ctrl, emu3s_angle_gen_data_get_t * p_angle);

    /** Angle comparison correction value setting.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] cmp0_corr_val   Angle comparison correction value.
     */
    fsp_err_t (* angleCmp0CorrSet)(emu3s_ctrl_t * const p_ctrl, uint8_t cmp0_corr_val);

    /** Update id, iq setpoint value for PI Control IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] id_cmd          User's d-axis input current.
     * @param[in] iq_cmd          User's q-axis input current.
     */
    fsp_err_t (* piCurrentRefSet)(emu3s_ctrl_t * const p_ctrl, float const id_cmd, float const iq_cmd);

    /** Set Kp, Ki and Vd_max, Vq_max for PI Control IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] p_pi_param      Pointer to struct that stores PI Gains (in float), PI Limits (in float)
     *                            and Vdmax (V), Vqmax (V).
     */
    fsp_err_t (* piUpdateGainAndLimits)(emu3s_ctrl_t * const p_ctrl, emu3s_pi_params_t * const p_pi_param);

    /** Select source to reflect value of Vd, Vq.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] vd_mode         Select the input value for vd is from software or hardware.
     * @param[in] vq_mode         Select the input value for vq is from software or hardware.
     */
    fsp_err_t (* piVdVqModeSet)(emu3s_ctrl_t * const p_ctrl, emu3s_integral_value_t vd_mode,
                                emu3s_integral_value_t vq_mode);

    /** Set Vd, Vq using software input value.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] vd_val          Input value from Software (mV).
     * @param[in] vq_val          Input value from Software (mV).
     */
    fsp_err_t (* piSwVdVqSet)(emu3s_ctrl_t * const p_ctrl, float vd_val, float vq_val);

    /** Set angular speed for vector control algorithm.
     *
     * @param[in] p_ctrl                Pointer to EMU3S instance.
     * @param[in] speed_reference_rad   Value of angular speed to set.
     */
    fsp_err_t (* pwmSwAngularSpeedSet)(emu3s_ctrl_t * const p_ctrl, float speed_reference_rad);

    /** Get mechanical angular speed.
     *
     * @param[in]  p_ctrl          Pointer to EMU3S instance.
     * @param[out] p_speed_rad     Pointer to store speed value.
     */
    fsp_err_t (* pwmAngularSpeedGet)(emu3s_ctrl_t * const p_ctrl, float * p_speed_rad);

    /** Updates the PWM duty cycle to output to TSG3 using SW input value.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] f_duty_u        The duty cycle of Phase-U (0.0 - 1.0).
     * @param[in] f_duty_v        The duty cycle of Phase-V (0.0 - 1.0).
     * @param[in] f_duty_w        The duty cycle of Phase-W (0.0 - 1.0).
     */
    fsp_err_t (* pwmSwDutyCycleSet)(emu3s_ctrl_t * const p_ctrl, float f_duty_u, float f_duty_v, float f_duty_w);

    /** Selects the output to the TSG3.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] mode            Mode select is either from software input value or from PWM IP.
     */
    fsp_err_t (* pwmOutputModeSet)(emu3s_ctrl_t * const p_ctrl, emu3s_pwm_compare_value_select_t mode);

    /** PWM IP data software transfer to TSG3 trigger.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     */
    fsp_err_t (* pwmSwDataTransfer)(emu3s_ctrl_t * const p_ctrl);

    /** PWM IP control set non-interference control.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] mode            Decoupling mode.
     */
    fsp_err_t (* pwmDecplModeSet)(emu3s_ctrl_t * const p_ctrl, emu3s_decoupling_control_select_t mode);

    /** Select the input source for electrical angle used in PWM IP.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] mode            Input source for electrical angle used in PWM IP.
     */
    fsp_err_t (* pwmElecAngleSelect)(emu3s_ctrl_t * const p_ctrl, emu3s_pwm_ip_elec_angle_select_t mode);

    /** Set PWM IP electrical angle software input.
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] angle           Software input value of the electrical angle to be applied to the PWM IP (0 - 4095).
     */
    fsp_err_t (* pwmSwElecAngleSet)(emu3s_ctrl_t * const p_ctrl, uint16_t angle);

    /** Sets the startup sequence for a specific EMU3S arithmetic block (when IP in IDLE state).
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] ip              Target IP (Input, PI Control, or PWM).
     * @param[in] startup_mode    Software startup enable or disable.
     * @param[in] block_enable    Specifies whether to enable block selection for startup.
     * @param[in] ip_block        Arithmetic block to configure.
     */
    fsp_err_t (* idleBlockStartupSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip_idle_state_select_t ip,
                                      emu3s_sw_startup_select_t startup_mode, emu3s_specify_block_enable_t block_enable,
                                      emu3s_ip_idle_block_t ip_block);

    /** Sets the startup sequence for a specific EMU3S arithmetic block (when IP in WAIT state).
     *
     * @param[in] p_ctrl          Pointer to EMU3S instance.
     * @param[in] ip              Target IP (Input, PI Control, or PWM).
     * @param[in] ip_block        Arithmetic block to configure.
     */
    fsp_err_t (* waitBlockStartupSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip_wait_state_select_t ip,
                                      emu3s_ip_wait_block_t ip_block);

    /** Sets the transition mode for a specific EMU3S arithmetic block.
     *
     * @param[in] p_ctrl            Pointer to EMU3S instance.
     * @param[in] ip                Target IP (Input, PI Control, or PWM).
     * @param[in] ip_block          Arithmetic block to configure.
     * @param[in] transition_mode   Transition mode to apply to the selected arithmetic block.
     */
    fsp_err_t (* blockTransitionSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip_trans_select_t ip,
                                     emu3s_ip_block_transition_t ip_block, emu3s_block_transition_t transition_mode);

    /** Gets the current operation status of EMU3S arithmetic blocks and IPs.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[out] p_status         Pointer to a structure where the operation status will be stored.
     */
    fsp_err_t (* blockOperationStatusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_operation_status_t * const p_status);

    /** IIR Filter reset delay register value.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* iirResetDelayValues)(emu3s_ctrl_t * const p_ctrl);

    /** IIR Filter get data output value.
     *
     * @param[in]   p_ctrl           Pointer to EMU3S instance.
     * @param[out]  p_data_out       Store IIR Filter output data.
     */
    fsp_err_t (* iirOutputGet)(emu3s_ctrl_t * const p_ctrl, emu3s_iir_data_get_t * const p_data_out);

    /** Software startup trigger for specific IIR Filter channel.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  startup_channel  IIR Filter channel to startup.
     * @param[in]  startup_option   Startup option to apply.
     */
    fsp_err_t (* iirSwStart)(emu3s_ctrl_t * const p_ctrl, emu3s_iir_filter_channel_t startup_channel,
                             emu3s_iir_filter_software_startup_option_t startup_option);

    /** IIR Filter reload coefficient value for specific channel.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  reload_channel   Channel to reload coefficient.
     * @param[in]  reload_option    Reload option to apply.
     */
    fsp_err_t (* iirCoeffReload)(emu3s_ctrl_t * const p_ctrl, emu3s_iir_filter_channel_t reload_channel,
                                 emu3s_iir_filter_reload_option_t reload_option);

    /** IIR Filter input software data for specific channel.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  input_channel    Channel to input software filter value.
     * @param[in]  input_value      Input value to apply into input software data register.
     */
    fsp_err_t (* iirSwDataSet)(emu3s_ctrl_t * const p_ctrl, emu3s_iir_filter_channel_t input_channel,
                               int32_t input_value);

    /** Set coefficients value for specific channel of IIR Filter.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  input_channel    Channel to input coefficient value.
     * @param[in]  p_iir_param      Pointer to struct that stores feedforward and feedback coefficients of IIR Filter.
     */
    fsp_err_t (* iirUpdateCoeffValue)(emu3s_ctrl_t * const p_ctrl, emu3s_iir_filter_channel_t input_channel,
                                      emu3s_iir_params_t * const p_iir_param);

    /** Start EMU3S Resolver Angle Measurement Timer counter.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* rslvTimerStart)(emu3s_ctrl_t * const p_ctrl);

    /** Stop EMU3S Resolver Angle Measurement Timer counter.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* rslvTimerStop)(emu3s_ctrl_t * const p_ctrl);

    /** Reset EMU3S Resolver Angle Measurement Timer counter.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* rslvTimerReset)(emu3s_ctrl_t * const p_ctrl);

    /** Trigger software to capture value of EMU3S Resolver Angle Measurement Timer counter.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* rslvTimerSwCapTrigger)(emu3s_ctrl_t * const p_ctrl);

    /** Get EMU3S Resolver Angle Measurement Timer status.
     *
     * @param[in]   p_ctrl           Pointer to EMU3S instance.
     * @param[out]  p_status         Pointer to hold status of resolver angle measurement timer.
     */
    fsp_err_t (* rslvTimerStatusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_rslv_status_t * p_status);

    /** Change interval capture of EMU3S Resolver Angle Measurement Timer.
     *
     * @param[in]  p_ctrl                           Pointer to EMU3S instance.
     * @param[in]  capture_interval_setting         Timer capture setting.
     */
    fsp_err_t (* rslvTimerChangeIntervalSetting)(emu3s_ctrl_t * const                p_ctrl,
                                                 emu3s_resolver_timer_interval_cfg_t capture_interval_setting);

    /** Get EMU3S Verification Buffers state.
     *
     * @param[in]   p_ctrl           Pointer to EMU3S instance.
     * @param[out]  p_state          Pointer to hold state of buffering process of verification buffers.
     */
    fsp_err_t (* verifbufStatusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_buffering_status_t * p_state);

    /** Configure buffering type of Verification Buffers.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  buffering_type   Buffering type of verification buffers.
     */
    fsp_err_t (* verifbufTypeConfig)(emu3s_ctrl_t * const p_ctrl, emu3s_buffering_type_t buffering_type);

    /** Select timing option to enable or disable buffering process of Verification Buffers.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  timing_event     Event to trigger buffering process of verification buffers.
     * @param[in]  buffering_option Option select to enable or disable buffering process.
     */
    fsp_err_t (* verifbufTimingSelect)(emu3s_ctrl_t * const p_ctrl, emu3s_buffering_timing_event_t timing_event,
                                       emu3s_buffering_option_t buffering_option);

    /** Software trigger for data buffering process of EMU3S Verification Buffers.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* verifbufSwEnable)(emu3s_ctrl_t * const p_ctrl);

    /** Get register data buffered by EMU3S Verification Buffers.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     * @param[in]  p_buffered_data  Pointer to hold data buffered by verification buffers.
     */
    fsp_err_t (* verifbufDataGet)(emu3s_ctrl_t * const p_ctrl, emu3s_buffered_data_t * p_buffered_data);

    /** Enable EMU3S Memory Write Interface.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* memwwriteEnable)(emu3s_ctrl_t * const p_ctrl);

    /** Disable EMU3S Memory Write Interface.
     *
     * @param[in]  p_ctrl           Pointer to EMU3S instance.
     */
    fsp_err_t (* memwwriteDisable)(emu3s_ctrl_t * const p_ctrl);

    /** Get EMU3S Memory Write Interface status.
     *
     * @param[in]    p_ctrl           Pointer to EMU3S instance.
     * @param[out]   p_status         Pointer to hold status of memory write interface.
     */
    fsp_err_t (* memwriteStatusGet)(emu3s_ctrl_t * const p_ctrl, emu3s_memory_write_status_t * p_status);

    /** Get single data block written by Memory Write Interface.
     *
     * @param[in]    p_ctrl           Pointer to EMU3S instance.
     * @param[in]    write_area       Specific sampling area to read data.
     * @param[in]    mem_sample_index Index of block data to read.
     * @param[out]   p_written_data   Pointer to hold data written by memory write interface.
     */
    fsp_err_t (* memwriteDataGet)(emu3s_ctrl_t * const p_ctrl, emu3s_memory_write_area_t write_area,
                                  uint16_t mem_sample_index, emu3s_memory_write_data_t * p_written_data);

    /** Rectangle IP control setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     * @param[in]    rect_ctrl       Specific rotation, switching instruction, angle cmp0 source
     *                               and batch rectangle source.
     */
    fsp_err_t (* rectCtrlSet)(emu3s_ctrl_t * const p_ctrl, emu3s_rectangle_control_t rect_ctrl);

    /** Software pattern output setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     * @param[in]    pattern         Output pattern value to TSG3.
     */
    fsp_err_t (* rectSwPatternSet)(emu3s_ctrl_t * const p_ctrl, emu3s_rect_pattern_t pattern);

    /** Hardware pattern output setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     * @param[in]    pattern_table   Output pattern value to TSG3.
     */
    fsp_err_t (* rectPatternSet)(emu3s_ctrl_t * const p_ctrl, emu3s_rect_pattern_table_t pattern_table);

    /** Switching instruction software input setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     * @param[in]    sw_instr        Switching instruction value.
     */
    fsp_err_t (* rectSwSwitchInstrSet)(emu3s_ctrl_t * const p_ctrl, emu3s_switch_instrucion_t sw_instr);

    /** Angle comparison correction value setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     * @param[in]    cmp0_corr_val   Angle comparison correction value.
     */
    fsp_err_t (* rectCmp0CorrSet)(emu3s_ctrl_t * const p_ctrl, int16_t cmp0_corr_val);

    /** Rectangle wave output mode setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     * @param[in]    mode            Rectangle wave output mode.
     */
    fsp_err_t (* rectOutputModeSet)(emu3s_ctrl_t * const p_ctrl, emu3s_rectangle_control_mode_t mode);

    /** Start the Independent Rectangle IP3.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     */
    fsp_err_t (* ip3Start)(emu3s_ctrl_t * const p_ctrl);

    /** Stop the Independent Rectangle IP3.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     */
    fsp_err_t (* ip3Stop)(emu3s_ctrl_t * const p_ctrl);

    /** Disable zone transition detection if the rotation direction is opposite to the RDI setting.
     *
     * @param[in]    p_ctrl          Pointer to EMU3S instance.
     */
    fsp_err_t (* ip3InvTransDetectDisable)(emu3s_ctrl_t * const p_ctrl);

    /** Set rotation direction.
     *
     * @param[in] p_ctrl                            Pointer to EMU3S instance.
     * @param[in] direction                         IP3 rotation direction.
     */
    fsp_err_t (* ip3DirectionSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_direction_t direction);

    /** Configure output interrupt signals for IP3.
     *
     * @param[in] p_ctrl                            Pointer to EMU3S instance.
     * @param[in] phase                             IP3 phase or zone selection.
     * @param[in] p_zone                            Pointer to the IP3 zone configuration for interrupt signal.
     */
    fsp_err_t (* ip3InterruptSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_phase_t phase,
                                  emu3s_ip3_zone_cfg_t const * p_zone);

    /** Configure A/D coversion trigger output signals for IP3.
     *
     * @param[in] p_ctrl                            Pointer to EMU3S instance.
     * @param[in] phase                             IP3 phase or zone selection.
     * @param[in] p_zone                            Pointer to the IP3 zone configuration
     *                                              for AD conversion start trigger.
     */
    fsp_err_t (* ip3ADConvTriggerSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_phase_t phase,
                                      emu3s_ip3_zone_cfg_t const * p_zone);

    /** Sets offset values for IP3 phase and common offset.
     *
     * @param[in]  p_ctrl   Pointer to EMU3S instance.
     * @param[in]  p_offset Pointer to offset configuration structure.
     */
    fsp_err_t (* ip3OffsetSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_offset_cfg_t const * p_offset);

    /** Configure compare value and ouput pattern for IP3.
     *
     * @param[in] p_ctrl                            Pointer to EMU3S instance.
     * @param[in] phase                             IP3 phase or zone selection.
     * @param[in] p_table                           Pointer to IP3 compare table entry
     *                                              (compare value and output pattern).
     */
    fsp_err_t (* ip3CompareValueSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_phase_t phase,
                                     emu3s_ip3_cmp_table_t const * p_table);

    /** Get compare value and pattern of IP3.
     *
     * @param[in]  p_ctrl                            Pointer to EMU3S instance.
     * @param[in]  phase                             IP3 phase or zone selection.
     * @param[out] p_table                           Pointer to IP3 compare table
     *                                               (compare value and output pattern).
     */
    fsp_err_t (* ip3CompareValueGet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_phase_t phase,
                                     emu3s_ip3_cmp_table_t * p_table);

    /** Configure valid zone for IP3.
     *
     * @param[in] p_ctrl                            Pointer to EMU3S instance.
     * @param[in] p_zone                            Pointer to IP3 valid zone configuration.
     */
    fsp_err_t (* ip3ValidZoneSet)(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_valid_zone_t const * p_zone);

    /** Generate an IP3 reflection trigger.
     *
     * @param[in] p_ctrl                            Pointer to EMU3S instance.
     */
    fsp_err_t (* ip3ReflectTrigger)(emu3s_ctrl_t * const p_ctrl);

    /** Write data to handshake registers.
     *
     * @param[in] p_ctrl                    Pointer to EMU3S instance.
     * @param[in] set_id                    Set index (0->5).
     * @param[in] slot_id                   Slot index (0->3).
     * @param[in] data                      Written value.
     */
    fsp_err_t (* handshakeDataSet)(emu3s_ctrl_t * const p_ctrl, emu3s_handshake_set_t set_id,
                                   emu3s_handshake_slot_t slot_id, uint16_t data);

    /** Trigger transfer to write/read data to/from buffer.
     *
     * @param[in] p_ctrl                     Pointer to EMU3S instance.
     * @param[in] set_id                     Set index (0->5).
     * @param[in] trigger_type               Type of trigger transfer.
     */
    fsp_err_t (* handshakeTrigger)(emu3s_ctrl_t * const p_ctrl, emu3s_handshake_set_t set_id,
                                   emu3s_handshake_trigger_type_t trigger_type);

    /** Rectangle wave output mode setting.
     *
     * @param[in]  p_ctrl                    Pointer to EMU3S instance.
     * @param[in]  set_id                    Set index (0->5).
     * @param[in]  slot_id                   Slot index (0->3).
     * @param[out] p_data                    Pointer to read data.
     */
    fsp_err_t (* handshakeDataGet)(emu3s_ctrl_t * const p_ctrl, emu3s_handshake_set_t set_id,
                                   emu3s_handshake_slot_t slot_id, uint16_t * p_data);

    /** Startup specific IP by software.
     *
     * @param[in]  p_ctrl                    Pointer to EMU3S instance.
     * @param[in]  ip_start                  IP to start by software.
     */
    fsp_err_t (* swStart)(emu3s_ctrl_t * const p_ctrl, emu3s_software_startup_t ip_start);
} emu3s_api_t;

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_emu3s_instance
{
    emu3s_ctrl_t      * p_ctrl;        ///< Pointer to the control structure for this instance.
    emu3s_cfg_t const * p_cfg;         ///< Pointer to the configuration structure for this instance.
    emu3s_api_t const * p_api;         ///< Pointer to the API structure for this instance.
} emu3s_instance_t;

/** @} (end defgroup EMU3S_API) */

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_EMU3S_API_H */
