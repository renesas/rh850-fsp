/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup STEPPER_MOTOR_API Stepper Motor Interface
 * @brief Interface for Stepper Motor functions.
 *
 * @section STEPPER_MOTOR_API_SUMMARY Summary
 * The Stepper Motor interface provides Stepper Motor functionality.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_API_H
#define RM_STEPPER_MOTOR_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "rm_stepper_motor_speed_api.h"
#include "rm_stepper_motor_current_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Stepper Motor run mode */
typedef enum e_stepper_motor_run_mode
{
    STEPPER_MOTOR_MODE_INIT          = 0U, ///< Initial state
    STEPPER_MOTOR_MODE_OFFSET_ADJUST = 1U, ///< Offset calibration state
    STEPPER_MOTOR_MODE_DRIVE         = 2U  ///< Close loop control state
} stepper_motor_run_mode_t;

/** Stepper Motor offset adjustment mode */
typedef enum e_stepper_motor_ofaj_mode
{
    STEPPER_MOTOR_OFAJ_CRNT_OFFSET = 0U, ///< Current offset calibration mode
    STEPPER_MOTOR_OFAJ_POS_OFFSET  = 1U, ///< Angle offset calibration mode
    STEPPER_MOTOR_OFAJ_FIN         = 2U  ///< Calibration is done
} stepper_motor_ofaj_mode_t;

/** Stepper Motor angle offset adjustment state */
typedef enum e_stepper_motor_angle_adj_state
{
    STEPPER_MOTOR_ANGLE_ADJ_90DEG = 0U, ///< Angle offset calibration in 90 degree state
    STEPPER_MOTOR_ANGLE_ADJ_0DEG  = 1U, ///< Angle offset calibration in 0 degree state
    STEPPER_MOTOR_ANGLE_ADJ_FIN   = 2U  ///< Angle offset calibration is done
} stepper_motor_angle_adj_state_t;

/** Error information */
typedef enum e_stepper_motor_error
{
    STEPPER_MOTOR_ERROR_NONE            = 0x0000U, ///< None of Error
    STEPPER_MOTOR_ERROR_OVER_CURRENT_HW = 0x0001U, ///< hardware over current Error
    STEPPER_MOTOR_ERROR_OVER_VOLTAGE    = 0x0002U, ///< Over voltage Error
    STEPPER_MOTOR_ERROR_OVER_SPEED      = 0x0004U, ///< Over speed Error
    STEPPER_MOTOR_ERROR_LOW_VOLTAGE     = 0x0080U, ///< Low voltage Error
    STEPPER_MOTOR_ERROR_OVER_CURRENT_SW = 0x0100U, ///< Software over current Error
    STEPPER_MOTOR_ERROR_UNKNOWN         = 0xFFFFU, ///< Unknown Error
} stepper_motor_error_t;

/** Events that can trigger a callback function */
typedef enum e_stepper_motor_callback_event
{
    STEPPER_MOTOR_CALLBACK_EVENT_SPEED_FORWARD = 1, ///< Event forward speed control
    STEPPER_MOTOR_CALLBACK_EVENT_SPEED_BACKWARD,    ///< Event backward speed control
    STEPPER_MOTOR_CALLBACK_EVENT_CURRENT_FORWARD,   ///< Event forward current control
    STEPPER_MOTOR_CALLBACK_EVENT_CURRENT_BACKWARD,  ///< Event backward current control
    STEPPER_MOTOR_CALLBACK_EVENT_CYCLE_FORWARD,     ///< Before cyclic process of speed control
    STEPPER_MOTOR_CALLBACK_EVENT_CYCLE_BACKWARD,    ///< After cyclic process of speed control
} stepper_motor_callback_event_t;

/** Flag for waiting for motor stop */
typedef enum e_stepper_motor_wait_stop_flag
{
    STEPPER_MOTOR_WAIT_STOP_FLAG_CLEAR = 0, ///< Wait stop flag clear
    STEPPER_MOTOR_WAIT_STOP_FLAG_SET   = 1, ///< Wait stop flag set
} stepper_motor_wait_stop_flag_t;

