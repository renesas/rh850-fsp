/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERB_H
#define R_ATU_TIMERB_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERB
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu.h"
#include "bsp_api.h"
#include "r_atu_timerb_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define ATU_TIMERB_EDGE_BLOCK_NUM         (3U)
#define ATU_TIMERB_SEQUENCER_STATE_NUM    (24U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Type of Timer B count clock source. */
typedef enum e_atu_timerb_count_clock_source                               /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_COUNT_CLOCK_BUS_LINE_0 = (0x00U),                           ///< Select clock-bus line 0.
    ATU_TIMERB_COUNT_CLOCK_BUS_LINE_1 = (0x01U),                           ///< Select clock-bus line 1.
    ATU_TIMERB_COUNT_CLOCK_BUS_LINE_2 = (0x02U),                           ///< Select clock-bus line 2.
    ATU_TIMERB_COUNT_CLOCK_BUS_LINE_3 = (0x03U),                           ///< Select clock-bus line 3.
} atu_timerb_count_clock_source_t;

/** Type of Timer B edge-interval measuring block selection. */
typedef enum e_atu_timerb_edge_interval_block                              /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_EDGE_INTERVAL_BLOCK_0 = (0x00U),                            ///< Select edge-interval block 0 / external event 1_0.
    ATU_TIMERB_EDGE_INTERVAL_BLOCK_1 = (0x01U),                            ///< Select edge-interval block 1 / external event 1_1.
    ATU_TIMERB_EDGE_INTERVAL_BLOCK_2 = (0x02U),                            ///< Select edge-interval block 2 / external event 1_2.
} atu_timerb_edge_interval_block_t;

/** Type of event counter clear source for edge-interval measuring block. */
typedef enum e_atu_timerb_event_counter_clear_source                       /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_EVENT_COUNTER_CLEAR_SOURCE_EVENT_COUNTER_COMPARE = (0x00U), ///< Clear by event counter compare match.
    ATU_TIMERB_EVENT_COUNTER_CLEAR_SOURCE_AGCK1_MONITOR_COMPARE = (0x01U), ///< Clear by AGCK1 monitor compare match.
} atu_timerb_event_counter_clear_source_t;

/** Type of Timer B interval source for TCNTB2/RLDB loading. */
typedef enum e_atu_timerb_interval_source                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_INTERVAL_SOURCE_SELECTED_CAPTURE = (0x00U),                 ///< Use selected edge-interval capture value.
    ATU_TIMERB_INTERVAL_SOURCE_LOAD_REGISTER    = (0x01U),                 ///< Use manual load register value.
} atu_timerb_interval_source_t;

/** Type of CMFB6 interrupt timing. */
typedef enum e_atu_timerb_cmfb6_interrupt_timing                           /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_CMFB6_INTERRUPT_TIMING_COMPARE_MATCH = (0x00U),             ///< Generate interrupt on compare match.
    ATU_TIMERB_CMFB6_INTERRUPT_TIMING_NEXT_AGCK     = (0x01U),             ///< Generate interrupt at next AGCK input.
    ATU_TIMERB_CMFB6_INTERRUPT_TIMING_SECOND_AGCK   = (0x02U),             ///< Generate interrupt at second AGCK input.
} atu_timerb_cmfb6_interrupt_timing_t;

/** Type of B6 extended interrupt condition. */
typedef enum e_atu_timerb_b6_extended_interrupt_condition                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_B6_EXTENDED_INTERRUPT_DISABLED      = (0x00U),              ///< Disable B6 extended interrupt condition.
    ATU_TIMERB_B6_EXTENDED_INTERRUPT_CMFB6_AND_B6M = (0x01U),              ///< Generate interrupt when CMFB6 and CMFB6M conditions are met.
    ATU_TIMERB_B6_EXTENDED_INTERRUPT_CMFB6_OR_B6M  = (0x02U),              ///< Generate interrupt when CMFB6 or CMFB6M condition is met.
} atu_timerb_b6_extended_interrupt_condition_t;

