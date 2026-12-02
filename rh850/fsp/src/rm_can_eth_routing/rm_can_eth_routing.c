/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_can_eth_routing.h"                                       /* PRQA S 0380 # DP_MSR_D-1.1_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define CAN_ETH_ROUTING_OPEN                            (0x43455254U) // "CERT" in ASCII

/* Ethernet type */
#define CAN_ETH_ROUTING_ETHERTYPE_AVTP                  (0x22F0U)
#define CAN_ETH_ROUTING_ETHERTYPE_IPV4                  (0x0800U)
#define CAN_ETH_ROUTING_ETHERTYPE_IPV6                  (0x86DDU)
#define CAN_ETH_ROUTING_ETHERTYPE_8021Q                 (0x8100U)

/* Ethernet length max */
#define CAN_ETH_ROUTING_ETHERLEN_MAX                    (1500U)

/* AVTP sub type */
#define CAN_ETH_ROUTING_SUBTYPE_TSCF                    (0x05U)
#define CAN_ETH_ROUTING_SUBTYPE_NTSCF                   (0x82U)

/* UDP Protocol code */
#define CAN_ETH_ROUTING_PROTOCOL_UDP                    (0x11U)

/* IPv6 Header fields */
#define CAN_ETH_ROUTING_IPV6_VER_CLASS_LABEL            (0x60000000U)
#define CAN_ETH_ROUTING_IPV6_HOP_LIMIT                  (8U)
#define CAN_ETH_ROUTING_IPV6_OFFSET_SRC_IP              (8U)

/* IPv4 Header fields */
#define CAN_ETH_ROUTING_IPV4_VER_AND_HEADER             (0x45U)
#define CAN_ETH_ROUTING_IPV4_SERVICE_TYPE               (0x0U)
#define CAN_ETH_ROUTING_IPV4_ID                         (0U)
#define CAN_ETH_ROUTING_IPV4_FRAGMENT                   (0x4000U)
#define CAN_ETH_ROUTING_IPV4_TTL                        (8U)

#define CAN_ETH_ROUTING_IPV4_FRAGMENT_MSK               (0x3FFFU)

/* AVTP Header bit position and mask */

#define CAN_ETH_ROUTING_TSCF_SV_POS                     (7U)
#define CAN_ETH_ROUTING_TSCF_TU_MSK                     (1U << 7U)

#define CAN_ETH_ROUTING_NTSCF_LEN_MSK                   (0x07ffU)

/* Header length */
#define CAN_ETH_ROUTING_HEADER_LEN_MAC                  (12U)
#define CAN_ETH_ROUTING_HEADER_LEN_VLAN                 (4U)
#define CAN_ETH_ROUTING_HEADER_LEN_ETHERTYPE            (2U)
#define CAN_ETH_ROUTING_HEADER_LEN_IPV4                 (20U)
#define CAN_ETH_ROUTING_HEADER_LEN_IPV6                 (40U)
#define CAN_ETH_ROUTING_HEADER_LEN_UDP                  (8U)
#define CAN_ETH_ROUTING_HEADER_LEN_SEQNUM               (4U)
#define CAN_ETH_ROUTING_HEADER_LEN_NTSCF                (12U)
#define CAN_ETH_ROUTING_HEADER_LEN_TSCF                 (24U)

/* Total header length of format */
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_NTSCF         (CAN_ETH_ROUTING_HEADER_LEN_NTSCF)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_TSCF          (CAN_ETH_ROUTING_HEADER_LEN_TSCF)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4UDP       (CAN_ETH_ROUTING_HEADER_LEN_IPV4 + \
                                                         CAN_ETH_ROUTING_HEADER_LEN_UDP)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6UDP       (CAN_ETH_ROUTING_HEADER_LEN_IPV6 + \
                                                         CAN_ETH_ROUTING_HEADER_LEN_UDP)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4_NTSCF    (CAN_ETH_ROUTING_HEADER_LEN_IPV4 +   \
                                                         CAN_ETH_ROUTING_HEADER_LEN_UDP +    \
                                                         CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + \
                                                         CAN_ETH_ROUTING_HEADER_LEN_NTSCF)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4_TSCF     (CAN_ETH_ROUTING_HEADER_LEN_IPV4 +   \
                                                         CAN_ETH_ROUTING_HEADER_LEN_UDP +    \
                                                         CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + \
                                                         CAN_ETH_ROUTING_HEADER_LEN_TSCF)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6_NTSCF    (CAN_ETH_ROUTING_HEADER_LEN_IPV6 +   \
                                                         CAN_ETH_ROUTING_HEADER_LEN_UDP +    \
                                                         CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + \
                                                         CAN_ETH_ROUTING_HEADER_LEN_NTSCF)
#define CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6_TSCF     (CAN_ETH_ROUTING_HEADER_LEN_IPV6 +   \
                                                         CAN_ETH_ROUTING_HEADER_LEN_UDP +    \
                                                         CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + \
                                                         CAN_ETH_ROUTING_HEADER_LEN_TSCF)

#define CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE            (0xFFFFU)
#define CAN_ETH_ROUTING_EXPECT_CHECKSUM                 (0xFFFFU)

/* Stream ID */
#define CAN_ETH_ROUTING_TSCF_OFFSET_STREAM_ID           (4U)

/* Ethernet network uses big endian. Helper functions to convert from little endian to big endian */
#define CAN_ETH_ROUTING_ENDIAN_REV16(x)    ((uint16_t) __REV16((uint16_t) (x))) /* PRQA S 3472 # Advisory D-4.9 */
#define CAN_ETH_ROUTING_ENDIAN_REV32(x)    ((uint32_t) __REV((uint32_t) (x)))   /* PRQA S 3472 # Advisory D-4.9 */

#define CAN_ETH_ROUTING_SHIFT_32                 (32)

/* Maximum time to wait for the Ethernet link up in Open(), in milliseconds */
#ifndef CAN_ETH_ROUTING_CFG_LINK_TIMEOUT_MS
 #define CAN_ETH_ROUTING_CFG_LINK_TIMEOUT_MS     (5000U)
#endif

/* Polling interval of the Ethernet link status in Open(), in milliseconds */
#define CAN_ETH_ROUTING_LINK_POLL_INTERVAL_MS    (1U)

/* Maximum data length of each CAN frame format */
#define CAN_ETH_ROUTING_CAN_CC_DATA_LEN_MAX      (8U)
#define CAN_ETH_ROUTING_CAN_FD_DATA_LEN_MAX      (64U)
#define CAN_ETH_ROUTING_CAN_XL_DATA_LEN_MAX      (2048U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static void rm_can_eth_routing_create_seq_num_index(can_eth_routing_instance_ctrl_t   * p_ctrl,
                                                    can_eth_routing_can_table_t const * p_can_table);
static void rm_can_eth_routing_add_vlan(can_eth_routing_instance_ctrl_t * p_ctrl, uint16_t vlan_id);

