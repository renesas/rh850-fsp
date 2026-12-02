/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ENCA_API_H
#define R_ENCA_API_H

/*******************************************************************************************************************//**
 * @defgroup ENCA_API ENCA Interface
 * @ingroup RENESAS_TIMERS_INTERFACES
 * @brief Interface for timer functions.
 *
 * @section ENCA_API_SUMMARY Summary
 * Provides a common interface for ENCA protocol.
 *
 * Implemented by:
 * - @ref ENCA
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

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Timer control block. Allocate an instance specific control block to pass into the enca API calls. */
typedef void enca_ctrl_t;

/** Events that can trigger a callback function. */
typedef enum e_enca_event
{
    ENCA_EVENT_OVERFLOW,               ///< An overflow occurs when up-counting is performed which changes the counter value from FFFFH to 0000H.
    ENCA_EVENT_UNDERFLOW,              ///< An underflow occurs when down-counting is performed which changes the counter value from 0000H to FFFFH.
    ENCA_EVENT_CLEAR,                  ///< A clear operation occurs upon detection of valid conditions which clears the counter value to 0000H.
    ENCA_EVENT_COMPARE_0,              ///< A compare match 0 occurs upon matching of counter value and ENCAnCCR0 setting value.
    ENCA_EVENT_COMPARE_1,              ///< A compare match 1 occurs upon matching of counter value and ENCAnCCR1 setting value.
    ENCA_EVENT_CAPTURE_0,              ///< A capture 0 occurs upon detection of valid condition which captures counter value into ENCAnCCR0 register.
    ENCA_EVENT_CAPTURE_1,              ///< A capture 1 occurs upon detection of valid condition which captures counter value into ENCAnCCR1 register.
} enca_event_t;

/** Possible status of ENCAn operation. */
typedef enum e_enca_state
{
    ENCA_STATE_STOPPED = 0U,           ///< ENCA operation is stopped.
    ENCA_STATE_ENABLED = 1U            ///< ENCA operation is running.
} enca_state_t;

/** Direction of timer count. */
typedef enum e_enca_direction
{
    ENCA_DIRECTION_UP   = 0U,          ///< Timer count goes up.
    ENCA_DIRECTION_DOWN = 1U           ///< Timer count goes down.
} enca_direction_t;

/** Current timer status. */
typedef struct st_enca_status
{
    uint16_t         counter;          ///< Current counter value.
    enca_state_t     state;            ///< Current counter state (running or stopped).
    enca_direction_t direction;        ///< Current counter direction.
    bool             overflow;         ///< Current status of overflow flag.
    bool             underflow;        ///< Current status of underflow flag.
} enca_status_t;

/** Callback function parameter data. */
typedef struct st_enca_callback_args
{
    /** Placeholder for user data. Set in @ref enca_api_t::open function in @ref enca_cfg_t. */
    void       * p_context;
    enca_event_t event;                ///< The event can be used to identify what caused the callback.

    uint16_t capture;                  ///< Only valid if callback event is ENCA_EVENT_CAPTURE_0 or ENCA_EVENT_CAPTURE_1.
} enca_callback_args_t;

/** User configuration structure which used in open function. */
typedef struct st_enca_cfg
{
    /** Select a channel corresponding to the channel number of the hardware. */
    uint8_t channel;

    /** Interrupt priority level and event. */
    IRQn_Type iov_irq;                 ///< Overflow Interrupt.
    IRQn_Type cc0_irq;                 ///< Capture/Compare Match Interrupt 0.
    IRQn_Type cc1_irq;                 ///< Capture/Compare Match Interrupt 1.
    IRQn_Type iud_irq;                 ///< Underflow Interrupt.
    IRQn_Type iec_irq;                 ///< Encoder Clear Interrupt.

    uint8_t iov_ipl;                   ///< Interrupt priority level for Overflow.
    uint8_t cc0_ipl;                   ///< Interrupt priority level for Capture/Compare Match 0.
    uint8_t cc1_ipl;                   ///< Interrupt priority level for Capture/Compare Match 1.
    uint8_t iud_ipl;                   ///< Interrupt priority level for Underflow.
    uint8_t iec_ipl;                   ///< Interrupt priority level for Encoder Clear Interrupt.

    /** Callback provided when a timer ISR occurs. Set to NULL for no CPU interrupt. */
    void (* p_callback)(enca_callback_args_t * p_args);

    /** Placeholder for user data. Passed to the user callback in @ref enca_callback_args_t. */
    void       * p_context;
    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} enca_cfg_t;