/** Type of TCNTB4 stop condition and TCNTB5 clear value mode. */
typedef enum e_atu_timerb_tcntb4_tcntb5_mode                               /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_TCNTB4_TCNTB5_MODE_CLEAR_0X1000 = (0x00U),                  ///< Stop when TCNTB3 equals TCNTB4 and clear TCNTB5 to 0x00001000.
    ATU_TIMERB_TCNTB4_TCNTB5_MODE_CLEAR_0X0000 = (0x01U),                  ///< Stop when TCNTB3 minus 1 equals TCNTB4 and clear TCNTB5 to 0x00000000.
} atu_timerb_tcntb4_tcntb5_mode_t;

/** Type of TCNTB3 clear source. */
typedef enum e_atu_timerb_tcntb3_clear_source                              /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_TCNTB3_CLEAR_SOURCE_EVENT_COUNTER_COMPARE = (0x00U),        ///< Clear by event counter compare match.
    ATU_TIMERB_TCNTB3_CLEAR_SOURCE_AGCK1_MONITOR_COMPARE = (0x01U),        ///< Clear by AGCK1 monitor compare match.
    ATU_TIMERB_TCNTB3_CLEAR_SOURCE_CORRECTION_COMPARE    = (0x02U),        ///< Clear by correction counter compare match.
} atu_timerb_tcntb3_clear_source_t;

/** Type of forced correction mode. */
typedef enum e_atu_timerb_forced_correction_mode                           /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_FORCED_CORRECTION_COUNT_STOP = (0x00U),                     ///< Force TCNTB5 count stop.
    ATU_TIMERB_FORCED_CORRECTION_COUNT_UP   = (0x01U),                     ///< Force TCNTB5 count up.
} atu_timerb_forced_correction_mode_t;

/** Type of forced correction start timing. */
typedef enum e_atu_timerb_forced_correction_start_timing                   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_FORCED_CORRECTION_START_NEXT_AGCK = (0x00U),                ///< Start at the AGCK timing after TCNTB3 is written.
    ATU_TIMERB_FORCED_CORRECTION_START_IMMEDIATE = (0x01U),                ///< Start immediately when TCNTB3 is written.
} atu_timerb_forced_correction_start_timing_t;

/** Type of sequencer correction coefficient. */
typedef enum e_atu_timerb_sequencer_coefficient                            /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_SEQUENCER_COEFFICIENT_0_25 = (0x00U),                       ///< Coefficient 0.25.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_0_5  = (0x01U),                       ///< Coefficient 0.5.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_0_75 = (0x02U),                       ///< Coefficient 0.75.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_1_0  = (0x03U),                       ///< Coefficient 1.0.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_1_25 = (0x04U),                       ///< Coefficient 1.25.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_1_5  = (0x05U),                       ///< Coefficient 1.5.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_1_75 = (0x06U),                       ///< Coefficient 1.75.
    ATU_TIMERB_SEQUENCER_COEFFICIENT_2_0  = (0x07U),                       ///< Coefficient 2.0.
} atu_timerb_sequencer_coefficient_t;

/** Type of sequencer correction formula input source. */
typedef enum e_atu_timerb_sequencer_formula_input                          /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_CURRENT_CAPTURE = (0x00U),          ///< Use current capture value.
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_RECORD_1        = (0x01U),          ///< Use record value 1.
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_RECORD_2        = (0x02U),          ///< Use record value 2.
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_RECORD_3        = (0x03U),          ///< Use record value 3.
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_RECORD_4        = (0x04U),          ///< Use record value 4.
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_RECORD_5        = (0x05U),          ///< Use record value 5.
    ATU_TIMERB_SEQUENCER_FORMULA_INPUT_RECORD_6        = (0x06U),          ///< Use record value 6.
} atu_timerb_sequencer_formula_input_t;

/** Timer B event counter capture register selection. */
typedef enum e_atu_timerb_event_counter_capture                            /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1B = 0U,                              ///< ICRB30: event counter captured by Timer A event 1B.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1C,                                   ///< ICRB31: event counter captured by Timer A event 1C.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1D,                                   ///< ICRB32: event counter captured by Timer A event 1D.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1E,                                   ///< ICRB33: event counter captured by Timer A event 1E.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1F,                                   ///< ICRB34: event counter captured by Timer A event 1F.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1G,                                   ///< ICRB35: event counter captured by Timer A event 1G.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1H,                                   ///< ICRB36: event counter captured by Timer A event 1H. Not available on U2B6.
    ATU_TIMERB_EVENT_COUNTER_CAPTURE_1I,                                   ///< ICRB37: event counter captured by Timer A event 1I. Not available on U2B6.
} atu_timerb_event_counter_capture_t;

