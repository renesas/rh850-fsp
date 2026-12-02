/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERD_H
#define R_ATU_TIMERD_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERD
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_atu_timerd_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
extern const timer_api_t g_timer_on_atu_timerd;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/*****************GENERAL****************/

/** Operation/Down-counter/TCNT1/TCNT2 Clock. */
typedef enum e_atu_timerd_clock            /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CLOCK_CK0 = 0,              ///< CK0 clock.
    ATU_TIMERD_CLOCK_CK1 = 1,              ///< CK1 clock.
    ATU_TIMERD_CLOCK_CK2 = 2,              ///< CK2 clock.
    ATU_TIMERD_CLOCK_CK3 = 3,              ///< CK3 clock.
    ATU_TIMERD_CLOCK_CK4 = 4,              ///< CK4 clock.
    ATU_TIMERD_CLOCK_CK5 = 5,              ///< CK5 clock.
} atu_timerd_clock_t;

typedef enum e_atu_timerd_operation_mode   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_ONESHOT_PULSE_MODE   = 0,   ///< One-shot pulse operation mode (default)
    ATU_TIMERD_MULTISHOT_PULSE_MODE = 1,   ///< Multi-shot pulse operation mode
} atu_timerd_operation_mode_t;

/** Input capture trigger select */
typedef enum e_atu_timerd_trigger_select   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_EVENT2A = 0,                ///< Event 2A.
    ATU_TIMERD_EVENT2B = 1,                ///< Event 2B.
    ATU_TIMERD_NOTIF_0 = 2,                ///< Notification trigger 0.
    ATU_TIMERD_NOTIF_1 = 3,                ///< Notification trigger 1.
} atu_timerd_trigger_select_t;

/** Common input capture select */
typedef enum e_atu_timerd_common_input     /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CNT1_STOCK = 0,             ///< TCNT1D0 is stocked in CICRD0-7.
    ATU_TIMERD_CNT2_STOCK = 1,             ///< TCNT2D0 is stocked in CICRD0-7.
} atu_timerd_common_input_t;

/** Input capture offset */
typedef enum e_atu_timerd_capture_offset   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CAPTURE_OFFSET_ENABLE  = 0, ///< Enable input capture offset.
    ATU_TIMERD_CAPTURE_OFFSET_DISABLE = 1, ///< Disable input capture offset.
} atu_timerd_capture_offset_t;

/** Output selection A/B */
typedef enum e_atu_timerd_output           /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_NORMAL_OUTPUT    = 0,       ///< TODxyA/B provides normal output.
    ATU_TIMERD_OUTPUT_VALUE_REG = 1,       ///< TODxyA/B provides the value of the output value register.
} atu_timerd_output_t;

/** Output inversion A/B */
typedef enum e_atu_timerd_output_invert    /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_OUTPUT_NOT_INVERT = 0,      ///< Output level is not inverted.
    ATU_TIMERD_OUTPUT_INVERT     = 1,      ///< Output level is inverted.
} atu_timerd_output_invert_t;

/** Output channel inversion A/B */
typedef enum e_atu_timerd_channel_output   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CHANNEL_OUTPUT_NORMAL = 0,  ///< The signal on channel y is output from ODxyA/B as is (without inversion).
    ATU_TIMERD_CHANNEL_OUTPUT_INVERT = 1,  ///< signal on channel y is inverted to be output from ODxyA/B.
} atu_timerd_channel_output_t;

/****************************************************/

/*****************CLEAR SETING****************/

/** Counter 1 clearing request from Timer B */
typedef enum e_atu_timerd_clearing_request_b     /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CLEARING_REQUEST_B_DISABLE = 0,   ///< TCNT1Dx clearing signal from timer B is disabled.
    ATU_TIMERD_CLEARING_REQUEST_B_ENABLE  = 1,   ///< TCNT1Dx clearing signal from timer B is enabled.
} atu_timerd_clearing_request_b_t;

