/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_fatfs_block_media.h"      /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "FAT" in ASCII. */
#define FATFS_BLOCK_MEDIA_OPEN    (0x00464154U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_fatfs_block_media_callback(block_media_callback_args_t * p_args);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/** Drive registry - maps physical drive numbers to fatfs_block_media instance control blocks.
 *  Used by diskio.c to dispatch FatFS disk I/O calls to the correct block media instance. */
static fatfs_block_media_instance_ctrl_t * gp_fatfs_block_media_ctrl_registry[FATFS_BLOCK_MEDIA_MAX_VOLUMES] = {0};

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* API table for block media */
const fatfs_block_media_api_t g_fatfs_block_media_on_block_media = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = RM_FATFS_BLOCK_MEDIA_Open,                      /* PRQA S 3635 # Advisory R-17.12 */
    .close       = RM_FATFS_BLOCK_MEDIA_Close,                     /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = RM_FATFS_BLOCK_MEDIA_CallbackSet,               /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_FATFS_BLOCK_MEDIA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Opens the FatFS module. Opens the underlying block media device and registers the drive in
 * the FatFS disk I/O dispatch table.
 *
 * @retval     FSP_SUCCESS                     Module is available and is now open.
 * @retval     FSP_ERR_ASSERTION               An input parameter is invalid.
 * @retval     FSP_ERR_ALREADY_OPEN            Module has already been opened with this instance of the control
 *                                             structure.
 * @retval     FSP_ERR_INVALID_ARGUMENT        Drive number is out of range.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref block_media_api_t::open
 *             * @ref block_media_api_t::callbackSet
 **********************************************************************************************************************/
