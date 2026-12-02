/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_SPE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
#ifndef R_GTM_SPE_H
#define R_GTM_SPE_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_spe_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_SPE_MAX_COMPARE_VALUE    (0xFFFFFU)

/** Check if compare value is within valid range (18-bit) */
#define SPE_IS_VALID_COMPARE_VALUE(value)    ((value) <= ((uint32_t) GTM_SPE_MAX_COMPARE_VALUE)) /* PRQA S 3472, 5209 EOF # Advisory D-4.9, Advisory D-4.6 */
#define GTM_SPE_ISR_MAX_ENTRIES      (5U)                                                        // up to 5 instances.

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** GTM SPE interrupt type */
typedef enum e_gtm_spe_intr_type                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_IRQ_INT_NIPD = 0U,                               ///< NPID interrupt
    GTM_SPE_IRQ_INT_DCHG = 1U,                               ///< DCHQ interrupt
    GTM_SPE_IRQ_INT_PERR = 2U,                               ///< PERR interrupt
    GTM_SPE_IRQ_INT_BIS  = 3U,                               ///< BIS interrupt
    GTM_SPE_IRQ_INT_RCMP = 4U,                               ///< RCMP interrupt
} gtm_spe_intr_type_t;

/** GTM SPE Input Control */
typedef enum e_gtm_spe_input_control                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_INPUT_CONTROL_DISABLE = 0U,                      ///< Input is disabled
    GTM_SPE_INPUT_CONTROL_ENABLE  = 1U,                      ///< Input is enabled
} gtm_spe_input_control_t;

/** GTM SPE Valid Input Control */
typedef enum e_gtm_spe_input_pattern_status                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_INPUT_PATTERN_INVALID = 0U,                      ///< Input is disabled
    GTM_SPE_INPUT_PATTERN_VALID   = 1U,                      ///< Input is enabled
} e_gtm_spe_input_pattern_status_t;

/** GTM SPE interrupt type */
typedef enum gtm_spe_tim_sel                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_CLUSTER_TIM0 = 0U,                               ///< Select TIM0 of GTM Cluster
    GTM_SPE_CLUSTER_TIM1 = 1U,                               ///< Select TIM1 of GTM Cluster
} gtm_spe_tim_sel_t;

/** Fast shutoff control */
typedef enum e_gtm_spe_fast_shutoff_control                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_FAST_SHUTOFF_TRIGGER_DISABLE = 0U,               ///< Fast shutoff trigger disabled
    GTM_SPE_FAST_SHUTOFF_TRIGGER_ENABLE  = 1U,               ///< Fast shutoff trigger enabled
} gtm_spe_fast_shutoff_control_t;

/* Fast shutoff level*/
typedef enum e_gtm_spe_fast_shutoff_level                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_FAST_SHUTOFF_LEVEL_LOW  = 0U,                    ///< Fast shutoff level low
    GTM_SPE_FAST_SHUTOFF_LEVEL_HIGH = 1U,                    ///< Fast shutoff level high
} gtm_spe_fast_shutoff_level_t;

/* GTM SPE control command */
typedef enum e_gtm_spe_ctrl_cmd                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_CTRL_CMD_PATPTR     = 0U,                        ///< Select PATPTR is pointer to SPE OUT CTRL
    GTM_SPE_CTRL_CMD_BWD_PATPTR = 1U,                        ///< Select BWD_PATPTR is pointer to SPE OUT CTRL
    GTM_SPE_CTRL_CMD_OUT_PAT6   = 2U,                        ///< Select OUT_PAT6 is pointer to SPE OUT CTRL
    GTM_SPE_CTRL_CMD_OUT_PAT7   = 3U,                        ///< Select OUT_PAT7 is pointer to SPE OUT CTRL
} gtm_spe_ctrl_cmd_t;

/* GTM SPE interrupt mode */
typedef enum e_gtm_spe_interrupt_mode                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_INTERRUPT_LEVEL_MODE               = 0U,         ///< Level mode
    GTM_SPE_INTERRUPT_PULSE_MODE               = 1U,         ///< Pulse mode
    GTM_SPE_INTERRUPT_PULSE_NOTIFY_MODE        = 2U,         ///< Pulse notify mode
    GTM_SPE_INTERRUPT_SINGLE_PULSE_NOTIFY_MODE = 3U,         ///< Single pulse notify mode
} gtm_spe_interrupt_mode_t;

