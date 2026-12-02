/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CANFD_HW_ROUTING
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
#ifndef RM_CANFD_HW_ROUTING_H
#define RM_CANFD_HW_ROUTING_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_can_routing_api.h"

#include "rm_canfd_hw_routing_cfg.h"
#include "r_canfd.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define CANFD_HW_ROUTING_MAX_DRIVER    (8UL)

extern const can_routing_api_t g_can_routing_on_canfd_hw_routing;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Extended configurations for can routing */
typedef struct st_canfd_hw_routing_extended_cfg                /* PRQA S 1536 # Advisory R-2.4 */
{
    can_instance_t const * p_can[CANFD_HW_ROUTING_MAX_DRIVER]; ///< Array pointer to can instances
} canfd_hw_routing_extended_cfg_t;

/** Channel control block. DO NOT INITIALIZE.
 *  Initialization occurs when @ref can_routing_api_t::open is called. */
typedef struct st_canfd_hw_routing_instance_ctrl               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                             ///< Used to determine if the channel is configured
    can_routing_cfg_t const * p_cfg;                           ///< Pointer of configuration structure

    can_instance_t * p_can[CANFD_HW_ROUTING_MAX_DRIVER];       ///< Array pointer to can instances

    /* PRQA S 1336 ++ # DP_MSR_R-8.2_UC1 */
    void (* p_callback)(can_routing_callback_args_t *);        // Pointer to callback

    /* PRQA S 1336 -- */
    can_routing_callback_args_t * p_callback_memory;           // Pointer to optional callback argument memory
    void * p_context;                                          // Pointer to context to be passed into callback function
} canfd_hw_routing_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

fsp_err_t RM_CANFD_HW_ROUTING_Open(can_routing_ctrl_t * const p_api_ctrl, can_routing_cfg_t const * const p_cfg);

fsp_err_t RM_CANFD_HW_ROUTING_Close(can_routing_ctrl_t * const p_api_ctrl);

fsp_err_t RM_CANFD_HW_ROUTING_Write(can_routing_ctrl_t * const p_api_ctrl,
                                    can_routing_mask_t         driver_mask,
                                    uint32_t                   buffer_number,
                                    can_frame_t * const        p_frame);

fsp_err_t RM_CANFD_HW_ROUTING_Read(can_routing_ctrl_t * const p_api_ctrl,
                                   can_routing_mask_t         driver,
                                   uint32_t                   buffer_number,
                                   can_frame_t * const        p_frame);

fsp_err_t RM_CANFD_HW_ROUTING_ModeTransition(can_routing_ctrl_t * const p_api_ctrl,
                                             can_routing_mask_t         driver_mask,
                                             can_operation_mode_t       operation_mode,
                                             can_test_mode_t            test_mode);

fsp_err_t RM_CANFD_HW_ROUTING_InfoGet(can_routing_ctrl_t * const p_api_ctrl, can_routing_info_t * const p_info);

fsp_err_t RM_CANFD_HW_ROUTING_CallbackSet(can_routing_ctrl_t * const p_api_ctrl,
                                          void (                   * p_callback)(can_routing_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                          void * const                        p_context,
                                          can_routing_callback_args_t * const p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_CANFD_HW_ROUTING_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup CANFD_HW_ROUTING)
 **********************************************************************************************************************/
