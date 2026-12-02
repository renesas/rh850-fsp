/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_CURRENT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_STEPPER_MOTOR_CURRENT_H
#define RM_STEPPER_MOTOR_CURRENT_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_stepper_motor_current_cfg.h"
#include "rm_stepper_motor_current_api.h"
#include "rm_stepper_motor_driver.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* For Voltage Compensation */
#define STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE    (5U)
#define STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_SLOPE_ARRAY_SIZE    (6U)
#define STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_PHASE_ARRAY_SIZE    (2U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_stepper_motor_current_control_type      /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    STEPPER_MOTOR_CURRENT_CONTROL_TYPE_RESOLVER  = 0U, ///< Resolver sensor control type
    STEPPER_MOTOR_CURRENT_CONTROL_TYPE_NO_SENSOR = 1U  ///< No sensor control type (for open-loop control)
} stepper_motor_current_control_type_t;

typedef enum e_stepper_motor_current_voltage_compensation_select
{
    STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_DISABLE = 0U, ///< Disable voltage compensation
    STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_ENABLE  = 1U  ///< Enable voltage compensation
} stepper_motor_current_voltage_compensation_select_t;

typedef enum e_stepper_motor_current_sample_delay_compensation
{
    STEPPER_MOTOR_CURRENT_SAMPLE_DELAY_COMPENSATION_DISABLE = 0U, ///< Disable sample delay compensation
    STEPPER_MOTOR_CURRENT_SAMPLE_DELAY_COMPENSATION_ENABLE  = 1U  ///< Enable sample delay compensation
} stepper_motor_current_sample_delay_compensation_t;

typedef enum e_stepper_motor_current_control_state
{
    STEPPER_MOTOR_CURRENT_CONTROL_STATE_AD_OFS_ADJ    = 0U, ///< Open-loop, ADC offset measurement states
    STEPPER_MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFS_ADJ = 1U, ///< Open-loop, Angle offset measurement states
    STEPPER_MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP    = 2U  ///< Close-loop
} stepper_motor_current_control_state_t;                    /* PRQA S 1535 EOF # Advisory R-2.3 */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_current_pi_params
{
    float f_err;                                            ///< Error
    float f_kp;                                             ///< Gain of proportional term
    float f_ki;                                             ///< Gain of integral term
    float f_refi;                                           ///< Buffer of integral term
    float f_ilimit;                                         ///< Limit of integral term
} stepper_motor_current_pi_params_t;

/* PRQA S 5209 -- */
/* Design parameter structure */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_current_design_parameter /* PRQA S 3630 EOF # Advisory D-4.8 */
{
    float f_current_omega;                               ///< Natural frequency[Hz] for current loop gain design
    float f_current_zeta;                                ///< Damping ratio for current loop gain design
} stepper_motor_current_design_parameter_t;

/* PRQA S 5209 -- */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_current_motor_parameter
{
    uint16_t u2_mtr_pp;                ///< Pole pairs or Rotor teeth (Nr)
    float    f4_mtr_r;                 ///< Resistance [ohm]
    float    f4_mtr_ld;                ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                ///< Inductance for q-axis [H]
    float    f4_mtr_m;                 ///< Magnet flux [Wb]
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2]
} stepper_motor_current_motor_parameter_t;

/* PRQA S 5209 -- */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_current_voltage_compensation
{
    float f_comp_v[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];          ///< Voltage compensation table points [V]
    float f_comp_i[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];          ///< Current compensation table points [A]
    float f_slope[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_SLOPE_ARRAY_SIZE];           ///< Slopes for linear compensation segments
    float f_intcept[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_SLOPE_ARRAY_SIZE];         ///< Intercepts for linear compensation segments
    float f_volt_comp_array[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_PHASE_ARRAY_SIZE]; ///< Compensation voltage for each phase
    float f_vdc;                                                                          ///< DC bus voltage [V]
    float f_volt_comp_limit;                                                              ///< Compensation voltage limit [V]
    stepper_motor_current_voltage_compensation_select_t u1_volt_err_comp_enable;          ///< Voltage compensation enable or disable
} stepper_motor_current_voltage_compensation_t;

/* PRQA S 5209 -- */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_current_extended_cfg
{
    stepper_motor_current_control_type_t u1_control_type;                            ///< Control type

    float f_comp_v[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];     ///< Voltage error compensation table of voltage
    float f_comp_i[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE];     ///< Voltage error compensation table of current
    stepper_motor_current_voltage_compensation_select_t vcomp_enable;                ///< Enable/Disable select of voltage error compensation
    stepper_motor_current_sample_delay_compensation_t   u1_sample_delay_comp_enable; ///< Enable/Disable select of sample delay compensation
    float f_period_magnitude_value;                                                  ///< Period magnification value for sampling delay compensation
    float f_current_ctrl_period;                                                     ///< Current control period [usec]
    float f_ilimit;                                                                  ///< Current limit [A]

    stepper_motor_current_motor_parameter_t  * p_motor_parameter;                    ///< Motor parameters
    stepper_motor_current_design_parameter_t * p_design_parameter;                   ///< PI control designed parameters
} stepper_motor_current_extended_cfg_t;