/* GTM SPE channel output types*/
typedef enum e_gtm_spe_outputpattern                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_CHANNEL_OUTPUT_TYPE_TOM_CH0_SOUR = 0U,           ///< Set output to TOM Channel 0 SOUR output
    GTM_SPE_CHANNEL_OUTPUT_TYPE_TOM_CH1_SOUR = 1U,           ///< Set output to TOM Channel 1 SOUR output
    GTM_SPE_CHANNEL_OUTPUT_TYPE_0            = 2U,           ///< Set output to 0
    GTM_SPE_CHANNEL_OUTPUT_TYPE_1            = 3U,           ///< Set output to 1
} gtm_spe_outputpattern_t;

/** GTM_SPE Interrupt Control */
typedef enum e_gtm_spe_interrupt_control                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_INTERRUPT_CONTROL_DISABLE = 0U,                  ///< Interrupt is disabled
    GTM_SPE_INTERRUPT_CONTROL_ENABLE  = 1U,                  ///< Interrupt is enabled
} gtm_spe_interrupt_control_t;

/* GTM select trigger input signal*/
typedef enum e_gtm_spe_trigsel                               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_NPID              = 0,                           ///< NPID signal
    GTM_SPE_TOM_CH0_TRIG_CCU0 = 1,                           ///< TOM CH0 TRIG CCU0
    GTM_SPE_TOM_CH0_TRIG_CCU1 = 2,                           ///< TOM CH0 TRIG CCU1
    GTM_SPE_TOM_CH2_TRIG_CCU1 = 3,                           ///< TOM CH2 TRIG CCU1
    GTM_SPE_TOM_CH6_TRIG_CCU1 = 4,                           ///< TOM CH6 TRIG CCU1
    GTM_SPE_TOM_CH7_TRIG_CCU1 = 5,                           ///< TOM CH7 TRIG CCU1
    GTM_SPE_TOM_CH8_TRIG_CCU1 = 6,                           ///< TOM CH8 TRIG CCU1
    GTM_SPE_TOM_CH9_TRIG_CCU1 = 7,                           ///< TOM CH9 TRIG CCU1
} gtm_spe_trigsel_t;

/* GTM SPE Unit */
typedef enum e_gtm_spe_unit                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_UNIT_0 = 0,                                      ///< GTM SPE Unit 0
    GTM_SPE_UNIT_1 = 1,                                      ///< GTM SPE Unit 1
    GTM_SPE_UNIT_2 = 2,                                      ///< GTM SPE Unit 2
    GTM_SPE_UNIT_3 = 3,                                      ///< GTM SPE Unit 3
    GTM_SPE_UNIT_4 = 4,                                      ///< GTM SPE Unit 4
} gtm_spe_unit_t;

/* GTM SPE update trigger */
typedef enum e_gtm_spe_update_trigger                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_SPE_UPDATE_TRIGGER_ENABLE  = 1,                      ///< Enable update trigger
    GTM_SPE_UPDATE_TRIGGER_DISABLE = 0,                      ///< Disable update trigger
} gtm_spe_update_trigger_t;                                  /* PRQA S 3630 # Advisory D-4.8 */

/* GTM SPE info */
typedef struct st_gtm_spe_info                               /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint32_t fsol_temp;                                      ///< Fast shut off level
    uint32_t tim_sel;                                        ///< TIM selection
    uint32_t etrig_sel;                                      ///< External trigger selection
    uint32_t trig_sel;                                       ///< Trigger selection
    uint32_t ctrl_cmd;                                       ///< Control command
    uint32_t rev_compare;                                    ///< Revolution compare value
    uint32_t irq_en;                                         ///< Interrupt enable status
    uint32_t eirq_en;                                        ///< Error interrupt enable status
    uint32_t pat_ptr;                                        ///< Current pattern pointer
    uint32_t actual_direction;                               ///< Actual Direction
    uint32_t previous_direction;                             ///< Previous Direction
    uint32_t forward_pattern;                                ///< Forward pattern
    uint32_t backward_pattern;                               ///< Backward pattern
    uint32_t new_input_pattern;                              ///< New input pattern
    uint32_t actual_input_pattern;                           ///< New input pattern
    uint32_t previous_input_pattern;                         ///< New input pattern
} gtm_spe_info_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_spe_instance_ctrl                      /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint32_t              open;                              ///< Whether or not channel is open
    const timer_cfg_t   * p_cfg;                             ///< Pointer to initial configurations
    R_GTM0_SPE_CLS_Type * p_spe_cls_reg;                     ///< Base register for this channel
    void (* p_callback)(timer_callback_args_t * p_arg);      ///< Pointer to callback
    timer_callback_args_t * p_callback_memory;               ///< Pointer to pre-allocated callback argument
    void const            * p_context;                       ///< Pointer to context to be passed into callback function
} gtm_spe_instance_ctrl_t;

