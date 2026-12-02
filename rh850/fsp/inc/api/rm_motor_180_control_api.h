/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup MOTOR_180_CONTROL_API Motor 180-Degree Control Interface
 * @brief Interface for motor 180 control functions.
 *
 * @section MOTOR_180_CONTROL_API_Summary Summary
 * The motor 180 control interface for speed calculation and setting, fixed cycle processing
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_MOTOR_180_CONTROL_API_H
#define RM_MOTOR_180_CONTROL_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes */
#include "bsp_api.h"
#include "rm_motor_180_driver_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can trigger a callback function */
typedef enum e_motor_180_control_event
{
    MOTOR_180_CONTROL_EVENT_ADC_FORWARD    = 1, ///< Event before motor 180 driver process
    MOTOR_180_CONTROL_EVENT_ADC_BACKWARD   = 2, ///< Event after motor 180 driver process
    MOTOR_180_CONTROL_EVENT_CYCLE_FORWARD  = 3, ///< Before cyclic process of speed control
    MOTOR_180_CONTROL_EVENT_CYCLE_BACKWARD = 4, ///< After cyclic process of speed control
} motor_180_control_event_t;

/** 180 control status */
typedef enum e_motor_180_control_status
{
    MOTOR_180_CONTROL_STATUS_INACTIVE = 0, ///< 180 control status inactive
    MOTOR_180_CONTROL_STATUS_ACTIVE   = 1, ///< 180 control status active
} motor_180_control_status_t;

/** Run mode */
typedef enum e_motor_180_control_run_mode
{
    MOTOR_180_CONTROL_RUN_MODE_INIT  = 0, ///< Run mode init (offset calibration)
    MOTOR_180_CONTROL_RUN_MODE_BOOT  = 1, ///< Run mode boot (draw-in + open-loop forced angle)
    MOTOR_180_CONTROL_RUN_MODE_DRIVE = 2, ///< Run mode drive (closed-loop 180-degree SPWM)
} motor_180_control_run_mode_t;

/** Rotation direction */
typedef enum e_motor_180_control_rotation_direction
{
    MOTOR_180_CONTROL_ROTATION_DIRECTION_CW  = 0, ///< Clockwise
    MOTOR_180_CONTROL_ROTATION_DIRECTION_CCW = 1, ///< Counter clockwise
    MOTOR_180_CONTROL_ROTATION_DIRECTION_MAX = 2, ///< Maximum value
} motor_180_control_rotation_direction_t;

/** Flag for waiting for motor stop */
typedef enum e_motor_180_control_wait_stop_flag
{
    MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR = 0, ///< Wait stop flag clear
    MOTOR_180_CONTROL_WAIT_STOP_FLAG_SET   = 1, ///< Wait stop flag set
} motor_180_control_wait_stop_flag_t;

/** Flag for timeout error status */
typedef enum e_motor_180_control_timeout_error_flag
{
    MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_CLEAR = 0, ///< Timeout error flag clear
    MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_SET   = 1, ///< Timeout error flag set
} motor_180_control_timeout_error_flag_t;

/** Flag for pattern error status */
typedef enum e_motor_180_control_pattern_error_flag
{
    MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR = 0, ///< Pattern error flag clear
    MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_SET   = 1, ///< Pattern error flag set
} motor_180_control_pattern_error_flag_t;

/** Speed reference status */
typedef enum e_motor_180_control_speed_ref
{
    MOTOR_180_CONTROL_SPEED_REF_ZERO_CONST = 0, ///< Speed reference zero const
    MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_1 = 1, ///< Speed reference openloop 1
    MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_2 = 2, ///< Speed reference openloop 2
    MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_3 = 3, ///< Speed reference openloop 3
    MOTOR_180_CONTROL_SPEED_REF_CHANGE     = 4, ///< Speed reference change
} motor_180_control_speed_ref_t;

/** Voltage reference status */
typedef enum e_motor_180_control_voltage_ref
{
    MOTOR_180_CONTROL_VOLTAGE_REF_ZERO_CONST = 0, ///< Voltage reference zero const
    MOTOR_180_CONTROL_VOLTAGE_REF_UP         = 1, ///< Voltage reference up
    MOTOR_180_CONTROL_VOLTAGE_REF_CONST      = 2, ///< Voltage reference const
    MOTOR_180_CONTROL_VOLTAGE_REF_OPENLOOP   = 3, ///< Voltage reference openloop
    MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT  = 4, ///< Voltage reference pi output
} motor_180_control_voltage_ref_t;

/** Control method */
typedef enum e_motor_180_control_method
{
    MOTOR_180_CONTROL_METHOD_HALL       = 0, ///< Hall-based 180 control
    MOTOR_180_CONTROL_METHOD_SENSORLESS = 1, ///< Sensorless/BEMF-based 180 control
} motor_180_control_method_t;

/** Callback function parameter data */
typedef struct st_motor_180_control_callback_args
{
    motor_180_control_event_t event;   ///< Event trigger
    void * p_context;                  ///< Placeholder for user data
} motor_180_control_callback_args_t;

/** Motor parameter for motor 180 control */
typedef struct st_motor_180_control_motor_parameter
{
    uint32_t u4_motor_pp;              ///< Pole pairs
    float    f4_motor_r;               ///< Resistance (ohm)
    float    f4_motor_ld;              ///< Inductance for d-axis (H)
    float    f4_motor_lq;              ///< Inductance for q-axis (H)
    float    f4_motor_m;               ///< Magnet flux (Wb)
    float    f4_motor_j;               ///< Rotor inertia (kgm^2)
} motor_180_control_motor_parameter_t;