/** Counter 1-2 clear after upper-limit compare match */
typedef enum e_atu_timerd_clearing_upper         /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CLEARING_UPPER_LIMIT_NOT_USE = 0, ///< CUCR1Dx (CUCR2Dx) compare match is not used to clear the TCNT1Dx (TCNT2Dx) value.
    ATU_TIMERD_CLEARING_UPPER_LIMIT_USE     = 1, ///< CUCR1Dx (CUCR2Dx) compare match is used to clear the TCNT1Dx (TCNT2Dx) value.
} atu_timerd_clearing_upper_t;

/** Counter 1/2 clear in sync */
typedef enum e_atu_timerd_clear_in_sync          /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_CLEAR_IN_SYNC_PCLK      = 0,      ///< Clear in sync with PCLK (equivalent to ATU-VI).
    ATU_TIMERD_CLEAR_IN_SYNC_CNT_CLOCK = 1,      ///< Clear in sync with the count clock.
} atu_timerd_clear_in_sync_t;

/*********************************************/

/****************COMPARE MATCH****************/

/** Compare match A control */
typedef enum e_atu_timerd_compare_match_a        /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_COMPARE_MATCH_A_DISABLE = 0,      ///< Disable compare match A.
    ATU_TIMERD_COMPARE_MATCH_A_ENABLE  = 1,      ///< Enable compare match A.
} atu_timerd_compare_match_a_t;

/** Compare match A select */
typedef enum e_atu_timerd_compare_match_a_select /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_COMPARE_MATCH_A_CNT1 = 0,         ///< Compare with TCNT1Dx.
    ATU_TIMERD_COMPARE_MATCH_A_CNT2 = 1,         ///< Compare with TCNT2Dx.
} atu_timerd_compare_match_a_select_t;

/** Compare match B control */
typedef enum e_atu_timerd_compare_match_b        /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_COMPARE_MATCH_B_DISABLE = 0,      ///< Disable compare match B.
    ATU_TIMERD_COMPARE_MATCH_B_ENABLE  = 1,      ///< Enable compare match B.
} atu_timerd_compare_match_b_t;

/** Compare match B select */
typedef enum e_atu_timerd_compare_match_b_select /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_COMPARE_MATCH_B_CNT2 = 0,         ///< Compare with TCNT2Dx.
    ATU_TIMERD_COMPARE_MATCH_B_CNT1 = 1,         ///< Compare with TCNT1Dx.
} atu_timerd_compare_match_b_select_t;

/** Compare match interrupt */
typedef enum e_atu_timerd_compare_interrupt      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_INTERRUPT_DISABLE = 0,            ///< Interrupt requests are disabled.
    ATU_TIMERD_INTERRUPT_ENABLE  = 1,            ///< Interrupt requests are enabled.
} atu_timerd_compare_interrupt_t;

/** Compare Match Output Source Select */
typedef enum e_atu_timerd_output_source_sel      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_NO_OUTPUT      = 0,               ///< No TODxyA pin output
    ATU_TIMERD_DEPEND_BIT_A   = 1,               ///< Output level on TODxyA depends on the I/O control bit A on compare match A
    ATU_TIMERD_DEPEND_BIT_B   = 2,               ///< Output level on TODxyA depends on the I/O control bit B on compare match B
    ATU_TIMERD_DEPEND_BIT_A_B = 3,               ///< Output level on TODxyA depends on the I/O control bit A or B on compare match A respectively
} atu_timerd_output_source_sel_t;

/** I/O control A */
typedef enum e_atu_timerd_io_control             /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_OUTPUT_DISABLE = 0,               ///< Compare match A/B is disabled
    ATU_TIMERD_OUTPUT_IS_0    = 1,               ///< Output level on compare match A/B is 0
    ATU_TIMERD_OUTPUT_IS_1    = 2,               ///< Output level on compare match A/B is 1
    ATU_TIMERD_OUTPUT_TOGGLE  = 3,               ///< Output level on compare match A/B is toggled
} atu_timerd_io_control_t;

/************************************************/

/******************DOWN COUNTER******************/