/** Optional GTM extension data structure.*/
typedef struct st_gtm_spe_channel_outputs                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t CH0 : 2;                                        ///< output from Channel 0
    uint32_t CH1 : 2;                                        ///< output from Channel 1
    uint32_t CH2 : 2;                                        ///< output from Channel 2
    uint32_t CH3 : 2;                                        ///< output from Channel 3
    uint32_t CH4 : 2;                                        ///< output from Channel 4
    uint32_t CH5 : 2;                                        ///< output from Channel 5
    uint32_t CH6 : 2;                                        ///< output from Channel 6
    uint32_t CH7 : 2;                                        ///< output from Channel 7
} gtm_spe_channel_outputs_t;                                 /* PRQA S 1535 # Advisory R-2.3 */
typedef struct st_gtm_spe_extended_cfg                       /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_spe_unit_t           unit;                           ///< GTM SPE unit number
    uint32_t                 compare_value;                  ///< Rev compare value
    gtm_spe_trigsel_t        trigger;                        ///< Select trigger input signal
    gtm_spe_ctrl_cmd_t       ctrl_cmd;                       ///< Control command to SPE module
    gtm_spe_update_trigger_t update_trigger;                 ///< Update trigger enable/disable
    gtm_spe_tim_sel_t        tim_sel;                        ///< Select TIM cluster for ARU

    /* Input Control */
    gtm_spe_input_control_t tim_input_control_chx;           ///< TIM Chx input control
    gtm_spe_input_control_t tim_input_control_chy;           ///< TIM Chy input control
    gtm_spe_input_control_t tim_input_control_chz;           ///< TIM Chz input control

    /* Interrupt Configuration */
    gtm_spe_interrupt_control_t npid_interrupt;              ///< Error interrupt generation control
    gtm_spe_interrupt_control_t dchg_interrupt;              ///< Warning interrupt generation control
    gtm_spe_interrupt_control_t perr_interrupt;              ///< Pattern error interrupt generation control
    gtm_spe_interrupt_control_t bis_interrupt;               ///< BIS interrupt generation control
    gtm_spe_interrupt_control_t rcmp_interrupt;              ///< Rev compare match interrupt generation

    /* Error Interrupt Configuration */
    gtm_spe_interrupt_control_t npid_err_interrupt;          ///< Error interrupt generation control
    gtm_spe_interrupt_control_t dchg_err_interrupt;          ///< Warning interrupt generation control
    gtm_spe_interrupt_control_t perr_err_interrupt;          ///< Pattern error interrupt generation control
    gtm_spe_interrupt_control_t bis_err_interrupt;           ///< BIS interrupt generation control
    gtm_spe_interrupt_control_t rcmp_err_interrupt;          ///< Rev compare match interrupt

    /* Control and set logic level for fast shutoff */
    gtm_spe_fast_shutoff_control_t fast_shutoff_control;     ///< Fast shutoff control

    /* Setting fast shutoff level for TOM channel 0*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch0;     ///< Fast shutoff level for TOM channel 0

    /* Setting fast shutoff level for TOM channel 1*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch1;     ///< Fast shutoff level for TOM channel 1

    /* Setting fast shutoff level for TOM channel 2*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch2;     ///< Fast shutoff level for TOM channel 2

    /* Setting fast shutoff level for TOM channel 3*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch3;     ///< Fast shutoff level for TOM channel 3

    /* Setting fast shutoff level for TOM channel 4*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch4;     ///< Fast shutoff level for TOM channel 4

    /* Setting fast shutoff level for TOM channel 5*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch5;     ///< Fast shutoff level for TOM channel 5

    /* Setting fast shutoff level for TOM channel 6*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch6;     ///< Fast shutoff level for TOM channel 6

    /* Setting fast shutoff level for TOM channel 7*/
    gtm_spe_fast_shutoff_level_t fast_shutoff_level_ch7;     ///< Fast shutoff level for TOM channel 7

    /* Set value for Input Pattern */
    uint8_t Input_Pattern_0;                                 ///< Input pattern 0
    e_gtm_spe_input_pattern_status_t Input_Pattern_0_Status; ///< Input pattern 0 status control
    uint8_t Input_Pattern_1;                                 ///< Input pattern 1
    e_gtm_spe_input_pattern_status_t Input_Pattern_1_Status; ///< Input pattern 1 status control
    uint8_t Input_Pattern_2;                                 ///< Input pattern 2
    e_gtm_spe_input_pattern_status_t Input_Pattern_2_Status; // < Input pattern 2 status control
    uint8_t Input_Pattern_3;                                 ///< Input pattern 3
    e_gtm_spe_input_pattern_status_t Input_Pattern_3_Status; ///< Input pattern 3 status control
    uint8_t Input_Pattern_4;                                 ///< Input pattern 4
    e_gtm_spe_input_pattern_status_t Input_Pattern_4_Status; ///< Input pattern 4 status control
    uint8_t Input_Pattern_5;                                 ///< Input pattern 5
    e_gtm_spe_input_pattern_status_t Input_Pattern_5_Status; ///< Input pattern 5 status control
    uint8_t Input_Pattern_6;                                 ///< Input pattern 6
    e_gtm_spe_input_pattern_status_t Input_Pattern_6_Status; ///< Input pattern 6 status control
    uint8_t Input_Pattern_7;                                 ///< Input pattern 7
    e_gtm_spe_input_pattern_status_t Input_Pattern_7_Status; ///< Input pattern 7 status control

    /* Set value for Output pattern TOM channel 0 */
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_0_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 1 */
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_1_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 2 */
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_2_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 3 */
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_3_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 4 */
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_4_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 5 */
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_5_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 6 */
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_6_Output_Pattern_7;  ///< Output pattern 7

    /* Set value for Output pattern TOM channel 7 */
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_0;  ///< Output pattern 0
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_1;  ///< Output pattern 1
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_2;  ///< Output pattern 2
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_3;  ///< Output pattern 3
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_4;  ///< Output pattern 4
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_5;  ///< Output pattern 5
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_6;  ///< Output pattern 6
    gtm_spe_outputpattern_t Tom_channel_7_Output_Pattern_7;  ///< Output pattern 7

    /* Set initial value for AIP, PIP, PAT_PTR, PAT_PTR_BWD*/
    uint8_t Initial_value_AIP;                               ///< Set initial value for Actual Input Pattern
    uint8_t Initial_value_PIP;                               ///< Set initial value for Previous Input Pattern
    uint8_t Initial_value_SPE_PAT_PTR;                       ///< Set initial value for SPE PAT PTR
    uint8_t Initial_value_SPE_PAT_PTR_BWD;                   ///< Set initial value for SPE PAT PTR BWD

    /* Setting Interrupt Mode*/
    gtm_spe_interrupt_mode_t interrupt_mode;                 ///< Interrupt mode
} gtm_spe_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_spe_isr_context[GTM_SPE_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_spe;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_SPE_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_SPE_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_SPE_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_SPE_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_SPE_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_SPE_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_SPE_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_SPE_CommonInfoGet(timer_ctrl_t * const p_ctrl, gtm_spe_info_t * const p_info);
fsp_err_t R_GTM_SPE_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_SPE_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_SPE_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_SPE_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                void (                      * p_callback)(timer_callback_args_t * p_args),
                                void * const                  p_context,
                                timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_SPE_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                    uint32_t const              compare_match_value,
                                    timer_compare_match_t const match_channel);
fsp_err_t R_GTM_SPE_Clear(timer_ctrl_t * const p_ctrl, gtm_spe_intr_type_t spe_intr);
fsp_err_t R_GTM_SPE_Control_Command(timer_ctrl_t * const p_ctrl, gtm_spe_ctrl_cmd_t spe_ctrl_cmd);
fsp_err_t R_GTM_SPE_GeneratePseudoIntr(timer_ctrl_t * const p_ctrl, gtm_spe_intr_type_t intr_source);
fsp_err_t R_GTM_SPE_Trigger_Update(timer_ctrl_t * const p_ctrl, gtm_spe_update_trigger_t spe_update_trigger);
fsp_err_t R_GTM_SPE_Pattern_Init_Update(timer_ctrl_t * const p_ctrl,
                                        uint32_t             Initial_value_AIP,
                                        uint32_t             Initial_value_PIP,
                                        uint32_t             Initial_value_SPE_PAT_PTR,
                                        uint32_t             Initial_value_SPE_PAT_PTR_BWD);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_SPE_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_SPE)
 ****************** ****************************************************************************************************/
