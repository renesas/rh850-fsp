/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup STEPPER_MOTOR_CURRENT_API Stepper Motor current Interface
 * @brief Interface for Stepper motor current functions.
 *
 * @section STEPPER_MOTOR_CURRENT_API_SUMMARY Summary
 * The Stepper Motor current interface for getting the PWM modulation duty from electric current and speed
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_CURRENT_API_H
#define RM_STEPPER_MOTOR_CURRENT_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "rm_stepper_motor_current_cfg.h"
#include "rm_stepper_motor_driver_api.h"
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
 #include "rm_stepper_motor_angle_api.h"
#endif

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Stepper Motor run mode */
typedef enum e_stepper_motor_current_run_mode
{
    STEPPER_MOTOR_CURRENT_MODE_INIT          = 0U, ///< Initial state
    STEPPER_MOTOR_CURRENT_MODE_OFFSET_ADJUST = 1U, ///< Offset calibration state
    STEPPER_MOTOR_CURRENT_MODE_DRIVE         = 2U  ///< Close loop control state
} stepper_motor_current_run_mode_t;

/** Stepper Motor offset adjustment mode */
typedef enum e_stepper_motor_current_ofaj_mode
{
    STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET = 0U, ///< Current offset calibration mode
    STEPPER_MOTOR_CURRENT_OFAJ_POS_OFFSET  = 1U, ///< Angle offset calibration mode
    STEPPER_MOTOR_CURRENT_OFAJ_FIN         = 2U  ///< Calibration is done
} stepper_motor_current_ofaj_mode_t;

/** Stepper Motor angle offset adjustment state */
typedef enum e_stepper_motor_current_angle_adj_state
{
    STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG = 0U, ///< Angle offset calibration in 90 degree state
    STEPPER_MOTOR_CURRENT_ANGLE_ADJ_0DEG  = 1U, ///< Angle offset calibration in 0 degree state
    STEPPER_MOTOR_CURRENT_ANGLE_ADJ_FIN   = 2U  ///< Angle offset calibration is done
} stepper_motor_current_angle_adj_state_t;

/** Events that can trigger a callback function */
typedef enum e_stepper_motor_current_event
{
    STEPPER_MOTOR_CURRENT_EVENT_FORWARD = 1, ///< Event forward current control
    STEPPER_MOTOR_CURRENT_EVENT_DATA_SET,    ///< Event set speed control output data
    STEPPER_MOTOR_CURRENT_EVENT_BACKWARD,    ///< Event backward current control
} stepper_motor_current_event_t;

/** callback function parameter data */
typedef struct st_stepper_motor_current_callback_args
{
    void * p_context;                    ///< User defined callback context
    stepper_motor_current_event_t event; ///< Callback event
} stepper_motor_current_callback_args_t;

/* Output parameters */
typedef struct st_stepper_motor_current_output
{
    float f_vamax;                                              ///< Maximum voltage vector limit [V]
    float f_speed_rad;                                          ///< Actual Speed value [rad/s]
    float f_speed_rpm;                                          ///< Actual Speed value [rpm]
    float f_rotor_elec_angle;                                   ///< Motor wrapped angle [rad] (Electrical)
    float f_rotor_mech_angle;                                   ///< Motor wrapped angle [rad] (Mechanical)
    float f_position_rad;                                       ///< Motor absolute position [rad] (Mechanical)

    uint8_t u1_flag_get_iref;                                   ///< Flag to set d/q-axis current reference

    stepper_motor_current_angle_adj_state_t u1_angle_adj_state; ///< Angle adjustment status
    stepper_motor_current_ofaj_mode_t       u1_offset_adj_mode; ///< Angle adjustment mode
} stepper_motor_current_output_t;

/* Input parameters */
typedef struct st_stepper_motor_current_input
{
    stepper_motor_current_run_mode_t        u1_run_mode;        ///< Flag to control current state
    stepper_motor_current_angle_adj_state_t u1_angle_adj_state; ///< Angle offset adjustment mode
    stepper_motor_current_ofaj_mode_t       u1_offset_adj_mode; ///< Offset adjustment mode

    float f_id_ref;                                             ///< D-axis current reference [A] for calculation
    float f_iq_ref;                                             ///< Q-axis current reference [A] for calculation

    uint8_t u1_adj_count_full_flag;                             ///< Offset adjust counter full flag
} stepper_motor_current_input_t;

/** Two-phase input current */
typedef struct st_stepper_motor_current_input_current
{
    float ia;                          ///< Alpha axis current[A]
    float ib;                          ///< Beta axis current[A]
} stepper_motor_current_input_current_t;

/** Input voltage */
typedef struct st_stepper_motor_current_input_voltage
{
    float vdc;                         ///< Main line voltage[V]
    float va_max;                      ///< Maximum magnitude of voltage vector[V]
} stepper_motor_current_input_voltage_t;

