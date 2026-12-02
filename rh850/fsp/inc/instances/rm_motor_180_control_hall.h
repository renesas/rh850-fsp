/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_CONTROL_HALL
 * @brief 180-degree sinusoidal motor control using Hall sensors for rotor position.
 *
 * This module drives a 3-phase motor with sinusoidal phase-voltage modulation, using three Hall-effect
 * sensors to detect the rotor sector. The 3-bit Hall state (Hu<<2 | Hv<<1 | Hw<<0) is read from GPIO on
 * each control interrupt and mapped through a per-direction lookup table to an electrical angle, which is
 * then interpolated between Hall edges from the measured speed to produce a smooth 180-degree sine output.
 *
 * Supported features:
 * - Hall-sensor-based rotor position sensing with per-direction (CW/CCW) Hall-to-angle lookup table.
 * - Sinusoidal 180-degree phase-voltage output from a 720-point sine table (0.5 deg/unit).
 * - Angle interpolation between Hall edges using measured speed.
 * - Signed speed command for CW/CCW rotation, with speed-state reset on direction reversal.
 * - Configurable current direction (normal/reverse) via Hall-state inversion.
 * - Safe restart by waiting for the motor to spin down before re-running.
 * - Hall timeout-error detection (no edge within the timeout window).
 * - Hall pattern-error detection (invalid all-LOW / all-HIGH Hall states).
 * - Current, voltage-reference, wait-stop, timeout-error, and pattern-error status APIs.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_180_CONTROL_HALL_H
#define RM_MOTOR_180_CONTROL_HALL_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_timer_api.h"
#include "rm_motor_180_driver_api.h"
#include "rm_motor_180_driver.h"
#include "rm_motor_180_control_api.h"
#include "rm_motor_180_control_hall_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_180_CONTROL_HALL_TIMES    (6U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Hall electric current direction */
typedef enum e_motor_180_control_hall_current_direction    /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_CONTROL_HALL_CURRENT_DIRECTION_NORMAL  = 0U, ///< Normal electric current direction.
    MOTOR_180_CONTROL_HALL_CURRENT_DIRECTION_REVERSE = 1U, ///< Reverse electric current direction.
} motor_180_control_hall_current_direction_t;

/** Extended configurations for motor 180 control hall */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_control_hall_extended_cfg                  /* PRQA S 1536 # Advisory R-2.4 */
{
    bsp_io_port_pin_t port_hall_sensor_u;                              ///< Hall sensor port U
    bsp_io_port_pin_t port_hall_sensor_v;                              ///< Hall sensor port V
    bsp_io_port_pin_t port_hall_sensor_w;                              ///< Hall sensor port W
    motor_180_control_hall_current_direction_t current_direction;      ///< Hall electric current direction

    float    f4_adc_period_s;                                          ///< ADC interrupt period [s].
    float    f4_start_refv;                                            ///< Initial voltage reference at drive start (V). Seeds PI integral term (f4_pi_ctrl_refi) when PI control begins.
    uint32_t u4_hall_wait_cnt;                                         ///< Wait counts of hall interrupts for speed calculation
    uint32_t u4_stop_judge_time;                                       ///< Stop judge time

    motor_180_driver_instance_t const * p_motor_180_driver_instance;   ///< Motor 180 driver access module
    timer_instance_t const            * p_speed_cyclic_timer_instance; ///< Cyclic process of speed control timer module
    timer_instance_t const            * p_speed_calc_timer_instance;   ///< Speed calculate timer module

    /* Hall state -> electrical angle table [2][8]:
     *  - Row 0 = CW,  Row 1 = CCW
     *  - Column index = 3-bit Hall state (Hu<<2 | Hv<<1 | Hw<<0)
     *  - Value = index into 720-point sine table (0.5 deg/unit, so 180-degree = 360)
     *  - States [0] and [7] are invalid; set to 0.
     */
    uint16_t const (*p_hall_angle_table)[8];                           ///< Pointer to Hall angle table [2][8]

    /* Pseudo-speed startup parameters
     * When f4_speed_rad is below f4_startup_speed_threshold_rad, a synthetic
     * pseudo-speed is injected into angle_update() so that the electrical angle
     * advances even before the first Hall edge arrives.
     */
    float f4_startup_speed_threshold_rad;                              ///< Speed below which pseudo-speed is used [rad/s electrical]
    float f4_target_pseudo_speed_rad;                                  ///< Maximum pseudo-speed magnitude [rad/s electrical]
    float f4_pseudo_speed_step_rad;                                    ///< Pseudo-speed ramp increment per ADC interrupt [rad/s]

    /* PRQA S 0288 ++ # DP_MSR_D-1.1_UC1 */

    /* Startup constant-voltage hold duration.
     * Number of speed_cyclic timer ticks (1 ms each) to hold f4_start_refv
     * before handing off to PI control.  Prevents immediate PI saturation
     * when f4_speed_rad = 0 at startup.
     * Set to 0 to disable (immediate PI handoff - legacy behaviour).
     */

    /* PRQA S 0288 -- */
    uint32_t u4_const_v_hold_cnt;      ///< Ticks to hold constant startup voltage before PI handoff [speed_cyclic ticks]
} motor_180_control_hall_extended_cfg_t;

