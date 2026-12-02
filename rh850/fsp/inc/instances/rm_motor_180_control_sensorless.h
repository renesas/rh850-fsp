/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_CONTROL_SENSORLESS
 * @brief 180-degree sinusoidal sensorless motor control using open-loop V/f or BEMF observer + PLL.
 *
 * This module drives a 3-phase motor with sinusoidal phase-voltage modulation without using position sensors.
 * It supports a sensorless startup sequence and two selectable DRIVE-phase control methods:
 *
 * - OPENLOOP_VF: Forced-commutation V/f control. The electrical angle is advanced from the commanded speed reference,
 *   and the output voltage follows a V/f profile.
 *
 * - CLOSEDLOOP_BEMF: Sensorless closed-loop control using an internal dq BEMF voltage-disturbance observer and PLL.
 *   The observer estimates phase error from measured phase currents and applied voltage, then the PLL estimates rotor
 *   electrical speed and angle. The estimated speed is used as feedback for the speed PI loop.
 *
 * Supported features:
 * - Sensorless motor startup using draw-in and open-loop ramp.
 * - Selectable open-loop V/f or closed-loop BEMF + PLL DRIVE operation.
 * - Sinusoidal 180-degree phase-voltage output.
 * - Signed speed command for CW/CCW rotation.
 * - Safe direction reversal by ramping down near zero speed before flipping direction.
 * - Estimated speed readback in closed-loop mode.
 * - Current, voltage-reference, wait-stop, timeout-error, and pattern-error status APIs.
 * - Loss-of-sync/divergence detection using estimated phase error in closed-loop operation.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_180_CONTROL_SENSORLESS_H
#define RM_MOTOR_180_CONTROL_SENSORLESS_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_timer_api.h"
#include "rm_motor_180_driver_api.h"
#include "rm_motor_180_driver.h"
#include "rm_motor_180_control_api.h"
#include "rm_motor_180_control_sensorless_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Draw-in initial position state */
typedef enum e_motor_180_control_sensorless_draw_in_position    /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_INIT     = 0, ///< Initial (no draw-in active)
    MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_1ST_TIME = 1, ///< 1st draw-in position (theta = 0)
    MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_2ND_TIME = 2, ///< 2nd draw-in position (theta = pi/3)
} motor_180_control_sensorless_draw_in_position_t;

/** Control method selector for the DRIVE phase */
typedef enum e_motor_180_control_sensorless_method              /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_CONTROL_SENSORLESS_METHOD_OPENLOOP_VF     = 0,    ///< Open-loop V/f
    MOTOR_180_CONTROL_SENSORLESS_METHOD_CLOSEDLOOP_BEMF = 1,    ///< Open-loop V/f startup, then closed-loop BEMF observer + PLL
} motor_180_control_sensorless_method_t;

