/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_STORAGE_INTERFACES
 * @defgroup RM_BLOCK_MEDIA_API Block Media Interface
 * @brief Interface for Block Media device access.
 *
 * @section RM_BLOCK_MEDIA_API_SUMMARY Summary
 * The Block Media interface provides a common API for block-oriented storage devices such as
 * SD/MMC cards and SPI flash devices.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_BLOCK_MEDIA_API_H
#define RM_BLOCK_MEDIA_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can be returned through the callback. */
typedef enum e_block_media_event
{
    BLOCK_MEDIA_EVENT_OPERATION_COMPLETE = 1UL << 0, ///< Operation completed successfully
    BLOCK_MEDIA_EVENT_ERROR              = 1UL << 1, ///< An error occurred during operation
    BLOCK_MEDIA_EVENT_POLL_STATUS        = 1UL << 2, ///< Polling for operation status (blocking operation in progress)
    BLOCK_MEDIA_EVENT_MEDIA_REMOVED      = 1UL << 3, ///< Removable media has been removed
    BLOCK_MEDIA_EVENT_MEDIA_INSERTED     = 1UL << 4, ///< Removable media has been inserted
    BLOCK_MEDIA_EVENT_WAIT               = 1UL << 5, ///< Waiting for async operation to complete
    BLOCK_MEDIA_EVENT_WAIT_END           = 1UL << 6, ///< Async operation completed
} block_media_event_t;

/** Callback parameter definition */
typedef struct st_block_media_callback_args
{
    block_media_event_t event;         ///< The event can be used to identify what caused the callback.
    void const        * p_context;     ///< Placeholder for user data.
} block_media_callback_args_t;

/** Block media control block.  Allocate an instance specific control block to pass into the block media API calls. */
typedef void block_media_ctrl_t;

/** Block media configuration */
typedef struct st_block_media_cfg
{
    void const * p_extend;                                     ///< Pointer to implementation-specific extension configuration
    void (* p_callback)(block_media_callback_args_t * p_args); ///< Pointer to callback function
    void const * p_context;                                    ///< User defined context passed to callback function
} block_media_cfg_t;

/** Current status of the block media device */
typedef struct st_block_media_status
{
    bool media_inserted;               ///< Media is present in the device
    bool initialized;                  ///< Media is initialized and ready
    bool busy;                         ///< Device is busy with a transfer
} block_media_status_t;

/** Block media device information */
typedef struct st_block_media_info
{
    uint32_t sector_size_bytes;        ///< Size of each sector in bytes
    uint32_t num_sectors;              ///< Total number of sectors
    bool     reentrant;                ///< True if the driver supports reentrant calls
    bool     write_protected;          ///< True if the media is write protected
} block_media_info_t;

/** Block media interface API. */
typedef struct st_block_media_api
{
    /** Open the block media device.
     *
     * @param[in]  p_ctrl   Pointer to control structure.
     * @param[in]  p_cfg    Pointer to configuration structure.
     */
    fsp_err_t (* open)(block_media_ctrl_t * const p_ctrl, block_media_cfg_t const * const p_cfg);

    /** Initialize the media device.
     *
     * @param[in]  p_ctrl   Pointer to control structure.
     */
    fsp_err_t (* mediaInit)(block_media_ctrl_t * const p_ctrl);

    /** Read blocks from the media device.
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  p_dest_address   Pointer to destination buffer.
     * @param[in]  block_address    Starting block address.
     * @param[in]  num_blocks       Number of blocks to read.
     */
    fsp_err_t (* read)(block_media_ctrl_t * const p_ctrl, uint8_t * const p_dest_address, uint32_t const block_address,
                       uint32_t const num_blocks);

    /** Write blocks to the media device.
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  p_src_address    Pointer to source data buffer.
     * @param[in]  block_address    Starting block address.
     * @param[in]  num_blocks       Number of blocks to write.
     */
    fsp_err_t (* write)(block_media_ctrl_t * const p_ctrl, uint8_t const * const p_src_address,
                        uint32_t const block_address, uint32_t const num_blocks);

    /** Erase blocks on the media device.
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  block_address    Starting block address.
     * @param[in]  num_blocks       Number of blocks to erase.
     */
    fsp_err_t (* erase)(block_media_ctrl_t * const p_ctrl, uint32_t const block_address, uint32_t const num_blocks);

    /** Update the user callback.
     *
     * @param[in]  p_ctrl              Pointer to control structure.
     * @param[in]  p_callback          Pointer to callback function.
     * @param[in]  p_context           User defined context.
     * @param[in]  p_callback_memory   Pointer to optional callback argument memory.
     */
    fsp_err_t (* callbackSet)(block_media_ctrl_t * const p_ctrl, void (* p_callback)(block_media_callback_args_t *),
                              void * const p_context, block_media_callback_args_t * const p_callback_memory);

    /** Get the status of the media device.
     *
     * @param[in]  p_ctrl     Pointer to control structure.
     * @param[out] p_status   Pointer to status structure to populate.
     */
    fsp_err_t (* statusGet)(block_media_ctrl_t * const p_ctrl, block_media_status_t * const p_status);

    /** Get information about the media device.
     *
     * @param[in]  p_ctrl   Pointer to control structure.
     * @param[out] p_info   Pointer to info structure to populate.
     */
    fsp_err_t (* infoGet)(block_media_ctrl_t * const p_ctrl, block_media_info_t * const p_info);

    /** Close the media device.
     *
     * @param[in]  p_ctrl   Pointer to control structure.
     */
    fsp_err_t (* close)(block_media_ctrl_t * const p_ctrl);
} block_media_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_block_media_instance
{
    block_media_ctrl_t      * p_ctrl;  ///< Pointer to the control structure for this instance
    block_media_cfg_t const * p_cfg;   ///< Pointer to the configuration structure for this instance
    block_media_api_t const * p_api;   ///< Pointer to the API structure for this instance
} block_media_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup RM_BLOCK_MEDIA_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_BLOCK_MEDIA_API_H */
