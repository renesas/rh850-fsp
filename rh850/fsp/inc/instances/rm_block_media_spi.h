/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_BLOCK_MEDIA_SPI_H
#define RM_BLOCK_MEDIA_SPI_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_spi_flash_api.h"
#include "rm_block_media_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_BLOCK_MEDIA_SPI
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
typedef struct st_block_media_spi_extended_cfg
{
    spi_flash_instance_t const * p_spi;

    uint32_t block_size_bytes;         ///< Block size, must be a power of 2 multiple of sector_size_bytes
    uint32_t block_count_total;        ///< Total number of blocks registered for use
    uint32_t base_address;             ///< Base address of memory mapped region. Can be offset to use subset of available flash size if desired.
} block_media_spi_extended_cfg_t;

/** SPI block media instance control block. */
typedef struct st_block_media_spi_instance_ctrl
{
    spi_flash_instance_t const * p_spi_flash; ///< Pointer to SPI Flash instance structure
    block_media_cfg_t const    * p_cfg;       ///< Low level SPI configuration structure
    uint32_t open;                            ///< Used to determine if framework is initialized.
    bool     initialized;                     ///< Initialized flag

    /* Busy flags */
    bool erase_in_progress;                   ///< Block Media SPI erase in progress
    bool read_in_progress;                    ///< Block Media SPI read in progress
    bool write_in_progress;                   ///< Block Media SPI write in progress
} block_media_spi_instance_ctrl_t;

/* PRQA S 1536 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
extern const block_media_api_t g_block_media_on_spi;

/** @endcond */

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_Open(block_media_ctrl_t * const p_ctrl, block_media_cfg_t const * const p_cfg);
fsp_err_t RM_BLOCK_MEDIA_SPI_MediaInit(block_media_ctrl_t * const p_ctrl);
fsp_err_t RM_BLOCK_MEDIA_SPI_Read(block_media_ctrl_t * const p_ctrl,
                                  uint8_t * const            p_dest,
                                  uint32_t const             start_block,
                                  uint32_t const             num_blocks);
fsp_err_t RM_BLOCK_MEDIA_SPI_Write(block_media_ctrl_t * const p_ctrl,
                                   uint8_t const * const      p_src,
                                   uint32_t const             start_block,
                                   uint32_t const             num_blocks);
fsp_err_t RM_BLOCK_MEDIA_SPI_Erase(block_media_ctrl_t * const p_ctrl,
                                   uint32_t const             start_block,
                                   uint32_t const             num_blocks);
fsp_err_t RM_BLOCK_MEDIA_SPI_CallbackSet(block_media_ctrl_t * const          p_ctrl,
                                         void (                            * p_callback)(
                                             block_media_callback_args_t   * p_args),
                                         void * const                        p_context,
                                         block_media_callback_args_t * const p_callback_memory);
fsp_err_t RM_BLOCK_MEDIA_SPI_StatusGet(block_media_ctrl_t * const p_ctrl, block_media_status_t * const p_status);
fsp_err_t RM_BLOCK_MEDIA_SPI_InfoGet(block_media_ctrl_t * const p_ctrl, block_media_info_t * const p_info);
fsp_err_t RM_BLOCK_MEDIA_SPI_Close(block_media_ctrl_t * const p_ctrl);

#endif                                 // rm_block_media_spi_H

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_BLOCK_MEDIA_SPI)
 **********************************************************************************************************************/