static void rm_can_eth_routing_add_eth_ntscf(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_tscf(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_ipv4_ntscf(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_ipv6_ntscf(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_ipv6_tscf(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_ipv4_tscf(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_ipv6(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static void rm_can_eth_routing_add_eth_ipv4(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);

static void rm_can_eth_routing_create_header_tscf(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                  uint8_t                           can_table_index,
                                                  can_eth_routing_tscf_header_t   * p_tscf_header);
static void rm_can_eth_routing_create_header_ntscf(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                   uint8_t                           can_table_index,
                                                   can_eth_routing_ntscf_header_t  * p_ntscf_header);

static void rm_can_eth_routing_create_header_ipv6(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                  can_eth_routing_eth_header_t const    * p_eth_header,
                                                  can_eth_routing_ipv6_header_t         * p_ipv6_header);
static void rm_can_eth_routing_create_header_ipv4(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                  can_eth_routing_eth_header_t const    * p_eth_header,
                                                  can_eth_routing_ipv4_header_t         * p_ipv4_header);

static void rm_can_eth_routing_calc_sum(const void * p_buf, uint16_t count, uint32_t * p_sum);

static void rm_can_eth_routing_calc_pseudoheader_ipv6(can_eth_routing_ipv6_header_t const * p_ipv6_header,
                                                      uint16_t                              udp_len,
                                                      uint32_t                            * p_check_sum);
static void rm_can_eth_routing_calc_pseudoheader_ipv4(can_eth_routing_ipv4_header_t const * p_ipv4_header,
                                                      uint16_t                              udp_len,
                                                      uint32_t                            * p_check_sum);

static void rm_can_eth_routing_handle_eth_rx(ether_callback_args_t const * p_eth_args);
static void rm_can_eth_routing_handle_eth_tx(ether_callback_args_t const * p_eth_args);
static void rm_can_eth_routing_handle_eth_other(ether_callback_args_t const * p_eth_args);

static void rm_can_eth_routing_handle_can_other(can_callback_args_t const * p_can_args);
static void rm_can_eth_routing_handle_can_tx(can_callback_args_t const * p_can_args);
static void rm_can_eth_routing_handle_can_rx(can_callback_args_t const * p_can_args);

static void rm_can_eth_routing_call_callback(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                             can_eth_routing_callback_args_t       * p_args);

static fsp_err_t rm_can_eth_routing_add_can_rx_data(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                    can_frame_t const               * p_can_frame);
static fsp_err_t rm_can_eth_routing_create_eth_frame(can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index);
static fsp_err_t rm_can_eth_routing_eth_write(can_eth_routing_instance_ctrl_t const * p_ctrl);

__STATIC_INLINE void rm_can_eth_routing_close_all(can_eth_routing_instance_ctrl_t const * p_ctrl);
__STATIC_INLINE void rm_can_eth_routing_append_can_rx(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                      void const                      * p_buf,
                                                      uint16_t                          len);
__STATIC_INLINE void rm_can_eth_routing_append_eth_tx(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                      void const                      * p_buf,
                                                      uint16_t                          len);

__STATIC_INLINE bool rm_can_eth_routing_filter_src_ipv6(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                        uint32_t const                        * p_ipv6);
__STATIC_INLINE bool rm_can_eth_routing_filter_src_ipv4(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                        uint8_t const                         * p_ipv4);
__STATIC_INLINE bool rm_can_eth_routing_filter_vlan(can_eth_routing_instance_ctrl_t const * p_ctrl, uint16_t vlan_id);
__STATIC_INLINE bool rm_can_eth_routing_filter_streamid(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                        uint64_t                                streamid);
__STATIC_INLINE bool rm_can_eth_routing_filter_src_mac(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                       uint8_t const                         * p_src_mac);

__STATIC_INLINE uint32_t rm_can_eth_calc_eth_size(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                  can_eth_routing_eth_header_t const    * p_eth_header);
__STATIC_INLINE uint32_t rm_can_eth_routing_get_encap_seq_num(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                              uint8_t                           can_table_index);
__STATIC_INLINE uint8_t rm_can_eth_routing_get_seq_num(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                       uint8_t                           can_table_index);
__STATIC_INLINE uint8_t rm_can_eth_routing_get_can_table_index(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                               uint32_t                                can_id);

__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_unpack_and_send(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                                           uint8_t                        ** p_data,
                                                                           uint32_t                        * p_data_len);
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_handle_header(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                                         uint8_t                        ** p_data,
                                                                         uint32_t                        * p_data_len);

__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_ipv6udp(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                         uint8_t const                         * p_buf,
                                                                         uint32_t                              * p_payload_len);
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_ipv4udp(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                         uint8_t const                         * p_buf,
                                                                         uint32_t                              * p_payload_len);
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_tscf(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                      uint8_t const                         * p_buf,
                                                                      uint32_t                              * p_payload_len);
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_ntscf(can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                       uint8_t const                         * p_buf,
                                                                       uint32_t                              * p_payload_len);
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_eth_header(can_eth_routing_instance_ctrl_t * p_ctrl,
                                                                            uint16_t                          ether_type,
                                                                            uint8_t                        ** p_buf,
                                                                            uint32_t                        * p_payload_len);

__STATIC_INLINE can_eth_routing_eth_table_entry_t * rm_can_eth_routing_get_eth_table(
    can_eth_routing_instance_ctrl_t const * p_ctrl,
    uint32_t                                can_id);
__STATIC_INLINE uint32_t rm_can_eth_routing_get_can_data_len_max(
    can_eth_routing_can_format_t format);

static void rm_can_eth_reset_callback_args(can_eth_routing_callback_args_t * p_args);

void can_eth_routing_can_callback(can_callback_args_t * p_can_args);
void can_eth_routing_eth_callback(ether_callback_args_t * p_eth_args);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

const can_eth_routing_api_t g_can_eth_routing_on_can_eth_routing = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = RM_CAN_ETH_ROUTING_Open,                        /* PRQA S 3635 # Advisory R-17.12 */
    .close       = RM_CAN_ETH_ROUTING_Close,                       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = RM_CAN_ETH_ROUTING_CallbackSet,                 /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CAN_ETH_ROUTING
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the CAN-ETH Routing. Implements @ref can_eth_routing_api_t::open.
 *
 * @retval FSP_SUCCESS                  CAN-ETH Routing successfully configured.
 * @retval FSP_ERR_ASSERTION            Null pointer or return result not success
 * @retval FSP_ERR_NOT_INITIALIZED      Unable to open one of the dependency modules.
 * @retval FSP_ERR_ALREADY_OPEN         Module is already open
 * @retval FSP_ERR_INVALID_ARGUMENT     The number of CAN drivers exceeds CAN_ETH_ROUTING_CAN_MAX, the number of
 *                                      CAN-to-ETH rules exceeds the maximum configured limit, or an ETH-to-CAN rule
 *                                      refers to a CAN driver index out of range.
 * @retval FSP_ERR_TIMEOUT              Ethernet link is not up within CAN_ETH_ROUTING_CFG_LINK_TIMEOUT_MS.
 *                                      All dependency modules are closed.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_ETH_ROUTING_Open (can_eth_routing_ctrl_t * const p_api_ctrl, can_eth_routing_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    can_eth_routing_instance_ctrl_t      * p_ctrl = (can_eth_routing_instance_ctrl_t *) p_api_ctrl;                      /* PRQA S 0316 # Advisory R-11.5 */
    can_eth_routing_extended_cfg_t const * p_extend;
    uint32_t link_wait_ms = 0U;

#if CAN_ETH_ROUTING_CFG_PARAM_CHECKING_ENABLE                                                                            /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_cfg);
    FSP_ASSERT(p_cfg->p_extend);
    p_extend = (can_eth_routing_extended_cfg_t const *) p_cfg->p_extend;                                                 /* PRQA S 0316 # Advisory R-11.5 */

    /* Check dependency driver */
    FSP_ASSERT(0U != p_extend->can_num);
    FSP_ASSERT(p_extend->p_can);
    FSP_ASSERT(p_extend->p_eth);
    FSP_ERROR_RETURN(p_extend->can_num <= CAN_ETH_ROUTING_CAN_MAX, FSP_ERR_INVALID_ARGUMENT)

    /* Check routing table */
    FSP_ASSERT(p_cfg->p_can_table);
    FSP_ASSERT(p_cfg->p_eth_table);

    /* Check Ethernet filter tables */
    FSP_ASSERT(p_cfg->p_src_ipv4_filter);
    FSP_ASSERT(p_cfg->p_src_ipv6_filter);
    FSP_ASSERT(p_cfg->p_src_mac_filter);
    FSP_ASSERT(p_cfg->p_vlan_filter);
    FSP_ASSERT(p_cfg->p_streamid_filter);

    /* Check filter table not NULL */
    FSP_ASSERT((p_cfg->p_src_ipv4_filter->number_of_filter == 0U) || (p_cfg->p_src_ipv4_filter->p_ipv4_table != NULL));
    FSP_ASSERT((p_cfg->p_src_ipv6_filter->number_of_filter == 0U) || (p_cfg->p_src_ipv6_filter->p_ipv6_table != NULL));
    FSP_ASSERT((p_cfg->p_src_mac_filter->number_of_filter == 0U) || (p_cfg->p_src_mac_filter->p_mac_table != NULL));
    FSP_ASSERT((p_cfg->p_vlan_filter->number_of_filter == 0U) || (p_cfg->p_vlan_filter->p_vlan_table != NULL));
    FSP_ASSERT((p_cfg->p_streamid_filter->number_of_filter == 0U) ||
               (p_cfg->p_streamid_filter->p_streamid_table != NULL));

    /* Check memory buffer address */
    FSP_ASSERT(p_extend->p_eth_rx_buffer);
    FSP_ASSERT(p_extend->p_eth_tx_buffer);
    FSP_ASSERT(p_extend->p_can_rx_buffer);
    FSP_ASSERT(p_extend->p_can_tx_frame);
    FSP_ASSERT(p_extend->p_can_rx_frame);

    FSP_ASSERT(0U != p_extend->eth_rx_buf_size);
    FSP_ASSERT(0U != p_extend->eth_tx_buf_size);
    FSP_ASSERT(0U != p_extend->can_rx_buf_size);

    /* Check routing table entries not NULL */
    FSP_ASSERT((p_cfg->p_can_table->numbers_of_rule == 0U) || (p_cfg->p_can_table->p_routing_table != NULL));
    FSP_ASSERT((p_cfg->p_eth_table->numbers_of_rule == 0U) || (p_cfg->p_eth_table->p_routing_table != NULL));

    /* Check driver is opened */
    FSP_ERROR_RETURN(CAN_ETH_ROUTING_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);

    /* Sequence number tables in the control block are indexed by CAN to ETH rule */
    FSP_ERROR_RETURN(p_cfg->p_can_table->numbers_of_rule <= CAN_ETH_ROUTING_CFG_ETH_CAN_TBL_MAX_SIZE,
                     FSP_ERR_INVALID_ARGUMENT);

    /* Check destination CAN driver of every ETH to CAN rule */
    for (uint32_t rule_index = 0; rule_index < p_cfg->p_eth_table->numbers_of_rule; rule_index++)
    {
        FSP_ERROR_RETURN(p_cfg->p_eth_table->p_routing_table[rule_index].can_driver < p_extend->can_num,
                         FSP_ERR_INVALID_ARGUMENT);
    }

#else
    p_extend = (can_eth_routing_extended_cfg_t const *) p_cfg->p_extend;
#endif

    /* Store control variable */
    p_ctrl->p_cfg       = p_cfg;
    p_ctrl->p_can_table = p_cfg->p_can_table;
    p_ctrl->p_eth_table = p_cfg->p_eth_table;
    p_ctrl->p_can       = p_extend->p_can;
    p_ctrl->p_eth       = p_extend->p_eth;
    p_ctrl->can_num     = p_extend->can_num;

    /* Create sequence number index table */
    rm_can_eth_routing_create_seq_num_index(p_ctrl, p_cfg->p_can_table);

    /* Reset sequence number and encapsulation sequence number tables */
    (void) memset(p_ctrl->eth_seq_num, 0, sizeof(p_ctrl->eth_seq_num));
    (void) memset(p_ctrl->eth_encap_seq_num, 0, sizeof(p_ctrl->eth_encap_seq_num));

    /* Reset CAN transmit buffer */
    p_ctrl->p_can_tx_frame = p_extend->p_can_tx_frame;
    (void) memset(p_ctrl->p_can_tx_frame, 0, sizeof(can_frame_t));

    /* Reset CAN receive buffer */
    p_ctrl->p_can_rx_frame = p_extend->p_can_rx_frame;
    (void) memset(p_ctrl->p_can_rx_frame, 0, sizeof(can_frame_t));

    /* Reset CAN Receive buffer */
    p_ctrl->p_can_rx_buffer    = p_extend->p_can_rx_buffer;
    p_ctrl->can_rx_buffer_size = p_extend->can_rx_buf_size;
    (void) memset(p_ctrl->p_can_rx_buffer, 0, p_ctrl->can_rx_buffer_size);
    p_ctrl->can_rx_buffer_cnt = 0;

    /* Reset Ethernet Transmit buffer */
    p_ctrl->p_eth_tx_buffer    = p_extend->p_eth_tx_buffer;
    p_ctrl->eth_tx_buffer_size = p_extend->eth_tx_buf_size;
    (void) memset(p_ctrl->p_eth_tx_buffer, 0, p_ctrl->eth_tx_buffer_size);
    p_ctrl->eth_tx_buffer_cnt = 0;

    /* Reset Ethernet Receive buffer */
    p_ctrl->p_eth_rx_buffer    = p_extend->p_eth_rx_buffer;
    p_ctrl->eth_rx_buffer_size = p_extend->eth_rx_buf_size;
    (void) memset(p_ctrl->p_eth_rx_buffer, 0, p_ctrl->eth_rx_buffer_size);
    p_ctrl->eth_rx_buffer_cnt = 0;

    /* Set callback and context pointers, if configured */
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Open ETH driver */
    err = p_ctrl->p_eth->p_api->open(p_ctrl->p_eth->p_ctrl, p_ctrl->p_eth->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, FSP_ERR_NOT_INITIALIZED);

    /* Register callback function */
    p_ctrl->p_eth->p_api->callbackSet(p_ctrl->p_eth->p_ctrl, can_eth_routing_eth_callback, p_ctrl, NULL); /* PRQA S 3635 # Advisory R-17.12 */

    /* Open CAN driver */
    for (uint32_t can_index = 0; can_index < p_ctrl->can_num; can_index++)
    {
        if (p_ctrl->p_can[can_index] != NULL)
        {
            const can_instance_t * p_can = p_ctrl->p_can[can_index];
            err = p_can->p_api->open(p_can->p_ctrl, p_can->p_cfg);
            if (FSP_SUCCESS != err)
            {
                /* Close other driver if instance not available */
                rm_can_eth_routing_close_all(p_ctrl);

                return FSP_ERR_NOT_INITIALIZED;
            }

            /* Register callback function */
            p_ctrl->can_context[can_index].p_can  = p_can;
            p_ctrl->can_context[can_index].p_ctrl = p_ctrl;

            /* PRQA S 3635 ++ # Advisory R-17.12 */
            p_can->p_api->callbackSet(p_can->p_ctrl, can_eth_routing_can_callback, &p_ctrl->can_context[can_index],
                                      NULL);

            /* PRQA S 3635 -- */
        }
    }

    /* Perform Ethernet link to PHY.
     * When the Ethernet link status read from the PHY-LSI Basic Status register is link-up,
     * Initializes the module and make auto negotiation. */
    err = FSP_ERR_TIMEOUT;
    while (link_wait_ms < CAN_ETH_ROUTING_CFG_LINK_TIMEOUT_MS)
    {
        err = p_ctrl->p_eth->p_api->linkProcess(p_ctrl->p_eth->p_ctrl);

        if (FSP_SUCCESS == err)
        {
            break;
        }

        R_BSP_SoftwareDelay(CAN_ETH_ROUTING_LINK_POLL_INTERVAL_MS, BSP_DELAY_UNITS_MILLISECONDS);
        link_wait_ms += CAN_ETH_ROUTING_LINK_POLL_INTERVAL_MS;
    }

    if (FSP_SUCCESS != err)
    {
        /* Link is not up (no cable, dead PHY or no link partner). Close all dependency driver */
        rm_can_eth_routing_close_all(p_ctrl);

        return FSP_ERR_TIMEOUT;
    }

    /* Mark driver as open */
    p_ctrl->open = CAN_ETH_ROUTING_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables CAN-ETH Routing. Implements @ref can_eth_routing_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer or return result not success
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_ETH_ROUTING_Close (can_eth_routing_ctrl_t * const p_api_ctrl)                 /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    can_eth_routing_instance_ctrl_t * p_ctrl = (can_eth_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_ETH_ROUTING_CFG_PARAM_CHECKING_ENABLE                                                  /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CAN_ETH_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Close all the dependency driver */
    rm_can_eth_routing_close_all(p_ctrl);
    p_ctrl->open = 0;

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref can_eth_routing_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_ETH_ROUTING_CallbackSet (can_eth_routing_ctrl_t * const p_api_ctrl,           /* PRQA S 1505 # Advisory R-8.7 */
                                          void (                       * p_callback)(
                                              can_eth_routing_callback_args_t *),              /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                          void * const                            p_context,
                                          can_eth_routing_callback_args_t * const p_callback_memory)
{
    can_eth_routing_instance_ctrl_t * p_ctrl = (can_eth_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_ETH_ROUTING_CFG_PARAM_CHECKING_ENABLE                                                  /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(CAN_ETH_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup CAN_ETH_ROUTING)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calculate total Ethernet frame size
 *
 * @param[in]     p_ctrl            Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_eth_header      Pointer to ethernet header configuration
 **********************************************************************************************************************/
__STATIC_INLINE uint32_t rm_can_eth_calc_eth_size (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                   can_eth_routing_eth_header_t const    * p_eth_header)
{
    uint32_t size;

    /* Add data payload size */
    size = p_ctrl->can_rx_buffer_cnt;

    /* Add destination and source MAC address size */
    size += CAN_ETH_ROUTING_HEADER_LEN_MAC;

    if (p_eth_header->vlan_id != 0U)
    {
        /* Add 802.1Q VLAN Header size*/
        size += CAN_ETH_ROUTING_HEADER_LEN_VLAN;
    }

    /* Add Ethernet type size. IEEE 802.3 frame format uses this field as data length */
    size += CAN_ETH_ROUTING_HEADER_LEN_ETHERTYPE;

    switch (p_eth_header->format)
    {
        case CAN_ETH_ROUTING_ETH_FORMAT_IEEE1722_NTSCF:
        {
            size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_NTSCF;
            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_IEEE1722_TSCF:
        {
            size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_TSCF;
            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_UDP_NTSCF:
        {
            if (CAN_ETH_ROUTING_IP_TYPE_IPV4 == p_eth_header->ip_type)
            {
                size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4_NTSCF;
            }
            else
            {
                size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6_NTSCF;
            }

            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_UDP_TSCF:
        {
            if (CAN_ETH_ROUTING_IP_TYPE_IPV4 == p_eth_header->ip_type)
            {
                size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4_TSCF;
            }
            else
            {
                size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6_TSCF;
            }

            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_UDP:
        {
            if (CAN_ETH_ROUTING_IP_TYPE_IPV4 == p_eth_header->ip_type)
            {
                size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4UDP;
            }
            else
            {
                size += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6UDP;
            }

            break;
        }

        default:
        {
            /* No header is added. Use IEEE 802.3 frame format */
            break;
        }
    }

    return size;
}

/*******************************************************************************************************************//**
 * Close all opened CAN and ETH driver
 *
 * @param[in]     p_ctrl    Pointer to CAN-ETH Routing instance control block
 **********************************************************************************************************************/
__STATIC_INLINE void rm_can_eth_routing_close_all (can_eth_routing_instance_ctrl_t const * p_ctrl)
{
    /* Close ether driver */
    p_ctrl->p_eth->p_api->close(p_ctrl->p_eth->p_ctrl);

    /* Close PHY */
    p_ctrl->p_eth->p_cfg->p_ether_phy_instance->p_api->close(p_ctrl->p_eth->p_cfg->p_ether_phy_instance->p_ctrl);

    /* Close CAN driver */
    for (uint32_t can_index = 0; can_index < p_ctrl->can_num; can_index++)
    {
        if (p_ctrl->p_can[can_index] != NULL)
        {
            p_ctrl->p_can[can_index]->p_api->close(p_ctrl->p_can[can_index]->p_ctrl);
        }
    }
}

/*******************************************************************************************************************//**
 * Append data to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl    Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_buf     Pointer to data to add
 * @param[in]     len       Data length
 **********************************************************************************************************************/
__STATIC_INLINE void rm_can_eth_routing_append_eth_tx (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                       void const                      * p_buf,
                                                       uint16_t                          len)
{
    if ((p_ctrl->eth_tx_buffer_cnt + len) <= p_ctrl->eth_tx_buffer_size)
    {
        (void) memcpy(&(p_ctrl->p_eth_tx_buffer[p_ctrl->eth_tx_buffer_cnt]), (const uint8_t *) p_buf, len); /* PRQA S 0316 # Advisory R-11.5 */
        p_ctrl->eth_tx_buffer_cnt += len;
    }
}

/*******************************************************************************************************************//**
 * Append data to CAN RX Buffer.
 *
 * @param[in]     p_ctrl    Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_buf     Pointer to data to add
 * @param[in]     len       Data length
 **********************************************************************************************************************/
__STATIC_INLINE void rm_can_eth_routing_append_can_rx (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                       void const                      * p_buf,
                                                       uint16_t                          len)
{
    (void) memcpy(&(p_ctrl->p_can_rx_buffer[p_ctrl->can_rx_buffer_cnt]), (const uint8_t *) p_buf, len); /* PRQA S 0316 # Advisory R-11.5 */
    p_ctrl->can_rx_buffer_cnt += len;
}

/*******************************************************************************************************************//**
 * Get AVTP sequence number.
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index       Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
__STATIC_INLINE uint8_t rm_can_eth_routing_get_seq_num (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                        uint8_t                           can_table_index)
{
    uint8_t seq_num = p_ctrl->eth_seq_num[p_ctrl->eth_seq_num_index[can_table_index]];
    if (p_ctrl->eth_seq_num[p_ctrl->eth_seq_num_index[can_table_index]] < (uint8_t) UINT8_MAX)
    {
        p_ctrl->eth_seq_num[p_ctrl->eth_seq_num_index[can_table_index]]++;
    }
    else
    {
        p_ctrl->eth_seq_num[p_ctrl->eth_seq_num_index[can_table_index]] = 0;
    }

    return seq_num;
}

/*******************************************************************************************************************//**
 * Get AVTP IP encapsulation sequence number.
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index       Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
__STATIC_INLINE uint32_t rm_can_eth_routing_get_encap_seq_num (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                               uint8_t                           can_table_index)
{
    uint32_t seq_num = p_ctrl->eth_encap_seq_num[p_ctrl->eth_seq_num_index[can_table_index]];
    seq_num = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(seq_num);                             /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    /* Encapsulation sequence number is 32-bit (IEEE 1722 AVTP over UDP) */
    if (p_ctrl->eth_encap_seq_num[p_ctrl->eth_seq_num_index[can_table_index]] < UINT32_MAX) /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    {
        p_ctrl->eth_encap_seq_num[p_ctrl->eth_seq_num_index[can_table_index]]++;
    }
    else
    {
        p_ctrl->eth_encap_seq_num[p_ctrl->eth_seq_num_index[can_table_index]] = 0;
    }

    return seq_num;
}

/*******************************************************************************************************************//**
 * Search for the ID that matches CAN to ETH Routing table
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_id                CAN ID number to search.
 **********************************************************************************************************************/
__STATIC_INLINE uint8_t rm_can_eth_routing_get_can_table_index (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                uint32_t                                can_id)
{
    for (uint8_t table_index = 0; table_index < p_ctrl->p_can_table->numbers_of_rule; table_index++)
    {
        can_eth_routing_can_table_entry_t const * p_entry = &(p_ctrl->p_can_table->p_routing_table[table_index]);
        if (((can_id ^ p_entry->id) & p_entry->id_mask) == 0U)
        {
            return table_index;
        }
    }

    return UINT8_MAX;
}

/*******************************************************************************************************************//**
 * Search for the ID that matches ETH to CAN table
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_id                CAN ID number to search.
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_eth_table_entry_t * rm_can_eth_routing_get_eth_table (
    can_eth_routing_instance_ctrl_t const * p_ctrl,
    uint32_t                                can_id)
{
    for (uint32_t table_index = 0; table_index < p_ctrl->p_eth_table->numbers_of_rule; table_index++)
    {
        can_eth_routing_eth_table_entry_t * p_entry = &(p_ctrl->p_eth_table->p_routing_table[table_index]);
        if (((can_id ^ p_entry->id) & p_entry->id_mask) == 0U)
        {
            return p_entry;
        }
    }

    return NULL;
}

/*******************************************************************************************************************//**
 * Get maximum data length of CAN frame format
 *
 * @param[in]     format                CAN frame format.
 **********************************************************************************************************************/
__STATIC_INLINE uint32_t rm_can_eth_routing_get_can_data_len_max (can_eth_routing_can_format_t format)
{
    uint32_t data_len_max;

    if ((CAN_ETH_ROUTING_CAN_FORMAT_FD == format) || (CAN_ETH_ROUTING_CAN_FORMAT_FD_BRS == format))
    {
        data_len_max = CAN_ETH_ROUTING_CAN_FD_DATA_LEN_MAX;
    }
    else if ((CAN_ETH_ROUTING_CAN_FORMAT_XL == format) || (CAN_ETH_ROUTING_CAN_FORMAT_XL_SEC == format))
    {
        data_len_max = CAN_ETH_ROUTING_CAN_XL_DATA_LEN_MAX;
    }
    else
    {
        data_len_max = CAN_ETH_ROUTING_CAN_CC_DATA_LEN_MAX;
    }

    return data_len_max;
}

/*******************************************************************************************************************//**
 * Sum data to calculate internet checksum.
 *
 * @param[in]           p_buf       Pointer to data buffer
 * @param[in]           count       Number of bytes to calculate
 * @param[in, out]      p_sum       Pointer to sum result
 **********************************************************************************************************************/
static void rm_can_eth_routing_calc_sum (const void * p_buf, uint16_t count, uint32_t * p_sum)
{
    uint16_t const * p_buf_16  = (uint16_t const *) p_buf; /* PRQA S 0316 # Advisory R-11.5 */
    uint16_t         count_val = count;
    while (count_val > 1U)
    {
        /* Sum all check sum */
        *p_sum += (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV16(*p_buf_16); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        p_buf_16++;
        count_val -= 2U;
    }

    if (count_val > 0U)
    {
        /* Sum remaining byte. It is the high byte of the last word, the low byte is padded with zero */
        *p_sum += (uint32_t) (*(uint8_t const *) p_buf_16) << 8U; /* PRQA S 0310 # DP_MSR_R-11.3_UC2 */
    }

    /*
     * If a carry-out is produced, swing carry bits around and
     * add it to the least significant bit of the running total.
     */
    while ((*p_sum >> 16U) != 0U)
    {
        *p_sum = (*p_sum & (uint32_t) UINT16_MAX) + (*p_sum >> 16U);
    }
}

/*******************************************************************************************************************//**
 * Create and calculate UDP IPv4 pseudo header sum
 *
 * @param[in]           p_ipv4_header       Pointer to IPv4 header
 * @param[in]           udp_len             UDP packet total len
 * @param[in, out]      p_check_sum         Pointer to sum result
 **********************************************************************************************************************/
static void rm_can_eth_routing_calc_pseudoheader_ipv4 (can_eth_routing_ipv4_header_t const * p_ipv4_header,
                                                       uint16_t                              udp_len,
                                                       uint32_t                            * p_check_sum)
{
    /* Create IPv4 Pseudo header */
    can_eth_routing_ipv4_pseudo_header_t ipv4_pseudo_header;

    (void) memcpy(ipv4_pseudo_header.src_ip, p_ipv4_header->src_ip, sizeof(ipv4_pseudo_header.src_ip));
    (void) memcpy(ipv4_pseudo_header.dest_ip, p_ipv4_header->dest_ip, sizeof(ipv4_pseudo_header.dest_ip));
    ipv4_pseudo_header.zero     = 0;
    ipv4_pseudo_header.protocol = p_ipv4_header->protocol;
    ipv4_pseudo_header.data_len = udp_len;

    /* calculate pseudo IPv4 header sum */
    rm_can_eth_routing_calc_sum(&ipv4_pseudo_header, sizeof(can_eth_routing_ipv4_pseudo_header_t), p_check_sum);
}

/*******************************************************************************************************************//**
 * Create and calculate UDP IPv6 pseudo header sum
 *
 * @param[in]           p_ipv6_header       Pointer to IPv6 header
 * @param[in]           udp_len             UDP packet total len
 * @param[in, out]      p_check_sum         Pointer to sum result
 **********************************************************************************************************************/
static void rm_can_eth_routing_calc_pseudoheader_ipv6 (can_eth_routing_ipv6_header_t const * p_ipv6_header,
                                                       uint16_t                              udp_len,
                                                       uint32_t                            * p_check_sum)
{
    can_eth_routing_ipv6_pseudo_header_t ipv6_pseudo_header;

    /* The received IPv6 header is not 4-byte aligned in the RX buffer (Ethernet header is 14 bytes) */
    uint8_t const * p_header_bytes = (uint8_t const *) p_ipv6_header;

    /* Create pseudo header */
    (void) memcpy(ipv6_pseudo_header.src_ip,  /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
                  &p_header_bytes[CAN_ETH_ROUTING_IPV6_OFFSET_SRC_IP],
                  sizeof(ipv6_pseudo_header.src_ip));
    (void) memcpy(ipv6_pseudo_header.dest_ip, /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
                  &p_header_bytes[CAN_ETH_ROUTING_IPV6_OFFSET_SRC_IP + sizeof(ipv6_pseudo_header.src_ip)],
                  sizeof(ipv6_pseudo_header.dest_ip));
    (void) memset(ipv6_pseudo_header.zero, 0, sizeof(ipv6_pseudo_header.zero));

    ipv6_pseudo_header.payload_len = udp_len;
    ipv6_pseudo_header.next_header = p_ipv6_header->next_header;

    /* Calculate pseudo header checksum */
    rm_can_eth_routing_calc_sum(&ipv6_pseudo_header, sizeof(can_eth_routing_ipv6_pseudo_header_t), p_check_sum);
}

/*******************************************************************************************************************//**
 * Find duplicate ethernet header in CAN to ETH routing table and generate sequence number index table
 *
 * @param[in]     p_ctrl            Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_can_table       Pointer to CAN to ETH routing table
 **********************************************************************************************************************/
static void rm_can_eth_routing_create_seq_num_index (can_eth_routing_instance_ctrl_t   * p_ctrl,
                                                     can_eth_routing_can_table_t const * p_can_table)
{
    can_eth_routing_eth_header_t const * search_header;
    can_eth_routing_eth_header_t const * entry_header;

    for (uint8_t search_index = 0; search_index < p_can_table->numbers_of_rule; search_index++)
    {
        p_ctrl->eth_seq_num_index[search_index] = search_index;
        search_header = &(p_can_table->p_routing_table[search_index].eth_header);
        for (uint8_t entry_index = 0; entry_index < p_can_table->numbers_of_rule; entry_index++)
        {
            entry_header = &(p_can_table->p_routing_table[entry_index].eth_header);
            if ((entry_header->ipv6[0] == search_header->ipv6[0]) &&
                (entry_header->ipv6[1] == search_header->ipv6[1]) &&
                (entry_header->ipv6[2] == search_header->ipv6[2]) &&
                (entry_header->ipv6[3] == search_header->ipv6[3]) &&
                ((uint32_t) entry_header->udp_port == (uint32_t) search_header->udp_port) &&
                ((uint32_t) entry_header->stream_id_valid == (uint32_t) search_header->stream_id_valid) &&
                (entry_header->stream_id == search_header->stream_id) &&
                ((uint32_t) entry_header->ip_type == (uint32_t) search_header->ip_type) &&
                ((uint32_t) entry_header->format == (uint32_t) search_header->format))
            {
                p_ctrl->eth_seq_num_index[search_index] = entry_index;
                break;
            }
        }
    }
}

/*******************************************************************************************************************//**
 * Generate an IPv6 header based on the configured Ethernet header in the CAN-to-Ethernet routing table.
 *
 * @param[in]     p_ctrl             Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_eth_header       Pointer to configured ethernet header in CAN to ETH routing table
 * @param[out]    p_ipv6_header      Pointer to IPv6 header structure
 **********************************************************************************************************************/
static void rm_can_eth_routing_create_header_ipv6 (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                   can_eth_routing_eth_header_t const    * p_eth_header,
                                                   can_eth_routing_ipv6_header_t         * p_ipv6_header)
{
    uint16_t data_len = p_ctrl->can_rx_buffer_cnt;

    p_ipv6_header->ver_class_and_label = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(CAN_ETH_ROUTING_IPV6_VER_CLASS_LABEL); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Set Total Packet Length */
    if (CAN_ETH_ROUTING_ETH_FORMAT_UDP_NTSCF == p_eth_header->format)
    {
        p_ipv6_header->payload_len =
            (uint16_t) ((uint32_t) CAN_ETH_ROUTING_HEADER_LEN_UDP + (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_SEQNUM +
                        (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_NTSCF + (uint32_t) data_len);
    }
    else if (CAN_ETH_ROUTING_ETH_FORMAT_UDP_TSCF == p_eth_header->format)
    {
        p_ipv6_header->payload_len =
            (uint16_t) ((uint32_t) CAN_ETH_ROUTING_HEADER_LEN_UDP + (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_SEQNUM +
                        (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_TSCF + (uint32_t) data_len);
    }
    else if (CAN_ETH_ROUTING_ETH_FORMAT_UDP == p_eth_header->format)
    {
        p_ipv6_header->payload_len = (uint16_t) ((uint32_t) CAN_ETH_ROUTING_HEADER_LEN_UDP + (uint32_t) data_len);
    }
    else
    {
        /* Do nothing */
    }

    p_ipv6_header->payload_len = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ipv6_header->payload_len); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Set next header field */
    p_ipv6_header->next_header = CAN_ETH_ROUTING_PROTOCOL_UDP;

    /* Set TTL field */
    p_ipv6_header->hop_limit = CAN_ETH_ROUTING_IPV6_HOP_LIMIT;

    /* Set source/destination address */

    for (uint32_t index = 0; index < CAN_ETH_ROUTING_IPV6_LEN_WORDS; index++)
    {
        p_ipv6_header->dest_ip[index] = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(p_eth_header->ipv6[index]);              /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        p_ipv6_header->src_ip[index]  = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(p_ctrl->p_cfg->eth_src_cfg.ipv6[index]); /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Generate an IPv4 header based on the configured Ethernet header in the CAN-to-Ethernet routing table.
 *
 * @param[in]     p_ctrl             Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_eth_header       Pointer to configured ethernet header in CAN to ETH routing table
 * @param[out]    p_ipv4_header      Pointer to IPv4 header structure
 **********************************************************************************************************************/
static void rm_can_eth_routing_create_header_ipv4 (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                   can_eth_routing_eth_header_t const    * p_eth_header,
                                                   can_eth_routing_ipv4_header_t         * p_ipv4_header)
{
    uint32_t sum      = 0;
    uint16_t data_len = p_ctrl->can_rx_buffer_cnt;

    /* Set Version/Internet Header Length field */
    p_ipv4_header->ver_and_header_len = CAN_ETH_ROUTING_IPV4_VER_AND_HEADER;
    p_ipv4_header->service_type       = CAN_ETH_ROUTING_IPV4_SERVICE_TYPE;

    /* Set total package len */
    if ((uint32_t) CAN_ETH_ROUTING_ETH_FORMAT_UDP_NTSCF == (uint32_t) p_eth_header->format)
    {
        p_ipv4_header->pkt_len =
            (uint16_t) ((uint32_t) CAN_ETH_ROUTING_HEADER_LEN_IPV4 + (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_UDP +
                        (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_SEQNUM +
                        (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_NTSCF + (uint32_t) data_len);
    }
    else if ((uint32_t) CAN_ETH_ROUTING_ETH_FORMAT_UDP_TSCF == (uint32_t) p_eth_header->format)
    {
        p_ipv4_header->pkt_len =
            (uint16_t) ((uint32_t) CAN_ETH_ROUTING_HEADER_LEN_IPV4 + (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_UDP +
                        (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_SEQNUM +
                        (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_TSCF + (uint32_t) data_len);
    }
    else if ((uint32_t) CAN_ETH_ROUTING_ETH_FORMAT_UDP == (uint32_t) p_eth_header->format)
    {
        p_ipv4_header->pkt_len =
            (uint16_t) ((uint32_t) CAN_ETH_ROUTING_HEADER_LEN_IPV4 + (uint32_t) CAN_ETH_ROUTING_HEADER_LEN_UDP +
                        (uint32_t) data_len);
    }
    else
    {
        /* Do nothing */
    }

    /* Set identification */
    p_ipv4_header->id = CAN_ETH_ROUTING_IPV4_ID;

    /* Set various control flags/fragment offset */
    p_ipv4_header->fragment = CAN_ETH_ROUTING_IPV4_FRAGMENT;

    /* Set Time To Live */
    p_ipv4_header->ttl = CAN_ETH_ROUTING_IPV4_TTL;

    /* Set protocol */
    p_ipv4_header->protocol  = CAN_ETH_ROUTING_PROTOCOL_UDP;
    p_ipv4_header->check_sum = 0;
    (void) memcpy(p_ipv4_header->src_ip, p_ctrl->p_cfg->eth_src_cfg.ipv4, sizeof(p_ipv4_header->src_ip));
    (void) memcpy(p_ipv4_header->dest_ip, p_eth_header->ipv4, sizeof(p_ipv4_header->dest_ip));

    /* Endian convert */
    p_ipv4_header->pkt_len  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ipv4_header->pkt_len);  /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    p_ipv4_header->id       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ipv4_header->id);       /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    p_ipv4_header->fragment = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ipv4_header->fragment); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Calculate checksum */
    rm_can_eth_routing_calc_sum(p_ipv4_header, sizeof(can_eth_routing_ipv4_header_t), &sum);
    p_ipv4_header->check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16((uint16_t) ~sum);        /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
}

/*******************************************************************************************************************//**
 * Generate an AVTP NTSCF header based on the configured Ethernet header in the CAN-to-Ethernet routing table.
 *
 * @param[in]     p_ctrl                 Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index        Index of the matched rule in the CAN-to-Ethernet routing table.
 * @param[out]    p_ntscf_header         Pointer to NTSCF header structure.
 **********************************************************************************************************************/
static void rm_can_eth_routing_create_header_ntscf (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                    uint8_t                           can_table_index,
                                                    can_eth_routing_ntscf_header_t  * p_ntscf_header)
{
    can_eth_routing_eth_header_t const * p_eth_header =
        &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header);

    uint32_t data_len = p_ctrl->can_rx_buffer_cnt;

    /* Add subtype */
    p_ntscf_header->sub_type = CAN_ETH_ROUTING_SUBTYPE_NTSCF;

    /* Add data len and valid flag*/
    p_ntscf_header->data_len_msb = (uint8_t) (((uint32_t) p_eth_header->stream_id_valid << 7) |
                                              ((uint32_t) data_len >> (uint32_t) 8));
    p_ntscf_header->data_len_lsb = (uint8_t) data_len;

    /* Add stream ID */
    p_ntscf_header->stream_id[1] = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32((uint32_t) p_eth_header->stream_id);    /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    p_ntscf_header->stream_id[0] =
        (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32((uint32_t) (p_eth_header->stream_id >> CAN_ETH_ROUTING_SHIFT_32)); /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Add sequence number */
    p_ntscf_header->seq_num = rm_can_eth_routing_get_seq_num(p_ctrl, can_table_index);
}

/*******************************************************************************************************************//**
 * Generate an AVTP TSCF header based on the configured Ethernet header in the CAN-to-Ethernet routing table.
 *
 * @param[in]     p_ctrl                 Pointer to CAN-ETH Routing instance control block
 * @param[in]     can_table_index        Index of the matched rule in the CAN-to-Ethernet routing table.
 * @param[out]    p_tscf_header          Pointer to TSCF header structure
 **********************************************************************************************************************/
static void rm_can_eth_routing_create_header_tscf (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                   uint8_t                           can_table_index,
                                                   can_eth_routing_tscf_header_t   * p_tscf_header)
{
    can_eth_routing_eth_header_t const * p_eth_header =
        &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header);
    uint32_t data_len = p_ctrl->can_rx_buffer_cnt;

    /* get gPTPTime, time stamp currently not supported */
    p_tscf_header->tv_mr_ver_sv        = 0;
    p_tscf_header->timestamp_uncertain = CAN_ETH_ROUTING_TSCF_TU_MSK;
    p_tscf_header->timestamp           = 0;

    /* Add sub type */
    p_tscf_header->sub_type = CAN_ETH_ROUTING_SUBTYPE_TSCF;

    /* Add stream ID */
    p_tscf_header->tv_mr_ver_sv |= (uint8_t) p_eth_header->stream_id_valid << CAN_ETH_ROUTING_TSCF_SV_POS;
    p_tscf_header->stream_id[1]  = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32((uint32_t) p_eth_header->stream_id);    /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    p_tscf_header->stream_id[0]  =
        (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32((uint32_t) (p_eth_header->stream_id >> CAN_ETH_ROUTING_SHIFT_32)); /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Set reserved to 0 */
    p_tscf_header->reserved  = 0;
    p_tscf_header->reserved1 = 0;

    /* Add Data Length */
    p_tscf_header->stream_data_len = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(data_len); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Add sequence number */
    p_tscf_header->seq_num = rm_can_eth_routing_get_seq_num(p_ctrl, can_table_index);
}

/*******************************************************************************************************************//**
 * Create and add IPv6 header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_ipv6 (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t const * p_eth_header =
        &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header);
    can_eth_routing_udp_header_t  udp_header;
    can_eth_routing_ipv6_header_t ipv6_header;
    uint32_t check_sum  = 0;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_IPV6); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create IPv6 Header */
    rm_can_eth_routing_create_header_ipv6(p_ctrl, p_eth_header, &ipv6_header);

    /* Create UDP Header */
    udp_header.dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_eth_header->udp_port);              /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.src_port  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ctrl->p_cfg->eth_src_cfg.udp_port); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.len       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(                                      /* PRQA S 1710, 3469, 4443 # Advisory D-4.5, Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        CAN_ETH_ROUTING_HEADER_LEN_UDP + p_ctrl->can_rx_buffer_cnt);
    udp_header.check_sum = 0;

    /* Sum pseudo header */
    rm_can_eth_routing_calc_pseudoheader_ipv6(&ipv6_header, udp_header.len, &check_sum);

    /* Sum UDP header */
    rm_can_eth_routing_calc_sum(&udp_header, sizeof(can_eth_routing_udp_header_t), &check_sum);

    /* Sum data */
    rm_can_eth_routing_calc_sum(p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt, &check_sum);

    /* Calculate UDP checksum */
    udp_header.check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16((uint16_t) ~check_sum); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    if (0U == udp_header.check_sum)
    {
        udp_header.check_sum = CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE;
    }

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy IPv6 to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ipv6_header, sizeof(can_eth_routing_ipv6_header_t));

    /* Copy UDP to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &udp_header, sizeof(can_eth_routing_udp_header_t));
}

/*******************************************************************************************************************//**
 * Create and add IPv4 header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_ipv4 (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t const * p_eth_header =
        &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header);
    can_eth_routing_udp_header_t  udp_header;
    can_eth_routing_ipv4_header_t ipv4_header;
    uint32_t check_sum  = 0;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_IPV4); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create IPv4 Header */
    rm_can_eth_routing_create_header_ipv4(p_ctrl, p_eth_header, &ipv4_header);

    /* Create UDP Header */
    udp_header.dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_eth_header->udp_port);              /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.src_port  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ctrl->p_cfg->eth_src_cfg.udp_port); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.len       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(                                      /* PRQA S 1710, 3469, 4443 # Advisory D-4.5, Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        CAN_ETH_ROUTING_HEADER_LEN_UDP + p_ctrl->can_rx_buffer_cnt);
    udp_header.check_sum = 0;

    /* Sum pseudo header */
    rm_can_eth_routing_calc_pseudoheader_ipv4(&ipv4_header, udp_header.len, &check_sum);

    /* Sum UDP header */
    rm_can_eth_routing_calc_sum(&udp_header, sizeof(can_eth_routing_udp_header_t), &check_sum);

    /* Sum CAN data */
    rm_can_eth_routing_calc_sum(p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt, &check_sum);

    /* UDP checksum result */
    udp_header.check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(~check_sum); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    if (0U == udp_header.check_sum)
    {
        udp_header.check_sum = CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE;
    }

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy IPv4 Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ipv4_header, sizeof(can_eth_routing_ipv4_header_t));

    /* Copy UDP Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &udp_header, sizeof(can_eth_routing_udp_header_t));
}

/*******************************************************************************************************************//**
 * Create and add IPv6 AVTP TSCF header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/

static void rm_can_eth_routing_add_eth_ipv6_tscf (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t * p_eth_header = &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header); /* PRQA S 3678 # Advisory R-8.13 */
    can_eth_routing_tscf_header_t  tscf_header;
    can_eth_routing_udp_header_t   udp_header;
    can_eth_routing_ipv6_header_t  ipv6_header;
    uint32_t encap_seq_num;
    uint32_t check_sum  = 0;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_IPV6); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create IPv6 Header */
    rm_can_eth_routing_create_header_ipv6(p_ctrl, p_eth_header, &ipv6_header);

    /* Create TSCF Header */
    rm_can_eth_routing_create_header_tscf(p_ctrl, can_table_index, &tscf_header);

    /* Create UDP Header */
    udp_header.dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_eth_header->udp_port);                                             /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.src_port  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ctrl->p_cfg->eth_src_cfg.udp_port);                                /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.len       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_HEADER_LEN_UDP + CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + /* PRQA S 1710, 3469, 4443 # Advisory D-4.5, Advisory D-4.9, DP_MSR_R-10.3_UC1 */
                                                                   CAN_ETH_ROUTING_HEADER_LEN_TSCF +
                                                                   p_ctrl->can_rx_buffer_cnt);
    udp_header.check_sum = 0;

    /* Get Encapsulation sequence number */
    encap_seq_num = rm_can_eth_routing_get_encap_seq_num(p_ctrl, can_table_index);

    /* Sum pseudo header */
    rm_can_eth_routing_calc_pseudoheader_ipv6(&ipv6_header, udp_header.len, &check_sum);

    /* Sum UDP header  */
    rm_can_eth_routing_calc_sum(&udp_header, sizeof(can_eth_routing_udp_header_t), &check_sum);

    /* Sum Encapsulation sequence number */
    rm_can_eth_routing_calc_sum(&encap_seq_num, sizeof(uint32_t), &check_sum);

    /* Sum AVTP TSCF header */
    rm_can_eth_routing_calc_sum(&tscf_header, sizeof(can_eth_routing_tscf_header_t), &check_sum);

    /* Sum data */
    rm_can_eth_routing_calc_sum(p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt, &check_sum);

    /* Calculate UDP checksum */
    udp_header.check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16((uint16_t) ~check_sum); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    if (0U == udp_header.check_sum)
    {
        udp_header.check_sum = CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE;
    }

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy IPv6 to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ipv6_header, sizeof(can_eth_routing_ipv6_header_t));

    /* Copy UDP to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &udp_header, sizeof(can_eth_routing_udp_header_t));

    /* Copy encapsulation number to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &encap_seq_num, sizeof(uint32_t));

    /* Copy TSCF AVTP to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &tscf_header, sizeof(can_eth_routing_tscf_header_t));
}

/*******************************************************************************************************************//**
 * Create and add IPv4 AVTP TSCF header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_ipv4_tscf (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t * p_eth_header = &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header); /* PRQA S 3678 # Advisory R-8.13 */
    can_eth_routing_tscf_header_t  tscf_header;
    can_eth_routing_udp_header_t   udp_header;
    can_eth_routing_ipv4_header_t  ipv4_header;
    uint32_t encap_seq_num;
    uint32_t check_sum  = 0;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_IPV4); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create IPv4 Header */
    rm_can_eth_routing_create_header_ipv4(p_ctrl, p_eth_header, &ipv4_header);

    /* Create TSCF Header */
    rm_can_eth_routing_create_header_tscf(p_ctrl, can_table_index, &tscf_header);

    /* Create UDP Header */
    udp_header.dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_eth_header->udp_port);                                             /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.src_port  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ctrl->p_cfg->eth_src_cfg.udp_port);                                /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.len       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_HEADER_LEN_UDP + CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + /* PRQA S 1710, 3469, 4443 # Advisory D-4.5, Advisory D-4.9, DP_MSR_R-10.3_UC1 */
                                                                   CAN_ETH_ROUTING_HEADER_LEN_TSCF +
                                                                   p_ctrl->can_rx_buffer_cnt);
    udp_header.check_sum = 0;

    /* Get Encapsulation sequence number */
    encap_seq_num = rm_can_eth_routing_get_encap_seq_num(p_ctrl, can_table_index);

    /* Sum pseudo header */
    rm_can_eth_routing_calc_pseudoheader_ipv4(&ipv4_header, udp_header.len, &check_sum);

    /* Sum UDP header  */
    rm_can_eth_routing_calc_sum(&udp_header, sizeof(can_eth_routing_udp_header_t), &check_sum);

    /* Sum encapsulation sequence number */
    rm_can_eth_routing_calc_sum(&encap_seq_num, sizeof(uint32_t), &check_sum);

    /* Sum TSCF AVTP header */
    rm_can_eth_routing_calc_sum(&tscf_header, sizeof(can_eth_routing_tscf_header_t), &check_sum);

    /* Sum CAN data */
    rm_can_eth_routing_calc_sum(p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt, &check_sum);

    /* UDP checksum result */
    udp_header.check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(~check_sum); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    if (0U == udp_header.check_sum)
    {
        udp_header.check_sum = CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE;
    }

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy IPv4 Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ipv4_header, sizeof(can_eth_routing_ipv4_header_t));

    /* Copy UDP Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &udp_header, sizeof(can_eth_routing_udp_header_t));

    /* Copy Encapsulation sequence number to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &encap_seq_num, sizeof(uint32_t));

    /* Copy AVTP TSCF Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &tscf_header, sizeof(can_eth_routing_tscf_header_t));
}

/*******************************************************************************************************************//**
 * Create and add IPv6 AVTP NTSCF header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_ipv6_ntscf (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t * p_eth_header = &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header); /* PRQA S 3678 # Advisory R-8.13 */
    can_eth_routing_ntscf_header_t ntscf_header;
    can_eth_routing_udp_header_t   udp_header;
    can_eth_routing_ipv6_header_t  ipv6_header;
    uint32_t encap_seq_num;
    uint32_t check_sum  = 0;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_IPV6); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create IPv6 Header */
    rm_can_eth_routing_create_header_ipv6(p_ctrl, p_eth_header, &ipv6_header);

    /* Create NTSCF Header */
    rm_can_eth_routing_create_header_ntscf(p_ctrl, can_table_index, &ntscf_header);

    /* Create UDP Header */
    udp_header.dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_eth_header->udp_port);                                             /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.src_port  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ctrl->p_cfg->eth_src_cfg.udp_port);                                /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.len       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_HEADER_LEN_UDP + CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + /* PRQA S 1710, 3469, 4443 # Advisory D-4.5, Advisory D-4.9, DP_MSR_R-10.3_UC1 */
                                                                   CAN_ETH_ROUTING_HEADER_LEN_NTSCF +
                                                                   p_ctrl->can_rx_buffer_cnt);
    udp_header.check_sum = 0;

    /* Get Encapsulation sequence number */
    encap_seq_num = rm_can_eth_routing_get_encap_seq_num(p_ctrl, can_table_index);

    /* Sum pseudo header checksum */
    rm_can_eth_routing_calc_pseudoheader_ipv6(&ipv6_header, udp_header.len, &check_sum);

    /* Sum UDP checksum  */
    rm_can_eth_routing_calc_sum(&udp_header, sizeof(can_eth_routing_udp_header_t), &check_sum);

    /* Sum Encapsulation sequence number checksum  */
    rm_can_eth_routing_calc_sum(&encap_seq_num, sizeof(uint32_t), &check_sum);

    /* Sum AVTP NTSCF checksum  */
    rm_can_eth_routing_calc_sum(&ntscf_header, sizeof(can_eth_routing_ntscf_header_t), &check_sum);

    /* Sum data checksum */
    rm_can_eth_routing_calc_sum(p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt, &check_sum);

    /* Calculate UDP checksum */
    udp_header.check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16((uint16_t) ~check_sum); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    if (0U == udp_header.check_sum)
    {
        udp_header.check_sum = CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE;
    }

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy IPv6 to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ipv6_header, sizeof(can_eth_routing_ipv6_header_t));

    /* Copy UDP to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &udp_header, sizeof(can_eth_routing_udp_header_t));

    /* Copy encapsulation number to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &encap_seq_num, sizeof(uint32_t));

    /* Copy NTSCF AVTP to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ntscf_header, sizeof(can_eth_routing_ntscf_header_t));
}

/*******************************************************************************************************************//**
 * Create and add IPv4 AVTP NTSCF header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_ipv4_ntscf (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t * p_eth_header = &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header); /* PRQA S 3678 # Advisory R-8.13 */
    can_eth_routing_ntscf_header_t ntscf_header;
    can_eth_routing_udp_header_t   udp_header;
    can_eth_routing_ipv4_header_t  ipv4_header;
    uint32_t encap_seq_num;
    uint32_t check_sum  = 0;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_IPV4); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create IPv4 Header */
    rm_can_eth_routing_create_header_ipv4(p_ctrl, p_eth_header, &ipv4_header);

    /* Create NTSCF Header */
    rm_can_eth_routing_create_header_ntscf(p_ctrl, can_table_index, &ntscf_header);

    /* Create UDP Header */
    udp_header.dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_eth_header->udp_port);                                             /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.src_port  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ctrl->p_cfg->eth_src_cfg.udp_port);                                /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    udp_header.len       = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_HEADER_LEN_UDP + CAN_ETH_ROUTING_HEADER_LEN_SEQNUM + /* PRQA S 1710, 3469, 4443 # Advisory D-4.5, Advisory D-4.9, DP_MSR_R-10.3_UC1 */
                                                                   CAN_ETH_ROUTING_HEADER_LEN_NTSCF +
                                                                   p_ctrl->can_rx_buffer_cnt);
    udp_header.check_sum = 0;

    /* Get Encapsulation sequence number */
    encap_seq_num = rm_can_eth_routing_get_encap_seq_num(p_ctrl, can_table_index);

    /* Sum pseudo header */
    rm_can_eth_routing_calc_pseudoheader_ipv4(&ipv4_header, udp_header.len, &check_sum);

    /* Sum UDP header  */
    rm_can_eth_routing_calc_sum(&udp_header, sizeof(can_eth_routing_udp_header_t), &check_sum);

    /* Sum encapsulation sequence number */
    rm_can_eth_routing_calc_sum(&encap_seq_num, sizeof(uint32_t), &check_sum);

    /* Sum NTSCF AVTP header */
    rm_can_eth_routing_calc_sum(&ntscf_header, sizeof(can_eth_routing_ntscf_header_t), &check_sum);

    /* Sum CAN data */
    rm_can_eth_routing_calc_sum(p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt, &check_sum);

    /* UDP checksum result */
    udp_header.check_sum = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(~check_sum); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    if (0U == udp_header.check_sum)
    {
        udp_header.check_sum = CAN_ETH_ROUTING_UDP_CHECKSUM_REPLACE;
    }

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy IPv4 Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ipv4_header, sizeof(can_eth_routing_ipv4_header_t));

    /* Copy UDP Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &udp_header, sizeof(can_eth_routing_udp_header_t));

    /* Copy Encapsulation sequence number to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &encap_seq_num, sizeof(uint32_t));

    /* Copy AVTP NTSCF Header to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ntscf_header, sizeof(can_eth_routing_ntscf_header_t));
}

/*******************************************************************************************************************//**
 * Create and add AVTP NTSCF header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_ntscf (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_ntscf_header_t ntscf_header;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_AVTP); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create NTSCF Header */
    rm_can_eth_routing_create_header_ntscf(p_ctrl, can_table_index, &ntscf_header);

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy header to Ethernet TX buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ntscf_header, sizeof(can_eth_routing_ntscf_header_t));
}

