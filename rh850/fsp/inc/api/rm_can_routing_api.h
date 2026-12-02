/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @defgroup CAN_ROUTING_API CAN Routing Interface
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @brief Interface for CAN routing middleware.
 *
 * @section CAN_ROUTING_INTERFACE_SUMMARY Summary
 * The CAN Routing driver provides common APIs for CAN Routing middlewares.
 * CAN Routing interface supports the following features
 * - Configuring and generating the routing table.
 * - Controlling dependent CAN interfaces for reading and writing with multiple dependencies.
 * - Supporting callback functions with event code returns.
 * @{
 **********************************************************************************************************************/
#ifndef RM_CAN_ROUTING_API_H
#define RM_CAN_ROUTING_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_can_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define BSP_FEATURE_CAN_ROUTING_MAX_INST    (8)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CAN drivers mask */
typedef enum e_can_routing_mask
{
    CAN_ROUTING_MASK_DRIVER_0 = (1UL << 0), ///< CAN Routing Driver 0 mask
    CAN_ROUTING_MASK_DRIVER_1 = (1UL << 1), ///< CAN Routing Driver 1 mask
    CAN_ROUTING_MASK_DRIVER_2 = (1UL << 2), ///< CAN Routing Driver 2 mask
    CAN_ROUTING_MASK_DRIVER_3 = (1UL << 3), ///< CAN Routing Driver 3 mask
    CAN_ROUTING_MASK_DRIVER_4 = (1UL << 4), ///< CAN Routing Driver 4 mask
    CAN_ROUTING_MASK_DRIVER_5 = (1UL << 5), ///< CAN Routing Driver 5 mask
    CAN_ROUTING_MASK_DRIVER_6 = (1UL << 6), ///< CAN Routing Driver 6 mask
    CAN_ROUTING_MASK_DRIVER_7 = (1UL << 7), ///< CAN Routing Driver 7 mask

    CAN_ROUTING_MASK_ALL = UINT16_MAX,      ///< CAN Routing All Driver
} can_routing_mask_t;

/** CAN routing current status */
typedef struct st_can_routing_info
{
    uint32_t status[BSP_FEATURE_CAN_ROUTING_MAX_INST];               ///< Useful information from the CAN status register.
    uint8_t  error_count_transmit[BSP_FEATURE_CAN_ROUTING_MAX_INST]; ///< Transmit error count.
    uint8_t  error_count_receive[BSP_FEATURE_CAN_ROUTING_MAX_INST];  ///< Receive error count.
    uint32_t error_code[BSP_FEATURE_CAN_ROUTING_MAX_INST];           ///< Error code, cleared after reading.
} can_routing_info_t;

/** CAN Routing callback argument */
typedef struct st_can_routing_callback_args
{
    uint32_t     driver;               ///< CAN Driver that triggers the event
    can_event_t  event;                ///< CAN Driver event
    uint32_t     error;                ///< CAN Driver error
    can_buffer_t buffer;               ///< CAN Driver buffer
    void       * p_context;            ///< Context provided to user during callback.
} can_routing_callback_args_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls. */
typedef void can_routing_ctrl_t;

/** Configuration parameters. */
typedef struct st_can_routing_cfg
{
    void const * p_extend;                                     ///< Placeholder for user extension.

    /* Configuration for CAN Routing Event processing */
    void (* p_callback)(can_routing_callback_args_t * p_args); ///< Pointer to callback function
    void * p_context;                                          ///< User defined callback context.
} can_routing_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_can_routing_api
{
    /** Initialize the CAN routing module.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     * @param[in]       p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(can_routing_ctrl_t * const p_ctrl, can_routing_cfg_t const * const p_cfg);

    /** Close the CAN routing module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(can_routing_ctrl_t * const p_ctrl);

    /** Write function to specific drivers
     *
     * @param[in]   p_ctrl              Pointer to the CAN control block.
     * @param[in]   driver_mask         Mask of selected driver to write.
     * @param[in]   buffer_number       Buffer number (mailbox or message buffer) to write to.
     * @param[in]   p_frame             Pointer for frame of CAN ID, DLC, data and frame type to write.
     */
    fsp_err_t (* write)(can_routing_ctrl_t * const p_ctrl, can_routing_mask_t driver_mask, uint32_t buffer_number,
                        can_frame_t * const p_frame);

    /** Read function from specific driver.
     *
     * @param[in]   p_ctrl          Pointer to the CAN control block.
     * @param[in]   driver          Selected driver to read. Only the lowest driver in mask is read.
     * @param[in]   buffer_number   Message buffer (number) to read from.
     * @param[in]   p_frame         Pointer to store the CAN ID, DLC, data and frame type.
     */
    fsp_err_t (* read)(can_ctrl_t * const p_ctrl, can_routing_mask_t driver, uint32_t buffer_number,
                       can_frame_t * const p_frame);

    /** Mode Transition function for CAN device
     *
     * @param[in]   p_ctrl               Pointer to the control block.
     * @param[in]   driver_mask          Mask of wanted driver to change.
     * @param[in]   operation_mode       CAN operation state.
     * @param[in]   test_mode            CAN test state.
     */
    fsp_err_t (* modeTransition)(can_routing_ctrl_t * const p_ctrl, can_routing_mask_t driver_mask,
                                 can_operation_mode_t operation_mode, can_test_mode_t test_mode);

    /** Get the CAN control status.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_info       Pointer to get the CAN control status
     */
    fsp_err_t (* infoGet)(can_routing_ctrl_t * const p_ctrl, can_routing_info_t * const p_info);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Control block set in @ref can_routing_api_t::open call.
     * @param[in]   p_callback               Callback function to register
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(can_routing_ctrl_t * const p_ctrl, void (* p_callback)(can_routing_callback_args_t *),
                              void * const p_context, can_routing_callback_args_t * const p_callback_memory);
} can_routing_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_can_routing_instance
{
    can_routing_ctrl_t      * p_ctrl;  ///< Pointer to the control structure for this instance
    can_routing_cfg_t const * p_cfg;   ///< Pointer to the configuration structure for this instance
    can_routing_api_t const * p_api;   ///< Pointer to the API structure for this instance
} can_routing_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_CAN_ROUTING_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup CAN_ROUTING_API)
 **********************************************************************************************************************/