fsp_err_t RM_FATFS_BLOCK_MEDIA_Open (fatfs_block_media_ctrl_t * const      p_ctrl,                      /* PRQA S 1505 # Advisory R-8.7 */
                                     fatfs_block_media_cfg_t const * const p_cfg)
{
    fatfs_block_media_instance_ctrl_t * p_instance_ctrl = (fatfs_block_media_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if FATFS_BLOCK_MEDIA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_lower_lvl_block_media);
    FSP_ASSERT(NULL != p_cfg->p_lower_lvl_block_media->p_api);
    FSP_ASSERT(NULL != p_cfg->p_lower_lvl_block_media->p_ctrl);
    FSP_ASSERT(NULL != p_cfg->p_lower_lvl_block_media->p_cfg);
    FSP_ERROR_RETURN(FATFS_BLOCK_MEDIA_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(p_cfg->drive_number < FATFS_BLOCK_MEDIA_MAX_VOLUMES, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
#endif

    /* Store configuration */
    p_instance_ctrl->p_cfg         = p_cfg;
    p_instance_ctrl->p_block_media = p_cfg->p_lower_lvl_block_media;
    p_instance_ctrl->p_callback    = p_cfg->p_callback;
    p_instance_ctrl->p_context     = p_cfg->p_context;

    /* Open the underlying block media device */
    block_media_instance_t const * p_block_media = p_cfg->p_lower_lvl_block_media;
    err = p_block_media->p_api->open(p_block_media->p_ctrl, p_block_media->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set callback so block media events are forwarded to this module */
    err =
        p_block_media->p_api->callbackSet(p_block_media->p_ctrl, rm_fatfs_block_media_callback, p_instance_ctrl, NULL); /* PRQA S 3635 # Advisory R-17.12 */

    /* FSP_ERR_UNSUPPORTED is OK - some block media implementations don't support callbacks */
    if ((FSP_SUCCESS != err) && (FSP_ERR_UNSUPPORTED != err))
    {
        /* Close on error */
        p_block_media->p_api->close(p_block_media->p_ctrl);

        return err;
    }

    /* Register this instance in the drive registry for disk I/O dispatch */
    gp_fatfs_block_media_ctrl_registry[p_cfg->drive_number] = p_instance_ctrl;

    /* Mark module as open */
    p_instance_ctrl->open = FATFS_BLOCK_MEDIA_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the FatFS module. Closes the underlying block media device and unregisters the drive
 * from the FatFS disk I/O dispatch table.
 *
 * @retval     FSP_SUCCESS                   Successful close.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *         This function calls:
 *             * @ref block_media_api_t::close
 **********************************************************************************************************************/
fsp_err_t RM_FATFS_BLOCK_MEDIA_Close (fatfs_block_media_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    fatfs_block_media_instance_ctrl_t * p_instance_ctrl = (fatfs_block_media_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if FATFS_BLOCK_MEDIA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(FATFS_BLOCK_MEDIA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Unregister from drive registry */
    uint8_t drive_number = p_instance_ctrl->p_cfg->drive_number;
    if (drive_number < FATFS_BLOCK_MEDIA_MAX_VOLUMES) /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        gp_fatfs_block_media_ctrl_registry[drive_number] = NULL;
    }

    /* Close the underlying block media device */
    block_media_instance_t const * p_block_media = p_instance_ctrl->p_block_media;
    if (NULL != p_block_media)
    {
        err = p_block_media->p_api->close(p_block_media->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Clear state */
    p_instance_ctrl->p_block_media = NULL;
    p_instance_ctrl->p_callback    = NULL;
    p_instance_ctrl->p_context     = NULL;
    p_instance_ctrl->p_cfg         = NULL;

    /* Clear open flag last (after successful close) */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback and context. Can be called after RM_FATFS_BLOCK_MEDIA_Open().
 *
 * @retval     FSP_SUCCESS                   Callback updated successfully.
 * @retval     FSP_ERR_ASSERTION             An input parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN              Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_FATFS_BLOCK_MEDIA_CallbackSet (fatfs_block_media_ctrl_t * const        p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                            void (                                * p_callback)(
                                                fatfs_block_media_callback_args_t * p_args),
                                            void const * const                      p_context,
                                            fatfs_block_media_callback_args_t     * p_callback_memory)
{
    fatfs_block_media_instance_ctrl_t * p_instance_ctrl = (fatfs_block_media_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if FATFS_BLOCK_MEDIA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(FATFS_BLOCK_MEDIA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_FATFS_BLOCK_MEDIA)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Callback function invoked by the block media driver. Forwards events to the user callback if configured.
 *
 * @param[in]  p_args    Pointer to callback arguments from block media driver.
 **********************************************************************************************************************/
static void rm_fatfs_block_media_callback (block_media_callback_args_t * p_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    fatfs_block_media_instance_ctrl_t const * p_instance_ctrl =
        (fatfs_block_media_instance_ctrl_t const *) p_args->p_context;           /* PRQA S 0316 # Advisory R-11.5 */

    if ((NULL != p_instance_ctrl) && (NULL != p_instance_ctrl->p_callback))
    {
        fatfs_block_media_callback_args_t args;
        args.event     = p_args->event;
        args.p_context = p_instance_ctrl->p_context;

        fatfs_block_media_callback_args_t * p_args_memory = p_instance_ctrl->p_callback_memory;
        if (NULL == p_args_memory)
        {
            p_instance_ctrl->p_callback(&args);
        }
        else
        {
            /* Save and restore callback memory for nested interrupt safety */
            fatfs_block_media_callback_args_t args_saved = *p_args_memory;
            *p_args_memory = args;
            p_instance_ctrl->p_callback(p_args_memory);
            *p_args_memory = args_saved;
        }
    }
}

/***********************************************************************************************************************
 * Drive Registry Access Functions (used by diskio.c)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Retrieves the fatfs_block_media instance control block registered for a given physical drive number.
 *
 * @param[in]  drive_number    Physical drive number (0 to FATFS_BLOCK_MEDIA_MAX_VOLUMES-1)
 *
 * @return  Pointer to the instance control block, or NULL if no instance is registered for the drive.
 **********************************************************************************************************************/
fatfs_block_media_instance_ctrl_t * rm_fatfs_block_media_get_ctrl (uint8_t drive_number) /* PRQA S 3408 # DP_MSR_R-8.4_UC1*/
{
    if (drive_number < FATFS_BLOCK_MEDIA_MAX_VOLUMES)                                    /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        return gp_fatfs_block_media_ctrl_registry[drive_number];
    }

    return NULL;
}
