/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ETHER_AVB_H
#define R_ETHER_AVB_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ETHER_AVB
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_ether_api.h"
#include "r_ether_avb_cfg.h"

/** Filled in Interface API structure for this Instance. */
extern const ether_api_t g_ether_avb_on_ether_avb;

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define ETH_TXQ_NUM         (4UL)
#define ETH_RXQ_NUM         (18UL)
#define ETH_RX_BUF_TOTAL    (0x0008U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Ethernet buffer identifier type. */
typedef uint32_t ether_avb_buf_idx_type;
typedef uint8_t  ether_avb_data_type;
typedef uint16_t ether_avb_frame_type;
typedef uint8_t  ether_avb_type;

typedef enum e_ether_avb_sgmii_operation_mode    /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_ENABLE = 0,                        ///< Enable bypass
    ETHER_AVB_DISABLE,                           ///< Disable bypass
    ETHER_AVB_NOT_SUPPORTED,                     ///< Bypass is not exist in this MAC
} ether_avb_sgmii_operation_mode_t;

typedef enum e_ether_avb_loopback_config         /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_LOOPBACK_ON  = 0,                  ///< Enable lookback mode
    ETHER_AVB_LOOPBACK_OFF = 1,                  ///< Disable lookback mode
} ether_avb_loopback_config_t;

/** Ethernet Network Speed */
typedef enum e_ether_avb_network_speed           /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_SPEED_10M        = 0,              ///< Ethernet network speed 10mbps
    ETHER_AVB_SPEED_100M       = 1,              ///< Ethernet network speed 100mbps
    ETHER_AVB_SPEED_1G         = 2,              ///< Ethernet network speed 1Gbps
    ETHER_AVB_SPEED_PROHIBITED = 3,              ///< Ethernet network speed Setting prohibited
} ether_avb_network_speed_t;

/** Ethernet PHY Interface Select  */
typedef enum e_ether_avb_phy_interface           /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_MII   = 0,                         ///< Select MII
    ETHER_AVB_RMII  = 1,                         ///< Select RMII
    ETHER_AVB_SGMII = 2,                         ///< Select SGMII
} ether_avb_phy_interface_t;

/** Header data added type */
typedef enum e_ether_avb_header_type             /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_HEADER_ADDED  = 0,                 ///< Header added in configuration
    ETHER_AVB_HEADER_CUSTOM = 1,                 ///< Added header in buffer manual
} ether_avb_header_type_t;

typedef enum e_ether_avb_previous_link_status    /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_PREVIOUS_LINK_STATUS_DOWN = 0,     ///< Previous link status is down
    ETHER_AVB_PREVIOUS_LINK_STATUS_UP   = 1,     ///< Previous link status is up
} ether_avb_previous_link_status_t;

typedef enum e_ether_avb_link_change             /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_LINK_CHANGE_NO_CHANGE = 0,         ///< Link status is no change
    ETHER_AVB_LINK_CHANGE_LINK_DOWN = 1,         ///< Link status changes to down
    ETHER_AVB_LINK_CHANGE_LINK_UP   = 2,         ///< Link status changes to up
} ether_avb_link_change_t;

typedef enum e_ether_avb_link_establish_status   /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_LINK_ESTABLISH_STATUS_DOWN = 0,    ///< Link establish status is down
    ETHER_AVB_LINK_ESTABLISH_STATUS_UP   = 1,    ///< Link establish status is up
} ether_avb_link_establish_status_t;

/** AVB operation status. */
typedef enum e_ether_avb_operation_status_type_t /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_RESET     = 0,                     ///< Reset
    ETHER_AVB_CONFIG    = 1,                     ///< Configuration
    ETHER_AVB_OPERATION = 2,                     ///< Operation
    ETHER_AVB_STANDBY   = 3,                     ///< Standby
    ETHER_AVB_UNINIT    = 4                      ///< Not initialized
} ether_avb_operation_status_type_t;

/** Setting option. */
typedef enum e_ether_avb_option_type_t           /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_OPTION_DISABLE = 0,                ///< Disable
    ETHER_AVB_OPTION_ENABLE  = 1                 ///< Enable
} ether_avb_option_type_t;

/** controller state type structure */
typedef enum e_ether_avb_mode_type               /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_MODE_DOWN              = 0,        ///< Controller Disabled Mode
    ETHER_AVB_MODE_ACTIVE            = 1,        ///< Controller Enabled Mode
    ETHER_AVB_MODE_STANDBY           = 2,        ///< Controller Standby Mode
    ETHER_AVB_MODE_ACTIVE_TX_OFFLINE = 3         ///< Controller Silent Communication Mode
} ether_avb_mode_type_t;

