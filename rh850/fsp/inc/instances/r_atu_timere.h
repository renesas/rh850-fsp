/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERE_H
#define R_ATU_TIMERE_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_atu_timere_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Operation Clock. */
typedef enum e_atu_timere_clock                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_0 = (0x00U),             ///< Select operation clock bus line 0.
    ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_1 = (0x01U),             ///< Select operation clock bus line 1.
    ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_2 = (0x02U),             ///< Select operation clock bus line 2.
    ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_3 = (0x03U),             ///< Select operation clock bus line 3.
    ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_4 = (0x04U),             ///< Select operation clock bus line 4.
    ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_5 = (0x05U),             ///< Select operation clock bus line 5.
} atu_timere_clock_t;

/** Specifies ATU TimerE Reload Function. */
typedef enum e_atu_timere_reload_function                        /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERE_RELOAD_FUNCTION_DISABLE = (0U),                   ///< Reload function on cycle match is disabled.
    ATU_TIMERE_RELOAD_FUNCTION_ENABLE  = (1U),                   ///< Reload function on cycle match is enabled.
} atu_timere_reload_function_t;

/** Specifies Output inversion select. */
typedef enum e_atu_timere_output_inversion_select                /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERE_OUTPUT_INVERSION_NORMAL   = (0U),                 ///< Normal output from the output pin.
    ATU_TIMERE_OUTPUT_INVERSION_INVERTED = (1U),                 ///< Inverted output from the output pin.
} atu_timere_output_inversion_select_t;

/** Specifies output shutoff enable/disable for the configured channel. */
typedef enum e_atu_timere_output_shutoff                         /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERE_OUTPUT_SHUTOFF_DISABLE = (0U),                    ///< Output shutoff function is disabled.
    ATU_TIMERE_OUTPUT_SHUTOFF_ENABLE  = (1U),                    ///< Output shutoff function is enabled.
} atu_timere_output_shutoff_t;

/** Specifies the active level of the Timer E POEx shutoff input. */
typedef enum e_atu_timere_shutoff_input                          /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERE_SHUTOFF_INPUT_ACTIVE_LOW  = (0U),                 ///< Shutoff input is active low.
    ATU_TIMERE_SHUTOFF_INPUT_ACTIVE_HIGH = (1U),                 ///< Shutoff input is active high.
} atu_timere_shutoff_input_t;

/** Specifies output level while Timer E output shutoff is active. */
typedef enum e_atu_timere_output_level                           /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERE_OUTPUT_LEVEL_LOW  = (0U),                         ///< Low level is output while output shutoff is active.
    ATU_TIMERE_OUTPUT_LEVEL_HIGH = (1U),                         ///< High level is output while output shutoff is active.
} atu_timere_output_level_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timere_instance_ctrl                       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                                   ///< Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                                  ///< Pointer to initial configurations.
    R_ATU_TIMER_E_Type * p_reg;                                  ///< Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg);          ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                   ///< Pointer to pre-allocated callback argument.
    void * p_context;                                            ///< Pointer to context to be passed into callback function.
} atu_timere_instance_ctrl_t;

/** Optional ATU TimerE extension data structure. */
typedef struct st_atu_timere_extended_cfg                        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                              subblock;               ///< Subblock of ATU Timer E module.
    atu_timere_clock_t                   operation_clk;          ///< Operation clock bus line selection.
    uint8_t                              prescaler_select;       ///< Prescaler select.
    uint8_t                              clk_div;                ///< Subblock prescaler setting.
    uint8_t                              clk_div_channel;        ///< Channel prescaler setting.
    atu_timere_reload_function_t         reload_function;        ///< Reload function setting for the configured channel.
    atu_timere_output_inversion_select_t output_inversion;       ///< Output inversion select for the configured channel.
    atu_timere_output_shutoff_t          output_shutoff;         ///< Output shutoff enable/disable for the configured channel.
    atu_timere_shutoff_input_t           shutoff_input;          ///< POEx active level. This setting is shared by all channels in the same subblock.
    atu_timere_output_level_t            output_shutoff_level;   ///< Output level while output shutoff is active for the configured channel.
    uint32_t                             period;                 ///< PWM period count.
    uint8_t                              duty_cycle;             ///< PWM duty cycle percent.
    uint8_t                              duty_match_isr_enable;  ///< Duty match interrupt enable.
    uint8_t                              cycle_match_isr_enable; ///< Cycle match interrupt enable.
} atu_timere_extended_cfg_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_atu_timere;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERE_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERE_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERE_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_ATU_TIMERE_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_ATU_TIMERE_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERE_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_OutputShutoffSet(timer_ctrl_t * const p_ctrl, atu_timere_output_shutoff_t const output_shutoff);
fsp_err_t R_ATU_TIMERE_ForcedCycleMatch(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERE_SynchronousStart(timer_ctrl_t * const p_ctrl, uint8_t const channel_mask);
fsp_err_t R_ATU_TIMERE_SynchronousStop(timer_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU_TIMERE)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERE_H */
