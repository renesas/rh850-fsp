/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_IPI_H
#define R_IPI_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_ipi_cfg.h"
#include "r_ipi_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup IPI
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Options to select the transmitting PE to issue inter-PE interrupt requests. */
typedef enum e_ipi_enable_pe                           /* PRQA S 1536 # Advisory R-2.4 */
{
    IPI_ENABLE_PE_0 = (1U << 0UL),                     ///< Allow PE0 to issue inter-PE interrupt requests.
    IPI_ENABLE_PE_1 = (1U << 1UL),                     ///< Allow PE1 to issue inter-PE interrupt requests.
    IPI_ENABLE_PE_2 = (1U << 2UL),                     ///< Allow PE2 to issue inter-PE interrupt requests.
    IPI_ENABLE_PE_3 = (1U << 3UL),                     ///< Allow PE3 to issue inter-PE interrupt requests.
    IPI_ENABLE_PE_4 = (1U << 4UL),                     ///< Allow PE4 to issue inter-PE interrupt requests.
    IPI_ENABLE_PE_5 = (1U << 5UL),                     ///< Allow PE5 to issue inter-PE interrupt requests.
    IPI_ENABLE_PE_6 = (1U << 6UL)                      ///< Allow PE6 to issue inter-PE interrupt requests.
} ipi_enable_pe_t;

/** IPI configuration extension. This extension is required. */
typedef struct st_ipi_extended_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    ipi_enable_pe_t enable_pe;                         ///< PEs allowed to send requests to this PE.
} ipi_extended_cfg_t;

/* IPI Instance Control Block. DO NOT INITIALIZE.  */
typedef struct st_ipi_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t          open;                            // Used to determine if the channel is configured
    ipi_cfg_t const * p_cfg;                           // Pointer to the configuration block
    R_IPIR_Type     * p_reg;                           // Base register for sending
    void (* p_callback)(ipi_callback_args_t * p_args); // Pointer to callback
    ipi_callback_args_t * p_callback_memory;           // Pointer to optional working memory
    void                * p_context;                   // Pointer to context to be passed into callback function
} ipi_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 *********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Interface Structure for user access */
extern const ipi_api_t g_ipi_on_ipi;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_IPI_Open(ipi_ctrl_t * const p_api_ctrl, ipi_cfg_t const * const p_cfg);
fsp_err_t R_IPI_EventGenerate(ipi_ctrl_t * const p_api_ctrl, ipi_generate_event_t event);
fsp_err_t R_IPI_EventCancel(ipi_ctrl_t * const p_api_ctrl, ipi_generate_event_t event);
fsp_err_t R_IPI_CallbackSet(ipi_ctrl_t * const          p_api_ctrl,
                            void (                    * p_callback)(ipi_callback_args_t * p_args),
                            void * const                p_context,
                            ipi_callback_args_t * const p_callback_memory);
fsp_err_t R_IPI_Close(ipi_ctrl_t * const p_api_ctrl);

/*******************************************************************************************************************//**
 * @} (end addtogroup IPI)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
