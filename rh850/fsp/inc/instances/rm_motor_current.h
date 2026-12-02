/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_CURRENT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_CURRENT_H
#define RM_MOTOR_CURRENT_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_motor_current_cfg.h"
#include "rm_motor_current_api.h"
#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
 #include "rm_motor_sense_resolver.h"
#endif

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#ifndef MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER
 #define MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER                 (0)
#endif

/* For Voltage Compensation */
#define MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE    (5U)
#define MOTOR_CURRENT_VOLTAGE_COMPENSATION_SLOPE_ARRAY_SIZE    (6U)
#define MOTOR_CURRENT_VOLTAGE_COMPENSATION_PHASE_ARRAY_SIZE    (3U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_motor_current_control_type /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_CURRENT_CONTROL_TYPE_SENSORLESS = 0,
    MOTOR_CURRENT_CONTROL_TYPE_ENCODER    = 1,
    MOTOR_CURRENT_CONTROL_TYPE_HALL       = 2,
    MOTOR_CURRENT_CONTROL_TYPE_RESOLVER   = 3,
} motor_current_control_type_t;

/* Angle adjustment status */
typedef enum e_motor_current_angle_adjust
{
    MOTOR_CURRENT_ANGLE_ADJUST_90_DEGREE = 1U, ///< Rotor Angle Adjustment to pull in 90 degree
    MOTOR_CURRENT_ANGLE_ADJUST_0_DEGREE,       ///< Rotor Angle Adjustment to pull in 0 degree
    MOTOR_CURRENT_ANGLE_ADJUST_FINISH,         ///< Rotor Angle Adjustment Finish
    MOTOR_CURRENT_ANGLE_ADJUST_OPENLOOP,       ///< Rotor Angle Adjustment in open-loop
} motor_current_angle_adjust_t;

/** Selection of shunt type */
typedef enum e_motor_current_shunt_type
{
    MOTOR_CURRENT_SHUNT_TYPE_1_SHUNT = 1, ///< Use one phase current
    MOTOR_CURRENT_SHUNT_TYPE_2_SHUNT = 2, ///< Use U and W phase current
    MOTOR_CURRENT_SHUNT_TYPE_3_SHUNT = 3  ///< Use all phase current
} motor_current_shunt_type_t;

typedef enum  e_motor_current_voltage_compensation_select
{
    MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_DISABLE = 0,
    MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_ENABLE  = 1
} motor_current_voltage_compensation_select_t;

typedef enum  e_motor_current_sample_delay_compensation
{
    MOTOR_CURRENT_SAMPLE_DELAY_COMPENSATION_DISABLE = 0,
    MOTOR_CURRENT_SAMPLE_DELAY_COMPENSATION_ENABLE  = 1
} motor_current_sample_delay_compensation_t;

typedef enum e_motor_current_control_state
{
    MOTOR_CURRENT_CONTROL_STATE_AD_OFFSET_MEASUREMENT = 0U, ///< Open-loop, ADC offset measurement states
    MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT,   ///< Open-loop, Angle offset measurement states
    MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP,                 ///< Close-loop
    MOTOR_CURRENT_CONTROL_STATE_ERROR,                      ///< Error
} motor_current_control_state_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_current_pi_params
{
    float f_err;                       ///< Error
    float f_kp;                        ///< Gain of proportional term
    float f_ki;                        ///< Gain of integral term
    float f_refi;                      ///< Buffer of integral term
    float f_ilimit;                    ///< Limit of integral term
} motor_current_pi_params_t;

/* PRQA S 5209 -- */

/* Encoder sensor specific parameters */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_current_encd_param
{
    uint16_t u2_encd_ppr;              ///< Encoder PPR number
    uint16_t u2_encd_cpr;              ///< Encoder CPR number
    uint16_t u2_encd_offset_smpl_num;  ///< Encoder offset sample number
    uint32_t u4_encd_z_timeout_count;  ///< Encoder Z search timeout count
} motor_current_encd_param_t;

/* PRQA S 5209 -- */

