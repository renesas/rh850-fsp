/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_canxl.h"                                               /* PRQA S 0380 # DP_MSR_R-1.1_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define CANXL_OPEN                                   (0x5243584CU) // "RCXL" in ASCII

#define CANXL_PRV_CLOCK_ENABLE_VALUE                 (0x0000C407)
#define CANXL_PRV_CLOCK_DISABLE_VALUE                (0x0000C400)

#define CANXL_PRV_LRAM_OFFSET                        (0x02000U) // Local RAM Address
#define CANXL_PRV_LRAM_SIZE                          (4128)     // Local RAM Size

#define CANXL_PRV_AXI_1_MAX_PENDING                  (1UL)

#define CANXL_PRV_CRC_MASK_9                         (0x01FFU)
#define CANXL_PRV_CRC_POLY                           (0x167U)

/* Rx Filter Element Base Address and Length in LRAM */
#define CANXL_PRV_LRAM_RX_FE_BASE                    (0x0000U)

/* TX Priority Queue Descriptor Base Address and Length in Local RAM */
#define CANXL_PRV_LRAM_TX_PQ_DESCRIPTOR_BASE         (0x0A00UL)

/* TX FIFO Queue Descriptor Base Address and Length in Local RAM */
#define CANXL_PRV_LRAM_TX_FQ_DESCRIPTOR_BASE         (0x0E00U)

#define CANXL_PRV_BUFFER_TYPE_MASK                   (0x0fff00U)
#define CANXL_PRV_BUFFER_NUM_MASK                    (0x0000ffU)

/* Transmit FIFO Queue Descriptor Element 0 DMA Info 1 config value
 * VALID = 1, HD = 1, IRQ = 1
 * */
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_CFG_VALUE     (0xC8000000)

#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_VALID_MASK    (1UL << 31)
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_WRAP_POS      (29UL)
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_CRC_POS       (16UL)
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_FQN_POS       (12UL)
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_RC_POS        (4UL)
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_1_STS_MASK      (0xfUL)

/* Transmit FIFO Queue Descriptor Element 1 DMA Info 2 config value
 * NHDO = 0x3ff
 * */
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_2_CFG_VALUE     (0x03ffU << 2)

#define CANXL_PRV_TXFQ_DESC_DMA_INFO_2_SIZE_POS      (16UL)
#define CANXL_PRV_TXFQ_DESC_DMA_INFO_2_PLSRC_POS     (26UL)

/* Transmit FIFO Queue Descriptor Element 5 T0 common bit position*/
#define CANXL_PRV_TXFQ_DESC_T0_FORMAT_POS            (30UL)
#define CANXL_PRV_TXFQ_DESC_T0_XTD_POS               (29UL)
#define CANXL_PRV_TXFQ_DESC_T0_BASEID_POS            (18UL)

/* Transmit FIFO Queue Descriptor Element 5 T0 Header bit position for CANXL*/
#define CANXL_PRV_TXFQ_DESC_T0_RRS_POS               (17UL)
#define CANXL_PRV_TXFQ_DESC_T0_SEC_POS               (16UL)
#define CANXL_PRV_TXFQ_DESC_T0_VCID_POS              (8UL)
#define CANXL_PRV_TXFQ_DESC_T0_SDT_POS               (0UL)

/* Transmit FIFO Queue Descriptor Element 6 T1 common bit position*/
#define CANXL_PRV_TXFQ_DESC_T1_RTR_POS               (26UL)
#define CANXL_PRV_TXFQ_DESC_T1_DLC_POS               (16UL)

#define CANXL_PRV_TXFQ_DESC_T1_BRS_POS               (25UL)
#define CANXL_PRV_TXFQ_DESC_T1_ESI_POS               (20UL)

/* Receive FIFO Queue Descriptor Element 0 DMA Info bit position and mask */
#define CANXL_PRV_RXFQ_DESC_DMA_INFO_1_RC_POS        (4UL)
#define CANXL_PRV_RXFQ_DESC_DMA_INFO_1_FQN_POS       (12UL)

#define CANXL_PRV_RXFQ_DESC_DMA_INFO_1_IRQ_MSK       (1UL << 27UL)
#define CANXL_PRV_RXFQ_DESC_DMA_INFO_1_VALID_MSK     (1UL << 31UL)

/* Receive Message Header bit position*/
#define CANXL_PRV_RX_FQ_HEADER_R0_FORMAT_MSK         (3UL << 30)
#define CANXL_PRV_RX_FQ_HEADER_R0_FORMAT_POS         (30)

/* Transmit Priority Queue Descriptor Element 0 DMA Info 1 config calue
 * VALID = 1, HD = 1, IRQ = 1
 * */
#define CANXL_PRV_TXPQ_DESC_DMA_INFO_1_CFG_VALUE     (0xC8000000U)

#define CANXL_PRV_TXPQ_DESC_DMA_INFO_1_PQ_POS        (26UL)
#define CANXL_PRV_TXPQ_DESC_DMA_INFO_1_CRC_POS       (16UL)
#define CANXL_PRV_TXPQ_DESC_DMA_INFO_1_PQSN_POS      (11UL)

#define CANXL_PRV_TXPQ_DESC_DMA_INFO_1_STS_MASK      (0xfUL)

/* Transmit Priority Queue Descriptor Element 1 DMA Info 2 config value
 * TDO = 0x3ff
 * */
#define CANXL_PRV_TXPQ_DESC_DMA_INFO_2_CFG_VALUE     (0x03ffU << 2)

#define CANXL_PRV_TXPQ_DESC_DMA_INFO_2_SIZE_POS      (16UL)
#define CANXL_PRV_TXPQ_DESC_DMA_INFO_2_PLSRC_POS     (26UL)

/* Transmit Priority Queue Descriptor Element 5 T0 common bit position*/
#define CANXL_PRV_TXPQ_DESC_T0_FORMAT_POS            (30UL)
#define CANXL_PRV_TXPQ_DESC_T0_XTD_POS               (29UL)
#define CANXL_PRV_TXPQ_DESC_T0_BASEID_POS            (18UL)

/* Transmit Priority Queue Descriptor Element 5 T0 Header bit position for CANXL*/
#define CANXL_PRV_TXPQ_DESC_T0_RRS_POS               (17UL)
#define CANXL_PRV_TXPQ_DESC_T0_SEC_POS               (16UL)
#define CANXL_PRV_TXPQ_DESC_T0_VCID_POS              (8UL)
#define CANXL_PRV_TXPQ_DESC_T0_SDT_POS               (0UL)

/* Transmit Priority Queue Descriptor Element 6 T1 common bit position*/
#define CANXL_PRV_TXPQ_DESC_T1_RTR_POS               (26UL)
#define CANXL_PRV_TXPQ_DESC_T1_DLC_POS               (16UL)

#define CANXL_PRV_TXPQ_DESC_T1_BRS_POS               (25UL)
#define CANXL_PRV_TXPQ_DESC_T1_ESI_POS               (20UL)

/* Status bits to read in STAT register */
#define CANXL_PRV_STAT_MSK                           (0x00D4U)

/* Macros for access Functional event */
#define CANXL_PRV_EVT_FUNC_MH_TX_FQ_MSK              (0x0000ffUL)
#define CANXL_PRV_EVT_FUNC_MH_RX_FQ_MSK              (0x00ff00UL)
#define CANXL_PRV_EVT_FUNC_MH_TX_PQ_MSK              (0x010000UL)
#define CANXL_PRV_EVT_FUNC_TX_PQ_ISR_MSK             (0xFFFFFFFFUL)

/* Unlock Key value */
#define CANXL_PRV_ULK_KEY_0                          (0x1234U)
#define CANXL_PRV_ULK_KEY_1                          (0x4321U)

/* Test mode unlock key value */
#define CANXL_PRV_TMK_KEY_0                          (0x6789UL)
#define CANXL_PRV_TMK_KEY_1                          (0x9876UL)

/* Buffer abort all macros */
#define CANXL_PRV_RXFQ_ABORT_ALL                     (0xff)
#define CANXL_PRV_TXFQ_ABORT_ALL                     (0xff)
#define CANXL_PRV_TXPQ_ABORT_ALL                     (0xff)

#define CANXL_PRV_FD_FRAME_MAX_SIZE                  (64U)

/* Helper macros */
#define CANXL_PRV_11BIT_MASK                         (0x07FFUL)
#define CANXL_PRV_18BIT_MASK                         (0x03FFFFUL)
#define CANXL_PRV_29BIT_MASK                         (0x1FFFFFFFUL)

#define CANXL_PRV_WORD2BYTE_DIV                      (4U)

#define CANXL_PRV_DIV32(x)       ((uint32_t) (x) >> 5U) /* PRQA S 3472 # Advisory D-4.9 */
#define CANXL_PRV_REMAIN32(x)    ((x) & (0x1FU))        /* PRQA S 3472 # Advisory D-4.9 */

#if CANXL_CFG_PARAM_CHECKING_ENABLE

/* Nominal Bit rate parameter check */
 #define CANXL_BAUD_RATE_PRESCALER_MIN    (1U)
 #define CANXL_BAUD_RATE_PRESCALER_MAX    (0x1FU + 1U)

 #define CANXL_BAUD_RATE_NTSEG1_MIN       (2U)
 #define CANXL_BAUD_RATE_NTSEG1_MAX       (0x1FFU + 1U)

 #define CANXL_BAUD_RATE_NTSEG2_MIN       (2U)
 #define CANXL_BAUD_RATE_NTSEG2_MAX       (0x7FU + 1U)

 #define CANXL_BAUD_RATE_NSJW_MIN         (1U)
 #define CANXL_BAUD_RATE_NSJW_MAX         (0x7FU + 1U)

/* Data bit rate check */
 #define CANXL_BAUD_RATE_DTSEG1_MIN       (2U)
 #define CANXL_BAUD_RATE_DTSEG1_MAX       (0xFFU + 1U)

 #define CANXL_BAUD_RATE_DTSEG2_MIN       (2U)
 #define CANXL_BAUD_RATE_DTSEG2_MAX       (0x7FU + 1U)

 #define CANXL_BAUD_RATE_DSJW_MIN         (1U)
 #define CANXL_BAUD_RATE_DSJW_MAX         (0x7FU + 1U)

 #define CANXL_BAUD_RATE_TDCO_MAX         (0x7FU)

/* PWM Encoding check */
 #define CANXL_BAUD_RATE_PWMO_MAX         (0x3FU)

 #define CANXL_BAUD_RATE_PWML_MIN         (1U)
 #define CANXL_BAUD_RATE_PWML_MAX         (0x3FU + 1U)

 #define CANXL_BAUD_RATE_PWMS_MIN         (1U)
 #define CANXL_BAUD_RATE_PWMS_MAX         (0x3FU + 1U)

 #define CANXL_PRV_CC_FRAME_MAX_SIZE      (8UL)
 #define CANXL_PRV_XL_FRAME_MAX_SIZE      (2048UL)
#endif

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef union u_canxl_prv_frame_option /* PRQA S 3213,1536 # Advisory R-2.4 */
{                                      /* PRQA S 0750 # Advisory R-19.2 */
    struct
    {
        uint32_t brs : 1;              ///< Bit Rate Switching (BRS).
        uint32_t esi : 1;              ///< Error state set (ESI).
        uint32_t sec : 1;              ///< Simple Extended Content (SEC)
    }        option_b;
    uint32_t option;
} canxl_prv_frame_option_t;

typedef union u_canxl_prv_rx_word      /* PRQA S 3213,1536 # Advisory R-2.4 */
{                                      /* PRQA S 0750 # Advisory R-19.2 */
    struct st_canxl_prv_rx_word_cc     /* PRQA S 3213 # Advisory R-2.4 */
    {
        canxl_rx_word_cc_fd_r0_t r0;   ///< Classical CAN Frame receive word header 0 (R0)
        canxl_rx_word_cc_r1_t    r1;   ///< Classical CAN Frame receive word header 1 (R1)
        uint8_t rdata[4];              ///< Classical CAN Frame receive word data 0 (RDATA0)
    } can_classic;                     ///< Classical CAN Frame receive word

    struct st_canxl_prv_rx_word_fd     /* PRQA S 3213 # Advisory R-2.4 */
    {
        canxl_rx_word_cc_fd_r0_t r0;   ///< CAN FD Frame receive word header 0 (R0)
        canxl_rx_word_fd_r1_t    r1;   ///< CAN FD Frame receive word header 1 (R1)
        uint8_t rdata[4];              ///< CAN FD Frame receive word data 0 (RDATA0)
    } can_fd;                          ///< CAN FD Frame receive word

    struct st_canxl_prv_rx_word_xl     /* PRQA S 3213 # Advisory R-2.4 */
    {
        canxl_rx_word_xl_r0_t r0;      ///< CAN XL Frame receive word header 0 (R0)
        canxl_rx_word_xl_r1_t r1;      ///< CAN XL Frame receive word header 1 (R1)
        canxl_rx_word_xl_r2_t r2;      ///< CAN XL Frame receive word header 2 (R2)
    } can_xl;                          ///< CAN XL Frame receive word
} canxl_prv_rx_word_t;

