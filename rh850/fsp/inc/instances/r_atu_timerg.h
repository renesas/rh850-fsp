/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERG_H
#define R_ATU_TIMERG_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_G
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_atu_timerg_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Type of Operation Clock for timer G */
typedef enum e_atu_timerg_operation_clk                                /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_0 = (0x00U),                   ///< Select operation clock bus line 0.
    ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_1 = (0x01U),                   ///< Select operation clock bus line 1.
    ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_2 = (0x02U),                   ///< Select operation clock bus line 2.
    ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_3 = (0x03U),                   ///< Select operation clock bus line 3.
    ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_4 = (0x04U),                   ///< Select operation clock bus line 4.
    ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_5 = (0x05U),                   ///< Select operation clock bus line 5.
} atu_timerg_operation_clk_t;

/* Type of ATU Timer G operating function */
typedef enum e_atu_timerg_function                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERG_FUNCTION_NORMAL_COUNT_MODE = (0x00U),                   ///< Normal count mode.
    ATU_TIMERG_FUNCTION_EXTERNAL_EVENT_SYNCHRONIZATION_MODE = (0x01U), ///< External event synchronization mode.
} atu_timerg_function_t;

/**********************************************************************************************************************
 * Data Structures definitions
 **********************************************************************************************************************/

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timerg_instance_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                          // Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                         // Pointer to initial configurations.
    R_ATU_TIMER_G_Type * p_reg;                         // Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg); // Pointer to callback.
    timer_callback_args_t * p_callback_memory;          // Pointer to pre-allocated callback argument.
    void * p_context;                                   // Pointer to context to be passed into callback function.
} atu_timerg_instance_ctrl_t;

/** Optional ATU TIMERC extension data structure. */
typedef struct st_atu_timerg_extended_cfg               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t subblock;                                   ///< Subblock number.
    atu_timerg_operation_clk_t operation_clk;           ///< Operation clock selection.
    atu_timerg_function_t      atu_timerg_function;     ///< Function selection.
    uint32_t ocrg_value;                                ///< OCRG compare value.
    uint32_t reload_value;                              ///< Counter reload value.
    bool     reload_enabled;                            ///< Enable reload operation.
    bool     compare_match_interrupt_enabled;           ///< Enable compare match interrupt.
} atu_timerg_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_atu_on_timer_g;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERG_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERG_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERG_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERG_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERG_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERG_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_ATU_TIMERG_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_ATU_TIMERG_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERG_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERG_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERG_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERG_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                       uint32_t const              compare_match_value,
                                       timer_compare_match_t const match_channel);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU_G)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERG_H */
