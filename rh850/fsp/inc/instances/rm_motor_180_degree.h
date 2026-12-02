/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_DEGREE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_180_DEGREE_H
#define RM_MOTOR_180_DEGREE_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_api.h"
#include "rm_motor_180_control_api.h"
#include "rm_motor_180_degree_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Control state */
typedef enum e_motor_180_degree_ctrl_status       /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_DEGREE_CTRL_STATUS_STOP  = 0,       ///< Stop mode
    MOTOR_180_DEGREE_CTRL_STATUS_RUN   = 1,       ///< Run mode
    MOTOR_180_DEGREE_CTRL_STATUS_ERROR = 2,       ///< Error mode
} motor_180_degree_ctrl_status_t;

/** Control event */
typedef enum e_motor_180_degree_ctrl_event        /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_DEGREE_CTRL_EVENT_STOP  = 0,        ///< Stop event
    MOTOR_180_DEGREE_CTRL_EVENT_RUN   = 1,        ///< Run event
    MOTOR_180_DEGREE_CTRL_EVENT_ERROR = 2,        ///< Error event
    MOTOR_180_DEGREE_CTRL_EVENT_RESET = 3         ///< Reset event
} motor_180_degree_ctrl_event_t;

/** State machine structure for motor 180 degree */
typedef struct st_motor_180_degree_statemachine   /* PRQA S 1536 # Advisory R-2.4 */
{
    motor_180_degree_ctrl_status_t status;        ///< The current system status
    motor_180_degree_ctrl_status_t status_next;   ///< The next system status
    motor_180_degree_ctrl_event_t  current_event; ///< The current event index

    uint16_t u2_error_status;                     ///< State-machine internal fault flags
} motor_180_degree_statemachine_t;

/** Extended configurations for motor 180 degree */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_degree_extended_cfg                        /* PRQA S 1536 # Advisory R-2.4 */
{
    motor_180_control_instance_t const * p_motor_180_control_instance; ///< 180 degree control Instance
    motor_180_control_method_t           control_method;               ///< Control method Hall or Sensorless

    float f_overcurrent_limit;                                         ///< Over-current limit (A)
    float f_overvoltage_limit;                                         ///< Over-voltage limit (V)
    float f_overspeed_limit;                                           ///< Over-speed limit (rpm)
    float f_lowvoltage_limit;                                          ///< Low-voltage limit (V)
} motor_180_degree_extended_cfg_t;

/* PRQA S 5209 -- */

/** Instance Control configurations for motor 180 degree */
typedef struct st_motor_180_degree_instance_ctrl /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                               ///< Used to determine if the channel is configured
    uint16_t u2_error_info;                      ///< Application-level motor error flags

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float f_speed_rpm;                           ///< Motor speed reference (rpm)

    /* PRQA S 5209 -- */
    motor_180_degree_statemachine_t st_statem;   ///< State machine structure
    motor_cfg_t const             * p_cfg;       ///< Pointer of configuration structure
} motor_180_degree_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance */
extern const motor_api_t g_motor_on_motor_180_degree;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_Open(motor_ctrl_t * const p_ctrl, motor_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_180_DEGREE_Close(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DEGREE_Run(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DEGREE_Stop(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DEGREE_Reset(motor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DEGREE_ErrorSet(motor_ctrl_t * const p_ctrl, motor_error_t const error);

fsp_err_t RM_MOTOR_180_DEGREE_SpeedSet(motor_ctrl_t * const p_ctrl, float const speed_rpm);     /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_DEGREE_StatusGet(motor_ctrl_t * const p_ctrl, uint8_t * const p_status);

fsp_err_t RM_MOTOR_180_DEGREE_SpeedGet(motor_ctrl_t * const p_ctrl, float * const p_speed_rpm); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_DEGREE_WaitStopFlagGet(motor_ctrl_t * const           p_ctrl,
                                              motor_wait_stop_flag_t * const p_flag_wait_stop);

fsp_err_t RM_MOTOR_180_DEGREE_ErrorCheck(motor_ctrl_t * const p_ctrl, uint16_t * const p_error);

fsp_err_t RM_MOTOR_180_DEGREE_PositionSet(motor_ctrl_t * const                      p_ctrl,
                                          motor_speed_position_data_t const * const p_position);

fsp_err_t RM_MOTOR_180_DEGREE_AngleGet(motor_ctrl_t * const p_ctrl, float * const p_angle_rad); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_DEGREE_FunctionSelect(motor_ctrl_t * const p_ctrl, motor_function_select_t const function);

extern void rm_motor_180_degree_180_control_callback(motor_180_control_callback_args_t * p_args);

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_DEGREE)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* RM_MOTOR_180_DEGREE_H */
