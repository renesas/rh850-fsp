/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_block_media_mmc.h"        /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_block_media_mmc_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "MESD" in ASCII. */
#define BLOCK_MEDIA_MMC_OPEN    (0x4D454D53U)

/** MMCA error event mask (aggregate of all error/timeout bit-flag events) */
#define RM_BLOCK_MEDIA_MMC_PRV_MMCA_ERROR_MASK                                             \
    ((uint32_t) MMCA_EVENT_COMMAND_ERROR | (uint32_t) MMCA_EVENT_BUFFER_ACCESS_ERROR |     \
     (uint32_t) MMCA_EVENT_WRITE_DATA_ERROR | (uint32_t) MMCA_EVENT_READ_ERROR |           \
     (uint32_t) MMCA_EVENT_RESPONSE_INDEX_ERROR | (uint32_t) MMCA_EVENT_RESPONSE_ERROR |   \
     (uint32_t) MMCA_EVENT_CRC_STATUS_TIMEOUT | (uint32_t) MMCA_EVENT_WRITE_DATA_TIMEOUT | \
     (uint32_t) MMCA_EVENT_READ_TIMEOUT | (uint32_t) MMCA_EVENT_RESPONSE_BUSY_TIMEOUT |    \
     (uint32_t) MMCA_EVENT_RESPONSE_TIMEOUT)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void rm_block_media_mmc_callback(mmca_callback_args_t * p_args);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