/** Timer B record backup register selection. */
typedef enum e_atu_timerb_record_backup                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERB_RECORD_BACKUP_CURRENT_CAPTURE = 0U,                         ///< RBURB0: backup of ICRB0.
    ATU_TIMERB_RECORD_BACKUP_RECORD_1,                                     ///< RBURB1: backup of RECRB1.
    ATU_TIMERB_RECORD_BACKUP_RECORD_2,                                     ///< RBURB2: backup of RECRB2.
    ATU_TIMERB_RECORD_BACKUP_RECORD_3,                                     ///< RBURB3: backup of RECRB3.
    ATU_TIMERB_RECORD_BACKUP_RECORD_4,                                     ///< RBURB4: backup of RECRB4.
    ATU_TIMERB_RECORD_BACKUP_RECORD_5,                                     ///< RBURB5: backup of RECRB5.
    ATU_TIMERB_RECORD_BACKUP_RECORD_6,                                     ///< RBURB6: backup of RECRB6.
} atu_timerb_record_backup_t;

/***********************************************************************************************************************
 * Data Structures definitions
 **********************************************************************************************************************/

/** Edge-interval measuring block configuration. */
typedef struct st_atu_timerb_edge_block_cfg                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t edge_stop_compare_value;                                                     ///< Edge stop detection compare value.
    uint8_t  multi_interval_latch_count;                                                  ///< Event count for latching accumulated interval.
    bool     event_counter_clear_enable;                                                  ///< Enable clearing of the event counter at the selected timing.
    atu_timerb_event_counter_clear_source_t event_counter_clear_source;                   ///< Select event counter clear source.
    uint8_t event_counter_clear_compare;                                                  ///< Compare value for event counter clear.
    uint8_t history_backup_event_count;                                                   ///< Event count for backing up interval history.
} atu_timerb_edge_block_cfg_t;

/** Sequencer correction state configuration. */
typedef struct st_atu_timerb_sequencer_state_cfg                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t transition_compare;                                                           ///< Compare value for sequencer state transition.
    bool    transition_enable;                                                            ///< Enable this sequencer transition.
    bool    formula_enable;                                                               ///< Enable correction formula for this state.
    bool    half_multiplication_enable;                                                   ///< Enable half multiplication in correction formula.
    atu_timerb_sequencer_coefficient_t   coefficient;                                     ///< Correction formula coefficient.
    atu_timerb_sequencer_formula_input_t crfit1;                                          ///< First correction formula input source.
    atu_timerb_sequencer_formula_input_t crfit2;                                          ///< Second correction formula input source.
} atu_timerb_sequencer_state_cfg_t;

/** TIERB interrupt enable configuration. */
typedef struct st_atu_timerb_tierb_interrupt_cfg                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    bool icfb0_enable;                                                                    ///< Enable ICFB0 interrupt.
    bool cmfb0_enable;                                                                    ///< Enable CMFB0 interrupt.
    bool cmfb1_enable;                                                                    ///< Enable CMFB1 interrupt.
    bool cmfb6_enable;                                                                    ///< Enable CMFB6 interrupt.
    bool cmfb10_enable;                                                                   ///< Enable CMFB10 interrupt.
    bool cmfb11_enable;                                                                   ///< Enable CMFB11 interrupt.
    bool cmfb12_enable;                                                                   ///< Enable CMFB12 interrupt.
    bool cmfb6m_enable;                                                                   ///< Enable CMFB6M interrupt.
    bool cmfb6e_enable;                                                                   ///< Enable CMFB6E interrupt.
} atu_timerb_tierb_interrupt_cfg_t;

/** TIER2B interrupt enable configuration. */
typedef struct st_atu_timerb_tier2b_interrupt_cfg                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    bool icf2b0_enable;                                                                   ///< Enable ICF2B0 interrupt.
    bool cmf2b0_enable;                                                                   ///< Enable CMF2B0 interrupt.
    bool cmf2b1_enable;                                                                   ///< Enable CMF2B1 interrupt.
    bool cmf2b10_enable;                                                                  ///< Enable CMF2B10 interrupt.
    bool cmf2b11_enable;                                                                  ///< Enable CMF2B11 interrupt.
    bool cmf2b12_enable;                                                                  ///< Enable CMF2B12 interrupt.
} atu_timerb_tier2b_interrupt_cfg_t;

