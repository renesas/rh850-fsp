/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_littlefs_spi_flash.h"                      /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_littlefs_spi_flash_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define LITTLEFS_SPI_FLASH_MINIMUM_BLOCK_SIZE    (128U) /* PRQA S 1534 # Advisory R-2.5 */

/* "RLFS" in ASCII, used to determine if channel is open. */
#define LITTLEFS_SPI_FLASH_OPEN                  (0x524C4653U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static fsp_err_t rm_littlefs_spi_flash_wait_write_erase_complete(littlefs_spi_flash_instance_ctrl_t const * p_ctrl);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** LittleFS API mapping for LittleFS Port interface */
const rm_littlefs_api_t g_rm_littlefs_on_flash = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open  = RM_LITTLEFS_SPI_FLASH_Open,         /* PRQA S 3635 # Advisory R-17.2 */
    .close = RM_LITTLEFS_SPI_FLASH_Close,        /* PRQA S 3635 # Advisory R-17.2 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_LITTLEFS_SPI_FLASH
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Opens the driver and initializes lower layer driver.
 *
 * Implements @ref rm_littlefs_api_t::open().
 *
 * @retval     FSP_SUCCESS                Success.
 * @retval     FSP_ERR_ASSERTION          An input parameter was invalid.
 * @retval     FSP_ERR_ALREADY_OPEN       Module is already open.
 * @retval     FSP_ERR_INVALID_SIZE       The provided block size is invalid.
 * @retval     FSP_ERR_INVALID_ADDRESS    The provided address offset is invalid.
 *
 * @return     See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes. This
 *             function calls:
 *             * @ref spi_flash_api_t::open
 **********************************************************************************************************************/
