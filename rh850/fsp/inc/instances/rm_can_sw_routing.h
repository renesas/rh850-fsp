/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CAN_SW_ROUTING
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_CAN_SW_ROUTING_H            /* PRQA S 1710 # Advisory D-4.5 */
#define RM_CAN_SW_ROUTING_H            /* PRQA S 1710 # Advisory D-4.5 */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_can_routing_api.h"

#include "rm_can_sw_routing_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define CAN_SW_ROUTING_MAX_DRIVER          (8UL)
#define CAN_SW_ROUTING_MAX_RULE            (255UL)        /* PRQA S 1534 # Advisory R-2.5 */

/** CAN ID modes */
#define CAN_SW_ROUTING_ID_STANDARD_MASK    (0x7FFU)       ///< Standard IDs Mask of 11 bits used.
#define CAN_SW_ROUTING_ID_EXTENDED_MASK    (0x1FFFFFFFUL) ///< Extended IDs Mask of 29 bits used.
extern const can_routing_api_t g_can_routing_on_can_sw_routing;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CAN Frame format */
typedef enum e_can_sw_routing_can_format                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    CAN_SW_ROUTING_CAN_FORMAT_CC,                                        ///< Classical CAN Frame
    CAN_SW_ROUTING_CAN_FORMAT_FD,                                        ///< CAN-FD Frame without BRS enabled
    CAN_SW_ROUTING_CAN_FORMAT_FD_BRS,                                    ///< CAN-FD Frame with BRS enabled
    CAN_SW_ROUTING_CAN_FORMAT_XL,                                        ///< CAN-XL Frame without SEC enabled
    CAN_SW_ROUTING_CAN_FORMAT_XL_SEC,                                    ///< CAN-XL Frame with SEC enabled
} can_sw_routing_can_format_t;

/** SW Routing Entry*/
typedef struct st_can_sw_routing_entry                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t         id;                                                 ///< CAN ID.
    uint32_t         id_mask;                                            ///< CAN ID Mask.
    can_id_mode_t    id_mode;                                            ///< CAN IDE.
    uint32_t         id_mode_mask;                                       ///< CAN IDE Mask.
    can_frame_type_t type;                                               ///< Frame type (RTR)
    uint32_t         type_mask;                                          ///< Frame type mask (RTR)

    uint8_t                     target_driver;                           ///< Target drivers to route.
    can_buffer_t                target_buffer;                           ///< Target buffer to route.
    can_sw_routing_can_format_t frame_format;                            ///< Transmission CAN frame format

    uint8_t  vcid;                                                       ///< Virtual CAN Network ID (VCID). Only used in XL frame
    uint8_t  sdt;                                                        ///< SDU Type (SDT). Only used in XL Frame
    uint32_t accept_field;                                               ///< CANXL Acceptance Field (AF). Only used in XL Frame
} can_sw_routing_entry_t;

/** CAN routing table */
typedef struct st_can_sw_routing_table                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t                * numbers_of_rule;                           ///< Number of CAN Rule
    can_sw_routing_entry_t ** pp_routing_table;                          ///< Pointer to a pointer Routing table
} can_sw_routing_table_t;

/* CAN SW Routing CAN callback context */
typedef struct st_can_sw_routing_can_context                             /* PRQA S 1536 # Advisory R-2.4 */
{
    can_routing_ctrl_t const * p_ctrl;                                   ///< Pointer to CAN instance
    uint32_t driver_index;                                               ///< CAN Driver Index
} can_sw_routing_can_context_t;

/** Extended configurations for can routing */
typedef struct st_can_sw_routing_extended_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    can_instance_t const  ** pp_can;                                     ///< Pointer to a pointer CAN instances
    can_sw_routing_table_t * p_can_table;                                ///< Pointer CAN Receive Rule
    can_frame_t            * p_can_tx_frame;                             ///< Pointer to the memory block store CAN transmit frame buffer
    can_frame_t            * p_can_rx_frame;                             ///< Pointer to the memory block store CAN receive frame buffer
} can_sw_routing_extended_cfg_t;

/** Driver control block. DO NOT INITIALIZE.
 *  Initialization occurs when @ref can_routing_api_t::open is called. */
typedef struct st_can_sw_routing_instance_ctrl                           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                                       ///< Used to determine if the driver is configured
    can_routing_cfg_t const * p_cfg;                                     ///< Pointer of configuration structure

    can_instance_t const      ** pp_can;                                 ///< Pointer to a pointer CAN instances
    can_sw_routing_table_t     * p_can_table;                            ///< Pointer to CAN routing table
    can_frame_t                * p_can_tx_frame;                         ///< Pointer to CAN transmit frame buffer
    can_frame_t                * p_can_rx_frame;                         ///< Pointer to CAN receive buffer frame
    can_sw_routing_can_context_t can_context[CAN_SW_ROUTING_MAX_DRIVER]; ///< CAN callback context

/* PRQA S 1336 ++ # DP_MSR_R-8.2_UC1 */
    void (* p_callback)(can_routing_callback_args_t *);                  // Pointer to callback

/* PRQA S 1336 -- */
    can_routing_callback_args_t * p_callback_memory;                     // Pointer to optional callback argument memory
    void * p_context;                                                    // Pointer to context to be passed into callback function
} can_sw_routing_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_Open(can_routing_ctrl_t * const p_api_ctrl, can_routing_cfg_t const * const p_cfg);

fsp_err_t RM_CAN_SW_ROUTING_Close(can_routing_ctrl_t * const p_api_ctrl);

fsp_err_t RM_CAN_SW_ROUTING_Write(can_routing_ctrl_t * const p_api_ctrl,
                                  can_routing_mask_t         driver_mask,
                                  uint32_t                   buffer_number,
                                  can_frame_t * const        p_frame);

fsp_err_t RM_CAN_SW_ROUTING_Read(can_routing_ctrl_t * const p_api_ctrl,
                                 can_routing_mask_t         driver,
                                 uint32_t                   buffer_number,
                                 can_frame_t * const        p_frame);

fsp_err_t RM_CAN_SW_ROUTING_ModeTransition(can_routing_ctrl_t * const p_api_ctrl,
                                           can_routing_mask_t         driver_mask,
                                           can_operation_mode_t       operation_mode,
                                           can_test_mode_t            test_mode);

fsp_err_t RM_CAN_SW_ROUTING_InfoGet(can_routing_ctrl_t * const p_api_ctrl, can_routing_info_t * const p_info);

fsp_err_t RM_CAN_SW_ROUTING_CallbackSet(can_routing_ctrl_t * const          p_api_ctrl,
                                        void (                            * p_callback)(can_routing_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                        void * const                        p_context,
                                        can_routing_callback_args_t * const p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_CAN_SW_ROUTING_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup CAN_SW_ROUTING)
 **********************************************************************************************************************/