/** Enumeration for quality information regarding the evaluated time stamp.  */
/** Meaning of each value is depending on the HW. */
typedef enum
{
    ETHER_AVB_VALID     = 0,                                 ///< Valid
    ETHER_AVB_INVALID   = 1,                                 ///< Invalid
    ETHER_AVB_UNCERTAIN = 2                                  ///< Uncertain
} ether_avb_time_stamp_qual_type;

typedef enum e_ether_avb_tx_ch_type                          /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_TX_BE = 0,                                     ///< Transmit queue 0
    ETHER_AVB_TX_NC = 1,                                     ///< Transmit queue 1
    ETHER_AVB_TX_SB = 2,                                     ///< Transmit queue 2
    ETHER_AVB_TX_SA = 3                                      ///< Transmit queue 3
} ether_avb_tx_ch_type;

typedef enum e_ether_avb_tx_sync_mode_type                   /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_TXNORMAL = 0,                                  ///< Sync Mode Transmit Normal
    ETHER_AVB_TXNOWB   = 1                                   ///< Sync Mode Transmit No Write Back
} ether_avb_tx_sync_mode_type;

typedef enum e_ether_avb_sf_option_type                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_SFDISABLE = 0,                                 ///< Stream Filtering Disable
    ETHER_AVB_SEPFILTER = 1,                                 ///< Separation Filtering only
    ETHER_AVB_AVBNMDISC = 2,                                 ///< AVB Stream with Separation Filtering, no matching frames discarded
    ETHER_AVB_AVBNMQUE0 = 3                                  ///< AVB Stream with Separation Filtering, no matching frames into queue0
} ether_avb_sf_option_type;

typedef enum e_ether_avb_tx_q_prio_type                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_AVBDEF = 0,                                    ///< Default AVB Priority (Q3 > Q2 > Q1 > Q0)
    ETHER_AVB_AVBALT = 1                                     ///< Alternate AVB Priority (Q1 > Q3 > Q2 > Q0)
} ether_avb_tx_q_prio_type;
typedef enum e_ether_avb_rx_ch_type                          /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_RX_BE = 0,                                     ///< Receive Best Effort Channel
    ETHER_AVB_RX_NC = 1,                                     ///< Receive Network Control Channel
    ETHER_AVB_RX_S  = 2                                      ///< Receive Stream Channel
} ether_avb_rx_ch_type;

typedef enum e_ether_avb_pia_config_type                     /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_GAP32 = 0,                                     ///< Frame data starts always 32 bit aligned
    ETHER_AVB_NOGAP = 1                                      ///< No gaps between frame data in incremental data area
} ether_avb_pia_config_type;

typedef enum e_ether_avb_ufc_config_type                     /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_UFCC0 = 0,                                     ///< Unread Frame Counter Configuration 0
    ETHER_AVB_UFCC1 = 1,                                     ///< Unread Frame Counter Configuration 1
    ETHER_AVB_UFCC2 = 2,                                     ///< Unread Frame Counter Configuration 2
    ETHER_AVB_UFCC3 = 3                                      ///< Unread Frame Counter Configuration 3
} ether_avb_ufc_config_type;

typedef enum e_ether_avb_rx_sync_mode_type                   /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_RXNORMAL = 0,                                  ///< Normal mode (full descriptor write back)
    ETHER_AVB_RXKEEPDT = 1,                                  ///< Keep DT mode (no update of DT field at descriptor write back)
    ETHER_AVB_RXNOWB   = 2                                   ///< No Write Back (no descriptor write back)
} ether_avb_rx_sync_mode_type;

typedef enum e_ether_avb_direction_type                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_TX = 0,                                        ///< Transmit
    ETHER_AVB_RX = 1                                         ///< Receive
} ether_avb_direction_type;

/* Type of Shaper for a specific Queue */
typedef enum e_ether_avb_queue_policy_type                   /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_NONE = 0,                                      ///< None
    ETHER_AVB_CBS  = 1                                       ///< Credit Based Shaping
} ether_avb_queue_policy_type;                               /* PRQA S 1535 # Advisory R-2.3 */

/** Setting control mode type */
typedef enum e_ether_avb_control_mode                        /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_CTRL_INTERRUPT_MODE = 0,                       ///< Pre-compile option for Control Enable for receive Interrupt
    ETHER_AVB_CTRL_POLLING_MODE   = 1,                       ///< Pre-compile option for Control Enable for receive polling
} ether_avb_control_mode_t;

/** Filter action type ethernet */
typedef enum e_ether_avb_filter_action_type                  /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_ADD_TO_FILTER      = 0,                        ///< Add the MAC address to the filter
    ETHER_AVB_REMOVE_FROM_FILTER = 1                         ///< Remove the MAC address from the filter
} ether_avb_filter_action_type_t;

