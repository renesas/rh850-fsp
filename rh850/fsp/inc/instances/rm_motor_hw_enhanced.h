/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_HW_ENHANCED
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_HW_ENHANCED_H
#define RM_MOTOR_HW_ENHANCED_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_motor_hw_enhanced_cfg.h"
#include "r_emu3s.h"
#include "r_adck.h"

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_TSG3 == (1)) /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
 #include "r_tsg3.h"
#endif
#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
 #if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW == (1))
  #include "r_gtm_mcs.h"
  #include "./mcs0/mcs0.h"
  #include "r_gtm_tim.h"
 #endif
 #include "r_gtm.h"
 #include "r_gtm_atom.h"
 #include "r_gtm_dtm.h"
#endif
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
 #include "r_enca.h"
 #include "rm_motor_sense_encoder.h"
#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
 #include "rm_motor_sense_resolver.h"
#endif
#include "r_pic.h"
#include "rm_motor_hw_enhanced_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_HW_ENHANCED_OPEN        (0x4D435043U)
#define     MOTOR_HW_ENHANCED_CLOSE       (0U)

#define     MOTOR_HW_ENHANCED_FLG_CLR     (0U)                                                     /* For flag clear */
#define     MOTOR_HW_ENHANCED_FLG_SET     (1U)                                                     /* For flag set */

#define     MOTOR_HW_ENHANCED_PI          (3.14159265359F)
#define     MOTOR_HW_ENHANCED_TWOPI       ((MOTOR_HW_ENHANCED_PI) * 2.0F)
#define     MOTOR_HW_ENHANCED_60_TWOPI    (60.0F / (MOTOR_HW_ENHANCED_TWOPI))                      /* To translate rad/s => rpm */
#ifndef MOTOR_HW_ENHANCED_ERROR_RETURN
 #define    MOTOR_HW_ENHANCED_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif
#define    MOTOR_HW_ENHANCED_RAD_TO_DEGREE(x)         (((x) * 360.0F) / (MOTOR_HW_ENHANCED_TWOPI)) /* PRQA S 1534, 3472 EOF # Advisory R-2.5, Advisory D-4.9 */

#define MOTOR_HW_ENHANCED_MULT_1000               (1000.0F)
#define MOTOR_HW_ENHANCED_12_BIT                  (4096.0F)

/* Lower boundary to avoid noise in angle feedback ~ 0.5 Angle resolution = pi/4096 [rad]*/
#define MOTOR_HW_ENHANCED_ANGLE_RAD_RESOLUTION    (0.00077F)
#define MOTOR_HW_ENHANCED_12BIT_CNT_TO_RAD        ((MOTOR_HW_ENHANCED_TWOPI) / (MOTOR_HW_ENHANCED_12_BIT))

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_motor_hw_enhanced_control_type /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_HW_ENHANCED_CONTROL_TYPE_SENSORLESS = 0U,
    MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER    = 1U,
    MOTOR_HW_ENHANCED_CONTROL_TYPE_HALL       = 2U,
    MOTOR_HW_ENHANCED_CONTROL_TYPE_RESOLVER   = 3U,
} motor_hw_enhanced_control_type_t;

/** List of used GTM sub-modules */
typedef enum e_motor_hw_enhanced_gtm_submodule
{
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_GTM          = 0U, ///< r_gtm stack
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_U = 1U, ///< r_gtm_atom stack of phase U
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_DTM_PHASE_U  = 2U, ///< r_gtm_dtm stack of phase U
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_V = 3U, ///< r_gtm_atom stack of phase V
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_DTM_PHASE_V  = 4U, ///< r_gtm_dtm stack of phase V
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_W = 5U, ///< r_gtm_atom stack of phase W
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_DTM_PHASE_W  = 6U, ///< r_gtm_dtm stack of phase W
#if ((1) == MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW)
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_TIM    = 7U,       ///< r_gtm_tim stack
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_NUMBER = 8U,       ///< Total number of GTM sub-modules
#else
    MOTOR_HW_ENHANCED_GTM_SUBMODULE_NUMBER = 7U,       ///< Total number of GTM sub-modules
#endif
} motor_hw_enhanced_gtm_submodule_t;                   /* PRQA S 1535 EOF # Advisory R-2.3 */

