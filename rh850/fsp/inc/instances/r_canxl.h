/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_CANXL_H
#define R_CANXL_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_canxl_cfg.h"
#include "r_can_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CANXL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define CANXL_TX_FIFO_QUEUE_NUM        (8UL)
#define CANXL_TX_PRIORITY_QUEUE_NUM    (32UL)
#define CANXL_RX_FIFO_QUEUE_NUM        (8UL)
#define CANXL_TX_FILTER_NUM            (16UL)

/** Function Macro helper for setting RX Filter Ref Mask */

/** Rx Filter Ref Mask shift for Rx Header R0 Classic CAN Frame */
#define CANXL_REFMASK_CC_FDF_R0(x)                                ((uint32_t) (x) << 31)                   /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_CC_XLF_R0(x)                                ((x) << 30)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_CC_XTD_R0(x)                                ((x) << 29)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_CC_ID_R0(x)                                 (((x) >> 11) | (((x) & 0x07FFUL) << 18)) /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Header R1 Classic CAN Frame */
#define CANXL_REFMASK_CC_RTR_R1(x)                                ((x) << 26)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_CC_DLC_R1(x)                                ((x) << 16)                              /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Data Word 0 RDATA0 Classic CAN Frame */
#define CANXL_REFMASK_CC_RDATA(x)                                 ((x))                                    /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Header R0 CAN-FD Frame */
#define CANXL_REFMASK_FD_FDF_R0(x)                                ((uint32_t) (x) << 31)                   /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_FD_XLF_R0(x)                                ((x) << 30)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_FD_XTD_R0(x)                                ((x) << 29)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_FD_ID_R0(x)                                 (((x) >> 11) | (((x) & 0x07FFUL) << 18)) /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Header R1 CAN-FD Frame */
#define CANXL_REFMASK_FD_BRS_R1(x)                                ((x) << 25)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_FD_ESI_R1(x)                                ((x) << 20)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_FD_DLC_R1(x)                                ((x) << 16)                              /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Data Word 0 RDATA0 CAN-FD Frame */
#define CANXL_REFMASK_FD_RDATA0(x)                                ((x))                                    /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Header R0 CAN-XL Frame */
#define CANXL_REFMASK_XL_FDF_R0(x)                                ((uint32_t) (x) << 31)                   /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_XL_XLF_R0(x)                                ((x) << 30)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_XL_ID_R0(x)                                 ((x) << 18)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_XL_RRS_R0(x)                                ((x) << 17)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_XL_SEC_R0(x)                                ((x) << 16)                              /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_XL_VCID_R0(x)                               ((x) << 8)                               /* PRQA S 1534 # Advisory R-2.5 */
#define CANXL_REFMASK_XL_SDT_R0(x)                                ((x) << 0)                               /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Header R1 CAN-XL Frame */
#define CANXL_REFMASK_XL_DLC_XL_R1(x)                             ((x) << 16)                              /* PRQA S 1534 # Advisory R-2.5 */

/** Rx Filter Ref Mask shift for Rx Header R2 CAN-XL Frame */
#define CANXL_REFMASK_XL_AF_R2(x)                                 ((x) << 0)                               /* PRQA S 1534 # Advisory R-2.5 */

/** Get Rx Header R0 Classical CAN value */
#define CANXL_REFMASK_CC_R0(fdf, xlf, xtd, id)                    (CANXL_REFMASK_CC_FDF_R0(fdf) |          /* PRQA S 1534 # Advisory R-2.5 */ \
                                                                   CANXL_REFMASK_CC_XLF_R0(xlf) |                                             \
                                                                   CANXL_REFMASK_CC_XTD_R0(xtd) |                                             \
                                                                   CANXL_REFMASK_CC_ID_R0(id))

/** Get Rx Header R1 Classical CAN value */
#define CANXL_REFMASK_CC_R1(rtr, dlc)                             (CANXL_REFMASK_CC_RTR_R1(rtr) | /* PRQA S 1534 # Advisory R-2.5 */ \
                                                                   CANXL_REFMASK_CC_DLC_R1(dlc))

/** Get Rx Header R0 CAN-FD value */
#define CANXL_REFMASK_FD_R0(fdf, xlf, xtd, id)                    (CANXL_REFMASK_FD_FDF_R0(fdf) | /* PRQA S 1534 # Advisory R-2.5 */ \
                                                                   CANXL_REFMASK_FD_XLF_R0(xlf) |                                    \
                                                                   CANXL_REFMASK_FD_XTD_R0(xtd) |                                    \
                                                                   CANXL_REFMASK_FD_ID_R0(id))

