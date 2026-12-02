/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CAN_ETH_ROUTING
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
#ifndef RM_CAN_ETH_ROUTING_H
#define RM_CAN_ETH_ROUTING_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_can_eth_routing_api.h"
#include "rm_can_eth_routing_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define CAN_ETH_ROUTING_STREAMID_LEN_WORD    (2)
#define CAN_ETH_ROUTING_CAN_MAX              (8U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** 802.1Q VLAN ID Header */
typedef struct st_can_eth_routing_vlan_header              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t ether_type;                                   ///< 802.1Q Ethernet Type
    uint16_t vlan_id;                                      ///< VLAN ID
} can_eth_routing_vlan_header_t;

/** AVTP(NTSCF) Header Configuration */
typedef struct st_can_eth_routing_ntscf_header             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  sub_type;                                     ///< AVTP NTSCF Subtype
    uint8_t  data_len_msb;                                 ///< MSB of data length
    uint8_t  data_len_lsb;                                 ///< LSB of data length
    uint8_t  seq_num;                                      ///< Sequence number
    uint32_t stream_id[CAN_ETH_ROUTING_STREAMID_LEN_WORD]; ///< 64 bit stream ID
} can_eth_routing_ntscf_header_t;

/** AVTP(TSCF) Header Configuration */
typedef struct st_can_eth_routing_tscf_header              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t sub_type;                                      ///< AVTP TSCF sub type number

    /** Time stamp Valid (1-bit) + reserved (2-bit) + Media clock Restart (1-bit) +
     * version (3-bit) + Stream ID Valid (1-bit) */
    uint8_t tv_mr_ver_sv;

    uint8_t  seq_num;                                      ///< Sequence number
    uint8_t  timestamp_uncertain;                          ///< Timestamp uncertain (1bit)
    uint32_t stream_id[CAN_ETH_ROUTING_STREAMID_LEN_WORD]; ///< 64 bit stream ID
    uint32_t timestamp;                                    ///< TSCF timestamp
    uint32_t reserved;
    uint16_t stream_data_len;                              ///< AVTP payload data length
    uint16_t reserved1;
} can_eth_routing_tscf_header_t;

/** UDP Header Configuration */
typedef struct st_can_eth_routing_udp_header                              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t src_port;                                                    ///< UDP source port
    uint16_t dest_port;                                                   ///< UDP destination port

/* PRQA S 1710 ++ # Advisory D-4.5 */
    uint16_t len;                                                         ///< UDP packet length

/* PRQA S 1710 -- */
    uint16_t check_sum;                                                   ///< UDP packet checksum
} can_eth_routing_udp_header_t;

/** IPv4 Header Configuration */
typedef struct st_can_eth_routing_ipv4_header                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  ver_and_header_len;                                          ///< IPv4 version and header length
    uint8_t  service_type;                                                ///< IPv4 service type
    uint16_t pkt_len;                                                     ///< IPv4 package total len
    uint16_t id;                                                          ///< IPv4 ID
    uint16_t fragment;                                                    ///< IPv4 fragment

/* PRQA S 1710 ++ # Advisory D-4.5 */
    uint8_t ttl;                                                          ///< IP v4 Time to live

/* PRQA S 1710 -- */
    uint8_t  protocol;                                                    ///< IPv4 payload protocol
    uint16_t check_sum;                                                   ///< IPv4 checksum
    uint8_t  src_ip[CAN_ETH_ROUTING_IPV4_LEN_BYTES];                      ///< IPv4 source address
    uint8_t  dest_ip[CAN_ETH_ROUTING_IPV4_LEN_BYTES];                     ///< IPv4 destination address
} can_eth_routing_ipv4_header_t;

/** IPv6 Header Configuration */
typedef struct st_can_eth_routing_ipv6_header                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t ver_class_and_label;                                         ///< IPv6 version, class and label
    uint16_t payload_len;                                                 ///< IPv6 package total len
    uint8_t  next_header;                                                 ///< IPv6 Next header type
    uint8_t  hop_limit;                                                   ///< IPv6 Hop limit
    uint32_t src_ip[CAN_ETH_ROUTING_IPV6_LEN_WORDS];                      ///< IPv6 source address
    uint32_t dest_ip[CAN_ETH_ROUTING_IPV6_LEN_WORDS];                     ///< IPv6 destination address
} can_eth_routing_ipv6_header_t;

/** UDP IPv4 Pseudo header structure */
typedef struct st_can_eth_routing_ipv4_pseudo_header                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  src_ip[CAN_ETH_ROUTING_IPV4_LEN_BYTES];                      ///< IPv4 source address
    uint8_t  dest_ip[CAN_ETH_ROUTING_IPV4_LEN_BYTES];                     ///< IPv4 destination address
    uint8_t  zero;                                                        ///< Padding zero value
    uint8_t  protocol;                                                    ///< IPv4 payload protocol
    uint16_t data_len;                                                    ///< UDP header length
} can_eth_routing_ipv4_pseudo_header_t;

/** IPv6 Pseudo Header for Checksum calculation */
typedef struct st_can_eth_routing_ipv6_pseudo_header                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t src_ip[CAN_ETH_ROUTING_IPV6_LEN_WORDS];                      ///< IPv6 source address
    uint32_t dest_ip[CAN_ETH_ROUTING_IPV6_LEN_WORDS];                     ///< IPv6 destination address
    uint32_t payload_len;                                                 ///< UDP Payload length
    uint8_t  zero[3];                                                     ///< Padding zero value
    uint8_t  next_header;                                                 ///< IPv6 Next header type
} can_eth_routing_ipv6_pseudo_header_t;