/* Design parameter structure */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct motor_current_design_parameter /* PRQA S 3630 # Advisory D-4.8 */
{
    float f_current_omega;                    ///< Natural frequency[Hz] for current loop gain design
    float f_current_zeta;                     ///< Damping ratio for current loop gain design
} motor_current_design_parameter_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_current_motor_parameter /* PRQA S 3630 # Advisory D-4.8 */
{
    uint16_t u2_mtr_pp;                         ///< Pole pairs
    float    f4_mtr_r;                          ///< Resistance [ohm]
    float    f4_mtr_ld;                         ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                         ///< Inductance for q-axis [H]
    float    f4_mtr_m;                          ///< Magnet flux [Wb]
    float    f4_mtr_j;                          ///< Rotor inertia [kgm^2]
} motor_current_motor_parameter_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_current_voltage_compensation /* PRQA S 3630 # Advisory D-4.8 */
{
    float f_comp_v[MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];
    float f_comp_i[MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];
    float f_slope[MOTOR_CURRENT_VOLTAGE_COMPENSATION_SLOPE_ARRAY_SIZE];
    float f_intcept[MOTOR_CURRENT_VOLTAGE_COMPENSATION_SLOPE_ARRAY_SIZE];
    float f_volt_comp_array[MOTOR_CURRENT_VOLTAGE_COMPENSATION_PHASE_ARRAY_SIZE];
    float f_vdc;
    float f_volt_comp_limit;
    motor_current_voltage_compensation_select_t u1_volt_err_comp_enable;
} motor_current_voltage_compensation_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_current_extended_cfg                                 /* PRQA S 3630 # Advisory D-4.8 */
{
    motor_current_control_type_t u1_control_type;                            ///< Control type

    motor_current_shunt_type_t shunt;                                        ///< Shunt type

    uint32_t u4_angle_offset_calc_count;                                     ///< Calculation counts for angle offset

    /* Open-loop parameter */
    float f4_ol_vd_ref;                                                      ///< The d-axis voltage reference for angle calibration in open-loop drive [V]
    float f4_ol_vd_ref_max;                                                  ///< The max d-axis voltage reference in angle calibration in open-loop drive [V]
    float f4_ol_vd_up_step;                                                  ///< The d-axis voltage reference ramping up rate [V/T_control]
    float f4_ol_angle_up_step;                                               ///< The angle reference ramping up rate [rad/T_control]

    float f_comp_v[MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];     ///< Voltage error compensation table of voltage
    float f_comp_i[MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];     ///< Voltage error compensation table of current
    motor_current_voltage_compensation_select_t vcomp_enable;                ///< Enable/Disable select of voltage error compensation
    motor_current_sample_delay_compensation_t   u1_sample_delay_comp_enable; ///< Enable/Disable select of sample delay compensation
    float f_period_magnitude_value;                                          ///< Period magnification value for sampling delay compensation
    float f_current_ctrl_period;                                             ///< Current control period [usec]
    float f_ilimit;                                                          ///< Voltage limit for current PI controller [V]

    motor_current_motor_parameter_t  * p_motor_parameter;                    ///< Motor parameters
    motor_current_design_parameter_t * p_design_parameter;                   ///< PI control designed parameters
    motor_current_encd_param_t         st_encd_params;                       ///< Encoder sensor specific parameters
} motor_current_extended_cfg_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_current_instance_ctrl
{
    uint32_t open;                                ///< Whether or not module is open.

    uint8_t u1_active;                            ///< Flag to set active/inactive the current control
    motor_current_control_state_t u1_motor_state; ///< Flag to set the phase motor is in.

    float f_vd_ref;                               ///< Reference d-axis voltage [V]
    float f_vq_ref;                               ///< Reference q-axis voltage [V]
    float f_id_ref;                               ///< Reference d-axis current [A]
    float f_iq_ref;                               ///< Reference q-axis current [A]
    float f_iu_ad;                                ///< U phase current [A]
    float f_iv_ad;                                ///< V phase current [A]
    float f_iw_ad;                                ///< W phase current [A]
    float f_id_ad;                                ///< D-axis current [A]
    float f_iq_ad;                                ///< Q-axis current [A]
    float f_vdc_ad;                               ///< Main line voltage [V]
    float f_speed_rad;                            ///< Motor rotational speed [rad/s]
    float f_rotor_angle;                          ///< Motor rotor angle [radian] (Electrical)
    float f_position_rad;                         ///< Rotor position [radian] (Mechanical)

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    float f_refu;                                 ///< U phase output reference Voltage [V]
    float f_refv;                                 ///< V phase output reference Voltage [V]
    float f_refw;                                 ///< W phase output reference Voltage [V]

    /* PRQA S 1710 -- */

    float f_v_amp_max;

    /* For angle offset measurement */
    motor_current_angle_adjust_t e_adjust_status; ///< Angle Adjustment Status
    uint32_t u4_angle_offset_times;               ///< Calculation times for angle offset
    float    f_mech_angle_offset_rad;             ///< Mechanical Angle Offset [rad]
    uint8_t  u1_adjust_count_full;                ///< Angle adjustment count full

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))

    /* For angle offset measurement - specific for encoder type */
    uint8_t  u1_flag_z_position;             ///< The flag represents that the Z position is detected
    uint8_t  u1_angle_offset_sample_started; ///< Angle offset sampling started flag
    uint16_t u2_angle_offset_sample_count;   ///< Number of valid offset samples
    uint16_t u2_angle_offset_ref_counter;    ///< Reference encoder counter for offset sampling
    int32_t  s4_angle_offset_delta_sum;      ///< Accumulated counter delta.
    uint32_t u4_angle_z_search_count;        ///< Z search timeout counter.
    uint8_t  u1_angle_z_timeout_error;       ///< Z search timeout error flag.
