/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_FATFS_BLOCK_MEDIA_H
#define RM_FATFS_BLOCK_MEDIA_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_fatfs_block_media_api.h"
#include "rm_fatfs_block_media_cfg.h"
#include "rm_block_media_api.h"
#if BSP_CFG_RTOS == 2
 #include "FreeRTOS.h"
 #include "semphr.h"
#endif

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */
/*******************************************************************************************************************//**
 * @addtogroup RM_FATFS_BLOCK_MEDIA
 * @{
 **********************************************************************************************************************/
/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Instance control block. This is private to the FSP and should not be used or modified by the application. */
typedef struct st_fatfs_block_media_instance_ctrl          /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                         ///< Open status flag
    fatfs_block_media_cfg_t const * p_cfg;                 ///< Pointer to configuration
    block_media_instance_t const  * p_block_media;         ///< Pointer to lower level block media instance

    /** Callback for block media events */
    void (* p_callback)(fatfs_block_media_callback_args_t * p_args);
    void const * p_context;                                ///< User context for callbacks
    fatfs_block_media_callback_args_t * p_callback_memory; ///< Callback memory for interrupt safety
    block_media_callback_args_t         callback_memory;   ///< Callback memory for non-secure context
} fatfs_block_media_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const fatfs_block_media_api_t g_fatfs_block_media_on_block_media;

/** @endcond */

/**********************************************************************************************************************
 * Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_FATFS_BLOCK_MEDIA_Open(fatfs_block_media_ctrl_t * const      p_ctrl,
                                    fatfs_block_media_cfg_t const * const p_cfg);
fsp_err_t RM_FATFS_BLOCK_MEDIA_Close(fatfs_block_media_ctrl_t * const p_ctrl);
fsp_err_t RM_FATFS_BLOCK_MEDIA_CallbackSet(fatfs_block_media_ctrl_t * const        p_ctrl,
                                           void (                                * p_callback)(
                                               fatfs_block_media_callback_args_t * p_args),
                                           void const * const                      p_context,
                                           fatfs_block_media_callback_args_t     * p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_FATFS_BLOCK_MEDIA_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_FATFS_BLOCK_MEDIA)
 **********************************************************************************************************************/
