/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_AUDIO_INTERFACES
 * @defgroup AUDIO_MW_API Audio Middleware Interface
 * @brief Interface for audio functions.
 *
 * @section AUDIO_API_SUMMARY Summary
 * The Audio interface provides APIs to configure, control, and monitor audio functions.
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_AUDIO_API_H
#define RM_AUDIO_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can trigger a callback function */
typedef enum e_audio_event
{
    AUDIO_EVENT_PLAYBACK_COMPLETE = 0, ///< Communication playback is complete
    AUDIO_EVENT_RECORD_COMPLETE,       ///< Communication record is complete
    AUDIO_EVENT_STOP,                  ///< Communication is stopped
} audio_event_t;

/** Mute audio samples. */
typedef enum e_audio_mute
{
    AUDIO_MUTE_OFF = 0,                ///< Disable mute
    AUDIO_MUTE_ON  = 1,                ///< Enable mute
} audio_mute_t;

/** Audio operating modes */
typedef enum e_audio_mode
{
    AUDIO_MODE_NONE = 0,               ///< No operation
    AUDIO_MODE_PLAYBACK,               ///< Playback mode
    AUDIO_MODE_RECORD,                 ///< Record mode
} audio_mode_t;

/** Current audio status. */
typedef struct st_audio_status
{
    audio_mode_t mode;                 ///< Current audio operating mode.
} audio_status_t;

/** Callback function parameter data */
typedef struct st_audio_callback_args
{
    audio_event_t event;               ///< The event can be used to identify what caused the callback.

    /** Placeholder for user data.*/
    void * p_context;
} audio_callback_args_t;

/** Audio control block. Allocate an instance specific control block to pass into the Audio API calls.
 * - audio_instance_ctrl_t
 */
typedef void audio_ctrl_t;

/** User configuration structure, used in open function */
typedef struct st_audio_cfg
{
    /** Callback function invoked for audio events. Set to NULL if no completion notification is required. */
    void (* p_callback)(audio_callback_args_t * p_args);

    void * p_context;                  ///< Placeholder for user data.

    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} audio_cfg_t;

/** Audio functions implemented by the Audio drivers will follow this API. */
typedef struct st_audio_api
{
    /** Initial configuration.
     *
     * @param[in]   p_ctrl     Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(audio_ctrl_t * const p_ctrl, audio_cfg_t const * const p_cfg);

    /** Playback Audio Data.
     *
     * @param[in]   p_ctrl        Control block set in @ref audio_api_t::open call for this instance.
     * @param[in]   p_buffer      Pointer to the audio buffer.
     * @param[in]   length        Number of bytes in the buffer.
     */
    fsp_err_t (* playback)(audio_ctrl_t * const p_ctrl, void const * const p_buffer, uint32_t length);

    /** Stop Audio Data.
     *
     * @param[in]   p_ctrl     Control block set in @ref audio_api_t::open call for this instance.
     */
    fsp_err_t (* stop)(audio_ctrl_t * const p_ctrl);

    /** Record Audio Data.
     *
     * @param[in]   p_ctrl        Control block set in @ref audio_api_t::open call for this instance.
     * @param[in]   p_buffer      Pointer to the audio buffer.
     * @param[in]   length        Number of bytes in the buffer.
     */
    fsp_err_t (* record)(audio_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t length);

    /** Get output status of Audio.
     *
     * @param[in]   p_ctrl     Control block set in @ref audio_api_t::open call for this instance.
     * @param[out]  p_status   Current status of this audio.
     */
    fsp_err_t (* statusGet)(audio_ctrl_t * const p_ctrl, audio_status_t * const p_status);

    /** Enable or disable mute.
     *
     * @param[in]   p_ctrl       Control block set in @ref audio_api_t::open call for this instance.
     * @param[in]   mute_enable  Whether to enable or disable mute.
     */
    fsp_err_t (* mute)(audio_ctrl_t * const p_ctrl, audio_mute_t const mute_enable);

    /** Allows middleware to be reconfigured and may reduce power consumption.
     *
     * @param[in]   p_ctrl     Control block set in @ref audio_api_t::open call for this instance.
     */
    fsp_err_t (* close)(audio_ctrl_t * const p_ctrl);

    /**
     * Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Pointer to the audio control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(audio_ctrl_t * const p_ctrl, void (* p_callback)(audio_callback_args_t *),
                              void * const p_context, audio_callback_args_t * const p_callback_memory);
} audio_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_audio_instance
{
    audio_ctrl_t      * p_ctrl;        ///< Pointer to the control structure for this instance
    audio_cfg_t const * p_cfg;         ///< Pointer to the configuration structure for this instance
    audio_api_t const * p_api;         ///< Pointer to the API structure for this instance
} audio_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end defgroup AUDIO_MW_API)
 **********************************************************************************************************************/
#endif