/** Struct to get motor current */
typedef struct st_stepper_motor_current_get_voltage
{
    float va_reference;                ///< alpha axis voltage reference[V]
    float vb_reference;                ///< beta axis voltage reference[V]
    float vd_reference;                ///< d-axis voltage reference
    float vq_reference;                ///< q-axis voltage reference
} stepper_motor_current_get_voltage_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 */
typedef void stepper_motor_current_ctrl_t;

/** Configuration parameters. */
typedef struct st_stepper_motor_current_cfg
{
    stepper_motor_driver_instance_t const * p_stepper_motor_driver_instance; ///< Motor Driver Instance
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    stepper_motor_angle_instance_t const * p_stepper_motor_angle_instance;   ///< Motor Angle Instance
#endif

    void (* p_callback)(stepper_motor_current_callback_args_t * p_args);     ///< User defined callback function
    void * p_context;                                                        ///< User defined callback context

    void const * p_extend;                                                   ///< Pointer to extension configuration
} stepper_motor_current_cfg_t;

/** Functions implemented at the Motor Current Module will follow these APIs. */
typedef struct st_stepper_motor_current_api
{
    /** Initialize the Stepper motor current module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(stepper_motor_current_ctrl_t * const p_ctrl, stepper_motor_current_cfg_t const * const p_cfg);

    /** Close (Finish) the Stepper motor current module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(stepper_motor_current_ctrl_t * const p_ctrl);

    /** Reset variables for the Stepper motor current module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(stepper_motor_current_ctrl_t * const p_ctrl);

    /** Activate the Stepper motor current control.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* run)(stepper_motor_current_ctrl_t * const p_ctrl);

    /** Set (Input) parameters into the Stepper motor current module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_st_input   Pointer to input data structure(speed control output data)
     */
    fsp_err_t (* parameterSet)(stepper_motor_current_ctrl_t * const        p_ctrl,
                               stepper_motor_current_input_t const * const p_st_input);

    /** Set (Input) Current reference into the Stepper motor current module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  id_reference D-axis current reference [A]
     * @param[in]  iq_reference Q-axis current reference [A]
     */
    fsp_err_t (* currentReferenceSet)(stepper_motor_current_ctrl_t * const p_ctrl, float const id_reference,
                                      float const iq_reference);

    /** Set (Input) Speed & Phase data into the Stepper motor current module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  speed_rad    Rotational speed [rad/s]
     * @param[in]  phase_rad    Rotor phase [rad]
     */
    fsp_err_t (* speedPhaseSet)(stepper_motor_current_ctrl_t * const p_ctrl, float const speed_rad,
                                float const phase_rad);

    /** Set (Input) Current data into the Stepper motor current module.
     *
     * @param[in]  p_ctrl        Pointer to control structure.
     * @param[in]  p_st_current  Pointer to input current structure
     * @param[in]  p_st_voltage  Pointer to input voltage structure
     */
    fsp_err_t (* currentSet)(stepper_motor_current_ctrl_t * const                p_ctrl,
                             stepper_motor_current_input_current_t const * const p_st_current,
                             stepper_motor_current_input_voltage_t const * const p_st_voltage);

    /** Get (output) parameters from the Stepper motor current module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_st_output  Pointer to output data structure(speed control input data)
     */
    fsp_err_t (* parameterGet)(stepper_motor_current_ctrl_t * const   p_ctrl,
                               stepper_motor_current_output_t * const p_st_output);

    /** Get d/q-axis current
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_id         Pointer to get d-axis current [A]
     * @param[out] p_iq         Pointer to get q-axis current [A]
     */
    fsp_err_t (* currentGet)(stepper_motor_current_ctrl_t * const p_ctrl, float * const p_id, float * const p_iq);

    /** Get phase output voltage
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_voltage    Pointer to get voltages
     */
    fsp_err_t (* phaseVoltageGet)(stepper_motor_current_ctrl_t * const        p_ctrl,
                                  stepper_motor_current_get_voltage_t * const p_voltage);

    /** Update parameters for the calculation in the Stepper motor current control.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters.
     */
    fsp_err_t (* parameterUpdate)(stepper_motor_current_ctrl_t * const      p_ctrl,
                                  stepper_motor_current_cfg_t const * const p_cfg);

    /** Set speed value.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  speed_rpm    Speed value (RPM).
     */
    fsp_err_t (* speedSet)(stepper_motor_current_ctrl_t * const p_ctrl, float const speed_rpm);

    /** Set steps move.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  step_num     Number of steps.
     */
    fsp_err_t (* stepSet)(stepper_motor_current_ctrl_t * const p_ctrl, uint32_t step_num);

    /** Set phase voltage output.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  a_voltage    A phase voltage value.
     * @param[in]  b_voltage    B phase voltage value.
     */
    fsp_err_t (* phaseVoltageSet)(stepper_motor_current_ctrl_t * const p_ctrl, float a_voltage, float b_voltage);
} stepper_motor_current_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_stepper_motor_current_instance
{
    stepper_motor_current_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    stepper_motor_current_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    stepper_motor_current_api_t const * p_api;  ///< Pointer to the API structure for this instance
} stepper_motor_current_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_CURRENT_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_CURRENT_API_H */
