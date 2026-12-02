/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_LTSC_H
#define R_LTSC_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC3 */

/*******************************************************************************************************************//**
 * @addtogroup LTSC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_timer_api.h"
#include "r_ltsc_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** LTSC configuration extension. This extension is required. */
typedef struct st_ltsc_extended_cfg    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  reset_mask;               ///< Enable LTSC software reset mask.
    uint32_t start_counter_low;        ///< Setting the counter start low value.
    uint32_t start_counter_high;       ///< Setting the counter start high value.
} ltsc_extended_cfg_t;

/** Driver instance control structure. */
typedef struct st_ltsc_instance_ctrl   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;          ///< Open status of unit.
    const timer_cfg_t * p_cfg;         ///< Pointer to initial configurations
    R_LTSC_Type       * p_reg;         ///< Base register for this unit
} ltsc_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_ltsc; /* PRQA S 1502 # Advisory R-2.8 */

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_LTSC_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_LTSC_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_LTSC_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_LTSC_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_LTSC_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_LTSC_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_LTSC_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_LTSC_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_LTSC_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_LTSC_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_LTSC_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                 uint32_t const              compare_match_value,
                                 timer_compare_match_t const match_channel);
fsp_err_t R_LTSC_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                             void (                      * p_callback)(timer_callback_args_t * p_args), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                             void * const                  p_context,
                             timer_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end addtogroup LTSC)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
