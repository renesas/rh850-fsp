/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_audio.h"                  /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_audio_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "AUDI" in ASCII, used to determine if driver is open. */
#define AUDIO_OPEN    (0x41554449U)

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/
const audio_api_t g_audio_on_audio =     /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = RM_AUDIO_Open,        /* PRQA S 3635 # Advisory R-17.12 */
    .playback    = RM_AUDIO_Playback,    /* PRQA S 3635 # Advisory R-17.12 */
    .stop        = RM_AUDIO_Stop,        /* PRQA S 3635 # Advisory R-17.12 */
    .record      = RM_AUDIO_Record,      /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = RM_AUDIO_StatusGet,   /* PRQA S 3635 # Advisory R-17.12 */
    .mute        = RM_AUDIO_Mute,        /* PRQA S 3635 # Advisory R-17.12 */
    .close       = RM_AUDIO_Close,       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = RM_AUDIO_CallbackSet, /* PRQA S 3635 # Advisory R-17.12 */
};

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_audio_call_callback(audio_instance_ctrl_t const * p_ctrl, audio_event_t event);
void        rm_audio_i2s_callback(i2s_callback_args_t * p_args);

/* PRQA S 1513 ++ # DP_MSR_R-8.5_UC1 */
extern fsp_err_t rm_audio_start_codec_hw(audio_instance_ctrl_t * p_ctrl);

