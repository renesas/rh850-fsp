/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_H
#define R_ATU_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_atu_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define ATU_MAX_OVERFLOW_INSTANCES    (100U)
extern const timer_api_t g_timer_on_atu;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Type of valid edge detection */
typedef enum e_atu_input_edge                                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_INPUT_EDGE_UNUSED  = (0x00U),                                                    ///< Unused edge detection.
    ATU_INPUT_EDGE_RISING  = (0x01U),                                                    ///< Rising edge.
    ATU_INPUT_EDGE_FALLING = (0x02U),                                                    ///< Falling edge.
    ATU_INPUT_EDGE_BOTH    = (0x03U),                                                    ///< Both edges.
} atu_input_edge_t;

/** Type of source output on signal line 5 */
typedef enum e_atu_output_signal_line_5                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_EXTERNAL_CLOCK_B              = (0x0U),                                          ///< External clock B (TCLKB).
    ATU_ANGLE_CLOCK_OUTPUT_BY_TIMER_B = (0x1U),                                          ///< Angle clock output by timer B.
} atu_output_signal_line_5_t;

/** Type of noise canceler counter clock. */
typedef enum e_atu_noise_canceler_counter_clock                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_NOISE_CANCELER_COUNTER_CLOCK_PCLK_DIV_128 = (0x00U),                             ///< PCLK/128 is used as the counter clock.
    ATU_NOISE_CANCELER_COUNTER_CLOCK_PCLK         = (0x01U),                             ///< PCLK is used as the counter clock.
} atu_noise_canceler_counter_clock_t;

/** Type of noise canceler operating mode */
typedef enum e_atu_noise_cancellation_mode                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_NOISE_CANCELLATION_PREMATURE_TRANSITION  = (0x00U),                              ///< Premature transition mode.
    ATU_NOISE_CANCELLATION_MINIMUM_TIME_AT_LEVEL = (0x01U),                              ///< Minimum time at level mode.
    ATU_NOISE_CANCELLATION_LEVEL_ACCUMULATION    = (0x02U),                              ///< Level accumulation mode.
} atu_noise_cancellation_mode_t;

/** Scope of noise cancellation application */
typedef enum e_atu_noise_cancellation_scope                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_NOISE_CANCELLATION_SCOPE_ALL_CHANNELS       = (0x00U),                           ///< Apply to all channels.
    ATU_NOISE_CANCELLATION_SCOPE_INDIVIDUAL_CHANNEL = (0x01U),                           ///< Apply to individual channel.
} atu_noise_cancellation_scope_t;

/** Levels that can be read for individual channel pins */
typedef enum e_atu_io_level                                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_IO_LEVEL_LOW  = 0U,                                                              ///< Logic low level
    ATU_IO_LEVEL_HIGH = 1U,                                                              ///< Logic high level
} atu_io_level_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_instance_ctrl                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                                                            ///< Whether or not channel is open.
    const timer_cfg_t * p_cfg;                                                           ///< Pointer to initial configurations.
    R_ATU_COMMON_Type * p_reg;                                                           ///< Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg);                                  ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                                           ///< Pointer to pre-allocated callback argument.
    void * p_context;                                                                    ///< Pointer to context to be passed into callback function.
} atu_instance_ctrl_t;

/** Optional ATU extension data structure. */
typedef struct st_atu_extended_cfg                                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                            atu_prescaler;                                    ///< The prescaler
    uint8_t                            atu_timera;                                       ///< The timer A
    uint8_t                            atu_timerb;                                       ///< The timer B
    uint8_t                            atu_timerc;                                       ///< The timer C
    uint8_t                            atu_timerd;                                       ///< The timer D
    uint8_t                            atu_timere;                                       ///< The timer E
    uint8_t                            atu_timerf;                                       ///< The timer F
    uint8_t                            atu_timerg;                                       ///< The timer G
    atu_input_edge_t                   clock_bus_4_edge;                                 ///< Clock bus 4 edge select
    atu_output_signal_line_5_t         clock_bus_5_source;                               ///< Clock bus 5 source select
    atu_input_edge_t                   clock_bus_5_edge;                                 ///< Clock bus 5 edge select
    atu_noise_canceler_counter_clock_t noise_canceler_counter_clock;                     ///< Noise canceler counter clock select
    atu_noise_cancellation_scope_t     noise_cancellation_scope;                         ///< Noise cancellation scope select
    atu_noise_cancellation_mode_t      timer_noise_cancellation_mode;                    ///< Timer A/C/F noise cancellation mode
    uint16_t                           clk0_div;                                         ///< Clock division prescaler 0
    uint16_t                           clk1_div;                                         ///< Clock division prescaler 1
    uint16_t                           clk2_div;                                         ///< Clock division prescaler 2
    uint16_t                           clk3_div;                                         ///< Clock division prescaler 3
    const timer_instance_t           * p_overflow_instances[ATU_MAX_OVERFLOW_INSTANCES]; ///< Configuration for each overflow instance.
} atu_extended_cfg_t;

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                            void (                      * p_callback)(timer_callback_args_t * args),
                            void * const                  p_context,
                            timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_Close(timer_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_H */