/*******************************************************************************************************************//**
 * Create and add AVTP TSCF header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_eth_tscf (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_tscf_header_t tscf_header;
    uint16_t ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_AVTP); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Create TSCF Header */
    rm_can_eth_routing_create_header_tscf(p_ctrl, can_table_index, &tscf_header);

    /* Copy Ethertype to Ethernet TX Buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &ether_type, sizeof(uint16_t));

    /* Copy header to Ethernet TX buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, &tscf_header, sizeof(can_eth_routing_tscf_header_t));
}

/*******************************************************************************************************************//**
 * Create and add 802.1Q VLAN ID header to Ethernet TX Buffer.
 *
 * @param[in]     p_ctrl             Pointer to CAN-ETH Routing instance control block.
 * @param[in]     vlan_id            VLAN ID to add.
 **********************************************************************************************************************/
static void rm_can_eth_routing_add_vlan (can_eth_routing_instance_ctrl_t * p_ctrl, uint16_t vlan_id)
{
    can_eth_routing_vlan_header_t vlan_header;
    vlan_header.ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(CAN_ETH_ROUTING_ETHERTYPE_8021Q); /* PRQA S 3469, 4447 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    vlan_header.vlan_id    = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(vlan_id);                         /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    rm_can_eth_routing_append_eth_tx(p_ctrl, &vlan_header, sizeof(can_eth_routing_vlan_header_t));
}

/*******************************************************************************************************************//**
 * Create Ethernet header frame from matched routing rule
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     can_table_index            Index of the matched rule in the CAN-to-Ethernet routing table.
 *
 * @retval  FSP_SUCCESS                     Ethernet frame created successfully.
 * @retval  FSP_ERR_INVALID_SIZE            Size of Ethernet frame exceeds TX buffer size.
 **********************************************************************************************************************/
static fsp_err_t rm_can_eth_routing_create_eth_frame (can_eth_routing_instance_ctrl_t * p_ctrl, uint8_t can_table_index)
{
    can_eth_routing_eth_header_t * p_eth_header = &(p_ctrl->p_can_table->p_routing_table[can_table_index].eth_header); /* PRQA S 3678 # Advisory R-8.13 */

    uint32_t total_size = rm_can_eth_calc_eth_size(p_ctrl, p_eth_header);
    FSP_ERROR_RETURN(total_size <= p_ctrl->eth_tx_buffer_size, FSP_ERR_INVALID_SIZE);

    /* Add destination MAC address */
    rm_can_eth_routing_append_eth_tx(p_ctrl, p_eth_header->mac, CAN_ETH_ROUTING_MAC_LEN_BYTES);

    /* Add source MAC address */
    rm_can_eth_routing_append_eth_tx(p_ctrl, p_ctrl->p_cfg->eth_src_cfg.mac, CAN_ETH_ROUTING_MAC_LEN_BYTES);

    if (p_eth_header->vlan_id != 0U)
    {
        /* Add 802.1Q VLAN Header */
        rm_can_eth_routing_add_vlan(p_ctrl, p_eth_header->vlan_id);
    }

    switch (p_eth_header->format)
    {
        case CAN_ETH_ROUTING_ETH_FORMAT_IEEE1722_NTSCF:
        {
            rm_can_eth_routing_add_eth_ntscf(p_ctrl, can_table_index);
            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_IEEE1722_TSCF:
        {
            rm_can_eth_routing_add_eth_tscf(p_ctrl, can_table_index);
            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_UDP_NTSCF:
        {
            if (CAN_ETH_ROUTING_IP_TYPE_IPV4 == p_eth_header->ip_type)
            {
                rm_can_eth_routing_add_eth_ipv4_ntscf(p_ctrl, can_table_index);
            }
            else
            {
                rm_can_eth_routing_add_eth_ipv6_ntscf(p_ctrl, can_table_index);
            }

            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_UDP_TSCF:
        {
            if (CAN_ETH_ROUTING_IP_TYPE_IPV4 == p_eth_header->ip_type)
            {
                rm_can_eth_routing_add_eth_ipv4_tscf(p_ctrl, can_table_index);
            }
            else
            {
                rm_can_eth_routing_add_eth_ipv6_tscf(p_ctrl, can_table_index);
            }

            break;
        }

        case CAN_ETH_ROUTING_ETH_FORMAT_UDP:
        {
            if (CAN_ETH_ROUTING_IP_TYPE_IPV4 == p_eth_header->ip_type)
            {
                rm_can_eth_routing_add_eth_ipv4(p_ctrl, can_table_index);
            }
            else
            {
                rm_can_eth_routing_add_eth_ipv6(p_ctrl, can_table_index);
            }

            break;
        }

        default:
        {
            /* No header is added. Use IEEE 802.3 frame format */
            uint16_t data_len = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16((uint16_t) p_ctrl->can_rx_buffer_cnt); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
            rm_can_eth_routing_append_eth_tx(p_ctrl, &data_len, sizeof(uint16_t));
            break;
        }
    }

    /* Add data to Ethernet TX buffer */
    rm_can_eth_routing_append_eth_tx(p_ctrl, p_ctrl->p_can_rx_buffer, p_ctrl->can_rx_buffer_cnt);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Write Ethernet frame
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 **********************************************************************************************************************/
static fsp_err_t rm_can_eth_routing_eth_write (can_eth_routing_instance_ctrl_t const * p_ctrl)
{
    fsp_err_t err;

    err = p_ctrl->p_eth->p_api->write(p_ctrl->p_eth->p_ctrl, p_ctrl->p_eth_tx_buffer, p_ctrl->eth_tx_buffer_cnt);

    return err;
}

/*******************************************************************************************************************//**
 * Add received CAN frame to RX Buffer
 *
 * @param[in]     p_ctrl                     Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_can_frame                Pointer to CAN frame data structure.
 *
 * @retval  FSP_SUCCESS                     CAN frame added to RX buffer successfully.
 * @retval  FSP_ERR_INVALID_SIZE            Size of CAN frame exceeds RX buffer size.
 **********************************************************************************************************************/
static fsp_err_t rm_can_eth_routing_add_can_rx_data (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                     can_frame_t const               * p_can_frame)
{
    /* Retrieve CANID and DLC */
    uint32_t can_id  = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(p_can_frame->id);               /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    uint32_t can_dlc = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(p_can_frame->data_length_code); /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Calculate total size needed to add data */
    uint32_t total_size = sizeof(uint32_t) + sizeof(uint32_t) + p_can_frame->data_length_code;
    FSP_ERROR_RETURN(total_size <= p_ctrl->can_rx_buffer_size, FSP_ERR_INVALID_SIZE);

    /* Copy ID, DLC and Data to rx buffer */
    rm_can_eth_routing_append_can_rx(p_ctrl, &can_id, sizeof(uint32_t));
    rm_can_eth_routing_append_can_rx(p_ctrl, &can_dlc, sizeof(uint32_t));
    rm_can_eth_routing_append_can_rx(p_ctrl, p_can_frame->data, p_can_frame->data_length_code);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check IPv6 address match the filter
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_ipv6                Pointer to IPv6 memory block.
 *
 * @retval  true        Address match, accept the frame
 * @retval  false       Address doesn't match, reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE bool rm_can_eth_routing_filter_src_ipv6 (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                         uint32_t const                        * p_ipv6)
{
    can_eth_routing_src_ipv6_filter_t const * p_ipv6_filter = p_ctrl->p_cfg->p_src_ipv6_filter;

    if (p_ipv6_filter->number_of_filter == 0U)
    {

        /* Skip source IPv6 filter */
        return true;
    }

    /* Search source IPv6 table */
    for (uint32_t entry = 0; entry < p_ipv6_filter->number_of_filter; entry++)
    {
        if (0U ==
            (uint32_t) memcmp(p_ipv6, p_ipv6_filter->p_ipv6_table[entry],
                              CAN_ETH_ROUTING_IPV6_LEN_WORDS * sizeof(uint32_t)))
        {
            return true;
        }
    }

    return false;
}

/*******************************************************************************************************************//**
 * Check IPv4 address match the filter
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_ipv4                Pointer to IPv4 memory block.
 *
 * @retval  true        Address match, accept the frame
 * @retval  false       Address doesn't match, reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE bool rm_can_eth_routing_filter_src_ipv4 (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                         uint8_t const                         * p_ipv4)
{
    can_eth_routing_src_ipv4_filter_t const * p_ipv4_filter = p_ctrl->p_cfg->p_src_ipv4_filter;

    if (p_ipv4_filter->number_of_filter == 0U)
    {

        /* Skip source IPv4 filter */
        return true;
    }

    /* Search source IPv4 table */
    for (uint32_t entry = 0; entry < p_ipv4_filter->number_of_filter; entry++)
    {
        if (0U == (uint32_t) memcmp(p_ipv4, p_ipv4_filter->p_ipv4_table[entry], CAN_ETH_ROUTING_IPV4_LEN_BYTES))
        {
            return true;
        }
    }

    return false;
}

/*******************************************************************************************************************//**
 * Check VLAN ID match the filter
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     vlan_id               VLAN ID to check
 *
 * @retval  true        ID match, accept the frame
 * @retval  false       ID doesn't match, reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE bool rm_can_eth_routing_filter_vlan (can_eth_routing_instance_ctrl_t const * p_ctrl, uint16_t vlan_id)
{
    can_eth_routing_vlan_filter_t const * p_vlan_filter = p_ctrl->p_cfg->p_vlan_filter;

    if (p_vlan_filter->number_of_filter == 0U)
    {

        /* Skip the filter */
        return true;
    }

    /* Search VLAN table */
    for (uint32_t entry = 0; entry < p_vlan_filter->number_of_filter; entry++)
    {
        if (vlan_id == p_vlan_filter->p_vlan_table[entry])
        {
            return true;
        }
    }

    return false;
}

/*******************************************************************************************************************//**
 * Check MAC address match the filter
 *
 * @param[in]     p_ctrl                Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_src_mac                 Pointer to source MAC address memory block
 *
 * @retval  true        Address match, accept the frame
 * @retval  false       Address doesn't match, reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE bool rm_can_eth_routing_filter_src_mac (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                        uint8_t const                         * p_src_mac)
{
    can_eth_routing_src_mac_filter_t const * p_mac_filter = p_ctrl->p_cfg->p_src_mac_filter;

    if (p_mac_filter->number_of_filter == 0U)
    {

        /* Skip the filter */
        return true;
    }

    for (uint32_t index = 0; index < p_mac_filter->number_of_filter; index++)
    {
        if (0U == (uint32_t) memcmp(p_src_mac, p_mac_filter->p_mac_table[index], CAN_ETH_ROUTING_MAC_LEN_BYTES))
        {
            return true;
        }
    }

    return false;
}