/** Down Counter Start */
typedef enum e_atu_timerd_down_counter_manual_start   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_NO_OPERATION        = 0,               ///< No operation
    ATUD_TIMERD_DOWN_COUNTER_START = 1,               ///< Timer down counters (DCNTDx3-Dx0) are started
} atu_timerd_down_counter_manual_start_t;

/** Down counter trigger select */
typedef enum e_atu_timerd_down_counter_trigger_select /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_START_NO_STOP_NO = 0,                  ///< Counter start: No trigger              / Counter stop: No trigger.
    ATU_TIMERD_START_NO_STOP_B  = 1,                  ///< Counter start: No trigger              / Counter stop: Compare match B.
    ATU_TIMERD_START_A_STOP_NO  = 2,                  ///< Counter start: Compare match A         / Counter stop: No trigger.
    ATU_TIMERD_START_A_STOP_B   = 3,                  ///< Counter start: Compare match A         / Counter stop: Compare match B.
    ATU_TIMERD_START_B_STOP_NO  = 4,                  ///< Counter start: Compare match B         / Counter stop: No trigger.

    /* Reserved according to HWUM */
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    ATU_TIMERD_START_AB_STOP_NO = 6,                  ///< Counter start: Compare match A and B   / Counter stop: No trigger.

    /* PRQA S 1710 -- */
    ATU_TIMERD_START_NO_STOP_A_B = 9,                 ///< Counter start: No trigger              / Counter stop: Compare match A or B.

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    ATU_TIMERD_START_A_B_STOP_NO = 10,                ///< Counter start: Compare match A or B    / Counter stop: No trigger.

    /* PRQA S 1710 -- */
    ATU_TIMERD_START_A_B_STOP_A_B = 11,               ///< Counter start: Compare match A or B    / Counter stop: Compare match A or B.
} atu_timerd_down_counter_trigger_select_t;

/************************************************/

/********************MIN GUARD*******************/

/** Min guard control */
typedef enum e_atu_timerd_min_guard              /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_MIN_GUARD_DISABLE = 0,            ///< MIN Guard is disabled.
    ATU_TIMERD_MIN_GUARD_ENABLE  = 1,            ///< MIN Guard is enabled.
} atu_timerd_min_guard_t;

/** Min guard pulse select */
typedef enum e_atu_timerd_min_guard_pulse_select /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_MIN_GUARD_TO_COMPARE_OUTPUT = 0,  ///< MIN Guard function is added to TODxyA output.
    ATU_TIMERD_MIN_GUARD_TO_PULSE_OUTPUT   = 1,  ///< MIN Guard function is added to TODxyB output.
} atu_timerd_min_guard_pulse_select_t;

/** Interrupt trigger by ON/OFF timing */
typedef enum e_atu_timerd_trigger_interrupt      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_TRIGGER_INTERRUPT_DISABLE = 0,    ///< Interrupt requests are disabled.
    ATU_TIMERD_TRIGGER_INTERRUPT_ENABLE  = 1,    ///< Interrupt requests are enabled.
} atu_timerd_trigger_interrupt_t;

/**********************************************************/

/*********************MULTI-SHOT PULSE*********************/

/** Multi-shot pulse completion interrupt */
typedef enum e_atu_timerd_completion_interrupt       /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_MULTISHOT_COMPLETION_INT_DISABLE = 0, ///< Disables the interrupt request.
    ATU_TIMERD_MULTISHOT_COMPLETION_INT_ENABLE  = 1, ///< Enables the interrupt request.
} atu_timerd_completion_interrupt_t;

/** Multi-shot pulse write request interrupt */
typedef enum e_atu_timerd_write_interrupt            /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_MULTISHOT_WRITE_INT_DISABLE = 0,      ///< Disables the interrupt request.
    ATU_TIMERD_MULTISHOT_WRITE_INT_ENABLE  = 1,      ///< Enables the interrupt request.
} atu_timerd_write_interrupt_t;

/** Multi-shot pulse write request interrupt with channel 0/1-2/3 sync */
typedef enum e_atu_timerd_write_interrupt_sync       /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE = 0, ///< Disables the interrupt request.
    ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_ENABLE  = 1, ///< Enables the interrupt request.
} atu_timerd_write_interrupt_sync_t;

