/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_FCMP_API_H
#define R_FCMP_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_ANALOG_INTERFACES
 * @defgroup FCMP_API FCMP Interface
 * @brief Interface for FCMP.
 *
 * @section FCMP_API_SUMMARY Summary
 * The FCMP provides common APIs for FCMP HAL drivers. Fast Comparator (FCMP) has the functions as the following.
 * - Channel control (Start/Stop)
 * - Multi-channel control (Start/Stop)
 * - Compare modes (1-level, 2-level threshold)
 * - Trigger sources (software, external)
 * - Analog input selection
 * - Interrupts (comparison change, error, actuator signal output)
 * - Error detection (ID, parity, empty)
 * - Self-diagnosis function
 * - DMA/DTS support
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define FCMP_ENABLE     (1U)
#define FCMP_DISABLE    (0U)

/*****************************************************************************
 * Typedef definitions
 ******************************************************************************/

/** Events that can trigger a callback function. */
typedef enum e_fcmp_event
{
    FCMP_EVENT_COMPARATOR_RESULT = 0,  ///< Comparator result interrupt for channel m (m= 0 to 9)
    FCMP_EVENT_DACDATA_CHANGE    = 1,  ///< DAC Data update for channel m (m=0 to 9)
} fcmp_event_t;

/** Actuator Current Control Configuration.*/
typedef enum e_fcmp_actuator_current_config
{
    FCMP_ACTUATOR_CURRENT_CONFIG_LOW_LEVEL      = 0,
    FCMP_ACTUATOR_CURRENT_CONFIG_HIGH_LEVEL     = 1,
    FCMP_ACTUATOR_CURRENT_CONFIG_CMPO           = 2,
    FCMP_ACTUATOR_CURRENT_CONFIG_CMPO_INVERSION = 3,
} fcmp_actuator_current_config_t;

/** Selects start threshold value for compare.*/
typedef enum e_fcmp_selects_start_threshold
{
    FCMP_SELECTS_START_THRESHOLD_LOWER = 0,
    FCMP_SELECTS_START_THRESHOLD_UPPER = 1,
} fcmp_selects_start_threshold_t;

/** Compare start/stop request.*/
typedef enum e_fcmp_compare_request
{
    FCMP_COMPARE_REQUEST_SOFTWARE_TRIGGER = 0, ///< Compare start/stop request by software
    FCMP_COMPARE_REQUEST_EXTERNAL_TRIGGER = 1, ///< Compare start/stop request by external trigger input
    FCMP_COMPARE_REQUEST_COMBINED_TRIGGER = 2, ///< Compare start/stop request for channel synchronization by combined software trigger
} fcmp_compare_request_t;

/** The result of the compare.*/
typedef enum e_fcmp_output_compare
{
    FCMP_OUTPUT_COMPARE_LOW  = 0,      ///< Output of the comparator is low
    FCMP_OUTPUT_COMPARE_HIGH = 1,      ///< Output of the comparator is high
} fcmp_output_compare_t;

/** The Channel status.*/
typedef enum e_fcmp_channel_status
{
    FCMP_CHANNEL_STATUS_COMPARE_IDLE   = 0, ///< Compare idle
    FCMP_CHANNEL_STATUS_COMPARE_ACTIVE = 1, ///< Compare active
} fcmp_channel_status_t;

/** The error status.*/
typedef enum e_fcmp_error_status
{
    FCMP_ERROR_STATUS_NOT_DETECTED = 0, ///< Compare idle
    FCMP_ERROR_STATUS_DETECTED     = 1, ///< Compare active
} fcmp_error_status_t;

/** The Interrupt status.*/
typedef enum e_fcmp_interrupt_status
{
    FCMP_INTERRUPT_STATUS_NOT_DETECTED_COMPARE = 0, ///< Channel has not detected compare interrupt
    FCMP_INTERRUPT_STATUS_DETECTED_COMPARE     = 1, ///< Channel has detected compare interrupt
} fcmp_interrupt_status_t;

/** Current fcmp status. */
typedef struct st_fcmp_status
{
    fcmp_output_compare_t   output_compare;      ///< The result of the compare.
    fcmp_channel_status_t   channel_status;      ///< The Channel status.
    fcmp_error_status_t     empty_error_status;  ///< The data empty error flag.
    fcmp_error_status_t     parity_error_status; ///< The parity error flag.
    fcmp_error_status_t     id_error_status;     ///< The ID error flag.
    fcmp_interrupt_status_t interrupt_status;    ///< The Interrupt status.
} fcmp_status_t;