/** Buffer request return type ethernet */
typedef enum e_ether_avb_buf_req_return_type                 /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_BUFREQ_OK       = 0,                           ///< Buffer confirm OK.
    ETHER_AVB_BUFREQ_E_NOT_OK = 1,                           ///< Buffer confirm Not OK.
    ETHER_AVB_BUFREQ_E_BUSY   = 2,                           ///< Buffer confirm busy.
    ETHER_AVB_BUFREQ_E_OVFL   = 3                            ///< Buffer confirm overflow.
} ether_avb_buf_req_return_type_t;

/** Receive status type ethernet */
typedef enum e_ether_avb_rx_status_type                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ETHER_AVB_RECEIVED                     = 0,              ///< There was one received frame.
    ETHER_AVB_NOT_RECEIVED                 = 1,              ///< There was no received frame.
    ETHER_AVB_RECEIVED_MORE_DATA_AVAILABLE = 2               ///< There were more than one received frames.
} ether_avb_rx_status_type_t;

/** Initialization occurs when open is called. */
typedef struct st_ether_avb_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                           ///< Used to determine if the channel is configured.

    /* Configuration of ethernet module. */
    ether_cfg_t const * p_ether_cfg;                         ///< Pointer to initial configurations.

    R_ETNB0_Type * p_reg_etnb;                               ///< Pointer to initial etnb0 type.
#if (2 == BSP_FEATURE_ETH_AVB_NUM_CHANNELS)
    R_ETNB1_Type * p_reg_etnb1;                              ///< Pointer to initial etnb1 type (for SGMII).
#endif

    /* Status of ethernet driver. */
    ether_avb_previous_link_status_t  previous_link_status;  ///< Previous link status
    ether_avb_link_change_t           link_change;           ///< status of link change
    ether_avb_link_establish_status_t link_establish_status; ///< Current Link status

    /* Pointer to callback and optional working memory */
    void (* p_callback)(ether_callback_args_t *);            /* PRQA S 1336 # Rule-8.2 */
    ether_callback_args_t * p_callback_memory;

    /* Pointer to context to be passed into callback function */
    void * p_context;
} ether_avb_instance_ctrl_t;

/** MAC address type structure */
typedef struct st_ether_avb_mac_address_type /* PRQA S 1536 # Advisory R-2.4 */
{
    /* e.g. when a address is "12:34:56:78:9A:BC": */
    uint32_t h32;                            ///< has 0x12345678.
    uint32_t l16;                            ///< has 0x00009ABC.
} ether_avb_mac_address_type_t;

/** Transmit and receive status type structure */
typedef struct st_ether_avb_tx_rx_stats_type /* PRQA S 1536 # Advisory R-2.4 */
{
    /* The total number of good packets received that were directed to the broadcast address.*/
    uint32_t stats_broad_cast_pkts;

    /* The total number of packets (including bad packets, broadcast packets, and multicast packets) received. */
    uint32_t rx_stats_pkts;

    /* The total number of octets of data (including those in bad packets) received on the network
     * (excluding framing bits but including FCS octets). */
    uint32_t rx_stats_octets;

    /* The total number of packets received that had a length of between 64 and 1518 octets
     * that had either a bad Frame Check Sequence (FCS) with an integral number of octets
     * (FCS Error) or a bad FCS with a non-integral number of octets (Alignment Error). */
    uint32_t rx_stats_crc_align_errors;

    /* The total number of packets received that were less than 64 octets long (excluding
     * framing bits, but including FCS octets) and were otherwise well formed.
     * Also described in IETF RFC 2819 MIB etherStatsUndersizePkts. */
    uint32_t rx_stats_under_size_pkts;

    /* The total number of packets received that were longer than 1518 octets (excluding
     * framing bits, but including FCS octets) and were otherwise well formed.
     * Also described in IETF RFC 2819 MIB etherStatsOversizePkts */
    uint32_t rx_stats_over_size_pkts;

    /* The total number of packets (including bad packets) received that were 64 octets in length.  */
    uint32_t rx_stats_pkts64_octets;           /* PRQA S 1710 # Advisory D-4.5 */

    /* The total number of packets (including bad packets) received that were between 65 and 127 octets in length. */
    uint32_t rx_stats_pkts65_to_127_octets;    /* PRQA S 1710 # Advisory D-4.5 */

    /* The total number of packets (including bad packets) received that were between 128 and 255 octets in length. */
    uint32_t rx_stats_pkts128_to_255_octets;   /* PRQA S 1710 # Advisory D-4.5 */

    /* The total number of packets (including bad packets) received that were between 256 and 511 octets in length. */
    uint32_t rx_stats_pkts256_to_511_octets;   /* PRQA S 1710 # Advisory D-4.5 */

    /* The total number of packets (including bad packets) received that were between 512 and 1023 octets in length. */
    uint32_t rx_stats_pkts512_to_1023_octets;  /* PRQA S 1710 # Advisory D-4.5 */

    /* The total number of packets (including bad packets) received that were between 1024 and 1518 octets in length. */
    uint32_t rx_stats_pkts1024_to_1518_octets; /* PRQA S 1710 # Advisory D-4.5 */

    /* The number of subnetwork-unicast packets delivered to a higher-layer protocol. */
    uint32_t rx_unicast_frames;

    /* The total number of octets transmitted out of the interface, including framing characters. */
    uint32_t tx_number_of_octets;

    /* The total number of packets that higher-level protocols requested be transmitted to a
     * non-unicast address, including those that were discarded or not sent. */
    uint32_t tx_nu_cast_pkts;

    /* The total number of packets that higher-level protocols requested be transmitted to a subnetwork-unicast address,
     * including those that were discarded or not sent. */
    uint32_t tx_uni_cast_pkts;

    /* dropped packets due to CRC errors */
    uint32_t drop_pkt_crc;

    /* number of undersize packets which were less than 64 octets long
     * (excluding framing bits, but including FCS octets) and were otherwise well formed. (see IETF RFC 1757) */
    uint32_t under_size_pkt;

    /* number of oversize packets which are longer than 1518 octets
     * (excluding framing bits, but including FCS octets) and were otherwise well formed. (see IETF RFC 1757) */
    uint32_t over_size_pkt;

    /* number of alignment errors, i.e.packets which are received and
     * are not an integral number of octets in length and do not pass the CRC. */
    uint32_t algnmt_err;
} ether_avb_tx_rx_stats_type_t;