/** Multi-shot pulse channel 0/1-2/3 sync */
typedef enum e_atu_timerd_multishot_channel_sync     /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT = 0,    ///< Enables the multi-shot pulse function for each channel independently.
    ATU_TIMERD_MULTISHOT_TWO_CHANNEL_SYNC    = 1,    ///< Enables the multi-shot pulse function with two channels synchronized.
} atu_timerd_multishot_channel_sync_t;

/** Event definition for Multi-shot */
typedef enum e_atu_sequence_active                   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_SEQUENCE_NOT_ACTIVE = 0,                     ///< Sequence not active
    ATU_SEQUENCE_ACTIVE     = 1,                     ///< Sequence active
} atu_sequence_active_t;

typedef enum e_atu_multishot_active                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_PULSE_WAS_NOT_ACTIVE = 0,                    ///< Pulse was not active before stop
    ATU_PULSE_WAS_ACTIVE     = 1,                    ///< Pulse was active before stop
} atu_multishot_active_t;

/********************************************/

/*****************INTERRUPTS*****************/

/** Underflow interrupt enable Dx */
typedef enum e_atu_timerd_underflow_int   /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_UNDERFLOW_INT_DISABLE = 0, ///< Interrupt requests are disabled.
    ATU_TIMERD_UNDERFLOW_INT_ENABLE  = 1, ///< Interrupt requests are enabled.
} atu_timerd_underflow_int_t;

/** Overflow interrupt enable Dx */
typedef enum e_atu_timerd_overflow_int    /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERD_OVERFLOW_INT_DISABLE = 0,  ///< Interrupt requests are disabled.
    ATU_TIMERD_OVERFLOW_INT_ENABLE  = 1,  ///< Interrupt requests are enabled.
} atu_timerd_overflow_int_t;

/********************************************/

/** Pulse timing value ON/OFF */
typedef struct                         /* PRQA S 3630 # Advisory D-4.8 */
{
    uint32_t on_time;                  ///< On timing value
    uint32_t off_time;                 ///< Off timing value
} atu_timerd_pulse_timing_t;

/** Capture value of counter 1 and 2 */
typedef struct                         /* PRQA S 3630 # Advisory D-4.8 */
{
    uint32_t capture_1d;               ///< Capture value of counter 1
    uint32_t capture_2d;               ///< Capture value of counter 2
} atu_timerd_capture_val_t;

/** Disable/Force stop status of multi-shot pulse */
typedef struct
{
    uint32_t               pulse_output;  ///< Which pulse was stopped / number of output pulses (MPCNFDxy)
    uint32_t               last_on_cap1;  ///< ON timing capture 1 (ONCAP1Dxy)
    uint32_t               last_on_cap2;  ///< ON timing capture 2 (ONCAP2Dxy)
    uint32_t               last_off_cap1; ///< OFF timing capture 1 (OFCAP1Dxy)
    uint32_t               last_off_cap2; ///< OFF timing capture 2 (OFCAP2Dxy)
    atu_multishot_active_t was_active;    ///< was active when stopped
} atu_timerd_disable_status_t;

/** Multi-shot pulse controller */
typedef struct
{
    atu_timerd_pulse_timing_t * p_pulse_data;           ///< Array of pulse timings
    uint32_t                    total_pulses;           ///< Number of pulses in group
    uint32_t                    current_pulse_idx;      ///< Current pulse being configured
    atu_sequence_active_t       sequence_active;        ///< Sequence in progress
    atu_timerd_disable_status_t disable_status;         ///< Disable status of multi-shot pulse
    uint32_t                    peer_channel_mask;      ///< Peer channel mask
} atu_timerd_multishot_ctrl_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timerd_instance_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                   open;                    ///< Whether or not channel is open.
    const timer_cfg_t        * p_cfg;                   ///< Pointer to initial configurations.
    R_ATU_TIMER_D_Type       * p_reg;                   ///< Base register for this channel.
    R_ATU_TIMER_D_MULTI_Type * p_reg_mul;               ///< Base multi-shot register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg); ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    void * p_context;                                   ///< Pointer to context to be passed into callback function.
    atu_timerd_multishot_ctrl_t multishot_ctrl;         ///< Multi-shot pulse controller
} atu_timerd_instance_ctrl_t;

