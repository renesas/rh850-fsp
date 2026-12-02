/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup STEPPER_MOTOR_DRIVER_API Stepper Motor driver Interface
 * @brief Interface for Stepper motor driver functions.
 *
 * @section STEPPER_MOTOR_DRIVER_API_SUMMARY Summary
 * The Stepper Motor driver interface for setting the PWM modulation duty
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_DRIVER_API_H
#define RM_STEPPER_MOTOR_DRIVER_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_adc_api.h"
#include "r_three_phase_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can trigger a callback function */
typedef enum e_stepper_motor_driver_event
{
    STEPPER_MOTOR_DRIVER_EVENT_FORWARD = 1, ///< Event before Motor Driver Process (before Current Control timing)
    STEPPER_MOTOR_DRIVER_EVENT_CURRENT,     ///< Event Current Control timing
    STEPPER_MOTOR_DRIVER_EVENT_BACKWARD,    ///< Event after Motor Driver Process (after PWM duty setting)
} stepper_motor_driver_event_t;

/** Callback function parameter data */
typedef struct st_stepper_motor_driver_callback_args
{
    stepper_motor_driver_event_t event; ///< Callback event
    void * p_context;                   ///< User defined callback context
} stepper_motor_driver_callback_args_t;

/** Current Data Get Structure */
typedef struct st_stepper_motor_driver_current_get
{
    float ia;                          ///< Alpha axis current [A]
    float ib;                          ///< Beta axis current [A]
    float vdc;                         ///< Main Line Voltage [V]
    float va_max;                      ///< Maximum magnitude of voltage vector
} stepper_motor_driver_current_get_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 */
typedef void stepper_motor_driver_ctrl_t;

/** Configuration parameters. */
typedef struct st_stepper_motor_driver_cfg
{
    adc_instance_t const * p_adc_instance;                              ///< ADC Instance
    adc_channel_t          ia_ad_ch;                                    ///< A/D Channel for A Phase Current
    adc_channel_t          ib_ad_ch;                                    ///< A/D Channel for B Phase Current
    adc_channel_t          vdc_ad_ch;                                   ///< A/D Channel for Main Line Voltage
    adc_group_mask_t       adc_group;                                   ///< Used ADC scan group

    void (* p_callback)(stepper_motor_driver_callback_args_t * p_args); ///< User defined callback function
    void * p_context;                                                   ///< User defined callback context

    void const * p_extend;                                              ///< Pointer to extension configuration
} stepper_motor_driver_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_stepper_motor_driver_api
{
    /** Initialize the Stepper Motor Driver Module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(stepper_motor_driver_ctrl_t * const p_ctrl, stepper_motor_driver_cfg_t const * const p_cfg);

    /** Close the Stepper Motor Driver Module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(stepper_motor_driver_ctrl_t * const p_ctrl);

    /** Reset variables of the Stepper Motor Driver Module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(stepper_motor_driver_ctrl_t * const p_ctrl);

    /** Set (Input) Phase Voltage data into the Stepper Motor Driver Module
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  a_voltage        Alpha axis voltage [V]
     * @param[in]  b_voltage        Beta axis voltage [V]
     */
    fsp_err_t (* phaseVoltageSet)(stepper_motor_driver_ctrl_t * const p_ctrl, float const a_voltage,
                                  float const b_voltage);

    /** Get Phase current, Vdc and Va_max data from the Stepper Motor Driver Module
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[out] p_current_get    Pointer to get data structure.
     */
    fsp_err_t (* currentGet)(stepper_motor_driver_ctrl_t * const        p_ctrl,
                             stepper_motor_driver_current_get_t * const p_current_get);

    /** Get the flag of finish current offset detection from the Stepper Motor Driver Module
     *
     * @param[in]  p_ctrl          Pointer to control structure.
     * @param[out] p_flag_offset   Flag of finish current offset detection
     */
    fsp_err_t (* flagCurrentOffsetGet)(stepper_motor_driver_ctrl_t * const p_ctrl, uint8_t * const p_flag_offset);

    /** Restart current offset detection
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* currentOffsetRestart)(stepper_motor_driver_ctrl_t * const p_ctrl);

    /** Update Configuration Parameters for the calculation in the Stepper Motor Driver Module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters.
     */
    fsp_err_t (* parameterUpdate)(stepper_motor_driver_ctrl_t * const      p_ctrl,
                                  stepper_motor_driver_cfg_t const * const p_cfg);

    /** Set speed value.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  speed_rpm    Speed value (RPM).
     */
    fsp_err_t (* speedSet)(stepper_motor_driver_ctrl_t * const p_ctrl, float const speed_rpm);

    /** Set steps move.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  step_num     Number of steps.
     */
    fsp_err_t (* stepSet)(stepper_motor_driver_ctrl_t * const p_ctrl, uint32_t step_num);
} stepper_motor_driver_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_stepper_motor_driver_instance
{
    stepper_motor_driver_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    stepper_motor_driver_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    stepper_motor_driver_api_t const * p_api;  ///< Pointer to the API structure for this instance
} stepper_motor_driver_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_DRIVER_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_DRIVER_API_H */