/** Hardware status type structure */
typedef struct st_ether_avb_hw_status_type                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                          desc_table_addr;                               ///< Descriptor Table Address
    uint32_t                          buf_tx_cnt[ETH_TXQ_NUM];                       ///< Buffer Transmit Count
    uint32_t                          head_tx_desc[ETH_TXQ_NUM];                     ///< Head Transmit Descriptor
    uint32_t                          current_tx_desc[ETH_TXQ_NUM];                  ///< Current Transmit Descriptor
    uint32_t                          last_tx_desc[ETH_TXQ_NUM];                     ///< Last Transmit Descriptor
    uint32_t                          next_rx_desc[ETH_RXQ_NUM];                     ///< Next Receive Descriptor
    uint32_t                          current_rx_desc_update[ETH_RXQ_NUM];           ///< Current Receive Descriptor for Update
    uint32_t                          current_rx_desc_release[ETH_RXQ_NUM];          ///< Current Receive Descriptor for Release
    ether_avb_option_type_t           rx_be_time_stamp;                              ///< Receive Best Effort Time Stamp
    ether_avb_option_type_t           rx_s_time_stamp;                               ///< Receive Stream Time Stamp
    uint32_t                          rx_be_queue_buf[ETH_RX_BUF_TOTAL];             ///< Receive Best Effort Queue Buffer
    uint32_t                          rx_nc_queue_buf[ETH_RX_BUF_TOTAL];             ///< Receive Network Control Queue Buffer
    uint32_t                          rx_s_queue_buf[ETH_RXQ_NUM][ETH_RX_BUF_TOTAL]; ///< Receive Stream Queue Buffer
    ether_avb_operation_status_type_t dev_status;                                    ///< Operation Status
} ether_avb_hw_status_type_t;

/** Status of each controller */
typedef struct st_ether_avb_controller_status_type                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    /* MAC address of this controller */
    ether_avb_mac_address_type_t mac_addr;

    /* Current mode, DOWN or ACTIVE */
    ether_avb_mode_type_t mode;

    /* Whether a controller is in promiscuous mode.
     * This is the logical state, not necessarily equal to the HW state. */
    bool promiscuous;

    /* Whether the filter operation is activated */
    uint32_t active_filter_bits;

    /* Pointer to the head of tx buffer ring */
    uint32_t tx_buf_head;

    /* Pointer to the tail of tx buffer ring */
    uint32_t tx_buf_tail;

#if (ETHER_AVB_CFG_GLOBAL_TIME_SUPPORT)

    /* Pointer to the tail of ts descriptor ring */
    uint32_t ts_desc_tail;
#endif

    /* Transmit and receive status type structure */
    ether_avb_tx_rx_stats_type_t tx_rx_stat;

    /* LLDriver specific status */
    ether_avb_hw_status_type_t hw_stat_etnb;
} ether_avb_controller_status_type_t;

