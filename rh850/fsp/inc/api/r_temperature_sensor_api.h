/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_TEMPERATURE_SENSOR_API_H
#define R_TEMPERATURE_SENSOR_API_H

/*******************************************************************************************************************//**
 * @defgroup TEMPERATURE_SENSOR_API Temperature Sensor Interface
 * @ingroup RENESAS_MONITORING_INTERFACES
 *
 * @brief Interface for temperature sensor measurement.
 *
 * @section TEMPERATURE_SENSOR_API_SUMMARY Summary
 * The Temperature Sensor interface provides an APIs for internal temperature measurement
 * and monitoring using the on-chip temperature sensor.
 *
 * The Temperature Sensor interface supports the following features:
 * - Temperature measurement value and status retrieval
 * - Single measurement mode and continuous measurement mode
 * - Self-diagnosis support
 * - Threshold detection and monitoring
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Temperature sensor measurement mode.  */
typedef enum e_temperature_sensor_mode
{
    TEMPERATURE_SENSOR_MODE_SINGLE = 0, ///< Geneate measurement mode single.
    TEMPERATURE_SENSOR_MODE_CONTINUOUS, ///< Geneate measurement mode continuous.
} temperature_sensor_mode_t;

/** Events that can trigger a callback function */
typedef enum e_temperature_sensor_event
{
    TEMPERATURE_SENSOR_EVENT_MEASUREMENT_END = 0, ///< Temperature measurement has completed.
    TEMPERATURE_SENSOR_EVENT_RISE_OR_DROP,        ///< Temperature crossed a threshold (rise or drop interrupt).
    TEMPERATURE_SENSOR_EVENT_SENSOR_ERROR,        ///< Temperature sensor error detected (diagnosis or abnormal condition).
} temperature_sensor_event_t;

/** AD Converter Input Control for Self-Diagnosis. */
typedef enum e_temperature_sensor_adc_input_mode
{
    TEMPERATURE_SENSOR_ADC_INPUT_MODE_NORMAL = 0, ///< ADC input mode no pull-up/pull-down (normal operation).
    TEMPERATURE_SENSOR_ADC_INPUT_MODE_PULLDOWN,   ///< ADC input mode pull-down.
    TEMPERATURE_SENSOR_ADC_INPUT_MODE_PULLUP,     ///< ADC input mode pull-up.
} temperature_sensor_adc_input_mode_t;

/** Temperature sensor operating state. */
typedef enum e_temperature_sensor_state
{
    TEMPERATURE_SENSOR_STATE_IDLE = 0, ///< Temperature measurement is stopped.
    TEMPERATURE_SENSOR_STATE_OPERATE,  ///< Temperature measurement is in progress.
} temperature_sensor_state_t;

/** Temperature sensor level determined by threshold comparison. */
typedef enum e_temperature_sensor_level
{
    TEMPERATURE_SENSOR_LEVEL_NORMAL = 0, ///< Temperature is within the Normal range.
    TEMPERATURE_SENSOR_LEVEL_HIGH_B,     ///< Temperature is in High B range.
    TEMPERATURE_SENSOR_LEVEL_HIGH_A,     ///< Temperature is in High A range.
    TEMPERATURE_SENSOR_LEVEL_LOW_A,      ///< Temperature is in Low A range.
} temperature_sensor_level_t;

/** Temperature sensor status. */
typedef struct st_temperature_sensor_status
{
    temperature_sensor_state_t state;  ///< Current temperature sensor state
    temperature_sensor_level_t level;  ///< Current temperature sensor level
} temperature_sensor_status_t;

/** Callback function parameter data */
typedef struct st_temperature_sensor_callback_args
{
    /** Placeholder for user data.  Set in @ref temperature_sensor_api_t::open function in @ref temperature_sensor_cfg_t. */
    void * p_context;
    temperature_sensor_event_t event;  ///< The event can be used to identify what caused the callback.
} temperature_sensor_callback_args_t;

/** Temperature sensor result type */
typedef float temperature_sensor_result_t;

/** Temperature sensor control block. Allocate an instance specific control block to pass into the Temperature Sensor API calls.
 */
typedef void temperature_sensor_ctrl_t;

/** User configuration structure, used in open function */
typedef struct st_temperature_sensor_cfg
{
    temperature_sensor_mode_t temperature_sensor_mode; ///< Temperature measurement mode.
    void const              * p_extend;                ///< Extension parameter for hardware specific settings.

    /** Callback provided when an OTS ISR occurs.  Set to NULL for no CPU interrupt. */
    void (* p_callback)(temperature_sensor_callback_args_t * p_args);

    /** Placeholder for user data.  Passed to the user callback in @ref temperature_sensor_callback_args_t. */
    void * p_context;
} temperature_sensor_cfg_t;

/** Temperature sensor driver structure. General temperature sensor functions implemented at the HAL layer will follow this API. */
typedef struct st_temperature_sensor_api
{
    /** Open the temperature sensor driver module.
     *
     * @param[in] p_ctrl               Pointer to temperature sensor device handle.
     * @param[in] p_cfg                Pointer to a configuration structure.
     **/
    fsp_err_t (* open)(temperature_sensor_ctrl_t * const p_ctrl, temperature_sensor_cfg_t const * const p_cfg);

    /** Close the temperature sensor module driver
     *
     * @param[in] p_ctrl               Pointer to temperature sensor device handle
     * @retval FSP_SUCCESS             Configuration was successful.
     **/
    fsp_err_t (* close)(temperature_sensor_ctrl_t * const p_ctrl);

    /** Start the temperature measurement.
     *
     * @param[in]  p_ctrl              Pointer to temperature sensor device handle.
     **/
    fsp_err_t (* measurementStart)(temperature_sensor_ctrl_t * const p_ctrl);

    /** Stop the temperature measurement.
     *
     * @param[in]  p_ctrl              Pointer to temperature sensor device handle.
     **/
    fsp_err_t (* measurementStop)(temperature_sensor_ctrl_t * const p_ctrl);

    /** Return the current temperature measurement value.
     *
     * @param[in]  p_ctrl              Pointer to temperature sensor device handle.
     * @param[out] p_result        The temperature measurement value from the last temperature sensor measurement.
     **/
    fsp_err_t (* measurementGet)(temperature_sensor_ctrl_t * const p_ctrl,
                                 temperature_sensor_result_t     * p_result_celsius);

    /** Gets the current temperature sensor status.
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     * @param[out] p_status Pointer to store current status in
     */
    fsp_err_t (* statusGet)(temperature_sensor_ctrl_t * const p_ctrl, temperature_sensor_status_t * p_status);

    /** Performs temperature sensor self diagnosis checks.
     *
     * @param[in]   p_ctrl             Pointer to control handle structure
     * @param[in]   adc_input_mode     Select adc input mode
     */
    fsp_err_t (* selfDiagnosis)(temperature_sensor_ctrl_t * const   p_ctrl,
                                temperature_sensor_adc_input_mode_t adc_input_mode);

    /**
     * Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Pointer to the temperature control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(temperature_sensor_ctrl_t * const p_ctrl,
                              void (* p_callback)(temperature_sensor_callback_args_t *), void * const p_context,
                              temperature_sensor_callback_args_t * const p_callback_memory);
} temperature_sensor_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_temperature_sensor_instance
{
    temperature_sensor_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    temperature_sensor_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    temperature_sensor_api_t const * p_api;  ///< Pointer to the API structure for this instance
} temperature_sensor_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup TEMPERATURE_SENSOR_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
