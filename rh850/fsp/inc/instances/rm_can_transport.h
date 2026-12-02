/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CAN_TRANSPORT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_CAN_TRANSPORT_H             /* PRQA S 1710 # Advisory D-4.5 */
#define RM_CAN_TRANSPORT_H             /* PRQA S 1710 # Advisory D-4.5 */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

#include "rm_can_transport_api.h"

#include "rm_can_transport_cfg.h"

#include "r_canfd.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Half Duplex Mode */
typedef enum e_can_transport_half_duplex_mode    /* PRQA S 1536 # Advisory R-2.4 */
{
    CAN_TRANSPORT_HALF_DUPLEX_MODE_DISABLE = 0U, ///< Half-duplex disabled
    CAN_TRANSPORT_HALF_DUPLEX_MODE_ENABLE  = 1U, ///< Half-duplex enabled
} can_transport_half_duplex_mode_t;

/**CAN Transport Frame Type */
typedef enum e_can_transport_frame_type          /* PRQA S 1536 # Advisory R-2.4 */
{
    CAN_TRANSPORT_FRAME_TYPE_SF      = 0U,       ///< Single Frame
    CAN_TRANSPORT_FRAME_TYPE_FF      = 1U,       ///< First Frame
    CAN_TRANSPORT_FRAME_TYPE_CF      = 2U,       ///< Consecutive Frame
    CAN_TRANSPORT_FRAME_TYPE_FC      = 3U,       ///< Flow Control Frame
    CAN_TRANSPORT_FRAME_TYPE_INVALID = 4U,       ///< Invalid frame type
} can_transport_frame_type_t;

/**CAN Transport Transmission State */
typedef enum e_can_transport_tx_state            /* PRQA S 1536 # Advisory R-2.4 */
{
    CAN_TRANSPORT_TX_STATE_IDLE    = 0U,         ///< Idle
    CAN_TRANSPORT_TX_STATE_SF_SENT = 1U,         ///< Single Frame sent
    CAN_TRANSPORT_TX_STATE_FF_SENT = 2U,         ///< First Frame sent
    CAN_TRANSPORT_TX_STATE_WAIT_FC = 3U,         ///< Waiting for Flow Control
    CAN_TRANSPORT_TX_STATE_SEND_CF = 4U,         ///< Sending Consecutive Frames
    CAN_TRANSPORT_TX_STATE_DONE    = 5U,         ///< Transmission complete
    CAN_TRANSPORT_TX_STATE_ABORT   = 6U,         ///< Transmission aborted
} can_transport_tx_state_t;

/**CAN Transport Reception State */
typedef enum e_can_transport_rx_state            /* PRQA S 1536 # Advisory R-2.4 */
{
    CAN_TRANSPORT_RX_STATE_IDLE       = 0U,      ///< Idle
    CAN_TRANSPORT_RX_STATE_RECV_CF    = 1U,      ///< Receiving Consecutive Frames
    CAN_TRANSPORT_RX_STATE_DONE       = 2U,      ///< Reception complete
    CAN_TRANSPORT_RX_STATE_ABORT      = 3U,      ///< Reception aborted
    CAN_TRANSPORT_RX_STATE_WAIT_FC_TX = 4U,      ///< Waiting to send Flow Control
    CAN_TRANSPORT_RX_STATE_WAIT_FC    = 5U,      ///< Waiting for Flow Control
} can_transport_rx_state_t;