/** Function select */
typedef enum e_stepper_motor_function_select
{
    STEPPER_MOTOR_FUNCTION_SELECT_NONE = 0, ///< No function selected
} stepper_motor_function_select_t;

/** callback function parameter data */
typedef struct st_stepper_motor_callback_args
{
    void * p_context;                     ///< Placeholder for user data.
    stepper_motor_callback_event_t event; ///< Stepper callback event.
} stepper_motor_callback_args_t;

/** Stepper Motor Control block.  Allocate an instance specific control block to pass into the API calls.
 */
typedef void stepper_motor_ctrl_t;

/** Configuration parameters. */
typedef struct st_stepper_motor_cfg
{
    stepper_motor_speed_instance_t const   * p_stepper_motor_speed_instance;   ///< Speed Instance
    stepper_motor_current_instance_t const * p_stepper_motor_current_instance; ///< Current Instance
    void (* p_callback)(stepper_motor_callback_args_t * p_args);               ///< User defined callback context
    void       * p_context;                                                    ///< User defined callback context
    void const * p_extend;                                                     ///< Pointer to extension configuration
} stepper_motor_cfg_t;

/** Functions implemented at the HAL layer will follow this API. */
typedef struct st_stepper_motor_api
{
    /** Open driver.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(stepper_motor_ctrl_t * const p_ctrl, stepper_motor_cfg_t const * const p_cfg);

    /** Close driver.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(stepper_motor_ctrl_t * const p_ctrl);

    /** Run the motor. (Start the motor rotation.)
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* run)(stepper_motor_ctrl_t * const p_ctrl);

    /** Stop the motor. (Stop the motor rotation.)
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* stop)(stepper_motor_ctrl_t * const p_ctrl);

    /** Reset the motor control. (Recover from the error status.)
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(stepper_motor_ctrl_t * const p_ctrl);

    /** Set Error Information.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  error        Happened error code
     */
    fsp_err_t (* errorSet)(stepper_motor_ctrl_t * const p_ctrl, stepper_motor_error_t const error);

    /** Set rotation speed.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  speed_rpm    Required rotation speed [rpm]
     */
    fsp_err_t (* speedSet)(stepper_motor_ctrl_t * const p_ctrl, float const speed_rpm);

    /** Set reference position.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_position   Pointer to set required data
     */
    fsp_err_t (* positionSet)(stepper_motor_ctrl_t * const                      p_ctrl,
                              stepper_motor_speed_position_data_t const * const p_position);

    /** Get the motor control status.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_status     Pointer to get the motor control status
     */
    fsp_err_t (* statusGet)(stepper_motor_ctrl_t * const p_ctrl, uint8_t * const p_status);

    /** Get the rotor angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_angle_rad  Pointer to get the rotor angle [rad]
     */
    fsp_err_t (* angleGet)(stepper_motor_ctrl_t * const p_ctrl, float * const p_angle_rad);

    /** Get the rotation speed.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_speed_rpm  Pointer to get the rotation speed [rpm]
     */
    fsp_err_t (* speedGet)(stepper_motor_ctrl_t * const p_ctrl, float * const p_speed_rpm);

    /** Get wait stop flag.
     *
     * @param[in]  p_ctrl              Pointer to control structure.
     * @param[out] p_flag              Pointer to wait stop flag
     */
    fsp_err_t (* waitStopFlagGet)(stepper_motor_ctrl_t * const p_ctrl, stepper_motor_wait_stop_flag_t * const p_flag);

    /** Check the error occurrence
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_error      Pointer to get occurred error
     */
    fsp_err_t (* errorCheck)(stepper_motor_ctrl_t * const p_ctrl, uint16_t * const p_error);

    /** FunctionSelect.
     *
     * @param[in]  p_ctrl              Pointer to control structure.
     * @param[in]  function            Selected function
     */
    fsp_err_t (* functionSelect)(stepper_motor_ctrl_t * const p_ctrl, stepper_motor_function_select_t const function);
} stepper_motor_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_stepper_motor_instance
{
    stepper_motor_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    stepper_motor_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    stepper_motor_api_t const * p_api;  ///< Pointer to the API structure for this instance
} stepper_motor_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_API_H */