/* PRQA S 5209 -- */

/** 180 control hall instance control block */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_control_hall_instance_ctrl         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                             ///< Used to determine if the channel is configured

    motor_180_control_status_t             active;             ///< Flag to set active/inactive the motor 180 control
    motor_180_control_run_mode_t           run_mode;           ///< Drive mode
    motor_180_control_timeout_error_flag_t timeout_error_flag; ///< Timeout error status
    motor_180_control_pattern_error_flag_t pattern_error_flag; ///< Hall pattern error status

    motor_180_control_rotation_direction_t direction;          ///< Rotational direction (0:CW ,1:CCW)
    float    f4_speed_calc_base;                               ///< Base counts to calculate rotation speed
    float    f4_rpm2rad;                                       ///< Conversion factor from rpm to electrical rad/s
    float    f4_v_ref;                                         ///< Voltage reference (output of speed PI control)
    float    f4_ref_speed_rad;                                 ///< Motor speed reference
    float    f4_ref_speed_rad_ctrl;                            ///< Motor speed reference for speed PI control
    float    f4_speed_rad;                                     ///< Motor speed
    uint32_t u4_cnt_speed_pi;                                  ///< Counter for period of speed PI control
    motor_180_control_wait_stop_flag_t flag_wait_stop;         ///< Flag for waiting for motor stop
    uint32_t u4_cnt_wait_stop;                                 ///< Counter for waiting motor stop
    motor_180_control_speed_ref_t   flag_speed_ref;            ///< Speed reference flag
    motor_180_control_voltage_ref_t flag_voltage_ref;          ///< Voltage reference flag
    uint32_t u4_cnt_timeout;                                   ///< Counter for timeout error
    uint32_t u4_hall_timer_cnt;                                ///< Value of timer counter
    uint32_t u4_pre_hall_timer_cnt;                            ///< Previous value of timer counter
    uint32_t u4_timer_cnt_ave;                                 ///< Accumulated timer counts for six 60-degree Hall intervals
    uint32_t u4_timer_cnt_buf[MOTOR_180_CONTROL_HALL_TIMES];   ///< Counts for 60 degrees
    uint32_t u4_timer_cnt_num;                                 ///< Array element number before 360 degrees
    uint8_t  u1_speed_buf_filled;                              ///< Number of speed buffer slots filled with real measurements [0..6].

    float f4_pi_ctrl_err;                                      ///< PI control error
    float f4_pi_ctrl_refi;                                     ///< PI control buffer of integral term

    uint32_t u4_hall_intr_cnt;                                 ///< For start timing of speed calculation

    uint8_t u1_last_hall_signal;                               ///< Previous Hall GPIO state (SW edge detection)

    float f4_pseudo_speed_rad;                                 ///< Synthetic speed injected during zero-speed startup [rad/s electrical].

    uint32_t u4_const_v_cnt;                                   ///< Counter for constant-voltage hold duration at startup

    float f4_angle_u;                                          ///< Electrical angle for phase U, unit: [0.0 ~ 719.5] (0.5 deg/unit, 720-point table)

    motor_180_control_cfg_t const * p_cfg;                     ///< Pointer of configuration structure

    timer_direction_t timer_direction;                         ///< Hold timer direction

    timer_callback_args_t timer_args;                          ///< For call timer callbackSet function
} motor_180_control_hall_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance */

extern const motor_180_control_api_t g_motor_180_control_on_motor_180_control_hall; /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_Open(motor_180_control_ctrl_t * const      p_ctrl,
                                         motor_180_control_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_Close(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_Run(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_Stop(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_Reset(motor_180_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_SpeedSet(motor_180_control_ctrl_t * const p_ctrl,       /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                             float const                      speed_rpm);   /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_CONTROL_HALL_SpeedGet(motor_180_control_ctrl_t * const p_ctrl,       /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                             float * const                    p_speed_rpm); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_CONTROL_HALL_CurrentGet(motor_180_control_ctrl_t * const          p_ctrl,
                                               motor_180_driver_current_status_t * const p_current_status);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_WaitStopFlagGet(motor_180_control_ctrl_t * const           p_ctrl,
                                                    motor_180_control_wait_stop_flag_t * const p_flag);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_TimeoutErrorFlagGet(motor_180_control_ctrl_t * const               p_ctrl,
                                                        motor_180_control_timeout_error_flag_t * const p_timeout_error_flag);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_PatternErrorFlagGet(motor_180_control_ctrl_t * const               p_ctrl,
                                                        motor_180_control_pattern_error_flag_t * const p_pattern_error_flag);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_VoltageRefGet(motor_180_control_ctrl_t * const        p_ctrl,
                                                  motor_180_control_voltage_ref_t * const p_voltage_ref);

fsp_err_t RM_MOTOR_180_CONTROL_HALL_ParameterUpdate(motor_180_control_ctrl_t * const      p_ctrl,
                                                    motor_180_control_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* RM_MOTOR_180_CONTROL_HALL_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_CONTROL_HALL)
 **********************************************************************************************************************/