/** CAN Transport TX session structure **/
typedef struct st_can_transport_tx_session       /* PRQA S 1536 # Advisory R-2.4 */
{
/* PRQA S 1710 ++ # Advisory D-4.5 */
    /* Pointers (largest alignment) */
    uint8_t const * p_buf;                       ///< Pointer to TX data buffer (USData)

/* PRQA S 1710 -- */

    /* 4-byte members (enums + uint32_t) */
    uint32_t                 tx_id;        ///< CAN ID used for transmission
    uint32_t                 fc_rx_id;     ///< CAN ID used to receive Flow Control
    can_frame_format_t       can_type;     ///< CAN frame type
    can_buffer_t             tx_buf;       ///< CAN TX buffer index
    uint32_t                 total_len;    ///< Total payload length
    uint32_t                 offset;       ///< Current offset in TX buffer
    can_transport_tx_state_t state;        ///< TX state machine state

    /* 2-byte members */
    uint16_t n_as_tks;                     ///< N_As timeout in ticks
    uint16_t n_bs_tks;                     ///< N_Bs timeout in ticks
    uint16_t n_as_cnt;                     ///< N_As runtime counter
    uint16_t n_bs_cnt;                     ///< N_Bs runtime counter
    uint16_t stmin_cnt;                    ///< STmin runtime counter

    /* 1-byte members */
    uint8_t max_dlc;                       ///< Maximum CAN DLC supported (8/64)
    uint8_t bs;                            ///< Block Size
    uint8_t stmin;                         ///< STmin to apply between CFs, ISO 15765-2 encoded (from the last FC)
    uint8_t sn;                            ///< Sequence Number for CF
    uint8_t bs_cnt;                        ///< Block counter
    uint8_t waiting_fc;                    ///< Waiting state
} can_transport_tx_session_t;

/** CAN Transport RX session structure */
typedef struct st_can_transport_rx_session /* PRQA S 1536 # Advisory R-2.4 */
{
/* PRQA S 1710 ++ # Advisory D-4.5 */
    /* Pointers (largest alignment) */
    uint8_t * p_buf;                       ///< RX buffer pointer

/* PRQA S 1710 -- */

    /* 4-byte members (enums + uint32_t) */
    uint32_t                 rx_id;                       ///< CAN ID used for reception
    uint32_t                 fc_tx_id;                    ///< CAN ID used to send Flow Control
    can_frame_format_t       can_type;                    ///< CAN frame type
    uint32_t                 buf_size;                    ///< RX buffer size
    can_transport_rx_mode_t  rx_buf_mode;                 ///< RX buffer mode
    uint32_t                 total_len;                   ///< Total expected length
    uint32_t                 offset;                      ///< Current offset received
    uint32_t                 pre_offset;                  ///< Before offset received
    can_transport_rx_state_t state;                       ///< RX state machine state

    /* 2-byte members */
    uint16_t n_ar_tks;                                    ///< N_Ar timeout in ticks
    uint16_t n_ar_cnt;                                    ///< N_Ar runtime counter
    uint16_t n_cr_tks;                                    ///< N_Cr timeout in ticks
    uint16_t n_cr_cnt;                                    ///< N_Cr runtime counter
    uint16_t n_br_tks;                                    ///< N_Br (FC.WAIT poll) timeout in ticks
    uint16_t n_br_cnt;                                    ///< N_Br runtime counter

    /* 1-byte members */
    uint8_t max_dlc;                                      ///< Maximum CAN DLC supported
    uint8_t rx_dl;                                        ///< RX_DL derived from the First Frame CAN_DL
    uint8_t bs;                                           ///< Block Size
    uint8_t stmin;                                        ///< STmin announced in sent FC frames, ISO 15765-2 encoded
    uint8_t expected_sn;                                  ///< Expected Sequence Number
    uint8_t bs_cnt;                                       ///< Received block counter
    uint8_t wft_cnt;                                      ///< Waiting frame counter
    uint8_t pending_fc_fs;                                ///< Pending Flow Control Status
} can_transport_rx_session_t;

typedef struct st_can_transport_connection_table          /* PRQA S 1536 # Advisory R-2.4 */
{
    can_transport_connection_cfg_t * p_connections;       ///< Pointer to connection configuration
    uint8_t num_connection;                               ///< Number of connection
} can_transport_connection_table_t;

