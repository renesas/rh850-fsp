/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @defgroup CAN_ETH_ROUTING_API CAN - ETH Routing Interface
 * @ingroup RENESAS_NETWORKING_INTERFACES
 * @brief Interface for CAN-ETH Routing functions.
 * @section CAN_ETH_ROUTING_INTERFACE_SUMMARY Summary
 * The CAN - ETH Routing driver provide common APIs for CAN - ETH Routing middlewares.
 * CAN - ETH Routing interface support following features
 * - Configuring and generating CAN to ETH and ETH to CAN the routing table.
 * - Automatic convert CAN frame to ETH frame and vice versa
 * - Supporting callback functions with event code returns.
 * @{
 **********************************************************************************************************************/
#ifndef RM_CAN_ETH_ROUTING_API_H
#define RM_CAN_ETH_ROUTING_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_can_api.h"
#include "r_ether_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define CAN_ETH_ROUTING_IPV4_LEN_BYTES    (4U)
#define CAN_ETH_ROUTING_IPV6_LEN_WORDS    (4U)
#define CAN_ETH_ROUTING_MAC_LEN_BYTES     (6U)

#define CAN_ETH_ROUTING_IPV4(a0, a1, a2, a3)                    { \
        [0] = (uint8_t) (a0),                                     \
        [1] = (uint8_t) (a1),                                     \
        [2] = (uint8_t) (a2),                                     \
        [3] = (uint8_t) (a3),                                     \
}

#define CAN_ETH_ROUTING_IPV6(a0, a1, a2, a3, a4, a5, a6, a7)    {                      \
        [0] = (((uint32_t) (a0) << 16) & 0xFFFF0000) | ((uint32_t) (a1) & 0x0000FFFF), \
        [1] = (((uint32_t) (a2) << 16) & 0xFFFF0000) | ((uint32_t) (a3) & 0x0000FFFF), \
        [2] = (((uint32_t) (a4) << 16) & 0xFFFF0000) | ((uint32_t) (a5) & 0x0000FFFF), \
        [3] = (((uint32_t) (a6) << 16) & 0xFFFF0000) | ((uint32_t) (a7) & 0x0000FFFF), \
}

#define CAN_ETH_ROUTING_MAC(m0, m1, m2, m3, m4, m5)             { \
        [0] = (uint8_t) (m0),                                     \
        [1] = (uint8_t) (m1),                                     \
        [2] = (uint8_t) (m2),                                     \
        [3] = (uint8_t) (m3),                                     \
        [4] = (uint8_t) (m4),                                     \
        [5] = (uint8_t) (m5),                                     \
}

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CAN Frame format */
typedef enum e_can_eth_routing_can_format
{
    CAN_ETH_ROUTING_CAN_FORMAT_CC,     ///< Classical CAN Frame
    CAN_ETH_ROUTING_CAN_FORMAT_FD,     ///< CAN-FD Frame without BRS enabled
    CAN_ETH_ROUTING_CAN_FORMAT_FD_BRS, ///< CAN-FD Frame with BRS enabled
    CAN_ETH_ROUTING_CAN_FORMAT_XL,     ///< CAN-XL Frame
    CAN_ETH_ROUTING_CAN_FORMAT_XL_SEC, ///< CAN-XL Frame simple extended content (SEC)
} can_eth_routing_can_format_t;

/** CAN-ETH Routing event code */
typedef enum e_can_eth_routing_event
{
    CAN_ETH_ROUTING_EVENT_NONE            = 0x000000, // No event detected
    CAN_ETH_ROUTING_EVENT_CAN_TX_COMPLETE = 0x000001, ///< CAN driver transmit complete
    CAN_ETH_ROUTING_EVENT_CAN_RX_COMPLETE = 0x000002, ///< CAN driver receive complete
    CAN_ETH_ROUTING_EVENT_CAN_TX_FAILED   = 0x000004, ///< CAN driver failed send the frame
    CAN_ETH_ROUTING_EVENT_CAN_OTHER       = 0x000008, ///< CAN driver other event
    CAN_ETH_ROUTING_EVENT_ETH_TX_COMPLETE = 0x000100, ///< ETH driver transmit complete
    CAN_ETH_ROUTING_EVENT_ETH_RX_COMPLETE = 0x000200, ///< ETH driver receive complete
    CAN_ETH_ROUTING_EVENT_ETH_TX_FAILED   = 0x000400, ///< ETH driver failed to send the frame
    CAN_ETH_ROUTING_EVENT_ETH_OTHER       = 0x000800, ///< ETH driver other event
    CAN_ETH_ROUTING_EVENT_ETH_FILTER      = 0x001000, ///< ETH filter rejected the frame
    CAN_ETH_ROUTING_EVENT_ETH_INVALID     = 0x002000, ///< Received invalid/unsupported ethernet frame format
    CAN_ETH_ROUTING_EVENT_ETH_TX_OVF      = 0x010000, ///< ETH TX Buffer cannot hold data, increase buffer size.
    CAN_ETH_ROUTING_EVENT_ETH_RX_OVF      = 0x020000, ///< ETH RX Buffer cannot hold data, increase buffer size.
    CAN_ETH_ROUTING_EVENT_CAN_TX_OVF      = 0x100000, ///< CAN TX Buffer cannot hold data, increase buffer size.
    CAN_ETH_ROUTING_EVENT_CAN_RX_OVF      = 0x200000, ///< CAN RX buffer cannot hold data, increase buffer size.
} can_eth_routing_event_t;

