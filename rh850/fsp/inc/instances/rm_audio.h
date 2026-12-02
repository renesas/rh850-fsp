/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup AUDIO
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_AUDIO_H
#define RM_AUDIO_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_audio_api.h"
#include "r_i2s_api.h"
#include "r_i2c_master_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Supported audio codec types. */
typedef enum e_audio_codec_type                          /* PRQA S 1536 # Advisory R-2.4 */
{
    AUDIO_CODEC_TYPE_CUSTOM = 0,                         ///< Codec initialization and control are managed by the application.
    AUDIO_CODEC_TYPE_WM8960,                             ///< WM8960 audio codec is managed by the audio middleware.
} audio_codec_type_t;

/** Audio control block used to maintain runtime state and configurations */
typedef struct st_audio_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                            ///< Whether or not this control block is initialized
    audio_cfg_t const * p_cfg;                           ///< Initial configurations.

    volatile audio_mode_t audio_mode;                    ///< Defines the current operation: no-op, playback, record.

    volatile i2c_master_event_t i2c_callback_event;      ///< I2C callback event reported by the callback handler.

    /* Pointer to callback and optional working memory */
    void (* p_callback)(audio_callback_args_t * p_args); ///< Pointer to callback function
    audio_callback_args_t * p_callback_memory;           ///< Pointer to optional callback argument memory
    void * p_context;                                    ///< User defined context passed into callback function
} audio_instance_ctrl_t;

/** Audio configuration extension. This extension is mandatory. */
typedef struct st_audio_extended_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    audio_codec_type_t codec_type;                       ///< Codec selection (WM8960 or user-managed codec).

    /** Mandatory. Link the SSI instance used for audio transfer. */
    i2s_instance_t const * p_ssi;

    /** Optional. Link the I2C instance used for codec control. Set to NULL if unused. */
    i2c_master_instance_t const * p_iic_master;
} audio_extended_cfg_t;

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const audio_api_t g_audio_on_audio;

/** @endcond */

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_AUDIO_Open(audio_ctrl_t * const p_ctrl, audio_cfg_t const * const p_cfg);
fsp_err_t RM_AUDIO_Playback(audio_ctrl_t * const p_ctrl, void const * const p_buffer, uint32_t length);
fsp_err_t RM_AUDIO_Stop(audio_ctrl_t * const p_ctrl);
fsp_err_t RM_AUDIO_Record(audio_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t length);
fsp_err_t RM_AUDIO_Mute(audio_ctrl_t * const p_ctrl, audio_mute_t const mute_enable);
fsp_err_t RM_AUDIO_Close(audio_ctrl_t * const p_ctrl);
fsp_err_t RM_AUDIO_StatusGet(audio_ctrl_t * const p_ctrl, audio_status_t * const p_status);
fsp_err_t RM_AUDIO_CallbackSet(audio_ctrl_t * const          p_ctrl,
                               void (                      * p_callback)(audio_callback_args_t * p_args),
                               void * const                  p_context,
                               audio_callback_args_t * const p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end defgroup AUDIO)
 **********************************************************************************************************************/
#endif
