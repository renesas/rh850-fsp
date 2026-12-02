/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <string.h>

#include "r_spi_flash_api.h"           /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_block_media_spi.h"
#include "rm_block_media_spi_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SPI" in ASCII, used to identify general RM_BLOCK_MEDIA_SPI control block */
#define BLOCK_MEDIA_SPI_OPEN    (0x51535049U)

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/* Block Media SPI function pointers   */
const block_media_api_t g_block_media_on_spi =     /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = RM_BLOCK_MEDIA_SPI_Open,        /* PRQA S 3635 # Advisory R-17.12 */
    .mediaInit   = RM_BLOCK_MEDIA_SPI_MediaInit,   /* PRQA S 3635 # Advisory R-17.12 */
    .read        = RM_BLOCK_MEDIA_SPI_Read,        /* PRQA S 3635 # Advisory R-17.12 */
    .write       = RM_BLOCK_MEDIA_SPI_Write,       /* PRQA S 3635 # Advisory R-17.12 */
    .erase       = RM_BLOCK_MEDIA_SPI_Erase,       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = RM_BLOCK_MEDIA_SPI_CallbackSet, /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = RM_BLOCK_MEDIA_SPI_StatusGet,   /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet     = RM_BLOCK_MEDIA_SPI_InfoGet,     /* PRQA S 3635 # Advisory R-17.12 */
    .close       = RM_BLOCK_MEDIA_SPI_Close,       /* PRQA S 3635 # Advisory R-17.12 */
};

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static fsp_err_t rm_block_media_spi_program(block_media_spi_instance_ctrl_t * p_instance_ctrl,
                                            uint8_t                         * p_device_address,
                                            uint8_t const                   * p_buffer,
                                            uint32_t const                    num_blocks);

static fsp_err_t rm_block_media_spi_rom_read(block_media_spi_instance_ctrl_t * p_instance_ctrl,
                                             uint8_t * const                   p_dest,
                                             uint32_t const                    start_block,
                                             uint32_t const                    num_blocks);

