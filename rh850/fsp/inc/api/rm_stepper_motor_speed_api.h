/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup STEPPER_MOTOR_SPEED_API Stepper Motor speed Interface
 * @brief Interface for Stepper motor speed functions.
 *
 * @section STEPPER_MOTOR_SPEED_API_Summary Summary
 * The Stepper Motor speed interface for getting the current references from electric current and rotational speed
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_SPEED_API_H
#define RM_STEPPER_MOTOR_SPEED_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_timer_api.h"
#include "rm_stepper_motor_position_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Stepper Motor run mode */
typedef enum e_stepper_motor_speed_run_mode
{
    STEPPER_MOTOR_SPEED_MODE_INIT          = 0U, ///< Initial state
    STEPPER_MOTOR_SPEED_MODE_OFFSET_ADJUST = 1U, ///< Offset calibration state
    STEPPER_MOTOR_SPEED_MODE_DRIVE         = 2U  ///< Close loop control state
} stepper_motor_speed_run_mode_t;

/** Stepper Motor offset adjustment mode */
typedef enum e_stepper_motor_speed_ofaj_mode
{
    STEPPER_MOTOR_SPEED_OFAJ_CRNT_OFFSET = 0U, ///< Current offset calibration mode
    STEPPER_MOTOR_SPEED_OFAJ_POS_OFFSET  = 1U, ///< Angle offset calibration mode
    STEPPER_MOTOR_SPEED_OFAJ_FIN         = 2U  ///< Calibration is done
} stepper_motor_speed_ofaj_mode_t;

/** Stepper Motor angle offset adjustment state */
typedef enum e_stepper_motor_speed_angle_adj_state
{
    STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG = 0U, ///< Angle offset calibration in 90 degree state
    STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG  = 1U, ///< Angle offset calibration in 0 degree state
    STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN   = 2U  ///< Angle offset calibration is done
} stepper_motor_speed_angle_adj_state_t;

/** Events that can trigger a callback function */
typedef enum e_stepper_motor_speed_event
{
    STEPPER_MOTOR_SPEED_EVENT_FORWARD = 1, ///< Event forward speed control
    STEPPER_MOTOR_SPEED_EVENT_BACKWARD,    ///< Event backward speed control
} stepper_motor_speed_event_t;

/** Callback function parameter data */
typedef struct st_stepper_motor_speed_callback_args
{
    void * p_context;                  ///< User defined callback context
    stepper_motor_speed_event_t event; ///< Callback event
} stepper_motor_speed_callback_args_t;

/* Structure of input parameters */
typedef struct st_stepper_motor_speed_input
{
    float f_vamax;                                            ///< Maximum magnitude of voltage vector
    float f_speed_rad;                                        ///< Speed value [radian/s]
    float f_rotor_elec_angle;                                 ///< Motor wrapped angle [rad] (Electrical)
    float f_rotor_mech_angle;                                 ///< Motor wrapped angle [rad] (Mechanical)
    float f_position_rad;                                     ///< Absolute Rotor position [radian]

    uint8_t u1_flag_get_iref;                                 ///< Flag to set d/q-axis current reference

    stepper_motor_speed_run_mode_t        u1_run_mode;        ///< Flag to control speed state
    stepper_motor_speed_angle_adj_state_t u1_angle_adj_state; ///< Angle offset adjustment state
    stepper_motor_speed_ofaj_mode_t       u1_offset_adj_mode; ///< Offset adjustment mode
} stepper_motor_speed_input_t;

/* Structure of output parameters */
typedef struct st_stepper_motor_speed_output
{
    float f_id_ref;                                           ///< D-axis current reference [A] for calculation
    float f_iq_ref;                                           ///< Q-axis current reference [A] for calculation
    float f_ref_speed_rad_ctrl;                               ///< Command speed value for speed PI control[radian/s]

    uint8_t u1_adj_count_full_flag;                           ///< Offset adjust counter full flag

    stepper_motor_speed_angle_adj_state_t u1_angle_adj_state; ///< Angle adjustment state
    float f4_angle_offset_mech_rad;                           ///< Mechanical Angle Offset value [radian]
} stepper_motor_speed_output_t;

/* Interface to Position Control */
typedef enum e_stepper_motor_speed_loop_mode
{
    STEPPER_MOTOR_SPEED_LOOP_MODE_SPEED    = 0, ///< Speed control mode
    STEPPER_MOTOR_SPEED_LOOP_MODE_POSITION = 1  ///< Position control mode
} stepper_motor_speed_loop_mode_t;

