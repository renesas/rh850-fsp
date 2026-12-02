/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_OPEN_LOOP
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_STEPPER_MOTOR_OPEN_LOOP_H
#define RM_STEPPER_MOTOR_OPEN_LOOP_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_stepper_motor_current.h"
#include "rm_stepper_motor_open_loop_cfg.h"
#include "rm_stepper_motor_current_cfg.h"
#include "rm_stepper_motor_open_loop_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum e_stepper_motor_open_loop_ctrl_state /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP  = 0U,      ///< Stop mode
    STEPPER_MOTOR_OPEN_LOOP_CTRL_RUN   = 1U,      ///< Run mode
    STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR = 2U       ///< Error mode
} stepper_motor_open_loop_ctrl_state_t;

typedef enum e_stepper_motor_open_loop_ctrl_event
{
    STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_STOP  = 0U, ///< Stop event
    STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_RUN   = 1U, ///< Run event
    STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_ERROR = 2U, ///< Error event
    STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_RESET = 3U  ///< Reset event
} stepper_motor_open_loop_ctrl_event_t;

typedef struct st_stepper_motor_open_loop_statemachine
{
    stepper_motor_open_loop_ctrl_state_t u1_status;        ///< The current system status
    stepper_motor_open_loop_ctrl_state_t u1_status_next;   ///< The next system status
    stepper_motor_open_loop_ctrl_event_t u1_current_event; ///< The current event index
    uint16_t u2_error_status;                              ///< The error information
} stepper_motor_open_loop_statemachine_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_open_loop_extended_cfg
{
    float f_overcurrent_limit;         ///< Over-current limit [A]
    float f_overvoltage_limit;         ///< Over-voltage limit [V]
    float f_overspeed_limit;           ///< Over-speed limit [rpm]
    float f_lowvoltage_limit;          ///< Low-voltage limit [V]
} stepper_motor_open_loop_extended_cfg_t;

/* PRQA S 5209 -- */
typedef struct st_stepper_motor_open_loop_instance_ctrl
{
    uint32_t open;                                        ///< Used to determine if the channel is configured

    uint16_t u2_error_info;                               ///< Happened error

    stepper_motor_open_loop_statemachine_t st_statem;     ///< State machine structure

    stepper_motor_open_loop_function_select_t e_function; ///< Selected function

    stepper_motor_open_loop_cfg_t const * p_cfg;          ///< Pointer of configuration structure
} stepper_motor_open_loop_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance. */
extern const stepper_motor_open_loop_api_t g_stepper_motor_open_loop_on_stepper_motor;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public function prototypes
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Open(stepper_motor_open_loop_ctrl_t * const      p_ctrl,
                                          stepper_motor_open_loop_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Close(stepper_motor_open_loop_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Run(stepper_motor_open_loop_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Stop(stepper_motor_open_loop_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Reset(stepper_motor_open_loop_ctrl_t * const p_ctrl);                           /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_ErrorSet(stepper_motor_open_loop_ctrl_t * const p_ctrl,                         /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                              stepper_motor_open_loop_error_t const  error);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_SpeedSet(stepper_motor_open_loop_ctrl_t * const p_ctrl, float const speed_rpm); /* PRQA S 1712, 5209 # DP_MSR_R-5.1_UC1, Advisory D-4.6 */

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_PhaseVoltageSet(stepper_motor_open_loop_ctrl_t * const p_ctrl,
                                                     float                                  a_voltage,               /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                     float                                  b_voltage);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_StepSet(stepper_motor_open_loop_ctrl_t * const p_ctrl, uint32_t step_num);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_StatusGet(stepper_motor_open_loop_ctrl_t * const p_ctrl, uint8_t * const p_status);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_AngleGet(stepper_motor_open_loop_ctrl_t * const p_ctrl, float * const p_angle_rad);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_SpeedGet(stepper_motor_open_loop_ctrl_t * const p_ctrl, float * const p_speed_rpm); /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_ErrorCheck(stepper_motor_open_loop_ctrl_t * const p_ctrl,                           /* PRQA S 1712, 1710 # DP_MSR_R-5.1_UC1, Advisory D-4.5 */
                                                uint16_t * const                       p_error);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_WaitStopFlagGet(stepper_motor_open_loop_ctrl_t * const           p_ctrl,
                                                     stepper_motor_open_loop_wait_stop_flag_t * const p_flag);

fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_FunctionSelect(stepper_motor_open_loop_ctrl_t * const          p_ctrl,
                                                    stepper_motor_open_loop_function_select_t const function);

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_OPEN_LOOP)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_STEPPER_MOTOR_OPEN_LOOP_H