/*******************************************************************************************************************//**
 * Check stream ID match the filter
 *
 * @param[in]     p_ctrl                   Pointer to CAN-ETH Routing instance control block.
 * @param[in]     streamid                 Stream ID to check
 *
 * @retval  true        ID match, accept the frame
 * @retval  false       ID doesn't match, reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE bool rm_can_eth_routing_filter_streamid (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                         uint64_t                                streamid)
{
    can_eth_routing_streamid_filter_t const * p_filter = p_ctrl->p_cfg->p_streamid_filter;

    if (p_filter->number_of_filter == 0U)
    {

        /* No filter entry, accept all frames */
        return true;
    }

    for (uint32_t index = 0; index < p_filter->number_of_filter; index++)
    {
        if (streamid == p_filter->p_streamid_table[index])
        {

            /* StreamID matched */
            return true;
        }
    }

    /* StreamID not match */
    return false;
}

/*******************************************************************************************************************//**
 * Verify the received data is IPv6 UDP format and get the payload length
 *
 * @param[in]     p_ctrl                   Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_buf                    Pointer to Ethernet frame
 * @param[out]    p_payload_len            Pointer to memory block store data payload length
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE              No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_FILTER        Frame doesn't pass the filter. Reject the frame
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_INVALID       Frame is invalid/not supported. Reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_ipv6udp (
    can_eth_routing_instance_ctrl_t const * p_ctrl,
    uint8_t const                         * p_buf,
    uint32_t                              * p_payload_len)
{
    can_eth_routing_event_t              event         = CAN_ETH_ROUTING_EVENT_NONE;
    can_eth_routing_ipv6_header_t      * p_ipv6_header = (can_eth_routing_ipv6_header_t *) p_buf; /* PRQA S 0311, 3305, 0310, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2, Advisory R-8.13 */
    can_eth_routing_udp_header_t const * p_udp_header;
    uint32_t ver_class_and_label;
    uint32_t checksum;
    uint32_t ipv6_class_label;
    uint16_t pkt_len;
    uint32_t payload_len = 0;
    uint32_t remain_byte;
    uint16_t udp_dest_port;
    uint32_t offset = 0U;

    /* Get Remaining processed bytes */
    remain_byte = p_ctrl->eth_rx_buffer_cnt;

    (void) memcpy((void *) &ver_class_and_label, (const void *) p_buf, sizeof(uint32_t));   /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */

    /* Get UDP Package length */
    pkt_len          = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ipv6_header->payload_len); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    ipv6_class_label = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(ver_class_and_label);        /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /*
     *   Validation of the IPv6 header
     *   The version field is 0x6. Traffic Class and Flow Label field are both 0x0. (IP options are not allowed)
     *   Validation of IPv6 data length field value
     *     >= [UDP header length]
     *     <= Received data length after IPv6 header
     *   Next Header field value is UDP.
     */
    if ((CAN_ETH_ROUTING_IPV6_VER_CLASS_LABEL == ipv6_class_label) &&
        (CAN_ETH_ROUTING_PROTOCOL_UDP == p_ipv6_header->next_header) &&
        (pkt_len >= CAN_ETH_ROUTING_HEADER_LEN_UDP) &&
        (pkt_len <= (remain_byte - CAN_ETH_ROUTING_HEADER_LEN_IPV6)))
    {
        /* Get IPv6 address */
        uint32_t ipv6[CAN_ETH_ROUTING_IPV6_LEN_WORDS];
        for (uint32_t index = 0; index < CAN_ETH_ROUTING_IPV6_LEN_WORDS; index++)
        {
            uint32_t src_ip_raw;
            offset = CAN_ETH_ROUTING_IPV6_OFFSET_SRC_IP + (index * sizeof(uint32_t));
            (void) memcpy((void *) &src_ip_raw, (const void *) &p_buf[offset], sizeof(uint32_t)); /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */
            ipv6[index] = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(src_ip_raw);                    /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        }

        /* Check IPv6 Filter table */
        if (!rm_can_eth_routing_filter_src_ipv6(p_ctrl, ipv6))
        {
            event = CAN_ETH_ROUTING_EVENT_ETH_FILTER;
        }
    }
    else
    {
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }

    if (CAN_ETH_ROUTING_EVENT_NONE == event)
    {
        /* Get UDP information */
        offset        = sizeof(can_eth_routing_ipv6_header_t);
        p_udp_header  = (can_eth_routing_udp_header_t *) (&p_buf[offset]);                /* PRQA S 0311, 3305, 0310 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */
        payload_len   = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_udp_header->len);       /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        udp_dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_udp_header->dest_port); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

        /* Verify UDP data length and port */
        if ((udp_dest_port == p_ctrl->p_cfg->eth_src_cfg.udp_port) &&
            (payload_len <= (remain_byte - CAN_ETH_ROUTING_HEADER_LEN_IPV6)) &&
            (payload_len >= CAN_ETH_ROUTING_HEADER_LEN_UDP))
        {
            /* If checksum = 0, skip verify checksum */
            if (p_udp_header->check_sum != 0U)
            {
                checksum = 0;

                /* Verify checksum */
                rm_can_eth_routing_calc_pseudoheader_ipv6(p_ipv6_header, p_udp_header->len, &checksum);
                rm_can_eth_routing_calc_sum(p_udp_header, pkt_len, &checksum);
                if (CAN_ETH_ROUTING_EXPECT_CHECKSUM != checksum)
                {
                    /* Invalid checksum detected */
                    event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
                }
            }
        }
        else
        {
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
    }

    /* Get payload length */
    *p_payload_len = payload_len - CAN_ETH_ROUTING_HEADER_LEN_UDP;

    return event;
}

