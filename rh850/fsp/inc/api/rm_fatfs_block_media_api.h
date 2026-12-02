/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @defgroup RM_FATFS_BLOCK_MEDIA_API FATFS Block Media Interface
 * @ingroup RENESAS_STORAGE_INTERFACES
 * @brief Interface for FATFS Block Media middleware
 *
 * @section RM_FATFS_BLOCK_MEDIA_API_SUMMARY Summary
 * The FATFS Block Media interface provides APIs and definitions for FATFS middleware. The module bridges FatFS
 * to the @ref RM_BLOCK_MEDIA_API, allowing any block media device (SPI flash, eMMC, etc.) to be
 * used as a FatFS storage backend.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_FATFS_BLOCK_MEDIA_API_H
#define RM_FATFS_BLOCK_MEDIA_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "rm_block_media_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** Maximum number of FatFS volumes (drives) supported */
#define FATFS_BLOCK_MEDIA_MAX_VOLUMES    (10)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** FatFS callback parameter definition */
typedef struct st_fatfs_block_media_callback_args
{
    block_media_event_t event;         ///< The event can be used to identify what caused the callback.
    void const        * p_context;     ///< Placeholder for user data.
} fatfs_block_media_callback_args_t;

/** User configuration structure, used in open function */
typedef struct st_fatfs_block_media_cfg
{
    block_media_instance_t const * p_lower_lvl_block_media;          ///< Pointer to lower level block media instance
    uint8_t      drive_number;                                       ///< Physical drive number (0-9) for FatFS volume mapping
    void const * p_context;                                          ///< User defined context passed into callback function
    void const * p_extend;                                           ///< Extension parameter for hardware specific settings
    void (* p_callback)(fatfs_block_media_callback_args_t * p_args); ///< User callback for block media events
} fatfs_block_media_cfg_t;

/** FatFS API control block.  Allocate an instance specific control block to pass into the FatFs API calls. */
typedef void fatfs_block_media_ctrl_t;

/** FatFs interface API. */
typedef struct st_fatfs_block_media_api
{
    /** Open the module. Opens the underlying block media device and registers the drive in the FatFS disk I/O layer.
     *
     * @param[in]   p_ctrl              Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg               Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(fatfs_block_media_ctrl_t * const p_ctrl, fatfs_block_media_cfg_t const * const p_cfg);

    /** Closes the module. Closes the underlying block media device and unregisters the drive.
     *
     * @param[in]   p_ctrl             Control block set in @ref fatfs_block_media_api_t::open call.
     */
    fsp_err_t (* close)(fatfs_block_media_ctrl_t * const p_ctrl);

    /** Updates the callback and context. Can be called after @ref fatfs_block_media_api_t::open.
     *
     * @param[in]   p_ctrl             Pointer to control block.
     * @param[in]   p_callback         Pointer to new callback function. Pass NULL to disable callback.
     * @param[in]   p_context          Pointer to new user context passed to the callback.
     * @param[in]   p_callback_memory  Pointer to callback memory for interrupt safety. Pass NULL if not needed.
     */
    fsp_err_t (* callbackSet)(fatfs_block_media_ctrl_t * const p_ctrl,
                              void (* p_callback)(fatfs_block_media_callback_args_t *), void const * const p_context,
                              fatfs_block_media_callback_args_t * p_callback_memory);
} fatfs_block_media_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_fatfs_block_media_instance
{
    fatfs_block_media_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    fatfs_block_media_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    fatfs_block_media_api_t const * p_api;  ///< Pointer to the API structure for this instance
} fatfs_block_media_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end defgroup RM_FATFS_BLOCK_MEDIA_API)
 **********************************************************************************************************************/

#endif                                 /* RM_FATFS_BLOCK_MEDIA_API_H */
