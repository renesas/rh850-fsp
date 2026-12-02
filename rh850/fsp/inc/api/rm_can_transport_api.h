/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @defgroup CAN_TRANSPORT_API CAN Transport Interface
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @brief Interface for CAN transport middleware.
 *
 * @section CAN_TRANSPORT_INTERFACE_SUMMARY Summary
 * The CAN Transport driver provides common APIs for CAN Transport middlewares.
 * CAN Transport interface supports following features:
 * - Configuring and managing CAN transport connections.
 * - Handling segmented frame transmission and reception.
 * - Supporting callback functions with event code returns.
 * @{
 **********************************************************************************************************************/

#ifndef RM_CAN_TRANSPORT_API_H
#define RM_CAN_TRANSPORT_API_H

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

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Control block.  Allocate an instance specific control block to pass into the API calls. */
typedef void can_transport_ctrl_t;

/** CAN Connection Status */
typedef enum e_can_transport_connection_status
{
    CAN_TRANSPORT_CONNECTION_STATUS_DISABLE = 0U, ///< Connection disabled
    CAN_TRANSPORT_CONNECTION_STATUS_ENABLE  = 1U, ///< Connection enabled
} can_transport_connection_status_t;

/** CAN Connection Communication Type */
typedef enum e_can_transport_comm_type
{
    CAN_TRANSPORT_COMM_TYPE_PHYSICAL   = 0U, ///< Physical communication
    CAN_TRANSPORT_COMM_TYPE_FUNCTIONAL = 1U, ///< Functional communication
} can_transport_comm_type_t;

/** CAN Connection Direction */
typedef enum e_can_transport_direction
{
    CAN_TRANSPORT_DIRECTION_TX    = 0U, ///< Transmit only
    CAN_TRANSPORT_DIRECTION_RX    = 1U, ///< Receive only
    CAN_TRANSPORT_DIRECTION_BIDIR = 2U, ///< Bidirectional
} can_transport_direction_t;

/** CAN Connection Addressing Mode */
typedef enum e_can_transport_addr_mode
{
    CAN_TRANSPORT_ADDR_MODE_NORMAL       = 0U, ///< Normal addressing
    CAN_TRANSPORT_ADDR_MODE_NORMAL_FIXED = 1U, ///< Normal Fixed addressing
    CAN_TRANSPORT_ADDR_MODE_EXTENDED     = 2U, ///< Extended addressing
    CAN_TRANSPORT_ADDR_MODE_MIXED        = 3U, ///< Mixed addressing
} can_transport_addr_mode_t;

/** CAN Transport use Extended CAN ID */
typedef enum e_can_transport_extend_can_id
{
    CAN_TRANSPORT_EXTEND_CAN_ID_DISABLED = 0U, ///< Extended CAN ID disabled
    CAN_TRANSPORT_EXTEND_CAN_ID_ENABLED  = 1U, ///< Extended CAN ID enabled
} can_transport_extend_can_id_t;

/** CAN Connection Accept Functional Request */
typedef enum e_can_transport_accept_functional
{
    CAN_TRANSPORT_ACCEPT_FUNCTIONAL_DISABLED = 0U, ///< Functional requests rejected
    CAN_TRANSPORT_ACCEPT_FUNCTIONAL_ENABLED  = 1U, ///< Functional requests accepted
} can_transport_accept_functional_t;

/** CAN Connection Reject Unexpected CAN ID */
typedef enum e_can_transport_reject_unexpected_id
{
    CAN_TRANSPORT_REJECT_UNEXPECTED_ID_DISABLED = 0U, ///< Unexpected CAN ID rejection disabled
    CAN_TRANSPORT_REJECT_UNEXPECTED_ID_ENABLED  = 1U, ///< Unexpected CAN ID rejection enabled
} can_transport_reject_unexpected_id_t;

/** Timeout Unit */
typedef enum e_can_transport_timeout_unit
{
    CAN_TRANSPORT_TIMEOUT_UNIT_MS   = 0U, ///< Milliseconds
    CAN_TRANSPORT_TIMEOUT_UNIT_TICK = 1U, ///< System ticks
} can_transport_timeout_unit_t;

/** CAN Connection Buffer Allocation Type */
typedef enum e_can_transport_rx_mode
{
    CAN_TRANSPORT_RX_MODE_STREAMING     = 0U, ///< Streaming mode
    CAN_TRANSPORT_RX_MODE_NON_STREAMING = 1U, ///< Non-streaming mode
} can_transport_rx_mode_t;

/** CAN Connection Allow Buffer Overwrite */
typedef enum e_can_transport_buffer_overwrite
{
    CAN_TRANSPORT_BUFFER_OVERWRITE_DISABLED = 0U, ///< Buffer overwrite disabled
    CAN_TRANSPORT_BUFFER_OVERWRITE_ENABLED  = 1U, ///< Buffer overwrite enabled
} can_transport_buffer_overwrite_t;

/** CAN Transport event code */
typedef enum e_can_transport_event
{
    CAN_TRANSPORT_EVENT_TX_COMPLETE = 0x000000U, ///< CAN Transport Transmit complete
    CAN_TRANSPORT_EVENT_RX_COMPLETE = 0x000001U, ///< CAN Transport Receive complete
    CAN_TRANSPORT_EVENT_ERROR       = 0x000002U, ///< CAN Transport Error detect
    CAN_TRANSPORT_EVENT_TIMEOUT     = 0x000004U, ///< CAN Transport Timeout event
    CAN_TRANSPORT_EVENT_SEQ_ERROR   = 0x000008U, ///< CAN Transport Sequence Error
} can_transport_event_t;

/** CAN Transport error code */
typedef enum e_can_transport_err
{
    CAN_TRANSPORT_ERR_NONE           = 0x000000U, ///< CAN Transport No Error
    CAN_TRANSPORT_ERR_PARAM          = 0x000001U, ///< CAN Transport Parameter Error
    CAN_TRANSPORT_ERR_OVERFLOW       = 0x000002U, ///< CAN Transport Overflow
    CAN_TRANSPORT_ERR_SEQ            = 0x000004U, ///< CAN Transport Sequence Error
    CAN_TRANSPORT_ERR_FC_OVFL        = 0x000008U, ///< CAN Transport FC Overflow
    CAN_TRANSPORT_ERR_BUSY           = 0x000010U, ///< CAN Transport Busy Connection
    CAN_TRANSPORT_ERR_WFT_OVERRUN    = 0x000020U, ///< CAN Transport Exceeded maximum FlowControl WAIT frames
    CAN_TRANSPORT_ERR_INVALID_FS     = 0x000040U, ///< CAN Transport Invalid or unknown Flow Status
    CAN_TRANSPORT_ERR_UNEXPECTED_PDU = 0x000080U, ///< CAN Transport Unexpected PDU
    CAN_TRANSPORT_ERR_N_AR_TIMEOUT   = 0x000100U, ///< CAN Transport Receiver side transmission timeout
    CAN_TRANSPORT_ERR_N_AS_TIMEOUT   = 0x000200U, ///< CAN Transport Sender side transmission timeout
    CAN_TRANSPORT_ERR_N_BS_TIMEOUT   = 0x000400U, ///< CAN Transport Waiting for FlowControl frame timeout
    CAN_TRANSPORT_ERR_N_CR_TIMEOUT   = 0x000800U, ///< CAN Transport Waiting for ConsecutiveFrame timeout
} can_transport_err_t;

/** CAN Transport operation mode */
typedef enum e_can_transport_mode
{
    CAN_TRANSPORT_MODE_IDLE   = 0U,    ///< CAN Transport Idle Mode
    CAN_TRANSPORT_MODE_ACTIVE = 1U,    ///< CAN Transport Active Mode
} can_transport_mode_t;

/* Can Transport callback argument*/
typedef struct st_can_transport_callback_args
{
    void const          * p_context;     ///< Context provided to user during callback.
    can_transport_event_t event;         ///< CAN Transport event
    can_transport_err_t   error;         ///< CAN Transport error
    uint8_t               connection_id; ///< CAN Connection ID that triggered the event
} can_transport_callback_args_t;

typedef struct st_can_transport_node_addr
{
    uint8_t source_addr;               ///< Source addressing of the connection
    uint8_t target_addr;               ///< Target addressing of the connection
    uint8_t address_extension;         ///< Addressing extension of the connection
} can_transport_node_addr_t;

/** CAN Transport driver configuration structure */
typedef struct st_can_transport_driver_cfg
{
    can_instance_t const * p_can_instance; ///< Pointer to CAN driver instance(s)
    can_frame_format_t     can_type;       ///< CAN frame type
    uint8_t                max_dlc;        ///< Maximum DLC supported
} can_transport_driver_cfg_t;

/** CAN Transport connection configuration structure */
typedef struct st_can_transport_connection_cfg
{
    uint8_t * p_rx_alloc;                                   ///< RX memory allocation
    bool (* p_rx_ready)(uint8_t connection_id);             ///< Optional consumer-ready query; NULL = always ready

    uint32_t max_payload_len;                               ///< Max payload length
    uint32_t rx_can_id;                                     ///< RX CAN ID
    uint32_t tx_can_id;                                     ///< TX CAN ID
    uint32_t fc_rx_id;                                      ///< Flow Control CAN ID
    uint32_t fc_tx_id;                                      ///< Flow Control CAN ID
    uint32_t rx_buf_size;                                   ///< RX buffer size

    can_transport_connection_status_t    enable;            ///< Enable/disable connection
    can_transport_comm_type_t            comm_type;         ///< Communication type
    can_transport_direction_t            direction;         ///< RX/TX direction
    can_transport_addr_mode_t            addr_mode;         ///< Addressing mode
    can_transport_extend_can_id_t        use_ext_can_id;    ///< Use extended CAN ID
    can_transport_accept_functional_t    accept_functional; ///< Accept functional addressing
    can_transport_reject_unexpected_id_t reject_unexpected; ///< Reject unexpected frame
    can_transport_timeout_unit_t         t_unit;            ///< Time unit (ms/tick)
    can_buffer_t                     tx_buf;                ///< TX buffer index
    can_transport_rx_mode_t          rx_buf_mode;           ///< RX mode (normal/stream)
    can_transport_buffer_overwrite_t allow_overwrite;       ///< Allow buffer overwrite

    uint16_t n_as;                                          ///< Timeout N_As
    uint16_t n_ar;                                          ///< Timeout N_Ar
    uint16_t n_bs;                                          ///< Timeout N_Bs
    uint16_t n_cr;                                          ///< Timeout N_Cr
    uint16_t n_br;                                          ///< N_Br: FC.WAIT poll/retry timeout

    uint8_t connection_id;                                  ///< Logical connection ID
    uint8_t bs;                                             ///< Block Size
    uint8_t stmin;                                          ///< STmin value
    uint8_t n_wftmax;                                       ///< Max consecutive FC.WAIT frames
    can_transport_node_addr_t tx_side;                      ///< Addressing configuration of TX Side
    can_transport_node_addr_t rx_side;                      ///< Addressing configuration of RX Side
} can_transport_connection_cfg_t;

/** Configuration parameters. */
typedef struct st_can_transport_cfg
{
    void const * p_extend;                                       ///< Placeholder for user extension.

    /* Configuration for CAN Transport Event processing */
    void (* p_callback)(can_transport_callback_args_t * p_args); ///< Pointer to callback function
    void * p_context;                                            ///< User defined callback context.
} can_transport_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_can_transport_api
{
    /** Initialize CAN Transport module.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     * @param[in]       p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(can_transport_ctrl_t * const p_ctrl, can_transport_cfg_t const * const p_cfg);

    /** Close CAN Transport module and stop transfer.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(can_transport_ctrl_t * const p_ctrl);

    /** Write function to specific drivers
     *
     * @param[in]   p_ctrl              Pointer to the CAN control block.
     * @param[in]   connection_id       Selected Connection ID to write.
     * @param[in]   p_data              Buffer data to transfer.
     * @param[in]   length              Data length of data.
     */
    fsp_err_t (* write)(can_transport_ctrl_t * const p_ctrl, uint8_t connection_id, uint8_t * p_data, uint32_t length);

    /** Read function to specific drivers
     *
     * @param[in]   p_ctrl              Pointer to the CAN control block.
     * @param[in]   connection_id       Selected connection ID for reception.
     * @param[out]  p_buf               Buffer data.
     * @param[out]  p_length            Data length of data.
     */
    fsp_err_t (* read)(can_transport_ctrl_t * const p_ctrl, uint8_t connection_id, uint8_t * p_buf,
                       uint32_t * p_length);

    /** Register connection function to specific drivers
     *
     * @param[in]   p_ctrl              Pointer to the CAN control block.
     * @param[in]   connection_id       Selected Connection ID to write.
     * @param[in]   p_connection_cfg    Pointer to connection configuration.
     */
    fsp_err_t (* registerConnection)(can_transport_ctrl_t * const p_ctrl, uint8_t connection_id,
                                     can_transport_connection_cfg_t * p_connection_cfg);

    /** Mode Transition function for CAN device
     *
     * @param[in]   p_ctrl               Pointer to the control block.
     * @param[in]   operation_mode       CAN operation state.
     * @param[in]   test_mode            CAN test state.
     */
    fsp_err_t (* modeTransition)(can_transport_ctrl_t * const p_ctrl, can_operation_mode_t operation_mode,
                                 can_test_mode_t test_mode);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Control block set in @ref can_transport_api_t::open call.
     * @param[in]   p_callback               Callback function to register
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(can_transport_ctrl_t * const p_ctrl, void (* p_callback)(can_transport_callback_args_t *),
                              void const * p_context, can_transport_callback_args_t * p_callback_memory);

    /** Specify main function to waiting to transport data.
     *
     * @param[in]   p_ctrl                   Control block set in @ref can_transport_api_t::open call.
     */
    void (* mainFunction)(can_transport_ctrl_t * const p_ctrl);
} can_transport_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_can_transport_instance
{
    can_transport_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    can_transport_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    can_transport_api_t const * p_api;  ///< Pointer to the API structure for this instance
} can_transport_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end defgroup CAN_TRANSPORT_API)
 **********************************************************************************************************************/

#endif                                 /* RM_CAN_TRANSPORT_API_H */
