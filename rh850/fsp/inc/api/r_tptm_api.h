/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MONITORING_INTERFACES
 * @defgroup TPTM_API TPTM Interface
 * @brief Interface for Time Protection Timer functions.
 *
 * @section TPTM_API_Summary Summary
 * Time Protection Timer (TPTM) is sets of CPU dedicated timers used to achieve high performance and
 * functionality of timing protection.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef R_TPTM_API_H
#define R_TPTM_API_H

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

/** Control block.  Allocate an instance specific control block to pass into the API calls.*/
typedef void tptm_ctrl_t;

/** Events that can trigger a callback function. */
typedef enum e_tptm_event
{
    TPTM_EVENT_UNDERFLOW,              ///< An underflow occurs when the interval counter continues running even though TPTMnCNTm is 00000000H.
    TPTM_EVENT_COMPARE_VALUE,          ///< TPTM up timer interrupt for PEn with comparison value
} tptm_event_t;

typedef enum e_tptm_type_interrupt
{
    TPTM_TYPE_INTERRUPT_FEINT,         ///< The TPTM interrupt of PEx is connected to FEINT.
    TPTM_TYPE_INTERRUPT_EINT,          ///< The TPTM interrupt of PE5 is connected to EIINT
} tptm_type_interrupt_t;

/** Type control a timer of a PE . */
typedef enum e_tptm_type_control
{
    TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER,      ///< The PE controls its own timer.
    TPTM_TYPE_CONTROL_PE_CONTROL_UP_TIMER_OTHER_PEs, ///< The PE controls the up timer of other PEs.
    TPTM_TYPE_CONTROL_UP_TIMER_CONTROL_BY_OTHER_PEs, ///< The Up timer is controlled by other PEs using the global channel.
} tptm_type_control_t;

/** Possible channel of TPTM operation. */
typedef enum e_tptm_channel
{
    TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0, ///< TPTM interval timer channel 0.
    TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1, ///< TPTM interval timer channel 1.
    TPTM_CHANNEL_FREE_RUN_TIMER_CHANNEL,   ///< TPTM Free-run timer channel.
    TPTM_CHANNEL_UP_TIMER_CHANNEL_0,       ///< TPTM Up Timer channel 0.
    TPTM_CHANNEL_UP_TIMER_CHANNEL_1,       ///< TPTM Up Timer channel 1.
} tptm_channel_t;

/** Value compared with up counter */
typedef struct st_tptm_compare_value
{
    uint32_t compare_value_0;          ///< Compare value 0
    uint32_t compare_value_1;          ///< Compare value 1
    uint32_t compare_value_2;          ///< Compare value 2
    uint32_t compare_value_3;          ///< Compare value 3
} tptm_compare_value_t;

#ifndef BSP_OVERRIDE_TPTM_STATUS

/** Possible status of TPTM operation. */
typedef enum e_tptm_counter_state
{
    TPTM_COUNTER_STATE_STOPPED,        ///< TPTM counter operation is stopped.
    TPTM_COUNTER_STATE_ENABLED,        ///< TPTM counter operation is running.
} tptm_counter_state_t;

/** Current timer status. */
typedef struct st_tptm_status
{
    uint32_t             counter;               ///< Current counter value of free-run timer.
    tptm_counter_state_t state;                 ///< Current counter state (running or stopped).
    uint8_t              underflow;             ///< Current status of underflow flag.
    uint8_t              comparison_matching_0; ///< Current status of comparison matching value 0 flag.
    uint8_t              comparison_matching_1; ///< Current status of comparison matching value 1 flag.
    uint8_t              comparison_matching_2; ///< Current status of comparison matching value 2 flag.
    uint8_t              comparison_matching_3; ///< Current status of comparison matching value 3 flag.
} tptm_status_t;
#endif

/** Callback function parameter data. */
typedef struct st_tptm_callback_args
{
    /** Placeholder for user data. Set in @ref tptm_api_t::open function in @ref tptm_cfg_t. */
    void       * p_context;
    tptm_event_t event;                ///< The event can be used to identify what caused the callback.
} tptm_callback_args_t;

