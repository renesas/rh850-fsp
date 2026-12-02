/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_SPEED
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_STEPPER_MOTOR_SPEED_H
#define RM_STEPPER_MOTOR_SPEED_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

#include "rm_stepper_motor_speed_api.h"
#include "rm_stepper_motor_speed_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Library Macro definitions
 **********************************************************************************************************************/

/* Defines default flux-weakening voltage ratio */
#define STEPPER_MOTOR_SPEED_FLUXWKN_DEF_VFWRATIO              (0.95F)

/* Defines default minimum flux-weakening voltage ratio */
#define STEPPER_MOTOR_SPEED_FLUXWKN_DEF_VFWRATIO_MIN          (0.5F)

/*
 * Flux-weakening-states
 */

/* Flux-weakening control is not necessary, module is bypassed */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED            (0x0000U)

/* Normal flux-weakening state */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_FLUXWKN             (0x0001U)

/* D-axis current has already saturated */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_IDSAT               (0x0002U)

/* Flux-weakening general/runtime error */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_ERROR               (0x8000U)

/* Motor pointer is null or either of Ld, Lq, flux is below 0 */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_MOTOR       (0x9001U)

/* Invalid maximum Ia value (Iamax < 0.0) */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_IAMAX       (0x9002U)

/* Invalid maximum Va value (Vamax < 0.0)  */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_VAMAX       (0x9003U)

/* Invalid flux-weakening maximum voltage ratio, that f4_vfw_ratio is out of range [VFWRATIO_MIN, 1.0]  */
#define STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_VFWRATIO    (0x9004U)

/* Mask value to check error */
#define STEPPER_MOTOR_SPEED_FLUXWKN_CHK_MASK                  (0xF000U)

/* Value to check Invalidate */
#define STEPPER_MOTOR_SPEED_FLUXWKN_INVALID_CHK               (0x9000U)
#define STEPPER_MOTOR_SPEED_METHOD_PID                        (1U)
#define STEPPER_MOTOR_SPEED_METHOD_IPD                        (2U)

/* Value to judge that motor is stable after calibration process is done, 0.5 degree/s */
#define STEPPER_MOTOR_SPEED_STOP_JUDGE_SPEED                  (0.00873F) /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum  e_stepper_motor_speed_control_type                         /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    STEPPER_MOTOR_SPEED_CONTROL_TYPE_RESOLVER = 0U                       ///< Resolver type
} stepper_motor_speed_control_type_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_speed_pi_params
{
    float f_err;                       ///< Error
    float f_kp;                        ///< Gain of proportional term
    float f_ki;                        ///< Gain of integral term
    float f_refi;                      ///< Buffer of integral term
    float f_ilimit;                    ///< Limit of integral term
} stepper_motor_speed_pi_params_t;

/* PRQA S 5209 -- */

/* Design parameter structure */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct stepper_motor_speed_design_params
{
    float f_speed_omega;               ///< Natural frequency[Hz] for speed loop gain design
    float f_speed_zeta;                ///< Damping ratio for speed loop gain design
} stepper_motor_speed_design_params_t;

/* PRQA S 5209 -- */

/* First order LPF structure */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct stepper_motor_speed_lpf
{
    float f_pre_output;                ///< Previous value of output
    float f_pre_input;                 ///< Previous value of input
    float f_omega_t;                   ///< Calculate value
    float f_gain_ka;                   ///< LPF gain
    float f_gain_kb;                   ///< LPF gain
} stepper_motor_speed_lpf_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_speed_oldamp
{
    float f4_ol_id_up_step;            ///< The d-axis current reference ramping up rate [A/ms]
    float f4_ol_id_down_step;          ///< The d-axis current reference ramping down rate [A/ms]
    float f4_ol_id_ref;                ///< The d-axis current reference in open-loop drive
} stepper_motor_speed_oldamp_t;

/* PRQA S 5209 -- */