/** CAN Transport extended configuration */
typedef struct st_can_transport_extended_cfg              /* PRQA S 1536 # Advisory R-2.4 */
{
    can_transport_driver_cfg_t const * p_drivers;         ///< Driver config table
    can_transport_connection_table_t * p_connections_cfg; ///< Pointer to connection table

    uint8_t tick_period_ms;                               ///< Period for mainFunction (ms)
    can_transport_half_duplex_mode_t half_duplex;         ///< Half-duplex mode enable
    can_transport_tx_session_t     * p_tx_session;        ///< Pointer to TX sessions
    can_transport_rx_session_t     * p_rx_session;        ///< Pointer to RX sessions
    can_frame_t * p_can_tx_frame;                         ///< Pointer to TX frame
    can_frame_t * p_can_rx_frame;                         ///< Pointer to RX frame
} can_transport_extended_cfg_t;

/**  CAN Transport instance control structure */
typedef struct st_can_transport_instance_ctrl             /* PRQA S 1536 # Advisory R-2.4 */
{
    can_transport_cfg_t const * p_cfg;                    ///< Pointer of configuration structure
    can_instance_t const      * p_can;                    ///< CAN drivers control block

    /* PRQA S 1336 ++ # DP_MSR_R-8.2_UC1 */
    void (* p_callback)(can_transport_callback_args_t *); ///< Pointer to callback

    /* PRQA S 1336 -- */
    void const * p_context;                               ///< Pointer to context to be passed into callback function
    can_transport_callback_args_t * p_callback_memory;    ///< Pointer to optional callback argument memory

    can_transport_tx_session_t       * p_tx_session;      ///< Pointer to TX sessions
    can_transport_rx_session_t       * p_rx_session;      ///< Pointer to RX sessions
    can_frame_t                      * p_can_tx_frame;    ///< Pointer to TX frame
    can_frame_t                      * p_can_rx_frame;    ///< Pointer to RX frame
    can_transport_connection_table_t * p_connections_cfg; ///< Pointer to connection table
    uint32_t             open;                            ///< Used to determine if the channel is configured
    can_transport_mode_t mode;                            ///< Current mode
} can_transport_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

extern can_transport_api_t const g_can_transport_on_can_transport;

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_Open(can_transport_ctrl_t * const p_api_ctrl, can_transport_cfg_t const * const p_cfg);
fsp_err_t RM_CAN_TRANSPORT_Close(can_transport_ctrl_t * const p_api_ctrl);
fsp_err_t RM_CAN_TRANSPORT_Write(can_transport_ctrl_t * const p_api_ctrl,
                                 uint8_t                      connection_id,
                                 uint8_t                    * p_data,
                                 uint32_t                     length);
fsp_err_t RM_CAN_TRANSPORT_Read(can_transport_ctrl_t * const p_api_ctrl,
                                uint8_t                      connection_id,
                                uint8_t                    * p_buf, /* PRQA S 1710 # Advisory D-4.5 */
                                uint32_t                   * p_length);

fsp_err_t RM_CAN_TRANSPORT_RegisterConnection(can_transport_ctrl_t * const     p_api_ctrl,
                                              uint8_t                          connection_id,
                                              can_transport_connection_cfg_t * p_connection_cfg);

fsp_err_t RM_CAN_TRANSPORT_ModeTransition(can_transport_ctrl_t * const p_api_ctrl,
                                          can_operation_mode_t         operation_mode,
                                          can_test_mode_t              test_mode);
fsp_err_t RM_CAN_TRANSPORT_CallbackSet(can_transport_ctrl_t * const    p_api_ctrl,
                                       void (                        * p_callback)(can_transport_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                       void const                    * p_context,
                                       can_transport_callback_args_t * p_callback_memory);
void RM_CAN_TRANSPORT_MainFunction(can_transport_ctrl_t * const p_api_ctrl);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_CAN_TRANSPORT_H */

/*******************************************************************************************************************//**
 * @} (end defgroup CAN_TRANSPORT)
 **********************************************************************************************************************/