/** User configuration structure which used in open function. */
typedef struct st_tptm_cfg
{
    /* Select up timer of other PEs to control by global channel */
    tptm_type_control_t type_control;

    /** Select a channel corresponding to the channel number of the hardware. */
    tptm_channel_t channel;

    /* Select type interrupt for TPTM */
    tptm_type_interrupt_t type_interrupt;

    /* The cores that use TPTM */
    uint8_t tptm_core;

    /** Interrupt priority level and event. */
    IRQn_Type iov_irq;                 ///< TPTM Interval timer Overflow Interrupt.
    IRQn_Type cv0_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 0.
    IRQn_Type cv1_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 1.
    IRQn_Type cv2_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 2.
    IRQn_Type cv3_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 3.

    uint8_t iov_ipl;                   ///< Interrupt priority level for TPTM Interval timer Overflow Interrupt.
    uint8_t cv0_ipl;                   ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 0.
    uint8_t cv1_ipl;                   ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 1.
    uint8_t cv2_ipl;                   ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 2.
    uint8_t cv3_ipl;                   ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 3.

    /** Callback provided when a timer ISR occurs. Set to NULL for no CPU interrupt. */
    void (* p_callback)(tptm_callback_args_t * p_args);

    /** Placeholder for user data. Passed to the user callback in @ref tptm_callback_args_t. */
    void       * p_context;
    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} tptm_cfg_t;

/** TPTM API structure. General timer functions implemented at the HAL layer follow this API. */
typedef struct st_tptm_api
{
    /** Initial configuration.
     *
     * @param[in]   p_ctrl     Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(tptm_ctrl_t * const p_ctrl, tptm_cfg_t const * const p_cfg);

    /** De-initialize TPTM module and clear internal driver data.
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     */
    fsp_err_t (* close)(tptm_ctrl_t * const p_ctrl);

    /** Start the counter for the timer.
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     */
    fsp_err_t (* start)(tptm_ctrl_t * const p_ctrl);

    /** Restart the counter for the timer.
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     */
    fsp_err_t (* restart)(tptm_ctrl_t * const p_ctrl);

    /** Stop counter for the timer.
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     */
    fsp_err_t (* stop)(tptm_ctrl_t * const p_ctrl);

    /** Set the value in the counter register for the timer.
     *
     * @param[in]   p_ctrl            Pointer to the control block for the module
     * @param[in]   counter_value     The value set in the counter register.
     */
    fsp_err_t (* counterSet)(tptm_ctrl_t * const p_ctrl, uint32_t counter_value);

    /** Set the compare value for the Up Timer.
     *
     * @param[in]   p_ctrl             Pointer to the control block for the module
     * @param[in]   compare_value      The value set in the compare value.
     */
    fsp_err_t (* compareMatchSet)(tptm_ctrl_t * const p_ctrl, tptm_compare_value_t compare_value);

    /** Set the value in the reload counter for the Interval Timer.
     *
     * @param[in]   p_ctrl                     Pointer to the control block for the module
     * @param[in]  reload_counter_value        The value set in the reload counter register.
     */
    fsp_err_t (* reloadCounterSet)(tptm_ctrl_t * const p_ctrl, uint32_t reload_counter_value);

    /** Clear flag interrupt for the Interval Timer or the Up Timer.
     *
     * @param[in]   p_ctrl     Control block set in @ref tptm_api_t::open call for this timer.
     */
    fsp_err_t (* clearFlagInterrupt)(tptm_ctrl_t * const p_ctrl);

    /** Get the current counter value, timer state, flag interrupt and store it in p_status.
     *
     * @param[in]   p_ctrl     Control block set in @ref tptm_api_t::open call for this timer.
     * @param[out]  p_status   Current status of this timer.
     */
    fsp_err_t (* statusGet)(tptm_ctrl_t * const p_ctrl, tptm_status_t * const p_status);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Control block set in @ref tptm_api_t::open call for this timer.
     * @param[in]   p_callback               Pointer to user callback function.
     * @param[in]   p_context                Pointer to send to callback function.
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(tptm_ctrl_t * const p_ctrl, void (* p_callback)(tptm_callback_args_t * p_args),
                              void * const p_context, tptm_callback_args_t * const p_callback_memory);
} tptm_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_tptm_instance
{
    tptm_ctrl_t      * p_ctrl;         ///< Pointer to the control structure for this instance.
    tptm_cfg_t const * p_cfg;          ///< Pointer to the configuration structure for this instance.
    tptm_api_t const * p_api;          ///< Pointer to the API structure for this instance.
} tptm_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_TPTM_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup TPTM_API)
 **********************************************************************************************************************/