/* PRQA S 5209 -- */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_current_instance_ctrl
{
    uint32_t open;                                              ///< Whether or not module is open.

    uint8_t u1_active;                                          ///< Flag to set active/inactive the current control
    stepper_motor_current_run_mode_t u1_run_mode;               ///< Flag to set the phase motor is in.

    float f_vd_ref;                                             ///< Reference d-axis voltage [V]
    float f_vq_ref;                                             ///< Reference q-axis voltage [V]
    float f_id_ref;                                             ///< Reference d-axis current [A]
    float f_iq_ref;                                             ///< Reference q-axis current [A]
    float f_ia_ad;                                              ///< Alpha axis current [A]
    float f_ib_ad;                                              ///< Beta axis current [A]
    float f_id_ad;                                              ///< D-axis current [A]
    float f_iq_ad;                                              ///< Q-axis current [A]
    float f_vdc_ad;                                             ///< Main line voltage [V]

    float f_speed_rad;                                          ///< Motor rotational speed [rad/s]
    float f_rotor_angle;                                        ///< Motor rotor angle [radian] (Electrical)
    float f_position_rad;                                       ///< Rotor position [radian] (Mechanical)
    float f_rotor_mech_angle;                                   ///< Wrapped position [Radian] (Mechanical)

    float f_v_ref_a;                                            ///< Alpha axis output reference Voltage [V]
    float f_v_ref_b;                                            ///< Beta axis output reference Voltage [V]
    float f_v_amp_max;

    /* For angle offset measurement */
    stepper_motor_current_ofaj_mode_t       u1_offset_adj_mode; ///< Offset Adjustment mode
    stepper_motor_current_angle_adj_state_t u1_angle_adj_state; ///< Angle Adjustment Status
    uint8_t u1_adj_count_full_flag;                             ///< Offset adjust counter full flag

    /* For Speed Control Interface */
    uint8_t u1_flag_crnt_offset;                                ///< Finish flag to measure current offset

    stepper_motor_current_cfg_t const * p_cfg;

    stepper_motor_current_pi_params_t st_pi_id;                 ///< D-axis current PI controller
    stepper_motor_current_pi_params_t st_pi_iq;                 ///< Q-axis current PI controller

    stepper_motor_current_voltage_compensation_t st_vcomp;      ///< Data for voltage error compensation

    stepper_motor_current_input_t  st_input;                    ///< Data buffer from speed control
    stepper_motor_current_output_t st_output;                   ///< Data buffer to both angle and speed control

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    stepper_motor_angle_instance_t const * p_angle_instance;
#endif

    stepper_motor_driver_instance_t const * p_driver_instance;
} stepper_motor_current_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const stepper_motor_current_api_t g_stepper_motor_current_on_stepper_motor_current;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_Open(stepper_motor_current_ctrl_t * const      p_ctrl,
                                        stepper_motor_current_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_Close(stepper_motor_current_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_Reset(stepper_motor_current_ctrl_t * const p_ctrl);                    /* PRQA S 1710 EOF # Advisory D-4.5 */

fsp_err_t RM_STEPPER_MOTOR_CURRENT_Run(stepper_motor_current_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_ParameterSet(stepper_motor_current_ctrl_t * const        p_ctrl,       /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
                                                stepper_motor_current_input_t const * const p_st_input);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_CurrentReferenceSet(stepper_motor_current_ctrl_t * const p_ctrl,
                                                       float const                          id_reference, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                       float const                          iq_reference);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_SpeedPhaseSet(stepper_motor_current_ctrl_t * const p_ctrl,
                                                 float const                          speed,
                                                 float const                          phase);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_CurrentSet(stepper_motor_current_ctrl_t * const                p_ctrl,
                                              stepper_motor_current_input_current_t const * const p_st_current,
                                              stepper_motor_current_input_voltage_t const * const p_st_voltage);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_ParameterGet(stepper_motor_current_ctrl_t * const   p_ctrl,
                                                stepper_motor_current_output_t * const p_st_output);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_CurrentGet(stepper_motor_current_ctrl_t * const p_ctrl,
                                              float * const                        p_id,
                                              float * const                        p_iq);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_PhaseVoltageGet(stepper_motor_current_ctrl_t * const        p_ctrl,
                                                   stepper_motor_current_get_voltage_t * const p_voltage);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_ParameterUpdate(stepper_motor_current_ctrl_t * const      p_ctrl,
                                                   stepper_motor_current_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_SpeedSet(stepper_motor_current_ctrl_t * const p_ctrl, float const speed_rpm);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_StepSet(stepper_motor_current_ctrl_t * const p_ctrl, uint32_t step_num);

fsp_err_t RM_STEPPER_MOTOR_CURRENT_PhaseVoltageSet(stepper_motor_current_ctrl_t * const p_ctrl,
                                                   float                                a_voltage,
                                                   float                                b_voltage);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_CURRENT_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_CURRENT)
 **********************************************************************************************************************/