typedef enum  e_motor_hw_enhanced_3_phase_type
{
    MOTOR_HW_ENHANCED_3_PHASE_TYPE_TSG3 = 0U,
    MOTOR_HW_ENHANCED_3_PHASE_TYPE_GTM  = 1U
} motor_hw_enhanced_3_phase_type_t;

/** PWM Phase Selection for duty cycle setting */
typedef enum e_hw_enhanced_pwm_phase
{
    MOTOR_HW_ENHANCED_PWM_PHASE_U = 0U, ///< U Phase - Motor control U phase
    MOTOR_HW_ENHANCED_PWM_PHASE_V = 1U, ///< V Phase - Motor control V phase
    MOTOR_HW_ENHANCED_PWM_PHASE_W = 2U  ///< W Phase - Motor control W phase
} motor_hw_enhanced_pwm_phase_t;

typedef enum e_motor_hw_enhanced_control_state
{
    MOTOR_HW_ENHANCED_PHASE_AD_OFFSET_MEASUREMENT    = 0U, ///< Open-loop, ADC offset measurement states
    MOTOR_HW_ENHANCED_PHASE_ANGLE_OFFSET_MEASUREMENT = 1U, ///< Open-loop, Angle offset measurement statess
    MOTOR_HW_ENHANCED_PHASE_CLOSE_LOOP               = 2U  ///< Close-loop
} motor_hw_enhanced_control_state_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_hw_enhanced_motor_parameter        /* PRQA S 3630 # Advisory D-4.8 */
{
    uint16_t u2_mtr_pp;                                    ///< Pole pairs
    float    f4_mtr_r;                                     ///< Resistance [ohm]
    float    f4_mtr_ld;                                    ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                                    ///< Inductance for q-axis [H]
    float    f4_mtr_m;                                     ///< Magnet flux [Wb]
    float    f4_mtr_j;                                     ///< Rotor inertia [kgm^2]
    float    f4_mtr_shunt;                                 ///< Shunt Resistance [ohm]
    uint8_t  u1_csa_gain;                                  ///< Amplifier gain (CSA Gain)
} motor_hw_enhanced_motor_parameter_t;

/* PRQA S 5209 -- */
typedef struct st_motor_hw_enhanced_encd_param
{
    uint16_t u2_encd_ppr;              ///< Encoder PPR number
    uint16_t u2_encd_cpr;              ///< Encoder CPR number
    uint16_t u2_encd_max_cnt;          ///< Encoder software max counter value

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float f_encd_ratio;                ///< Ratio between the supported range of hardware and software

    /* PRQA S 5209 -- */
} motor_hw_enhanced_encd_param_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_hw_enhanced_extended_cfg
{
    /* ADC reference setting */
    float    f_ad_vref;                                        ///< A/D Vref
    float    f_current_range;                                  ///< A/D current measure range (max current) [A]
    float    f_vdc_range;                                      ///< A/D main line voltage measure range (max voltage) [V]
    float    f_ad_resolution;                                  ///< A/D resolution
    float    f_ad_current_offset;                              ///< A/D offset (Center value)
    float    f_ad_voltage_conversion;                          ///< A/D conversion level
    uint16_t u2_skip_sample_count;                             ///< Number of skipped samples in current offset sampling
    uint16_t u2_current_offset_calc_count;                     ///< Calculation counts for current offset
    uint32_t u2_angle_offset_calc_count;                       ///< Calculation counts for angle offset
    motor_hw_enhanced_current_coef_t u1_current_uvw_coef_type; ///< UVW current multiplication coefficient type select
    float current_conversion_gain;                             ///< UVW current multiplication coefficient value from user

    /* Sensor type */
    motor_hw_enhanced_control_type_t u1_control_type;          ///< Control type

    /* Three phase output type */
    motor_hw_enhanced_3_phase_type_t u1_3_phase_type;          ///< Three phase output type

    float f_current_ctrl_period;                               ///< Current control period [usec]

    /* Modulation Settings */
    float f4_neutral_duty;                                     ///< Duty cycle that represents 0[V]

    /* ADC group selection */
    adc_group_mask_t adc_group;                                ///< Used ADC scan group only valid for adc_b

    /* Open-loop parameter */
    float f4_ol_vd_ref;                                        ///< The d-axis voltage reference for angle calibration in open-loop drive [V]
    float f4_ol_vd_ref_max;                                    ///< The max d-axis voltage reference in angle calibration in open-loop drive [V]
    float f4_ol_vd_up_step;                                    ///< The d-axis voltage reference ramping up rate [V/T_control]
    float f4_ol_angle_up_step;                                 ///< The angle reference ramping up rate [rad/T_control]

    motor_hw_enhanced_motor_parameter_t * p_motor_parameter;   ///< Motor parameters

    motor_hw_enhanced_encd_param_t st_encd_params;             ///< Encoder sensor specific parameters
} motor_hw_enhanced_extended_cfg_t;