/** Interrupt vector and priority configuration. */
typedef struct st_atu_timerb_irq_cfg                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    IRQn_Type irq;                                                                        ///< Interrupt vector.
    uint8_t   ipl;                                                                        ///< Interrupt priority.
} atu_timerb_irq_cfg_t;

/** TIERB interrupt vector and priority configuration. */
typedef struct st_atu_timerb_tierb_irq_cfg                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    atu_timerb_irq_cfg_t cmib0;                                                           ///< CMIB0 interrupt configuration.
    atu_timerb_irq_cfg_t cmib1;                                                           ///< CMIB1 interrupt configuration.
    atu_timerb_irq_cfg_t cmib6;                                                           ///< CMIB6 interrupt configuration.
    atu_timerb_irq_cfg_t cmib10;                                                          ///< CMIB10 interrupt configuration.
    atu_timerb_irq_cfg_t cmib11;                                                          ///< CMIB11 interrupt configuration.
    atu_timerb_irq_cfg_t cmib12;                                                          ///< CMIB12 interrupt configuration.
    atu_timerb_irq_cfg_t cmib6m;                                                          ///< CMIB6M interrupt configuration.
    atu_timerb_irq_cfg_t cmib66m;                                                         ///< CMIB66M interrupt configuration.
    atu_timerb_irq_cfg_t icib0;                                                           ///< ICIB0 interrupt configuration.
} atu_timerb_tierb_irq_cfg_t;

/** TIER2B interrupt vector and priority configuration. */
typedef struct st_atu_timerb_tier2b_irq_cfg                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    atu_timerb_irq_cfg_t cmi2b0;                                                          ///< CMI2B0 interrupt configuration.
    atu_timerb_irq_cfg_t cmi2b1;                                                          ///< CMI2B1 interrupt configuration.
    atu_timerb_irq_cfg_t cmi2b10;                                                         ///< CMI2B10 interrupt configuration.
    atu_timerb_irq_cfg_t cmi2b11;                                                         ///< CMI2B11 interrupt configuration.
    atu_timerb_irq_cfg_t cmi2b12;                                                         ///< CMI2B12 interrupt configuration.
    atu_timerb_irq_cfg_t ici2b0;                                                          ///< ICI2B0 interrupt configuration.
} atu_timerb_tier2b_irq_cfg_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timerb_instance_ctrl                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                                                            ///< Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                                                           ///< Pointer to initial configurations.
    R_ATU_TIMER_B_Type * p_reg;                                                           ///< Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg);                                   ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                                            ///< Pointer to pre-allocated callback argument.
    void * p_context;                                                                     ///< Pointer to context to be passed into callback function.
} atu_timerb_instance_ctrl_t;

