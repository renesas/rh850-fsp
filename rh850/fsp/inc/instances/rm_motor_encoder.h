/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_ENCODER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_ENCODER_H
#define RM_MOTOR_ENCODER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_motor_speed.h"
#include "rm_motor_encoder_cfg.h"
#include "rm_motor_hw_enhanced_api.h"
#if (MOTOR_ENCODER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
 #include "rm_motor_hw_enhanced_cfg.h"
 #include "rm_motor_hw_enhanced.h"
#endif

#if (MOTOR_ENCODER_CFG_CURRENT_SUPPORT_ENABLE == 1)
 #include "rm_motor_current_cfg.h"
 #include "rm_motor_current.h"
#endif

#include "rm_motor_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_motor_encoder_processing_type /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_ENCODER_PROCCESSING_TYPE_CURRENT           = 0U,
    MOTOR_ENCODER_PROCCESSING_TYPE_HARDWARE_ENHANCED = 1U
} motor_encoder_processing_type_t;

typedef enum e_motor_encoder_ctrl
{
    MOTOR_ENCODER_CTRL_STOP  = 0U,     ///< Stop mode
    MOTOR_ENCODER_CTRL_RUN   = 1U,     ///< Run mode
    MOTOR_ENCODER_CTRL_ERROR = 2U      ///< Error mode
} motor_encoder_ctrl_t;

typedef enum e_motor_encoder_ctrl_event
{
    MOTOR_ENCODER_CTRL_EVENT_STOP  = 0U, ///< Stop event
    MOTOR_ENCODER_CTRL_EVENT_RUN   = 1U, ///< Run event
    MOTOR_ENCODER_CTRL_EVENT_ERROR = 2U, ///< Error event
    MOTOR_ENCODER_CTRL_EVENT_RESET = 3U  ///< Reset event
} motor_encoder_ctrl_event_t;

typedef struct st_motor_encoder_statemachine
{
    motor_encoder_ctrl_t       u1_status;        ///< The current system status
    motor_encoder_ctrl_t       u1_status_next;   ///< The next system status
    motor_encoder_ctrl_event_t u1_current_event; ///< The current event index

    uint16_t u2_error_status;                    ///< The error information
} motor_encoder_statemachine_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_encoder_extended_cfg
{
    float f_overcurrent_limit;                                         ///< Over-current limit [A]
    float f_overvoltage_limit;                                         ///< Over-voltage limit [V]
    float f_overspeed_limit;                                           ///< Over-speed limit [rpm]
    float f_lowvoltage_limit;                                          ///< Low-voltage limit [V]
    motor_encoder_processing_type_t      processing_type;              ///< The processing type
    motor_hw_enhanced_instance_t const * p_motor_hw_enhanced_instance; ///< HW Enhanced Instance
} motor_encoder_extended_cfg_t;

/* PRQA S 5209 -- */

typedef struct st_motor_encoder_instance_ctrl
{
    uint32_t open;                                    ///< Used to determine if the channel is configured

    uint16_t u2_error_info;                           ///< Happened error

    motor_encoder_statemachine_t st_statem;           ///< State machine structure

    /* Speed control <=> Current control interface */
    motor_speed_input_t  st_speed_input;              ///< Speed input data buffer
    motor_speed_output_t st_speed_output;             ///< Speed output data buffer
#if (MOTOR_ENCODER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    motor_current_input_t  st_current_input;          ///< Current input data buffer
    motor_current_output_t st_current_output;         ///< Current output data buffer
#endif
#if (MOTOR_ENCODER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    motor_hw_enhanced_input_t  st_hw_enhanced_input;  ///< Current input data buffer from hw enhanced
    motor_hw_enhanced_output_t st_hw_enhanced_output; ///< Current output data buffer from hw enhanced
#endif

    motor_cfg_t const * p_cfg;                        ///< Pointer of configuration structure
} motor_encoder_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance. */
extern const motor_api_t g_motor_on_encoder;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public function prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_ENCODER_Open(motor_ctrl_t * const p_ctrl, motor_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_ENCODER_Close(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_ENCODER_Run(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_ENCODER_Stop(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_ENCODER_Reset(motor_ctrl_t * const p_ctrl);                           /* PRQA S 1710 EOF # Advisory D-4.5 */

fsp_err_t RM_MOTOR_ENCODER_ErrorSet(motor_ctrl_t * const p_ctrl, motor_error_t const error);

fsp_err_t RM_MOTOR_ENCODER_SpeedSet(motor_ctrl_t * const p_ctrl, float const speed_rpm); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_ENCODER_PositionSet(motor_ctrl_t * const                      p_ctrl,
                                       motor_speed_position_data_t const * const p_position);

fsp_err_t RM_MOTOR_ENCODER_StatusGet(motor_ctrl_t * const p_ctrl, uint8_t * const p_status);

fsp_err_t RM_MOTOR_ENCODER_AngleGet(motor_ctrl_t * const p_ctrl, float * const p_angle_rad); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_ENCODER_SpeedGet(motor_ctrl_t * const p_ctrl, float * const p_speed_rpm); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_ENCODER_ErrorCheck(motor_ctrl_t * const p_ctrl, uint16_t * const p_error);

fsp_err_t RM_MOTOR_ENCODER_WaitStopFlagGet(motor_ctrl_t * const p_ctrl, motor_wait_stop_flag_t * const p_flag);

fsp_err_t RM_MOTOR_ENCODER_FunctionSelect(motor_ctrl_t * const p_ctrl, motor_function_select_t const function);

fsp_err_t RM_MOTOR_ENCODER_InertiaEstimateStart(motor_ctrl_t * const p_ctrl); /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_MOTOR_ENCODER_InertiaEstimateStop(motor_ctrl_t * const p_ctrl);  /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_MOTOR_ENCODER_ReturnOriginStart(motor_ctrl_t * const p_ctrl);    /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_MOTOR_ENCODER_ReturnOriginStop(motor_ctrl_t * const p_ctrl);     /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_ENCODER)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_MOTOR_ENCODER_H