/* PRQA S 1513 -- */
static void rm_audio_close_i2c(audio_instance_ctrl_t const * p_instance_ctrl);

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup AUDIO
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Opens the Audio. Implements @ref audio_api_t::open.
 *
 * This function call Open API of I2S and the configurations specified in i2s_cfg_t.
 *
 * @retval FSP_SUCCESS                     Ready for Audio communication.
 * @retval FSP_ERR_ASSERTION               The pointer to p_ctrl or p_cfg is null.
 * @retval FSP_ERR_ABORTED                 I2C message transmission incomplete.
 * @retval FSP_ERR_ALREADY_OPEN            The control block has already been opened.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Open (audio_ctrl_t * const p_ctrl, audio_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err;

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_cfg->p_extend;
    FSP_ASSERT(NULL != p_extend->p_ssi);
    if (AUDIO_CODEC_TYPE_CUSTOM != p_extend->codec_type)
    {
        FSP_ASSERT(NULL != p_extend->p_iic_master);
    }
#else
    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Store pointer to configuration structure */
    p_instance_ctrl->p_cfg = p_cfg;

    if (AUDIO_CODEC_TYPE_CUSTOM != p_extend->codec_type)
    {
        /* Call API open for start set up I2C master driver*/
        err = p_extend->p_iic_master->p_api->open(p_extend->p_iic_master->p_ctrl, p_extend->p_iic_master->p_cfg);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        /* Set up the codec hardware control by I2C */
        err = rm_audio_start_codec_hw(p_instance_ctrl);
        if (FSP_SUCCESS != err)
        {
            /* Release the I2C instance opened above; the codec has not been configured yet. */
            rm_audio_close_i2c(p_instance_ctrl);
        }

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Call API open for start set up in SSI driver*/
    err = p_extend->p_ssi->p_api->open(p_extend->p_ssi->p_ctrl, p_extend->p_ssi->p_cfg);
    if (FSP_SUCCESS != err)
    {
        /* Release the I2C instance, if one was opened (CUSTOM codec: no-op). */
        rm_audio_close_i2c(p_instance_ctrl);
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Call API callbackSet for call callback function from SSI Driver */
    err = p_extend->p_ssi->p_api->callbackSet(p_extend->p_ssi->p_ctrl,
                                              rm_audio_i2s_callback, /* PRQA S 3635 # Advisory R-17.12 */
                                              p_instance_ctrl,
                                              NULL);
    if (FSP_SUCCESS != err)
    {
        /* Release the SSI and, if opened, the I2C instance. */
        rm_audio_close_i2c(p_instance_ctrl);
        p_extend->p_ssi->p_api->close(p_extend->p_ssi->p_ctrl);
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Initialize the audio mode operation */
    p_instance_ctrl->audio_mode = AUDIO_MODE_NONE;

    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_callback_memory = NULL;
    p_instance_ctrl->open              = AUDIO_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Playback the Audio. Implements @ref audio_api_t::playback.
 *
 * This function call Write API of I2S and the configurations specified in i2s_cfg_t.
 *
 * @retval FSP_SUCCESS                     Ready for Audio Playback.
 * @retval FSP_ERR_ASSERTION               The pointer to p_ctrl or p_buffer was null, or bytes requested was 0.
 * @retval FSP_ERR_NOT_OPEN                The channel is not opened.
 * @retval FSP_ERR_IN_USE                  The audio mode is incorrect.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Playback (audio_ctrl_t * const p_ctrl, void const * const p_buffer, uint32_t length) /* PRQA S 1505 # Advisory R-8.7 */
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err;

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_buffer);
    FSP_ASSERT(0U < length);
#endif

    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(AUDIO_MODE_NONE == p_instance_ctrl->audio_mode, FSP_ERR_IN_USE);

    /* Call API write of SSI driver for transmit the pcm data */
    err = p_extend->p_ssi->p_api->write(p_extend->p_ssi->p_ctrl, p_buffer, length);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set the audio mode operation is playback */
    p_instance_ctrl->audio_mode = AUDIO_MODE_PLAYBACK;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop the Audio. Implements @ref audio_api_t::stop.
 *
 * This function stops the audio operation and resets the mode.
 *
 * @retval FSP_SUCCESS                     Ready for Audio stop.
 * @retval FSP_ERR_ASSERTION               The pointer to p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN                The channel is not opened.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Stop (audio_ctrl_t * const p_ctrl)                           /* PRQA S 1505 # Advisory R-8.7 */
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err;

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call API stop for disables both transmission and reception, and disables any transfer instances used */
    err = p_extend->p_ssi->p_api->stop(p_extend->p_ssi->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Call audio callback if audio is stop*/
    rm_audio_call_callback(p_instance_ctrl, AUDIO_EVENT_STOP);

    /* Set the audio mode operation is none */
    p_instance_ctrl->audio_mode = AUDIO_MODE_NONE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Record the Audio. Implements @ref audio_api_t::record.
 *
 * This function call Read API of I2S and the configurations specified in i2s_cfg_t.
 *
 * @retval FSP_SUCCESS                     Ready for Audio Record.
 * @retval FSP_ERR_ASSERTION               The pointer to p_ctrl or p_buffer was null, or bytes requested was 0.
 * @retval FSP_ERR_NOT_OPEN                The channel is not opened.
 * @retval FSP_ERR_IN_USE                  The audio mode is incorrect.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Record (audio_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t length) /* PRQA S 1505 # Advisory R-8.7 */
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err;

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_buffer);
    FSP_ASSERT(0U < length);
#endif

    FSP_ERROR_RETURN(AUDIO_MODE_NONE == p_instance_ctrl->audio_mode, FSP_ERR_IN_USE);

    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call API read of SSI driver for receive the pcm data */
    err = p_extend->p_ssi->p_api->read(p_extend->p_ssi->p_ctrl, p_buffer, length);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set the audio mode operation is record */
    p_instance_ctrl->audio_mode = AUDIO_MODE_RECORD;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get output status the Audio. Implements @ref audio_api_t::statusGet.
 *
 * This function retrieves the current audio output status and mode from the audio middleware control structure.
 *
 * @retval FSP_SUCCESS                     Ready for Audio get status.
 * @retval FSP_ERR_NOT_OPEN                The channel is not opened.
 * @retval FSP_ERR_ASSERTION               The pointer to p_ctrl was null.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_StatusGet (audio_ctrl_t * const p_ctrl, audio_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    audio_instance_ctrl_t const * p_instance_ctrl = (audio_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_status);
#endif

    p_status->mode = p_instance_ctrl->audio_mode;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Mutes Audio on the next frame boundary. Implements @ref audio_api_t::mute.
 *
 * Data is still written while mute is enabled, but the transmit line outputs zeros.
 *
 * @retval FSP_SUCCESS           Transmission is muted.
 * @retval FSP_ERR_ASSERTION     The pointer to p_ctrl was null.
 * @retval FSP_ERR_NOT_OPEN      The channel is not opened.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Mute (audio_ctrl_t * const p_ctrl, audio_mute_t const mute_enable)       /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    audio_instance_ctrl_t const * p_instance_ctrl = (audio_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err;

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call API Mute of SSI driver */
    err = p_extend->p_ssi->p_api->mute(p_extend->p_ssi->p_ctrl, (i2s_mute_t) mute_enable);                   /* PRQA S 4322 # Advisory R-10.5 */

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Close the Audio. Implements @ref audio_api_t::close.
 *
 * This function call Close API of I2S.
 *
 * The SSI and, unless the codec is user-managed, the I2C instance are always both closed and the Audio instance is
 * always marked closed, even if one of the lower-level closes fails. The first failure is returned.
 *
 * @retval FSP_SUCCESS                     Close for Audio communication.
 * @retval FSP_ERR_ASSERTION               The pointer to p_ctrl was null.
 * @retval FSP_ERR_NOT_OPEN                The channel is not opened.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Close (audio_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err;
#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Close every lower-level instance even if one of them fails, then mark this instance closed. The lower drivers
     * mark themselves closed before they can fail, so leaving this instance open would not allow a retry. */
    err = p_extend->p_ssi->p_api->close(p_extend->p_ssi->p_ctrl);

    if (AUDIO_CODEC_TYPE_CUSTOM != p_extend->codec_type)
    {
        fsp_err_t err_iic = p_extend->p_iic_master->p_api->close(p_extend->p_iic_master->p_ctrl);

        /* Report the first failure. */
        if (FSP_SUCCESS == err)
        {
            err = err_iic;
        }
    }

    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 * Implements audio_api_t::callbackSet
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_CallbackSet (audio_ctrl_t * const          p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                void (                      * p_callback)(audio_callback_args_t * p_args),
                                void * const                  p_context,
                                audio_callback_args_t * const p_callback_memory)
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if AUDIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(AUDIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup AUDIO)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to Audio instance control block
 * @param[in]     event      Event code
 **********************************************************************************************************************/
static void rm_audio_call_callback (audio_instance_ctrl_t const * p_ctrl, audio_event_t event)
{
    audio_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    audio_callback_args_t * p_args = p_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->event     = event;
    p_args->p_context = p_ctrl->p_context;

    /* If the project is not Trustzone Secure, then it will never need to change security state in order to call the callback. */
    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Audio callback function from SSI Driver
 **********************************************************************************************************************/
void rm_audio_i2s_callback (i2s_callback_args_t * p_args)                                  /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    audio_instance_ctrl_t * p_instance_ctrl = (audio_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */

    /* Check whether audio playback is starting */
    if ((AUDIO_MODE_PLAYBACK == p_instance_ctrl->audio_mode) && (I2S_EVENT_IDLE == p_args->event))
    {
        /* Call audio callback if audio playback is complete */
        rm_audio_call_callback(p_instance_ctrl, AUDIO_EVENT_PLAYBACK_COMPLETE);
        p_instance_ctrl->audio_mode = AUDIO_MODE_NONE;
    }

    /* Check whether audio record is starting */
    else if ((AUDIO_MODE_RECORD == p_instance_ctrl->audio_mode) && (I2S_EVENT_IDLE == p_args->event))
    {
        /* Call audio callback if audio record is complete */
        rm_audio_call_callback(p_instance_ctrl, AUDIO_EVENT_RECORD_COMPLETE);
        p_instance_ctrl->audio_mode = AUDIO_MODE_NONE;
    }
    else
    {
        /* Nothing to do */
    }
}

/*******************************************************************************************************************//**
 * Close the I2C instance used for codec control.
 **********************************************************************************************************************/
static void rm_audio_close_i2c (audio_instance_ctrl_t const * p_instance_ctrl)
{
    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    if (AUDIO_CODEC_TYPE_CUSTOM != p_extend->codec_type)
    {
        /* Call the I2C master driver close API. */
        p_extend->p_iic_master->p_api->close(p_extend->p_iic_master->p_ctrl);
    }
}