/***********************************************************************************************************************
 * Const data
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static inline uint32_t r_canxl_get_bit_pos(uint32_t value);
static inline uint32_t r_canxl_bytes_to_dma_size(uint32_t bytes);
static inline uint32_t r_canxl_id_to_header_convert(uint32_t frame_id);
static inline uint32_t r_canxl_header_to_id_convert(uint32_t const header0);
static inline uint8_t  r_canxl_bytes_to_dlc_fd(uint16_t bytes);
static inline uint16_t r_canxl_dlc_fd_to_bytes(uint16_t dlc);
static inline uint32_t r_canxl_calc_next_rc(uint8_t current_rc, uint16_t fifo_depth);
static inline uint8_t  r_canxl_header_get_format(uint32_t header0);

static inline void r_canxl_prt_unlock(R_XCAN_Type * p_xcan_reg);
static inline void r_canxl_prt_test_unlock(R_XCAN_Type * p_xcan_reg);
static inline void r_canxl_mh_unlock(R_XCAN_Type * p_xcan_reg);

static inline void r_canxl_start_prt(R_XCAN_Type * p_xcan_reg);
static inline void r_canxl_stop_prt(R_XCAN_Type * p_xcan_reg);

static inline void r_canxl_start_rxfq(canxl_instance_ctrl_t const * p_ctrl);

static uint16_t r_canxl_calc_desc_crc(uint32_t const * p_descriptor);

static void r_canxl_config_prt(canxl_instance_ctrl_t const * p_ctrl);
static void r_canxl_config_int(canxl_instance_ctrl_t * p_ctrl);
static void r_canxl_config_rx_filter(canxl_instance_ctrl_t * p_ctrl);

#if CANXL_CFG_USE_TX_FILTER
static void r_canxl_config_tx_filter(canxl_instance_ctrl_t * p_ctrl);
static void r_canxl_evt_tx_filter(canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg);

#endif
static void r_canxl_config_tx_fifo_queue(canxl_instance_ctrl_t * p_ctrl);
static void r_canxl_config_tx_priority_queue(canxl_instance_ctrl_t * p_ctrl);
static void r_canxl_config_rx_fifo_queue(canxl_instance_ctrl_t * p_ctrl);

static void r_canxl_tx_fq_write2desc(can_frame_t const * const p_frame, canxl_tx_fq_desc_t * p_desc);
static void r_canxl_tx_pq_write2desc(can_frame_t const * const p_frame, canxl_tx_pq_desc_t * p_desc);

static fsp_err_t r_canxl_tx_fq_writeframe(canxl_instance_ctrl_t * p_ctrl,
                                          can_buffer_t            buffer,
                                          can_frame_t * const     p_frame);
static fsp_err_t r_canxl_tx_pq_writeframe(canxl_instance_ctrl_t const * p_ctrl,
                                          can_buffer_t                  buffer,
                                          can_frame_t * const           p_frame);
static fsp_err_t r_canxl_rx_fq_readframe(canxl_instance_ctrl_t * p_ctrl,
                                         can_buffer_t            buffer,
                                         can_frame_t * const     p_frame);

static void r_canxl_evt_txfq(canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg);
static void r_canxl_evt_txpq(canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg);
static void r_canxl_evt_rxfq(canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg);

static void r_canxl_memset_word(void * p_dest_addr, uint32_t value, uint32_t bytes);
static void r_canxl_memcpy_word(void * p_dest_addr, const void * p_src_addr, uint32_t bytes);
static void r_canxl_call_callback(canxl_instance_ctrl_t const * p_ctrl, can_callback_args_t * p_args);

#if CANXL_CFG_PARAM_CHECKING_ENABLE
static bool r_canxl_nominal_timing_parameter_check(can_bit_timing_cfg_t const * const p_bit_timing);
static bool r_canxl_data_timing_parameter_check(canxl_data_timing_cfg_t const * const p_bit_timing);
static bool r_canxl_pwm_encoding_parameter_check(canxl_pwm_encoding_cfg_t const * const p_pwm_encoding);

static fsp_err_t r_canxl_check_bit_rate(can_cfg_t const * p_cfg);
static fsp_err_t r_canxl_check_rx_filter_cfg(canxl_extended_cfg_t const * p_extend);
static fsp_err_t r_canxl_check_tx_fifo_queue_cfg(canxl_extended_cfg_t const * p_extend);
static fsp_err_t r_canxl_check_tx_priority_queue_cfg(canxl_extended_cfg_t const * p_extend);
static fsp_err_t r_canxl_check_rx_fifo_queue_cfg(canxl_extended_cfg_t const * p_extend);

static fsp_err_t r_canxl_check_rx_buffer(const canxl_extended_cfg_t * p_extend, can_buffer_t buffer);
static fsp_err_t r_canxl_check_tx_buffer(const canxl_extended_cfg_t * p_extend, can_buffer_t buffer);
static fsp_err_t r_canxl_check_tx_frame(const canxl_extended_cfg_t * p_extend, can_frame_t const * p_frame);

#endif

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void canxl_safety_isr(void);                                             /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void canxl_error_isr(void);                                              /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void canxl_functional_isr(void);                                         /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
static const uint8_t g_dlc_to_bytes[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64}; /* PRQA S 3218 # Advisory R-8.9 */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* Channel control struct array */
/* CAN function pointers   */
const can_api_t g_can_on_canxl =              /* PRQA S 1502 # Advisory R-2.8 */
{
    .open           = R_CANXL_Open,           /* PRQA S 3635 # Advisory R-17.12 */
    .close          = R_CANXL_Close,          /* PRQA S 3635 # Advisory R-17.12 */
    .write          = R_CANXL_Write,          /* PRQA S 3635 # Advisory R-17.12 */
    .read           = R_CANXL_Read,           /* PRQA S 3635 # Advisory R-17.12 */
    .modeTransition = R_CANXL_ModeTransition, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet        = R_CANXL_InfoGet,        /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet    = R_CANXL_CallbackSet,    /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CANXL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/***************************************************************************************************************//**
 * Open and configure the CANXL channel for operation.
 *
 * @retval FSP_SUCCESS                            Channel opened successfully.
 * @retval FSP_ERR_ALREADY_OPEN                   Driver already open.
 * @retval FSP_ERR_ASSERTION                      A required pointer was NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT               configuration invalid.
 * @retval FSP_ERR_INVALID_ADDRESS                Descriptor and data container address must be 4 byte alignment.
 * @retval FSP_ERR_CAN_INIT_FAILED                Default FIFO enabled if no filter element is used.
 *****************************************************************************************************************/
fsp_err_t R_CANXL_Open (can_ctrl_t * const p_api_ctrl, can_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    canxl_instance_ctrl_t      * p_ctrl;
    canxl_extended_cfg_t const * p_extend;

#if CANXL_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = FSP_SUCCESS;

    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ASSERT(NULL != p_cfg->p_callback);

    p_ctrl   = (canxl_instance_ctrl_t *) p_api_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */
    p_extend = (canxl_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Check that the module is not open */
    FSP_ERROR_RETURN((p_ctrl->open != CANXL_OPEN), FSP_ERR_ALREADY_OPEN);

    /* Check NULL pointer */
    FSP_ASSERT(NULL != p_extend->p_tx_cfg);
    FSP_ASSERT(NULL != p_extend->p_rx_cfg);

    /* Check bitrate config */
    err = r_canxl_check_bit_rate(p_cfg);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Check receive filter config */
    err = r_canxl_check_rx_filter_cfg(p_extend);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Check TX FIFO Queue Config */
    err = r_canxl_check_tx_fifo_queue_cfg(p_extend);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Check TX Priority Queue Config */
    err = r_canxl_check_tx_priority_queue_cfg(p_extend);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Check Receive FIFO Queue config */
    err = r_canxl_check_rx_fifo_queue_cfg(p_extend);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
#else
    p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl;

    /* Get extended config */
    p_extend = (canxl_extended_cfg_t const *) p_cfg->p_extend;
#endif

    R_CANXL_Type * p_canxl_reg = (0U == p_cfg->channel) ? R_CANXL0 : R_CANXL1; /* PRQA S 0306 # Advisory R-11.4 */
    R_XCAN_Type  * p_xcan_reg  = (0U == p_cfg->channel) ? R_XCAN0 : R_XCAN1;   /* PRQA S 0306 # Advisory R-11.4 */

    /* Initialize the control block */
    p_ctrl->p_cfg = p_cfg;

    /* Initialize control block */
    p_ctrl->p_xcan_reg  = p_xcan_reg;
    p_ctrl->p_canxl_reg = p_canxl_reg;

    /* Set callback and context pointers, if configured */
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Wait for Local RAM initialization */
    FSP_HARDWARE_REGISTER_WAIT(p_canxl_reg->CXLGSTS, 0U);                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable clock */
    p_canxl_reg->CXLCCLKC = CANXL_PRV_CLOCK_ENABLE_VALUE;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check XCAN clock is valid */
    FSP_ERROR_RETURN((1U == p_xcan_reg->MH_STS_b.CLOCK_ACTIVE), FSP_ERR_CAN_INIT_FAILED);          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN((1U == p_xcan_reg->STAT_b.CLKA), FSP_ERR_CAN_INIT_FAILED);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear LRAM */
    uint32_t * p_lram = (uint32_t *) ((uint32_t) p_xcan_reg + CANXL_PRV_LRAM_OFFSET);              /* PRQA S 0306, 0329 # Advisory R-11.4 */
    r_canxl_memset_word(p_lram, 0, CANXL_PRV_LRAM_SIZE);

    /* Set timestamp timer */
    p_canxl_reg->CXLGGPT = (uint32_t) p_extend->timestamp_timer;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Perform software reset */
    p_xcan_reg->CTRL = (uint32_t) R_XCAN0_CTRL_SRES_Msk;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Config Message handler */
    p_xcan_reg->MH_CFG = R_XCAN0_MH_CFG_RX_CONT_DC_Msk |                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                         ((uint32_t) p_extend->no_retrans << R_XCAN0_MH_CFG_MAX_RETRANS_Pos);

    /* Disable safety feature, safety config is not supported */
    p_xcan_reg->MH_SFTY_CFG  = 0;                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->MH_SFTY_CTRL = 0;                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Config AXI bus */
    p_xcan_reg->AXI_PARAMS = (CANXL_PRV_AXI_1_MAX_PENDING << R_XCAN0_AXI_PARAMS_AR_MAX_PEND_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                             (CANXL_PRV_AXI_1_MAX_PENDING << R_XCAN0_AXI_PARAMS_AW_MAX_PEND_Pos);

    /* Clear Tx Rx Status */
    p_xcan_reg->RX_STATISTICS = 0;                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->TX_STATISTICS = 0;                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Config Rx Filter */
    r_canxl_config_rx_filter(p_ctrl);

#if CANXL_CFG_USE_TX_FILTER

    /* Config Tx Filter */
    r_canxl_config_tx_filter(p_ctrl);
#endif

    /* Set Tx FIFO Queue and Priority Queue Descriptor Address in LRAM */
    p_xcan_reg->TX_DESC_MEM_ADD = (CANXL_PRV_LRAM_TX_FQ_DESCRIPTOR_BASE << R_XCAN0_TX_DESC_MEM_ADD_FQ_BASE_ADDR_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                  (CANXL_PRV_LRAM_TX_PQ_DESCRIPTOR_BASE << R_XCAN0_TX_DESC_MEM_ADD_PQ_BASE_ADDR_Pos);

    /* Config Tx FIFO Queue */
    r_canxl_config_tx_fifo_queue(p_ctrl);

    /* Config Tx Priority Queue */
    r_canxl_config_tx_priority_queue(p_ctrl);

    /* Config Rx FIFO Queue */
    r_canxl_config_rx_fifo_queue(p_ctrl);

    /* Config Protocol Controller */
    r_canxl_config_prt(p_ctrl);

    /* Config interrupt */
    r_canxl_config_int(p_ctrl);

    /* Start Message Handler */
    p_xcan_reg->MH_CTRL = 1;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Start RX FIFO Queue */
    r_canxl_start_rxfq(p_ctrl);

    /* Start Protocol Controller */
    r_canxl_start_prt(p_xcan_reg);

    /* Check CAN Bus_Off Recovery Sequence is done yet if Controller was in Bus-Off state before */
    if (0UL != (p_xcan_reg->STAT & R_XCAN0_STAT_BO_Msk))                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        FSP_HARDWARE_REGISTER_WAIT(p_xcan_reg->STAT & R_XCAN0_STAT_BO_Msk, 0U);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (0UL != (p_xcan_reg->STAT & R_XCAN0_STAT_INT_Msk))                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        FSP_HARDWARE_REGISTER_WAIT(p_xcan_reg->STAT & R_XCAN0_STAT_INT_Msk, 0U);    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Confirm that the PRT-to-MH ENABLE signal is active */
    FSP_HARDWARE_REGISTER_WAIT(p_xcan_reg->MH_STS_b.ENABLE, 1U);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check TX Priority Queue slots are not busy before start */
    FSP_ERROR_RETURN(0U == p_xcan_reg->TX_PQ_STS0_b.BUSY, FSP_ERR_CAN_INIT_FAILED); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set current operation modes */
    p_ctrl->operation_mode = CAN_OPERATION_MODE_NORMAL;
    p_ctrl->test_mode      = CAN_TEST_MODE_DISABLED;

    /* Set driver to open */
    p_ctrl->open = CANXL_OPEN;

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Close the CANXL channel.
 *
 * @retval FSP_SUCCESS               Channel closed successfully.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_CANXL_Close (can_ctrl_t * const p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    canxl_instance_ctrl_t * p_ctrl;

#if CANXL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);

    p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((CANXL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
#else
    p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl;
#endif
    R_XCAN_Type * p_xcan_reg = p_ctrl->p_xcan_reg;

    /* Stop the protocol controller */
    r_canxl_stop_prt(p_xcan_reg);

    /* Perform software reset */
    p_xcan_reg->CTRL = (uint32_t) R_XCAN0_CTRL_SRES_Msk;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Abort all RX FIFO queue */
    r_canxl_mh_unlock(p_xcan_reg);
    p_xcan_reg->RX_FQ_CTRL1 = CANXL_PRV_RXFQ_ABORT_ALL;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_HARDWARE_REGISTER_WAIT(p_xcan_reg->RX_FQ_STS0, 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_canxl_mh_unlock(p_xcan_reg);
    p_xcan_reg->RX_FQ_CTRL1 = 0;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable all RX FIFO Queue and clear all config*/
    p_xcan_reg->RX_FQ_CTRL2 = 0;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    for (uint32_t rx_fq = 0; rx_fq < CANXL_RX_FIFO_QUEUE_NUM; rx_fq++)
    {
        p_xcan_reg->RX_FQ[rx_fq].DC_START_ADD = 0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_xcan_reg->RX_FQ[rx_fq].SIZE         = 0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_xcan_reg->RX_FQ[rx_fq].START_ADD    = 0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Abort all TX FIFO Queue */
    r_canxl_mh_unlock(p_xcan_reg);
    p_xcan_reg->TX_FQ_CTRL1 = CANXL_PRV_TXFQ_ABORT_ALL;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_HARDWARE_REGISTER_WAIT(p_xcan_reg->TX_FQ_STS0, 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_canxl_mh_unlock(p_xcan_reg);
    p_xcan_reg->TX_FQ_CTRL1 = 0;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable all TX FIFO Queue and clear all config */
    p_xcan_reg->TX_FQ_CTRL2 = 0;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    for (uint32_t tx_fq = 0; tx_fq < CANXL_RX_FIFO_QUEUE_NUM; tx_fq++)
    {
        p_xcan_reg->TX_FQ[tx_fq].START_ADD = 0;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_xcan_reg->TX_FQ[tx_fq].SIZE      = 0;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Abort all TX Priority Queue */
    r_canxl_mh_unlock(p_xcan_reg);
    p_xcan_reg->TX_PQ_CTRL1 = CANXL_PRV_TXPQ_ABORT_ALL;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_canxl_mh_unlock(p_xcan_reg);
    p_xcan_reg->TX_PQ_CTRL1 = 0;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable TX Priority Queue and clear all config */
    p_xcan_reg->TX_PQ_CTRL2     = 0;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->TX_PQ_START_ADD = 0;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop Message handler */
    p_xcan_reg->MH_CTRL = 0;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear all interrupt flag */
    p_xcan_reg->FUNC_CLR   = UINT32_MAX;                           /* PRQA S 0662,1281 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-7.2_UC1 */
    p_xcan_reg->ERR_CLR    = UINT32_MAX;                           /* PRQA S 0662,1281 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-7.2_UC1 */
    p_xcan_reg->SAFETY_CLR = UINT32_MAX;                           /* PRQA S 0662,1281 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-7.2_UC1 */

    /* Disable all interrupt */
    p_xcan_reg->FUNC_ENA   = 0;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->ERR_ENA    = 0;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->SAFETY_ENA = 0;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop the clock */
    p_ctrl->p_canxl_reg->CXLCCLKC = CANXL_PRV_CLOCK_DISABLE_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set driver to closed */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Write data to the CANXL channel.
 *
 * @retval FSP_SUCCESS                      Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY   Transmit in progress, cannot write data at this time.
 * @retval FSP_ERR_INVALID_ARGUMENT         Data length or buffer number invalid.
 * @retval FSP_ERR_INVALID_MODE             Protocol Controller doesn't support transfer frame format.
 * @retval FSP_ERR_CAN_TRANSMIT_FIFO_FULL   The selected transmit fifo buffer is full
 * @retval FSP_ERR_ASSERTION                Null pointer presented
 * @retval FSP_ERR_UNSUPPORTED              Selected buffer not supported
 *****************************************************************************************************************/
fsp_err_t R_CANXL_Write (can_ctrl_t * const p_api_ctrl, can_buffer_t buffer, can_frame_t * const p_frame) /* PRQA S 1505 # Advisory R-8.7 */
{
    canxl_instance_ctrl_t * p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err    = FSP_SUCCESS;

#if CANXL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_frame);
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend)

    FSP_ERROR_RETURN((CANXL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);

    /* Check Tx Buffer is valid */
    err = r_canxl_check_tx_buffer((canxl_extended_cfg_t const *) p_ctrl->p_cfg->p_extend, buffer);              /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    err = r_canxl_check_tx_frame((canxl_extended_cfg_t const *) p_ctrl->p_cfg->p_extend, p_frame);              /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
#endif

    if (CAN_BUFFER_TYPE_TX_FIFO == (can_buffer_type_t) ((uint32_t) buffer & CANXL_PRV_BUFFER_TYPE_MASK))        /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */
    {
        err = r_canxl_tx_fq_writeframe(p_ctrl, buffer, p_frame);
    }
    else if (CAN_BUFFER_TYPE_TX_SINGLE == (can_buffer_type_t) ((uint32_t) buffer & CANXL_PRV_BUFFER_TYPE_MASK)) /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */
    {
        err = r_canxl_tx_pq_writeframe(p_ctrl, buffer, p_frame);
    }
    else
    {
        /* Do nothing */
    }

    return err;
}

/***************************************************************************************************************//**
 * Read data from a CANXL Message Buffer or FIFO.
 *
 * @retval FSP_SUCCESS                          Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN                     Control block not open.
 * @retval FSP_ERR_INVALID_ARGUMENT             Buffer number invalid.
 * @retval FSP_ERR_ASSERTION                    p_api_ctrl or p_frame is NULL.
 * @retval FSP_ERR_CAN_DATA_UNAVAILABLE         Buffer or FIFO is empty.
 * @retval FSP_ERR_UNSUPPORTED                  Selected buffer not supported
 *****************************************************************************************************************/
fsp_err_t R_CANXL_Read (can_ctrl_t * const p_api_ctrl, can_buffer_t buffer, can_frame_t * const p_frame) /* PRQA S 1505 # Advisory R-8.7 */
{
    canxl_instance_ctrl_t * p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl;                               /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err    = FSP_SUCCESS;
#if CANXL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_frame);
    FSP_ERROR_RETURN((CANXL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);

    err = r_canxl_check_rx_buffer((canxl_extended_cfg_t const *) p_ctrl->p_cfg->p_extend, buffer); /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
#endif

    err = r_canxl_rx_fq_readframe(p_ctrl, buffer, p_frame);

    return err;
}

/***************************************************************************************************************//**
 * Switch to a different channel, global or test mode.
 *
 * @retval FSP_SUCCESS                      Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented
 * @retval FSP_ERR_UNSUPPORTED              The requested mode is not supported.
 *****************************************************************************************************************/
fsp_err_t R_CANXL_ModeTransition (can_ctrl_t * const   p_api_ctrl,         /* PRQA S 1505 # Advisory R-8.7 */
                                  can_operation_mode_t operation_mode,
                                  can_test_mode_t      test_mode)
{
    canxl_instance_ctrl_t * p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if CANXL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN((CANXL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((CAN_OPERATION_MODE_NORMAL == operation_mode), FSP_ERR_UNSUPPORTED)
    FSP_ERROR_RETURN(((CAN_TEST_MODE_DISABLED == test_mode) || (CAN_TEST_MODE_LOOPBACK_INTERNAL == test_mode)),
                     FSP_ERR_UNSUPPORTED)
#else
    FSP_PARAMETER_NOT_USED(operation_mode);
#endif
    R_XCAN_Type * p_xcan_reg = p_ctrl->p_xcan_reg;

    /* Check if new mode is different from current mode */
    if (p_ctrl->test_mode != test_mode)
    {
        /* Stop protocol controller. This will also stop RX FIFO Queue */
        r_canxl_stop_prt(p_xcan_reg);

        if (CAN_TEST_MODE_LOOPBACK_INTERNAL == test_mode)
        {
            /* Enable loopback internal test mode */
            r_canxl_prt_test_unlock(p_xcan_reg);
            p_xcan_reg->CTRL = (uint32_t) R_XCAN0_CTRL_TEST_Msk;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_xcan_reg->TEST = R_XCAN0_TEST_LBCK_Msk | (0x3U << R_XCAN0_TEST_TXC_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            p_ctrl->test_mode = CAN_TEST_MODE_LOOPBACK_INTERNAL;
        }
        else if (CAN_TEST_MODE_DISABLED == test_mode)
        {
            /* Disable Test mode */
            p_xcan_reg->TEST = 0;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Perform software reset to clear all test flags */
            p_xcan_reg->CTRL = (uint32_t) R_XCAN0_CTRL_SRES_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            p_ctrl->test_mode = CAN_TEST_MODE_DISABLED;
        }
        else
        {
            /* Do nothing */
        }

        /* Disable protocol controller will trigger bus off error. Clear Bus off error */
        p_xcan_reg->ERR_CLR    = (uint32_t) R_XCAN0_ERR_CLR_PRT_BUS_OFF_Msk;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_xcan_reg->SAFETY_CLR = (uint32_t) R_XCAN0_SAFETY_CLR_PRT_BUS_OFF_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Restart RX FIFO Queue */
        r_canxl_start_rxfq(p_ctrl);

        /* Restart protocol controller */
        r_canxl_start_prt(p_xcan_reg);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Get CANXL state and status information for the channel.
 *
 * @retval  FSP_SUCCESS                     Operation succeeded.
 * @retval  FSP_ERR_NOT_OPEN                Control block not open.
 * @retval  FSP_ERR_ASSERTION               Null pointer presented
 *****************************************************************************************************************/
fsp_err_t R_CANXL_InfoGet (can_ctrl_t * const p_api_ctrl, can_info_t * const p_info) /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
{
    canxl_instance_ctrl_t * const p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl;     /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */

#if CANXL_CFG_PARAM_CHECKING_ENABLE

    /* Check pointers for NULL values */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_info);

    /* If channel is not open, return an error */
    FSP_ERROR_RETURN((CANXL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    R_XCAN_Type * p_xcan_reg = p_ctrl->p_xcan_reg;                       /* PRQA S 3678 # Advisory R-8.13 */

    p_info->status = (uint32_t) (p_xcan_reg->STAT & CANXL_PRV_STAT_MSK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0x00U == p_xcan_reg->STAT_b.ACT)                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_info->status |= (uint32_t) CANXL_STATUS_INACTIVE;
    }
    else if (0x01U == p_xcan_reg->STAT_b.ACT)                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_info->status |= (uint32_t) CANXL_STATUS_IDLE;
    }
    else if (0x02U == p_xcan_reg->STAT_b.ACT)                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_info->status |= (uint32_t) CANXL_STATUS_RECEIVING;
    }
    else
    {
        p_info->status |= (uint32_t) CANXL_STATUS_TRANSMITTING;
    }

    p_info->error_count_transmit = p_xcan_reg->STAT_b.TEC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->error_count_receive  = p_xcan_reg->STAT_b.REC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get error */
    p_info->error_code = p_ctrl->p_xcan_reg->ERR_RAW;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear all error code */
    p_ctrl->p_xcan_reg->ERR_CLR = UINT32_MAX;              /* PRQA S 0662,1281 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-7.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref can_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_CANXL_CallbackSet (can_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                               void (                    * p_callback)(can_callback_args_t * p_args),
                               void * const                p_context,
                               can_callback_args_t * const p_callback_memory)
{
    canxl_instance_ctrl_t * p_ctrl = (canxl_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CANXL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN((CANXL_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup CAN)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Unlock sequence of function PRT LOCK
 * @param[in]  p_xcan_reg      XCAN registers address
 **********************************************************************************************************************/
static inline void r_canxl_prt_unlock (R_XCAN_Type * p_xcan_reg)
{
    p_xcan_reg->LOCK = CANXL_PRV_ULK_KEY_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->LOCK = CANXL_PRV_ULK_KEY_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Unlock sequence of test mode PRT LOCK register
 * @param[in]  p_xcan_reg      XCAN registers address
 **********************************************************************************************************************/
static inline void r_canxl_prt_test_unlock (R_XCAN_Type * p_xcan_reg)
{
    p_xcan_reg->LOCK = (CANXL_PRV_TMK_KEY_0 << R_XCAN0_LOCK_TMK_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->LOCK = (CANXL_PRV_TMK_KEY_1 << R_XCAN0_LOCK_TMK_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Unlock sequence of functional MH_LOCK
 * @param[in]  p_xcan_reg      XCAN registers address
 **********************************************************************************************************************/
static inline void r_canxl_mh_unlock (R_XCAN_Type * p_xcan_reg)
{
    p_xcan_reg->MH_LOCK = CANXL_PRV_ULK_KEY_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->MH_LOCK = CANXL_PRV_ULK_KEY_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Start sequence of Receive FIFO Queue
 * @param[in]  p_ctrl      CANXL control block
 **********************************************************************************************************************/
static inline void r_canxl_start_rxfq (canxl_instance_ctrl_t const * p_ctrl)
{
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;

    uint32_t queue_to_start = 0;

    /* Start RX FIFO Queue */
    for (uint32_t rx_fq = 0; rx_fq < CANXL_RX_FIFO_QUEUE_NUM; rx_fq++)
    {
        if (0U != p_extend->p_rx_cfg->rx_fq_cfg[rx_fq].enable)
        {
            queue_to_start |= ((uint32_t) 1U << rx_fq);
        }
    }

    if (queue_to_start != 0U)
    {
        p_xcan_reg->RX_FQ_CTRL0 = queue_to_start; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Start sequence of protocol controller
 * @param[in]  p_xcan_reg      XCAN registers address
 **********************************************************************************************************************/
static inline void r_canxl_start_prt (R_XCAN_Type * p_xcan_reg)
{
    p_xcan_reg->CTRL = (uint32_t) R_XCAN0_CTRL_STRT_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Stop sequence of protocol controller
 * @param[in]  p_xcan_reg      XCAN registers address
 **********************************************************************************************************************/
static inline void r_canxl_stop_prt (R_XCAN_Type * p_xcan_reg)
{
    /* Stop protocol controller */
    r_canxl_prt_unlock(p_xcan_reg);
    p_xcan_reg->CTRL = (uint32_t) R_XCAN0_CTRL_STOP_Msk;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_HARDWARE_REGISTER_WAIT(p_xcan_reg->STAT_b.ACT, 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Convert data bytes to dma word size
 * @param[in]  bytes      number of bytes
 **********************************************************************************************************************/
static inline uint32_t r_canxl_bytes_to_dma_size (uint32_t bytes)
{
    if (0U == bytes)
    {
        return 0U;
    }

    return (bytes >> 2U) + ((0U != (bytes % 4U)) ? 1U : 0U);
}

/*******************************************************************************************************************//**
 * Search smallest position of bit 1
 * @param[in]  value      value to search
 **********************************************************************************************************************/
static inline uint32_t r_canxl_get_bit_pos (uint32_t value)
{
    return SCH1R(value) - 1U;          /* PRQA S 1820,3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */
}

/*******************************************************************************************************************//**
 * Convert 29 bit ID to header ID format ID[28:0] => BaseID [28:18] and ExtID[17:0]
 * @param[in]  frame_id       Frame ID
 **********************************************************************************************************************/
static inline uint32_t r_canxl_id_to_header_convert (uint32_t frame_id)
{
    uint32_t const masked_id = frame_id & CANXL_PRV_29BIT_MASK;

    return (masked_id >> 11) | ((masked_id & CANXL_PRV_11BIT_MASK) << 18);
}

/*******************************************************************************************************************//**
 * Convert header ID format to 29 bit ID BaseID [28:18] and ExtID[17:0] => ID[28:18]
 * @param[in]  header0       Header0 value
 **********************************************************************************************************************/
static inline uint32_t r_canxl_header_to_id_convert (uint32_t const header0)
{
    uint32_t const frame_id       = header0 & CANXL_PRV_29BIT_MASK;
    uint32_t const header0_masked = header0 & (~CANXL_PRV_29BIT_MASK);

    return header0_masked | (frame_id >> 18) | ((frame_id & CANXL_PRV_18BIT_MASK) << 11);
}

/*******************************************************************************************************************//**
 * Get Frame format from Tx/Rx Header 0
 * @param[in]  header0       Header0 value
 **********************************************************************************************************************/
static inline uint8_t r_canxl_header_get_format (uint32_t header0)
{
    return (uint8_t) ((header0 & CANXL_PRV_RX_FQ_HEADER_R0_FORMAT_MSK) >> CANXL_PRV_RX_FQ_HEADER_R0_FORMAT_POS);
}

/*******************************************************************************************************************//**
 * Calculate next rolling counter value for descriptor
 *
 * @param[in]  current_rc       Current rolling counter
 * @param[in]  fifo_depth       The configured fifo_depth of Tx or Rx FIFO Queue
 **********************************************************************************************************************/
static inline uint32_t r_canxl_calc_next_rc (uint8_t current_rc, uint16_t fifo_depth)
{
    return (uint32_t) (CANXL_PRV_REMAIN32((uint32_t) current_rc + fifo_depth)); /* PRQA S 3469 # Advisory D-4.9 */
}

/*******************************************************************************************************************//**
 * Converts bytes into a DLC value FD Format
 * @param[in]  bytes       Number of payload bytes
 **********************************************************************************************************************/
static inline uint8_t r_canxl_bytes_to_dlc_fd (uint16_t bytes)
{
    if (bytes <= 8U)
    {
        return (uint8_t) bytes;
    }

    if (bytes > CANXL_PRV_FD_FRAME_MAX_SIZE)
    {
        return 0xFU;
    }

    if (bytes <= 24U)
    {
        return (uint8_t) (8U + ((bytes - 8U) / 4U));
    }

    return (uint8_t) (0xDU + ((bytes / 16U) - 2U));
}

/*******************************************************************************************************************//**
 * Converts FD DLC value to number of bytes
 * @param[in]  dlc       FD DLC code
 **********************************************************************************************************************/
static inline uint16_t r_canxl_dlc_fd_to_bytes (uint16_t dlc)
{
    return g_dlc_to_bytes[dlc];
}

#if CANXL_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************//**
 * Check bit rate config
 * @param[in]     p_cfg      can configuration
 *
 * @retval FSP_SUCCESS                          Validation successful.
 * @retval FSP_ERR_CAN_INIT_FAILED              The configuration is invalid.
 * @retval FSP_ERR_ASSERTION                    Null pointer presented.
 **********************************************************************************************************************/

static fsp_err_t r_canxl_check_bit_rate (can_cfg_t const * p_cfg)
{
    canxl_extended_cfg_t const * p_extend = (canxl_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Nominal bit rate must always present and valid */
    FSP_ASSERT(p_cfg->p_bit_timing);
    FSP_ERROR_RETURN((r_canxl_nominal_timing_parameter_check(p_cfg->p_bit_timing)), FSP_ERR_CAN_INIT_FAILED);

    if ((CANXL_PRT_MODE_CC_FD == p_extend->prt_cfg.mode) || (CANXL_PRT_MODE_CC_FD_XL == p_extend->prt_cfg.mode))
    {
        /* Check FD bit rate */
        FSP_ASSERT(p_extend->p_fd_timing);
        FSP_ERROR_RETURN((r_canxl_data_timing_parameter_check(p_extend->p_fd_timing)), FSP_ERR_CAN_INIT_FAILED);
    }

    if ((CANXL_PRT_MODE_CC_FD_XL == p_extend->prt_cfg.mode) ||
        (CANXL_PRT_MODE_XL_ONLY == p_extend->prt_cfg.mode) ||
        (CANXL_PRT_MODE_XL_ONLY_PWME == p_extend->prt_cfg.mode))
    {
        /* Check XL bit rate */
        FSP_ASSERT(p_extend->p_xl_timing);
        FSP_ERROR_RETURN((r_canxl_data_timing_parameter_check(p_extend->p_xl_timing)), FSP_ERR_CAN_INIT_FAILED);
    }

    if (CANXL_PRT_MODE_XL_ONLY_PWME == p_extend->prt_cfg.mode)
    {
        /* Check PWM encoding config */
        FSP_ASSERT(p_extend->p_pwm_encoding);
        FSP_ERROR_RETURN((r_canxl_pwm_encoding_parameter_check(p_extend->p_pwm_encoding)), FSP_ERR_CAN_INIT_FAILED);
    }

    return FSP_SUCCESS;
}

/***********************************************************************************************************************
 * Check nominal bit timing status
 * @param[in]     p_bit_timing     CAN nominal bit timing
 **********************************************************************************************************************/

static bool r_canxl_nominal_timing_parameter_check (can_bit_timing_cfg_t const * const p_bit_timing)
{
    /* Check that prescaler is in range */
    FSP_ERROR_RETURN(((p_bit_timing->baud_rate_prescaler <= CANXL_BAUD_RATE_PRESCALER_MAX) &&
                      (p_bit_timing->baud_rate_prescaler >= CANXL_BAUD_RATE_PRESCALER_MIN)),
                     false);

    /* Check that NTSEG1 is in range */
    FSP_ERROR_RETURN(((p_bit_timing->time_segment_1 <= CANXL_BAUD_RATE_NTSEG1_MAX) &&
                      (p_bit_timing->time_segment_1 >= CANXL_BAUD_RATE_NTSEG1_MIN)),
                     false);

    /* Check that NTSEG2 is in range */
    FSP_ERROR_RETURN(((p_bit_timing->time_segment_2 <= CANXL_BAUD_RATE_NTSEG2_MAX) &&
                      (p_bit_timing->time_segment_2 >= CANXL_BAUD_RATE_NTSEG2_MIN)),
                     false);

    /* Check that NSJW is in range */
    FSP_ERROR_RETURN(((p_bit_timing->synchronization_jump_width <= CANXL_BAUD_RATE_NSJW_MAX) &&
                      (p_bit_timing->synchronization_jump_width >= CANXL_BAUD_RATE_NSJW_MIN)),
                     false);

    return true;
}

/***********************************************************************************************************************
 * Check data bit timing status
 * @param[in]     p_bit_timing     CANXL data bit timing
 **********************************************************************************************************************/

static bool r_canxl_data_timing_parameter_check (canxl_data_timing_cfg_t const * const p_bit_timing)
{
    /* Check that delay compensation offset is in range */
    FSP_ERROR_RETURN((p_bit_timing->delay_compensation_offset <= CANXL_BAUD_RATE_TDCO_MAX), false);

    /* Check that DTSEG1 is in range */
    FSP_ERROR_RETURN(((p_bit_timing->time_segment_1 <= CANXL_BAUD_RATE_DTSEG1_MAX) &&
                      (p_bit_timing->time_segment_1 >= CANXL_BAUD_RATE_DTSEG1_MIN)),
                     false);

    /* Check that DTSEG2 is in range */
    FSP_ERROR_RETURN(((p_bit_timing->time_segment_2 <= CANXL_BAUD_RATE_DTSEG2_MAX) &&
                      (p_bit_timing->time_segment_2 >= CANXL_BAUD_RATE_DTSEG2_MIN)),
                     false);

    /* Check that DSJW is in range */
    FSP_ERROR_RETURN(((p_bit_timing->synchronization_jump_width <= CANXL_BAUD_RATE_DSJW_MAX) &&
                      (p_bit_timing->synchronization_jump_width >= CANXL_BAUD_RATE_DSJW_MIN)),
                     false);

    return true;
}

/***********************************************************************************************************************
 * Check pwm encoding config
 * @param[in]     p_pwm_encoding     CANXL PWM encoding config
 **********************************************************************************************************************/

static bool r_canxl_pwm_encoding_parameter_check (canxl_pwm_encoding_cfg_t const * const p_pwm_encoding)
{
    /* Check that PWM Long phase is in range */
    FSP_ERROR_RETURN(((p_pwm_encoding->pwm_long <= CANXL_BAUD_RATE_PWML_MAX) &&
                      (p_pwm_encoding->pwm_long >= CANXL_BAUD_RATE_PWML_MIN)),
                     false);

    /* Check that PWM Short phase is in range */
    FSP_ERROR_RETURN(((p_pwm_encoding->pwm_short <= CANXL_BAUD_RATE_PWMS_MAX) &&
                      (p_pwm_encoding->pwm_short >= CANXL_BAUD_RATE_PWMS_MIN)),
                     false);

    /* Check that PWM offset is in range */
    FSP_ERROR_RETURN((p_pwm_encoding->pwm_offset <= CANXL_BAUD_RATE_PWMO_MAX), false);

    /* PWM long phase shall always be larger than short phase*/
    FSP_ERROR_RETURN((p_pwm_encoding->pwm_short < p_pwm_encoding->pwm_long), false);

    /* PWMO shall always be smaller than the PWM symbol length */
    FSP_ERROR_RETURN(((p_pwm_encoding->pwm_short + p_pwm_encoding->pwm_long) > p_pwm_encoding->pwm_offset), false);

    return true;
}

/*******************************************************************************************************************//**
 * Check Receive Filter config is valid
 * @param[in]     p_extend      canxl extended configuration
 *
 * @retval FSP_SUCCESS                          Validation successful.
 * @retval FSP_ERR_CAN_INIT_FAILED              The configuration is unvalid.
 * @retval FSP_ERR_ASSERTION                    Null pointer presented.
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_rx_filter_cfg (canxl_extended_cfg_t const * p_extend)
{
    canxl_rx_filter_cfg_t filter_cfg = p_extend->p_rx_cfg->rx_filter_cfg;

    /* Default Rx FIFO Queue must be enabled if number of filter element is 0
     * or accept non filter/ accept non matching feature is enabled */
    if ((0U != filter_cfg.accept_non_filtered) || (0U != filter_cfg.accept_non_matching) ||
        (0U == filter_cfg.num_filter))
    {
        FSP_ERROR_RETURN((0U != p_extend->p_rx_cfg->rx_fq_cfg[filter_cfg.default_fifo].enable),
                         FSP_ERR_CAN_INIT_FAILED);
    }

    /* Filter element array must be provided if number of filter element larger than 0 */
    if (filter_cfg.num_filter > 0U)
    {
        FSP_ASSERT(filter_cfg.p_rx_fe);
    }

    /* Filter ref mask pair array must be provided if number of filter element larger than 0 */
    if (filter_cfg.num_ref_msk > 0U)
    {
        FSP_ASSERT(filter_cfg.p_ref_mask);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check Transmit FIFO Queue config is valid
 * @param[in]     p_extend      canxl extended configuration
 *
 * @retval FSP_SUCCESS                          Validation successful.
 * @retval FSP_ERR_INVALID_ARGUMENT             The configuration is unvalid.
 * @retval FSP_ERR_INVALID_ADDRESS              The provided SRAM memory block is incorrect.
 * @retval FSP_ERR_ASSERTION                    NULL pointer is presented
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_tx_fifo_queue_cfg (canxl_extended_cfg_t const * p_extend)
{
    for (uint32_t tx_fq = 0; tx_fq < CANXL_TX_FIFO_QUEUE_NUM; tx_fq++)
    {
        const canxl_tx_fq_cfg_t * p_tx_fq_cfg = &(p_extend->p_tx_cfg->tx_fq_cfg[tx_fq]);

        /* If TX FIFO Queue is enabled, depth must be larger than 0 and descriptor address must be provided*/
        if ((0U != p_tx_fq_cfg->enable))
        {
            FSP_ERROR_RETURN((p_tx_fq_cfg->depth > 0U), FSP_ERR_INVALID_ARGUMENT);
            FSP_ASSERT(p_tx_fq_cfg->p_descs);
            FSP_ASSERT(p_tx_fq_cfg->p_label);
            FSP_ERROR_RETURN((0U == ((uint32_t) p_tx_fq_cfg->p_descs % 4U)), FSP_ERR_INVALID_ADDRESS); /* PRQA S 0329 # Advisory R-11.4 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check Transmit Priority Queue config is valid
 * @param[in]     p_extend      canxl extended configuration
 *
 * @retval FSP_SUCCESS                          Validation successful.
 * @retval FSP_ERR_INVALID_ADDRESS              The provided SRAM memory block is incorrect.
 * @retval FSP_ERR_ASSERTION                    NULL pointer is presented
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_tx_priority_queue_cfg (canxl_extended_cfg_t const * p_extend)
{
    const canxl_tx_pq_cfg_t * p_tx_pq_cfg = &(p_extend->p_tx_cfg->tx_pq_cfg);

    /* If TX Priority Queue is enabled, descriptor address must be provided*/
    if ((0U != p_tx_pq_cfg->enable))
    {
        FSP_ASSERT(p_tx_pq_cfg->p_pq_descs);
        FSP_ERROR_RETURN((0U == ((uint32_t) p_tx_pq_cfg->p_pq_descs % 4U)), FSP_ERR_INVALID_ADDRESS); /* PRQA S 0329 # Advisory R-11.4 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check Receive FIFO Queue config is valid
 * @param[in]     p_extend      canxl extended configuration
 *
 * @retval FSP_SUCCESS                         Validation successful.
 * @retval FSP_ERR_INVALID_ARGUMENT            The configuration is unvalid.
 * @retval FSP_ERR_INVALID_ADDRESS             The provided SRAM memory block is incorrect.
 * @retval FSP_ERR_ASSERTION                   NULL pointer is presented
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_rx_fifo_queue_cfg (canxl_extended_cfg_t const * p_extend)
{
    for (uint32_t rx_fq = 0; rx_fq < CANXL_TX_FIFO_QUEUE_NUM; rx_fq++)
    {
        const canxl_rx_fq_cfg_t * p_rx_fq_cfg = &(p_extend->p_rx_cfg->rx_fq_cfg[rx_fq]);

        /*
         * If RX FIFO Queue is enabled,
         * FIFO depth must be larger than 0
         * Descriptor address must be provided
         * Data container must be larger than 0 and a multiple of 32;
         * */
        if ((0U != p_rx_fq_cfg->enable))
        {
            FSP_ERROR_RETURN((p_rx_fq_cfg->depth > 0U), FSP_ERR_INVALID_ARGUMENT);
            FSP_ERROR_RETURN((p_rx_fq_cfg->container_size > 0U), FSP_ERR_INVALID_ARGUMENT);
            FSP_ERROR_RETURN((0U == (p_rx_fq_cfg->container_size % 32U)), FSP_ERR_INVALID_ARGUMENT);
            FSP_ASSERT(p_rx_fq_cfg->p_descs);
            FSP_ASSERT(p_rx_fq_cfg->p_data_container);

            /* p_desc and p_data_container address must be 4 byte alignment */
            FSP_ERROR_RETURN((0U == ((uint32_t) p_rx_fq_cfg->p_descs % 4U)), FSP_ERR_INVALID_ADDRESS);          /* PRQA S 0329 # Advisory R-11.4 */
            FSP_ERROR_RETURN((0U == ((uint32_t) p_rx_fq_cfg->p_data_container % 4U)), FSP_ERR_INVALID_ADDRESS); /* PRQA S 0329 # Advisory R-11.4 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check receive buffer is valid
 * @param[in]     p_extend      canxl extended configuration
 * @param[in]     buffer        buffer to check
 *
 * @retval FSP_SUCCESS                         The selected buffer is supported
 * @retval FSP_ERR_INVALID_ARGUMENT            The selected buffer is invalid to use.
 * @retval FSP_ERR_UNSUPPORTED                 Selected buffer is not supported.
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_rx_buffer (const canxl_extended_cfg_t * p_extend, can_buffer_t buffer)
{
    uint32_t          buffer_num  = ((uint32_t) buffer & CANXL_PRV_BUFFER_NUM_MASK);
    can_buffer_type_t buffer_type = (can_buffer_type_t) ((uint32_t) buffer & CANXL_PRV_BUFFER_TYPE_MASK); /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */

    FSP_ERROR_RETURN((CAN_BUFFER_TYPE_RX_FIFO == buffer_type), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((buffer_num < CANXL_RX_FIFO_QUEUE_NUM), FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN((0U != p_extend->p_rx_cfg->rx_fq_cfg[buffer_num].enable), FSP_ERR_INVALID_ARGUMENT);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check transmit buffer is valid
 * @param[in]     p_extend      canxl extended configuration
 * @param[in]     buffer        buffer to check
 *
 * @retval FSP_SUCCESS                         Validation success.
 * @retval FSP_ERR_INVALID_ARGUMENT            The selected buffer is invalid to use.
 * @retval FSP_ERR_UNSUPPORTED                 Selected buffer is not supported.
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_tx_buffer (const canxl_extended_cfg_t * p_extend, can_buffer_t buffer)
{
    uint32_t          buffer_num  = ((uint32_t) buffer & CANXL_PRV_BUFFER_NUM_MASK);
    can_buffer_type_t buffer_type = (can_buffer_type_t) ((uint32_t) buffer & CANXL_PRV_BUFFER_TYPE_MASK); /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */

    if (CAN_BUFFER_TYPE_TX_FIFO == buffer_type)
    {
        /* Check the TX FIFO is supported */
        FSP_ERROR_RETURN((buffer_num < CANXL_TX_FIFO_QUEUE_NUM), FSP_ERR_UNSUPPORTED);

        /* Check the TX FIFO is enabled to use */
        FSP_ERROR_RETURN((0U != p_extend->p_tx_cfg->tx_fq_cfg[buffer_num].enable), FSP_ERR_INVALID_ARGUMENT);
    }
    else if (CAN_BUFFER_TYPE_TX_SINGLE == buffer_type)
    {
        /* Check the TX Priority Queue is supported */
        FSP_ERROR_RETURN((buffer_num < CANXL_TX_PRIORITY_QUEUE_NUM), FSP_ERR_UNSUPPORTED);

        /* Check the TX Priority Queue is enabled to use */
        FSP_ERROR_RETURN((0U != (p_extend->p_tx_cfg->tx_pq_cfg.enable & ((uint32_t) 1U << buffer_num))),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    else
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Check transmit frame setting
 * @param[in]     p_extend      canxl extended configuration
 * @param[in]     p_frame       pointer to frame to transmit
 *
 * @retval FSP_ERR_INVALID_MODE                Protocol Controller doesn't support transfer frame format.
 * @retval FSP_ERR_INVALID_ARGUMENT            Frame argument config is invalid.
 * @retval FSP_SUCCESS                         Validation success.
 **********************************************************************************************************************/
static fsp_err_t r_canxl_check_tx_frame (const canxl_extended_cfg_t * p_extend, can_frame_t const * p_frame)
{
    /* Get protocol mode */
    canxl_prt_mode_t prt_mode = p_extend->prt_cfg.mode;

    if (CAN_FRAME_FORMAT_CC == p_frame->format)
    {
        /* Validate setting classical frame format */
        FSP_ERROR_RETURN(((CANXL_PRT_MODE_XL_ONLY != prt_mode) && (CANXL_PRT_MODE_XL_ONLY_PWME != prt_mode)),
                         FSP_ERR_INVALID_MODE);
        FSP_ERROR_RETURN((CAN_FRAME_OPTIONS_NONE == p_frame->options), FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_frame->data_length_code <= CANXL_PRV_CC_FRAME_MAX_SIZE), FSP_ERR_INVALID_ARGUMENT);
    }
    else if (CAN_FRAME_FORMAT_FD == p_frame->format)
    {
        /* Validate setting FD frame format */
        FSP_ERROR_RETURN(((CANXL_PRT_MODE_CC_FD == prt_mode) || (CANXL_PRT_MODE_CC_FD_XL == prt_mode)),
                         FSP_ERR_INVALID_MODE);
        FSP_ERROR_RETURN((p_frame->data_length_code <= CANXL_PRV_FD_FRAME_MAX_SIZE), FSP_ERR_INVALID_ARGUMENT);
    }
    else
    {
        /* Validate setting XL frame format */
        FSP_ERROR_RETURN(((CANXL_PRT_MODE_CC_FD != prt_mode) && (CANXL_PRT_MODE_CC_ONLY != prt_mode)),
                         FSP_ERR_INVALID_MODE);
        FSP_ERROR_RETURN(
            ((p_frame->data_length_code <= CANXL_PRV_XL_FRAME_MAX_SIZE) && (p_frame->data_length_code > 0U)),
            FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

#endif

/*******************************************************************************************************************//**
 * Config Protocol Controller PRT
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_prt (canxl_instance_ctrl_t const * p_ctrl)
{
    R_XCAN_Type                    * p_xcan_reg   = p_ctrl->p_xcan_reg;
    canxl_extended_cfg_t const     * p_extend     = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    can_bit_timing_cfg_t const     * p_bit_timing = p_ctrl->p_cfg->p_bit_timing;
    canxl_data_timing_cfg_t const  * p_data_timing;
    canxl_pwm_encoding_cfg_t const * p_pwm_encoding;

    p_xcan_reg->MODE = (uint32_t) p_extend->prt_cfg.mode | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((uint32_t) p_extend->prt_cfg.delay_compensation << R_XCAN0_MODE_TDCE_Pos) |
                       ((uint32_t) p_extend->prt_cfg.disable_exception << R_XCAN0_MODE_PXHD_Pos);

    /* Configure Arbitration phase bit timing */
    p_xcan_reg->NBTP = (((uint32_t) p_bit_timing->baud_rate_prescaler - 1U) << R_XCAN0_NBTP_BRP_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       (((uint32_t) p_bit_timing->time_segment_1 - 1U) << R_XCAN0_NBTP_NTSEG1_Pos) |
                       (((uint32_t) p_bit_timing->time_segment_2 - 1U) << R_XCAN0_NBTP_NTSEG2_Pos) |
                       (((uint32_t) p_bit_timing->synchronization_jump_width - 1U) << R_XCAN0_NBTP_NSJW_Pos);

    if ((CANXL_PRT_MODE_CC_FD == p_extend->prt_cfg.mode) || (CANXL_PRT_MODE_CC_FD_XL == p_extend->prt_cfg.mode))
    {
        /* Configure FD data phase bit timing */
        p_data_timing    = p_extend->p_fd_timing;
        p_xcan_reg->DBTP = (((uint32_t) p_data_timing->delay_compensation_offset) << R_XCAN0_DBTP_DTDCO_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                           (((uint32_t) p_data_timing->time_segment_1 - 1U) << R_XCAN0_DBTP_DTSEG1_Pos) |
                           (((uint32_t) p_data_timing->time_segment_2 - 1U) << R_XCAN0_DBTP_DTSEG2_Pos) |
                           (((uint32_t) p_data_timing->synchronization_jump_width - 1U) << R_XCAN0_DBTP_DSJW_Pos);
    }

    if ((CANXL_PRT_MODE_CC_FD_XL == p_extend->prt_cfg.mode) ||
        (CANXL_PRT_MODE_XL_ONLY == p_extend->prt_cfg.mode) ||
        (CANXL_PRT_MODE_XL_ONLY_PWME == p_extend->prt_cfg.mode))
    {
        /* Configure XL data phase bit timing */
        p_data_timing    = p_extend->p_xl_timing;
        p_xcan_reg->XBTP = (((uint32_t) p_data_timing->delay_compensation_offset) << R_XCAN0_XBTP_XTDCO_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                           (((uint32_t) p_data_timing->time_segment_1 - 1U) << R_XCAN0_XBTP_XTSEG1_Pos) |
                           (((uint32_t) p_data_timing->time_segment_2 - 1U) << R_XCAN0_XBTP_XTSEG2_Pos) |
                           (((uint32_t) p_data_timing->synchronization_jump_width - 1U) << R_XCAN0_XBTP_XSJW_Pos);
    }

    if (CANXL_PRT_MODE_XL_ONLY_PWME == p_extend->prt_cfg.mode)
    {
        /* Configure PWM encoding phase */
        p_pwm_encoding   = p_extend->p_pwm_encoding;
        p_xcan_reg->PCFG = (((uint32_t) p_pwm_encoding->pwm_short - 1U) << R_XCAN0_PCFG_PWMS_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                           (((uint32_t) p_pwm_encoding->pwm_long - 1U) << R_XCAN0_PCFG_PWML_Pos) |
                           ((uint32_t) (p_pwm_encoding->pwm_offset) << R_XCAN0_PCFG_PWMO_Pos);
    }
}

/*******************************************************************************************************************//**
 * Config Interrupt
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_int (canxl_instance_ctrl_t * p_ctrl)
{
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    /* Config Functional Interrupt */
    if ((uint32_t) p_extend->functional_irq > 0U)
    {
        p_xcan_reg->FUNC_ENA |= p_extend->functional_int; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        R_BSP_IrqCfgEnable(p_extend->functional_irq, (uint16_t) p_extend->functional_ipl, p_ctrl);
    }

    /* Config Functional error Interrupt */
    if ((uint32_t) p_extend->functional_error_irq > 0U)
    {
        p_xcan_reg->ERR_ENA |= p_extend->error_int; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        R_BSP_IrqCfgEnable(p_extend->functional_error_irq, (uint16_t) p_extend->functional_error_ipl, p_ctrl);
    }

    /* Config safety interrupt */
    if ((uint32_t) p_extend->safety_irq > 0U)
    {
        p_xcan_reg->SAFETY_ENA |= p_extend->safety_int; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        R_BSP_IrqCfgEnable(p_extend->safety_irq, (uint16_t) p_extend->safety_ipl, p_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Config receive filter
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_rx_filter (canxl_instance_ctrl_t * p_ctrl)
{
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;

    const canxl_rx_filter_cfg_t * p_filter_cfg         = &(p_extend->p_rx_cfg->rx_filter_cfg);
    volatile const uint16_t       rx_fe_size           = (uint16_t) (sizeof(canxl_rx_fe_t) * p_filter_cfg->num_filter);
    volatile const uint16_t       lram_ref_msk_address = (uint16_t) (CANXL_PRV_LRAM_RX_FE_BASE + rx_fe_size);

    if (p_filter_cfg->num_filter > 0U)
    {
        /* Allocate LRAM memory for Receive Filter Element  */
        p_ctrl->p_lram_rx_fe =
            (canxl_rx_fe_t *) (CANXL_PRV_LRAM_RX_FE_BASE + CANXL_PRV_LRAM_OFFSET + (uint32_t) p_xcan_reg); /* PRQA S 0306, 0329 # Advisory R-11.4 */

        /* Writing Rx Filter Element */
        r_canxl_memcpy_word(p_ctrl->p_lram_rx_fe, p_filter_cfg->p_rx_fe, rx_fe_size);
    }

    if (0U != p_filter_cfg->num_ref_msk)
    {
        /* Write ref mask pair */
        p_ctrl->p_lram_ref_mask =
            (canxl_rx_ref_mask_t *) ((uint32_t) lram_ref_msk_address + CANXL_PRV_LRAM_OFFSET + (uint32_t) p_xcan_reg); /* PRQA S 0306, 0329 # Advisory R-11.4 */

        /* Writing Rx Filter Reference and Mask pair */
        r_canxl_memcpy_word(p_ctrl->p_lram_ref_mask, p_filter_cfg->p_ref_mask,
                            p_filter_cfg->num_ref_msk * sizeof(canxl_rx_ref_mask_t));
    }

    p_xcan_reg->RX_FILTER_MEM_ADD = CANXL_PRV_LRAM_RX_FE_BASE;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->RX_FILTER_CTRL    = ((uint32_t) p_filter_cfg->num_filter << R_XCAN0_RX_FILTER_CTRL_NB_FE_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    ((uint32_t) p_filter_cfg->threshold << R_XCAN0_RX_FILTER_CTRL_THRESHOLD_Pos) |
                                    ((uint32_t) p_filter_cfg->default_fifo << R_XCAN0_RX_FILTER_CTRL_ANMF_FQ_Pos) |
                                    ((uint32_t) p_filter_cfg->accept_non_matching << R_XCAN0_RX_FILTER_CTRL_ANMF_Pos) |
                                    ((uint32_t) p_filter_cfg->accept_non_filtered << R_XCAN0_RX_FILTER_CTRL_ANFF_Pos);
}

#if CANXL_CFG_USE_TX_FILTER

/*******************************************************************************************************************//**
 * Config transmit filter
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_tx_filter (canxl_instance_ctrl_t * p_ctrl)                                   /* PRQA S 3673 # Advisory R-8.13 */
{
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;
    uint32_t ref_val;
    const canxl_tx_filter_cfg_t * p_filter_cfg = &(p_extend->p_tx_cfg->tx_filter_cfg);

    /* Configure tx filter */
    p_xcan_reg->TX_FILTER_CTRL0 = ((uint32_t) p_filter_cfg->comb << R_XCAN0_TX_FILTER_CTRL0_COMB_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                  ((uint32_t) p_filter_cfg->mask << R_XCAN0_TX_FILTER_CTRL0_MASK_Pos) |
                                  ((uint32_t) p_filter_cfg->mode << R_XCAN0_TX_FILTER_CTRL0_MODE_Pos) |
                                  ((uint32_t) p_filter_cfg->can_fd << R_XCAN0_TX_FILTER_CTRL0_CAN_FD_Pos) |
                                  ((uint32_t) p_filter_cfg->cc_can << R_XCAN0_TX_FILTER_CTRL0_CC_CAN_Pos) |
                                  ((uint32_t) p_filter_cfg->enable << R_XCAN0_TX_FILTER_CTRL0_EN_Pos) |
                                  ((uint32_t) p_filter_cfg->irq_en << R_XCAN0_TX_FILTER_CTRL0_IRQ_EN_Pos);

    p_xcan_reg->TX_FILTER_CTRL1 = ((uint32_t) p_filter_cfg->field << R_XCAN0_TX_FILTER_CTRL1_FIELD_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                  ((uint32_t) p_filter_cfg->valid << R_XCAN0_TX_FILTER_CTRL1_VALID_Pos);

    /* Write reference value */
    for (uint32_t ref_val_reg = 0; ref_val_reg < (CANXL_TX_FILTER_NUM / CANXL_PRV_WORD2BYTE_DIV); ref_val_reg++)
    {
        (void) memcpy(&ref_val, &p_filter_cfg->ref[ref_val_reg * CANXL_PRV_WORD2BYTE_DIV], sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
        p_xcan_reg->TX_FILTER_REFVAL[ref_val_reg] = ref_val;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Enable Tx Filter interrupt */
    if (0U != p_filter_cfg->irq_en)
    {
        p_xcan_reg->FUNC_ENA |= R_XCAN0_FUNC_RAW_MH_TX_FILTER_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Transmit Filter functional event handler
 * @param[in]     p_ctrl     CANXL control
 * @param[in]     p_arg     callback argument
 **********************************************************************************************************************/
static void r_canxl_evt_tx_filter (canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg) /* PRQA S 3673 # Advisory R-8.13 */
{
    R_XCAN_Type * p_xcan_reg = p_ctrl->p_xcan_reg;

    /* Set callback event */
    p_arg->event = CAN_EVENT_TX_FILTER_REJECTED;

    /* Get rejected buffer */
    p_arg->buffer =                                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    (can_buffer_t) ((0U != p_xcan_reg->TX_FILTER_ERR_INFO_b.FQ) ?             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    CAN_BUFFER_TX_FIFO_0 : CAN_BUFFER_TX_SINGLE_0);

    uint32_t buffer_value = (uint32_t) p_arg->buffer;                                         /* PRQA S 4393,0662 # DP_MSR_R-10.8_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arg->buffer = (can_buffer_t) (buffer_value + p_xcan_reg->TX_FILTER_ERR_INFO_b.FQN_PQS); /* PRQA S 0662,4342,4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */

    /* Call callback */
    r_canxl_call_callback(p_ctrl, p_arg);

    /* Clear interrupt flag */
    p_xcan_reg->FUNC_CLR = (uint32_t) R_XCAN0_FUNC_RAW_MH_TX_FILTER_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

#endif

/*******************************************************************************************************************//**
 * Config Transmit Priority Queue
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_tx_fifo_queue (canxl_instance_ctrl_t * p_ctrl)
{
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;
    uint32_t queue_to_enable                = 0;

    /* Allocate Local RAM for TX FIFO Queue Descriptor */
    p_ctrl->p_lram_tx_fq_descs = (canxl_lram_tx_fq_desc_t *) (CANXL_PRV_LRAM_TX_FQ_DESCRIPTOR_BASE +          /* PRQA S 0306 # Advisory R-11.4 */
                                                              CANXL_PRV_LRAM_OFFSET + (uint32_t) p_xcan_reg); /* PRQA S 0329 # Advisory R-11.4 */

    (void) memset(p_ctrl->tx_fq, 0, sizeof(p_ctrl->tx_fq));

    /* Enable selected Transmit FIFO Queue */
    for (uint32_t tx_fq = 0; tx_fq < CANXL_TX_FIFO_QUEUE_NUM; tx_fq++)
    {
        const canxl_tx_fq_cfg_t * p_fq_cfg = &(p_extend->p_tx_cfg->tx_fq_cfg[tx_fq]);

        /* Configure enabled Tx FIFO Queue */
        if (0U != p_fq_cfg->enable)
        {
            queue_to_enable                   |= ((uint32_t) 1U << tx_fq);
            p_xcan_reg->TX_FQ[tx_fq].SIZE      = p_fq_cfg->depth;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_xcan_reg->TX_FQ[tx_fq].START_ADD = (uint32_t) p_fq_cfg->p_descs; /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            r_canxl_memset_word(p_fq_cfg->p_descs, 0, p_fq_cfg->depth * sizeof(canxl_tx_fq_desc_t));
        }
    }

    p_xcan_reg->TX_FQ_CTRL2 = queue_to_enable;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable interrupt of the Tx FIFO Queue */
    p_xcan_reg->FUNC_ENA |= queue_to_enable << R_XCAN0_FUNC_RAW_MH_TX_FQ0_IRQ_Pos; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Config Transmit FIFO Queue
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_tx_priority_queue (canxl_instance_ctrl_t * p_ctrl)
{
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;
    canxl_tx_pq_cfg_t const    * p_pq_cfg   = &p_extend->p_tx_cfg->tx_pq_cfg;

    if (0U != p_pq_cfg->enable)
    {
        /* Allocate Local RAM for TX Priority Queue Descriptor */
        p_ctrl->p_lram_tx_pq_descs = (uint32_t *) (CANXL_PRV_LRAM_TX_PQ_DESCRIPTOR_BASE +          /* PRQA S 0306 # Advisory R-11.4 */
                                                   CANXL_PRV_LRAM_OFFSET + (uint32_t) p_xcan_reg); /* PRQA S 0329 # Advisory R-11.4 */

        p_xcan_reg->TX_PQ_START_ADD = (uint32_t) p_pq_cfg->p_pq_descs;                             /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        r_canxl_memset_word(p_pq_cfg->p_pq_descs, 0, CANXL_TX_PRIORITY_QUEUE_NUM * sizeof(canxl_tx_pq_desc_t));

        /* Enable interrupt of the Tx Priority Queue */
        p_xcan_reg->FUNC_ENA |= R_XCAN0_FUNC_RAW_MH_TX_PQ_IRQ_Msk;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable selected Transmit Priority Queue */
        p_xcan_reg->TX_PQ_CTRL2 = p_pq_cfg->enable;                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Config Receive FIFO Queue
 * @param[in]     p_ctrl     CANXL control
 **********************************************************************************************************************/
static void r_canxl_config_rx_fifo_queue (canxl_instance_ctrl_t * p_ctrl)
{
    canxl_extended_cfg_t const * p_extend   = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                * p_xcan_reg = p_ctrl->p_xcan_reg;
    uint32_t fq_to_enable = 0;

    /* Reset rx_fq control variable */
    (void) memset(p_ctrl->rx_fq, 0, sizeof(p_ctrl->rx_fq));

    /* Enable selected Receive FIFO Queue */
    for (uint32_t rx_fq = 0; rx_fq < CANXL_TX_FIFO_QUEUE_NUM; rx_fq++)
    {
        const canxl_rx_fq_cfg_t * p_fq_cfg = &(p_extend->p_rx_cfg->rx_fq_cfg[rx_fq]);

        /* Config enabled Rx FIFO Queue */
        if (0U != p_fq_cfg->enable)
        {
            /* Config RX FIFO Queue register */
            fq_to_enable |= ((uint32_t) 1U << rx_fq);
            p_xcan_reg->RX_FQ[rx_fq].SIZE = (uint32_t) ((p_fq_cfg->depth) |                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (CANXL_PRV_DIV32(p_fq_cfg->container_size) << /* PRQA S 3469 # Advisory D-4.9 */
                                                         R_XCAN0_RX_FQ_SIZE_DC_SIZE_Pos));
            p_xcan_reg->RX_FQ[rx_fq].START_ADD    = (uint32_t) p_fq_cfg->p_descs;                     /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_xcan_reg->RX_FQ[rx_fq].DC_START_ADD = (uint32_t) p_fq_cfg->p_data_container;            /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_xcan_reg->RX_FQ[rx_fq].RD_ADD_PT0   = ((uint32_t) p_fq_cfg->p_data_container) - 1U;     /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Clear all memory */
            r_canxl_memset_word(p_fq_cfg->p_descs, 0, p_fq_cfg->depth * sizeof(canxl_rx_fq_desc_t));
            r_canxl_memset_word(p_fq_cfg->p_data_container, 0, p_fq_cfg->container_size);

            /* Configure descriptor */
            for (uint32_t desc_id = 0; desc_id < p_fq_cfg->depth; desc_id++)
            {
                canxl_rx_fq_desc_t * p_desc = &(p_fq_cfg->p_descs[desc_id]);

                /* Configure dma Information control of descriptor */
                p_desc->dma_info_1 = (CANXL_PRV_REMAIN32(desc_id) << CANXL_PRV_RXFQ_DESC_DMA_INFO_1_RC_POS) | /* PRQA S 3469,0662 # Advisory D-4.9, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     (rx_fq << CANXL_PRV_RXFQ_DESC_DMA_INFO_1_FQN_POS) |
                                     CANXL_PRV_RXFQ_DESC_DMA_INFO_1_IRQ_MSK;
            }
        }
    }

    p_xcan_reg->RX_FQ_CTRL2 = fq_to_enable;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable interrupt of the Rx FIFO Queue */
    p_xcan_reg->FUNC_ENA |= fq_to_enable << R_XCAN0_FUNC_RAW_MH_RX_FQ0_IRQ_Pos; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Write frame information to the descriptor
 * @param[in]     p_frame       pointer to the CAN Frame
 * @param[in]     p_desc        pointer to the descriptor to write.
 **********************************************************************************************************************/
static void r_canxl_tx_fq_write2desc (can_frame_t const * const p_frame, canxl_tx_fq_desc_t * p_desc)
{
    canxl_prv_frame_option_t frame_option; /* PRQA S 0759 # Advisory R-19.2 */
    uint32_t                 dma_size = r_canxl_bytes_to_dma_size(p_frame->data_length_code);

    /* Extract frame option information */
    frame_option.option = (uint32_t) p_frame->options;

    r_canxl_memset_word(p_desc, 0, sizeof(canxl_tx_fq_desc_t));
    p_desc->dma_info_2 = CANXL_PRV_TXFQ_DESC_DMA_INFO_2_CFG_VALUE;

    if (CAN_FRAME_FORMAT_XL == p_frame->format)
    {
        /* Descriptor for CANXL Frame format */

        /* Config DMA info 2 data payload information */
        p_desc->dma_info_2 |= ((uint32_t) dma_size << CANXL_PRV_TXFQ_DESC_DMA_INFO_2_SIZE_POS) |
                              (1UL << CANXL_PRV_TXFQ_DESC_DMA_INFO_2_PLSRC_POS);

        p_desc->t0 = ((uint32_t) CANXL_FRAME_FORMAT_XL << CANXL_PRV_TXFQ_DESC_T0_FORMAT_POS) |
                     ((uint32_t) p_frame->id << CANXL_PRV_TXFQ_DESC_T0_BASEID_POS) |
                     ((uint32_t) p_frame->type << CANXL_PRV_TXFQ_DESC_T0_RRS_POS) |
                     ((uint32_t) frame_option.option_b.sec << CANXL_PRV_TXFQ_DESC_T0_SEC_POS) |
                     ((uint32_t) p_frame->vcid << CANXL_PRV_TXFQ_DESC_T0_VCID_POS) |
                     ((uint32_t) p_frame->sdt << CANXL_PRV_TXFQ_DESC_T0_SDT_POS);

        p_desc->t1        = ((uint32_t) p_frame->data_length_code - 1U) << CANXL_PRV_TXFQ_DESC_T1_DLC_POS;
        p_desc->t2_td0    = p_frame->accept_field;
        p_desc->tx_ap_td1 = (uint32_t) (uintptr_t) p_frame->data;
    }
    else if (CAN_FRAME_FORMAT_FD == p_frame->format)
    {
        /* Descriptor for CANFD Frame format */
        uint32_t plsrc = (uint32_t) ((p_frame->data_length_code > 4U) ? 1U : 0U);
        uint32_t data_word0;

        (void) memcpy(&data_word0, p_frame->data, sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */

        /* Config DMA info 2 data payload information */
        p_desc->dma_info_2 |= (dma_size << CANXL_PRV_TXFQ_DESC_DMA_INFO_2_SIZE_POS) |
                              (plsrc << CANXL_PRV_TXFQ_DESC_DMA_INFO_2_PLSRC_POS);

        p_desc->t0 = ((uint32_t) CANXL_FRAME_FORMAT_FD << CANXL_PRV_TXFQ_DESC_T0_FORMAT_POS) |
                     ((uint32_t) p_frame->id_mode << CANXL_PRV_TXFQ_DESC_T0_XTD_POS) |
                     (r_canxl_id_to_header_convert(p_frame->id));

        p_desc->t1 = ((uint32_t) frame_option.option_b.brs << CANXL_PRV_TXFQ_DESC_T1_BRS_POS) |
                     ((uint32_t) frame_option.option_b.esi << CANXL_PRV_TXFQ_DESC_T1_ESI_POS) |
                     ((uint32_t) r_canxl_bytes_to_dlc_fd(p_frame->data_length_code) << CANXL_PRV_TXFQ_DESC_T1_DLC_POS);

        p_desc->t2_td0    = data_word0;
        p_desc->tx_ap_td1 = (uint32_t) (uintptr_t) p_frame->data;
    }
    else
    {
        /* Descriptor for Classical CAN Frame format */
        uint32_t data_word0;
        uint32_t data_word1;

        (void) memcpy(&data_word0, &p_frame->data[0], sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
        (void) memcpy(&data_word1, &p_frame->data[4], sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */

        /* Config DMA info 2 data payload information */
        p_desc->dma_info_2 |= (dma_size << CANXL_PRV_TXFQ_DESC_DMA_INFO_2_SIZE_POS);

        p_desc->t0 = ((uint32_t) CANXL_FRAME_FORMAT_CC << CANXL_PRV_TXFQ_DESC_T0_FORMAT_POS) |
                     ((uint32_t) p_frame->id_mode << CANXL_PRV_TXFQ_DESC_T0_XTD_POS) |
                     (r_canxl_id_to_header_convert(p_frame->id));

        p_desc->t1 = ((uint32_t) r_canxl_bytes_to_dlc_fd(p_frame->data_length_code) << CANXL_PRV_TXFQ_DESC_T1_DLC_POS) |
                     (((uint32_t) p_frame->type) << CANXL_PRV_TXFQ_DESC_T1_RTR_POS);

        p_desc->t2_td0    = data_word0;
        p_desc->tx_ap_td1 = data_word1;
    }
}

/*******************************************************************************************************************//**
 * Write frame information to the descriptor
 * @param[in]     p_frame       pointer to the CAN Frame
 * @param[in]     p_desc        pointer to the descriptor to write.
 **********************************************************************************************************************/
static void r_canxl_tx_pq_write2desc (can_frame_t const * const p_frame, canxl_tx_pq_desc_t * p_desc)
{
    canxl_prv_frame_option_t frame_option; /* PRQA S 0759 # Advisory R-19.2 */
    uint32_t                 dma_size = r_canxl_bytes_to_dma_size(p_frame->data_length_code);

    /* Extract frame option information */
    frame_option.option = (uint32_t) p_frame->options;

    r_canxl_memset_word(p_desc, 0, sizeof(canxl_tx_pq_desc_t));
    p_desc->dma_info_2 = CANXL_PRV_TXPQ_DESC_DMA_INFO_2_CFG_VALUE;

    if (CAN_FRAME_FORMAT_XL == p_frame->format)
    {
        /* Descriptor for CANXL Frame format */

        /* Config DMA info 2 data payload information */
        p_desc->dma_info_2 |= ((uint32_t) dma_size << CANXL_PRV_TXPQ_DESC_DMA_INFO_2_SIZE_POS) |
                              (1UL << CANXL_PRV_TXPQ_DESC_DMA_INFO_2_PLSRC_POS);

        p_desc->t0 = ((uint32_t) CANXL_FRAME_FORMAT_XL << CANXL_PRV_TXPQ_DESC_T0_FORMAT_POS) |
                     ((uint32_t) p_frame->id << CANXL_PRV_TXPQ_DESC_T0_BASEID_POS) |
                     ((uint32_t) p_frame->type << CANXL_PRV_TXPQ_DESC_T0_RRS_POS) |
                     ((uint32_t) frame_option.option_b.sec << CANXL_PRV_TXPQ_DESC_T0_SEC_POS) |
                     ((uint32_t) p_frame->vcid << CANXL_PRV_TXPQ_DESC_T0_VCID_POS) |
                     ((uint32_t) p_frame->sdt << CANXL_PRV_TXPQ_DESC_T0_SDT_POS);

        p_desc->t1        = ((uint32_t) p_frame->data_length_code - 1U) << CANXL_PRV_TXPQ_DESC_T1_DLC_POS;
        p_desc->t2_td0    = p_frame->accept_field;
        p_desc->tx_ap_td1 = (uint32_t) (uintptr_t) p_frame->data;
    }
    else if (CAN_FRAME_FORMAT_FD == p_frame->format)
    {
        /* Descriptor for CANFD Frame format */
        uint32_t plsrc = (uint32_t) ((p_frame->data_length_code > 4U) ? 1U : 0U);
        uint32_t data_word0;

        (void) memcpy(&data_word0, p_frame->data, sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */

        /* Config DMA info 2 data payload information */
        p_desc->dma_info_2 |= (dma_size << CANXL_PRV_TXPQ_DESC_DMA_INFO_2_SIZE_POS) |
                              (plsrc << CANXL_PRV_TXPQ_DESC_DMA_INFO_2_PLSRC_POS);

        p_desc->t0 = ((uint32_t) CANXL_FRAME_FORMAT_FD << CANXL_PRV_TXPQ_DESC_T0_FORMAT_POS) |
                     ((uint32_t) p_frame->id_mode << CANXL_PRV_TXPQ_DESC_T0_XTD_POS) |
                     (r_canxl_id_to_header_convert(p_frame->id));

        p_desc->t1 = ((uint32_t) frame_option.option_b.brs << CANXL_PRV_TXPQ_DESC_T1_BRS_POS) |
                     ((uint32_t) frame_option.option_b.esi << CANXL_PRV_TXPQ_DESC_T1_ESI_POS) |
                     ((uint32_t) r_canxl_bytes_to_dlc_fd(p_frame->data_length_code) << CANXL_PRV_TXPQ_DESC_T1_DLC_POS);

        p_desc->t2_td0    = data_word0;
        p_desc->tx_ap_td1 = (uint32_t) (uintptr_t) p_frame->data;
    }
    else
    {
        /* Descriptor for Classical CAN Frame format */
        uint32_t data_word0;
        uint32_t data_word1;

        (void) memcpy(&data_word0, &p_frame->data[0], sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
        (void) memcpy(&data_word1, &p_frame->data[4], sizeof(uint32_t)); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */

        /* Config DMA info 2 data payload information */
        p_desc->dma_info_2 |= (dma_size << CANXL_PRV_TXPQ_DESC_DMA_INFO_2_SIZE_POS);

        p_desc->t0 = ((uint32_t) CANXL_FRAME_FORMAT_CC << CANXL_PRV_TXPQ_DESC_T0_FORMAT_POS) |
                     ((uint32_t) p_frame->id_mode << CANXL_PRV_TXPQ_DESC_T0_XTD_POS) |
                     (r_canxl_id_to_header_convert(p_frame->id));

        p_desc->t1 = ((uint32_t) r_canxl_bytes_to_dlc_fd(p_frame->data_length_code) << CANXL_PRV_TXPQ_DESC_T1_DLC_POS) |
                     ((uint32_t) p_frame->type << CANXL_PRV_TXPQ_DESC_T1_RTR_POS);

        p_desc->t2_td0    = data_word0;
        p_desc->tx_ap_td1 = data_word1;
    }
}

/*******************************************************************************************************************//**
 * Write frame to Transmit FIFO Queue
 * @param[in]     p_ctrl        CANXL control
 * @param[in]     buffer        TX FIFO buffer
 * @param[in]     p_frame       pointer CAN frame to write
 *
 *
 * @retval FSP_SUCCESS                            Frame write to Transmit FIFO Queue successfully.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY         Transmit FIFO Queue is unavailable to write
 * @retval FSP_ERR_CAN_TRANSMIT_FIFO_FULL         Transmit FIFO Queue is full
 **********************************************************************************************************************/
static fsp_err_t r_canxl_tx_fq_writeframe (canxl_instance_ctrl_t * p_ctrl,
                                           can_buffer_t            buffer,
                                           can_frame_t * const     p_frame) /* PRQA S 3673 # Advisory R-8.13 */
{
    R_XCAN_Type                * p_xcan_reg     = p_ctrl->p_xcan_reg;
    uint32_t                     buffer_num     = ((uint32_t) buffer & CANXL_PRV_BUFFER_NUM_MASK);
    uint32_t                     buffer_num_bit = ((uint32_t) 1U << buffer_num);
    canxl_extended_cfg_t const * p_extend       = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    const canxl_tx_fq_cfg_t    * p_tx_fq_cfg    = &(p_extend->p_tx_cfg->tx_fq_cfg[buffer_num]);
    canxl_tx_fq_ctrl_t         * p_txfq         = &(p_ctrl->tx_fq[buffer_num]);
    uint32_t                     tx_fq_size_val = p_xcan_reg->TX_FQ[buffer_num].SIZE;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint16_t             txfq_index;
    canxl_tx_fq_desc_t * p_current_desc;
    bool                 last_desc = false;
    uint16_t             crc;

    /* If TXFQ is running, write to descriptor at head index */
    txfq_index = p_txfq->head;

    /* Check Transmit FIFO is Full */
    FSP_ERROR_RETURN((p_txfq->pending < tx_fq_size_val), FSP_ERR_CAN_TRANSMIT_FIFO_FULL);

    if (txfq_index == (tx_fq_size_val - 1U))
    {
        /* Set wrap bit if this is the last index in array */
        last_desc = true;
    }

    /* Get descriptor to write */
    p_current_desc = &((canxl_tx_fq_desc_t *) p_xcan_reg->TX_FQ[buffer_num].START_ADD)[txfq_index]; /* PRQA S 0306,0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check Tx Descriptor is used */
    FSP_ERROR_RETURN((0U == (p_current_desc->dma_info_1 & CANXL_PRV_TXFQ_DESC_DMA_INFO_1_VALID_MASK)),
                     FSP_ERR_CAN_TRANSMIT_NOT_READY);

    /* Write frame info to descriptor */
    r_canxl_tx_fq_write2desc(p_frame, p_current_desc);
    p_current_desc->dma_info_1 = CANXL_PRV_TXFQ_DESC_DMA_INFO_1_CFG_VALUE | /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
                                 ((uint32_t) buffer_num << CANXL_PRV_TXFQ_DESC_DMA_INFO_1_FQN_POS) |
                                 ((uint32_t) (last_desc ? 1U : 0U) << CANXL_PRV_TXFQ_DESC_DMA_INFO_1_WRAP_POS) |
                                 ((uint32_t) p_txfq->rc << CANXL_PRV_TXFQ_DESC_DMA_INFO_1_RC_POS);

    /* Calculate CRC of the descriptor */
    crc =
        r_canxl_calc_desc_crc((uint32_t *) p_current_desc); /* PRQA S 0310 # DP_MSR_R-11.3_UC1 */
    p_current_desc->dma_info_1 |= ((uint32_t) crc << CANXL_PRV_TXFQ_DESC_DMA_INFO_1_CRC_POS);

    /*Add label */
    p_tx_fq_cfg->p_label[txfq_index] = p_frame->labels;

    /* Calculate new head index. And update state of TXFQ handler */
    txfq_index++;
    p_txfq->head = (txfq_index < tx_fq_size_val) ? txfq_index : 0U;
    p_txfq->pending++;

    /* Calculate next rolling counter */
    p_txfq->rc = (uint16_t) (CANXL_PRV_REMAIN32(p_txfq->rc + 1U));  /* PRQA S 3469 # Advisory D-4.9 */

    /* Check TXFQ status only after the descriptor is valid. If it was checked before, the TXFQ could load this
     * descriptor while it is still invalid and go on hold (STOP) after the check, and would never be restarted. */
    if ((0U == (p_xcan_reg->TX_FQ_STS0_b.BUSY & buffer_num_bit)) || /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        (0U != (p_xcan_reg->TX_FQ_STS0_b.STOP & buffer_num_bit)))   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Restart TXFQ if it is stopped or not enabled */
        p_xcan_reg->TX_FQ_CTRL0 = buffer_num_bit;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Write frame to Transmit Priority Queue
 * @param[in]     p_ctrl        CANXL control
 * @param[in]     buffer        TX Priority buffer
 * @param[in]     p_frame       pointer CAN frame to write
 *
 *
 * @retval FSP_SUCCESS                            Frame is added to Transmit Priority Queue successfully.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY         Transmit Priority Queue is unavailable to write
 **********************************************************************************************************************/
static fsp_err_t r_canxl_tx_pq_writeframe (canxl_instance_ctrl_t const * p_ctrl,
                                           can_buffer_t                  buffer,
                                           can_frame_t * const           p_frame)                        /* PRQA S 3673 # Advisory R-8.13 */
{
    canxl_extended_cfg_t const * p_extend    = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    const canxl_tx_pq_cfg_t    * p_tx_pq_cfg = &(p_extend->p_tx_cfg->tx_pq_cfg);
    R_XCAN_Type                * p_xcan_reg  = p_ctrl->p_xcan_reg;

    /* Get bit number need to write */
    uint32_t             buffer_num     = ((uint32_t) buffer & CANXL_PRV_BUFFER_NUM_MASK);
    uint32_t             buffer_num_bit = ((uint32_t) 1U << buffer_num);
    canxl_tx_pq_desc_t * p_pq_desc_base = (canxl_tx_pq_desc_t *) p_xcan_reg->TX_PQ_START_ADD; /* PRQA S 0306,0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    canxl_tx_pq_desc_t * p_current_desc;
    bool                 start_txpq = false;
    uint16_t             crc;

    if (0U == (p_xcan_reg->TX_PQ_STS0_b.BUSY & buffer_num_bit)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* If TXPQ is stopped or not started. Start TXPQ */
        start_txpq = true;
    }

    /* Get slot of descriptor to write
     * One descriptor has 32 bytes */
    p_current_desc = &p_pq_desc_base[buffer_num];

    /* Check Tx Descriptor is used */
    FSP_ERROR_RETURN((0U == (p_current_desc->dma_info_1 & CANXL_PRV_TXFQ_DESC_DMA_INFO_1_VALID_MASK)),
                     FSP_ERR_CAN_TRANSMIT_NOT_READY);

    /* Write frame info to descriptor */
    r_canxl_tx_pq_write2desc(p_frame, p_current_desc);

    p_current_desc->dma_info_1 = CANXL_PRV_TXPQ_DESC_DMA_INFO_1_CFG_VALUE |
                                 (1UL << CANXL_PRV_TXPQ_DESC_DMA_INFO_1_PQ_POS) |
                                 (buffer_num << CANXL_PRV_TXPQ_DESC_DMA_INFO_1_PQSN_POS);

    /* Calculate CRC of the descriptor */
    crc =
        r_canxl_calc_desc_crc((uint32_t *) p_current_desc); /* PRQA S 0310 # DP_MSR_R-11.3_UC1 */

    p_current_desc->dma_info_1 |= ((uint32_t) crc << CANXL_PRV_TXPQ_DESC_DMA_INFO_1_CRC_POS);

    /*Add label*/
    p_tx_pq_cfg->p_label[buffer_num] = p_frame->labels;

    /* Restart TXPQ if it is stopped or not enabled*/
    if (start_txpq)
    {
        p_xcan_reg->TX_PQ_CTRL0 = buffer_num_bit; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read frame from Receive FIFO Queue
 * @param[in]     p_ctrl     CANXL control
 * @param[in]     buffer     RX FIFO buffer
 * @param[in]     p_frame    pointer to CAN frame store received data
 *
 * @retval FSP_SUCCESS                              Frame is added to Receive FIFO Queue successfully.
 * @retval FSP_ERR_CAN_DATA_UNAVAILABLE             Selected FIFO has no new data
 **********************************************************************************************************************/
static fsp_err_t r_canxl_rx_fq_readframe (canxl_instance_ctrl_t * p_ctrl,
                                          can_buffer_t            buffer,
                                          can_frame_t * const     p_frame)
{
    R_XCAN_Type       * p_xcan_reg  = p_ctrl->p_xcan_reg;
    uint32_t            buffer_num  = ((uint32_t) buffer & CANXL_PRV_BUFFER_NUM_MASK);
    uint32_t const    * p_data_cont = NULL;
    canxl_prv_rx_word_t rx_header;     /* PRQA S 0759 # Advisory R-19.2 */
    uint16_t            desc_index = p_ctrl->rx_fq[buffer_num].tail;
    uint32_t            next_read_offset;

    /*Get current unread descriptor*/
    canxl_rx_fq_desc_t * p_desc_base    = (canxl_rx_fq_desc_t *) p_xcan_reg->RX_FQ[buffer_num].START_ADD; /* PRQA S 0306,0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    canxl_rx_fq_desc_t * p_current_desc = &p_desc_base[desc_index];

    FSP_ERROR_RETURN((0U != (p_current_desc->dma_info_1 & CANXL_PRV_RXFQ_DESC_DMA_INFO_1_VALID_MSK)),     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                     FSP_ERR_CAN_DATA_UNAVAILABLE);

    p_frame->timestamp = p_current_desc->timestamp;
    p_data_cont        = (uint32_t *) p_current_desc->p_rx_ap;

    canxl_frame_format_t frame_format = (canxl_frame_format_t) r_canxl_header_get_format(p_data_cont[0]); /* PRQA S 4342 # Advisory R-10.5 */
    (void) memcpy(&rx_header, p_data_cont, sizeof(rx_header));                                            /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
    if (CANXL_FRAME_FORMAT_XL == frame_format)
    {
        /* Set frame information */
        p_frame->id               = rx_header.can_xl.r0.id;
        p_frame->id_mode          = CAN_ID_MODE_STANDARD;
        p_frame->type             = (can_frame_type_t) rx_header.can_xl.r0.rrs; /* PRQA S 4342 # Advisory R-10.5 */
        p_frame->data_length_code = (uint16_t) (rx_header.can_xl.r1.dlc_xl + 1U);
        p_frame->vcid             = rx_header.can_xl.r0.vcid;
        p_frame->sdt              = rx_header.can_xl.r0.sdu_type;
        p_frame->accept_field     = rx_header.can_xl.r2.acceptance_field;
        p_frame->format           = CAN_FRAME_FORMAT_XL;

        if (0U != rx_header.can_xl.r0.sec)
        {
            /* Get SEC  */
            p_frame->options = CAN_FRAME_OPTIONS_SEC;
        }

        /* Read all data */
        (void) memcpy(p_frame->data, (uint8_t const *) &p_data_cont[3], p_frame->data_length_code);

        /* Update the last read pointer */
        next_read_offset = 2U + r_canxl_bytes_to_dma_size(p_frame->data_length_code);

        p_xcan_reg->RX_FQ[buffer_num].RD_ADD_PT0 = (uint32_t) &p_data_cont[next_read_offset]; /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (CANXL_FRAME_FORMAT_FD == frame_format)
    {
        /* Set frame information */
        p_frame->id               = r_canxl_header_to_id_convert(rx_header.can_fd.r0.id);
        p_frame->id_mode          = (can_id_mode_t) rx_header.can_fd.r0.id_mode; /* PRQA S 4342 # Advisory R-10.5 */
        p_frame->data_length_code = r_canxl_dlc_fd_to_bytes(rx_header.can_fd.r1.dlc);
        p_frame->format           = CAN_FRAME_FORMAT_FD;
        p_frame->type             = CAN_FRAME_TYPE_DATA;

        if (0U != rx_header.can_fd.r1.brs)
        {
            p_frame->options = (can_frames_options_t) ((uint32_t) p_frame->options | (uint32_t) CAN_FRAME_OPTIONS_BRS); /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */
        }

        if (0U != rx_header.can_fd.r1.esi)
        {
            p_frame->options = (can_frames_options_t) ((uint32_t) p_frame->options | (uint32_t) CAN_FRAME_OPTIONS_ESI); /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */
        }

        /* Read all data */
        (void) memcpy(p_frame->data, (uint8_t const *) &p_data_cont[2], p_frame->data_length_code);

        next_read_offset = 1U + r_canxl_bytes_to_dma_size(p_frame->data_length_code);
        p_xcan_reg->RX_FQ[buffer_num].RD_ADD_PT0 = (uint32_t) &p_data_cont[next_read_offset]; /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Get Classical CAN Frame data */

        /* Set frame information */
        p_frame->id               = r_canxl_header_to_id_convert(rx_header.can_classic.r0.id);
        p_frame->id_mode          = (can_id_mode_t) rx_header.can_classic.r0.id_mode;       /* PRQA S 4342 # Advisory R-10.5 */
        p_frame->type             = (can_frame_type_t) rx_header.can_classic.r1.frame_type; /* PRQA S 4342 # Advisory R-10.5 */
        p_frame->data_length_code = r_canxl_dlc_fd_to_bytes(rx_header.can_classic.r1.dlc);
        p_frame->format           = CAN_FRAME_FORMAT_CC;
        p_frame->options          = CAN_FRAME_OPTIONS_NONE;

        /* Read all data */
        (void) memcpy(p_frame->data, (uint8_t const *) &p_data_cont[2], p_frame->data_length_code);

        /* Update the last read pointer */
        next_read_offset = 1U + r_canxl_bytes_to_dma_size(p_frame->data_length_code);
        p_xcan_reg->RX_FQ[buffer_num].RD_ADD_PT0 = (uint32_t) &p_data_cont[next_read_offset]; /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reconfigure descriptor for next use */
    uint16_t fifo_depth = p_xcan_reg->RX_FQ[buffer_num].SIZE_b.MAX_DESC;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t  current_rc = p_current_desc->dma_info_1_b.rolling_counter;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_canxl_memset_word(p_current_desc, 0, sizeof(canxl_rx_fq_desc_t));

    /* Update descriptor for the next read */
    p_current_desc->dma_info_1 =       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                 (r_canxl_calc_next_rc(current_rc,
                                                       fifo_depth) << CANXL_PRV_RXFQ_DESC_DMA_INFO_1_RC_POS) |
                                 CANXL_PRV_RXFQ_DESC_DMA_INFO_1_IRQ_MSK |
                                 (buffer_num << CANXL_PRV_RXFQ_DESC_DMA_INFO_1_FQN_POS);

    /* Calculate next Rx FIFO index to read next*/
    desc_index++;
    p_ctrl->rx_fq[buffer_num].tail =
        (uint16_t) ((desc_index < p_xcan_reg->RX_FQ[buffer_num].SIZE_b.MAX_DESC) ? desc_index : 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Transmit FIFO Queue functional event handler
 * @param[in]     p_ctrl     CANXL control
 * @param[in]     p_arg     callback argument
 **********************************************************************************************************************/
static void r_canxl_evt_txfq (canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg)
{
    R_XCAN_Type * p_xcan_reg = p_ctrl->p_xcan_reg;
    uint32_t      fifo_num   =
        r_canxl_get_bit_pos(p_xcan_reg->FUNC_RAW & CANXL_PRV_EVT_FUNC_MH_TX_FQ_MSK);                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    canxl_tx_fq_desc_t const   * p_desc;
    canxl_extended_cfg_t const * p_extend    = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    const canxl_tx_fq_cfg_t    * p_tx_fq_cfg = &(p_extend->p_tx_cfg->tx_fq_cfg[fifo_num]);

    /* Process TXFQ with SENT flag only */
    while (fifo_num < CANXL_TX_FIFO_QUEUE_NUM)
    {
        uint8_t                    fifo_num_bit    = (uint8_t) (1U << fifo_num);
        canxl_tx_fq_ctrl_t       * p_txfq          = &(p_ctrl->tx_fq[fifo_num]);
        uint16_t                   txfq_read_index = p_txfq->tail;
        uint32_t                   txfq_size       = p_xcan_reg->TX_FQ[fifo_num].SIZE;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        canxl_tx_fq_desc_t const * p_txfq_descs    = (canxl_tx_fq_desc_t *) p_xcan_reg->TX_FQ[fifo_num].START_ADD; /* PRQA S 0306,0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        p_arg->buffer = (can_buffer_t) ((uint32_t) CAN_BUFFER_TYPE_TX_FIFO | fifo_num);                            /* PRQA S 0662,4342,4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */
        if (0U != (p_xcan_reg->TX_FQ_INT_STS_b.SENT & fifo_num_bit))                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Handle Transmit Complete event */
            p_arg->event = CAN_EVENT_TX_COMPLETE;

            p_desc = &(p_txfq_descs[txfq_read_index]);

            do
            {
                /* Handle to get Label */
                p_arg->label = p_tx_fq_cfg->p_label[txfq_read_index];

#if !BSP_VLAB_HARDWARE_BASED_USED                                                                         /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
                canxl_tx_desc_sts_t sts =
                    (canxl_tx_desc_sts_t) (p_desc->dma_info_1 & CANXL_PRV_TXFQ_DESC_DMA_INFO_1_STS_MASK); /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */

                if ((NULL != p_ctrl->p_callback) && (CANXL_TX_DESCRIPTOR_STS_SENT_SUCCESS == sts))
                {
                    /* Call user callback */
                    r_canxl_call_callback(p_ctrl, p_arg);
                }

#else
                if (NULL != p_ctrl->p_callback)
                {
                    r_canxl_call_callback(p_ctrl, p_arg);
                }

                /* Due to VLAB cannot write back to the descriptor
                 * Clear by software */
                p_desc->dma_info_1 &= ~(CANXL_PRV_TXFQ_DESC_DMA_INFO_1_VALID_MASK);
#endif

                /* Calculate next position to read */
                txfq_read_index++;
                txfq_read_index = (txfq_read_index < txfq_size) ? txfq_read_index : 0U;
                p_txfq->pending--;

                /* Get next descriptor to read */
                p_desc = &(p_txfq_descs[txfq_read_index]);
            } while (((uint32_t) p_desc != p_xcan_reg->TX_FQ[fifo_num].ADD_PT) && (0U != p_txfq->pending)); /* PRQA S 0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Update position to read status */
            p_txfq->tail = txfq_read_index;

            /* Clear TXFQ sent flag */
            p_xcan_reg->TX_FQ_INT_STS = (uint32_t) fifo_num_bit << R_XCAN0_TX_FQ_INT_STS_SENT_Pos; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (0U != (p_xcan_reg->TX_FQ_INT_STS_b.UNVALID & fifo_num_bit))                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* This event occur when valid = 0 descriptor is fetched.
             * Which mean no pending message in TX FIFO Queue.
             *  */
            p_arg->event = CAN_EVENT_TX_FIFO_EMPTY;

            if (NULL != p_ctrl->p_callback)
            {
                r_canxl_call_callback(p_ctrl, p_arg);
            }

            /* Clear unvalid status bit */
            p_xcan_reg->TX_FQ_INT_STS = ((uint32_t) fifo_num_bit) << R_XCAN0_TX_FQ_INT_STS_UNVALID_Pos;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Clear status flags */
        p_xcan_reg->FUNC_CLR = (uint32_t) fifo_num_bit << R_XCAN0_FUNC_CLR_MH_TX_FQ0_IRQ_Pos;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        fifo_num             = r_canxl_get_bit_pos(p_xcan_reg->FUNC_RAW & CANXL_PRV_EVT_FUNC_MH_TX_FQ_MSK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Transmit Priority Queue functional event handler
 * @param[in]     p_ctrl     CANXL control
 * @param[in]     p_arg     callback argument
 **********************************************************************************************************************/
static void r_canxl_evt_txpq (canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg) /* PRQA S 3673 # Advisory R-8.13 */
{
    R_XCAN_Type     * p_xcan_reg = p_ctrl->p_xcan_reg;
    volatile uint32_t sts0_sent;
    volatile uint32_t sts1_unvalid;
    uint32_t          priority_num;
    uint32_t          combined_sts;

    sts0_sent     = p_xcan_reg->TX_PQ_INT_STS0_b.SENT;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    sts1_unvalid  = p_xcan_reg->TX_PQ_INT_STS1_b.UNVALID; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    combined_sts  = sts0_sent;
    combined_sts |= sts1_unvalid;

    priority_num = r_canxl_get_bit_pos(combined_sts & CANXL_PRV_EVT_FUNC_TX_PQ_ISR_MSK);
    canxl_tx_pq_desc_t const   * p_txpq_descs = (canxl_tx_pq_desc_t *) p_xcan_reg->TX_PQ_START_ADD;      /* PRQA S 0306,0329,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    canxl_tx_pq_desc_t const   * p_desc;
    canxl_extended_cfg_t const * p_extend    = (canxl_extended_cfg_t const *) (p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    const canxl_tx_pq_cfg_t    * p_tx_pq_cfg = &(p_extend->p_tx_cfg->tx_pq_cfg);
    while (priority_num < CANXL_TX_PRIORITY_QUEUE_NUM)
    {
        uint32_t priority_num_bit = ((uint32_t) 1U << priority_num);
        p_arg->buffer = (can_buffer_t) ((uint32_t) CAN_BUFFER_TYPE_TX_SINGLE | priority_num); /* PRQA S 0662,4342,4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */
        if (0U != (p_xcan_reg->TX_PQ_INT_STS0_b.SENT & priority_num_bit))                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Handle Transmit Complete event */
            p_arg->event = CAN_EVENT_TX_COMPLETE;

            p_desc = &p_txpq_descs[priority_num];

            /* Handle to get Transmitted label */
            p_arg->label = p_tx_pq_cfg->p_label[priority_num];

            canxl_tx_desc_sts_t sts =
                (canxl_tx_desc_sts_t) (p_desc->dma_info_1 & CANXL_PRV_TXPQ_DESC_DMA_INFO_1_STS_MASK); /* PRQA S 4342,4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */

            if ((NULL != p_ctrl->p_callback) && (CANXL_TX_DESCRIPTOR_STS_SENT_SUCCESS == sts))
            {
                /* Call user callback */
                r_canxl_call_callback(p_ctrl, p_arg);
            }

            /* Clear TXPQ sent flag */
            p_xcan_reg->TX_PQ_INT_STS0 |= priority_num_bit << R_XCAN0_TX_PQ_INT_STS0_SENT_Pos; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        sts0_sent     = p_xcan_reg->TX_PQ_INT_STS0_b.SENT;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        sts1_unvalid  = p_xcan_reg->TX_PQ_INT_STS1_b.UNVALID;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        combined_sts  = sts0_sent;
        combined_sts |= sts1_unvalid;
        priority_num  = r_canxl_get_bit_pos(combined_sts & CANXL_PRV_EVT_FUNC_TX_PQ_ISR_MSK);
    }

    /* Clear status flags */
    p_xcan_reg->FUNC_CLR = (uint32_t) R_XCAN0_FUNC_CLR_MH_TX_PQ_IRQ_Msk;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Receive FIFO Queue functional event handler
 * @param[in]     p_ctrl    CANXL control pointer
 * @param[in]     p_arg     callback argument
 *
 **********************************************************************************************************************/
static void r_canxl_evt_rxfq (canxl_instance_ctrl_t * p_ctrl, can_callback_args_t * p_arg)                   /* PRQA S 3673 # Advisory R-8.13 */
{
    R_XCAN_Type * p_xcan_reg = p_ctrl->p_xcan_reg;
    uint32_t      fifo_num   = r_canxl_get_bit_pos(p_xcan_reg->FUNC_RAW & CANXL_PRV_EVT_FUNC_MH_RX_FQ_MSK) - /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                               R_XCAN0_FUNC_RAW_MH_RX_FQ0_IRQ_Pos;

    /* Process RXFQ with RECEIVED flag only */
    while (fifo_num < CANXL_RX_FIFO_QUEUE_NUM)
    {
        uint8_t fifo_num_bit = (uint8_t) (1U << fifo_num);

        p_arg->buffer = (can_buffer_t) ((uint32_t) CAN_BUFFER_TYPE_RX_FIFO | fifo_num); /* PRQA S 0662,4342,4394 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, DP_MSR_R-10.8_UC1 */
        if (0U != (p_xcan_reg->RX_FQ_INT_STS_b.RECEIVED & fifo_num_bit))                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Handle Receive Complete event */
            p_arg->event = CAN_EVENT_RX_COMPLETE;

            /* Call user callback */
            r_canxl_call_callback(p_ctrl, p_arg);

            /* Clear RXFQ flag */
            p_xcan_reg->RX_FQ_INT_STS = fifo_num_bit;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Clear status flags */
        p_xcan_reg->FUNC_CLR = (uint32_t) fifo_num_bit << R_XCAN0_FUNC_CLR_MH_RX_FQ0_IRQ_Pos;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        fifo_num             = r_canxl_get_bit_pos(p_xcan_reg->FUNC_RAW & CANXL_PRV_EVT_FUNC_MH_RX_FQ_MSK) - /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                               R_XCAN0_FUNC_RAW_MH_RX_FQ0_IRQ_Pos;
    }
}

/*******************************************************************************************************************//**
 * Set value to target memory block using 4-bytes access.
 *
 * @param[out]    p_dest_addr       Pointer to destination address
 * @param[in]     value             Value to set.
 * @param[in]     bytes             Number of bytes to set
 **********************************************************************************************************************/
static void r_canxl_memset_word (void * p_dest_addr, uint32_t value, uint32_t bytes)
{
    volatile uint32_t * p_dest = (volatile uint32_t *) p_dest_addr; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t            index  = 0;
    while (index < bytes)
    {
        *p_dest = value;
        p_dest++;
        index += 4U;
    }
}

/*******************************************************************************************************************//**
 * Copy data to target memory using 4-bytes access.
 *
 * @param[out]    p_dest_addr       Pointer to destination address
 * @param[in]     p_src_addr        Pointer to source address
 * @param[in]     bytes             Number of bytes to copy
 **********************************************************************************************************************/
static void r_canxl_memcpy_word (void * p_dest_addr, const void * p_src_addr, uint32_t bytes)
{
    volatile uint32_t       * p_dest = (volatile uint32_t *) p_dest_addr;      /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t const * p_src  = (volatile uint32_t const *) p_src_addr; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t index = 0;
    while (index < bytes)
    {
        *p_dest = *p_src;
        p_dest++;
        p_src++;
        index += 4U;
    }
}

/*******************************************************************************************************************//**
 * Calculate CRC of the descriptor.
 *
 * @param[in]     p_descriptor     Pointer to descriptor
 **********************************************************************************************************************/
static uint16_t r_canxl_calc_desc_crc (uint32_t const * p_descriptor)
{
    uint8_t          ElementIndex;
    uint8_t          MaxElementIndex = 8U;
    uint8_t          BitIndex;
    uint8_t          LoopIndex;                   /* PRQA S 1710 # Advisory D-4.5 */
    uint8_t          TargetBit;
    uint16_t         Rem9Old;
    uint16_t         Rem9 = CANXL_PRV_CRC_MASK_9; // NOLINT(readability-magic-numbers)
    uint16_t         Poly = CANXL_PRV_CRC_POLY;   // NOLINT(readability-magic-numbers)
    uint32_t const * p_descriptor_calc_crc = p_descriptor;

    /* Loop all descriptor element */
    for (ElementIndex = 0U; ElementIndex < MaxElementIndex; ElementIndex++)
    {
        /* Loop all element bit */
        for (BitIndex = 32U; BitIndex >= 1U; BitIndex--) // NOLINT(readability-magic-numbers)
        {
            /* Save the current value */
            Rem9Old = Rem9;

            /* Right-shift current value */
            Rem9      = (uint16_t) (Rem9 << 1U);
            Rem9     &= CANXL_PRV_CRC_MASK_9;
            TargetBit = (uint8_t) (*(p_descriptor_calc_crc) >> (BitIndex - 1U)) & 1U;

            /* Check the value of current bit of element and update current value*/
            if (1U == TargetBit)
            {
                Rem9 |= 0x001U;               // NOLINT(readability-magic-numbers)
            }
            else
            {
                Rem9 &= 0x1FEU;               // NOLINT(readability-magic-numbers)
            }

            if (1U == ((Rem9Old >> 8U) & 1U)) // NOLINT(readability-magic-numbers)
            {
                /* XOR with poly */
                Rem9 = Rem9 ^ Poly;
            }
        }

        /* Move to next element */
        p_descriptor_calc_crc++;
    }

    /* Re-calculate the descriptor */
    for (LoopIndex = 0U; LoopIndex < 9U; LoopIndex++) /* PRQA S 1710 # Advisory D-4.5 */ // NOLINT(readability-magic-numbers)
    {
        Rem9Old = Rem9;
        Rem9    = (uint16_t) (Rem9 << 1UL);                                              // NOLINT(readability-magic-numbers)
        Rem9   &= 0x1FEU;                                                                // NOLINT(readability-magic-numbers)
        if (1U == ((Rem9Old >> 8U) & 1U))
        {
            Rem9 = Rem9 ^ Poly;
        }
    }

    return Rem9;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to CAN instance control block
 * @param[in]     p_args     Pointer to arguments on stack
 **********************************************************************************************************************/
static void r_canxl_call_callback (canxl_instance_ctrl_t const * p_ctrl, can_callback_args_t * p_args)
{
    can_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. */
    can_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;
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

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args_memory);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Safety ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void canxl_safety_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    canxl_instance_ctrl_t const * p_ctrl     = (canxl_instance_ctrl_t const *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type                 * p_xcan_reg = p_ctrl->p_xcan_reg;

    /*  Read safety event*/
    uint32_t event = p_xcan_reg->SAFETY_RAW;                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    (void) event;
    p_xcan_reg->SAFETY_CLR = UINT32_MAX;                                                                 /* PRQA S 0662,1281 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-7.2_UC1 */

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Functional ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void canxl_functional_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type               irq        = R_FSP_CurrentIrqGet();
    canxl_instance_ctrl_t * p_ctrl     = (canxl_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    R_XCAN_Type           * p_xcan_reg = p_ctrl->p_xcan_reg;

    can_callback_args_t args;

    /* Read Functional event */
    uint32_t event = p_xcan_reg->FUNC_RAW; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set common callback argument */
    (void) memset(&args, 0, sizeof(can_callback_args_t));
    args.channel   = p_ctrl->p_cfg->channel;
    args.p_context = p_ctrl->p_context;

    if (0U != (event & CANXL_PRV_EVT_FUNC_MH_TX_FQ_MSK))
    {
        /* Handle TXFQ Event */
        r_canxl_evt_txfq(p_ctrl, &args);
    }
    else if (0U != (event & R_XCAN0_FUNC_RAW_MH_TX_ABORT_IRQ_Msk))
    {
        /* Handle TX Abort event */
        args.event = CAN_EVENT_TX_ABORTED;
        r_canxl_call_callback(p_ctrl, &args);

        /* Clear TX Abort flag */
        p_xcan_reg->FUNC_CLR = (uint32_t) R_XCAN0_FUNC_RAW_MH_TX_ABORT_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if CANXL_CFG_USE_TX_FILTER
    else if (0U != (event & R_XCAN0_FUNC_RAW_MH_TX_FILTER_IRQ_Msk))
    {
        /* Handle TX Filter reject event */
        r_canxl_evt_tx_filter(p_ctrl, &args);
    }
#endif
    else if (0U != (event & CANXL_PRV_EVT_FUNC_MH_TX_PQ_MSK))
    {
        r_canxl_evt_txpq(p_ctrl, &args);
    }
    else if (0U != (event & CANXL_PRV_EVT_FUNC_MH_RX_FQ_MSK))
    {
        r_canxl_evt_rxfq(p_ctrl, &args);
    }
    else
    {
        /* Clear un-processed event */
        p_xcan_reg->FUNC_CLR = p_xcan_reg->FUNC_RAW; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Error ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void canxl_error_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type               irq        = R_FSP_CurrentIrqGet();
    canxl_instance_ctrl_t * p_ctrl     = (canxl_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */
    R_XCAN_Type           * p_xcan_reg = p_ctrl->p_xcan_reg;
    can_callback_args_t     args;

    /* Other HWIP specific error will be displayed in can_callback_args_t::error */
    args.event = CAN_EVENT_ERR_CHANNEL;

    /* Read and clear error event */
    args.error          = p_xcan_reg->ERR_RAW; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_xcan_reg->ERR_CLR = p_xcan_reg->ERR_RAW; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Call callback function */
    r_canxl_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