/** Get Rx Header R1 CAN-FD value */
#define CANXL_REFMASK_FD_R1(brs, esi, dlc)                        (CANXL_REFMASK_FD_BRS_R1(brs) | /* PRQA S 1534 # Advisory R-2.5 */ \
                                                                   CANXL_REFMASK_FD_ESI_R1(esi) |                                    \
                                                                   CANXL_REFMASK_FD_DLC_R1(dlc))

/** Get Rx Header R0 CAN-XL value */
#define CANXL_REFMASK_XL_R0(fdf, xlf, id, rrs, sec, vcid, sdt)    (CANXL_REFMASK_XL_FDF_R0(fdf) | /* PRQA S 1534 # Advisory R-2.5 */ \
                                                                   CANXL_REFMASK_XL_XLF_R0(xlf) |                                    \
                                                                   CANXL_REFMASK_XL_ID_R0(id) |                                      \
                                                                   CANXL_REFMASK_XL_RRS_R0(rrs) |                                    \
                                                                   CANXL_REFMASK_XL_SEC_R0(sec) |                                    \
                                                                   CANXL_REFMASK_XL_VCID_R0(vcid) |                                  \
                                                                   CANXL_REFMASK_XL_SDT_R0(sdt))

/** Get Rx Header R1 CAN-XL value */
#define CANXL_REFMASK_XL_R1(dlc_xl)                               CANXL_REFMASK_XL_DLC_XL_R1(dlc_xl) /* PRQA S 1534 # Advisory R-2.5 */