typedef struct
{
    /** Nanoseconds */
    uint32_t nanoseconds;              /* PRQA S 1710 # Advisory D-4.5 */
    uint32_t seconds;                  ///< Seconds

    /** Seconds High byte */
    uint16_t secondsHi;                /* PRQA S 1710 # Advisory D-4.5 */
} ether_avb_time_stamp_type;

/** Heap manager type structure */
typedef struct st_ether_avb_double_list_node_type
{
    uint32_t size;                                      ///< Node size.
    struct st_ether_avb_double_list_node_type * p_next; ///< Next size.
    struct st_ether_avb_double_list_node_type * p_prev; ///< Prev size.
} ether_avb_double_list_node_type_t;

typedef struct st_ether_avb_buf_handler_type            /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_double_list_node_type_t node;             ///< The Node for linked list management

    /** The Index of buffer */
    uint32_t             buf_idx;                       /* PRQA S 1710 # Advisory D-4.5 */
    uint32_t             buf_addr;                      ///< Pointer to the Frame to be transmitted
    uint32_t             tx_length;                     ///< Transmit request size
    uint32_t             eth_type_addr;                 ///< Ethernet Type Address
    ether_avb_tx_ch_type channel;                       ///< Channel
    bool                 enable_ts;                     ///< Flag to store if TimeStamp shall be stored
    bool                 tx_confirm;                    ///< The Tx Confirmation flag
    uint8_t              dummy[3];                      ///< Dummy data
} ether_avb_buf_handler_type_t;

/** Setting transmit buffer type structure */
typedef struct st_ether_avb_tx_buffer_type              /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_buf_handler_type_t * p_buffer_hdr;        ///< Pointer for buffer address.
    bool    tx_ongoing;                                 ///< Transmit ongoing status.
    uint8_t dummy[3];                                   ///< Dummy data.
#if (ETHER_AVB_CFG_GLOBAL_TIME_SUPPORT)
    ether_avb_time_stamp_type      time_stamp;          ///< Timestamp Information
    ether_avb_time_stamp_qual_type time_qual;           ///< Timestamp Quality
#endif
    bool locked;                                        ///< Transmit locked status
} ether_avb_tx_buffer_type_t;

/** Rx Timestamp structure  */
typedef struct st_ether_avb_desc_time_stamp_type        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t time_stamp0;                               ///< Timestamp[31:0]
    uint32_t time_stamp1;                               ///< Timestamp[63:32]
    uint16_t time_stamp2;                               ///< Timestamp[79:64]

    /* Add dummy variable */
    uint16_t dummy;
} ether_avb_desc_time_stamp_type;

/** Rx frame information structure */
typedef struct st_ether_avb_rx_frame_type /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t frame_addr;                  ///< Frame address.
    uint32_t eth_type_addr;               ///< Ethernet type address.
    uint32_t frame_length;                ///< Frame length.
    ether_avb_desc_time_stamp_type time_stamp;
    ether_avb_time_stamp_qual_type time_qual;
} ether_avb_rx_frame_type_t;

/** Heap manager type structure */
typedef struct st_ether_avb_list_type           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t count;                             ///< Number of node.
    ether_avb_double_list_node_type_t * p_last; ///< Last node.
    ether_avb_double_list_node_type_t * p_head; ///< Head node.
} ether_avb_list_type_t;

/** Ethernet frame type */
typedef struct st_ether_avb_eth_frame_type_etnb /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t        dst_addr[6];                 ///< Destination Address
    uint8_t        src_addr[6];                 ///< Source Address
    uint8_t        frame_type[2];               ///< EtherType
    ether_avb_type payload;                     ///< Payload
} ether_avb_frame_type_etnb;

/* OS Tick reference type */
typedef uint32_t ether_avb_tick_type;

/* OS Tick reference type */
typedef ether_avb_tick_type ether_avb_tick_ref_type;

/* Contains data to be used for register read/write check */
typedef struct st_ether_avb_etnb_check_rw_register_type /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t offset;                                    ///< Register offset address
    uint32_t mask_value;                                ///< Mask Value
    uint32_t write_pattern0;                            ///< Pattern 0 to write to register
    uint32_t write_pattern1;                            ///< Pattern 1 to write to register
} ether_avb_etnb_check_rw_register_type;                /* PRQA S 1535 # Advisory R-2.3 */

/* Contains data to be used for register read check */
typedef struct st_ether_avb_etnb_check_ro_register_type /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t offset;                                    ///< Register offset address
    uint32_t mask_value;                                ///< Mask Value
    uint32_t expected_value;                            ///< Expected Value
} ether_avb_etnb_check_ro_register_type;                /* PRQA S 1535 # Advisory R-2.3 */

typedef struct st_ether_avb_rx_config_type_etnb         /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_option_type_t  encf;                      ///< Enable Network Control Filtering
    ether_avb_sf_option_type esf;                       ///< Enable Stream Filtering
    ether_avb_option_type_t  ets0;                      ///< Enable Timestamp Storage (Best Effort)
    ether_avb_option_type_t  ets2;                      ///< Enable Timestamp Storage (Stream)
    uint32_t                 rfcl;                      ///< Reception FIFO Critical Level
#if (ETHER_AVB_CFG_STREAM_FILTERING)
    ether_avb_option_type_t srp_talker_filtering;
#endif
} ether_avb_rx_config_type_etnb;

typedef struct st_ether_avb_tx_config_type_etnb /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_tx_sync_mode_type tsm0;           ///< Transmit Synchronization Mode0 (BE class)
    ether_avb_tx_sync_mode_type tsm1;           ///< Transmit Synchronization Mode1 (NC class)
    ether_avb_tx_sync_mode_type tsm2;           ///< Transmit Synchronization Mode2 (Stream Class B)
    ether_avb_tx_sync_mode_type tsm3;           ///< Transmit Synchronization Mode2 (Stream Class A)
    ether_avb_option_type_t     ecbs;           ///< Enable Credit Based Shaping
    ether_avb_tx_q_prio_type    tqp;            ///< Transmission Queues Priority
} ether_avb_tx_config_type_etnb;

typedef struct st_ether_tx_rx_config_type       /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_rx_config_type_etnb rx_config;    ///< Rx Configuration
    ether_avb_tx_config_type_etnb tx_config;    ///< Tx Configuration
} ether_tx_rx_config_type_t;

typedef struct st_ether_avb_rx_ch_config_type   /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_rx_ch_type ch_type;               ///< Channel Type
    uint8_t              ch_num;                ///< Channel Number
    uint8_t              dummy[3];              ///< Dummy data
    uint8_t              pattern_stream[8];     ///< Pattern Stream to be written into ETNBnSFPi
} ether_avb_rx_ch_config_type;

typedef struct st_ether_avb_queue_config_type   /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_pia_config_type   pia;            ///< Packed Incremental Data Area
    ether_avb_ufc_config_type   ufcc;           ///< Unread Frame Counter Configuration
    ether_avb_rx_sync_mode_type rsm;            ///< Receive Synchronization Mode
} ether_avb_queue_config_type;

typedef struct st_ether_avb_mem_manager_type
{
    struct st_ether_avb_mem_manager_type * p_next; ///< Next node
    struct st_ether_avb_mem_manager_type * p_prev; ///< Previous node
    uint32_t heap_size;                            ///< Memory block size
    bool     heap_lock;                            ///< Memory lock flag
    uint8_t  dummy[3];                             ///< Dummy data
} ether_avb_mem_manager_type;

typedef struct st_ether_avb_link_desc_l_type       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t res : 24;                             ///< Reserved
    uint32_t die : 4;                              ///< Descriptor Interrupt Enable
    uint32_t dt  : 4;                              ///< Descriptor Type
} ether_avb_link_desc_l_type;

typedef struct st_ether_avb_data_desc_l_type       /* PRQA S 1536 # Advisory R-2.4 */
{
    /** Size of descriptor data */
    uint32_t ds   : 12;                            /* PRQA S 1710 # Advisory D-4.5 */
    uint32_t ctrl : 12;                            ///< Content control code for Tx/Rx
    uint32_t die  : 4;                             ///< Descriptor Interrupt Enable
    uint32_t dt   : 4;                             ///< Descriptor Type
} ether_avb_data_desc_l_type;

typedef struct st_ether_avb_link_desc_type         /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_link_desc_l_type header;             ///< Low word of the link descriptor
    uint32_t dptr;                                 ///< Point to the next descriptor
} ether_avb_link_desc_type;

typedef struct st_ether_avb_data_desc_type         /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_data_desc_l_type header;             ///< Low word of the data descriptor
    uint32_t dptr;                                 ///< Point to the descriptor data
} ether_avb_data_desc_type;

typedef struct st_ether_avb_ext_data_desc_type     /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_data_desc_l_type header;             ///< Low word of the data descriptor
    uint32_t dptr;                                 ///< Point to the descriptor data
    ether_avb_desc_time_stamp_type time_stamp;     ///< Timestamp for received frame
} ether_avb_ext_data_desc_type;

#if (ETHER_AVB_CFG_QOS_SUPPORT)                    /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

/*******Traffic Priorities Table****************/
typedef struct st_ether_avb_priority_mapping_type
{
    uint8_t eth_ctrl_priority_value;   ///< Ethernet Control Priority Value
    uint8_t eth_ctrl_tx_queue_id;      ///< Ethernet Control Tx Queue ID
} ether_avb_priority_mapping_type;

typedef struct st_ether_avb_ctrl_priority_type
{
    /* Array to collect all configured Priorities */
    const ether_avb_priority_mapping_type * p_priority_table;

    /* Store the number of Traffic Priorities configured */
    uint8_t number_of_priorities;

    /* Default Tx Queue for unmapped traffic */
    uint8_t dfl_tx_queue;
} ether_avb_ctrl_priority_type;
#endif

#if (ETHER_AVB_CFG_QOS_SUPPORT)        /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

/* Tx Queue Shaper */
typedef struct st_ether_avb_queue_shaper_type
{
    ether_avb_queue_policy_type tx_q_policy; ///< Type of shape
    uint32_t civ;                            ///< Credit Increment value should be [1..65535]
    signed   cdv;                            ///< Credit Decrement value should be [-65536 ..-1]
} ether_avb_queue_shaper_type;
#endif

/* Tx Queue Struct */
typedef struct st_ether_avb_tx_queue_type_etnb              /* PRQA S 1536 # Advisory R-2.4 */
{
#if (ETHER_AVB_CFG_QOS_SUPPORT)                             /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    ether_avb_queue_shaper_type tx_queue_shaper;
#endif
    uint16_t eth_tx_queue_bufs;                             ///< Ethernet Tx Queue Buffer
    uint8_t  eth_tx_queue_id;                               ///< Ethernet Tx Queue ID
} ether_avb_tx_queue_type_etnb;

/* Rx Queue struct */
typedef struct st_ether_avb_rx_queue_type_etnb              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t eth_rx_queue_bufs;                             ///< Ethernet Rx Queue Buffer
    uint8_t  eth_rx_queue_id;                               ///< Ethernet Rx Queue ID
#if (ETHER_AVB_CFG_STREAM_FILTERING)
    uint8_t eth_pattern_stream[8];                          ///< Pattern Stream to be written into ETNBnSFPi
#endif
} ether_avb_rx_queue_type_etnb;

typedef struct st_ether_avb_queue_config_type_etnb          /* PRQA S 1536 # Advisory R-2.4 */
{
    const ether_avb_tx_queue_type_etnb * p_tx_queue_config; ///< Pointer to Tx Queue Configuration
    const ether_avb_rx_queue_type_etnb * p_rx_queue_config; ///< Pointer to Rx Queue Configuration
    uint8_t number_of_tx_queue;                             ///< Number of Tx Queue
    uint8_t number_of_rx_queue;                             ///< Number of Rx Queue
} ether_avb_queue_config_type_etnb;

/* ETNB LLDriver specific hardware configuration */
typedef struct st_ether_etnb_config_type                    /* PRQA S 1536 # Advisory R-2.4 */
{
    ether_avb_queue_config_type_etnb queue_config;          ///< Queue Configuration
    ether_avb_rx_config_type_etnb    rx_config;             ///< Rx Configuration
    ether_avb_tx_q_prio_type         tx_config;             ///< Tx Configuration
    ether_avb_option_type_t          ecbs;                  ///< Enable Credit Based Shaping
#if (ETHER_AVB_CFG_QOS_SUPPORT)                             /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    ether_avb_ctrl_priority_type ctrl_priority;             ///< Control Priority
#endif
} ether_etnb_config_type;

/** ETHER extension configures the buffer descriptor for ETHER. */
typedef struct st_ether_avb_extended_cfg                         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t eth_mac_addr[6];                                     ///< Mac address target
    ether_avb_control_mode_t       ether_avb_cfg_type_tx_isr;    ///< Setting option for tx interrupt type.
    ether_avb_control_mode_t       ether_avb_cfg_type_rx_isr;    ///< Setting option for rx interrupt type.
    ether_avb_control_mode_t       ether_avb_ctl_mode;           ///< Setting option for polling or interrupt mode.
    ether_avb_filter_action_type_t ether_avb_filter_action_type; ///< Configuration filter action type.
    uint8_t                   * p_mac_address_filter;            ///< MAC address filter
    ether_avb_header_type_t     header_data_custom;              ///< Header data custom enable
    const void                * p_hw_unit_config;                ///< Hardware configuration for Ethernet AVB specific.
    ether_avb_loopback_config_t ether_loopback_config;           ///< Loop back mode enable
    ether_avb_network_speed_t   ether_network_speed;             ///< Transfer Rate
    ether_avb_phy_interface_t   ether_phy_interface;             ///< PHY Interface Select
#if (2 == BSP_FEATURE_ETH_AVB_NUM_CHANNELS)
    ether_avb_sgmii_operation_mode_t ether_bypassMode;           ///< SGMII operation mode select
    IRQn_Type sgmii_irq;                                         ///< Interrupt number for SGMII
    uint32_t  sgmii_interrupt_priority;                          ///< Interrupt priority for SGMII
#endif
    uint8_t * p_mac_address_target;                              ///< Mac address target
    uint8_t   number_of_addr_filter;                             ///< Used to determine number of address add to list multicast.
    uint16_t  ether_type;                                        ///< Ethernet type in Header data
    uint32_t  ether_avb_ram_size;                                ///< Ethernet RAM size
    uint8_t * p_mem_pool_buffer_table;                           ///< Ethernet RAM memory pool buffer table
    IRQn_Type other_irq;                                         ///< Other Management Interrupt number
    uint32_t  interrupt_priority;                                ///< Other interrupt priority
} ether_avb_extended_cfg_t;

typedef struct st_ether_avb_tx_ctrl_tag_type                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t tag : 10;                                           ///< Frame tag
    uint32_t tsr : 1;                                            ///< Timestamp storage request
} ether_avb_tx_ctrl_tag_type;

typedef union u_ether_avb_tx_rx_ctrl                             /* PRQA S 1536 # Advisory R-2.4 */
{                                                                /* PRQA S 0750 # Advisory R-19.2 */
    ether_avb_tx_ctrl_tag_type tx_ctrl;                          ///< Tx Control field

    /** Allow access of the whole word */
    uint32_t word;                                               /* PRQA S 1710 # Advisory D-4.5 */
} ether_avb_tx_rx_ctrl;

/** @endcond */

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t R_ETHER_AVB_Open(ether_ctrl_t * const p_ctrl, ether_cfg_t const * const p_cfg);

fsp_err_t R_ETHER_AVB_Close(ether_ctrl_t * const p_ctrl);

fsp_err_t R_ETHER_AVB_Read(ether_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t * const length_bytes);

fsp_err_t R_ETHER_AVB_Write(ether_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t const frame_length);

fsp_err_t R_ETHER_AVB_CallbackSet(ether_ctrl_t * const          p_ctrl,
                                  void (                      * p_callback)(ether_callback_args_t *), /* PRQA S 1336 # Rule-8.2 */
                                  void * const                  p_context,
                                  ether_callback_args_t * const p_callback_memory);

fsp_err_t R_ETHER_AVB_TxStatusGet(ether_ctrl_t * const p_ctrl, void * const p_buffer_address);

fsp_err_t R_ETHER_AVB_BufferRelease(ether_ctrl_t * const p_ctrl);

fsp_err_t R_ETHER_AVB_RxBufferUpdate(ether_ctrl_t * const p_ctrl, void * const p_buffer);

fsp_err_t R_ETHER_AVB_LinkProcess(ether_ctrl_t * const p_ctrl);
fsp_err_t R_ETHER_AVB_WriteBuffer(ether_ctrl_t * const p_ctrl, uint32_t buf_id, uint32_t const frame_length);
fsp_err_t R_ETHER_AVB_GetTxBuffer(ether_ctrl_t * const p_ctrl, /* PRQA S 1710 # Advisory D-4.5 */
                                  uint8_t              priority,
                                  uint32_t           * p_buf_id,
                                  void * const         p_buffer,
                                  uint32_t * const     frame_length);
fsp_err_t R_ETHER_AVB_TxConfirm(ether_ctrl_t * const p_ctrl);

fsp_err_t R_ETHER_AVB_ReadQueue(ether_ctrl_t * const p_ctrl,
                                uint8_t              queue_idx,
                                void * const         p_buffer,
                                uint32_t * const     length_bytes);

fsp_err_t R_ETHER_AVB_SetMACAddr(ether_ctrl_t * const p_ctrl, const uint8_t * p_mac_address);

fsp_err_t R_ETHER_AVB_GetMACAddr(ether_ctrl_t * const p_ctrl, uint8_t * p_mac_address);

fsp_err_t R_ETHER_AVB_UpdateQueueStream(ether_ctrl_t * const  p_ctrl,
                                        const uint8_t         queue_index,
                                        const uint8_t * const p_stream_id);
fsp_err_t R_ETHER_AVB_EnableTxTimestamp(ether_ctrl_t * const p_ctrl, uint32_t buf_id);
fsp_err_t R_ETHER_AVB_GetTxTimestamp(ether_ctrl_t * const        p_ctrl,
                                     uint32_t                    buf_id,
                                     ether_avb_time_stamp_type * p_time_stamp);

fsp_err_t R_ETHER_AVB_GetRxTimestamp(ether_ctrl_t * const p_ctrl, ether_avb_time_stamp_type * p_time_stamp);

/*******************************************************************************************************************//**
 * @} (end addtogroup ETHER_AVB)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif                                 /* R_ETHER_AVB_H */