/** Peer instance channel control */
typedef struct st_peer_channel_handler                  /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    const timer_cfg_t          * peer_cfg;
    atu_timerd_instance_ctrl_t * peer_ctrl;
} atu_timerd_peer_channel_handler_t;

/** Optional ATU Timer D extension data structure. */
typedef struct st_atu_timerd_extended_cfg                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    /* General */
    atu_timerd_operation_mode_t operation_mode;                           ///< Selection of operation mode
    uint8_t            subblock;                                          ///< Sub-block of ATU-VI block D
    atu_timerd_clock_t down_counter_clk;                                  ///< Selection of down counter clock
    atu_timerd_clock_t counter_1_clk;                                     ///< Selection of down counter clock
    atu_timerd_clock_t counter_2_clk;                                     ///< Selection of down counter clock

    /* Input */
    atu_timerd_trigger_select_t trigger_select;                           ///< Input capture trigger select
    atu_timerd_common_input_t   common_input;                             ///< Common input capture select
    atu_timerd_capture_offset_t capture_offset;                           ///< Input capture offset

    /* Output */
    atu_timerd_output_t         output_select_a;                          ///< Output selection A
    atu_timerd_output_t         output_select_b;                          ///< Output selection B
    atu_timerd_output_invert_t  output_invert_a;                          ///< Output inversion A
    atu_timerd_output_invert_t  output_invert_b;                          ///< Output inversion B
    atu_timerd_channel_output_t channel_output_a;                         ///< Output channel inversion A
    atu_timerd_channel_output_t channel_output_b;                         ///< Output channel inversion B

    /* Upper Limit */
    uint32_t counter_upper_1_value;                                       ///< Counter upper-limit 1 value
    uint32_t counter_upper_2_value;                                       ///< Counter upper-limit 2 value
    atu_timerd_clearing_upper_t clearing_1_upper;                         ///< Counter 1 clear after upper-limit compare match
    atu_timerd_clearing_upper_t clearing_2_upper;                         ///< Counter 2 clear after upper-limit compare match

    /* Clearing */
    atu_timerd_clearing_request_b_t clearing_1_request_b;                 ///< Counter 1 clearing request from Timer B
    atu_timerd_clear_in_sync_t      clear_in_sync_1D;                     ///< Counter 1 clear in sync
    atu_timerd_clearing_request_b_t clearing_2_request_b;                 ///< Counter 2 clearing request from Timer B
    atu_timerd_clear_in_sync_t      clear_in_sync_2D;                     ///< Counter 2 clear in sync

    /* Compare Match */
    atu_timerd_compare_match_a_t        compare_match_a;                  ///< Compare match A control
    atu_timerd_compare_match_a_select_t compare_match_a_select;           ///< Compare match A select
    atu_timerd_compare_match_b_t        compare_match_b;                  ///< Compare match B control
    atu_timerd_compare_match_b_select_t compare_match_b_select;           ///< Compare match B select
    uint32_t output_compare_1D;                                           ///< Output compare register 1Dxy
    uint8_t  range_comparison_1D;                                         ///< Range comparison value counter 1
    uint32_t output_compare_2D;                                           ///< Output compare register 2Dxy
    uint8_t  range_comparison_2D;                                         ///< Range comparison value counter 2
    atu_timerd_compare_interrupt_t compare_a_interrupt;                   ///< Compare match A interrupt
    atu_timerd_compare_interrupt_t compare_b_interrupt;                   ///< Compare match B interrupt
    atu_timerd_output_source_sel_t output_source_sel;                     ///< Compare Match Output Source Select
    atu_timerd_io_control_t        io_control_a;                          ///< I/O Control A
    atu_timerd_io_control_t        io_control_b;                          ///< I/O Control B

    /* Down Counter */
    atu_timerd_down_counter_trigger_select_t down_counter_trigger_select; ///< Down counter trigger select
    atu_timerd_down_counter_manual_start_t   down_counter_manual_start;   ///< Down counter start

    /* Min Guard */
    atu_timerd_min_guard_t              min_guard;                        ///< Min guard control
    atu_timerd_min_guard_pulse_select_t min_guard_pulse_select;           ///< Min guard pulse select
    atu_timerd_trigger_interrupt_t      off_trigger_interrupt;            ///< Interrupt trigger by OFF timing
    atu_timerd_trigger_interrupt_t      on_trigger_interrupt;             ///< Interrupt trigger by ON timing
    uint32_t off_min_val;                                                 ///< Pulse Output Off Minimum Width Setting Register Dxy
    uint32_t on_min_val;                                                  ///< Pulse Output On Minimum Width Setting Register Dxy
    uint32_t onton_min_val;                                               ///< Pulse Output On to On Minimum Width Setting Register Dxy

    /* Multishot Pulse */
    atu_timerd_multishot_channel_sync_t channel_sync;                     ///< Multi-shot pulse channel 0/1 sync
    atu_timerd_write_interrupt_sync_t   channel_sync_int;                 ///< Channel synchronous interrupt
    atu_timerd_completion_interrupt_t   completion_interrupt;             ///< Multi-shot pulse completion interrupt
    atu_timerd_write_interrupt_t        write_interrupt;                  ///< Multi-shot write interrupt
    uint8_t number_adjust_off;                                            ///< Multi-shot pulse number OFF timing to adjust
    int16_t adjust_value_off;                                             ///< Multi-shot pulse OFF timing adjustment_value
    uint8_t number_adjust_on;                                             ///< Multi-shot pulse number ON timing to adjust
    int16_t adjust_value_on;                                              ///< Multi-shot pulse ON timing adjustment_value

    /* Interrupts */
    atu_timerd_underflow_int_t underflow_dcnt_int;                        ///< Underflow interrupt enable Dx
    atu_timerd_overflow_int_t  overflow_cnt1_int;                         ///< Overflow 1 interrupt enable Dx
    atu_timerd_overflow_int_t  overflow_cnt2_int;                         ///< Overflow 2 interrupt enable Dx

    /* Others */
    atu_timerd_peer_channel_handler_t * peer_channel;
} atu_timerd_extended_cfg_t;

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERD_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERD_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERD_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERD_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERD_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_ATU_TIMERD_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_ATU_TIMERD_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERD_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERD_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERD_Read(timer_ctrl_t * const p_ctrl, atu_timerd_capture_val_t * const capture_val);
fsp_err_t R_ATU_TIMERD_PulseSet(timer_ctrl_t * const        p_ctrl,
                                uint8_t                     pulse_count,
                                atu_timerd_pulse_timing_t * pulse_array);
fsp_err_t R_ATU_TIMERD_AdjustON(timer_ctrl_t * const p_ctrl, int16_t adjust_val_on, uint8_t adjust_num_on);
fsp_err_t R_ATU_TIMERD_AdjustOFF(timer_ctrl_t * const p_ctrl, int16_t adjust_val_off, uint8_t adjust_num_off);
fsp_err_t R_ATU_TIMERD_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                       uint32_t const              compare_match_value,
                                       timer_compare_match_t const match_channel);
fsp_err_t R_ATU_TIMERD_MINGuardSet(timer_ctrl_t * const p_ctrl,
                                   uint32_t             off_min_val,
                                   uint32_t             on_min_val,
                                   uint32_t             onton_min_val);
fsp_err_t R_ATU_TIMERD_UpperLimitSet(timer_ctrl_t * const p_ctrl,
                                     uint32_t             counter_upper_1_value,
                                     uint32_t             counter_upper_2_value);
fsp_err_t R_ATU_TIMERD_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERD_Close(timer_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU Timer D)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERD_H */