/*******************************************************************************************************************//**
 * Verify the received data is IPv4 UDP format and get the payload length
 *
 * @param[in]     p_ctrl                   Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_buf                    Pointer to Ethernet frame
 * @param[out]    p_payload_len            Pointer to memory block store data payload length
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE              No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_FILTER        Frame doesn't pass the filter. Reject the frame
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_INVALID       Frame is invalid/not supported. Reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_ipv4udp (
    can_eth_routing_instance_ctrl_t const * p_ctrl,
    uint8_t const                         * p_buf,
    uint32_t                              * p_payload_len)
{
    can_eth_routing_event_t              event         = CAN_ETH_ROUTING_EVENT_NONE;
    can_eth_routing_ipv4_header_t      * p_ipv4_header = (can_eth_routing_ipv4_header_t *) p_buf; /* PRQA S 0311, 3305, 0310, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2, Advisory R-8.13 */
    can_eth_routing_udp_header_t const * p_udp_header;
    uint32_t payload_len = 0;
    uint16_t fragment;
    uint16_t pkt_len;
    uint32_t checksum;
    uint32_t remain_byte;
    uint16_t udp_dest_port;
    uint32_t offset = 0U;

    /* Get Remaining processed bytes */
    remain_byte = p_ctrl->eth_rx_buffer_cnt;

    /* Get UDP Package length */
    pkt_len  = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_ipv4_header->pkt_len);    /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    fragment = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16((p_ipv4_header->fragment)); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /*
     *   Validation of the IPv4 header
     *   The version field is 0x4 and the IHL field value is 0x5. (IP options are not allowed)
     *   MF and fragment offset field value.
     *   Validation of IPv4 data length field value
     *     >= ([IPv4 header length] + [UDP header length])
     *     <= Received data length from IPv4 header
     *   Protocol field value is UDP.
     */
    if ((CAN_ETH_ROUTING_IPV4_VER_AND_HEADER == p_ipv4_header->ver_and_header_len) &&
        (0U == (fragment & CAN_ETH_ROUTING_IPV4_FRAGMENT_MSK)) &&
        (CAN_ETH_ROUTING_PROTOCOL_UDP == p_ipv4_header->protocol) &&
        (pkt_len >= CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4UDP) &&
        (pkt_len <= remain_byte))
    {
        checksum = 0;
        rm_can_eth_routing_calc_sum(p_ipv4_header, sizeof(can_eth_routing_ipv4_header_t), &checksum);
        if (CAN_ETH_ROUTING_EXPECT_CHECKSUM != checksum)
        {
            /* Invalid checksum detected */
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
    }
    else
    {
        /* Invalid IPv4 header detected */
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }

    if (CAN_ETH_ROUTING_EVENT_NONE == event)
    {
        /* Check IPv4 Filter table */
        if (!rm_can_eth_routing_filter_src_ipv4(p_ctrl, p_ipv4_header->src_ip))
        {
            event = CAN_ETH_ROUTING_EVENT_ETH_FILTER;
        }
    }

    /* Check if error event is detected */
    if (CAN_ETH_ROUTING_EVENT_NONE == event)
    {
        /* Get UDP information */
        offset        = sizeof(can_eth_routing_ipv4_header_t);
        p_udp_header  = (can_eth_routing_udp_header_t *) (&p_buf[offset]);                /* PRQA S 0311, 3305, 0310 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */
        payload_len   = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_udp_header->len);       /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
        udp_dest_port = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_udp_header->dest_port); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

        /* Verify UDP data length and port */
        if ((udp_dest_port == p_ctrl->p_cfg->eth_src_cfg.udp_port) &&
            (payload_len <= (remain_byte - CAN_ETH_ROUTING_HEADER_LEN_IPV4)) &&
            (payload_len >= CAN_ETH_ROUTING_HEADER_LEN_UDP))
        {
            /* If checksum = 0, skip verify checksum */
            if (p_udp_header->check_sum != 0U)
            {
                checksum = 0;

                /* Verify checksum */
                rm_can_eth_routing_calc_pseudoheader_ipv4(p_ipv4_header, p_udp_header->len, &checksum);
                rm_can_eth_routing_calc_sum(p_udp_header, (uint16_t) payload_len, &checksum);
                if (CAN_ETH_ROUTING_EXPECT_CHECKSUM != checksum)
                {
                    /* Invalid checksum detected */
                    event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
                }
            }
        }
        else
        {
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
    }

    /* Get payload length */
    *p_payload_len = payload_len - CAN_ETH_ROUTING_HEADER_LEN_UDP;

    return event;
}