/* PRQA S 5209 -- */
typedef struct st_motor_hw_enhanced_emu3s_callback_arg
{
    /* For EMU3S(Motor control Unit) callback */
    emu3s_callback_args_t emu3s_callback0_args; ///< For call EMU3S(Motor control Unit) callbackSet function
} motor_hw_enhanced_emu3s_callback_arg_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_hw_enhanced_instance_ctrl
{
    uint32_t open;
    uint8_t  u1_active;                               ///< Flag to set active/inactive the current control
    motor_hw_enhanced_control_state_t u1_motor_state; ///< Flag to set the phase motor is in.
    uint8_t u1_flag_port_enable;                      ///< The flag represents that PWM port should be enabled.

    float f_id_ref;                                   ///< Reference d-axis current [A] : move to st_input
    float f_iq_ref;                                   ///< Reference q-axis current [A] : move to st_input
    float f_iu_ad;                                    ///< U phase current [A]
    float f_iv_ad;                                    ///< V phase current [A]
    float f_iw_ad;                                    ///< W phase current [A]
    float f_id_ad;                                    ///< D-axis current [A]
    float f_iq_ad;                                    ///< Q-axis current [A]
    float f_vd_ref;                                   ///< Reference d-axis voltage [V]
    float f_vq_ref;                                   ///< Reference q-axis voltage [V]
    float f_vdc_ad;                                   ///< Main line voltage [V]
    float f_speed_rad;                                ///< Motor rotational speed [rad/s]
    float f_rotor_mech_angle;                         ///< Motor rotor angle [radian] (Mechanical)
    float f_rotor_mech_pre_angle;                     ///< Motor rotor angle of previous time [radian] (Mechanical)
    float f_rotor_angle_cnt;                          ///< Motor rotor angle [raw count] (Mechanical)
    float f_rotor_angle_pre_cnt;                      ///< Motor rotor angle previous value [raw count] (Mechanical)
    float f_rotor_angle;                              ///< Motor rotor angle [radian] (Electrical)
    float f_position_rad;                             ///< Rotor position [radian] (Mechanical)

    /* For current offset calculation */
    uint8_t  u1_flag_offset_calc;                     ///< The flag represents that the current offset measurement is finished
    uint16_t u2_offset_calc_times;                    ///< Calculation times for current offset
    float    f_offset_iu;                             ///< U phase current offset value [A]
    float    f_offset_iv;                             ///< V phase current offset value [A]
    float    f_offset_iw;                             ///< W phase current offset value [A]
    float    f_sum_iu_ad;                             ///< U phase current summation value to calculate offset [A]
    float    f_sum_iv_ad;                             ///< V phase current summation value to calculate offset [A]
    float    f_sum_iw_ad;                             ///< W phase current summation value to calculate offset [A]

    /* For angle offset measurement */
    motor_hw_enhanced_angle_adjust_t e_adjust_status; ///< Angle Adjustment Status
    float    f_elec_angle;                            ///< Injected virtual electrical angle for angle offset measurement [rad]
    uint8_t  u1_flag_angle_offset_calc;               ///< The flag represents that the angle offset measurement is finished
    uint32_t u2_angle_offset_times;                   ///< Calculation times for angle offset

    uint8_t u1_adjust_count_full;                     ///< Angle adjustment count full

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))

    /* For angle offset measurement - specific for encoder type */
    uint8_t u1_flag_z_position;        ///< The flag represents that the Z position is detected
