/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERF_H
#define R_ATU_TIMERF_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERF
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_atu_timerf_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
extern const timer_api_t g_timer_on_atu_timerf;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/*****************GENERAL****************/

/** Specify clock sources for the time counters (ECNTAFx, ECNTCFx). */
typedef enum e_atu_timerf_clock                          /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_CLOCK_CK0 = 0,                            ///< CKO clock.
    ATU_TIMERF_CLOCK_CK1 = 1,                            ///< CK1 clock.
    ATU_TIMERF_CLOCK_CK2 = 2,                            ///< CK2 clock.
    ATU_TIMERF_CLOCK_CK3 = 3,                            ///< CK3 clock.
    ATU_TIMERF_CLOCK_CK4 = 4,                            ///< CK4 clock.
    ATU_TIMERF_CLOCK_CK5 = 5,                            ///< CK5 clock.
} atu_timerf_clock_t;

/** Operation modes of ATU Timer F */
typedef enum e_atu_timerf_operation_mode                 /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_EDGE_COUNTING = 0,                        ///< Edge counting mode
    ATU_TIMERF_EFFECTIVE_EDGE_INTERVAL_COUNTING     = 1, ///< Effective edge interval counting mode
    ATU_TIMERF_MEASUREMENT_HIGH_LOW_INPUT           = 2, ///< Measurement high low input mode
    ATU_TIMERF_MEASUREMENT_PWM_INPUT_WAVEFORM       = 4, ///< Measurement PWM input waveform timing mode
    ATU_TIMERF_ROTATION_SPEED_PULSE_MEASUREMENT     = 5, ///< Rotation speed/pulse measurement mode
    ATU_TIMERF_UP_DOWN_EVENT_COUNT                  = 6, ///< Up/down event count mode
    ATU_TIMERF_FOUR_TIME_MULTIPLICATION_EVENT_COUNT = 7, ///< Four-time multiplication event count mode
} atu_timerf_operation_mode_t;

/** Edge select Fx */
typedef enum e_atu_timerf_edge_select                    /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_EDGE_DISABLED = 0,                        ///< Edge detection disabled
    ATU_TIMERF_RISING_EDGE   = 1,                        ///< Rising edge
    ATU_TIMERF_FALLING_EDGE  = 2,                        ///< Falling edge
    ATU_TIMERF_BOTH_EDGES    = 3,                        ///< Both edges
} atu_timerf_edge_select_t;

/** Backup saving GRAFx/GRCFx/GRDFx in BGRAFx when CDRFx is read */
typedef enum e_atu_timerf_backup_save                    /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_NOT_SAVED = 0,                            ///< Not saved
    ATU_TIMERF_SAVED     = 1,                            ///< Saved
} atu_timerf_backup_save_t;

/** Compare match Timer F */
typedef enum e_atu_timerf_compare_match                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_COMPARE_MATCH_IS_DISABLED = 0,            ///< GRDFx compare match function is disabled in PWM input waveform measurement mode.
    ATU_TIMERF_COMPARE_MATCH_IS_ENABLED  = 1,            ///< GRDFx compare match function is enabled in PWM input waveform measurement mode.
} atu_timerf_compare_match_t;

/****************************************************/

/*****************NOISE CANCELLATION****************/

/** Noise cancellation mode channel 1F */
typedef enum e_atu_timerf_noise_cancellation_mode  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_PREMATURE_TRANSITION_MODE  = 0,     ///< Premature-transition cancellation mode
    ATU_TIMERF_MINIMUM_TIME_AT_LEVEL_MODE = 1,     ///< Minimum time-at-level cancellation mode (when NCMF = 0 and NCM2Fx = 0)
    ATU_TIMERF_LEVEL_ACCUMULATION_MODE    = 2,     ///< Level accumulation cancellation mode (when NCMF = 0 and NCM2Fx = 1)
} atu_timerf_noise_cancellation_mode_t;

/** Noise canceller control */
typedef enum e_atu_timerf_noise_canceller_control  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_NOISE_CANCELLATION_IS_DISABLED = 0, ///< The noise cancellation is disabled for TIFxA and TIFxB.
    ATU_TIMERF_NOISE_CANCELLATION_IS_ENABLED  = 1, ///< The noise cancellation is enabled for TIFxA and TIFxB.
} atu_timerf_noise_canceller_control_t;

/****************************************************/

/*****************INPUT****************/
/** Event input selection enable Fx */
typedef enum e_atu_timerf_event_input_select /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_SELECT_TIFxA = 0,             ///< Selects TIFxA.
    ATU_TIMERF_SELECT_TIA   = 1,             ///< Selects the signal processed by noise cancellation of TIA.
} atu_timerf_event_input_select_t;

/** Select TIA signal processed by noise cancellation */
typedef enum e_atu_timerf_select_tia_signal  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_SIGNAL_TIA00_TIMERA = 0,      ///< Selects the signal of TIA00 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA01_TIMERA = 1,      ///< Selects the signal of TIA01 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA02_TIMERA = 2,      ///< Selects the signal of TIA02 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA03_TIMERA = 3,      ///< Selects the signal of TIA03 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA04_TIMERA = 4,      ///< Selects the signal of TIA04 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA05_TIMERA = 5,      ///< Selects the signal of TIA05 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA06_TIMERA = 6,      ///< Selects the signal of TIA06 of timer A processed by noise canceling.
    ATU_TIMERF_SIGNAL_TIA07_TIMERA = 7,      ///< Selects the signal of TIA07 of timer A processed by noise canceling.
} atu_timerf_select_tia_signal_t;

