/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_SYSTEM_INTERFACES
 * @defgroup EINT_SWINT_API EINT Software Interrupt Interface
 * @brief Interface for Software Interrupt
 *
 * @section EINT_SWINT_API_SUMMARY Summary
 * The Software Interrupt interface provides a common API for EINT Software Interrupt HAL drivers.
 * The Software Interrupt interface supports:
 *        - Generate software interrupt.
 *
 * Implemented by:
 * - @ref EINT_SWINT
 *
 * @{
 **********************************************************************************************************************/

#ifndef R_EINT_SWINT_API_H
#define R_EINT_SWINT_API_H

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

/** Callback events */
typedef enum e_eint_swint_event_t
{
    EINT_SWINT_ISR_NONE      = 1,      ///< Software interrupt was not started/completed
    EINT_SWINT_ISR_COMPLETED = 2       ///< A software interrupt was completed successfully
} eint_swint_event_t;

/** software interrupt status indicators */
typedef struct st_eint_swint_status
{
    bool open;                         ///< True if driver is open
} eint_swintr_status_t;

/** Callback function parameter data. */
typedef struct st_eint_swint_callback_args_t
{
    eint_swint_event_t event;          ///< Event code
    void const       * p_context;      ///< Placeholder for user data.
} eint_swint_callback_args_t;

typedef struct st_eint_swint_cfg_t
{
    uint8_t   channel;
    uint8_t   ipl;
    IRQn_Type irq;

    /** Parameters to control software behavior */
    void (* p_callback)(eint_swint_callback_args_t * p_args); ///< Pointer to callback function
    void const * p_context;                                   ///< Pointer to the user-provided context

    /** Implementation-specific configuration */
    void const * p_extend;                                    ///< Any configuration data needed by the hardware
} eint_swint_cfg_t;

/** Software interrupt control block.  Allocate an instance specific control block to pass into the SWINT API calls.
 * @par Implemented as
 * - eint_swint_instance_ctrl_t
 */
typedef void eint_swint_ctrl_t;

/** Interface definition for software interrupt */
typedef struct st_eint_swint_api
{
    /** Opens the driver and initializes the hardware.
     *
     *
     * @param[in] p_ctrl    Pointer to control block. Must be declared by user. Elements are set here.
     * @param[in] p_cfg     Pointer to configuration structure.
     */
    fsp_err_t (* open)(eint_swint_ctrl_t * const p_ctrl, eint_swint_cfg_t const * const p_cfg);

    /** Performs a trigger Software interrupt
     *
     * @param[in] p_ctrl    Pointer to control block set in eint_swint_api_t::open call.
     */
    fsp_err_t (* swTrigger)(eint_swint_ctrl_t * const p_ctrl);

    /**
     * Specify callback function and optional context pointer and working memory pointer.
     *
     *
     * @param[in]   p_ctrl                   Pointer to the Software interrupt control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(eint_swint_ctrl_t * const p_ctrl, void (* p_callback)(eint_swint_callback_args_t *),
                              void const * const p_context, eint_swint_callback_args_t * const p_callback_memory);

    /** Gets the status of the configured software interrupt device.
     *
     * @param[in]   p_ctrl             Pointer to the software interrupt control block.
     * @param[out]  p_status           Pointer to store current status.
     */
    fsp_err_t (* statusGet)(eint_swint_ctrl_t * const p_api_ctrl, eint_swintr_status_t * p_status);

    /** Closes the driver.
     *
     *
     * @param[in] p_ctrl    Pointer to control block set in eint_swint_api_t::open call.
     */
    fsp_err_t (* close)(eint_swint_ctrl_t * const p_ctrl);
} eint_swint_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_eint_swint_instance
{
    eint_swint_ctrl_t      * p_ctrl;   ///< Pointer to the control structure for this instance
    eint_swint_cfg_t const * p_cfg;    ///< Pointer to the configuration structure for this instance
    eint_swint_api_t const * p_api;    ///< Pointer to the API structure for this instance
} eint_swint_instance_t;

/******************************************************************************************************************//**
 * @} (end addtogroup EINT_SWINT_API)
 *********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