typedef struct st_fcmp_dac_data_update
{
    fcmp_actuator_current_config_t low_side_mosfet;  ///< Select LowSide MOSFET signal output format.
    fcmp_actuator_current_config_t high_side_mosfet; ///< Select HighSide MOSFET signal output format.
    fcmp_actuator_current_config_t boost_mosfet;     ///< Select Boost MOSFET signal output format.
    bool dac_data_update_timing;                     ///< Selects the DAC data update timing.
    fcmp_selects_start_threshold_t start_threshold;  ///< Selects start threshold value for compare
    uint16_t dac_data_value_upper;                   ///< Reference value used as the upper threshold for compare operation
    uint16_t dac_data_value_lower;                   ///< Reference value used as the lower threshold for compare operation
    uint8_t  boost_mosfet_delay;                     ///< Set the delay time when the Boost MOSFET signal changes from low level to high level.
    uint8_t  dac_data_update_interval_time;          ///< Set the DAC data update interval time.
} fcmp_dac_data_update_t;

/** Callback function parameter data. */
typedef struct st_fcmp_callback_args_t
{
    /** Placeholder for user data. Set in @ref fcmp_api_t::open function in @ref fcmp_cfg_t. */
    void       * p_context;
    fcmp_event_t event;                ///< The event can be used to identify what caused the callback.
} fcmp_callback_args_t;

/** User configuration structure which used in open function. */
typedef struct st_fcmp_cfg
{
    /** Select a channel corresponding to the channel number of the hardware. */
    uint8_t channel;

    /** Select the type of trigger to start the comparison. */
    fcmp_compare_request_t compare_start_type;

    /** Interrupt priority level and event. */
    IRQn_Type fcmp_int_req_irq;        ///< Comparator result interrupt for channel m (m= 0 to 9)
    uint8_t   fcmp_int_req_ipl;        ///< Interrupt priority level for Comparator result channel m (m= 0 to 9).

    /** Callback provided when a timer ISR occurs. Set to NULL for no CPU interrupt. */
    void (* p_callback)(fcmp_callback_args_t * p_args);

    /** Placeholder for user data. Passed to the user callback in @ref fcmp_callback_args_t. */
    void       * p_context;
    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} fcmp_cfg_t;

/** FCMP control block. Allocate using driver instance control structure from driver instance header file. */
typedef void fcmp_ctrl_t;

/** FCMP functions implemented at the HAL layer will follow this API. */
typedef struct st_fcmp_api
{
    /** Initial configuration.
     * @par Implemented as
     * - @ref R_FCMP_Open()
     *
     * @param[in]   p_ctrl     Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(fcmp_ctrl_t * const p_ctrl, fcmp_cfg_t const * const p_cfg);

    /** De-initialize FCMP module and clear internal driver data.
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     */
    fsp_err_t (* close)(fcmp_ctrl_t * const p_ctrl);

    /** Start comparison.
     * @par Implemented as
     * - @ref R_FCMP_Start()
     *
     * @param[in]   p_ctrl     Control block set in @ref fcmp_api_t::open call for this timer.
     */
    fsp_err_t (* start)(fcmp_ctrl_t * const p_ctrl);

    /** Clear status error.
     *
     * @param[in]   p_ctrl     Control block set in @ref fcmp_api_t::open call for this channel.
     */
    fsp_err_t (* clearStatusError)(fcmp_ctrl_t * const p_ctrl);

    /** Clear flag interrupt.
     *
     * @param[in]   p_ctrl     Control block set in @ref fcmp_api_t::open call for this channel.
     */
    fsp_err_t (* clearFlagInterrupt)(fcmp_ctrl_t * const p_ctrl);

    /** Stop comparison.
     * @par Implemented as
     * - @ref R_FCMP_Stop()
     *
     * @param[in]   p_ctrl     Control block set in @ref fcmp_api_t::open call for this timer.
     */
    fsp_err_t (* stop)(fcmp_ctrl_t * const p_ctrl);

    /** Get the current counter value, timer state, flag interrupt and store it in p_status.
     *
     * @param[in]   p_ctrl     Control block set in @ref fcmp_api_t::open call for this timer.
     * @param[out]  p_status   Current status of this timer.
     */
    fsp_err_t (* statusGet)(fcmp_ctrl_t * const p_ctrl, fcmp_status_t * const p_status);

    /** Specify callback function and optional context pointer and working memory pointer.
     * @par Implemented as
     * - @ref R_FCMP_CallbackSet()
     *
     * @param[in]   p_ctrl                   Control block set in @ref fcmp_api_t::open call for this timer.
     * @param[in]   p_callback               Pointer to user callback function.
     * @param[in]   p_context                Pointer to send to callback function.
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(fcmp_ctrl_t * const p_ctrl, void (* p_callback)(fcmp_callback_args_t * p_args),
                              void * const p_context, fcmp_callback_args_t * const p_callback_memory);
} fcmp_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_fcmp_instance
{
    fcmp_ctrl_t      * p_ctrl;         ///< Pointer to the control structure for this instance
    fcmp_cfg_t const * p_cfg;          ///< Pointer to the configuration structure for this instance
    fcmp_api_t const * p_api;          ///< Pointer to the API structure for this instance
} fcmp_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup FCMP_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif
