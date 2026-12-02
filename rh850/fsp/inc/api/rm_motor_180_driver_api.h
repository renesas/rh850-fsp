/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup MOTOR_180_DRIVER_API Motor 180-Degree Driver Interface
 * @brief Interface for motor driver functions.
 *
 * @section MOTOR_180_DRIVER_API_Summary Summary
 * The MOTOR_180_DRIVER interface for setting the PWM modulation duty
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_MOTOR_180_DRIVER_API_H
#define RM_MOTOR_180_DRIVER_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can trigger a callback function */
typedef enum e_motor_180_driver_event
{
    MOTOR_180_DRIVER_EVENT_FORWARD     = 1, ///< Event before motor 180 driver process (before current control timing)
    MOTOR_180_DRIVER_EVENT_180_CONTROL = 2, ///< Event for sinusoidal voltage calculation (180-degree PWM update)
    MOTOR_180_DRIVER_EVENT_BACKWARD    = 3, ///< Event after motor 180 driver process (after PWM duty setting)
} motor_180_driver_event_t;

/** The flag represents that the offset measurement is finished */
typedef enum e_motor_180_driver_flag_offset_calc
{
    MOTOR_180_DRIVER_FLAG_OFFSET_CALC_CLEAR      = 0, ///< Offset calculation not finished
    MOTOR_180_DRIVER_FLAG_OFFSET_CALC_OFF_FINISH = 1, ///< Off voltage offset calculation finished
    MOTOR_180_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH = 2, ///< All offset calculation finished
} motor_180_driver_flag_offset_calc_t;

/** Phase voltage pattern */
typedef enum e_motor_180_driver_phase_pattern
{
    MOTOR_180_DRIVER_PHASE_PATTERN_ERROR = 0,    ///< Phase voltage pattern error

    /* 180-degree SPWM - all 6 output pins in peripheral complementary mode */
    MOTOR_180_DRIVER_PHASE_PATTERN_SINE_ALL = 1, ///< All phases active (180-degree SPWM, all pins peripheral)
} motor_180_driver_phase_pattern_t;

/** Callback function parameter data */
typedef struct st_motor_180_driver_callback_args
{
    motor_180_driver_event_t event;    ///< Event trigger
    void * p_context;                  ///< Placeholder for user data.
} motor_180_driver_callback_args_t;

/** Current data get structure */
typedef struct st_motor_180_driver_current_status
{
    float iu;                          ///< U phase current (A)
    float iv;                          ///< V phase current (A)
    float iw;                          ///< W phase current (A)
    float vu;                          ///< U phase voltage (V)
    float vv;                          ///< V phase voltage (V)
    float vw;                          ///< W phase voltage (V)
    float vdc;                         ///< Main line voltage (V)
} motor_180_driver_current_status_t;

/** Control block. Allocate an instance specific control block to pass into the API calls */
typedef void motor_180_driver_ctrl_t;

/** Configuration parameters */
typedef struct st_motor_180_driver_cfg
{
    void (* p_callback)(motor_180_driver_callback_args_t * p_args); ///< Callback function
    void       * p_context;                                         ///< Placeholder for user data.
    void const * p_extend;                                          ///< Placeholder for user extension.
} motor_180_driver_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs */
typedef struct st_motor_180_driver_api
{
    /** Initialize the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  p_cfg        Pointer to configuration structure
     */
    fsp_err_t (* open)(motor_180_driver_ctrl_t * const p_ctrl, motor_180_driver_cfg_t const * const p_cfg);

    /** Close the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* close)(motor_180_driver_ctrl_t * const p_ctrl);

    /** Run the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* run)(motor_180_driver_ctrl_t * const p_ctrl);

    /** Stop the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* stop)(motor_180_driver_ctrl_t * const p_ctrl);

    /** Reset variables of the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* reset)(motor_180_driver_ctrl_t * const p_ctrl);

    /** Set (Input) phase voltage data into the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  u_voltage    U phase voltage [V]
     * @param[in]  v_voltage    V phase voltage [V]
     * @param[in]  w_voltage    W phase voltage [V]
     */
    fsp_err_t (* phaseVoltageSet)(motor_180_driver_ctrl_t * const p_ctrl, float const u_voltage, float const v_voltage,
                                  float const w_voltage);

    /** Set phase voltage pattern the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  pattern      Voltage pattern
     */
    fsp_err_t (* phasePatternSet)(motor_180_driver_ctrl_t * const        p_ctrl,
                                  motor_180_driver_phase_pattern_t const pattern);

    /** Get phase current, Vdc and Va_max data from the motor 180 driver module
     *
     * @param[in,out] p_ctrl           Pointer to control structure
     * @param[out] p_current_status Pointer to get data structure
     */
    fsp_err_t (* currentGet)(motor_180_driver_ctrl_t * const           p_ctrl,
                             motor_180_driver_current_status_t * const p_current_status);

    /** current offset detection from the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     */
    fsp_err_t (* currentOffsetCalc)(motor_180_driver_ctrl_t * const p_ctrl);

    /** Get the flag of finish current offset detection from the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[out] p_flag_offset   Flag of finish current offset detection
     */
    fsp_err_t (* flagCurrentOffsetGet)(motor_180_driver_ctrl_t * const             p_ctrl,
                                       motor_180_driver_flag_offset_calc_t * const p_flag_offset);

    /** Update configuration parameters for the calculation in the motor 180 driver module
     *
     * @param[in,out] p_ctrl       Pointer to control structure
     * @param[in]  p_cfg        Pointer to a configuration structure that includes updated parameters
     */
    fsp_err_t (* parameterUpdate)(motor_180_driver_ctrl_t * const p_ctrl, motor_180_driver_cfg_t const * const p_cfg);
} motor_180_driver_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface */
typedef struct st_motor_180_driver_instance
{
    motor_180_driver_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    motor_180_driver_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    motor_180_driver_api_t const * p_api;  ///< Pointer to the API structure for this instance
} motor_180_driver_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_DRIVER_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* RM_MOTOR_180_DRIVER_API_H */