fsp_err_t RM_LITTLEFS_SPI_FLASH_Open (rm_littlefs_ctrl_t * const p_ctrl, rm_littlefs_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    littlefs_spi_flash_instance_ctrl_t * p_instance_ctrl = (littlefs_spi_flash_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if LITTLEFS_SPI_FLASH_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_lfs_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);

    littlefs_spi_flash_cfg_t const * p_extend = (littlefs_spi_flash_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1 , Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend->p_lower_lvl);

    FSP_ERROR_RETURN(LITTLEFS_SPI_FLASH_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(p_cfg->p_lfs_cfg->block_size >= LITTLEFS_SPI_FLASH_MINIMUM_BLOCK_SIZE, FSP_ERR_INVALID_SIZE);

    spi_flash_instance_t const * p_lower_lvl = p_extend->p_lower_lvl;

 #if !LITTLEFS_SPI_FLASH_CFG_OSPI_ENABLE
    FSP_ERROR_RETURN(0U != p_lower_lvl->p_cfg->p_erase_command_list[0].size, FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN((p_cfg->p_lfs_cfg->block_size % p_lower_lvl->p_cfg->p_erase_command_list[0].size) == 0,   /* PRQA S 1843 # DP_MSR_R-10.4_UC1 */
                     FSP_ERR_INVALID_SIZE);
 #endif

    FSP_ERROR_RETURN((p_extend->address_offset % p_cfg->p_lfs_cfg->block_size) == 0, FSP_ERR_INVALID_ADDRESS); /* PRQA S 1843 # DP_MSR_R-10.4_UC1 */
#else
    littlefs_spi_flash_cfg_t const * p_extend    = (littlefs_spi_flash_cfg_t const *) p_cfg->p_extend;         /* PRQA S 0316 # Advisory R-11.5 */
    spi_flash_instance_t const     * p_lower_lvl = p_extend->p_lower_lvl;
#endif

    p_instance_ctrl->p_cfg         = p_cfg;
    p_instance_ctrl->start_address = p_extend->base_address + p_extend->address_offset;

    /* Open the underlying driver. */
    err = p_lower_lvl->p_api->open(p_lower_lvl->p_ctrl, p_lower_lvl->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

#if LITTLEFS_SPI_FLASH_CFG_PARAM_CHECKING_ENABLE
 #if LITTLEFS_SPI_FLASH_CFG_OSPI_ENABLE

    /* OSPI */
    ospi_instance_ctrl_t * p_ospi_ctrl = (ospi_instance_ctrl_t *) p_lower_lvl->p_ctrl;     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    ospi_xspi_command_set_t const   * p_cmd_set    = p_ospi_ctrl->p_cmd_set;
    spi_flash_erase_command_t const * p_erase_list = p_cmd_set->p_erase_commands->p_table; /* PRQA S 0317 # Advisory R-11.5 */
    if (p_erase_list[0].size == 0U)
    {
        p_lower_lvl->p_api->close(p_lower_lvl->p_ctrl);

        return FSP_ERR_INVALID_SIZE;
    }

    if ((p_cfg->p_lfs_cfg->block_size % p_erase_list[0].size) != 0) /* PRQA S 1843 # DP_MSR_R-10.4_UC1 */
    {
        p_lower_lvl->p_api->close(p_lower_lvl->p_ctrl);

        return FSP_ERR_INVALID_SIZE;
    }
 #endif
#endif

    /* This module is now open. */
    p_instance_ctrl->open = LITTLEFS_SPI_FLASH_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Closes the lower level driver.
 *
 * Implements @ref rm_littlefs_api_t::close().
 *
 * @retval FSP_SUCCESS           Media device closed.
 * @retval FSP_ERR_ASSERTION     An input parameter was invalid.
 * @retval FSP_ERR_NOT_OPEN      Module not open.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref spi_flash_api_t::close
 **********************************************************************************************************************/
fsp_err_t RM_LITTLEFS_SPI_FLASH_Close (rm_littlefs_ctrl_t * const p_ctrl)                                 /* PRQA S 1505 # Advisory R-8.7 */
{
    littlefs_spi_flash_instance_ctrl_t * p_instance_ctrl = (littlefs_spi_flash_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;
#if LITTLEFS_SPI_FLASH_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(LITTLEFS_SPI_FLASH_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    littlefs_spi_flash_cfg_t const * p_extend    = (littlefs_spi_flash_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    spi_flash_instance_t const     * p_lower_lvl = p_extend->p_lower_lvl;

    err = p_lower_lvl->p_api->close(p_lower_lvl->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    /* Clear open flag */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_LITTLEFS_SPI_FLASH)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Read from the flash driver. Negative error codes are propagated to the user.
 *
 * @param[in]  c           Pointer to the LittleFS config block.
 * @param[in]  block       The block number
 * @param[in]  off         Offset in bytes
 * @param[out] buffer      The buffer to copy data into
 * @param[in]  size        The size in bytes
 *
 * @retval     LFS_ERR_OK  Read is complete.
 * @retval     LFS_ERR_IO  Lower level driver is not open.
 **********************************************************************************************************************/
int rm_littlefs_spi_flash_read (const struct lfs_config * c, /* PRQA S 1503, 5209 # DP_MSR_R-2.1_UC1, R-4.6 */
                                lfs_block_t               block,
                                lfs_off_t                 off,
                                void                    * buffer,
                                lfs_size_t                size)
{
    littlefs_spi_flash_instance_ctrl_t const * p_instance_ctrl =
        (littlefs_spi_flash_instance_ctrl_t const *) c->context; /* PRQA S 0316 # Advisory R-11.5 */
#if LITTLEFS_SPI_FLASH_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(LITTLEFS_SPI_FLASH_OPEN == p_instance_ctrl->open, (int) LFS_ERR_IO);

    /* Bounds check */
    FSP_ERROR_RETURN(block < p_instance_ctrl->p_cfg->p_lfs_cfg->block_count, (int) LFS_ERR_IO);
    FSP_ERROR_RETURN((off + size) <= p_instance_ctrl->p_cfg->p_lfs_cfg->block_size, (int) LFS_ERR_IO);
#endif

    const uint8_t * p_src =
        (const uint8_t *) (p_instance_ctrl->start_address + (p_instance_ctrl->p_cfg->p_lfs_cfg->block_size * block) + /* PRQA S 0306 # Advisory R-11.4 */
                           off);

    /* Read directly from the flash. */
    (void) memcpy(buffer, p_src, size);                                                                               /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */

    return (int) LFS_ERR_OK;                                                                                          /* PRQA S 5209 # Advisory R-4.6 */
}

/*******************************************************************************************************************//**
 * Writes requested bytes to flash.
 *
 * @param[in]  c           Pointer to the LittleFS config block.
 * @param[in]  block       The block number
 * @param[in]  off         Offset in bytes
 * @param[in]  buffer      The buffer containing data to be written.
 * @param[in]  size        The size in bytes
 *
 * @retval     LFS_ERR_OK  Success.
 * @retval     LFS_ERR_IO  Lower layer is not open or failed to write the flash.
 **********************************************************************************************************************/
int rm_littlefs_spi_flash_write (const struct lfs_config * c,                                                         /* PRQA S 1503, 5209 # DP_MSR_R-2.1_UC1, R-4.6 */
                                 lfs_block_t               block,
                                 lfs_off_t                 off,
                                 const void              * buffer,
                                 lfs_size_t                size)
{
    littlefs_spi_flash_instance_ctrl_t const * p_ctrl = (littlefs_spi_flash_instance_ctrl_t const *) c->context; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t        current_write_size                = 0;
    fsp_err_t       err   = FSP_SUCCESS;
    const uint8_t * p_src = (const uint8_t *) buffer;                                                            /* PRQA S 0316 # Advisory R-11.5 */

#if LITTLEFS_SPI_FLASH_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(LITTLEFS_SPI_FLASH_OPEN == p_ctrl->open, (int) LFS_ERR_IO);

    /* Bounds check */
    FSP_ERROR_RETURN(block < p_ctrl->p_cfg->p_lfs_cfg->block_count, (int) LFS_ERR_IO);
    FSP_ERROR_RETURN((off + size) <= p_ctrl->p_cfg->p_lfs_cfg->block_size, (int) LFS_ERR_IO);
#endif

    littlefs_spi_flash_cfg_t const * p_extend             = (littlefs_spi_flash_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    spi_flash_instance_t const     * p_spi_flash_instance = (spi_flash_instance_t const *) p_extend->p_lower_lvl;
    uint32_t page_size = p_spi_flash_instance->p_cfg->page_size_bytes;

    uint32_t byte_count   = size;
    uint32_t p_flash_addr = p_ctrl->start_address + (block * p_ctrl->p_cfg->p_lfs_cfg->block_size) + off;

    for (uint32_t offset = 0U; offset < byte_count; offset += current_write_size)
    {
        /* Calculate current write size */
        current_write_size = page_size - ((p_flash_addr + offset) % page_size);

        if (current_write_size > (byte_count - offset))
        {
            current_write_size = byte_count - offset;
        }

        const uint8_t * p_local_src_address = p_src + offset; /* PRQA S 0488 # Advisory R-18.4 */

        /* Program using underlying SPI memory driver */
        err = p_spi_flash_instance->p_api->write(p_spi_flash_instance->p_ctrl,
                                                 p_local_src_address,
                                                 (uint8_t *) p_flash_addr + offset, /* PRQA S 0306, 0488 # Advisory R-11.4, Advisory R-18.4 */
                                                 current_write_size);

        /* Write failed. Return IO error. Negative error codes are propagated to the user. */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (int) LFS_ERR_IO);

        err = rm_littlefs_spi_flash_wait_write_erase_complete(p_ctrl);

        /* Write failed. Return IO error. Negative error codes are propagated to the user. */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (int) LFS_ERR_IO);
    }

    return (int) LFS_ERR_OK;                                                     /* PRQA S 5209 # Advisory R-4.6 */
}

/*******************************************************************************************************************//**
 * Erase the logical block. The location and number of blocks to be erased will depend on block size.
 *
 * @param[in]  c           Pointer to the LittleFS config block.
 * @param[in]  block       The logical block number
 *
 * @retval     LFS_ERR_OK  Success.
 * @retval     LFS_ERR_IO  Lower layer is not open or failed to erase the flash.
 **********************************************************************************************************************/
int rm_littlefs_spi_flash_erase (const struct lfs_config * c, lfs_block_t block) /* PRQA S 1503, 5209 # DP_MSR_R-2.1_UC1, R-4.6 */
{
    littlefs_spi_flash_instance_ctrl_t const * p_instance_ctrl =
        (littlefs_spi_flash_instance_ctrl_t const *) c->context;                 /* PRQA S 0316 # Advisory R-11.5 */
#if LITTLEFS_SPI_FLASH_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(LITTLEFS_SPI_FLASH_OPEN == p_instance_ctrl->open, (int) LFS_ERR_IO);

    /* Bounds check */
    FSP_ERROR_RETURN(block < p_instance_ctrl->p_cfg->p_lfs_cfg->block_count, (int) LFS_ERR_IO);
#endif
    littlefs_spi_flash_cfg_t const * p_extend    = (littlefs_spi_flash_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    spi_flash_instance_t const     * p_lower_lvl = p_extend->p_lower_lvl;

#if LITTLEFS_SPI_FLASH_CFG_OSPI_ENABLE

    /* OSPI */
    ospi_instance_ctrl_t * p_ospi_ctrl = (ospi_instance_ctrl_t *) p_lower_lvl->p_ctrl;     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    ospi_xspi_command_set_t const   * p_cmd_set    = p_ospi_ctrl->p_cmd_set;
    spi_flash_erase_command_t const * p_erase_list = p_cmd_set->p_erase_commands->p_table; /* PRQA S 0317 # Advisory R-11.5 */

    uint32_t erase_sector_size = p_erase_list[0].size;
#else
    uint32_t erase_sector_size = p_lower_lvl->p_cfg->p_erase_command_list[0].size;
#endif

    uint8_t * rom_address =
        (uint8_t *) (p_instance_ctrl->start_address + (p_instance_ctrl->p_cfg->p_lfs_cfg->block_size * block)); /* PRQA S 0306 # Advisory R-11.4 */
    uint32_t iteration = (uint32_t) ((p_instance_ctrl->p_cfg->p_lfs_cfg->block_size) / erase_sector_size);
    while (iteration > 0U)
    {
        /* Call the underlying driver. */
        fsp_err_t err =
            p_lower_lvl->p_api->erase(p_lower_lvl->p_ctrl, rom_address, erase_sector_size);

        /* Erase failed. Return IO error. Negative error codes are propagated to the user. */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (int) LFS_ERR_IO);
        err = rm_littlefs_spi_flash_wait_write_erase_complete(p_instance_ctrl);

        /* Write failed. Return IO error. Negative error codes are propagated to the user. */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (int) LFS_ERR_IO);

        rom_address = rom_address + erase_sector_size;       /* PRQA S 0488 # Advisory R-18.4 */
        iteration--;
    }

    return (int) LFS_ERR_OK;                                 /* PRQA S 5209 # Advisory R-4.6 */
}

/*******************************************************************************************************************//**
 * Stub function required by LittleFS. All calls immediately write/erase the lower layer.
 * @param[in]  c           Pointer to the LittleFS config block.
 * @retval     LFS_ERR_OK  Success.
 **********************************************************************************************************************/
int rm_littlefs_spi_flash_sync (const struct lfs_config * c) /* PRQA S 1503, 5209 # DP_MSR_R-2.1_UC1, R-4.6 */
{
    FSP_PARAMETER_NOT_USED(c);

    return (int) LFS_ERR_OK;                                 /* PRQA S 5209 # Advisory R-4.6 */
}

/*******************************************************************************************************************//**
 * @brief      Wait until the current program or erase operation completes.
 * @param      p_ctrl                   The instance control block
 * @retval     FSP_SUCCESS              Successfully waited.
 * @retval     FSP_ERR_TIMEOUT          Wait timed out.
 * @return                              See @ref Common_Error_Codes or HAL driver for other possible return codes or
 *                                      causes.
 *                                      This function calls
 *                                          * spi_flash_api_t::statusGet
 **********************************************************************************************************************/
static fsp_err_t rm_littlefs_spi_flash_wait_write_erase_complete (littlefs_spi_flash_instance_ctrl_t const * p_ctrl)
{
    spi_flash_status_t               status;
    fsp_err_t                        err;
    littlefs_spi_flash_cfg_t const * p_extend             = (littlefs_spi_flash_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    const spi_flash_instance_t     * p_spi_flash_instance = p_extend->p_lower_lvl;
    uint32_t status_polls_remaining = p_extend->poll_status_count;
    littlefs_spi_flash_callback_args_t args;

    status.write_in_progress = true;

    /* While the SPI driver is busy call the delay callback if defined. If timeout return error. */
    while (true)
    {
        err = p_spi_flash_instance->p_api->statusGet(p_spi_flash_instance->p_ctrl, &status);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

        /* Write complete, exit polling loop. */
        if (false == status.write_in_progress)
        {
            break;
        }

        /* Return timeout if no polls remain, including fail-fast case. */
        FSP_ERROR_RETURN(status_polls_remaining > 0U, FSP_ERR_TIMEOUT);

        /* If write in progress call the user defined callback function. */
        if (NULL != p_extend->p_callback)
        {
            args.event     = LITTLEFS_SPI_FLASH_EVENT_BUSY;
            args.p_context = p_extend->p_context;
            p_extend->p_callback(&args);
        }

        status_polls_remaining--;
    }

    return FSP_SUCCESS;
}