/* CAN-ETH Routing CAN callback context */
typedef struct st_can_eth_routing_can_context                             /* PRQA S 1536 # Advisory R-2.4 */
{
    can_instance_t const         * p_can;                                 ///< Pointer to CAN instance
    can_eth_routing_ctrl_t const * p_ctrl;                                ///< Pointer to CAN-ETH Routing control block
} can_eth_routing_can_context_t;

/** Extended configurations for CAN-ETH routing */
typedef struct st_can_eth_routing_extended_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_instance_t const * p_eth;                                       ///< Pointer to Ethernet instance
    can_instance_t const  ** p_can;                                       ///< Pointer to CAN instances

    uint32_t can_num;                                                     ///< Number of CAN driver instance

    can_frame_t * p_can_tx_frame;                                         ///< Pointer to the memory block store CAN transmit frame buffer
    can_frame_t * p_can_rx_frame;                                         ///< Pointer to the memory block store CAN receive frame buffer
    uint8_t     * p_can_rx_buffer;                                        ///< Pointer to the memory block store CAN RX Buffer
    uint8_t     * p_eth_tx_buffer;                                        ///< Pointer to the memory block store ETH TX Buffer
    uint8_t     * p_eth_rx_buffer;                                        ///< Pointer to the memory block store ETH RX Buffer

    uint16_t can_rx_buf_size;                                             ///< CAN RX Buffer size (bytes)
    uint16_t eth_tx_buf_size;                                             ///< ETH TX Buffer size (bytes)
    uint16_t eth_rx_buf_size;                                             ///< ETH RX Buffer size (bytes)
} can_eth_routing_extended_cfg_t;

/** Channel control block. DO NOT INITIALIZE.
 *  Initialization occurs when @ref can_eth_routing_api_t::open is called. */
typedef struct st_can_eth_routing_instance_ctrl                           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                                        ///< Used to determine if the channel is configured
    can_eth_routing_cfg_t const * p_cfg;                                  ///< Pointer of configuration structure
    can_instance_t const       ** p_can;                                  ///< CAN drivers control block
    ether_instance_t const      * p_eth;                                  ///< Ether drivers control block

    uint32_t can_num;                                                     ///< Number CAN driver
    can_eth_routing_can_table_t const * p_can_table;                      ///< Pointer to CAN routing table
    can_eth_routing_eth_table_t const * p_eth_table;                      ///< Pointer to ETH routing table

    uint8_t     * p_eth_rx_buffer;                                        ///< Pointer to ETH receive buffer
    uint8_t     * p_eth_tx_buffer;                                        ///< Pointer to ETH transmit buffer
    uint8_t     * p_can_rx_buffer;                                        ///< Pointer to CAN receive buffer
    can_frame_t * p_can_tx_frame;                                         ///< Pointer to CAN transmit frame buffer
    can_frame_t * p_can_rx_frame;                                         ///< Pointer to CAN receive buffer frame

    uint32_t eth_rx_buffer_cnt;                                           ///< ETH receive buffer counter
    uint32_t eth_rx_buffer_size;                                          ///< ETH receive buffer size

    uint16_t eth_tx_buffer_cnt;                                           ///< ETH transmit buffer counter
    uint16_t eth_tx_buffer_size;                                          ///< ETH transmit buffer size

    uint16_t can_rx_buffer_cnt;                                           ///< CAN receive buffer counter
    uint16_t can_rx_buffer_size;                                          ///< CAN receive buffer size

    uint32_t eth_encap_seq_num[CAN_ETH_ROUTING_CFG_ETH_CAN_TBL_MAX_SIZE]; ///< Table to store encapsulation sequence number
    uint8_t  eth_seq_num[CAN_ETH_ROUTING_CFG_ETH_CAN_TBL_MAX_SIZE];       ///< Table to store sequence number
    uint8_t  eth_seq_num_index[CAN_ETH_ROUTING_CFG_ETH_CAN_TBL_MAX_SIZE]; ///< Look up table to get index of sequence number table

    can_eth_routing_can_context_t can_context[CAN_ETH_ROUTING_CAN_MAX];   ///< CAN callback context

    /* PRQA S 1336 ++ # DP_MSR_R-8.2_UC1 */
    void (* p_callback)(can_eth_routing_callback_args_t *);               // Pointer to callback

    /* PRQA S 1336 -- */
    can_eth_routing_callback_args_t * p_callback_memory;                  // Pointer to optional callback argument memory
    void * p_context;                                                     // Pointer to context to be passed into callback function
} can_eth_routing_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/
extern const can_eth_routing_api_t g_can_eth_routing_on_can_eth_routing;

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

fsp_err_t RM_CAN_ETH_ROUTING_Open(can_eth_routing_ctrl_t * const p_api_ctrl, can_eth_routing_cfg_t const * const p_cfg);

fsp_err_t RM_CAN_ETH_ROUTING_Close(can_eth_routing_ctrl_t * const p_api_ctrl);

fsp_err_t RM_CAN_ETH_ROUTING_CallbackSet(can_eth_routing_ctrl_t * const p_api_ctrl,
                                         void (                       * p_callback)(
                                             can_eth_routing_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                         void * const                            p_context,
                                         can_eth_routing_callback_args_t * const p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_CAN_ETH_ROUTING_H */

/*******************************************************************************************************************//**
 * @} (end defgroup CAN_ETH_ROUTING)
 **********************************************************************************************************************/