/** Get Rx Header R2 CAN-XL value */
#define CANXL_REFMASK_XL_R2(af)                                   CANXL_REFMASK_XL_AF_R2(af);        /* PRQA S 1534 # Advisory R-2.5 */

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CANXL Status */
typedef enum e_canxl_status                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_STATUS_INT           = (1U << 2),                           ///< This node is integrating into CAN bus
    CANXL_STATUS_CLK_ACT       = (1U << 4),                           ///< Clock is active
    CANXL_STATUS_ERROR_PASSIVE = (1U << 6),                           ///< Channel in error-passive state
    CANXL_STATUS_BUS_OFF       = (1U << 7),                           ///< Channel in bus-off state
    CANXL_STATUS_INACTIVE      = (1UL << 8),                          ///< CANXL is inactive
    CANXL_STATUS_IDLE          = (1UL << 9),                          ///< CANXL in Idle state
    CANXL_STATUS_RECEIVING     = (1UL << 10),                         ///< CANXL is receiving
    CANXL_STATUS_TRANSMITTING  = (1UL << 11),                         ///< CANXL is transmitting
} canxl_status_t;                                                     /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL Error Code */
typedef enum e_canxl_error                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_ERROR_MH_RX_FILTER  = R_XCAN0_ERR_RAW_MH_RX_FILTER_ERR_Msk, ///< Rx Filtering not finished
    CANXL_ERROR_MH_MEM_SFTY   = R_XCAN0_ERR_RAW_MH_MEM_SFTY_ERR_Msk,  ///< Error detected in LMEM
    CANXL_ERROR_MH_REG_CRC    = R_XCAN0_ERR_RAW_MH_REG_CRC_ERR_Msk,   ///< CRC error at register bank
    CANXL_ERROR_MH_DESC       = R_XCAN0_ERR_RAW_MH_DESC_ERR_Msk,      ///< CRC error detected on Rx/Tx Descriptor
    CANXL_ERROR_MH_AP_PARITY  = R_XCAN0_ERR_RAW_MH_AP_PARITY_ERR_Msk, ///< Parity error at address pointer
    CANXL_ERROR_MH_DP_PARITY  = R_XCAN0_ERR_RAW_MH_DP_PARITY_ERR_Msk, ///< Parity error at Rx data
    CANXL_ERROR_MH_DP_SEQ     = R_XCAN0_ERR_RAW_MH_DP_SEQ_ERR_Msk,    ///< Incorrect sequence between MH and PRT
    CANXL_ERROR_MH_DP_DO      = R_XCAN0_ERR_RAW_MH_DP_DO_ERR_Msk,     ///< Data Overflow Rx Buffer
    CANXL_ERROR_MH_DP_TO      = R_XCAN0_ERR_RAW_MH_DP_TO_ERR_Msk,     ///< TX_MSG timeout between MH and PRT
    CANXL_ERROR_MH_DMA_TO     = R_XCAN0_ERR_RAW_MH_DMA_TO_ERR_Msk,    ///< DMA_AXI timeout
    CANXL_ERROR_MH_DMA_CH     = R_XCAN0_ERR_RAW_MH_DMA_CH_ERR_Msk,    ///< Routing error
    CANXL_ERROR_MH_RD_RESP    = R_XCAN0_ERR_RAW_MH_RD_RESP_ERR_Msk,   ///< Read Access to SMEM respective LMEM
    CANXL_ERROR_MH_WR_RESP    = R_XCAN0_ERR_RAW_MH_WR_RESP_ERR_Msk,   ///< Write Access to SMEM respective LMEM
    CANXL_ERROR_MH_MEM_TO     = R_XCAN0_ERR_RAW_MH_MEM_TO_ERR_Msk,    ///< Access Local Memory timeout
    CANXL_ERROR_PRT_ABORTED   = R_XCAN0_ERR_RAW_PRT_ABORTED_Msk,      ///< TX_MSG abort
    CANXL_ERROR_PRT_USOS      = R_XCAN0_ERR_RAW_PRT_USOS_Msk,         ///< Unexpected start sequence TX_MSG
    CANXL_ERROR_PRT_TX_DU     = R_XCAN0_ERR_RAW_PRT_TX_DU_Msk,        ///< Underrun at TX_MSG sequence
    CANXL_ERROR_PRT_RX_DO     = R_XCAN0_ERR_RAW_PRT_RX_DO_Msk,        ///< Overflow at RX_MSG sequence
    CANXL_ERROR_PRT_IFF_RQ    = R_XCAN0_ERR_RAW_PRT_IFF_RQ_Msk,       ///< Invalid frame format at TX_MSG
    CANXL_ERROR_PRT_BUS_ERR   = R_XCAN0_ERR_RAW_PRT_BUS_ERR_Msk,      ///< Bus Error
    CANXL_ERROR_PRT_E_PASSIVE = R_XCAN0_ERR_RAW_PRT_E_PASSIVE_Msk,    ///< Error Passive
    CANXL_ERROR_PRT_BUS_OFF   = R_XCAN0_ERR_RAW_PRT_BUS_OFF_Msk,      ///< Bus off
    CANXL_ERROR_TOP_MUX_TO    = R_XCAN0_ERR_RAW_TOP_MUX_TO_ERR_Msk,   ///< Timeout at top-level
} canxl_error_t;                                                      /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL Filter Target Receive FIFO */
typedef enum e_canxl_fe_rx_fifo                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_FE_RX_FIFO_0 = 0,                                           ///< CANXL RX FIFO Queue 0
    CANXL_FE_RX_FIFO_1 = 1,                                           ///< CANXL RX FIFO Queue 1
    CANXL_FE_RX_FIFO_2 = 2,                                           ///< CANXL RX FIFO Queue 2
    CANXL_FE_RX_FIFO_3 = 3,                                           ///< CANXL RX FIFO Queue 3
    CANXL_FE_RX_FIFO_4 = 4,                                           ///< CANXL RX FIFO Queue 4
    CANXL_FE_RX_FIFO_5 = 5,                                           ///< CANXL RX FIFO Queue 5
    CANXL_FE_RX_FIFO_6 = 6,                                           ///< CANXL RX FIFO Queue 6
    CANXL_FE_RX_FIFO_7 = 7,                                           ///< CANXL RX FIFO Queue 7
} canxl_fe_rx_fifo_t;                                                 /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL RX Filter Element Word Index */
typedef enum e_canxl_fe_wi                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_FE_WI_NONE     = 0U,                                        ///< Filter Element not compare
    CANXL_FE_WI_R0       = 1U,                                        ///< Filter Element select R0 to compare
    CANXL_FE_WI_R1       = 2U,                                        ///< Filter Element select R1 to compare
    CANXL_FE_WI_R2_RDATA = 3U,                                        ///< Filter Element select R2 (CANXL) or first 4 bytes of the received Data (CAN, CANFD) to compare
} canxl_fe_wi_t;                                                      /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL RX Filter Element Match action */
typedef enum e_canxl_fe_match                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_FE_MATCH_ACCEPT = 0U,                                       ///< Filter Element accept frame on match
    CANXL_FE_MATCH_REJECT = 1U,                                       ///< Filter Element reject the frame on match
} canxl_fe_match_t;                                                   /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL Message Handler maximum number of Tx message retransmission */
typedef enum e_canxl_max_retrans                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_MAX_RETRANSMISSION_NONE = 0U,                               ///< No Re-transmission
    CANXL_MAX_RETRANSMISSION_1,                                       ///< 1 Re-transmission
    CANXL_MAX_RETRANSMISSION_2,                                       ///< 2 Re-transmission
    CANXL_MAX_RETRANSMISSION_3,                                       ///< 3 Re-transmission
    CANXL_MAX_RETRANSMISSION_4,                                       ///< 4 Re-transmission
    CANXL_MAX_RETRANSMISSION_5,                                       ///< 5 Re-transmission
    CANXL_MAX_RETRANSMISSION_6,                                       ///< 6 Re-transmission
    CANXL_MAX_RETRANSMISSION_UNLIMITED,                               ///< Unlimited Re-transmission
} canxl_max_retrans_t;