const block_media_api_t g_block_media_on_mmc =     /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = RM_BLOCK_MEDIA_MMC_Open,        /* PRQA S 3635 # Advisory R-17.12 */
    .mediaInit   = RM_BLOCK_MEDIA_MMC_MediaInit,   /* PRQA S 3635 # Advisory R-17.12 */
    .read        = RM_BLOCK_MEDIA_MMC_Read,        /* PRQA S 3635 # Advisory R-17.12 */
    .write       = RM_BLOCK_MEDIA_MMC_Write,       /* PRQA S 3635 # Advisory R-17.12 */
    .erase       = RM_BLOCK_MEDIA_MMC_Erase,       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = RM_BLOCK_MEDIA_MMC_CallbackSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet     = RM_BLOCK_MEDIA_MMC_InfoGet,     /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = RM_BLOCK_MEDIA_MMC_StatusGet,   /* PRQA S 3635 # Advisory R-17.12 */
    .close       = RM_BLOCK_MEDIA_MMC_Close,       /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_BLOCK_MEDIA_MMC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Opens the module.
 *
 * Implements @ref block_media_api_t::open().
 *
 * @retval     FSP_SUCCESS                     Module is available and is now open.
 * @retval     FSP_ERR_ASSERTION               An input parameter is invalid.
 * @retval     FSP_ERR_ALREADY_OPEN            Module has already been opened with this instance of the control
 *                                             structure.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref mmca_api_t::open
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_Open (block_media_ctrl_t * const p_ctrl, block_media_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    block_media_mmc_instance_ctrl_t * p_instance_ctrl = (block_media_mmc_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    FSP_ASSERT(NULL != p_extended_cfg->p_mmca);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif
    p_instance_ctrl->p_cfg = p_cfg;

    /* Open the underlying MMCA driver. */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;
    fsp_err_t               err    = p_mmca->p_api->open(p_mmca->p_ctrl, p_mmca->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set callback and context pointers, if configured */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = (void *) p_cfg->p_context; /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
    p_instance_ctrl->p_callback_memory = NULL;

    /* This module is now open. */
    p_instance_ctrl->initialized = false;
    p_instance_ctrl->open        = BLOCK_MEDIA_MMC_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initializes the eMMC device.  This procedure requires several sequential commands.  This function blocks
 * until all identification and configuration commands are complete.
 *
 * Implements @ref block_media_api_t::mediaInit().
 *
 * @retval     FSP_SUCCESS               Module is initialized and ready to access the memory device.
 * @retval     FSP_ERR_ASSERTION         An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN          Module is not open.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref mmca_api_t::mediaInit
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_MediaInit (block_media_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    block_media_mmc_instance_ctrl_t * p_instance_ctrl = (block_media_mmc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call the underlying MMCA driver. */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;
    mmca_device_t           device;
    fsp_err_t               err = p_mmca->p_api->mediaInit(p_mmca->p_ctrl, &device);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_instance_ctrl->sector_count      = device.sector_count;
    p_instance_ctrl->sector_size_bytes = device.sector_size_bytes;
    p_instance_ctrl->initialized       = true;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads data from an eMMC device.  Implements @ref block_media_api_t::read().
 *
 * @retval     FSP_SUCCESS                   Data read successfully.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 * @retval     FSP_ERR_NOT_INITIALIZED       Module has not been initialized.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref mmca_api_t::read
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_Read (block_media_ctrl_t * const p_ctrl,         /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                   uint8_t * const            p_dest_address, /* PRQA S 3673 # Advisory R-8.13 */
                                   uint32_t const             block_address,  /* PRQA S 3673 # Advisory R-8.13 */
                                   uint32_t const             num_blocks)     /* PRQA S 3673 # Advisory R-8.13 */
{
    block_media_mmc_instance_ctrl_t const * p_instance_ctrl =
        (block_media_mmc_instance_ctrl_t const *) p_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_dest_address);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;

    /* Call the underlying driver. */
    fsp_err_t err = p_mmca->p_api->read(p_mmca->p_ctrl, p_dest_address, block_address, num_blocks);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Writes data to an eMMC device. Implements @ref block_media_api_t::write().
 *
 * @retval     FSP_SUCCESS                   Write finished successfully.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 * @retval     FSP_ERR_NOT_INITIALIZED       Module has not been initialized.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref mmca_api_t::write
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_Write (block_media_ctrl_t * const p_ctrl,        /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                    uint8_t const * const      p_src_address, /* PRQA S 3673 # Advisory R-8.13 */
                                    uint32_t const             block_address, /* PRQA S 3673 # Advisory R-8.13 */
                                    uint32_t const             num_blocks)    /* PRQA S 3673 # Advisory R-8.13 */
{
    block_media_mmc_instance_ctrl_t const * p_instance_ctrl =
        (block_media_mmc_instance_ctrl_t const *) p_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_src_address);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;

    /* Call the underlying driver. */
    fsp_err_t err = p_mmca->p_api->write(p_mmca->p_ctrl, p_src_address, block_address, num_blocks);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Erases sectors of an eMMC device.  Implements @ref block_media_api_t::erase().
 *
 * @retval     FSP_SUCCESS                   Erase operation requested.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 * @retval     FSP_ERR_NOT_INITIALIZED       Module has not been initialized.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref mmca_api_t::erase
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_Erase (block_media_ctrl_t * const p_ctrl,        /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                    uint32_t const             block_address, /* PRQA S 3673 # Advisory R-8.13 */
                                    uint32_t const             num_blocks)    /* PRQA S 3673 # Advisory R-8.13 */
{
    block_media_mmc_instance_ctrl_t const * p_instance_ctrl =
        (block_media_mmc_instance_ctrl_t const *) p_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;

    /* Call the underlying driver. */
    fsp_err_t err = p_mmca->p_api->erase(p_mmca->p_ctrl, block_address, num_blocks);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref block_media_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_CallbackSet (block_media_ctrl_t * const          p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                          void (                            * p_callback)(
                                              block_media_callback_args_t   * p_args),
                                          void * const                        p_context,
                                          block_media_callback_args_t * const p_callback_memory)
{
    block_media_mmc_instance_ctrl_t * p_instance_ctrl = (block_media_mmc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides driver status.  Implements @ref block_media_api_t::statusGet().
 *
 * @retval     FSP_SUCCESS                   Status stored in p_status.
 * @retval     FSP_ERR_ASSERTION             NULL pointer.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_StatusGet (block_media_ctrl_t * const p_api_ctrl, block_media_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    block_media_mmc_instance_ctrl_t const * p_instance_ctrl =
        (block_media_mmc_instance_ctrl_t const *) p_api_ctrl;                                                         /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;

    /* Call the underlying driver. */
    mmca_status_t status;
    fsp_err_t     err = p_mmca->p_api->statusGet(p_mmca->p_ctrl, &status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* eMMC is soldered on the board - always present */
    p_status->media_inserted = true;
    p_status->initialized    = p_instance_ctrl->initialized;
    p_status->busy           = status.transfer_in_progress;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Retrieves module information.  Implements @ref block_media_api_t::infoGet().
 *
 * @retval     FSP_SUCCESS                   Erase operation requested.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 * @retval     FSP_ERR_NOT_INITIALIZED       Module has not been initialized.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_InfoGet (block_media_ctrl_t * const p_ctrl, block_media_info_t * const p_info) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    block_media_mmc_instance_ctrl_t const * p_instance_ctrl =
        (block_media_mmc_instance_ctrl_t const *) p_ctrl;                                                   /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED);
#endif

    p_info->sector_size_bytes = p_instance_ctrl->sector_size_bytes;
    p_info->num_sectors       = p_instance_ctrl->sector_count;
    p_info->reentrant         = false;
    p_info->write_protected   = false; /* eMMC does not have a write-protect switch */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes an open eMMC device.  Implements @ref block_media_api_t::close().
 *
 * @retval     FSP_SUCCESS                   Successful close.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_BLOCK_MEDIA_MMC_Close (block_media_ctrl_t * const p_ctrl)                              /* PRQA S 1505 # Advisory R-8.7 */
{
    block_media_mmc_instance_ctrl_t * p_instance_ctrl = (block_media_mmc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if BLOCK_MEDIA_MMC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(BLOCK_MEDIA_MMC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->open = 0U;

    block_media_mmc_extended_cfg_t const * p_extended_cfg =
        (block_media_mmc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call the underlying driver. */
    mmca_instance_t const * p_mmca = p_extended_cfg->p_mmca;
    p_mmca->p_api->close(p_mmca->p_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_BLOCK_MEDIA_MMC)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Passes callback event from the lower level MMCA driver to the user.
 *
 * @param[in] p_args              MMCA callback arguments.
 **********************************************************************************************************************/
void rm_block_media_mmc_callback (mmca_callback_args_t * p_args)     /* PRQA S 1503, 3673 # Advisory R-2.1 & Advisory R-8.13 */
{
    block_media_mmc_instance_ctrl_t const * p_instance_ctrl =
        (block_media_mmc_instance_ctrl_t const *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */

    if ((NULL == p_instance_ctrl) || (NULL == p_instance_ctrl->p_callback))
    {
        return;
    }

    block_media_callback_args_t args;
    (void) memset(&args, 0, sizeof(block_media_callback_args_t));
    args.p_context = p_instance_ctrl->p_context;

    mmca_event_t event = p_args->event;

    /* Handle DMA completion events (special event codes, not bit-flags) */
    if ((MMCA_EVENT_DMA_TX_COMPLETED == event) || (MMCA_EVENT_DMA_RX_COMPLETED == event))
    {
        args.event = BLOCK_MEDIA_EVENT_OPERATION_COMPLETE;
    }
    else if (MMCA_EVENT_INITIALIZATION == event)
    {

        /* No block media event for initialization - ignore */
        return;
    }
    else
    {
        /* Handle bit-flag events */
        uint32_t event_flags = (uint32_t) event;

        /* PRQA S 4342, 4394 ++ # Advisory R-10.5 & DP_MSR_R-10.8_UC1 */
        if (0U != (event_flags &
                   ((uint32_t) MMCA_EVENT_DATA_TRANSMISSION_COMPLETE | (uint32_t) MMCA_EVENT_BUFFER_READ_COMPLETE |
                    (uint32_t) MMCA_EVENT_COMMAND_RESPONSE_COMPLETE)))
        {
            args.event =
                (block_media_event_t) ((uint32_t) args.event | (uint32_t) BLOCK_MEDIA_EVENT_OPERATION_COMPLETE);
        }

        if (0U != (event_flags & RM_BLOCK_MEDIA_MMC_PRV_MMCA_ERROR_MASK))
        {
            args.event = (block_media_event_t) ((uint32_t) args.event | (uint32_t) BLOCK_MEDIA_EVENT_ERROR);
        }

        /* PRQA S 4342, 4394 -- */
    }

    if (0U != (uint32_t) args.event)
    {
        block_media_callback_args_t   callback_args;
        block_media_callback_args_t * p_args_memory = p_instance_ctrl->p_callback_memory;

        if (NULL == p_args_memory)
        {
            /* Store on stack */
            p_args_memory = &callback_args;
        }
        else
        {
            /* Save current arguments on the stack in case this is a nested interrupt */
            callback_args = *p_args_memory;
        }

        p_args_memory->event     = args.event;
        p_args_memory->p_context = p_instance_ctrl->p_context;

        p_instance_ctrl->p_callback(p_args_memory);

        if (NULL != p_instance_ctrl->p_callback_memory)
        {
            /* Restore callback memory in case this is a nested interrupt */
            *p_instance_ctrl->p_callback_memory = callback_args;
        }
    }
}