/** Extended configurations for motor 180 sinusoidal sensorless control */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_control_sensorless_extended_cfg /* PRQA S 1536 # Advisory R-2.4 */
{
    float    f4_adc_period_s;                               ///< ADC interrupt period [s]
    uint32_t u4_stop_judge_time;                            ///< Stop judge time (counts)

    /* Boot / draw-in parameters */
    float    f4_max_boot_v;                                 ///< Max output voltage during boot mode [V]
    float    f4_boot_ref_v;                                 ///< Target voltage for draw-in hold [V]
    uint32_t u4_v_up_time;                                  ///< Voltage ramp-up time [speed cyclic counts]
    uint32_t u4_v_const_time;                               ///< Draw-in hold time per position [speed cyclic counts]

    /* Open-loop ramp parameters */
    int32_t s4_ol_start_rpm;                                ///< Open-loop start speed [rpm]
    float   f4_ol_start_refv;                               ///< Open-loop start voltage [V]
    float   f4_ol_mode1_rate_rpm;                           ///< Speed ramp rate in mode 1 [rpm/speed-cyclic-period]
    int32_t s4_ol_mode1_change_rpm;                         ///< Speed threshold to exit mode 1 [rpm]
    float   f4_ol_mode2_rate_refv;                          ///< Voltage ramp rate in mode 2 [V/speed-cyclic-period]
    float   f4_ol_mode2_rate_rpm;                           ///< Speed ramp rate in mode 2 [rpm/speed-cyclic-period]
    int32_t s4_ol_mode2_change_rpm;                         ///< Speed threshold to exit mode 2 [rpm]
    float   f4_ol_mode3_rate_refv;                          ///< Voltage ramp rate in mode 3 [V/speed-cyclic-period]
    float   f4_ol_mode3_max_refv;                           ///< Max open-loop voltage before closed-loop handover; PI integrator starts at 0 and feed-forward carries the voltage [V]

    /* PRQA S 0288 ++ # DP_MSR_D-1.1_UC1 */
    /* Speed PI output voltage limits - applied directly as sine modulation amplitude */
    /* PRQA S 0288 -- */
    float f4_v_ref_max;                                                ///< Maximum voltage reference output from speed PI [V]
    float f4_v_ref_min;                                                ///< Minimum voltage reference output from speed PI [V] (>= 0.0)

    /* BEMF estimator error monitoring */
    float f4_phase_err_limit;                                          ///< Phase error threshold from BEMF estimator for divergence detection [rad]

    /* Control method */
    motor_180_control_sensorless_method_t method;                      ///< DRIVE method: open-loop V/f or closed-loop BEMF sensorless
    float    f4_vf_margin;                                             ///< V/f voltage margin over BEMF (Vff = flux*omega_elec*margin)
    float    f4_mtr_i_nominal;                                         ///< Motor nominal current [Arms] - bounds the BEMF observer estimate
    float    f4_obs_omega_hz;                                          ///< BEMF observer natural frequency [Hz]
    float    f4_obs_zeta;                                              ///< BEMF observer damping ratio
    float    f4_pll_omega_hz;                                          ///< PLL speed-loop natural frequency [Hz]
    float    f4_pll_zeta;                                              ///< PLL speed-loop damping ratio
    uint32_t u4_diverge_cnt_limit;                                     ///< Sustained ADC-cycle count above phase-err limit before flagging divergence

    /* CLOSEDLOOP_BEMF startup/low-speed pseudo-speed blend */
    float f4_startup_speed_threshold_rad;                              ///< Drive angle with forced pseudo-speed
    float f4_pseudo_speed_step_rad;                                    ///< Pseudo-speed ramp step toward the commanded speed [rad/s per ADC tick]

    motor_180_driver_instance_t const * p_motor_180_driver_instance;   ///< Motor 180 driver access module
    timer_instance_t const            * p_speed_cyclic_timer_instance; ///< Cyclic process of speed control timer module
} motor_180_control_sensorless_extended_cfg_t;

/* PRQA S 5209 -- */

