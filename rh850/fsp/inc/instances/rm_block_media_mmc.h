/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_BLOCK_MEDIA_MMC_H
#define RM_BLOCK_MEDIA_MMC_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_block_media_api.h"
#include "r_mmca_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_BLOCK_MEDIA_MMC
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* PRQA S 1536 ++ # Advisory R-2.4 */
/* Extended configuration structure. */
typedef struct st_block_media_mmc_extended_cfg
{
    /** Pointer to a lower level MMCA (eMMC) instance. */
    mmca_instance_t const * p_mmca;
} block_media_mmc_extended_cfg_t;

/** Instance control block.  This is private to the FSP and should not be used or modified by the application. */
typedef struct st_block_media_mmc_instance_ctrl
{
    uint32_t open;
    block_media_cfg_t const * p_cfg;
    uint32_t sector_count;
    uint32_t sector_size_bytes;
    bool     initialized;

    void (* p_callback)(block_media_callback_args_t * p_args); ///< Pointer to callback
    block_media_callback_args_t * p_callback_memory;           ///< Pointer to optional callback argument memory
    void * p_context;                                          ///< Pointer to context to be passed into callback function
} block_media_mmc_instance_ctrl_t;

/* PRQA S 1536 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const block_media_api_t g_block_media_on_mmc;

/** @endcond */

/**********************************************************************************************************************
 * Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_Open(block_media_ctrl_t * const p_ctrl, block_media_cfg_t const * const p_cfg);
fsp_err_t RM_BLOCK_MEDIA_MMC_MediaInit(block_media_ctrl_t * const p_ctrl);
fsp_err_t RM_BLOCK_MEDIA_MMC_Read(block_media_ctrl_t * const p_ctrl,
                                  uint8_t * const            p_dest_address,
                                  uint32_t const             block_address,
                                  uint32_t const             num_blocks);
fsp_err_t RM_BLOCK_MEDIA_MMC_Write(block_media_ctrl_t * const p_ctrl,
                                   uint8_t const * const      p_src_address,
                                   uint32_t const             block_address,
                                   uint32_t const             num_blocks);
fsp_err_t RM_BLOCK_MEDIA_MMC_Erase(block_media_ctrl_t * const p_ctrl,
                                   uint32_t const             block_address,
                                   uint32_t const             num_blocks);
fsp_err_t RM_BLOCK_MEDIA_MMC_CallbackSet(block_media_ctrl_t * const          p_ctrl,
                                         void (                            * p_callback)(
                                             block_media_callback_args_t   * p_args),
                                         void * const                        p_context,
                                         block_media_callback_args_t * const p_callback_memory);
fsp_err_t RM_BLOCK_MEDIA_MMC_StatusGet(block_media_ctrl_t * const p_api_ctrl, block_media_status_t * const p_status);
fsp_err_t RM_BLOCK_MEDIA_MMC_InfoGet(block_media_ctrl_t * const p_ctrl, block_media_info_t * const p_info);
fsp_err_t RM_BLOCK_MEDIA_MMC_Close(block_media_ctrl_t * const p_ctrl);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_BLOCK_MEDIA_MMC_H

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_BLOCK_MEDIA_MMC)
 **********************************************************************************************************************/
