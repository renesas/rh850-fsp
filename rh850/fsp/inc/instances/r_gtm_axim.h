/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_GTM_AXIM_H
#define R_GTM_AXIM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_gtm_axim_cfg.h"
#include "r_gtm_axim_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Generic numeric constants  */
#define GTM_AXIM_ZERO                       (0U)
#define GTM_AXIM_ONE                        (1U)

/** Maximum number of slots available */
#define GTM_AXIM_MAX_SLOTS                  (4U)
#define GTM_AXIM_VALID_SLOT_MASK            ((1U << GTM_AXIM_MAX_SLOTS) - 1U)

/* AXIM register bit positions */
#define GTM_AXIM_AXI_RW_POS                 (25U)
#define GTM_AXIM_AXI_SIZE_POS               (22U)
#define GTM_AXIM_PRIO_POS                   (5U)
#define GTM_AXIM_AUTO_INCR_POS              (4U)
#define GTM_AXIM_INCR_POS                   (0U)
#define GTM_AXIM_AXI_PROT_POS               (11U)

#define GTM_AXIM_AXI_ID_POS                 (1U)
#define GTM_AXIM_AXI_ID_POSTED_WRITE_POS    (0U)

#define GTM_AXIM_SLOT_STATUS_QUEUED_Msk     (1UL << 1U) /* Bit 1 */
#define GTM_AXIM_SLOT_STATUS_STARTED_Msk    (1UL << 2U) /* Bit 2 */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_AXIM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** AXI Write Type (Posted / Non-posted) */
typedef enum e_gtm_axim_write_type                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_AXIM_WRITE_NON_POSTED = 0,                        ///< Safe, waits for acknowledgment.
    GTM_AXIM_WRITE_POSTED     = 1                         ///< Fast, does not wait for acknowledgment.
} gtm_axim_write_type_t;

/** AXI Read Write indication */
typedef enum e_gtm_axim_indication                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_AXIM_INDICATION_WRITE = 0,                        ///< AXI write transaction.
    GTM_AXIM_INDICATION_READ  = 1,                        ///< AXI read transaction.
} gtm_axim_indication_t;                                  /* PRQA S 1535 # Advisory R-2.3 */

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref gtm_axim_api_t::open is called. */
typedef struct st_gtm_axim_instance_ctrl                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t               open;                          ///< Whether or not channel is open.
    const gtm_axim_cfg_t * p_cfg;                         ///< Pointer to initial configurations.

    R_GTM0_AXIM_Type * p_axim_reg;                        ///< Base register for AXIM module.

    volatile R_GTM0_AXIM_CLS_Type      * p_axim_cls;      ///< Cached pointer to AXIM CLS register block for the configured unit.
    volatile R_GTM0_AXIM_CLS_SLOT_Type * p_axim_slot_cls; ///< Cached pointer to mapped AXIM Slot register block for the configured channel.
} gtm_axim_instance_ctrl_t;

/** Optional AXIM extension data structure.*/
typedef struct st_gtm_axim_extended_cfg                   /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_axim_write_type_t write_type;                     ///< Whether to use posted or non-posted writes for this AXIM instance.
} gtm_axim_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const gtm_axim_api_t g_gtm_axim_on_gtm_axim;

/** @endcond */

fsp_err_t R_GTM_AXIM_Open(gtm_axim_ctrl_t * const p_ctrl, gtm_axim_cfg_t const * const p_cfg);
fsp_err_t R_GTM_AXIM_Close(gtm_axim_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_AXIM_SlotAllocate(gtm_axim_ctrl_t * const p_ctrl, uint8_t * const p_slot_id);
fsp_err_t R_GTM_AXIM_SlotRelease(gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id);
fsp_err_t R_GTM_AXIM_Read(gtm_axim_ctrl_t * const                   p_ctrl,
                          uint8_t const                             slot_id,
                          uint32_t const                            axi_source_addr,
                          gtm_axim_transaction_info_t const * const p_info);
fsp_err_t R_GTM_AXIM_Write(gtm_axim_ctrl_t * const                   p_ctrl,
                           uint8_t const                             slot_id,
                           uint32_t const                            axi_dest_addr,
                           uint32_t const                            data,
                           gtm_axim_transaction_info_t const * const p_info);
fsp_err_t R_GTM_AXIM_StatusGet(gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id,
                               gtm_axim_status_t * const p_status);

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_AXIM)
 **********************************************************************************************************************/

/** Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_AXIM_H */