static void rm_block_media_call_callback(block_media_spi_instance_ctrl_t * p_instance_ctrl, block_media_event_t event);

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_BLOCK_MEDIA_SPI
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/******************************************************************************************************************//**
 * Parameter checking and Acquires mutex, then handles driver initialization at the HAL SPI layer and marking the
 * open flag in control block.
 *
 * Implements @ref block_media_api_t::open.
 *
 * @retval FSP_SUCCESS           Block media for SPI framework is successfully opened.
 * @retval FSP_ERR_ASSERTION     One of the input parameters or their data references may be null.
 * @retval FSP_ERR_ALREADY_OPEN  The channel specified has already been opened. See HAL driver for other possible causes.
 * @return                       See @ref RENESAS_ERROR_CODES or HAL driver for other possible return codes or causes.
 *                               This function calls
 *                                   * @ref spi_flash_api_t::open
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_Open (block_media_ctrl_t * const p_ctrl, block_media_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    block_media_spi_instance_ctrl_t * p_instance_ctrl = (block_media_spi_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ASSERT(NULL != ((block_media_spi_extended_cfg_t const *) p_cfg->p_extend)->p_spi); /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    block_media_spi_extended_cfg_t const * p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    spi_flash_instance_t const           * p_spi_flash    = (spi_flash_instance_t const *) p_extended_cfg->p_spi;

    /* Open the underlying driver. */
    fsp_err_t err = p_spi_flash->p_api->open(p_spi_flash->p_ctrl, p_spi_flash->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Populate the control structure */
    p_instance_ctrl->p_spi_flash = p_spi_flash;
    p_instance_ctrl->p_cfg       = p_cfg;

    /* Module is now open */
    p_instance_ctrl->open = BLOCK_MEDIA_SPI_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Retrieves module information.
 *
 * Implements @ref block_media_api_t::infoGet.
 *
 * @retval     FSP_SUCCESS                   Erase operation requested.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 * @retval     FSP_ERR_NOT_INITIALIZED       Module has not been initialized.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_InfoGet (block_media_ctrl_t * const p_ctrl, block_media_info_t * const p_info) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    block_media_spi_instance_ctrl_t const * p_instance_ctrl =
        (block_media_spi_instance_ctrl_t const *) p_ctrl;                                                   /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    block_media_spi_extended_cfg_t const * p_extended_cfg;
    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    p_info->num_sectors       = p_extended_cfg->block_count_total;
    p_info->sector_size_bytes = p_extended_cfg->block_size_bytes;
    p_info->write_protected   = false;
    p_info->reentrant         = false;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initializes the Block Media SPI Flash device.
 *
 * Implements @ref block_media_api_t::mediaInit.
 *
 * @retval     FSP_SUCCESS               Module is initialized and ready to access the memory device.
 * @retval     FSP_ERR_ASSERTION         An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN          Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_MediaInit (block_media_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    block_media_spi_instance_ctrl_t * p_instance_ctrl = (block_media_spi_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->initialized = true;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Reads a number of blocks from spi flash memory. By default, this is a function is blocking. Non-blocking operation
 * may be achieved by yielding control within the optional callback function.
 *
 * Implements @ref block_media_api_t::read.
 *
 * @retval  FSP_SUCCESS              SPI data read successfully
 * @retval  FSP_ERR_ASSERTION        p_ctrl or p_dest is NULL, or num_blocks is zero
 * @retval  FSP_ERR_NOT_OPEN         Block Media SPI  module is not yet open
 * @retval  FSP_ERR_INVALID_ADDRESS  Invalid address range for read operation
 * @retval  FSP_ERR_NOT_INITIALIZED  Block Media SPI  module is not yet initialized
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_Read (block_media_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                   uint8_t * const            p_dest,
                                   uint32_t const             start_block,
                                   uint32_t const             num_blocks)
{
    block_media_spi_instance_ctrl_t * p_instance_ctrl = (block_media_spi_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_dest);
    FSP_ASSERT(num_blocks > 0U);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    block_media_spi_extended_cfg_t const * p_extended_cfg;
    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t block_count = p_extended_cfg->block_count_total;

    /* Check if the address is within flash size */
    if (block_count < (start_block + num_blocks))
    {
        return FSP_ERR_INVALID_ADDRESS;
    }

    fsp_err_t err = rm_block_media_spi_rom_read(p_instance_ctrl, p_dest, start_block, num_blocks);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides driver status.
 *
 * Implements @ref block_media_api_t::statusGet.
 *
 * @retval  FSP_SUCCESS              Status stored in p_status.
 * @retval  FSP_ERR_ASSERTION        NULL pointer.
 * @retval  FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @return  See @ref RENESAS_ERROR_CODES or HAL driver for other possible return codes or causes.
 *          This function calls
 *              * @ref spi_flash_api_t::statusGet
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_StatusGet (block_media_ctrl_t * const p_ctrl, block_media_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    block_media_spi_instance_ctrl_t const * p_instance_ctrl =
        (block_media_spi_instance_ctrl_t const *) p_ctrl;                                                         /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Call the underlying driver. */
    block_media_spi_extended_cfg_t const * p_extended_cfg;
    spi_flash_instance_t const           * p_spi_flash;

    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    p_spi_flash    = (spi_flash_instance_t const *) p_extended_cfg->p_spi;

    spi_flash_status_t status;
    fsp_err_t          err = p_spi_flash->p_api->statusGet(p_spi_flash->p_ctrl, &status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    bool spi_driver_busy   = status.write_in_progress;
    bool block_driver_busy = p_instance_ctrl->read_in_progress || p_instance_ctrl->write_in_progress ||
                             p_instance_ctrl->erase_in_progress;

    p_status->media_inserted = true;
    p_status->initialized    = p_instance_ctrl->initialized;
    p_status->busy           = spi_driver_busy || block_driver_busy;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Writes provided data to a number of blocks of spi flash memory. By default, this is a function is blocking.
 * Non-blocking operation may be achieved by yielding control within the optional callback function.
 *
 * Implements @ref block_media_api_t::write.
 *
 * @retval  FSP_SUCCESS              Flash write finished successfully.
 * @retval  FSP_ERR_ASSERTION        p_ctrl or p_src is NULL. Or num_blocks is zero.
 * @retval  FSP_ERR_NOT_OPEN         Block media SPI Framework module is not yet initialized.
 * @retval  FSP_ERR_INVALID_ADDRESS  Invalid address range
 * @retval  FSP_ERR_NOT_INITIALIZED  Block Media SPI  module is not yet initialized
 *
 * @return  See @ref RENESAS_ERROR_CODES or HAL driver for other possible return codes or causes.
 *          This function calls
 *              * @ref spi_flash_api_t::write
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_Write (block_media_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    uint8_t const * const      p_src,
                                    uint32_t const             start_block,
                                    uint32_t const             num_blocks)
{
    block_media_spi_instance_ctrl_t * p_instance_ctrl = (block_media_spi_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_src);
    FSP_ASSERT(num_blocks > 0U);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    block_media_spi_extended_cfg_t const * p_extended_cfg;
    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Calculate the address of flash */
    uint32_t block_count = p_extended_cfg->block_count_total;

    /* Check if the address is within flash size */
    if (block_count < (start_block + num_blocks))
    {
        return FSP_ERR_INVALID_ADDRESS;
    }

    fsp_err_t err = FSP_SUCCESS;
    err = RM_BLOCK_MEDIA_SPI_Erase(p_instance_ctrl, start_block, num_blocks);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Write data into the block media SPI flash */
    uint32_t base_address = p_extended_cfg->base_address;
    uint32_t rom_address  = base_address + (p_extended_cfg->block_size_bytes * start_block);
    err = rm_block_media_spi_program(p_instance_ctrl, (uint8_t *) rom_address, p_src, num_blocks); /* PRQA S 0306 # Advisory R-11.4 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure. API not supported.
 *
 * Implements @ref block_media_api_t::callbackSet.
 *
 * @retval  FSP_ERR_UNSUPPORTED         API not supported by RM_BLOCK_MEDIA_SPI.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_CallbackSet (block_media_ctrl_t * const          p_ctrl,            /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                          void (                            * p_callback)(
                                              block_media_callback_args_t   * p_args),
                                          void * const                        p_context,         /* PRQA S 3673 # Advisory R-8.13 */
                                          block_media_callback_args_t * const p_callback_memory) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_callback);
    FSP_PARAMETER_NOT_USED(p_context);
    FSP_PARAMETER_NOT_USED(p_callback_memory);

    return FSP_ERR_UNSUPPORTED;
}

/******************************************************************************************************************//**
 * Closes the Block Media SPI device. Implements @ref block_media_api_t::close.
 *
 * @retval  FSP_SUCCESS           Successful close.
 * @retval  FSP_ERR_ASSERTION     One of the following parameters may be null: p_ctrl.
 * @retval  FSP_ERR_NOT_OPEN      Block media SPI Framework module is not yet initialized.
 * @return                        See @ref RENESAS_ERROR_CODES or HAL driver for other possible return codes or causes.
 *                                This function calls
 *                                    * @ref spi_flash_api_t::close
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_Close (block_media_ctrl_t * const p_ctrl)                              /* PRQA S 1505 # Advisory R-8.7 */
{
    block_media_spi_instance_ctrl_t * p_instance_ctrl = (block_media_spi_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Call lower level API. The error code is not checked here, since module close functions should never fail */
    p_instance_ctrl->p_spi_flash->p_api->close(p_instance_ctrl->p_spi_flash->p_ctrl);
    p_instance_ctrl->open        = 0U;
    p_instance_ctrl->initialized = false;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * This function erases blocks of the SPI device. By default, this is a function is blocking. Non-blocking operation
 * may be achieved by yielding control within the optional callback function.
 *
 * Implements @ref block_media_api_t::erase.
 *
 * @retval     FSP_SUCCESS                   Erase operation requested.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 * @retval     FSP_ERR_NOT_INITIALIZED       Module has not been initialized.
 * @retval     FSP_ERR_INVALID_ADDRESS       Invalid address range
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref spi_flash_api_t::erase
 *             * @ref spi_flash_api_t::statusGet
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_SPI_Erase (block_media_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    uint32_t const             start_block,
                                    uint32_t const             num_blocks)
{
    block_media_spi_extended_cfg_t const * p_extended_cfg;
    spi_flash_instance_t const           * p_spi_flash;
    uint8_t * rom_address;

    block_media_spi_instance_ctrl_t * p_instance_ctrl = (block_media_spi_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t block_count = p_extended_cfg->block_count_total;
    uint32_t block_size  = p_extended_cfg->block_size_bytes;

    /* Check if the address is within flash size */
    if (block_count < (start_block + num_blocks))
    {
        return FSP_ERR_INVALID_ADDRESS;
    }

#if BLOCK_MEDIA_SPI_CFG_PARAM_CHECKING_ENABLE

    /* Confirm start and end blocks are within range */
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    p_spi_flash = (spi_flash_instance_t const *) p_extended_cfg->p_spi;
    rom_address = (uint8_t *) (p_extended_cfg->base_address + (start_block * block_size)); /* PRQA S 0306 # Advisory R-11.4 */

    /* Erase the blocks, one at a time */
    fsp_err_t          err       = FSP_SUCCESS;
    uint32_t           iteration = num_blocks;
    spi_flash_status_t status;
    p_instance_ctrl->erase_in_progress = true;
    while ((iteration > 0U) && (FSP_SUCCESS == err))
    {
        err = p_spi_flash->p_api->erase(p_spi_flash->p_ctrl, rom_address, block_size);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        /* Wait until operation is in complete */
        err = p_spi_flash->p_api->statusGet(p_spi_flash->p_ctrl, &status);
        while ((FSP_SUCCESS == err) &&
               (true == status.write_in_progress))
        {
            /* Notify application of erase in progress */
            rm_block_media_call_callback(p_instance_ctrl, BLOCK_MEDIA_EVENT_POLL_STATUS);
            err = p_spi_flash->p_api->statusGet(p_spi_flash->p_ctrl, &status);
        }

        /* Calculate next block address */
        rom_address = rom_address + block_size; /* PRQA S 0488 # Advisory R-18.4 */
        iteration--;
    }

    /* Notify application of completion */
    p_instance_ctrl->erase_in_progress = false;
    block_media_event_t event =
        ((FSP_SUCCESS == err) ?
         BLOCK_MEDIA_EVENT_OPERATION_COMPLETE :
         BLOCK_MEDIA_EVENT_ERROR);
    rm_block_media_call_callback(p_instance_ctrl, event);

    return err;
}

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * This is the subroutine for the RM_BLOCK_MEDIA_SPI_Write API.
 *
 * @retval  FSP_SUCCESS             No parameter error found
 * @return                          See @ref RENESAS_ERROR_CODES or HAL driver for other possible return codes or causes.
 *                                  This function calls
 *                                      * @ref spi_flash_api_t::write
 *                                      * @ref spi_flash_api_t::statusGet
 **********************************************************************************************************************/
static fsp_err_t rm_block_media_spi_program (block_media_spi_instance_ctrl_t * p_instance_ctrl,
                                             uint8_t                         * p_device_address,
                                             uint8_t const                   * p_buffer,
                                             uint32_t const                    num_blocks)
{
    /* Instance and error data */
    fsp_err_t err = FSP_SUCCESS;
    spi_flash_instance_t const * p_spi_flash = p_instance_ctrl->p_spi_flash;
    uint32_t page_size = p_spi_flash->p_cfg->page_size_bytes;

    block_media_spi_extended_cfg_t const * p_extended_cfg;
    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t           byte_req  = num_blocks * (p_extended_cfg->block_size_bytes);
    uint32_t           iteration = byte_req / page_size;
    spi_flash_status_t status;

    /* Write data into the block media SPI flash */
    p_instance_ctrl->write_in_progress = true;
    while ((iteration > 0U) && (FSP_SUCCESS == err))
    {
        err = p_spi_flash->p_api->write(p_spi_flash->p_ctrl, p_buffer, p_device_address, page_size);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        err = p_spi_flash->p_api->statusGet(p_spi_flash->p_ctrl, &status);
        while ((FSP_SUCCESS == err) &&
               (true == status.write_in_progress))
        {
            /* Notify application of read in progress */
            rm_block_media_call_callback(p_instance_ctrl, BLOCK_MEDIA_EVENT_POLL_STATUS);
            err = p_spi_flash->p_api->statusGet(p_spi_flash->p_ctrl, &status);
        }

        p_device_address = p_device_address + page_size; /* PRQA S 0488, 1338 # Advisory R-18.4, Advisory R-17.8 */
        p_buffer         = p_buffer + page_size;         /* PRQA S 0488, 1338 # Advisory R-18.4, Advisory R-17.8 */
        iteration--;
    }

    /* Notify application of completion */
    p_instance_ctrl->write_in_progress = false;
    block_media_event_t event =
        ((FSP_SUCCESS == err) ?
         BLOCK_MEDIA_EVENT_OPERATION_COMPLETE :
         BLOCK_MEDIA_EVENT_ERROR);
    rm_block_media_call_callback(p_instance_ctrl, event);

    return err;
}

/*******************************************************************************************************************//**
 * This is the subroutine for the RM_BLOCK_MEDIA_SPI_READ API to read data from banks using ROM area.
 *
 * @retval  FSP_SUCCESS             No parameter error found
 **********************************************************************************************************************/
static fsp_err_t rm_block_media_spi_rom_read (block_media_spi_instance_ctrl_t * p_instance_ctrl,
                                              uint8_t * const                   p_dest,
                                              uint32_t const                    start_block,
                                              uint32_t const                    num_blocks)
{
    /* Calculate read address and size */
    block_media_spi_extended_cfg_t const * p_extended_cfg;
    p_extended_cfg = (block_media_spi_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t block_size   = p_extended_cfg->block_size_bytes;
    uint32_t base_address = p_extended_cfg->base_address;
    uint32_t read_bytes   = num_blocks * block_size;
    uint32_t rom_address  = base_address + (block_size * start_block);

    /* Read data from block media SPI flash */
    p_instance_ctrl->read_in_progress = true;
    (void) memcpy(p_dest, (uint8_t *) rom_address, read_bytes); /* PRQA S 0306 # Advisory R-11.4 */

    /* Notify application of completion */
    p_instance_ctrl->read_in_progress = false;
    rm_block_media_call_callback(p_instance_ctrl, BLOCK_MEDIA_EVENT_OPERATION_COMPLETE);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * This is the subroutine for validating and calling the application configured callback.
 **********************************************************************************************************************/
static void rm_block_media_call_callback (block_media_spi_instance_ctrl_t * p_instance_ctrl, block_media_event_t event) /* PRQA S 3673 # Advisory R-8.13 */
{
    void (* p_callback)(block_media_callback_args_t * p_args) = p_instance_ctrl->p_cfg->p_callback;

    if (NULL != p_callback)
    {
        block_media_callback_args_t args =
        {
            .event     = event,
            .p_context = p_instance_ctrl->p_cfg->p_context
        };

        p_callback(&args);
    }
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_BLOCK_MEDIA_SPI)
 **********************************************************************************************************************/