/** Optional ATU Timer B extension data structure. */
typedef struct st_atu_timerb_extended_cfg                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    /* General */
    atu_timerb_count_clock_source_t count_clock_source;                                   ///< Select Timer B count clock source.
    bool external_event_input_enable;                                                     ///< Enable external event input for Timer B.
    atu_timerb_edge_interval_block_t main_edge_interval_block;                            ///< Select AGCK and register path used by other Timer B blocks.
    atu_timerb_edge_interval_block_t tier2b_interrupt_block;                              ///< Select source block for TIER2B interrupt flags.

    /* Edge-Interval Measuring */
    atu_timerb_edge_block_cfg_t edge_block_cfg[ATU_TIMERB_EDGE_BLOCK_NUM];                ///< Edge-interval measuring block 0/1/2 configuration.

    /* Edge-Interval Measuring | Sequencer Correction */
    bool sequencer_correction_enable;                                                     ///< Enable sequencer correction value generation.
    atu_timerb_sequencer_state_cfg_t sequencer_state_cfg[ATU_TIMERB_SEQUENCER_STATE_NUM]; ///< Sequencer state configuration.

    /* Frequency-Multiplied Clock Generator */
    uint32_t initial_tcntb2_value;                                                        ///< Initial value for Timer B reloadable counter B2 (TCNTB2).
    uint32_t initial_rldb_reload_value;                                                   ///< Initial reload value for the reloadable down-counter.
    atu_timerb_interval_source_t interval_source;                                         ///< Select measured interval or manual load value.
    uint32_t manual_load_value;                                                           ///< Manual load value used when the manual load source is selected.
    bool     update_tcntb2_rldb_on_agck_capture;                                          ///< Enable down-counter/reload update on AGCK capture. true maps to LDEN = 0.
    uint16_t pimr1_multiplication_ratio;                                                  ///< Main frequency multiplication ratio.
    bool     pimr2_switching_enable;                                                      ///< Enable switching to PIMR2 on the selected event count.
    uint16_t pimr2_multiplication_ratio;                                                  ///< Frequency multiplication ratio used while PIMR2 switching condition is active.
    uint8_t  pimr2_switch_event_count;                                                    ///< Event count for PIMR2 switching.

    /* Frequency-Multiplied Clock Generator | AGCK1 Monitor */
    bool     agck1_compare_match_interrupt_enable;                                        ///< Enable AGCK1 monitor compare interrupt.
    uint32_t agck1_compare_value;                                                         ///< Compare value for the AGCK1 measuring counter.
    uint32_t cmfb6_clear_compare_value;                                                   ///< Compare value for clearing or canceling CMFB6 timing.
    atu_timerb_cmfb6_interrupt_timing_t cmfb6_interrupt_timing;                           ///< Select CMFB6 interrupt timing.
    uint8_t b6m_multiplication_setting;                                                   ///< Fixed-point multiplication setting for B6 monitor comparison.
    atu_timerb_b6_extended_interrupt_condition_t b6_extended_interrupt_condition;         ///< Select B6 extended interrupt condition.

    /* Frequency-Multiplied Clock Signal Corrector */
    bool     corrected_clock_generation_enable;                                           ///< Enable corrected clock generation. true maps to CTCNTB5 = 0.
    uint32_t correction_clear_value;                                                      ///< Clear value used by correction counter logic.
    atu_timerb_tcntb4_tcntb5_mode_t tcntb4_tcntb5_mode;                                   ///< Select TCNTB4 stop condition and TCNTB5 clear value.
    bool tcntb4_target_stop_enable;                                                       ///< Enable TCNTB4 stop at the selected target condition.
    bool tcntb3_clear_enable;                                                             ///< Enable automatic clear of TCNTB3.
    atu_timerb_tcntb3_clear_source_t tcntb3_clear_source;                                 ///< Select TCNTB3 clear source.
    uint32_t tcntb3_clear_compare_value;                                                  ///< Compare value for TCNTB3 clear by correction compare.

    /* Interrupts */
    atu_timerb_tierb_interrupt_cfg_t  tierb_interrupt;                                    ///< TIERB interrupt enable configuration.
    atu_timerb_tier2b_interrupt_cfg_t tier2b_interrupt;                                   ///< TIER2B interrupt enable configuration.
    atu_timerb_tierb_irq_cfg_t        tierb_irq;                                          ///< TIERB interrupt vector and priority configuration.
    atu_timerb_tier2b_irq_cfg_t       tier2b_irq;                                         ///< TIER2B interrupt vector and priority configuration.
} atu_timerb_extended_cfg_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_atu_timerb;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERB_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERB_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERB_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERB_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERB_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERB_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_ATU_TIMERB_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_ATU_TIMERB_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                       uint32_t const              compare_match_value,
                                       timer_compare_match_t const match_channel);
fsp_err_t R_ATU_TIMERB_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERB_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERB_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERB_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERB_ForcedCorrectionStart(timer_ctrl_t * const                              p_ctrl,
                                             atu_timerb_forced_correction_mode_t const         mode,
                                             atu_timerb_forced_correction_start_timing_t const timing,
                                             uint32_t const                                    tcntb3_value);
fsp_err_t R_ATU_TIMERB_EventCounterCaptureGet(timer_ctrl_t * const                     p_ctrl,
                                              atu_timerb_event_counter_capture_t const capture,
                                              uint8_t * const                          p_value);
fsp_err_t R_ATU_TIMERB_RecordBackupGet(timer_ctrl_t * const             p_ctrl,
                                       atu_timerb_record_backup_t const backup,
                                       uint32_t * const                 p_value);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU_TIMERB)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERB_H */
