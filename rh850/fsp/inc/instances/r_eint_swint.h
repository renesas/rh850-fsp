/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************/ /**
 * @addtogroup EINT_SWINT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_EINT_SWINT_H
#define R_EINT_SWINT_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_eint_swint_api.h"
#include "r_eint_swint_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef struct st_eint_swint_instance_ctrl                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                                                          ///< Driver ID

    /* Pointer to base register. */
    uint8_t * p_reg;                                                                        ///< Pointer to SW INT channel register base address

    eint_swint_cfg_t const * p_cfg;
    void (* p_callback)(eint_swint_callback_args_t *); /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */ ///< Pointer to callback
    eint_swint_callback_args_t * p_callback_memory;                                         ///< Pointer to optional callback argument memory
    void const                 * p_context;                                                 ///< Pointer to context to be passed into callback function
} eint_swint_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const eint_swint_api_t g_eint_swint_api;

/** @endcond */

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t R_EINT_SwInt_Open(eint_swint_ctrl_t * const p_api_ctrl, eint_swint_cfg_t const * const p_cfg);
fsp_err_t R_EINT_SwInt_Trigger(eint_swint_ctrl_t * const p_api_ctrl);
fsp_err_t R_EINT_SwInt_CallbackSet(eint_swint_ctrl_t * const          p_api_ctrl,
                                   void (                           * p_callback)(eint_swint_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                   void const * const                 p_context,
                                   eint_swint_callback_args_t * const p_callback_memory);
fsp_err_t R_EINT_SwInt_StatusGet(eint_swint_ctrl_t * const p_api_ctrl, eint_swintr_status_t * p_status);
fsp_err_t R_EINT_SwInt_Close(eint_swint_ctrl_t * const p_api_ctrl);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif

/*******************************************************************************************************************/ /**
 * @} (end defgroup EINT_SWINT)
 **********************************************************************************************************************/