/*******************************************************************************************************************//**
 * Verify the header is TSCF format and get the payload length
 *
 * @param[in]     p_ctrl                   Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_buf                    Pointer to header
 * @param[out]    p_payload_len            Pointer to memory block store data payload length
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE          No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_FILTER        Frame doesn't pass the filter. Reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_tscf (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                       uint8_t const                         * p_buf,
                                                                       uint32_t                              * p_payload_len)
{
    uint64_t                stream_id;
    uint32_t                stream_id_high;
    uint32_t                stream_id_low;
    uint32_t                offset = 0U;
    can_eth_routing_event_t event  = CAN_ETH_ROUTING_EVENT_NONE;

    can_eth_routing_tscf_header_t const * p_tscf_header = (can_eth_routing_tscf_header_t *) p_buf; /* PRQA S 0311, 3305, 0310 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */
/* PRQA S 1496 ++ # DP_MSR_R-21.15_UC1 */
    /* Safely extract stream ID */
    (void) memcpy((void *) &stream_id_high, (const void *) &p_buf[CAN_ETH_ROUTING_TSCF_OFFSET_STREAM_ID],
                  sizeof(uint32_t));

/* PRQA S 1496 -- */
    offset = CAN_ETH_ROUTING_TSCF_OFFSET_STREAM_ID + sizeof(uint32_t);
    (void) memcpy((void *) &stream_id_low, (const void *) &p_buf[offset], sizeof(uint32_t)); /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */

    stream_id_high = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(stream_id_high);                /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    stream_id_low  = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(stream_id_low);                 /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Get stream id */
    stream_id  = (uint64_t) stream_id_high << CAN_ETH_ROUTING_SHIFT_32;
    stream_id |= stream_id_low;

    /* Get payload length */
    *p_payload_len = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_tscf_header->stream_data_len); /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Filter stream ID */
    if (!rm_can_eth_routing_filter_streamid(p_ctrl, stream_id))
    {
        event = CAN_ETH_ROUTING_EVENT_ETH_FILTER;
    }

    return event;
}

/*******************************************************************************************************************//**
 * Verify the header is NTSCF format and get the payload length
 *
 * @param[in]     p_ctrl                   Pointer to CAN-ETH Routing instance control block.
 * @param[in]     p_buf                    Pointer to header
 * @param[out]    p_payload_len            Pointer to memory block store data payload length
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE          No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_FILTER        Frame doesn't pass the filter. Reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_ntscf (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                                                        uint8_t const                         * p_buf,
                                                                        uint32_t                              * p_payload_len)
{
    uint64_t                               stream_id;
    uint32_t                               stream_id_high;
    uint32_t                               stream_id_low;
    can_eth_routing_event_t                event          = CAN_ETH_ROUTING_EVENT_NONE;
    uint32_t                               offset         = 0U;
    can_eth_routing_ntscf_header_t const * p_ntscf_header = (can_eth_routing_ntscf_header_t *) p_buf; /* PRQA S 0311, 3305, 0310 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */

/* PRQA S 1496 ++ # DP_MSR_R-21.15_UC1 */
    /* Safely extract stream ID */
    (void) memcpy((void *) &stream_id_high, (const void *) &p_buf[CAN_ETH_ROUTING_TSCF_OFFSET_STREAM_ID],
                  sizeof(uint32_t));

/* PRQA S 1496 -- */
    offset = CAN_ETH_ROUTING_TSCF_OFFSET_STREAM_ID + sizeof(uint32_t);
    (void) memcpy((void *) &stream_id_low, (const void *) &p_buf[offset], sizeof(uint32_t)); /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */

    stream_id_high = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(stream_id_high);                /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
    stream_id_low  = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(stream_id_low);                 /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

    /* Get stream id */
    stream_id  = (uint64_t) stream_id_high << CAN_ETH_ROUTING_SHIFT_32;
    stream_id |= stream_id_low;

    /* Get payload length */
    *p_payload_len = ((uint32_t) p_ntscf_header->data_len_lsb | ((uint32_t) p_ntscf_header->data_len_msb << 8U)) &
                     CAN_ETH_ROUTING_NTSCF_LEN_MSK;

    /* Filter stream ID */
    if (!rm_can_eth_routing_filter_streamid(p_ctrl, stream_id))
    {
        event = CAN_ETH_ROUTING_EVENT_ETH_FILTER;
    }

    return event;
}

