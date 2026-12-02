/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERA_H
#define R_ATU_TIMERA_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu.h"
#include "bsp_api.h"
#include "r_atu_timera_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
extern const timer_api_t g_timer_on_atu_timera;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Operation Clock. */
typedef enum e_atu_timera_clock                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_0 = 0,                       ///< Select operation clock bus line 0.
    ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_1 = 1,                       ///< Select operation clock bus line 1.
    ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_2 = 2,                       ///< Select operation clock bus line 2.
    ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_3 = 3,                       ///< Select operation clock bus line 3.
    ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_4 = 4,                       ///< Select operation clock bus line 4.
    ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_5 = 5,                       ///< Select operation clock bus line 5.
} atu_timera_clock_t;

/** Type of Noise Cancellation Operation Clock */
typedef enum e_atu_timera_noise_operation_clk                        /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERA_NOISE_OPERATION_CLOCK_NOISE_COUNT = 0,                ///< Noise canceler count clock.
    ATU_TIMERA_NOISE_OPERATION_CLOCK_BUS_LINE_5  = 1,                ///< Clock-bus line 5.
    ATU_TIMERA_NOISE_OPERATION_CLOCK_AGCK1       = 2,                ///< AGCK1.
} atu_timera_noise_operation_clk_t;

/** Type of Noise Cancellation Status */
typedef enum e_atu_timera_noise_status                               /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERA_NOISE_DISABLED = 0,                                   ///< Noise cancellation disable.
    ATU_TIMERA_NOISE_ENABLED  = 1,                                   ///< Noise cancellation enable.
} atu_timera_noise_status_t;

/** Type of Noise canceler operating mode */
typedef enum e_atu_timera_noise_mode                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERA_NOISE_MODE_PREMATURE_TRANSITION  = 0,                 ///< Noise mode Premature Transititon.
    ATU_TIMERA_NOISE_MODE_MINIMUM_TIME_AT_LEVEL = 1,                 ///< Noise mode Minimum Time at Level.
    ATU_TIMERA_NOISE_MODE_LEVEL_ACCUMULATION    = 2,                 ///< Noise mode Level Accumulation.
} atu_timera_noise_mode_t;

/** Type of valid edge detection */
typedef enum e_atu_timera_input_edge                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERA_INPUT_EDGE_UNUSED  = (0x00U),                         ///< Unused edge detection.
    ATU_TIMERA_INPUT_EDGE_RISING  = (0x01U),                         ///< Rising edge.
    ATU_TIMERA_INPUT_EDGE_FALLING = (0x02U),                         ///< Falling edge.
    ATU_TIMERA_INPUT_EDGE_BOTH    = (0x03U),                         ///< Both the rising and falling edges.
} atu_timera_input_edge_t;

/** Type of ICRA2x capture source. */
typedef enum e_atu_timera_icra2_capture_source                       /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERA_ICRA2_CAPTURE_SOURCE_TCNT1D0 = 0x00U,                 ///< ICRA2x captures TCNT1D0.
    ATU_TIMERA_ICRA2_CAPTURE_SOURCE_TCNT2D0 = 0x01U,                 ///< ICRA2x captures TCNT2D0.
} atu_timera_icra2_capture_source_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timera_instance_ctrl                           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                                       ///< Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                                      ///< Pointer to initial configurations.
    R_ATU_TIMER_A_Type * p_reg;                                      ///< Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg);              ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                       ///< Pointer to pre-allocated callback argument.
    void * p_context;                                                ///< Pointer to context to be passed into callback function.
} atu_timera_instance_ctrl_t;

/** Optional ATU TimerA extension data structure. */
typedef struct st_atu_timera_extended_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                           subblock;                      ///< Subblock number.
    atu_timera_clock_t                operation_clk;                 ///< The PCLK prescaler
    atu_timera_input_edge_t           edge_type;                     ///< Selection of input edge detection.
    uint8_t                           overflow_isr_enable;           ///< Overflow interrupt enable.
    uint8_t                           input_capture_isr_enable;      ///< Input capture flag clear Ax enable
    atu_timera_noise_operation_clk_t  noise_operation_clk;           ///< Noise cancellation operation clock.
    atu_timera_noise_status_t         noise_enable;                  ///< Noise cancellation enable.
    atu_timera_noise_mode_t           noise_mode;                    ///< Noise cancellation mode.
    uint16_t                          noise_period_counts;           ///< Noise cancellation period
    uint8_t                           event_output_1_0_channel_mask; ///< Timer A input channel mask for event output 1_0.
    uint8_t                           event_output_1_1_channel_mask; ///< Timer A input channel mask for event output 1_1.
    uint8_t                           event_output_1_2_channel_mask; ///< Timer A input channel mask for event output 1_2.
    uint8_t                           event_output_2a_channel_mask;  ///< Timer A input channel mask for event output 2A.
    uint8_t                           event_output_2b_channel_mask;  ///< Timer A input channel mask for event output 2B.
    atu_timera_icra2_capture_source_t icra2_capture_source;          ///< Timer D counter source captured by ICRA2x.
} atu_timera_extended_cfg_t;

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERA_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERA_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERA_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERA_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERA_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERA_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERA_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERA_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERA_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERA_PinLevelGet(timer_ctrl_t * const p_ctrl, atu_io_level_t * const p_pin_value);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU_TIMERA)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERA_H */