/** CAN to ETH conversion format */
typedef enum e_can_eth_routing_eth_format
{
    CAN_ETH_ROUTING_ETH_FORMAT_RAW            = 0x000, ///< No header format
    CAN_ETH_ROUTING_ETH_FORMAT_IEEE1722_NTSCF = 0x001, ///< IEEE1722 NTSCF Format
    CAN_ETH_ROUTING_ETH_FORMAT_IEEE1722_TSCF  = 0x002, ///< IEEE1722 TSCF Format
    CAN_ETH_ROUTING_ETH_FORMAT_UDP            = 0x100, ///< IPv4/IPv6 UDP Format
    CAN_ETH_ROUTING_ETH_FORMAT_UDP_NTSCF      = 0x101, ///< IPv4/IPv6 UDP NTSCF Format
    CAN_ETH_ROUTING_ETH_FORMAT_UDP_TSCF       = 0x102, ///< IPv4/IPv6 UDP TSCF Format
} can_eth_routing_eth_format_t;

/** Ethernet IP type */
typedef enum e_can_eth_routing_ip_type
{
    CAN_ETH_ROUTING_IP_TYPE_IPV4,      ///< IPv4 IP Type
    CAN_ETH_ROUTING_IP_TYPE_IPV6,      ///< IPv6 IP Type
} can_eth_routing_ip_type_t;

/** Stream ID flag */
typedef enum e_can_eth_routing_stream_id_flag
{
    CAN_ETH_ROUTING_STREAM_ID_FLAG_INVALID = 0, ///< Stream ID field do not contain a valid Stream ID
    CAN_ETH_ROUTING_STREAM_ID_FLAG_VALID   = 1, ///< Stream ID field contains a valid Stream ID
} can_eth_routing_stream_id_flag_t;

/** Ethernet Filter Source MAC Address */
typedef struct st_can_eth_routing_src_mac_filter
{
    uint32_t number_of_filter;
    uint8_t(*p_mac_table)[CAN_ETH_ROUTING_MAC_LEN_BYTES];
} can_eth_routing_src_mac_filter_t;

/** Ethernet Filter VLAN ID */
typedef struct st_can_eth_routing_src_vlan_filter
{
    uint32_t   number_of_filter;
    uint16_t * p_vlan_table;
} can_eth_routing_vlan_filter_t;

/** Ethernet Filter Source IPv4 Address */
typedef struct st_can_eth_routing_src_ipv4_filter
{
    uint32_t number_of_filter;
    uint8_t(*p_ipv4_table)[CAN_ETH_ROUTING_IPV4_LEN_BYTES];
} can_eth_routing_src_ipv4_filter_t;

/** Ethernet Filter Source IPv6 Address */
typedef struct st_can_eth_routing_src_ipv6_filter
{
    uint32_t number_of_filter;
    uint32_t(*p_ipv6_table)[CAN_ETH_ROUTING_IPV6_LEN_WORDS];
} can_eth_routing_src_ipv6_filter_t;

/** Ethernet Filter Stream ID */
typedef struct st_can_eth_routing_streamid_filter
{
    uint32_t   number_of_filter;
    uint64_t * p_streamid_table;
} can_eth_routing_streamid_filter_t;

/** CAN to ETH header configuration */
typedef struct st_can_eth_routing_eth_header
{
    can_eth_routing_eth_format_t     format;          ///< Ethernet frame format
    can_eth_routing_ip_type_t        ip_type;         ///< IP Type IPv4/IPv6
    can_eth_routing_stream_id_flag_t stream_id_valid; ///< Flag to set Stream ID valid field to AVTP frame header

    uint8_t  ipv4[CAN_ETH_ROUTING_IPV4_LEN_BYTES];    ///< IPv4 IP Address
    uint32_t ipv6[CAN_ETH_ROUTING_IPV6_LEN_WORDS];    ///< IPv6 IP Address

    uint8_t  mac[CAN_ETH_ROUTING_MAC_LEN_BYTES];      ///< Destination MAC Address
    uint16_t udp_port;                                ///< Destination UDP Port
    uint16_t vlan_id;                                 ///< VLAN ID
    uint64_t stream_id;                               ///< Stream ID
} can_eth_routing_eth_header_t;

/** CAN to ETH routing table entries */
typedef struct st_can_eth_routing_can_table_entry
{
    uint32_t id;                             ///< ID to match against
    uint32_t id_mask;                        ///< ID Mask

    can_eth_routing_eth_header_t eth_header; ///< Ethernet header
} can_eth_routing_can_table_entry_t;