/* CANXL Tx descriptor status */
typedef enum e_canxl_tx_desc_sts                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_TX_DESCRIPTOR_STS_NONE         = 0x00U,                     ///< None
    CANXL_TX_DESCRIPTOR_STS_SENT_SUCCESS = 0x01U,                     ///< Message sent successfully
    CANXL_TX_DESCRIPTOR_STS_NOT_SENT     = 0x02U,                     ///< Message not sent after a number of trials
    CANXL_TX_DESCRIPTOR_STS_SKIPPED      = 0x03U,                     ///< Message skipped due to HFI
    CANXL_TX_DESCRIPTOR_STS_REJECTED     = 0x04U,                     ///< Message rejected by TX filter
    CANXL_TX_DESCRIPTOR_STS_PARITY_ERR   = 0x0FU,                     ///< Message acknowledge data with parity error
} canxl_tx_desc_sts_t;

/* CANXL Rx descriptor status */
typedef enum e_canxl_rx_desc_sts                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_RX_DESC_STS_NONE           = 0x00U,                         ///< None
    CANXL_RX_DESC_STS_RCV_SUCCESS    = 0x01U,                         ///< Message received successfully
    CANXL_RX_DESC_STS_RCV_N_FILTERED = 0x02U,                         ///< Message received but not filtered
    CANXL_RX_DESC_STS_PARITY_ERR     = 0x0FU,                         ///< Message acknowledge data with parity error
} canxl_rx_desc_sts_t;                                                /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL Protocol Control Mode @ref r-canxl-prt-mode */
typedef enum e_canxl_prt_mode                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_PRT_MODE_CC_ONLY      = 0x0000U,                            ///< Support Classical CAN only
    CANXL_PRT_MODE_CC_FD        = 0x0001U,                            ///< Support Classical CAN and CANFD
    CANXL_PRT_MODE_CC_FD_XL     = 0x0003U,                            ///< Support Classical CAN, CANFD, CANXL frame
    CANXL_PRT_MODE_XL_ONLY      = 0x0403U,                            ///< Error signal disabled, XL Frame only without PWM Encoding
    CANXL_PRT_MODE_XL_ONLY_PWME = 0x0603U,                            ///< Error signal disabled, XL Frame only with PWM Encoding
} canxl_prt_mode_t;

/** CANXL Frame format */
typedef enum e_canxl_frame_format                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_FRAME_FORMAT_CC = 0x00U,                                    ///< CANXL Frame Format Classic CAN
    CANXL_FRAME_FORMAT_FD = 0x02U,                                    ///< CANXL Frame Format CAN FD
    CANXL_FRAME_FORMAT_XL = 0x03U,                                    ///< CANXL Frame Format CAN XL
} canxl_frame_format_t;

/** CANXL Tx Filter Field */
typedef enum e_canxl_tx_filter_field                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_TX_FILTER_FIELD_VCID = 0x00U,                               ///< CANXL Tx Filter Field VCID
    CANXL_TX_FILTER_FIELD_SDT  = 0x01U,                               ///< CANXL Tx Filter Field SDT
} canxl_tx_filter_field_t;                                            /* PRQA S 1535 # Advisory R-2.3 */

/** CANXL Timestamp Timer source */
typedef enum e_canxl_timestamp_timer                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    CANXL_TIMESTAMP_TIMER_GPTP_0 = 0x00U,                             ///< CANXL Timestamp source GPTP Timer 0
    CANXL_TIMESTAMP_TIMER_GPTP_1 = 0x01U,                             ///< CANXL Timestamp source GPTP Timer 1
} canxl_timestamp_timer_t;

/** CANXL Classical CAN and FD frame receive word R0 */
typedef struct st_canxl_rx_word_cc_fd_r0                              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t id      : 29;                                            ///< Frame ID
    uint32_t id_mode : 1;                                             ///< Frame ID mode
    uint32_t format  : 2;                                             ///< Frame format
} canxl_rx_word_cc_fd_r0_t;

/** CANXL Classical CAN frame receive word R1 */
typedef struct st_canxl_rx_word_cc_r1                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t filter_index : 8;                                        ///< The filter index that match the frame
    uint32_t filter_match : 1;                                        ///< If set to 1 the frame is matched by the filter index
    uint32_t black_list   : 1;                                        ///< If set to 1 the frame is matched by the black list filter
    uint32_t filter_abort : 1;                                        ///< If set to 1 the filtering process ended before complete with no match
    uint32_t              : 5;
    uint32_t dlc          : 4;                                        ///< CAN data length code
    uint32_t              : 6;
    uint32_t frame_type   : 1;                                        ///< CAN Frame type (0: Data/ 1:Remote)
    uint32_t              : 5;
} canxl_rx_word_cc_r1_t;

/** CANXL FD frame receive word R1 */
typedef struct st_canxl_rx_word_fd_r1  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t filter_index : 8;         ///< The filter index that matches the frame
    uint32_t filter_match : 1;         ///< If set to 1 the frame is matched by the filter index
    uint32_t black_list   : 1;         ///< If set to 1 the frame is matched by the black list filter
    uint32_t filter_abort : 1;         ///< If set to the the filtering process was ending before complete with no match
    uint32_t              : 5;
    uint32_t dlc          : 4;         ///< CAN data length code
    uint32_t esi          : 1;         ///< Error signal indicator
    uint32_t              : 4;
    uint32_t brs          : 1;         ///< Bit rate switching
    uint32_t              : 6;
} canxl_rx_word_fd_r1_t;

/** CANXL XL frame receive word R0 */
typedef struct st_canxl_rx_word_xl_r0  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t sdu_type : 8;             ///< SDU Type
    uint32_t vcid     : 8;             ///< Virtual CAN Network ID
    uint32_t sec      : 1;             ///< Simple Extended Content
    uint32_t rrs      : 1;             ///< Remote Request Substitution
    uint32_t id       : 11;            ///< Priority ID
    uint32_t          : 1;
    uint32_t format   : 2;             ///< Frame Format
} canxl_rx_word_xl_r0_t;

/** CANXL XL Frame receive word R1 */
typedef struct st_canxl_rx_word_xl_r1  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t filter_index : 8;         ///< The filter index that match the frame
    uint32_t filter_match : 1;         ///< If set to 1 the frame is matched by the filter index
    uint32_t black_list   : 1;         ///< If set to 1 the frame is matched by the black list filter
    uint32_t filter_abort : 1;         ///< If set to the the filtering process was ending before complete with no match
    uint32_t              : 5;
    uint32_t dlc_xl       : 11;        ///< XL Data Length code
    uint32_t              : 5;
} canxl_rx_word_xl_r1_t;

/** CANXL XL Frame receive word R2 */
typedef struct st_canxl_rx_word_xl_r2    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t acceptance_field;           ///< CANXL Acceptance Field
} canxl_rx_word_xl_r2_t;

/** CANXL RX Filter Reference and Mask Pair */
typedef struct st_canxl_rx_ref_mask      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t ref;                        ///< Rx Filter reference value
    uint32_t mask;                       ///< Rx Filter mask value
} canxl_rx_ref_mask_t;

/** CANXL RX Filter Element struct */
typedef struct st_canxl_rx_fe            /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t ref_0      : 8;             ///< Comparison Reference Index 0
    uint32_t word_0     : 2;             ///< Word Index 0 Select Rx message header to compare
    uint32_t match_0    : 1;             ///< Accept or Reject on match 0 (1: Reject, 0: Accept)
    uint32_t            : 1;
    uint32_t ref_1      : 8;             ///< Comparison Reference Index 1
    uint32_t word_1     : 2;             ///< Word Index 1 Select Rx message header to compare
    uint32_t match_1    : 1;             ///< Accept or Reject on match 1 (1: Reject, 0: Accept)
    uint32_t            : 3;
    uint32_t black_list : 1;             ///< When set to 1 the black_list bit defined in the RX message header is set to 1
    uint32_t irq        : 1;             ///< When set to 1 an interrupt is triggered to the system when a match is detected
    uint32_t fifo       : 4;             ///< RX FIFO Queue Number to store the receive CAN data
} canxl_rx_fe_t;

/** CANXL Data timing configuration */
typedef struct st_canxl_data_timing_cfg  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t time_segment_1;             ///< Time segment 1 control.
    uint32_t time_segment_2;             ///< Time segment 2 control.
    uint32_t synchronization_jump_width; ///< Synchronization jump width.
    uint32_t delay_compensation_offset;  ///< Transmitter Delay compensation offset
} canxl_data_timing_cfg_t;

/** CANXL PWM Encoding configuration */
typedef struct st_canxl_pwm_encoding_cfg /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t pwm_short;                   ///< PWM phase Short.
    uint8_t pwm_long;                    ///< PWM phase Long.
    uint8_t pwm_offset;                  ///< PWM Offset.
} canxl_pwm_encoding_cfg_t;

/** CANXL Protocol Control config */
typedef struct st_canxl_prt_cfg          /* PRQA S 1536 # Advisory R-2.4 */
{
    canxl_prt_mode_t mode;               ///< Protocol controller mode
    uint8_t          delay_compensation; ///< Enable/Disable delay compensation
    uint8_t          disable_exception;  ///< Enable/Disable Exception handling (1: Disable, 0: Enable)
} canxl_prt_cfg_t;

/* CANXL Transmit FIFO Queue link list desc  */
typedef struct st_canxl_tx_fq_desc       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t dma_info_1;                 // DMA Info 1
    uint32_t dma_info_2;                 // DMA Info 2
    uint64_t timestamp;                  // Timestamp
    uint32_t t0;                         // Transmit header 0
    uint32_t t1;                         // Transmit header 1
    uint32_t t2_td0;                     // Transmit header 2 or Transmit data word 0
    uint32_t tx_ap_td1;                  // Transmit data pointer or Transmit data word 1
} canxl_tx_fq_desc_t;

/* CANXL Transmit Priority Queue link list desc  */
typedef struct st_canxl_tx_pq_desc       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t dma_info_1;                 // DMA Info 1
    uint32_t dma_info_2;                 // DMA Info 2
    uint64_t timestamp;                  // Timestamp
    uint32_t t0;                         // Transmit header 0
    uint32_t t1;                         // Transmit header 1
    uint32_t t2_td0;                     // Transmit header 2 or Transmit data word 0
    uint32_t tx_ap_td1;                  // Transmit data pointer or Transmit data word 1
} canxl_tx_pq_desc_t;

/** CANXL Transmit Fifo Queue Config */
typedef struct st_canxl_tx_fq_cfg        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t             enable;         ///< Enable/Disable Transmit FIFO Queue
    uint16_t             depth;          ///< Transmit FIFO Queue depth
    uint32_t           * p_label;        ///< Pointer memory store label of transmit frame
    canxl_tx_fq_desc_t * p_descs;        ///< Pointer memory store transmit fifo queue descriptors
} canxl_tx_fq_cfg_t;

/** CANXL Transmit Priority Queue Config */
typedef struct st_canxl_tx_pq_cfg        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             enable;         ///< Enable/Disable Transmit Priority Queue
    uint32_t           * p_label;        ///< Pointer memory store label of transmit frame
    canxl_tx_pq_desc_t * p_pq_descs;     ///< Pointer to priority queue descriptors
} canxl_tx_pq_cfg_t;

#if CANXL_CFG_USE_TX_FILTER

/** CANXL Transmit Filter Config */
typedef struct st_canxl_tx_filter_cfg  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  enable;                   ///< Enable Tx Filter
    uint8_t  mode;                     ///< Accept/reject matched XL frame (0: Reject on match, 1:Accept on match)
    uint8_t  can_fd;                   ///< Accept/reject all FD frame (0: Accept, 1:Reject)
    uint8_t  cc_can;                   ///< Accept/reject all classical frame (0: Accept, 1:Reject)
    uint8_t  irq_en;                   ///< Enable/Disable interrupt trigger when filter reject frame
    uint8_t  comb;                     ///< Enables combining ref[n] and ref[n+1] as a filter pair (n is even).
    uint8_t  mask;                     ///< Enables masking mode ref[n] as reference and ref[n+1] as mask(n is even).
    uint16_t valid;                    ///< Enables reference value ref[n] (1:Enabled, 0:disabled).
    uint16_t field;                    ///< Selects the filter field for ref[n] (0:SDT, 1:VCID).
    uint8_t  ref[CANXL_TX_FILTER_NUM]; ///< Pointer to reference values array
} canxl_tx_filter_cfg_t;
#endif

/* CANXL TXFQ control struct */
typedef struct st_canxl_tx_fq_ctrl                        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t head;                                        // Head index to read frame info of TXFQ
    uint16_t tail;                                        // Tail index to write status and timestamp of TXFQ
    uint16_t pending;                                     // Number of waiting to read frame in TXFQ
    uint16_t rc;                                          // Current rolling counter of TXFQs
} canxl_tx_fq_ctrl_t;

/* CANXL LRAM Transmit FIFO Descriptor  */
typedef struct st_canxl_lram_tx_fq_desc                   /* PRQA S 1536 # Advisory R-2.4 */
{
    canxl_tx_fq_desc_t current;                           // Current use descriptor
    canxl_tx_fq_desc_t next;                              // Next use descriptor
} canxl_lram_tx_fq_desc_t;

/** CANXL Transmit Configuration */
typedef struct st_canxl_tx_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    canxl_tx_fq_cfg_t tx_fq_cfg[CANXL_TX_FIFO_QUEUE_NUM]; ///< Tx FIFO Queue Config
    canxl_tx_pq_cfg_t tx_pq_cfg;                          ///< Tx Priority Queue Config
#if CANXL_CFG_USE_TX_FILTER
    canxl_tx_filter_cfg_t tx_filter_cfg;                  ///< Tx Filter Config
#endif
} canxl_tx_cfg_t;

/** CANXL Receive Filter Configuration */
typedef struct st_rx_filter_cfg             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  num_filter;                    ///< Number of Filter element
    uint16_t num_ref_msk;                   ///< Number of Reference Mask Pair
    uint8_t  threshold;                     ///< The latest time to wait for the result of the RX filtering process
    uint8_t  default_fifo;                  ///< Default Rx FIFO number when accept non matching and/or non-filtered frame
    uint8_t  accept_non_matching;           ///< Enable/Disable accept non matching filter frame
    uint8_t  accept_non_filtered;           ///< Enable/Disable accept non filtered in time or over threshold frame

    canxl_rx_fe_t const       * p_rx_fe;    ///< Receive Filter rules list
    canxl_rx_ref_mask_t const * p_ref_mask; ///< Reference and Mask Pair list
} canxl_rx_filter_cfg_t;

/* CANXL Receive FIFO Queue descriptor  */
typedef struct st_canxl_rx_fq_desc          /* PRQA S 1536 # Advisory R-2.4 */
{
    union
    {                                       /* PRQA S 0750 # Advisory R-19.2 */
        struct st_canxl_rxfq_desc_dma_info_1
        {
            uint32_t sts             : 4;   // Rx FIFO descriptor status
            uint32_t rolling_counter : 5;   // Rolling counter
            uint32_t instance        : 3;   // CANXL instance number
            uint32_t rxfq_num        : 4;   // Rx FIFO Queue number
            uint32_t crc             : 9;   // CRC Number
            uint32_t                 : 2;
            uint32_t irq             : 1;   // Interrupt enable
            uint32_t next            : 1;   // Next indicate
            uint32_t                 : 1;
            uint32_t header          : 1;   // Bit indicate descriptor contain message header
            uint32_t valid           : 1;   // Bit indicate valid descriptor
        }        dma_info_1_b;
        uint32_t dma_info_1;
    };                                      /* PRQA S 0660 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t * p_rx_ap;                     // Received data address
    uint64_t   timestamp;                   // Received time stamps
} canxl_rx_fq_desc_t;

/* CANXL RXFQ control struct */
typedef struct st_canxl_rx_fq_ctrl          /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t head;                          // Head index to write frame info of RXFQ
    uint16_t tail;                          // Tail index to read status and timestamp of RXFQ
    uint16_t pending;                       // Number of waiting transmitted frame in RXFQ
} canxl_rx_fq_ctrl_t;

/* PRQA S 0635 ++ # DP_MSR_R-6.1_UC1 & DP_MSR_R-1.2_UC1 & DP_MSR_D-1.1_UC1 */
/** CANXL Received FIFO Queue Configuration */
typedef struct st_canxl_rx_fq_cfg          /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t enable : 1;                   ///< Enable/Disable Receive FIFO.
    uint16_t depth  : 15;                  ///< Configure Receive FIFO Depth.
    uint16_t container_size;               ///< Data container size. Container size must be a multiple of 4 bytes.

    canxl_rx_fq_desc_t * p_descs;          ///< Receive descriptor list.
    uint8_t            * p_data_container; ///< Receive Data container. This container contains all the received data.
} canxl_rx_fq_cfg_t;

/* PRQA S 0635 -- */

/** CANXL Receive Configuration */
typedef struct st_canxl_rx_cfg                                /* PRQA S 1536 # Advisory R-2.4 */
{
    canxl_rx_filter_cfg_t rx_filter_cfg;                      ///< Receive filter configuration
    canxl_rx_fq_cfg_t     rx_fq_cfg[CANXL_RX_FIFO_QUEUE_NUM]; ///< Receive FIFO Queue configurations
} canxl_rx_cfg_t;

