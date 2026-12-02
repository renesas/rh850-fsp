/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSE_RESOLVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_SENSE_RESOLVER_H
#define RM_MOTOR_SENSE_RESOLVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>

#include "rm_motor_angle_api.h"
#include "rm_motor_sense_resolver_cfg.h"
#include "r_rdc3al.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_motor_sense_resolver_loop     /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_SENSE_RESOLVER_LOOP_SPEED    = 0U, ///< Speed control mode
    MOTOR_SENSE_RESOLVER_LOOP_POSITION = 1U  ///< Position control mode
} motor_sense_resolver_loop_t;

/* Resolver angle adjustment status */
typedef enum e_motor_sense_resolver_angle_adjust
{
    MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_90_DEGREE = 1U, ///< Rotor Angle Adjustment to pull in 90degree
    MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_0_DEGREE  = 2U, ///< Rotor Angle Adjustment to pull in 0degree
    MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_FINISH    = 3U, ///< Rotor Angle Adjustment Finish
    MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_OPENLOOP  = 4U  ///< Rotor Angle Adjustment in open-loop
} motor_sense_resolver_angle_adjust_t;

/* Structure of input parameters */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_resolver_input
{
    motor_sense_resolver_angle_adjust_t e_adjust_status; ///< Resolver Adjustment Status
    uint16_t u2_resolver_mech_offset;                    ///< Angle count offset value for resolver
    uint8_t  u1_adjust_count_full;                       ///< Angle adjustment count full
    float    f4_resolver_angle_offset;                   ///< Angle offset value for resolver
} motor_sense_resolver_input_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_resolver_parameter
{
    motor_sense_resolver_angle_adjust_t u1_resolver_angle_adj_status; ///< Rotor angle adjustment status

    /* Resolver angle adjustment status */
    uint16_t u2_resolver_angle_adj_time;                              ///< Time of resolver angle adjustment
    uint16_t u2_resolver_angle_adj_count;                             ///< Counter of resolver angle adjustment
    uint16_t u2_resolver_mech_offset;                                 ///< Angle count offset value for resolver
    float    f4_resolver_speed_rad;                                   ///< Resolver speed of current edge detection [rad/s] (mechanical)
    float    f4_resolver_position_rad;                                ///< Resolver rotor position angle [radian] (mechanical)
    float    f4_resolver_angle_offset;                                ///< Angle offset value for resolver
} motor_sense_resolver_parameter_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_resolver_motor_parameter
{
    uint16_t u2_mtr_pp;                ///< Pole pairs
    float    f4_mtr_r;                 ///< Resistance [ohm]
    float    f4_mtr_ld;                ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                ///< Inductance for q-axis [H]
    float    f4_mtr_m;                 ///< Magnet flux [Wb]
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2]
} motor_sense_resolver_motor_parameter_t;

/* PRQA S 5209 -- */
typedef struct st_motor_sense_resolver_extended_cfg
{
    rdc_instance_t const * p_rdc_instance; ///< RDC3AL Module

    motor_sense_resolver_loop_t            loop_mode;
    motor_sense_resolver_motor_parameter_t st_motor_params;
} motor_sense_resolver_extended_cfg_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_resolver_instance_ctrl
{
    uint32_t open;

    uint8_t u1_direction;
    float   f_speed_rad;                             ///< Electrical speed value [rad/s]
    float   f_mech_speed_rad;                        ///< Mechanical speed value [rad/s]
    float   f_position_rad;                          ///< Rotor absolute position [rad] (Mechanical)
    float   f_rotor_angle;                           ///< Rotor wrapped angle [rad] (Mechanical)
    float   f_rotor_angle_pre;                       ///< Rotor previous wrapped angle value [rad] (Mechanical)

    const rdc_instance_t           * p_rdc_instance; ///< RDC3AL Module Instance
    motor_sense_resolver_input_t     st_input;       ///< Data buffer from hw enhanced module
    motor_sense_resolver_parameter_t st_resolver_parameter;

    motor_angle_cfg_t const * p_cfg;
} motor_sense_resolver_instance_ctrl_t;

/* PRQA S 5209 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const motor_angle_api_t g_motor_angle_on_motor_resolver;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_Open(motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_Close(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_Reset(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_InternalCalculate(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_AngleSpeedGet(motor_angle_ctrl_t * const p_ctrl,
                                                float * const              p_angle, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                float * const              p_speed,
                                                float * const              p_phase_err);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_AngleAdjust(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_InfoGet(motor_angle_ctrl_t * const p_ctrl, motor_angle_encoder_info_t * const p_info);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_ParameterUpdate(motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * p_cfg);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_CurrentSet(motor_angle_ctrl_t * const              p_ctrl,
                                             motor_angle_current_t * const           p_st_current,
                                             motor_angle_voltage_reference_t * const p_st_voltage);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_SpeedSet(motor_angle_ctrl_t * const p_ctrl,
                                           float const                speed_ctrl,
                                           float const                damp_speed);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_FlagPiCtrlSet(motor_angle_ctrl_t * const p_ctrl, uint32_t const flag_pi);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_EstimatedComponentGet(motor_angle_ctrl_t * const p_ctrl,
                                                        float * const              p_ed,
                                                        float * const              p_eq);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_CyclicProcess(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_RESOLVER_SensorDataSet(motor_angle_ctrl_t * const    p_ctrl,
                                                motor_angle_ad_data_t * const p_ad_data);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_MOTOR_SENSE_RESOLVER_H

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSE_RESOLVER)
 **********************************************************************************************************************/
