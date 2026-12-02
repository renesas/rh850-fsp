/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_LIN_STACK_API_H
#define RM_LIN_STACK_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @defgroup LIN_STACK_API LIN Stack Middleware Interface
 * @brief Interface for LIN_Stack functions.
 *
 * @section LIN_STACK_API_SUMMARY Summary
 * @brief The LIN Stack interface provides APIs and definitions for LIN Stack middleware communication.
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"
#include "r_lin_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can trigger a callback function */
typedef enum e_lin_stack_event
{
    LIN_STACK_EVENT_NONE                   = (0UL),
    LIN_STACK_EVENT_FRAME_TX_COMPLETE      = (1UL << 1), ///< LIN Stack data transmission complete event
    LIN_STACK_EVENT_FRAME_RX_COMPLETE      = (1UL << 2), ///< LIN Stack data reception complete event
    LIN_STACK_EVENT_FRAME_DIAG_TX_COMPLETE = (1UL << 3), ///< LIN Stack diagnostic data transmission complete event
    LIN_STACK_EVENT_FRAME_DIAG_RX_COMPLETE = (1UL << 4), ///< LIN Stack diagnostic data reception complete event
    LIN_STACK_EVENT_WAKEUP_COMPLETE        = (1UL << 6), ///< LIN Stack wake up complete event
    LIN_STACK_EVENT_SLEEP_COMPLETE         = (1UL << 7), ///< LIN Stack sleep complete event
    LIN_STACK_EVENT_ERR = (1UL << 5),                    ///< LIN Stack error event
} lin_stack_event_t;

/** LIN Stack master schedule mode */
typedef enum e_lin_stack_sch
{
    LIN_STACK_SCH_DISABLE    = 0U,     ///< LIN Stack transfer with schedule disable
    LIN_STACK_SCH_ONESHOT    = 1U,     ///< LIN Stack transfer with schedule oneshot
    LIN_STACK_SCH_CONTINUOUS = 2U      ///< LIN Stack transfer with schedule continuous
} lin_stack_sch_t;

/** LIN Stack frame direction */
typedef enum e_lin_stack_frame_dir
{
    LIN_STACK_FRAME_DIR_PUB = 0U,      ///< LIN Publisher
    LIN_STACK_FRAME_DIR_SUB = 1U       ///< LIN Subscriber
} lin_stack_frame_dir_t;

/** LIN Stack frame type */
typedef enum e_lin_stack_frame
{
    LIN_STACK_FRAME_UNCD = 0U,         ///< LIN unconditional frame
    LIN_STACK_FRAME_DIAG = 1U          ///< LIN diagnostic frame
} lin_stack_frame_t;

/** LIN Stack table type*/
typedef enum e_lin_stack_schedule
{
    LIN_STACK_SCHEDULE_NULL   = 0U,    ///< LIN Stack schedule do nothing
    LIN_STACK_SCHEDULE_NORMAL = 1U,    ///< LIN Stack normal schedule
    LIN_STACK_SCHEDULE_DIAG   = 2U     ///< LIN Stack diagnostic schedule
} lin_stack_schedule_t;

/** LIN Stack time base */
typedef enum e_lin_stack_time_base
{
    LIN_STACK_TIME_BASE_5MS  = 0U,           ///< 5ms time base
    LIN_STACK_TIME_BASE_10MS = 1U            ///< 10ms time base
} lin_stack_time_base_t;

/** LIN Stack schedule index type */
typedef uint8_t lin_stack_schedule_handle_t; ///< Index of schedule table

/** LIN Stack frame information */
typedef struct st_lin_stack_frame_info
{
    lin_stack_frame_t     frame_type;   ///< LIN frame type
    lin_stack_frame_dir_t frame_dir;    ///< Frame direction (Publisher/Subscriber)
    uint32_t              timeout_slot; ///< The timeout associated with the frame transfer (ms)
    lin_transfer_params_t frame_slot;   ///< Frame data
    uint32_t              st_min;       ///< STmin
    uint8_t               nad;          ///< Node address
} lin_stack_frame_info_t;

/** LIN schedule table information*/
typedef struct st_lin_stack_schedule_table
{
    lin_stack_schedule_t     schedule_type; ///< Type of schedule
    uint8_t                  num_frames;    ///< Number of frame in the schedule
    lin_stack_frame_info_t * p_frame_info;  ///< Schedule frames
} lin_stack_schedule_table_t;

/** LIN Stack Callback Arguments */
typedef struct st_lin_stack_callback_args
{
    uint32_t          channel;         ///< Channel number
    lin_stack_event_t event;           ///< Event code

    /** Valid for the following events:
     *    - LIN_STACK_EVENT_FRAME_TX_COMPLETE
     *    - LIN_STACK_EVENT_FRAME_RX_COMPLETE
     *    - LIN_STACK_EVENT_ERR_HEADER
     *    - LIN_STACK_EVENT_ERR_RESPONSE
     *    - LIN_STACK_EVENT_ERR_COMM
     *
     * Contains the number of data bytes received for a
     * data reception.
     */
    uint16_t bytes_received;

    /** For LIN slave: Contains the most recently received protected identifier
     * For LIN master: Contains the most recently transmitted protected identifier.
     */
    uint8_t pid;

    /** Received checksum. Valid for the following events:
     *   - LIN_STACK_EVENT_FRAME_RX_COMPLETE
     *   - LIN_STACK_EVENT_ERR_RESPONSE.
     */
    uint8_t checksum;

    void * p_context;                  ///< Context provided to user during callback
} lin_stack_callback_args_t;