/** CAN to ETH routing table */
typedef struct st_can_eth_routing_can_table
{
    uint16_t numbers_of_rule;                            ///< Number of CAN to ETH Rule
    can_eth_routing_can_table_entry_t * p_routing_table; ///< Routing table
} can_eth_routing_can_table_t;

/** ETH to CAN routing table entries */
typedef struct st_can_eth_routing_eth_table_entry
{
    uint32_t id;                             ///< ID to match against
    uint32_t id_mask;                        ///< ID Mask

    uint32_t                     can_driver; ///< Destination CAN driver
    uint32_t                     can_buffer; ///< Destination CAN Buffer
    can_id_mode_t                id_mode;    ///< Transmission ID mode
    can_eth_routing_can_format_t format;     ///< Transmission CAN frame format

    uint8_t  vcid;                           ///< Virtual CAN Network ID (VCID). Only used in XL frame
    uint8_t  sdt;                            ///< SDU Type (SDT). Only used in XL Frame
    uint32_t accept_field;                   ///< CANXL Acceptance Field (AF). Only used in XL Frame
} can_eth_routing_eth_table_entry_t;

/** ETH to CAN routing table */
typedef struct st_can_eth_routing_eth_table
{
    uint16_t numbers_of_rule;                            ///< Number of CAN to ETH Rule
    can_eth_routing_eth_table_entry_t * p_routing_table; ///< Routing table
} can_eth_routing_eth_table_t;

/** Internet source config */
typedef struct st_can_eth_routing_eth_src_cfg
{
    uint8_t  mac[CAN_ETH_ROUTING_MAC_LEN_BYTES];   ///< Ethernet mac number
    uint8_t  ipv4[CAN_ETH_ROUTING_IPV4_LEN_BYTES]; ///< IPv4 address
    uint32_t ipv6[CAN_ETH_ROUTING_IPV6_LEN_WORDS]; ///< IPv6 address
    uint16_t udp_port;                             ///< Source UDP port
} can_eth_routing_eth_src_cfg_t;

/** Can Routing callback argument */
typedef struct st_can_eth_routing_callback_args
{
    can_eth_routing_event_t event;     ///< CAN ETH Routing event
    can_event_t             can_event; ///< CAN driver detailed event
    uint32_t                can_error; ///< CAN error detailed event
    ether_event_t           eth_event; ///< ETH driver detailed event
    void * p_context;                  ///< Placeholder for user data.  Set in @ref ether_api_t::open function in @ref ether_cfg_t.
} can_eth_routing_callback_args_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls. */
typedef void can_eth_routing_ctrl_t;

/** Configuration parameters. */
typedef struct st_can_eth_routing_cfg
{
    void const                        * p_extend;                  ///< Placeholder for user extension.
    can_eth_routing_event_t             event_enable;              ///< Enable callback events. Only enabled events call callback function
    can_eth_routing_eth_src_cfg_t       eth_src_cfg;               ///< Ethernet configuration
    can_eth_routing_src_mac_filter_t  * p_src_mac_filter;          ///< Ethernet receive source MAC Address Filter
    can_eth_routing_src_ipv4_filter_t * p_src_ipv4_filter;         ///< Ethernet receive source IPv4 Address Filter
    can_eth_routing_src_ipv6_filter_t * p_src_ipv6_filter;         ///< Ethernet receive source IPv6 Address Filter
    can_eth_routing_vlan_filter_t     * p_vlan_filter;             ///< Ethernet receive VLAN ID Filter
    can_eth_routing_streamid_filter_t * p_streamid_filter;         ///< Ethernet receive AVTP Stream ID Filter

    can_eth_routing_can_table_t * p_can_table;                     ///< CAN Receive Rule, Only accept and route to ETH frames that match the rule
    can_eth_routing_eth_table_t * p_eth_table;                     ///< ETH to CAN Routing rule, only extracted ID match the rule is routed to CAN
    void (* p_callback)(can_eth_routing_callback_args_t * p_args); ///< Callback provided when an ISR occurs.

    /* Placeholder for user data.  Passed to the user callback in can_eth_routing_callback_args_t. */
    void * p_context;                                              ///< Placeholder for user data.
} can_eth_routing_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_can_eth_routing_api
{
    /** Initialize CAN - Ethernet routing driver.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     * @param[in]       p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(can_eth_routing_ctrl_t * const p_ctrl, can_eth_routing_cfg_t const * const p_cfg);

    /** Close CAN, Ethernet module and stop routing.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(can_eth_routing_ctrl_t * const p_ctrl);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Control block set in @ref can_eth_routing_api_t::open call.
     * @param[in]   p_callback               Callback function to register
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(can_eth_routing_ctrl_t * const p_ctrl,
                              void (* p_callback)(can_eth_routing_callback_args_t *), void * const p_context,
                              can_eth_routing_callback_args_t * const p_callback_memory);
} can_eth_routing_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_can_eth_routing_instance
{
    can_eth_routing_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    can_eth_routing_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    can_eth_routing_api_t const * p_api;  ///< Pointer to the API structure for this instance
} can_eth_routing_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_CAN_ETH_ROUTING_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup CAN_ETH_ROUTING_API)
 **********************************************************************************************************************/