/****************************************************/

/*****************INTERRUPTS****************/

/** Overflow interrupt AFx/BFx/CFx */
typedef enum e_atu_timerf_overflow_interrupt      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_OVERFLOW_INTERRUPT_DISABLE = 0,    ///< Overflow interrupt disabled
    ATU_TIMERF_OVERFLOW_INTERRUPT_ENABLE  = 1,    ///< Overflow interrupt enabled
} atu_timerf_overflow_interrupt_t;

/** Input capture interrupt Fx */
typedef enum e_atu_timerf_input_capture_interrupt /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERF_INPUT_CAPTURE_DISABLE = 0,         ///< Interrupt by ICFFx disabled
    ATU_TIMERF_INPUT_CAPTURE_ENABLE  = 1,         ///< Interrupt by ICFFx enabled
} atu_timerf_input_capture_interrupt_t;

/****************************************************/

/* Measure value struct for ATU Timer F features */
typedef struct
{
    uint32_t edge_cnt;                                  ///< Edge count
    uint32_t off_duty_cnt;                              ///< Off duty cycle count
    uint32_t pwm_cycle;                                 ///< PWM cycle
    uint32_t timer_cnt;                                 ///< Timer count
    uint32_t bkp_off_duty_cnt;                          ///< Backup off duty cycle count
    uint32_t bkp_pwm_cycle;                             ///< Backup PWM cycle
    uint32_t bkp_timer_cnt;                             ///< Backup timer count
    uint32_t period_cnt;                                ///< Period count
    uint16_t ud_cnt;                                    ///< Up-down count
} measurement_val_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timerf_instance_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                          ///< Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                         ///< Pointer to initial configurations.
    R_ATU_TIMER_F_Type * p_reg;                         ///< Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg); ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    measurement_val_t       measure_val;                ///< Store measure value of Timer F
    void * p_context;                                   ///< Pointer to context to be passed into callback function.
} atu_timerf_instance_ctrl_t;

/** Optional ATU Timer F extension data structure. */
typedef struct st_atu_timerf_extended_cfg               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t subblock;                                   ///< Sub-block of ATU-VI block F
    atu_timerf_operation_mode_t operation_mode;         ///< Specify the operation mode for the corresponding subblocks Fx.
    atu_timerf_edge_select_t    edge_select;            ///< Specify the edge sense mode of TIFxA input or TIA00 to TIA0SBA-1 input.
    atu_timerf_clock_t          clock_source;           ///< Specify the clock sources for the time counters (ECNTAFx, ECNTCFx).
    atu_timerf_backup_save_t    backup_save;            ///< Saving GRAFx in BGRAFx when CDRFx is read

    /* Similar identifier names in this block are intentional. Each identifier
     * represents a distinct entity and is unambiguous in context. */

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    uint32_t timer_compare_match_a;                                  ///< Compare match set for GRAFx
    uint16_t timer_compare_match_b;                                  ///< Compare match set for GRBFx
    uint32_t timer_compare_match_d;                                  ///< Compare match set for GRDFx

    /* PRQA S 1710 -- */
    atu_timerf_compare_match_t           compare_match;              ///< GRDFx compare match enable
    atu_timerf_noise_cancellation_mode_t noise_cancellation_mode;    ///< Specify the operating mode of noise canceler in channel x.
    atu_timerf_noise_canceller_control_t noise_cancellation_control; ///< Noise canceler enable Fx
    atu_timerf_event_input_select_t      input_select;               ///< Event input selection enable Fx
    atu_timerf_select_tia_signal_t       select_event_signal;        ///< Selects the TIA signal when the signal processed by noise cancellation of TIA is selected by EISELEFx.
    atu_timerf_overflow_interrupt_t      overflow_interrupt_afx;     ///< Overflow interrupt enable AFx
    atu_timerf_overflow_interrupt_t      overflow_interrupt_bfx;     ///< Overflow interrupt enable BFx
    atu_timerf_overflow_interrupt_t      overflow_interrupt_cfx;     ///< Overflow interrupt enable CFx
    atu_timerf_input_capture_interrupt_t input_capture_interrupt;    ///< Input capture interrupt enable Fx
    uint16_t noise_period_count_a;                                   ///< Noise cancel time FAx
    uint16_t noise_period_count_b;                                   ///< Noise cancel time FBx
} atu_timerf_extended_cfg_t;

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERF_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERF_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERF_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERF_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERF_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_ATU_TIMERF_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_ATU_TIMERF_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERF_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERF_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERF_Read(timer_ctrl_t * const p_ctrl, measurement_val_t * value);
fsp_err_t R_ATU_TIMERF_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                       uint32_t const              compare_match_value,
                                       timer_compare_match_t const match_channel);
fsp_err_t R_ATU_TIMERF_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERF_Close(timer_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU Timer F)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERF_H */