typedef enum e_stepper_motor_speed_step
{
    STEPPER_MOTOR_SPEED_STEP_DISABLE = 0, ///< Position control works without step mode
    STEPPER_MOTOR_SPEED_STEP_ENABLE       ///< Position control works with step mode
} stepper_motor_speed_step_t;

/** Motor speed and position structure */
typedef struct st_stepper_motor_speed_position_data
{
    stepper_motor_speed_step_t      e_step_mode; ///< Select step mode
    stepper_motor_speed_loop_mode_t e_loop_mode; ///< Select control mode
    int16_t position_reference_degree;           ///< Position reference [degree]
} stepper_motor_speed_position_data_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 */
typedef void stepper_motor_speed_ctrl_t;

/** Configuration parameters. */
typedef struct st_stepper_motor_speed_cfg
{
    stepper_motor_speed_input_t  * st_input;                           ///< Pointer to input data structure for automatic set
    stepper_motor_speed_output_t * st_output;                          ///< Pointer to output data structure for automatic receive

    timer_instance_t const * p_timer_instance;                         ///< Pointer to cyclic timer
    stepper_motor_position_instance_t const * p_position_instance;     ///< Pointer to Position module instance

    void (* p_callback)(stepper_motor_speed_callback_args_t * p_args); ///< User defined callback function
    void * p_context;                                                  ///< Pointer to extension configuration

    void const * p_extend;                                             ///< Pointer to extension configuration
} stepper_motor_speed_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_stepper_motor_speed_api
{
    /** Initialize the Stepper motor speed module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(stepper_motor_speed_ctrl_t * const p_ctrl, stepper_motor_speed_cfg_t const * const p_cfg);

    /** Close (Finish) the Stepper motor speed module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(stepper_motor_speed_ctrl_t * const p_ctrl);

    /** Reset(Stop) the Stepper motor speed module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(stepper_motor_speed_ctrl_t * const p_ctrl);

    /** Activate the Stepper motor speed control.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* run)(stepper_motor_speed_ctrl_t * const p_ctrl);

    /** Set (Input) speed reference into the Stepper motor speed module.
     *
     * @param[in]  p_ctrl               Pointer to control structure.
     * @param[in]  speed_reference_rpm  Speed reference [rpm]
     */
    fsp_err_t (* speedReferenceSet)(stepper_motor_speed_ctrl_t * const p_ctrl, float const speed_reference_rpm);

    /** Set (Input) position reference and control mode
     *
     * @param[in]  p_ctrl             Pointer to control structure.
     * @param[in]  p_position_data    Pointer to structure position data
     */
    fsp_err_t (* positionReferenceSet)(stepper_motor_speed_ctrl_t * const                p_ctrl,
                                       stepper_motor_speed_position_data_t const * const p_position_data);

    /** Set (Input) speed parameters into the motor speed module.
     *
     * @param[in]  p_ctrl         Pointer to control structure.
     * @param[in]  p_st_input     Pointer to structure to input parameters.
     */
    fsp_err_t (* parameterSet)(stepper_motor_speed_ctrl_t * const        p_ctrl,
                               stepper_motor_speed_input_t const * const p_st_input);

    /** Calculate current reference
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* speedControl)(stepper_motor_speed_ctrl_t * const p_ctrl);

    /** Get speed control output parameters
     *
     * @param[in]  p_ctrl         Pointer to control structure.
     * @param[out] p_st_output    Pointer to get speed control parameters
     */
    fsp_err_t (* parameterGet)(stepper_motor_speed_ctrl_t * const   p_ctrl,
                               stepper_motor_speed_output_t * const p_st_output);

    /** Update Parameters for the calculation in the Stepper motor speed module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters.
     */
    fsp_err_t (* parameterUpdate)(stepper_motor_speed_ctrl_t * const      p_ctrl,
                                  stepper_motor_speed_cfg_t const * const p_cfg);
} stepper_motor_speed_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_stepper_motor_speed_instance
{
    stepper_motor_speed_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    stepper_motor_speed_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    stepper_motor_speed_api_t const * p_api;  ///< Pointer to the API structure for this instance
} stepper_motor_speed_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_SPEED_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_SPEED_API_H */
