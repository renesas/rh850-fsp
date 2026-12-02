/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_120_CONTROL_HALL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_120_CONTROL_HALL_H
#define RM_MOTOR_120_CONTROL_HALL_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_timer_api.h"
#include "r_external_irq_api.h"
#include "rm_motor_120_driver_api.h"
#include "rm_motor_120_driver.h"
#include "rm_motor_120_control_api.h"
#include "rm_motor_120_control_hall_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_120_CONTROL_HALL_TIMES    (6U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Hall electric current direction */
typedef enum e_motor_120_control_hall_current_direction    /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_120_CONTROL_HALL_CURRENT_DIRECTION_NORMAL  = 0U, ///< Normal electric current direction.
    MOTOR_120_CONTROL_HALL_CURRENT_DIRECTION_REVERSE = 1U, ///< Reverse electric current direction.
} motor_120_control_hall_current_direction_t;

/** Extended configurations for motor 120 control hall */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_120_control_hall_extended_cfg
{
    bsp_io_port_pin_t port_hall_sensor_u;                              ///< Hall sensor port U
    bsp_io_port_pin_t port_hall_sensor_v;                              ///< Hall sensor port V
    bsp_io_port_pin_t port_hall_sensor_w;                              ///< Hall sensor port W
    motor_120_control_hall_current_direction_t current_direction;      ///< Hall electric current direction

    float    f4_start_refv;                                            ///< Reference voltage for boot mode
    uint32_t u4_hall_wait_cnt;                                         ///< Wait counts of hall interrupts for speed calculation
    uint32_t u4_stop_judge_time;                                       ///< Stop judge time
    uint32_t u4_min_speed_rpm;                                         ///< Minimum limit speed (rpm) (mechanical angle)
    uint32_t u4_hall_interrupt_mask_value;                             ///< For limiting hall interrupt processing. Limited by the number of ADC interrupts

    motor_120_driver_instance_t const * p_motor_120_driver_instance;   ///< Motor 120 driver access module
    timer_instance_t const            * p_speed_cyclic_timer_instance; ///< Cyclic process of speed control timer module
    timer_instance_t const            * p_speed_calc_timer_instance;   ///< Speed calculate timer module

    /* Instances of hall signal interrupts */
    external_irq_instance_t const * p_u_hall_irq_instance;             ///< U phase hall interrupt
    external_irq_instance_t const * p_v_hall_irq_instance;             ///< V phase hall interrupt
    external_irq_instance_t const * p_w_hall_irq_instance;             ///< W phase hall interrupt
} motor_120_control_hall_extended_cfg_t;

/* PRQA S 5209 -- */

/** 120 control hall instance control block */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_120_control_hall_instance_ctrl
{
    uint32_t open;                                             ///< Used to determine if the channel is configured

    motor_120_control_status_t             active;             ///< Flag to set active/inactive the motor 120 control
    motor_120_control_run_mode_t           run_mode;           ///< Drive mode
    motor_120_control_timeout_error_flag_t timeout_error_flag; ///< Timeout error status
    motor_120_control_pattern_error_flag_t pattern_error_flag; ///< Hall pattern error status

    motor_120_control_rotation_direction_t direction;          ///< Rotational direction (0:CW ,1:CCW)
    float    f4_speed_calc_base;                               ///< Base counts to calculate rotation speed
    float    f_rpm2rad;                                        ///< Translate value to radian/second to rpm
    float    f4_v_ref;                                         ///< Voltage reference (output of speed PI control)
    float    f4_ref_speed_rad;                                 ///< Motor speed reference
    float    f4_ref_speed_rad_ctrl;                            ///< Motor speed reference for speed PI control
    float    f4_speed_rad;                                     ///< Motor speed
    uint32_t u4_cnt_speed_pi;                                  ///< Counter for period of speed PI control
    motor_120_control_wait_stop_flag_t flag_wait_stop;         ///< Flag for waiting for motor stop
    uint32_t u4_cnt_wait_stop;                                 ///< Counter for waiting motor stop
    motor_120_driver_phase_pattern_t v_pattern;                ///< Voltage pattern
    motor_120_control_speed_ref_t    flag_speed_ref;           ///< Speed reference flag
    motor_120_control_voltage_ref_t  flag_voltage_ref;         ///< Voltage reference flag
    uint32_t u4_cnt_timeout;                                   ///< Counter for timeout error
    uint32_t u4_hall_timer_cnt;                                ///< Value of timer counter
    uint32_t u4_pre_hall_timer_cnt;                            ///< Previous value of timer counter
    int32_t  s4_timer_cnt_ave;                                 ///< Counts for 360 degrees
    uint32_t u4_timer_cnt_buf[MOTOR_120_CONTROL_HALL_TIMES];   ///< Counts for 60 degrees
    uint32_t u4_timer_cnt_num;                                 ///< Array element number before 360 degrees

    float f4_pi_ctrl_err;                                      ///< PI control error
    float f4_pi_ctrl_refi;                                     ///< PI control buffer of integral term

    uint32_t u4_hall_intr_cnt;                                 ///< For start timing of speed calculation

    uint32_t u4_adc_interrupt_cnt;                             ///< Number of ADC interrupt processing

    motor_120_control_cfg_t const * p_cfg;                     ///< Pointer of configuration structure

    timer_direction_t timer_direction;                         ///< Hold timer direction

    external_irq_callback_args_t hall_interrupt_args;          ///< For call IRQ callbackSet function
    timer_callback_args_t        timer_args;                   ///< For call timer callbackSet function
} motor_120_control_hall_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance. */
extern const motor_120_control_api_t g_motor_120_control_on_motor_120_control_hall; /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_CONTROL_HALL_Open(motor_120_control_ctrl_t * const      p_ctrl,
                                         motor_120_control_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_Close(motor_120_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_Run(motor_120_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_Stop(motor_120_control_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_Reset(motor_120_control_ctrl_t * const p_ctrl);                               /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_MOTOR_120_CONTROL_HALL_SpeedSet(motor_120_control_ctrl_t * const p_ctrl, float const speed_rpm);     /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_120_CONTROL_HALL_SpeedGet(motor_120_control_ctrl_t * const p_ctrl, float * const p_speed_rpm); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_120_CONTROL_HALL_CurrentGet(motor_120_control_ctrl_t * const          p_ctrl,
                                               motor_120_driver_current_status_t * const p_current_status);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_WaitStopFlagGet(motor_120_control_ctrl_t * const           p_ctrl,
                                                    motor_120_control_wait_stop_flag_t * const p_flag);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_TimeoutErrorFlagGet(motor_120_control_ctrl_t * const               p_ctrl,
                                                        motor_120_control_timeout_error_flag_t * const p_timeout_error_flag);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_PatternErrorFlagGet(motor_120_control_ctrl_t * const               p_ctrl,
                                                        motor_120_control_pattern_error_flag_t * const p_pattern_error_flag);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_VoltageRefGet(motor_120_control_ctrl_t * const        p_ctrl,
                                                  motor_120_control_voltage_ref_t * const p_voltage_ref);

fsp_err_t RM_MOTOR_120_CONTROL_HALL_ParameterUpdate(motor_120_control_ctrl_t * const      p_ctrl,
                                                    motor_120_control_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_MOTOR_120_CONTROL_HALL_H

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_120_CONTROL_HALL)
 **********************************************************************************************************************/