#endif
    uint16_t u2_mech_offset;                 ///< Mechanical Counter Offset

    /* For Speed Control Interface (to Angle module) */
    float   f_ed;
    float   f_eq;
    float   f_phase_err;                           ///< Error of motor phase
    uint8_t u1_flag_crnt_offset;                   ///< Finish flag to measure current offset
    uint8_t u1_flag_pos_offset;                    ///< Finish flag to measure angle offset

    motor_current_cfg_t const * p_cfg;

    motor_current_pi_params_t st_pi_id;            ///< D-axis current PI controller
    motor_current_pi_params_t st_pi_iq;            ///< Q-axis current PI controller

    motor_current_voltage_compensation_t st_vcomp; ///< Data for voltage error compensation

    motor_current_input_t  st_input;               ///< Data buffer from speed control
    motor_current_output_t st_output;              ///< Data buffer to both angle and speed control

    motor_angle_instance_t const  * p_angle_instance;
    motor_driver_instance_t const * p_driver_instance;
} motor_current_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const motor_current_api_t g_motor_current_on_motor_current;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_Open(motor_current_ctrl_t * const p_ctrl, motor_current_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_CURRENT_Close(motor_current_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_CURRENT_Reset(motor_current_ctrl_t * const p_ctrl); /* PRQA S 1710 EOF # Advisory D-4.5 */

fsp_err_t RM_MOTOR_CURRENT_Run(motor_current_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_CURRENT_ParameterSet(motor_current_ctrl_t * const        p_ctrl,
                                        motor_current_input_t const * const p_st_input);

fsp_err_t RM_MOTOR_CURRENT_CurrentReferenceSet(motor_current_ctrl_t * const p_ctrl,
                                               float const                  id_reference,                            /* PRQA S 5209 # Advisory D-4.6 */
                                               float const                  iq_reference);                           /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_CURRENT_SpeedPhaseSet(motor_current_ctrl_t * const p_ctrl, float const speed, float const phase); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_CURRENT_CurrentSet(motor_current_ctrl_t * const                p_ctrl,
                                      motor_current_input_current_t const * const p_st_current,
                                      motor_current_input_voltage_t const * const p_st_voltage);

fsp_err_t RM_MOTOR_CURRENT_ParameterGet(motor_current_ctrl_t * const   p_ctrl,
                                        motor_current_output_t * const p_st_output);

fsp_err_t RM_MOTOR_CURRENT_CurrentGet(motor_current_ctrl_t * const p_ctrl, float * const p_id, float * const p_iq); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_CURRENT_PhaseVoltageGet(motor_current_ctrl_t * const        p_ctrl,
                                           motor_current_get_voltage_t * const p_voltage);

fsp_err_t RM_MOTOR_CURRENT_ParameterUpdate(motor_current_ctrl_t * const      p_ctrl,
                                           motor_current_cfg_t const * const p_cfg);

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_CURRENT)
 **********************************************************************************************************************/

void rm_motor_current_encoder_cyclic(motor_current_instance_t const * p_ctrl);
void rm_motor_current_resolver_cyclic(motor_current_instance_t const * p_ctrl);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_MOTOR_CURRENT_H */

/*******************************************************************************************************************//**
 **********************************************************************************************************************/