/* For Flux Weakening */
typedef enum  e_stepper_motor_speed_flux_weaken
{
    STEPPER_MOTOR_SPEED_FLUX_WEAKEN_DISABLE = 0U, ///< Disable flux-weakening control
    STEPPER_MOTOR_SPEED_FLUX_WEAKEN_ENABLE  = 1U  ///< Enable flux-weakening control
} stepper_motor_speed_flux_weaken_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_speed_motor_parameter
{
    uint16_t u2_mtr_pp;                ///< Pole pairs or Rotor teeth (Nr)
    float    f4_mtr_r;                 ///< Resistance [ohm]
    float    f4_mtr_ld;                ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                ///< Inductance for q-axis [H]
    float    f4_mtr_m;                 ///< Magnet flux [Wb]
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2]
    float    f4_nominal_current_rms;   ///< Nominal current [Arms]
} stepper_motor_speed_motor_parameter_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_speed_flux_weakening
{
    /* User configurations */
    const stepper_motor_speed_motor_parameter_t * p_motor_parameter; ///< The pointer to the motor parameter data structure
    float f4_ia_max;                                                 ///< The maximum magnitude of current vector
    float f4_va_max;                                                 ///< The maximum magnitude of voltage vector
    float f4_vfw_ratio;                                              ///< The maximum ratio of voltage used by flux-weakening module

    /* Internal data */
    float    f4_id_demag;                                            ///< The demagnetization current derived by (-flux/Ld)
    float    f4_id_min;                                              ///< The minimum Id output, min(-Ia,Id_demag)
    float    f4_v_fw;                                                ///< The target abs. limit value of voltage vector due to the total flux
    uint16_t u2_fw_status;                                           ///< The status of flux-weakening
} stepper_motor_speed_flux_weakening_t;

/* PRQA S 5209 -- */

/* For Speed low pass filter */
typedef enum e_stepper_motor_speed_lpf_switch
{
    STEPPER_MOTOR_SPEED_LPF_DISABLE = 0U, ///< Disable speed low pass filter
    STEPPER_MOTOR_SPEED_LPF_ENABLE  = 1U  ///< Enable speed low pass filter
} stepper_motor_speed_lpf_switch_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_speed_extended_cfg
{
    uint8_t u1_ctrl_method;                              ///< Feedback control method

    float f_speed_ctrl_period;                           ///< Speed control period [sec]
    float f_limit_speed_change;                          ///< Reference speed max change limit [rad/s]
    float f_max_speed_rad;                               ///< Maximum speed command value [rad/s]
    float f_iq_limit;                                    ///< Limit of q-axis current [A]
    float f_input_vdc;                                   ///< Input bus voltage [V]

    stepper_motor_speed_lpf_switch_t u1_lpf;             ///< Option for speed low pass filter
    float f_omega_t;                                     ///< Speed LPF design value

    stepper_motor_speed_flux_weaken_t u1_flux_weakening; ///< Flux weakening active flag

    stepper_motor_speed_oldamp_t          ol_param;      ///< Parameter for open-loop damping
    stepper_motor_speed_design_params_t   d_param;       ///< Design parameter for speed control
    stepper_motor_speed_motor_parameter_t mtr_param;     ///< Motor parameter

    uint32_t u4_angle_adj_wait_time;                     ///< Wait time to enter adjust state
    uint32_t u4_angle_adj_sample_wait_calc;              ///< Wait time before sampling
    uint32_t u4_angle_adj_sample_calc;                   ///< Number of position offset samples
    stepper_motor_speed_control_type_t u1_control_type;  ///< Motor control type
} stepper_motor_speed_extended_cfg_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_speed_instance_ctrl
{
    uint32_t open;                                                 ///< Used to determine if the channel is configured

    /* Control variable get from upper layer */
    stepper_motor_speed_run_mode_t u1_run_mode;                    ///< Flag to control speed state

    uint8_t u1_active;                                             ///< Flag to set active/inactive the speed control
    uint8_t u1_state_speed_ref;                                    ///< The speed control status

    /* Calibration process related variables */
    uint8_t u1_flag_get_iref;                                      ///< Flag to get d/q-axis current reference
    uint8_t u1_state_id_ref;                                       ///< The d-axis current command status
    uint8_t u1_state_iq_ref;                                       ///< The q-axis current command status
    stepper_motor_speed_ofaj_mode_t       u1_offset_adj_mode;      ///< Offset adjustment mode
    stepper_motor_speed_angle_adj_state_t u1_angle_adj_state;      ///< Angle adjustment state
    uint8_t  u1_adj_count_full_flag;                               ///< Offset adjust counter full flag
    uint8_t  u1_adj_settle_done_flag;                              ///< Flag to determin the settling phase after calib has completed
    uint32_t u4_angle_adj_wait_time_cnt;                           ///< Counter for wait time to enter adjust state

    float f4_angle_adj_offset_sin_sum;                             ///< Sum of angle offset calculation (sin)
    float f4_angle_adj_offset_cos_sum;                             ///< Sum of angle offset calculation (cos)
    float f4_angle_offset_mech_rad;                                ///< Mechanical angle offset [radian]

    float f_id_ref;                                                ///< D-axis current reference [A] for calculation
    float f_iq_ref;                                                ///< Q-axis current reference [A] for calculation

    /* Feedback values and state from current loop */
    float f_vamax;                                                 ///< Maximum magnitude of voltage vector[V]
    float f_speed_rad;                                             ///< Speed value [rad/s]
    float f_speed_lpf_rad;                                         ///< Speed processed by LPF
    float f_rotor_elec_angle;                                      ///< Motor wrapped angle [rad] (Electrical)
    float f_rotor_mech_angle;                                      ///< Motor wrapped angle [rad] (Mechanical)
    float f_position_rad;                                          ///< Absolute Rotor position [radian]

    float f_rpm2rad;                                               ///< Coefficient to translate [rpm] to [rad/s]
    float f_ref_speed_rad_ctrl;                                    ///< Command speed value for speed PI control[rad/s]
    float f_ref_speed_rad;                                         ///< Reference speed value [rad/s]

    stepper_motor_speed_lpf_t st_speed_lpf;                        ///< Speed LPF structure

    /* Flux Weakening related variable */
    uint8_t u1_enable_flux_weakning;                               ///< The flag for enable/disable flux weakening process
    stepper_motor_speed_flux_weakening_t st_flxwkn;                ///< Data for flux-weakening control

    stepper_motor_speed_cfg_t const * p_cfg;                       ///< Pointer to the configuration structure
    stepper_motor_speed_pi_params_t   pi_param;                    ///< Data for flux-weakening control
    stepper_motor_speed_input_t       st_input;                    ///< Input data buffer

    stepper_motor_speed_position_data_t st_position_data;          ///< Data for position control

    /* Cyclic timer callback */
    timer_callback_args_t timer_args;                              ///< Cyclic timer callback

#if STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1
    stepper_motor_position_instance_t const * p_position_instance; ///< Pointer to Position module instance
#endif
} stepper_motor_speed_instance_ctrl_t;