/** 180 sinusoidal sensorless control instance control block */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_control_sensorless_instance_ctrl      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                                ///< Used to determine if the channel is configured

    motor_180_control_status_t             active;                ///< Flag to set active/inactive the motor 180 control
    motor_180_control_run_mode_t           run_mode;              ///< Drive mode (INIT / BOOT / DRIVE)
    motor_180_control_timeout_error_flag_t timeout_error_flag;    ///< Timeout error status
    motor_180_control_pattern_error_flag_t pattern_error_flag;    ///< Stall-detection error status

    motor_180_control_rotation_direction_t direction;             ///< Active rotational direction used by angle integrator (0:CW, 1:CCW)
    motor_180_control_rotation_direction_t direction_pending;     ///< Requested direction; applied to 'direction' once speed ramps to ~0
    float    f4_rpm2rad;                                          ///< Conversion factor: rpm -> rad/s (= pole_pairs * 2pi/60)
    float    f4_v_ref;                                            ///< Sinusoidal voltage magnitude [V] - output of speed PI.
    float    f4_ref_speed_rad;                                    ///< Active motor speed reference magnitude [rad/s] (set by SpeedSet API)
    float    f4_ref_speed_rad_pending;                            ///< Requested speed magnitude pending a deferred direction reversal [rad/s]
    float    f4_ref_speed_rad_ctrl;                               ///< Ramped speed reference (magnitude) [rad/s]
    float    f4_speed_rad;                                        ///< BEMF/PLL-estimated electrical speed [rad/s] (signed; feedback for speed PI)
    uint32_t u4_cnt_speed_pi;                                     ///< Counter for speed PI decimation
    motor_180_control_wait_stop_flag_t flag_wait_stop;            ///< Flag for waiting for motor stop
    uint32_t u4_cnt_wait_stop;                                    ///< Counter for waiting motor stop
    motor_180_control_sensorless_draw_in_position_t flag_draw_in; ///< Draw-in position state
    uint32_t u4_cnt_adj_v;                                        ///< Voltage ramp/hold counter
    motor_180_control_speed_ref_t   flag_speed_ref;               ///< Speed reference state flag
    motor_180_control_voltage_ref_t flag_voltage_ref;             ///< Voltage reference state flag
    uint32_t u4_cnt_timeout;                                      ///< Counter for timeout error detection

    float f4_pi_ctrl_err;                                         ///< Speed PI error (omega_ref - |omega_est|) [rad/s]
    float f4_pi_ctrl_refi;                                        ///< Speed PI integral buffer [V]

    float f4_angle_rad;                                           ///< Estimated electrical angle theta_est [rad]

    motor_180_control_cfg_t const * p_cfg;                        ///< Pointer of configuration structure

    timer_callback_args_t timer_args;                             ///< For call timer callbackSet function

    /* Internal BEMF observer + PLL state (sinusoidal sensorless, closed-loop) */
    float f4_id;                                                  ///< Measured d-axis current [A] (Park of iu/iw at theta_est)
    float f4_iq;                                                  ///< Measured q-axis current [A]

    /* dq BEMF (voltage-disturbance) observer state */
    float f4_obs_dt;                                              ///< Observer/control period [s]
    float f4_obs_dest_limit;                                      ///< Disturbance/estimated-current limit [A]

    /* d-axis */
    float f4_obs_k1_d;                                            ///< d-axis observer gain 1
    float f4_obs_k2_d;                                            ///< d-axis observer gain 2
    float f4_obs_id_pre;                                          ///< previous measured id
    float f4_obs_id_est;                                          ///< previous estimated id
    float f4_obs_dest_d;                                          ///< d-axis estimated voltage disturbance

    /* q-axis */
    float f4_obs_k1_q;                                            ///< q-axis observer gain 1
    float f4_obs_k2_q;                                            ///< q-axis observer gain 2
    float f4_obs_iq_pre;                                          ///< previous measured iq
    float f4_obs_iq_est;                                          ///< previous estimated iq
    float f4_obs_dest_q;                                          ///< q-axis estimated voltage disturbance

    float f4_ed;                                                  ///< estimated d-axis BEMF
    float f4_eq;                                                  ///< estimated q-axis BEMF
    float f4_phase_err_rad;                                       ///< estimated phase (angle) error [rad]

    /* PLL speed estimator state */
    float f4_pll_kp;                                              ///< PLL proportional gain
    float f4_pll_ki;                                              ///< PLL integral gain
    float f4_pll_i_speed;                                         ///< PLL integrator [rad/s]

    uint8_t  u1_flg_closed_loop;                                  ///< 0: open-loop (BOOT), 1: closed-loop PLL (DRIVE)
    uint8_t  u1_flg_pll_start;                                    ///< 1: PLL integrator needs seeding at first closed-loop step
    uint8_t  u1_using_est;                                        ///< 1: angle/speed currently from PLL estimate; 0: from pseudo-speed
    uint32_t u4_diverge_cnt;                                      ///< Phase-error divergence debounce counter
    float    f4_pseudo_speed_rad;                                 ///< Forced pseudo-speed used to drive the angle at low/unreliable BEMF [rad/s]
} motor_180_control_sensorless_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance */
extern const motor_180_control_api_t g_motor_180_control_on_motor_180_control_sensorless; /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Open(motor_180_control_ctrl_t * const      p_ctrl,
                                               motor_180_control_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Close(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Run(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Stop(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Reset(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_SpeedSet(motor_180_control_ctrl_t * const p_ctrl, float const speed_rpm);     /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_SpeedGet(motor_180_control_ctrl_t * const p_ctrl, float * const p_speed_rpm); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_CurrentGet(motor_180_control_ctrl_t * const          p_ctrl,
                                                     motor_180_driver_current_status_t * const p_current_status);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_WaitStopFlagGet(motor_180_control_ctrl_t * const           p_ctrl,
                                                          motor_180_control_wait_stop_flag_t * const p_flag);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_TimeoutErrorFlagGet(motor_180_control_ctrl_t * const               p_ctrl,
                                                              motor_180_control_timeout_error_flag_t * const p_timeout_error_flag);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_PatternErrorFlagGet(motor_180_control_ctrl_t * const               p_ctrl,
                                                              motor_180_control_pattern_error_flag_t * const p_pattern_error_flag);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_VoltageRefGet(motor_180_control_ctrl_t * const        p_ctrl,
                                                        motor_180_control_voltage_ref_t * const p_voltage_ref);

fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_ParameterUpdate(motor_180_control_ctrl_t * const      p_ctrl,
                                                          motor_180_control_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* RM_MOTOR_180_CONTROL_SENSORLESS_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_CONTROL_SENSORLESS)
 **********************************************************************************************************************/