/*******************************************************************************************************************//**
 * Verify the Ethernet header is valid. And get the payload CAN data
 *
 * @param[in]       p_ctrl                          Pointer to CAN-ETH Routing instance control block.
 * @param[in]       ether_type                      Ethernet type.
 * @param[in, out]  p_buf                           Pointer to header.
 * @param[out]      p_payload_len                   Pointer to memory block store data payload length.
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE              No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_FILTER        Frame doesn't pass the filter. Reject the frame
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_INVALID       Frame is invalid/not supported. Reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_check_eth_header (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                                             uint16_t                          ether_type,
                                                                             uint8_t                        ** p_buf,
                                                                             uint32_t                        * p_payload_len)
{
    can_eth_routing_event_t event = CAN_ETH_ROUTING_EVENT_NONE;
    bool      is_avtp_frame       = false;
    uint8_t * p_eth_buff          = *p_buf;
    uint32_t  offset              = 0U;
    uint32_t  remain_byte         = p_ctrl->eth_rx_buffer_cnt;

    if (CAN_ETH_ROUTING_ETHERTYPE_AVTP == ether_type)
    {
        /* Handle AVTP frame */
        is_avtp_frame = true;
    }
    else if (CAN_ETH_ROUTING_ETHERTYPE_IPV4 == ether_type)
    {
        /* Handle IPv4 Ethernet frame */

        /* Check the remaining data is enough to hold IPv4 header */
        if (remain_byte < (CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4UDP))
        {
            /* Invalid frame format detected */
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
        else
        {
            /* Check IPv4 UDP header format and filter IP address and port */
            event        = rm_can_eth_routing_check_ipv4udp(p_ctrl, &p_eth_buff[offset], p_payload_len);
            remain_byte -= CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4UDP;

            /* Move offset to next field */
            offset += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV4UDP;
        }

        /* UDP payload is always parsed as AVTP over UDP (encapsulation sequence number + AVTP header).
         * Plain UDP format is not supported in receive, it is rejected by the AVTP sub type check */
        if (CAN_ETH_ROUTING_EVENT_NONE == event)
        {
            if (remain_byte < CAN_ETH_ROUTING_HEADER_LEN_SEQNUM)
            {
                /* Invalid frame format detected */
                event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
            }
            else
            {
                /* Move offset to AVTP header and update remain size */
                offset       += CAN_ETH_ROUTING_HEADER_LEN_SEQNUM;
                remain_byte  -= CAN_ETH_ROUTING_HEADER_LEN_SEQNUM;
                is_avtp_frame = true;
            }
        }
    }
    else if (CAN_ETH_ROUTING_ETHERTYPE_IPV6 == ether_type)
    {
        /* Handle IPv6 Ethernet frame */
        /* Check the remaining data is enough to hold IPv6 header */
        if (remain_byte < (CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6UDP))
        {
            /* Invalid frame format detected */
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
        else
        {
            /* Check IPv6 UDP header format and filter IP address and port */
            event        = rm_can_eth_routing_check_ipv6udp(p_ctrl, &p_eth_buff[offset], p_payload_len);
            remain_byte -= CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6UDP;

            /* Move offset to next field */
            offset += CAN_ETH_ROUTING_HEADER_LEN_FORMAT_IPV6UDP;
        }

        /* UDP payload is always parsed as AVTP over UDP (encapsulation sequence number + AVTP header).
         * Plain UDP format is not supported in receive, it is rejected by the AVTP sub type check */
        if (CAN_ETH_ROUTING_EVENT_NONE == event)
        {
            if (remain_byte < CAN_ETH_ROUTING_HEADER_LEN_SEQNUM)
            {
                /* Invalid frame format detected */
                event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
            }
            else
            {
                /* Move offset to AVTP header and update remain size */
                offset       += CAN_ETH_ROUTING_HEADER_LEN_SEQNUM;
                remain_byte  -= CAN_ETH_ROUTING_HEADER_LEN_SEQNUM;
                is_avtp_frame = true;
            }
        }
    }
    else if (ether_type <= CAN_ETH_ROUTING_ETHERLEN_MAX)
    {
        /* when EtherType <= 1500, IEEE802.3 frame is used.
         * The EtherType is EtherLen = PayloadLen  */
        *p_payload_len = ether_type;
    }
    else
    {
        /* Unsupported frame format detected */
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }

    /* Verify AVTP Header */
    if (is_avtp_frame && (CAN_ETH_ROUTING_EVENT_NONE == event))
    {
        /* Get sub type. Empty AVTP data is treated as unsupported sub type */
        uint8_t sub_type = (remain_byte > 0U) ? p_eth_buff[offset] : 0U;

        if (CAN_ETH_ROUTING_SUBTYPE_NTSCF == sub_type)
        {
            /* Check the remaining received data is enough to hold NTSCF header */
            if (remain_byte < sizeof(can_eth_routing_ntscf_header_t))
            {
                event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
            }
            else
            {
                /* Check NTSCF frame format */
                event = rm_can_eth_routing_check_ntscf(p_ctrl, &p_eth_buff[offset], p_payload_len);

                /* Move offset to next field */
                offset      += sizeof(can_eth_routing_ntscf_header_t);
                remain_byte -= sizeof(can_eth_routing_ntscf_header_t);
            }
        }
        else if (CAN_ETH_ROUTING_SUBTYPE_TSCF == sub_type)
        {
            /* Check the remaining received data is enough to hold TSCF header */
            if (remain_byte < sizeof(can_eth_routing_tscf_header_t))
            {
                event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
            }
            else
            {
                /* Check TSCF frame format */
                event = rm_can_eth_routing_check_tscf(p_ctrl, &p_eth_buff[offset], p_payload_len);

                /* Move offset to next field */
                offset      += sizeof(can_eth_routing_tscf_header_t);
                remain_byte -= sizeof(can_eth_routing_tscf_header_t);
            }
        }
        else
        {
            /* Unsupported frame format detected */
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
    }

    if ((CAN_ETH_ROUTING_EVENT_NONE == event) && (*p_payload_len > remain_byte))
    {
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }

    if (CAN_ETH_ROUTING_EVENT_NONE == event)
    {
        /* Move the pointer to data payload  */
        *p_buf = &p_eth_buff[offset];

        /* Store the remaining bytes to be processed */
        p_ctrl->eth_rx_buffer_cnt = (uint16_t) remain_byte;
    }

    return event;
}

/*******************************************************************************************************************//**
 * Verify, filter ethernet header. And get the CAN data payload.
 *
 * @param[in]       p_ctrl                          Pointer to CAN-ETH Routing instance control block.
 * @param[in, out]  p_data                          Pointer to Ethernet packet.
 * @param[out]      p_data_len                      Pointer to memory block store data payload length.
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE              No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_FILTER        Frame doesn't pass the filter. Reject the frame
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_INVALID       Frame is invalid/not supported. Reject the frame
 **********************************************************************************************************************/
__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_handle_header (can_eth_routing_instance_ctrl_t * p_ctrl,
                                                                          uint8_t                        ** p_data,
                                                                          uint32_t                        * p_data_len)
{
    uint8_t               * p_eth_buff = p_ctrl->p_eth_rx_buffer;
    uint32_t                offset     = 0U;
    uint16_t                ether_type;
    can_eth_routing_event_t event = CAN_ETH_ROUTING_EVENT_NONE;

    /* Check the received frame fits in the RX buffer and is enough to hold MAC addresses and Ethernet type */
    if ((p_ctrl->eth_rx_buffer_cnt > p_ctrl->eth_rx_buffer_size) ||
        (p_ctrl->eth_rx_buffer_cnt < (CAN_ETH_ROUTING_HEADER_LEN_MAC + CAN_ETH_ROUTING_HEADER_LEN_ETHERTYPE)))
    {
        /* Invalid frame format detected */
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }
    else if (rm_can_eth_routing_filter_src_mac(p_ctrl, &p_eth_buff[CAN_ETH_ROUTING_MAC_LEN_BYTES]))
    {
        /* Source MAC passes the filter. Move offset to next field */
        offset += CAN_ETH_ROUTING_HEADER_LEN_MAC;
        p_ctrl->eth_rx_buffer_cnt -= (uint16_t) CAN_ETH_ROUTING_HEADER_LEN_MAC;
    }
    else
    {
        /* Reject frame */
        event = CAN_ETH_ROUTING_EVENT_ETH_FILTER;
    }

    if (CAN_ETH_ROUTING_EVENT_NONE == event)
    {
        ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(*(uint16_t *) &p_eth_buff[offset]);                         /* PRQA S 3469, 4443, 3305, 0310 # Advisory D-4.9, DP_MSR_R-10.3_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */
        if ((CAN_ETH_ROUTING_ETHERTYPE_8021Q == ether_type))
        {
            can_eth_routing_vlan_header_t const * p_vlan_header = (can_eth_routing_vlan_header_t *) &p_eth_buff[offset]; /* PRQA S 3305, 0310 # DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */

            if (p_ctrl->eth_rx_buffer_cnt < (CAN_ETH_ROUTING_HEADER_LEN_VLAN + CAN_ETH_ROUTING_HEADER_LEN_ETHERTYPE))
            {
                /* Invalid frame format detected */
                event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
            }
            else if (rm_can_eth_routing_filter_vlan(p_ctrl,
                                                    (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(p_vlan_header->vlan_id))) /* PRQA S 3469, 4443 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */
            {
                /* Move offset to next field */
                offset += CAN_ETH_ROUTING_HEADER_LEN_VLAN;
                p_ctrl->eth_rx_buffer_cnt -= (uint16_t) CAN_ETH_ROUTING_HEADER_LEN_VLAN;

                /* Get new Ethernet Type after remove VLAN */
                ether_type = (uint16_t) CAN_ETH_ROUTING_ENDIAN_REV16(*(uint16_t *) &p_eth_buff[offset]); /* PRQA S 3469, 4443, 3305, 0310 # Advisory D-4.9, DP_MSR_R-10.3_UC1, DP_MSR_R-11.3_UC1, DP_MSR_R-11.3_UC2 */
            }
            else
            {
                event = CAN_ETH_ROUTING_EVENT_ETH_FILTER;
            }
        }
    }

    /* Handle Ethernet header */
    if (CAN_ETH_ROUTING_EVENT_NONE == event)
    {
        uint8_t * p_payload;

        /* Move offset to next field */
        offset += CAN_ETH_ROUTING_HEADER_LEN_ETHERTYPE;
        p_ctrl->eth_rx_buffer_cnt -= CAN_ETH_ROUTING_HEADER_LEN_ETHERTYPE;

        /* Check Ethernet header and move pointer to data payload  */
        p_payload = &p_eth_buff[offset];
        event     = rm_can_eth_routing_check_eth_header(p_ctrl, ether_type, &p_payload, p_data_len);

        *p_data = p_payload;
    }
    else
    {
        *p_data = &p_eth_buff[offset];
    }

    return event;
}

/*******************************************************************************************************************//**
 * Unpack CAN data in Ethernet Frame and send
 *
 * @param[in]       p_ctrl                          Pointer to CAN-ETH Routing instance control block.
 * @param[in, out]  p_data                          Pointer to packed CAN data.
 * @param[in, out]  p_data_len                      The remaining data to process.
 *
 * @retval  CAN_ETH_ROUTING_EVENT_NONE              No event, the frame is valid
 * @retval  CAN_ETH_ROUTING_EVENT_ETH_INVALID       Frame is invalid/not supported. Stop the processing
 * @retval  CAN_ETH_ROUTING_EVENT_CAN_TX_FAILED     CAN interface cannot transmit the frame
 **********************************************************************************************************************/

__STATIC_INLINE can_eth_routing_event_t rm_can_eth_routing_unpack_and_send (can_eth_routing_instance_ctrl_t * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                                            uint8_t                        ** p_data,
                                                                            uint32_t                        * p_data_len)
{
    uint32_t                can_id;
    uint32_t                can_dlc;
    uint32_t                can_id_raw;
    uint32_t                can_dlc_raw;
    uint8_t               * p_buffer = *p_data;
    uint32_t                offset   = 0U;
    can_eth_routing_event_t event    = CAN_ETH_ROUTING_EVENT_NONE;
    uint32_t                can_driver;
    uint32_t                can_buffer;
    bool is_can_transmit = false;

    /* Check the remaining data is enough to 8 bytes to hold ID and DLC */
    if (*p_data_len >= 8U)
    {
        /* Get ID */
        (void) memcpy((void *) &can_id_raw, (const void *) &p_buffer[offset], sizeof(uint32_t)); /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */
        can_id = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(can_id_raw);                            /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

        /* Move pointer to DLC field */
        offset      += sizeof(uint32_t);
        *p_data_len -= sizeof(uint32_t);

        /* Get DLC */
        (void) memcpy((void *) &can_dlc_raw, (const void *) &p_buffer[offset], sizeof(uint32_t)); /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */
        can_dlc = (uint32_t) CAN_ETH_ROUTING_ENDIAN_REV32(can_dlc_raw);                           /* PRQA S 3469, 4446 # Advisory D-4.9, DP_MSR_R-10.3_UC1 */

        /* Move pointer to data field*/
        offset      += sizeof(uint32_t);
        *p_data_len -= sizeof(uint32_t);
    }
    else
    {
        /* Invalid frame format detected */
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }

    /* Check the remaining data is enough to the can data length */
    if ((CAN_ETH_ROUTING_EVENT_NONE == event) && (*p_data_len >= can_dlc))
    {
        can_eth_routing_eth_table_entry_t const * p_eth_table = rm_can_eth_routing_get_eth_table(p_ctrl, can_id);

        if ((p_eth_table != NULL) && (can_dlc > rm_can_eth_routing_get_can_data_len_max(p_eth_table->format)))
        {
            /* CAN data length exceeds the maximum data length of the CAN frame format */
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }
        else if (p_eth_table != NULL)
        {
            /* Set frame information */
            p_ctrl->p_can_tx_frame->id               = can_id;
            p_ctrl->p_can_tx_frame->data_length_code = (uint16_t) can_dlc;
            p_ctrl->p_can_tx_frame->id_mode          = p_eth_table->id_mode;

            /* TX frame is shared by all rules. Reset format and options so they are not kept from the previous frame */
            p_ctrl->p_can_tx_frame->format  = CAN_FRAME_FORMAT_CC;
            p_ctrl->p_can_tx_frame->options = CAN_FRAME_OPTIONS_NONE;

            if (CAN_ETH_ROUTING_CAN_FORMAT_FD == p_eth_table->format)
            {
                p_ctrl->p_can_tx_frame->format = CAN_FRAME_FORMAT_FD;
            }
            else if (CAN_ETH_ROUTING_CAN_FORMAT_FD_BRS == p_eth_table->format)
            {
                p_ctrl->p_can_tx_frame->options = CAN_FRAME_OPTIONS_BRS;
                p_ctrl->p_can_tx_frame->format  = CAN_FRAME_FORMAT_FD;
            }
            else if (CAN_ETH_ROUTING_CAN_FORMAT_XL == p_eth_table->format)
            {
                p_ctrl->p_can_tx_frame->format       = CAN_FRAME_FORMAT_XL;
                p_ctrl->p_can_tx_frame->vcid         = p_eth_table->vcid;
                p_ctrl->p_can_tx_frame->sdt          = p_eth_table->sdt;
                p_ctrl->p_can_tx_frame->accept_field = p_eth_table->accept_field;
            }
            else if (CAN_ETH_ROUTING_CAN_FORMAT_XL_SEC == p_eth_table->format)
            {
                p_ctrl->p_can_tx_frame->format       = CAN_FRAME_FORMAT_XL;
                p_ctrl->p_can_tx_frame->options      = CAN_FRAME_OPTIONS_SEC;
                p_ctrl->p_can_tx_frame->vcid         = p_eth_table->vcid;
                p_ctrl->p_can_tx_frame->sdt          = p_eth_table->sdt;
                p_ctrl->p_can_tx_frame->accept_field = p_eth_table->accept_field;
            }
            else
            {
                /* Classical CAN frame. Use the reset format and options */
            }

            /* Copy data */
            (void) memcpy(p_ctrl->p_can_tx_frame->data, &p_buffer[offset], can_dlc);

            /* CAN driver to send */
            can_driver      = p_eth_table->can_driver;
            can_buffer      = p_eth_table->can_buffer;
            is_can_transmit = true;
        }
        else
        {
            /* Do nothing */
        }

        /* Move pointer to next field*/
        offset      += can_dlc;
        *p_data_len -= can_dlc;
        *p_data      = &p_buffer[offset];
    }
    else
    {
        /* Invalid frame format detected */
        event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
    }

    if (is_can_transmit)
    {
        /* Transmit CAN Data */
        fsp_err_t              err   = FSP_SUCCESS;
        can_instance_t const * p_can = NULL;

        /* Transmit data. Skip the rule refers to CAN driver index out of range */
        if (can_driver < p_ctrl->can_num)
        {
            p_can = p_ctrl->p_can[can_driver];
        }

        if (p_can != NULL)
        {
            /* Send CAN frame */
            err = p_can->p_api->write(p_can->p_ctrl, (can_buffer_t) can_buffer, p_ctrl->p_can_tx_frame); /* PRQA S 4342 # Advisory R-10.5 */
            if (err != FSP_SUCCESS)
            {
                event = CAN_ETH_ROUTING_EVENT_CAN_TX_FAILED;
            }
        }
    }

    if (event != CAN_ETH_ROUTING_EVENT_NONE)
    {
        /* Stop process frame */
        *p_data     = NULL;
        *p_data_len = 0;
    }

    return event;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to CAN-ETH Routing instance control block
 * @param[in]     p_args     Pointer to arguments on stack
 **********************************************************************************************************************/
static void rm_can_eth_routing_call_callback (can_eth_routing_instance_ctrl_t const * p_ctrl,
                                              can_eth_routing_callback_args_t       * p_args)
{
    can_eth_routing_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. */
    can_eth_routing_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;

    /* Do not call callback if callback function not provided or event is disabled */
    if ((p_ctrl->p_callback == NULL) || (((uint32_t) p_ctrl->p_cfg->event_enable & (uint32_t) p_args->event) == 0U))
    {
        return;
    }

    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    p_ctrl->p_callback(p_args_memory);

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Reset p_args
 *
 * @param[in]     p_args     Pointer to can callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_reset_callback_args (can_eth_routing_callback_args_t * p_args)
{
    p_args->can_error = 0;
    p_args->can_event = (can_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
    p_args->eth_event = ETHER_EVENT_WAKEON_LAN;
    p_args->event     = CAN_ETH_ROUTING_EVENT_NONE;
    p_args->p_context = NULL;
}

/*******************************************************************************************************************//**
 * Handle CAN other events
 *
 * @param[in]     p_can_args     Pointer to can callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_routing_handle_can_other (can_callback_args_t const * p_can_args)
{
    /* Get control context. CAN callback context is the CAN context registered in Open */
    can_eth_routing_can_context_t const * p_can_context =
        (can_eth_routing_can_context_t const *) p_can_args->p_context;   /* PRQA S 0316 # Advisory R-11.5 */
    can_eth_routing_instance_ctrl_t const * p_ctrl =
        (can_eth_routing_instance_ctrl_t const *) p_can_context->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    if (p_ctrl->p_callback != NULL)
    {
        can_eth_routing_callback_args_t args;
        rm_can_eth_reset_callback_args(&args);

        /* Notify event to user */
        args.event     = CAN_ETH_ROUTING_EVENT_CAN_OTHER;
        args.can_event = p_can_args->event;
        args.can_error = p_can_args->error;
        args.p_context = p_ctrl->p_context;

        /* Call user callback */
        rm_can_eth_routing_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Handle CAN TX complete events
 *
 * @param[in]     p_can_args     Pointer to can callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_routing_handle_can_tx (can_callback_args_t const * p_can_args)
{
    /* Get control context. CAN callback context is the CAN context registered in Open */
    can_eth_routing_can_context_t const * p_can_context =
        (can_eth_routing_can_context_t const *) p_can_args->p_context;   /* PRQA S 0316 # Advisory R-11.5 */
    can_eth_routing_instance_ctrl_t const * p_ctrl =
        (can_eth_routing_instance_ctrl_t const *) p_can_context->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    if (p_ctrl->p_callback != NULL)
    {
        can_eth_routing_callback_args_t args;
        rm_can_eth_reset_callback_args(&args);

        /* Notify event to user */
        args.event     = CAN_ETH_ROUTING_EVENT_CAN_TX_COMPLETE;
        args.can_event = p_can_args->event;
        args.can_error = p_can_args->error;
        args.p_context = p_ctrl->p_context;
        args.eth_event = ETHER_EVENT_WAKEON_LAN;

        /* Call user callback */
        rm_can_eth_routing_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Handle CAN RX complete events
 *
 * @param[in]     p_can_args     Pointer to can callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_routing_handle_can_rx (can_callback_args_t const * p_can_args)
{
    /* Get control context */
    can_eth_routing_can_context_t const * p_can_context = (can_eth_routing_can_context_t const *) p_can_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    can_eth_routing_instance_ctrl_t     * p_ctrl        = (can_eth_routing_instance_ctrl_t *) p_can_context->p_ctrl;     /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    can_instance_t const                * p_can         = (can_instance_t const *) p_can_context->p_can;

    fsp_err_t err;
    uint8_t   can_table_index;
    can_eth_routing_callback_args_t args;
    rm_can_eth_reset_callback_args(&args);
    args.p_context = p_ctrl->p_context;
    args.eth_event = ETHER_EVENT_WAKEON_LAN;

    if (p_ctrl->p_callback != NULL)
    {
        /* Notify event to user */
        args.event     = CAN_ETH_ROUTING_EVENT_CAN_RX_COMPLETE;
        args.can_event = (can_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
        args.can_error = 0;

        /* Call user callback */
        rm_can_eth_routing_call_callback(p_ctrl, &args);
    }

    err = p_can->p_api->read(p_can->p_ctrl, p_can_args->buffer, p_ctrl->p_can_rx_frame); /* PRQA S 0662 # DP_MSR_R-2.1_UC1 & DP_MSR_D-1.1_UC1 */
    if (err != FSP_SUCCESS)
    {
        return;
    }

    /* Get matching rule */
    can_table_index = rm_can_eth_routing_get_can_table_index(p_ctrl, p_ctrl->p_can_rx_frame->id);
    if (can_table_index != (uint8_t) UINT8_MAX)
    {
        /* Clear buffers */
        p_ctrl->eth_tx_buffer_cnt = 0;
        p_ctrl->can_rx_buffer_cnt = 0;

        /* Add CAN Frame to CAN RX Buffer */
        err = rm_can_eth_routing_add_can_rx_data(p_ctrl, p_ctrl->p_can_rx_frame);
        if (err != FSP_SUCCESS)
        {
            /* Notify event to user */
            args.event = CAN_ETH_ROUTING_EVENT_CAN_RX_OVF;

            /* Call user callback */
            rm_can_eth_routing_call_callback(p_ctrl, &args);

            return;
        }

        /* Create ETH frame and store it in ETH TX Buffer */
        err = rm_can_eth_routing_create_eth_frame(p_ctrl, can_table_index);
        if (err != FSP_SUCCESS)
        {
            /* Notify event to user */
            args.event = CAN_ETH_ROUTING_EVENT_ETH_TX_OVF;

            /* Call user callback */
            rm_can_eth_routing_call_callback(p_ctrl, &args);

            return;
        }

        /* Send ETH frame */
        err = rm_can_eth_routing_eth_write(p_ctrl);
        if (err != FSP_SUCCESS)
        {
            /* Notify event to user */
            args.event = CAN_ETH_ROUTING_EVENT_ETH_TX_FAILED;

            /* Call user callback */
            rm_can_eth_routing_call_callback(p_ctrl, &args);

            return;
        }
    }
}

/*******************************************************************************************************************//**
 * Handle ETH other events
 *
 * @param[in]     p_eth_args     Pointer to ETH callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_routing_handle_eth_other (ether_callback_args_t const * p_eth_args)
{
    can_eth_routing_instance_ctrl_t * p_ctrl = (can_eth_routing_instance_ctrl_t *) p_eth_args->p_context; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    if (p_ctrl->p_callback != NULL)
    {
        can_eth_routing_callback_args_t args;
        rm_can_eth_reset_callback_args(&args);

        /* Notify event to user */
        args.event     = CAN_ETH_ROUTING_EVENT_ETH_OTHER;
        args.eth_event = p_eth_args->event;
        args.p_context = p_ctrl->p_context;
        args.can_event = (can_event_t) 0U; /* PRQA S 4342 # Advisory R-10.5 */
        args.can_error = 0;

        /* Call user callback */
        rm_can_eth_routing_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Handle ETH RX complete events
 *
 * @param[in]     p_eth_args     Pointer to ETH callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_routing_handle_eth_rx (ether_callback_args_t const * p_eth_args)
{
    can_eth_routing_instance_ctrl_t * p_ctrl = (can_eth_routing_instance_ctrl_t *) p_eth_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;
    can_eth_routing_callback_args_t args;
    rm_can_eth_reset_callback_args(&args);
    can_eth_routing_event_t event = CAN_ETH_ROUTING_EVENT_NONE;
    uint8_t               * p_payload;
    uint32_t                payload_len = 0;

    /* Read ETH frame */
    p_ctrl->eth_rx_buffer_cnt = p_ctrl->eth_rx_buffer_size;
    err = p_ctrl->p_eth->p_api->read(p_ctrl->p_eth->p_ctrl, p_ctrl->p_eth_rx_buffer, &(p_ctrl->eth_rx_buffer_cnt));

    /* Read one frame per RX interrupt.
     * FSP_ERR_INVALID_SIZE: the frame is larger than the RX buffer and is already dropped by the Ethernet driver */
    if ((FSP_SUCCESS == err) || (FSP_ERR_INVALID_SIZE == err))
    {
        rm_can_eth_reset_callback_args(&args);
        args.p_context = p_ctrl->p_context;
        args.can_error = 0;
        args.can_event = (can_event_t) 0U; /* PRQA S 4342 # Advisory R-10.5 */
        args.eth_event = p_eth_args->event;
        event          = CAN_ETH_ROUTING_EVENT_NONE;
        payload_len    = 0U;

        if (FSP_SUCCESS == err)
        {
            /* Notify RX Complete event to user */
            args.event = CAN_ETH_ROUTING_EVENT_ETH_RX_COMPLETE;
            rm_can_eth_routing_call_callback(p_ctrl, &args);

            /* Verify, filter ethernet header */
            event = rm_can_eth_routing_handle_header(p_ctrl, &p_payload, &payload_len);

            /* Unpack CAN frame */
            while ((payload_len != 0U) && ((uint32_t) event == 0U))
            {
                event = rm_can_eth_routing_unpack_and_send(p_ctrl, &p_payload, &payload_len);
            }
        }
        else
        {
            /* Oversized frame is dropped. Notify user */
            event = CAN_ETH_ROUTING_EVENT_ETH_INVALID;
        }

        if ((uint32_t) event != 0U)
        {
            /* Error detected notify user */
            args.event = event;
            rm_can_eth_routing_call_callback(p_ctrl, &args);
        }
    }
}

/*******************************************************************************************************************//**
 * Handle ETH TX complete events
 *
 * @param[in]     p_eth_args     Pointer to ETH callback arguments
 **********************************************************************************************************************/
static void rm_can_eth_routing_handle_eth_tx (ether_callback_args_t const * p_eth_args)
{
    can_eth_routing_instance_ctrl_t * p_ctrl = (can_eth_routing_instance_ctrl_t *) p_eth_args->p_context; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    if (p_ctrl->p_callback != NULL)
    {
        can_eth_routing_callback_args_t args;
        rm_can_eth_reset_callback_args(&args);

        /* Notify event to user */
        args.event     = CAN_ETH_ROUTING_EVENT_ETH_TX_COMPLETE;
        args.eth_event = p_eth_args->event;
        args.p_context = p_ctrl->p_context;
        args.can_error = 0;
        args.can_event = (can_event_t) 0U; /* PRQA S 4342 # Advisory R-10.5 */

        /* Call user callback */
        rm_can_eth_routing_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * CAN Callback function, This function is called from dependency CAN driver
 *
 * @param[in]     p_can_args     Pointer to arguments
 **********************************************************************************************************************/
void can_eth_routing_can_callback (can_callback_args_t * p_can_args) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    switch (p_can_args->event)
    {
        case CAN_EVENT_RX_COMPLETE:
        {
            /* Handle CAN RX complete event */
            rm_can_eth_routing_handle_can_rx(p_can_args);
            break;
        }

        case CAN_EVENT_TX_COMPLETE:
        case CAN_EVENT_TX_FIFO_EMPTY:
        case CAN_EVENT_TX_QUEUE_EMPTY:
        {
            /* Handle CAN TX complete event */
            rm_can_eth_routing_handle_can_tx(p_can_args);
            break;
        }

        default:
        {
            /* Handle other event */
            rm_can_eth_routing_handle_can_other(p_can_args);
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * ETH Callback function, This function is called from dependency ETH driver
 *
 * @param[in]     p_eth_args     Pointer to arguments
 **********************************************************************************************************************/
void can_eth_routing_eth_callback (ether_callback_args_t * p_eth_args) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    switch (p_eth_args->event)
    {
        case ETHER_EVENT_TX_INTERRUPT:
        {
            /* Handle Ethernet TX Complete */
            rm_can_eth_routing_handle_eth_tx(p_eth_args);
            break;
        }

        case ETHER_EVENT_RX_INTERRUPT:
        {
            /* Handle Ethernet RX Complete */
            rm_can_eth_routing_handle_eth_rx(p_eth_args);
            break;
        }

        case ETHER_EVENT_RX_COMPLETE:
        {
            /* Raised by the Ethernet driver inside every read() call, including the read that returns no data.
             * Each received frame is already reported as CAN_ETH_ROUTING_EVENT_ETH_RX_COMPLETE, so ignore it */
            break;
        }

        default:
        {
            /* Handle other event */
            rm_can_eth_routing_handle_eth_other(p_eth_args);
            break;
        }
    }
}