/** Enca API structure. General timer functions implemented at the HAL layer follow this API. */
typedef struct st_enca_api
{
    /** Initial configuration.
     * @par Implemented as
     * - @ref R_ENCA_Open()
     *
     * @param[in]   p_ctrl     Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(enca_ctrl_t * const p_ctrl, enca_cfg_t const * const p_cfg);

    /** Allows driver to be reconfigured and may reduce power consumption.
     * @par Implemented as
     * - @ref R_ENCA_Close()
     *
     * @param[in]   p_ctrl     Control block set in @ref enca_api_t::open call for this timer.
     */
    fsp_err_t (* close)(enca_ctrl_t * const p_ctrl);

    /** Start the counter.
     * @par Implemented as
     * - @ref R_ENCA_Start()
     *
     * @param[in]   p_ctrl     Control block set in @ref enca_api_t::open call for this timer.
     */
    fsp_err_t (* start)(enca_ctrl_t * const p_ctrl);

    /** Stop the counter.
     * @par Implemented as
     * - @ref R_ENCA_Stop()
     *
     * @param[in]   p_ctrl     Control block set in @ref enca_api_t::open call for this timer.
     */
    fsp_err_t (* stop)(enca_ctrl_t * const p_ctrl);

    /** Reset the counter to the initial value.
     * @par Implemented as
     * - @ref R_ENCA_Reset()
     *
     * @param[in]   p_ctrl     Control block set in @ref enca_api_t::open call for this timer.
     */
    fsp_err_t (* reset)(enca_ctrl_t * const p_ctrl);

    /** Get the current counter value, timer state, counter direction and store it in p_status.
     * @par Implemented as
     * - @ref R_ENCA_StatusGet()
     *
     * @param[in]   p_ctrl     Control block set in @ref enca_api_t::open call for this timer.
     * @param[out]  p_status   Current status of this timer.
     */
    fsp_err_t (* statusGet)(enca_ctrl_t * const p_ctrl, enca_status_t * const p_status);

    /** Set the counter value.
     * @par Implemented as
     * - @ref R_ENCA_CounterSet()
     *
     * @param[in]   p_ctrl     Control block set in @ref enca_api_t::open call for this timer.
     * @param[out]  counter    Counter value will be set for the timer.
     */
    fsp_err_t (* counterSet)(enca_ctrl_t * const p_ctrl, uint16_t const counter);

    /** Set a compare match value in raw counts.
     * @par Implemented as
     * - @ref R_ENCA_CompareMatchSet()
     *
     * @param[in]   p_ctrl               Control block set in @ref enca_api_t::open call for this timer.
     * @param[in]   compare_match_value  Timer value to trigger a compare match event.
     * @param[in]   match_register       Which register to update.
     */
    fsp_err_t (* compareMatchSet)(enca_ctrl_t * const p_ctrl, uint16_t const compare_match_value,
                                  uint8_t const match_register);

    /** Specify callback function and optional context pointer and working memory pointer.
     * @par Implemented as
     * - @ref R_ENCA_CallbackSet()
     *
     * @param[in]   p_ctrl                   Control block set in @ref enca_api_t::open call for this timer.
     * @param[in]   p_callback               Pointer to user callback function.
     * @param[in]   p_context                Pointer to send to callback function.
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(enca_ctrl_t * const p_ctrl, void (* p_callback)(enca_callback_args_t *),
                              void * const p_context, enca_callback_args_t * const p_callback_memory);
} enca_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_enca_instance
{
    enca_ctrl_t      * p_ctrl;         ///< Pointer to the control structure for this instance.
    enca_cfg_t const * p_cfg;          ///< Pointer to the configuration structure for this instance.
    enca_api_t const * p_api;          ///< Pointer to the API structure for this instance.
} enca_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup ENCA_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ENCA_API_H */