/** LIN Stack control block. Allocate an instance specific control block to pass into the LIN Stack API calls.
 * - lin_stack_instance_ctrl_t
 */
typedef void lin_stack_ctrl_t;

/** User configuration structure, used in open function */
typedef struct st_lin_stack_cfg
{
    /** Callback provided when an LIN driver ISR occurs.  Set to NULL for no CPU interrupt. */
    void (* p_callback)(lin_stack_callback_args_t * p_args);

    void * p_context;                  ///< Placeholder for user data.

    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} lin_stack_cfg_t;

/** LIN Stack functions implemented by the LIN Stack drivers will follow this API. */
typedef struct st_lin_stack_api
{
    /** Initial configuration.
     *
     * @param[in]   p_ctrl     Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(lin_stack_ctrl_t * const p_ctrl, lin_stack_cfg_t const * const p_cfg);

    /** Assigns Schedule table for LIN Stack instance.
     *
     * @param[in]   p_ctrl         Control block set in @ref lin_stack_api_t::open call for this instance.
     * @param[in]   schedule_tbl   Pointer schedule table selected to process.
     * @param[in]   num_schedule   Number of schedule in table.
     */
    fsp_err_t (* scheduleTableAssign)(lin_stack_ctrl_t * const p_ctrl, lin_stack_schedule_table_t * const schedule_tbl,
                                      uint8_t num_schedule);

    /** Writes data according to selected LIN frame.
     *
     * @param[in]   p_ctrl            Control block set in @ref lin_stack_api_t::open call for this instance.
     * @param[in]   schedule_handle   Index of schedule in table schedule selected to process.
     * @param[in]   frame_slot_idx    Index of frame in schedule selected to process.
     */
    fsp_err_t (* write)(lin_stack_ctrl_t * const p_ctrl, lin_stack_schedule_handle_t schedule_handle,
                        uint8_t frame_slot_idx);

    /** Reads data according to selected LIN frame.
     *
     * @param[in]   p_ctrl            Control block set in @ref lin_stack_api_t::open call for this instance.
     * @param[in]   schedule_handle   Index of schedule in table schedule selected to process.
     * @param[in]   frame_slot_idx    Index of frame in schedule selected to process.
     */
    fsp_err_t (* read)(lin_stack_ctrl_t * const p_ctrl, lin_stack_schedule_handle_t schedule_handle,
                       uint8_t frame_slot_idx);

    /** Process scheduler tick. Must be called periodically.
     *
     * @param[in]   p_ctrl            Control block set in @ref lin_stack_api_t::open call for this instance.
     */
    fsp_err_t (* scheduleTick)(lin_stack_ctrl_t * const p_ctrl);

    /** counter timeout for LIN transport layer.
     *
     * @param[in]   p_ctrl            Control block set in @ref lin_stack_api_t::open call for this instance.
     */
    fsp_err_t (* timeoutService)(lin_stack_ctrl_t * const p_ctrl);

    /** Switch schedule according to selected LIN schedule.
     *
     * @param[in]   p_ctrl            Control block set in @ref lin_stack_api_t::open call for this instance.
     * @param[in]   schedule_handle   Index of schedule in table schedule selected to process.
     * @param[in]   frame_slot_idx    Index of frame in schedule selected to process.
     */
    fsp_err_t (* scheduleSet)(lin_stack_ctrl_t * const p_ctrl, lin_stack_schedule_handle_t schedule_handle,
                              uint8_t frame_slot_idx);

    /** Upper layer sends a request assign node address.
     *
     * @param[in]   p_ctrl          Control block set in @ref lin_stack_api_t::open call for this instance.
     * @param[in]   initial_nad     Address of node will receive this request.
     * @param[in]   supplier_id     Supplier identifier  of node will receive this request.
     * @param[in]   function_id     Function identifier of node will receive this request.
     * @param[in]   new_nad         New address of node process this request.
     */

    /** Allows middleware to be reconfigured and may reduce power consumption.
     *
     * @param[in]   p_ctrl     Control block set in @ref lin_stack_api_t::open call for this instance.
     */
    fsp_err_t (* close)(lin_stack_ctrl_t * const p_ctrl);

    /** Request LIN Stack to enter sleep mode. Only valid for master node.
     *
     * @param[in]   p_ctrl     Control block set in @ref lin_stack_api_t::open call for this instance.
     */
    fsp_err_t (* sleep)(lin_stack_ctrl_t * const p_ctrl);

    /** Request LIN Stack to send wake-up signal. Valid for master and slave node.
     *
     * @param[in]   p_ctrl     Control block set in @ref lin_stack_api_t::open call for this instance.
     */
    fsp_err_t (* wake)(lin_stack_ctrl_t * const p_ctrl);

    /**
     * Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Pointer to the LIN Stack control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_working_memory         Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(lin_stack_ctrl_t * const p_api_ctrl, void (* p_callback)(lin_stack_callback_args_t *),
                              void * const p_context, lin_stack_callback_args_t * const p_callback_memory);
} lin_stack_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_lin_stack_instance
{
    lin_stack_ctrl_t      * p_ctrl;    ///< Pointer to the control structure for this instance
    lin_stack_cfg_t const * p_cfg;     ///< Pointer to the configuration structure for this instance
    lin_stack_api_t const * p_api;     ///< Pointer to the API structure for this instance
} lin_stack_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup LIN_STACK_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif
