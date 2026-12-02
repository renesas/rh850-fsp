/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
* @addtogroup LPS
* @{
**********************************************************************************************************************/

#ifndef R_LPS_H
#define R_LPS_H

/* PRQA S 0292 -- */

/***********************************************************************************************************************
* Includes
**********************************************************************************************************************/
#include "bsp_api.h"
#include "r_lps_api.h"
#include "r_lps_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
* Macro definitions
**********************************************************************************************************************/

/***********************************************************************************************************************
* Typedef definitions
**********************************************************************************************************************/

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref lps_api_t::open is called. */
typedef struct st_lps_instance_ctrl  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                open;                         ///< Whether or not channel is open
    const lps_cfg_t       * p_cfg;                        ///< Pointer to configuration structure
    R_LPS_Type            * p_reg;                        ///< Base register for this unit
    void (* p_callback)(lps_callback_args_t * p_arg);     ///< Pointer to callback
    lps_callback_args_t *   p_callback_memory;            ///< Pointer to pre-allocated callback argument
    void * p_context;                                     ///< Pointer to context to be passed into callback function
} lps_instance_ctrl_t;

/** LPS extension parameter for hardware specific settings. */
typedef struct st_lps_extended_cfg /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t expected_data_value_dpin0[1];            ///< Expected data value dpin0.

    uint32_t expected_data_value_dpin1_4[5];          ///< Expected data value dpin1_4.

    uint32_t expected_data_value_dpin5_7[8];          ///< Expected data value dpin5_7.

    uint32_t comparison_target_data_dpin0[1];         ///< comparison target data dpin0.

    uint32_t comparison_target_data_dpin1_4[5];       ///< comparison target data dpin1_4.

    uint32_t comparison_target_data_dpin5_7[8];       ///< comparison target data dpin5_7.

} lps_extended_cfg_t;

/**********************************************************************************************************************
* Exported global variables
**********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const lps_api_t g_lps_on_lps;

/** @endcond */

/***********************************************************************************************************************
* Public APIs
**********************************************************************************************************************/

fsp_err_t R_LPS_Open(lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg);
fsp_err_t R_LPS_Close(lps_ctrl_t * const p_ctrl);
fsp_err_t R_LPS_Start(lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg);
fsp_err_t R_LPS_Stop(lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg);
fsp_err_t R_LPS_CallbackSet(lps_ctrl_t * const          p_ctrl,
                            void (                    * p_callback)(lps_callback_args_t * p_arg),
                            void * const                p_context,
                            lps_callback_args_t * const p_callback_memory);
fsp_err_t R_LPS_StatusGet(lps_ctrl_t const * const p_ctrl, lps_status_t * const p_status);

/* PRQA S 1536 -- */

/*******************************************************************************************************************//**
* @} (end defgroup LPS)
**********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_LPS_H */