#endif
    uint16_t u2_mech_offset;           ///< Angle count offset value

    /* For Speed Control Interface (to Angle module) */
    float   f_ed;
    float   f_eq;
    float   f_phase_err;                  ///< Error of motor phase
    uint8_t u1_flag_crnt_offset;          ///< Finish flag to measure current offset
    uint8_t u1_flag_pos_offset;           ///< Finish flag to measure angle offset

    emu3s_pi_params_t * st_pi_params;     ///< D-axis current PI controller

    motor_hw_enhanced_input_t  st_input;  ///< Data buffer from speed control
    motor_hw_enhanced_output_t st_output; ///< Data buffer to speed control

    motor_hw_enhanced_cfg_t const * p_cfg;

    /* For TSG3(Timer) callback */
    timer_callback_args_t timer_callback_args;                        ///< For call TSG3(Timer) callbackSet function
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))

    /* For ENCA(Timer) callback */
    enca_callback_args_t enca_callback_args;                          ///< For call ENCA(Timer) callbackSet function
#endif

    /* For EMU3S(Motor control Unit) callback */
    motor_hw_enhanced_emu3s_callback_arg_t st_emu3s_callback_args[8]; ///< For call EMU3S(Motor control Unit) callbackSet function
} motor_hw_enhanced_instance_ctrl_t;

/* PRQA S 5209 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const motor_hw_enhanced_api_t g_motor_current_on_motor_hw_enhanced;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_Open(motor_hw_enhanced_ctrl_t * const      p_ctrl,
                                    motor_hw_enhanced_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_HW_ENHANCED_Close(motor_hw_enhanced_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_HW_ENHANCED_Reset(motor_hw_enhanced_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_HW_ENHANCED_Run(motor_hw_enhanced_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_HW_ENHANCED_CurrentReferenceSet(motor_hw_enhanced_ctrl_t * const p_ctrl,
                                                   float const                      id_reference, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                   float const                      iq_reference);

fsp_err_t RM_MOTOR_HW_ENHANCED_SpeedPhaseSet(motor_hw_enhanced_ctrl_t * const p_ctrl,
                                             float const                      speed,
                                             float const                      phase);
fsp_err_t RM_MOTOR_HW_ENHANCED_SpeedGet(motor_hw_enhanced_ctrl_t * const p_ctrl, float * const p_speed_rpm);
fsp_err_t RM_MOTOR_HW_ENHANCED_ParameterGet(motor_hw_enhanced_ctrl_t * const   p_ctrl,
                                            motor_hw_enhanced_output_t * const p_st_output);

fsp_err_t RM_MOTOR_HW_ENHANCED_ParameterSet(motor_hw_enhanced_ctrl_t * const        p_ctrl,
                                            motor_hw_enhanced_input_t const * const p_st_input);

fsp_err_t RM_MOTOR_HW_ENHANCED_PhaseVoltageGet(motor_hw_enhanced_ctrl_t * const        p_ctrl,
                                               motor_hw_enhanced_voltage_get_t * const p_voltage);

fsp_err_t RM_MOTOR_HW_ENHANCED_CurrentGet(motor_hw_enhanced_ctrl_t * const        p_ctrl,
                                          motor_hw_enhanced_current_get_t * const p_st_current);

fsp_err_t RM_MOTOR_HW_ENHANCED_FlagCurrentOffsetGet(motor_hw_enhanced_ctrl_t * const p_ctrl,
                                                    uint8_t * const                  p_flag_offset);

fsp_err_t RM_MOTOR_HW_ENHANCED_CurrentOffsetRestart(motor_hw_enhanced_ctrl_t * const p_ctrl); /* PRQA S 1710 # Advisory D-4.5 */
fsp_err_t RM_MOTOR_HW_ENHANCED_FlagAngleOffsetGet(motor_hw_enhanced_ctrl_t * const p_ctrl,
                                                  uint8_t * const                  p_flag_offset);

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_HW_ENHANCED)
 **********************************************************************************************************************/

void rm_motor_hw_enhanced_resolver_cyclic(motor_hw_enhanced_instance_t const * p_ctrl);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_MOTOR_HW_ENHANCED_H

/*******************************************************************************************************************//**
 **********************************************************************************************************************/
