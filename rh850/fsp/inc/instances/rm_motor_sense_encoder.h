/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSE_ENCODER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_SENSE_ENCODER_H
#define RM_MOTOR_SENSE_ENCODER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include "rm_motor_angle_api.h"
#include "rm_motor_sense_encoder_cfg.h"
#include "r_enca.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum e_motor_sense_encoder_loop     /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_SENSE_ENCODER_LOOP_SPEED    = 0U, ///< Speed control mode
    MOTOR_SENSE_ENCODER_LOOP_POSITION = 1U  ///< Position control mode
} motor_sense_encoder_loop_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_encoder_motor_parameter
{
    uint16_t u2_mtr_pp;                ///< Pole pairs
    float    f4_mtr_r;                 ///< Resistance [ohm]
    float    f4_mtr_ld;                ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                ///< Inductance for q-axis [H]
    float    f4_mtr_m;                 ///< Magnet flux [Wb]
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2]
} motor_sense_encoder_motor_parameter_t;

/* PRQA S 5209 -- */
typedef struct st_motor_sense_encoder_parameter
{
    motor_sense_encoder_angle_adjust_t u1_encoder_angle_adj_status; ///< Rotor angle adjustment status

    /* Encoder angle adjustment status */
    uint16_t u2_encoder_angle_adj_time;                             ///< Time of encoder angle adjustment
    uint16_t u2_encoder_angle_adj_count;                            ///< Counter of encoder angle adjustment
    uint32_t u4_encoder_timer_capture;                              ///< Current capture counter value
    int16_t  s2_encoder_cpr;                                        ///< Encoder counts per revolution (mechanical)
    uint16_t u2_enc_mech_offset;                                    ///< Angle count offset value for ENCA

    /* Stored width of captured pulses */
    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float f4_encoder_cpr_inverse;                                   ///< Inverse number of encoder counts per revolution (mechanical)

    /* PRQA S 5209 -- */
} motor_sense_encoder_parameter_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_encoder_highspeed
{
    uint8_t  u1_encoder_position_speed_calc_mode;   ///< Position and speed calculation mode
    uint16_t u2_encoder_highspeed_pre_phase_count;  ///< Previous value of encoder phase counter for high speed mode
    int32_t  s4_encoder_highspeed_angle_count;      ///< Counter of encoder position for high speed mode for single turn
    int64_t  s8_encoder_highspeed_angle_count_cont; ///< Counter of encoder position for high speed mode for multiple turn
    float    f4_encoder_highspeed_position_rad;     ///< Encoder rotor position angle [radian] (mechanical)
    float    f4_encoder_highspeed_previous_rad;     ///< Previous value of encoder rotor position angle [radian] (mechanical)
    float    f4_encoder_highspeed_speed_rad;        ///< Encoder speed of current edge detection [rad/s] (mechanical)
    float    f4_encoder_highspeed_speed_pre_rad;    ///< Previous value of encoder speed of current edge detection
} motor_sense_encoder_highspeed_t;

/* PRQA S 5209 -- */
typedef struct st_motor_sense_encoder_config
{
    uint16_t u2_cpr;                   ///< Counter per rotation
    uint16_t u2_angle_adjust_time;     ///< Angle adjustment time [msec]

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float f_highspeed_lpf_parameter;

    /* PRQA S 5209 -- */
} motor_sense_encoder_config_t;

typedef struct st_motor_sense_encoder_extended_cfg
{
    enca_instance_t const * p_enca_instance;               ///< ENCA Module Instance

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float f_current_ctrl_period;                           ///< Period of current control

    /* PRQA S 5209 -- */
    motor_sense_encoder_loop_t            loop_mode;       ///< Mode of control loop
    motor_sense_encoder_config_t          encoder_config;  ///< Encoder configuration parameters
    motor_sense_encoder_motor_parameter_t st_motor_params; ///< Motor configuration parameters
} motor_sense_encoder_extended_cfg_t;

/* Structure of input parameters */
typedef struct st_motor_sense_encoder_input
{
    motor_sense_encoder_angle_adjust_t e_adjust_status; ///< Encoder Adjustment Status
    uint16_t u2_enc_mech_offset;                        ///< Angle count offset value for ENCA
    uint8_t  u1_adjust_count_full;                      ///< Angle adjustment count full
} motor_sense_encoder_input_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_sense_encoder_instance_ctrl
{
    uint32_t open;                                        ///< Whether or not module is open.

    uint8_t u1_direction;                                 ///< Rotation direction of rotor
    float   f_speed_rad;                                  ///< Electrical speed value [rad/s]
    float   f_mech_speed_rad;                             ///< Mechanical speed value [rad/s]

    motor_sense_encoder_loop_t e_loop_mode;

    motor_sense_encoder_parameter_t st_encoder_parameter; ///< Encoder setting parameters
    motor_sense_encoder_highspeed_t st_encoder_highspeed; ///< Encoder parameters for high speed calculation

    enca_instance_t const     * p_enca;                   ///< ENCA Module Instance
    motor_sense_encoder_input_t st_input;                 ///< Data buffer from hw enhanced module

    /* Input capture with ENCA timer callback */
    enca_callback_args_t enca_input_capture_args;

    motor_angle_cfg_t const * p_cfg;
} motor_sense_encoder_instance_ctrl_t;

/* PRQA S 5209 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const motor_angle_api_t g_motor_angle_on_motor_encoder;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_Open(motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_SENSE_ENCODER_Close(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_ENCODER_Reset(motor_angle_ctrl_t * const p_ctrl); /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_MOTOR_SENSE_ENCODER_InternalCalculate(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_ENCODER_AngleSpeedGet(motor_angle_ctrl_t * const p_ctrl,
                                               float * const              p_angle, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                               float * const              p_speed,
                                               float * const              p_phase_err);

fsp_err_t RM_MOTOR_SENSE_ENCODER_AngleAdjust(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_ENCODER_EncoderCyclic(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_ENCODER_InfoGet(motor_angle_ctrl_t * const p_ctrl, motor_angle_encoder_info_t * const p_info);

fsp_err_t RM_MOTOR_SENSE_ENCODER_ParameterUpdate(motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * p_cfg);

fsp_err_t RM_MOTOR_SENSE_ENCODER_CurrentSet(motor_angle_ctrl_t * const              p_ctrl,
                                            motor_angle_current_t * const           p_st_current,
                                            motor_angle_voltage_reference_t * const p_st_voltage);

fsp_err_t RM_MOTOR_SENSE_ENCODER_SpeedSet(motor_angle_ctrl_t * const p_ctrl,
                                          float const                speed_ctrl,
                                          float const                damp_speed);

fsp_err_t RM_MOTOR_SENSE_ENCODER_FlagPiCtrlSet(motor_angle_ctrl_t * const p_ctrl, uint32_t const flag_pi);
fsp_err_t RM_MOTOR_SENSE_ENCODER_EstimatedComponentGet(motor_angle_ctrl_t * const p_ctrl,
                                                       float * const              p_ed,
                                                       float * const              p_eq);

fsp_err_t RM_MOTOR_SENSE_ENCODER_CyclicProcess(motor_angle_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSE_ENCODER_SensorDataSet(motor_angle_ctrl_t * const    p_ctrl,
                                               motor_angle_ad_data_t * const p_ad_data);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_MOTOR_SENSE_ENCODER_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSE_ENCODER)
 **********************************************************************************************************************/