/** CANXL Extended Configuration */
typedef struct st_canxl_extended_cfg                          /* PRQA S 1536 # Advisory R-2.4 */
{
    canxl_data_timing_cfg_t  * p_fd_timing;                   ///< FD data timing config.
    canxl_data_timing_cfg_t  * p_xl_timing;                   ///< XL data timing config.
    canxl_pwm_encoding_cfg_t * p_pwm_encoding;                ///< PWM encoding config.

    canxl_prt_cfg_t     prt_cfg;                              ///< Protocol control config
    canxl_max_retrans_t no_retrans;                           ///< Maximum number of retransmission

    canxl_rx_cfg_t const * p_rx_cfg;                          ///< Receive related config
    canxl_tx_cfg_t const * p_tx_cfg;                          ///< Transmit related config

    canxl_timestamp_timer_t timestamp_timer;                  ///< Timestamp timer source select

    uint32_t functional_int;                                  ///< Functional Interrupt select
    uint32_t error_int;                                       ///< Functional Error Interrupt select
    uint32_t safety_int;                                      ///< Safety Interrupt select

    IRQn_Type functional_irq;                                 ///< Functional Interrupt IRQ number
    uint32_t  functional_ipl;                                 ///< Functional Interrupt priority level

    IRQn_Type functional_error_irq;                           ///< Functional Error Interrupt IRQ number
    uint32_t  functional_error_ipl;                           ///< Functional Error Interrupt priority level

    IRQn_Type safety_irq;                                     ///< Safety Interrupt IRQ number
    uint32_t  safety_ipl;                                     ///< Safety Interrupt priority level
} canxl_extended_cfg_t;

/* CAN Instance Control Block   */
typedef struct st_canxl_instance_ctrl                         /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Parameters to control CAN peripheral device */
    can_cfg_t const    * p_cfg;                               // Pointer to the configuration structure
    uint32_t             open;                                // Open status of channel.
    can_operation_mode_t operation_mode;                      // CANXL operation mode.
    can_test_mode_t      test_mode;                           // CANXL test mode.
    R_XCAN_Type        * p_xcan_reg;                          // XCAN register
    R_CANXL_Type       * p_canxl_reg;                         // CANXL register

    canxl_lram_tx_fq_desc_t * p_lram_tx_fq_descs;             // Pointer to TX FIFO Queue descriptor in LRAM
    uint32_t                * p_lram_tx_pq_descs;             // Pointer to TX Priority Queue descriptor in LRAM
    canxl_rx_fe_t           * p_lram_rx_fe;                   // Pointer to Rx Filter Element in LRAM
    canxl_rx_ref_mask_t     * p_lram_ref_mask;                // Pointer to Ref Mask pair in LRAM

    canxl_tx_fq_ctrl_t tx_fq[CANXL_TX_FIFO_QUEUE_NUM];        // TX FIFO Queue control struct
    canxl_rx_fq_ctrl_t rx_fq[CANXL_RX_FIFO_QUEUE_NUM];        // RX FIFO Queue control struct

    /* PRQA S 1336 ++ # DP_MSR_R-8.2_UC1 */
    void (* p_callback)(can_callback_args_t *);               // Pointer to callback

    /* PRQA S 1336 -- */
    can_callback_args_t * p_callback_memory;                  // Pointer to optional callback argument memory
    void                * p_context;                          // Pointer to context to be passed into callback function
} canxl_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const can_api_t g_can_on_canxl;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_CANXL_Open(can_ctrl_t * const p_api_ctrl, can_cfg_t const * const p_cfg);
fsp_err_t R_CANXL_Close(can_ctrl_t * const p_api_ctrl);
fsp_err_t R_CANXL_Write(can_ctrl_t * const p_api_ctrl, can_buffer_t buffer, can_frame_t * const p_frame);
fsp_err_t R_CANXL_Read(can_ctrl_t * const p_api_ctrl, can_buffer_t buffer, can_frame_t * const p_frame);
fsp_err_t R_CANXL_ModeTransition(can_ctrl_t * const   p_api_ctrl,
                                 can_operation_mode_t operation_mode,
                                 can_test_mode_t      test_mode);
fsp_err_t R_CANXL_InfoGet(can_ctrl_t * const p_api_ctrl, can_info_t * const p_info);
fsp_err_t R_CANXL_CallbackSet(can_ctrl_t * const          p_api_ctrl,
                              void (                    * p_callback)(can_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                              void * const                p_context,
                              can_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end defgroup CANXL)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_CANXL_H */