/** Control block. Allocate an instance specific control block to pass into the API calls */
typedef void motor_180_control_ctrl_t;

/** Configuration parameters */
typedef struct st_motor_180_control_cfg
{
    uint32_t u4_timeout_cnt;                                         ///< Undetected time

    float f4_max_drive_v;                                            ///< Maximum output voltage (V). Used only in Hall mode.
    float f4_min_drive_v;                                            ///< Minimum output voltage (V). Used only in Hall mode.

    uint32_t u4_speed_pi_decimation;                                 ///< Speed PI control decimation counter.
    uint32_t u4_free_run_timer_freq;                                 ///< Speed calc free run timer frequency (MHz). Used only in Hall mode.

    float f4_speed_lpf_k;                                            ///< Speed LPF parameter. Used only in Hall mode.
    float f4_limit_speed_change;                                     ///< Speed ref change limit.
    float f4_pi_ctrl_kp;                                             ///< Speed PI proportional gain.
    float f4_pi_ctrl_ki;                                             ///< Speed PI integral gain.
    float f4_pi_ctrl_ilimit;                                         ///< Speed PI integral limit (V).

    motor_180_control_motor_parameter_t motor_param;                 ///< Motor parameter.

    void (* p_callback)(motor_180_control_callback_args_t * p_args); ///< Callback function.
    void       * p_context;                                          ///< Placeholder for user data.
    void const * p_extend;                                           ///< Extended configurations.
} motor_180_control_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs */
typedef struct st_motor_180_control_api
{
    /** Initialize the motor 180 control module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  p_cfg        Pointer to configuration structure
     */
    fsp_err_t (* open)(motor_180_control_ctrl_t * const p_ctrl, motor_180_control_cfg_t const * const p_cfg);

    /** Close the motor 180 control module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* close)(motor_180_control_ctrl_t * const p_ctrl);

    /** Run the motor 180 control module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* run)(motor_180_control_ctrl_t * const p_ctrl);

    /** Stop the motor 180 control module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* stop)(motor_180_control_ctrl_t * const p_ctrl);

    /** Reset variables of the motor 180 control module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* reset)(motor_180_control_ctrl_t * const p_ctrl);

    /** Set speed[rpm]
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  speed_rpm    Speed reference in rpm
     */
    fsp_err_t (* speedSet)(motor_180_control_ctrl_t * const p_ctrl, float const speed_rpm);

    /** Get speed
     *
     * @param[in,out] p_ctrl              Pointer to control structure
     * @param[out] p_speed_rpm         Pointer to get speed data[rpm]
     */
    fsp_err_t (* speedGet)(motor_180_control_ctrl_t * const p_ctrl, float * const p_speed_rpm);

    /** Get phase current, Vdc and Va_max data
     *
     * @param[in,out] p_ctrl           Pointer to control structure
     * @param[out] p_current_status Pointer to get data structure
     */
    fsp_err_t (* currentGet)(motor_180_control_ctrl_t * const          p_ctrl,
                             motor_180_driver_current_status_t * const p_current_status);

    /** Get wait stop flag
     *
     * @param[in,out] p_ctrl              Pointer to control structure
     * @param[out] p_flag              Pointer to wait stop flag
     */
    fsp_err_t (* waitStopFlagGet)(motor_180_control_ctrl_t * const           p_ctrl,
                                  motor_180_control_wait_stop_flag_t * const p_flag);

    /** Get timeout error flag
     *
     * @param[in,out] p_ctrl                   Pointer to control structure
     * @param[out] p_timeout_error_flag     Pointer to timeout error flag
     */
    fsp_err_t (* timeoutErrorFlagGet)(motor_180_control_ctrl_t * const               p_ctrl,
                                      motor_180_control_timeout_error_flag_t * const p_timeout_error_flag);

    /** Get pattern error flag
     *
     * @param[in,out] p_ctrl                       Pointer to control structure
     * @param[out] p_pattern_error_flag         Pointer to pattern error flag
     */
    fsp_err_t (* patternErrorFlagGet)(motor_180_control_ctrl_t * const               p_ctrl,
                                      motor_180_control_pattern_error_flag_t * const p_pattern_error_flag);

    /** Get voltage ref
     *
     * @param[in,out] p_ctrl                       Pointer to control structure
     * @param[out] p_voltage_ref                Pointer to flag voltage ref
     */
    fsp_err_t (* voltageRefGet)(motor_180_control_ctrl_t * const        p_ctrl,
                                motor_180_control_voltage_ref_t * const p_voltage_ref);

    /** Update configuration parameters for the calculation in the motor 180 control module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters
     */
    fsp_err_t (* parameterUpdate)(motor_180_control_ctrl_t * const p_ctrl, motor_180_control_cfg_t const * const p_cfg);
} motor_180_control_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface */
typedef struct st_motor_180_control_instance
{
    motor_180_control_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    motor_180_control_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    motor_180_control_api_t const * p_api;  ///< Pointer to the API structure for this instance
} motor_180_control_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_CONTROL_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* RM_MOTOR_180_CONTROL_API_H */
