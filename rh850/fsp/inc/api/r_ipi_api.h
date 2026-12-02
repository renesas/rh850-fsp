/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_IPI_API_H
#define R_IPI_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_SYSTEM_INTERFACES
 * @defgroup IPI_API IPI Interface
 * @brief Interface for inter-processor interrupt (IPI).
 *
 * @section IPI_INTERFACE_SUMMARY Summary
 * The IPI interface provides common APIs for IPI HAL drivers. The IPI interface supports the following features:
 *  - Triggering interrupts between cores
 *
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
 * Typedef definitions
 **********************************************************************************************************************/

/** IPI event. */
typedef enum e_ipi_event
{
    IPI_EVENT_REQUEST_PE0 = (1UL << 0), ///< Request received from PE0
    IPI_EVENT_REQUEST_PE1 = (1UL << 1), ///< Request received from PE1
    IPI_EVENT_REQUEST_PE2 = (1UL << 2), ///< Request received from PE2
    IPI_EVENT_REQUEST_PE3 = (1UL << 3), ///< Request received from PE3
    IPI_EVENT_REQUEST_PE4 = (1UL << 4), ///< Request received from PE4
    IPI_EVENT_REQUEST_PE5 = (1UL << 5), ///< Request received from PE5
    IPI_EVENT_REQUEST_PE6 = (1UL << 6), ///< Request received from PE6
} ipi_event_t;

/** IPI generate event. */
typedef enum e_ipi_generate_event
{
    IPI_GENERATE_EVENT_PE0 = (1UL << 0), ///< Generate Event to PE0
    IPI_GENERATE_EVENT_PE1 = (1UL << 1), ///< Generate Event to PE1
    IPI_GENERATE_EVENT_PE2 = (1UL << 2), ///< Generate Event to PE2
    IPI_GENERATE_EVENT_PE3 = (1UL << 3), ///< Generate Event to PE3
    IPI_GENERATE_EVENT_PE4 = (1UL << 4), ///< Generate Event to PE4
    IPI_GENERATE_EVENT_PE5 = (1UL << 5), ///< Generate Event to PE5
    IPI_GENERATE_EVENT_PE6 = (1UL << 6), ///< Generate Event to PE6
} ipi_generate_event_t;

/** IPI callback argument. */
typedef struct st_ipi_callback_args
{
    uint32_t    channel;               ///< IPI channel
    ipi_event_t event;                 ///< Event code
    void      * p_context;             ///< Context provided to user during callback
} ipi_callback_args_t;

/** IPI Configuration */
typedef struct st_ipi_cfg
{
    uint32_t channel;                  ///< IPI channel

    /** IPI IRQ number
     * @note Only required on an instance that receives requests.
     *       IRQ should be set to FSP_INVALID_VECTOR when not used.
     */
    IRQn_Type irq;

    /** IPI Interrupt priority
     * @note Only required on an instance that receives requests.
     */
    uint8_t ipl;

    /** Pointer to callback function
     * @note Only required on an instance that receives requests.
     *       p_callback should be set to NULL when not used.
     */
    void (* p_callback)(ipi_callback_args_t * p_args);
    void       * p_context;            ///< User defined context passed into callback function
    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} ipi_cfg_t;

/** IPI control block. Allocate an instance specific control block to pass into the IPI API calls.
 */
typedef void ipi_ctrl_t;

/** Interface definition for IPI */
typedef struct st_ipi_api
{
    /** Open IPI instance.
     * @note Call from the PE that owns this instance.
     *
     * @param[in,out]  p_ctrl   Pointer to the IPI control block. Must be declared by user. Value set here.
     * @param[in]      p_cfg    Pointer to IPI configuration structure. All elements of this structure must be set by
     *                           user.
     */
    fsp_err_t (* open)(ipi_ctrl_t * const p_ctrl, ipi_cfg_t const * const p_cfg);

    /** Generate event through configured IPI channel interrupt.
     * @note Call from the PE that owns this instance.
     *
     * @param[in]   p_ctrl     Pointer to the IPI control block.
     * @param[in]   event      Event to generate interrupt for.
     */
    fsp_err_t (* eventGenerate)(ipi_ctrl_t * const p_ctrl, ipi_generate_event_t event);

    /** Cancel event through configured IPI channel.
     * @note Call from the PE that owns this instance.
     *
     * @param[in]   p_ctrl     Pointer to the IPI control block.
     * @param[in]   event      Event request to cancel.
     */
    fsp_err_t (* eventCancel)(ipi_ctrl_t * const p_ctrl, ipi_generate_event_t event);

    /** Specify callback function and optional context pointer and working memory pointer.
     * @note Call from the PE that owns this instance.
     *
     * @param[in]   p_ctrl            Pointer to the IPI control block.
     * @param[in]   p_callback        Callback function
     * @param[in]   p_context         Pointer to send to callback function
     * @param[in]   p_callback_memory Pointer to volatile memory where callback structure can be allocated.
     *                                 Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(ipi_ctrl_t * const p_ctrl, void (* p_callback)(ipi_callback_args_t *),
                              void * const p_context, ipi_callback_args_t * const p_callback_memory);

    /** Close IPI instance.
     * @note Call from the PE that owns this instance.
     *
     * @param[in]   p_ctrl     Pointer to the IPI control block.
     */
    fsp_err_t (* close)(ipi_ctrl_t * const p_ctrl);
} ipi_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_ipi_instance
{
    ipi_ctrl_t      * p_ctrl;          ///< Pointer to the control structure for this instance
    ipi_cfg_t const * p_cfg;           ///< Pointer to the configuration structure for this instance
    ipi_api_t const * p_api;           ///< Pointer to the API structure for this instance
} ipi_instance_t;

/******************************************************************************************************************//**
 * @} (end defgroup IPI_API)
 *********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