/* PRQA S 5209 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const stepper_motor_speed_api_t g_stepper_motor_speed_on_stepper_motor_speed;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_Open(stepper_motor_speed_ctrl_t * const      p_ctrl,
                                      stepper_motor_speed_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_SPEED_Close(stepper_motor_speed_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_SPEED_Reset(stepper_motor_speed_ctrl_t * const p_ctrl); /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_STEPPER_MOTOR_SPEED_Run(stepper_motor_speed_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_SPEED_SpeedReferenceSet(stepper_motor_speed_ctrl_t * const p_ctrl,
                                                   float const                        speed_reference_rpm); /* PRQA S 5209 EOF # Advisory D-4.6 */

fsp_err_t RM_STEPPER_MOTOR_SPEED_PositionReferenceSet(stepper_motor_speed_ctrl_t * const                p_ctrl,
                                                      stepper_motor_speed_position_data_t const * const p_position_data);

fsp_err_t RM_STEPPER_MOTOR_SPEED_ParameterSet(stepper_motor_speed_ctrl_t * const        p_ctrl, /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                              stepper_motor_speed_input_t const * const p_st_input);

fsp_err_t RM_STEPPER_MOTOR_SPEED_SpeedControl(stepper_motor_speed_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_SPEED_ParameterGet(stepper_motor_speed_ctrl_t * const   p_ctrl,       /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                              stepper_motor_speed_output_t * const p_st_output);

fsp_err_t RM_STEPPER_MOTOR_SPEED_ParameterUpdate(stepper_motor_speed_ctrl_t * const      p_ctrl, /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                                 stepper_motor_speed_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_STEPPER_MOTOR_SPEED_H

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_SPEED)
 **********************************************************************************************************************/
