/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rhsif.h"                   /* PRQA S 0380 # DP_MSR_D-1.1_C99 & DP_MSR_D-1.1_C11 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* PRQA S 0380 ++ # DP_MSR_D-1.1-C99_UC1 */
#define RHSIF_OPEN                             (0x52485349UL) ///< 'RHSIF' in ASCII
#define RHSIF_CLEAR_TX_ERROR                   (0x8018FF06UL) ///< Clear TX error
#define RHSIF_CLEAR_RX_ERROR                   (0x8018FF07UL) ///< Clear RX error

/* Clear RX ICLC status */
#define RHSIF_CLEAR_RX_ICLC                    (0x00010FFFUL) /* PRQA S 1534 # Advisory R-2.5 */
#define RHSIF_EVENT_CMD                        (0xC)          ///< Event command value
#define RHSIF_CST_RDY                          (1UL << 15)    ///< CST READY bit
#define RHSIF_TRANSMIT_CTYW                    (0x80UL)       ///< CMD trigger bit

/* Channel offset */
#define RHSIF_CHANNEL_OFFSET                   (0x80UL)       /* PRQA S 1534 # Advisory R-2.5 */

/* Window offset */
#define RHSIF_WINDOW_OFFSET                    (0x10UL)       /* PRQA S 1534 # Advisory R-2.5 */
#define RHSIF_INT_ENABLE                       (0x10101UL)    ///< Enable TX or RX interrupt
#define RHSIF_TX_INT_ERROR_ENABLE              (0x8018FF06UL) ///< Enable TX error interrupt
#define RHSIF_RX_INT_ERROR_ENABLE              (0x8018FF07UL) ///< Enable RX error interrupt
#define RHSIF_ICLC_INT_ENABLE                  (0x10FFFUL)    ///< Enable ICLC interrupt
#define RHSIF_WINDOW_DISABLE                   (0x3UL)        ///< Disable window

/* CST RAR bit */
#define RHSIF_CST_RAR                          (1UL << 0)     /* PRQA S 1534 # Advisory R-2.5 */

/* CSC AKRC bit */
#define RHSIF_CSC_AKRC                         (1UL << 1)     /* PRQA S 1534 # Advisory R-2.5 */
#define RHSIF_AEIE_ENABLE                      (0x3FF1FFFFUL) ///< Enable all AEIE interrupts
#define RHSIF_AKE                              (1UL << 2)     ///< ACK enable bit
#define RHSIF_TOE                              (1UL << 4)     ///< Timeout enable bit
#define RHSIF_IDE                              (1UL << 5)     ///< ID error enable bit
#define RHSIF_AOE                              (1UL << 7)     ///< Other error enable bit
#define RHSIF_BRE                              (1UL << 20)    ///< Bit rate error enable bit
#define RHSIF_CRE                              (1UL << 31)    ///< CRC error enable bit
#define RHSIF_ACK                              (1UL << 1)     ///< ACK bit
#define RHSIF_EVENT                            (1UL << 16)    ///< Event bit
#define RHSIF_READ_ANSWER                      (1UL << 0)     ///< Read answer bit
#define RHSIF_ICCR_READY                       (0UL)          ///< ICCR READY status
#define RHSIF_PLL_STANDBY                      (1UL)          ///< PLL in standby
#define RHSIF_PLL_ACTIVE                       (0UL)          ///< PLL active
#define RHSIF_FAST_MODE                        (1UL)          ///< Fast mode bit
#define RHSIF_SLOW_MODE                        (0UL)          ///< Slow mode bit
#define RHSIF_CLEAR_STATUS_MASK                (0xFFFFFFFFUL) ///< Clear status mask
#define RHSIF_CLEAR_STATUS_TX                  (0x00900035)   ///< Clear status mask
#define RHSIF_CLEAR_STATUS_RX                  (0x80B00000)   ///< Clear status mask
#define RHSIF_DISABLE_ALL_INT                  (0x00000000UL) ///< Disable all interrupts
#define RHSIF_MWS_ALIGNMENT_MASK               (0x00000003UL) ///< MWS alignment mask
#define RHSIF_MWS_MANDATORY_ONES_MASK          (0x0000007CUL) ///< MWS mandatory ones mask
#define RHSIF_BIT_POS_MSB                      (31UL)         ///< Bit position MSB
#define RHSIF_BIT_POS_SEARCH_LIMIT             (2UL)          ///< Bit position search limit
#define RHSIF_MWS_MIN_HIGHEST_BIT_INDEX        (7UL)          ///< MWS minimum highest bit index
#define RHSIF_MWS_FULL_MASK_NO_LOWER_BITS      (0xFFFFFFFCUL) ///< MWS full mask no lower bits
#define RHSIF_ENABLE_INT_CHANNEL               (0x801180B7UL) ///< Enable channel event interrupt
#define RHSIF_ENABLE_TX_RX                     (0x10001UL)    ///< Enable TX and RX in CMD
#define RHSIF_CMD_TX_EN                        (1UL << 0)
#define RHSIF_CMD_RX_EN                        (1UL << 16)
#define RHSIF_WIN_OFFSET                       (4UL)          ///< Window offset for MWS register
#define RHSIF_PLL_ACTIVE_DELAY                 (40UL)         ///< Delay time for PLL active in microseconds
#define RHSIF_TX_RX_DELAY                      (20UL)         ///< Delay time after TX/RX enable in microseconds
#define RHSIF_PPL_ICLC_DELAY                   (100UL)        ///< Delay time after PLL ICLC command in microseconds
#define RHSIF_STREAM_UNIT_SIZE_16              (16UL)         ///< Size of one stream data unit 16-byte mode
#define RHSIF_STREAM_UNIT_SIZE_32              (32UL)         ///< Size of one stream data unit 32-byte mode
#define RHSIF_STREAM_ENABLE                    (1UL)          ///< Enable stream mode
#define RHSIF_STREAM_DISABLE                   (0UL)          ///< Enable stream mode
#define RHSIF_STREAM_WRITE_INTERRUPT_ENABLE    (0x00900035UL) ///< Enable stream write interrupt
#define RHSIF_STREAM_READ_INTERRUPT_ENABLE     (0x80B00003UL) ///< Enable stream read interrupt
#define RHSIF_MWS_COUNT                        (26UL)         ///< Window count definition
#define RHSIF_STREAM_ALIGN_16_MASK             (0x0FU)        ///< 16 bytes alignment mask
#define RHSIF_STREAM_ALIGN_32_MASK             (0x1FU)        ///< 32 bytes alignment mask
#define RHSIF_CHANNEL2                         (2U)           ///< RSHIF channel 2
#define RHSIF_MWS_REG_128B                     (0x0000007CU)  ///< MWS register value for 128 Bytes window
#define RHSIF_MWS_REG_256B                     (0x000000FCU)  ///< MWS register value for 256 Bytes window
#define RHSIF_MWS_REG_512B                     (0x000001FCU)  ///< MWS register value for 512 Bytes window
#define RHSIF_MWS_REG_1KB                      (0x000003FCU)  ///< MWS register value for 1 KBytes window
#define RHSIF_MWS_REG_2KB                      (0x000007FCU)  ///< MWS register value for 2 KBytes window
#define RHSIF_MWS_REG_4KB                      (0x00000FFCU)  ///< MWS register value for 4 KBytes window
#define RHSIF_MWS_REG_8KB                      (0x00001FFCU)  ///< MWS register value for 8 KBytes window
#define RHSIF_MWS_REG_16KB                     (0x00003FFCU)  ///< MWS register value for 16 KBytes window
#define RHSIF_MWS_REG_32KB                     (0x00007FFCU)  ///< MWS register value for 32 KBytes window
#define RHSIF_MWS_REG_64KB                     (0x0000FFFCU)  ///< MWS register value for 64 KBytes window
#define RHSIF_MWS_REG_128KB                    (0x0001FFFCU)  ///< MWS register value for 128 KBytes window
#define RHSIF_MWS_REG_256KB                    (0x0003FFFCU)  ///< MWS register value for 256 KBytes window
#define RHSIF_MWS_REG_512KB                    (0x0007FFFCU)  ///< MWS register value for 512 KBytes window
#define RHSIF_MWS_REG_1MB                      (0x000FFFFCU)  ///< MWS register value for 1 MBytes window
#define RHSIF_MWS_REG_2MB                      (0x001FFFFCU)  ///< MWS register value for 2 MBytes window
#define RHSIF_MWS_REG_4MB                      (0x003FFFFCU)  ///< MWS register value for 4 MBytes window
#define RHSIF_MWS_REG_8MB                      (0x007FFFFCU)  ///< MWS register value for 8 MBytes window
#define RHSIF_MWS_REG_16MB                     (0x00FFFFFCU)  ///< MWS register value for 16 MBytes window
#define RHSIF_MWS_REG_32MB                     (0x01FFFFFCU)  ///< MWS register value for 32 MBytes window
#define RHSIF_MWS_REG_64MB                     (0x03FFFFFCU)  ///< MWS register value for 64 MBytes window
#define RHSIF_MWS_REG_128MB                    (0x07FFFFFCU)  ///< MWS register value for 128 MBytes window
#define RHSIF_MWS_REG_256MB                    (0x0FFFFFFCU)  ///< MWS register value for 256 MBytes window
#define RHSIF_MWS_REG_512MB                    (0x1FFFFFFCU)  ///< MWS register value for 512 MBytes window
#define RHSIF_MWS_REG_1GB                      (0x3FFFFFFCU)  ///< MWS register value for 1 GBytes window
#define RHSIF_MWS_REG_2GB                      (0x7FFFFFFCU)  ///< MWS register value for 2 GBytes window
#define RHSIF_MWS_REG_4GB                      (0xFFFFFFFCU)  ///< MWS register value for 4 GBytes window

/* PRQA S 0380 -- */ /* End of macro definitions */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_txi_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_tei_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_rxi_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_rei_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_iri_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_chi_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_str_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsif_esi_isr(void); /* PRQA S 3451, 3449 # DP_MSR_R-8.5_UC1 */

static void r_rhsif_call_callback(rhsif_instance_ctrl_t * const p_ctrl, rhsif_event_t const event);
static void r_rhsif_notify(rhsif_instance_ctrl_t * p_ctrl, uint32_t error_mask, rhsif_event_t event);
static void r_rhsif_stream_rx_handler(rhsif_instance_ctrl_t * p_ctrl);

/* Interrupt handlers */
static void r_rhsif_ack_write(rhsif_instance_ctrl_t * const p_ctrl);
static void r_rhsif_read_ack(rhsif_instance_ctrl_t * const p_ctrl);
static void r_rhsif_slave_iclc(rhsif_instance_ctrl_t * const p_ctrl);
static void r_rhsif_master_iclc(rhsif_instance_ctrl_t * const p_ctrl);

/* Internal helper functions */
static fsp_err_t r_rhsif_l1_config(rhsif_instance_ctrl_t * const p_ctrl, rhsif_cfg_t const * const p_cfg);
static fsp_err_t r_rhsif_l2_config(rhsif_instance_ctrl_t * const p_ctrl, rhsif_cfg_t const * const p_cfg);
static fsp_err_t r_rhsif_l2_set_window(rhsif_instance_ctrl_t * const p_ctrl);
static void      r_rhsif_hw_disable(rhsif_instance_ctrl_t * const p_ctrl);
static fsp_err_t r_rhsif_mwa_is_valid(uint32_t addr, uint32_t mwas);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* RHSIF Memory Window Size definitions */
static const uint32_t g_rhsif_mws_reg[RHSIF_MWS_COUNT] = /* PRQA S 3218 # Advisory R-8.9 */
{
    [RHSIF_MWS_SIZE_128B]  = RHSIF_MWS_REG_128B,
    [RHSIF_MWS_SIZE_256B]  = RHSIF_MWS_REG_256B,
    [RHSIF_MWS_SIZE_512B]  = RHSIF_MWS_REG_512B,
    [RHSIF_MWS_SIZE_1KB]   = RHSIF_MWS_REG_1KB,
    [RHSIF_MWS_SIZE_2KB]   = RHSIF_MWS_REG_2KB,
    [RHSIF_MWS_SIZE_4KB]   = RHSIF_MWS_REG_4KB,
    [RHSIF_MWS_SIZE_8KB]   = RHSIF_MWS_REG_8KB,
    [RHSIF_MWS_SIZE_16KB]  = RHSIF_MWS_REG_16KB,
    [RHSIF_MWS_SIZE_32KB]  = RHSIF_MWS_REG_32KB,
    [RHSIF_MWS_SIZE_64KB]  = RHSIF_MWS_REG_64KB,
    [RHSIF_MWS_SIZE_128KB] = RHSIF_MWS_REG_128KB,
    [RHSIF_MWS_SIZE_256KB] = RHSIF_MWS_REG_256KB,
    [RHSIF_MWS_SIZE_512KB] = RHSIF_MWS_REG_512KB,
    [RHSIF_MWS_SIZE_1MB]   = RHSIF_MWS_REG_1MB,
    [RHSIF_MWS_SIZE_2MB]   = RHSIF_MWS_REG_2MB,
    [RHSIF_MWS_SIZE_4MB]   = RHSIF_MWS_REG_4MB,
    [RHSIF_MWS_SIZE_8MB]   = RHSIF_MWS_REG_8MB,
    [RHSIF_MWS_SIZE_16MB]  = RHSIF_MWS_REG_16MB,
    [RHSIF_MWS_SIZE_32MB]  = RHSIF_MWS_REG_32MB,
    [RHSIF_MWS_SIZE_64MB]  = RHSIF_MWS_REG_64MB,
    [RHSIF_MWS_SIZE_128MB] = RHSIF_MWS_REG_128MB,
    [RHSIF_MWS_SIZE_256MB] = RHSIF_MWS_REG_256MB,
    [RHSIF_MWS_SIZE_512MB] = RHSIF_MWS_REG_512MB,
    [RHSIF_MWS_SIZE_1GB]   = RHSIF_MWS_REG_1GB,
    [RHSIF_MWS_SIZE_2GB]   = RHSIF_MWS_REG_2GB,
    [RHSIF_MWS_SIZE_4GB]   = RHSIF_MWS_REG_4GB
};

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* RHSIF Implementation of RHSIF device interface*/
/* PRQA S 1533 ++ */ /* Global API structure - used by consumer drivers outside this module scope */
const rhsif_api_t g_rhsif_on_rhsif =                      /* PRQA S 1502 # DP_MSR_R-2.8_UC1 */
{
    .open                 = R_RHSIF_Open,                 /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .selectSlaveSpeedMode = R_RHSIF_SelectSlaveSpeedMode, /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .slaveTxDisable       = R_RHSIF_SlaveTxDisable,       /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .testMode             = R_RHSIF_TestMode,             /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .write                = R_RHSIF_Write,                /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .read                 = R_RHSIF_Read,                 /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .streamWrite          = R_RHSIF_StreamWrite,          /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .streamRead           = R_RHSIF_StreamRead,           /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .eventCommand         = R_RHSIF_EventCommand,         /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .callbackSet          = R_RHSIF_CallbackSet,          /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .windowReconfig       = R_RHSIF_WindowReconfig,       /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
    .close                = R_RHSIF_Close                 /* PRQA S 3635 # DP_MSR_R-17.12_UC1 */
};

/* PRQA S 1533 -- */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/**********************************************************************************************************************
 * @addtogroup RHSIF
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configures the RHSIF driver based on the input configurations. Implements @ref rhsif_api_t::open
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid argument in configuration structure.
 * @retval  FSP_ERR_ALREADY_OPEN           Control block has already been opened or channel is being used by another
 *                                         instance. Call close() then open() to reconfigure.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_Open (rhsif_ctrl_t * const p_api_ctrl, rhsif_cfg_t const * const p_cfg) /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */

#if (RHSIF_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(NULL != p_ctrl);                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg);                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Initialize the internal state of the driver. */
    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->channel           = p_cfg->channel;
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->tx_busy           = false;
    p_ctrl->rx_busy           = false;
    p_ctrl->p_callback_memory = NULL;

    /* Initialize control block */
#if (BSP_FEATURE_RHSIF_UNIT_SUPPORTED > 1)
    p_ctrl->p_reg_l1 =
        (R_RHSIF0_L1_Type *) ((uintptr_t) R_RHSIF0_L1 +
                              (p_cfg->unit * ((uintptr_t) R_RHSIF1_L1 - (uintptr_t) R_RHSIF0_L1)));
    p_ctrl->p_reg_l2 =
        (R_RHSIF0_L2_Type *) ((uintptr_t) R_RHSIF0_L2 +
                              (p_cfg->unit * ((uintptr_t) R_RHSIF1_L2 - (uintptr_t) R_RHSIF0_L2)));
#else
    p_ctrl->p_reg_l1 = R_RHSIF0_L1;    /* PRQA S 0306 # DP_MSR_R-11.4_UC1 */
    p_ctrl->p_reg_l2 = R_RHSIF0_L2;    /* PRQA S 0306 # DP_MSR_R-11.4_UC1 */
#endif

    /* Configure L1 and L2 layers */
    FSP_ERROR_RETURN(r_rhsif_l1_config(p_ctrl, p_cfg) == FSP_SUCCESS, FSP_ERR_INVALID_ARGUMENT);

    if (FSP_SUCCESS != r_rhsif_l2_config(p_ctrl, p_cfg))
    {
        /* L1 interrupts are already enabled; undo them so a failed Open leaves no active IRQs or TX/RX enabled. */
        r_rhsif_hw_disable(p_ctrl);

        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Mark driver as open */
    p_ctrl->open = RHSIF_OPEN;         /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sends a built-in test ICLC command to the target device. Implements @ref rhsif_api_t::testMode
 *
 * This API issues a test-related ICLC command to the remote device, including enabling or disabling
 * test mode and enabling payload loopback. When the command transmission completes successfully,
 * the user callback is notified with RHSIF_EVENT_TX_COMPLETE.
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_UNSUPPORTED            The requested ICLC command is not supported in Slave mode.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid argument in configuration structure.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_TestMode (rhsif_ctrl_t * const p_api_ctrl, rhsif_iclc_cmd_t test_mode) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;               /* PRQA S 0316, 3678 # DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* PRQA S 0306 -- */

#if RHSIF_CFG_PARAM_CHECKING_ENABLE                                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl);                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((RHSIF_ICLC_CMD_TEST_MODE_ON == test_mode) ||
                     (RHSIF_ICLC_CMD_TEST_MODE_OFF == test_mode) ||
                     (RHSIF_ICLC_CMD_PING == test_mode) ||
                     (RHSIF_ICLC_CMD_PAYLOAD_LOOPBACK_ON == test_mode),                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* Test-mode ICLC commands require master operation and TX capability. */
    if ((RHSIF_MODE_SLAVE == p_extend->mode) || (RHSIF_TXRX_CTRL_RX == p_extend->txrx_ctrl))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Send ICLC command */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->ICCR = ((uint32_t) test_mode) | R_RHSIF0_L1_ICCR_ITRG_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sends an ICLC command to request the slave device to disable its transmitter. Implements @ref rhsif_api_t::slaveTxDisable
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_UNSUPPORTED            The requested ICLC command is not supported in Slave mode.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_SlaveTxDisable (rhsif_ctrl_t * const p_api_ctrl)                        /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                /* PRQA S 0316, 3678 # DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* PRQA S 0306 -- */

#if RHSIF_CFG_PARAM_CHECKING_ENABLE                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl);                                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* Require master operation and TX capability. */
    if ((RHSIF_MODE_SLAVE == p_extend->mode) || (RHSIF_TXRX_CTRL_RX == p_extend->txrx_ctrl))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Send ICLC command */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->ICCR = ((uint32_t) RHSIF_ICLC_CMD_SLAVE_TX_DISABLE) | R_RHSIF0_L1_ICCR_ITRG_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Master select ICLC Speed mode for Slave.
 * This function configures the RHSIF Slave to speed mode and also automatically configures the Master to speed mode.
 * The transition is performed at runtime by sending the appropriate ICLC command.
 * Implements @ref rhsif_api_t::selectSlaveSpeedMode
 *
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_UNSUPPORTED            The requested operation is not supported in Slave mode.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_SelectSlaveSpeedMode (rhsif_ctrl_t * const p_api_ctrl, rhsif_speed_select_t speed_select) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                                  /* PRQA S 0316, 3678 # DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* PRQA S 0306 -- */

#if RHSIF_CFG_PARAM_CHECKING_ENABLE                                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl);                                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);
#endif

    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend);                   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    if ((RHSIF_MODE_SLAVE == p_extend->mode) || (RHSIF_TXRX_CTRL_RX == p_extend->txrx_ctrl))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if (RHSIF_SPEED_SELECT_FAST == speed_select)
    {
        /* Enable slave TX  */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_SLAVE_TX_ENABLE | R_RHSIF0_L1_ICCR_ITRG_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        R_BSP_SoftwareDelay(RHSIF_TX_RX_DELAY, BSP_DELAY_UNITS_MICROSECONDS);                           /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

        /* Slave interface Start PLL */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_SLAVE_PLL_START | R_RHSIF0_L1_ICCR_ITRG_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        R_BSP_SoftwareDelay(RHSIF_PPL_ICLC_DELAY, BSP_DELAY_UNITS_MICROSECONDS);                        /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

        /* Enable Select Tx Fast Speed */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_TX_SPEED_FAST | R_RHSIF0_L1_ICCR_ITRG_Msk;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        R_BSP_SoftwareDelay(RHSIF_TX_RX_DELAY, BSP_DELAY_UNITS_MICROSECONDS);                           /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

        /* Enable Select Rx Fast Speed */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_RX_SPEED_FAST | R_RHSIF0_L1_ICCR_ITRG_Msk;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        R_BSP_SoftwareDelay(RHSIF_TX_RX_DELAY, BSP_DELAY_UNITS_MICROSECONDS);                           /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

        /* Activate PLL and Change master to Fastmode */
        p_ctrl->p_reg_l1->SPCR_b.TXSP = RHSIF_FAST_MODE;                                                /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.RXSP = RHSIF_FAST_MODE;                                                /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        R_BSP_SoftwareDelay(1, BSP_DELAY_UNITS_MICROSECONDS);                                           /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
        p_ctrl->p_reg_l1->PCR_b.PLLSTBY = RHSIF_PLL_ACTIVE;                                             /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        R_BSP_SoftwareDelay(RHSIF_PLL_ACTIVE_DELAY, BSP_DELAY_UNITS_MICROSECONDS);                      /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

        /* Sent Ping command to verify  */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_PING | R_RHSIF0_L1_ICCR_ITRG_Msk;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        return FSP_SUCCESS;
    }
    else if (RHSIF_SPEED_SELECT_SLOW == speed_select)
    {
        /* Enable slave TX  */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_SLAVE_TX_ENABLE | R_RHSIF0_L1_ICCR_ITRG_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        /* Enable Select Tx Low Speed */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_TX_SPEED_SLOW | R_RHSIF0_L1_ICCR_ITRG_Msk;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        /* Enable Select Rx Low Speed */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_RX_SPEED_SLOW | R_RHSIF0_L1_ICCR_ITRG_Msk;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        R_BSP_SoftwareDelay(RHSIF_TX_RX_DELAY, BSP_DELAY_UNITS_MICROSECONDS);                           /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

        /* Set Slow mode for Master */
        p_ctrl->p_reg_l1->SPCR_b.TXSP = RHSIF_SLOW_MODE;                                                /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.RXSP = RHSIF_SLOW_MODE;                                                /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

        /* Stop Slave interface PLL  */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_SLAVE_PLL_STOP | R_RHSIF0_L1_ICCR_ITRG_Msk;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        /* Set PLL to Standby */
        p_ctrl->p_reg_l1->PCR_b.PLLSTBY = RHSIF_PLL_STANDBY;                                            /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

        /* Sent Ping command to verify  */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->ICCR_b.ITRG, RHSIF_ICCR_READY);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->ICCR = (uint32_t) RHSIF_ICLC_CMD_PING | R_RHSIF0_L1_ICCR_ITRG_Msk;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        return FSP_SUCCESS;
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }
}

/*******************************************************************************************************************//**
 * Performs a write command operation on an target device.
 * Implements @ref rhsif_api_t::write
 *
 * @retval  FSP_SUCCESS                    Write operation started successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 * @retval  FSP_ERR_IN_USE                 The RHSIF bus is currently in use.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid write command.
 **********************************************************************************************************************/

fsp_err_t R_RHSIF_Write (rhsif_ctrl_t * const p_api_ctrl, rhsif_data_write_t * const data_write) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */
    fsp_err_t           err     = FSP_SUCCESS;
    volatile uint32_t * pCSC    = NULL;
    volatile uint32_t * pCWD    = NULL;
    volatile uint32_t * pCAR    = NULL;
    volatile uint32_t * pCCT    = NULL;
    volatile uint32_t * pCST    = NULL;                                        /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    uint8_t             channel = 0;

#if RHSIF_CFG_PARAM_CHECKING_ENABLE                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl);                                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != data_write);                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != data_write->tx_data);                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(0U != data_write->data_length);                                 /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((data_write->cct_cmd_write == RHSIF_CCT_CMD_WRITE_8BIT) ||
                     (data_write->cct_cmd_write == RHSIF_CCT_CMD_WRITE_16BIT) ||
                     (data_write->cct_cmd_write == RHSIF_CCT_CMD_WRITE_32BIT), /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* If bus is busy, return error */
    FSP_ERROR_RETURN((false == p_ctrl->tx_busy), FSP_ERR_IN_USE); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /*Map registers by channel*/
    /* PRQA S 0310 ++ */ /* Register address cast required for hardware access */
    volatile uint32_t * const csc[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CSC0, (volatile uint32_t *) &p_reg_l2->CSC1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CSC2, (volatile uint32_t *) &p_reg_l2->CSC3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cwd[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CWD0, (volatile uint32_t *) &p_reg_l2->CWD1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CWD2, (volatile uint32_t *) &p_reg_l2->CWD3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const car[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CAR0, (volatile uint32_t *) &p_reg_l2->CAR1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CAR2, (volatile uint32_t *) &p_reg_l2->CAR3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cct[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CCT0, (volatile uint32_t *) &p_reg_l2->CCT1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CCT2, (volatile uint32_t *) &p_reg_l2->CCT3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cst[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CST0, (volatile uint32_t *) &p_reg_l2->CST1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CST2, (volatile uint32_t *) &p_reg_l2->CST3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };

    /* PRQA S 0310 -- */
    pCSC = csc[channel];
    pCWD = cwd[channel];
    pCAR = car[channel];
    pCCT = cct[channel];
    pCST = cst[channel];

    /* Set write parameters */
    p_ctrl->tx_busy       = true;
    p_ctrl->buffer        = data_write->tx_data;
    p_ctrl->length        = data_write->data_length;
    p_ctrl->index         = 0;
    p_ctrl->base_addr     = data_write->tx_address;
    p_ctrl->cct_cmd_write = data_write->cct_cmd_write;
    p_ctrl->step          = data_write->offset;

    /* Wait for the initiator ready */
    FSP_HARDWARE_REGISTER_WAIT(*pCST & RHSIF_CST_RDY, RHSIF_CST_RDY);

    /* Clear All Window Status */
    *pCSC = RHSIF_CLEAR_STATUS_MASK;   /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    /* Set data, address and command */
    *pCAR = p_ctrl->base_addr;

    if (p_ctrl->cct_cmd_write == RHSIF_CCT_CMD_WRITE_8BIT)
    {
        *pCWD = ((uint8_t *) p_ctrl->buffer)[p_ctrl->index];     /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else if (p_ctrl->cct_cmd_write == RHSIF_CCT_CMD_WRITE_16BIT)
    {
        *pCWD = ((uint16_t *) p_ctrl->buffer)[p_ctrl->index];    /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else if (p_ctrl->cct_cmd_write == RHSIF_CCT_CMD_WRITE_32BIT) /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */
    {
        *pCWD = ((uint32_t *) p_ctrl->buffer)[p_ctrl->index];    /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }

    /* Set command to transmit with write command */
    *pCCT = RHSIF_TRANSMIT_CTYW | p_ctrl->cct_cmd_write;         /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Performs a read command operation on an target device.
 * Implements @ref rhsif_api_t::read
 *
 * @retval  FSP_SUCCESS                    Read operation started successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 * @retval  FSP_ERR_IN_USE                 The RHSIF bus is currently in use.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_Read (rhsif_ctrl_t * const p_api_ctrl, rhsif_data_read_t * const data_read) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                    /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */
    volatile uint32_t * pCSC    = NULL;
    volatile uint32_t * pCAR    = NULL;
    volatile uint32_t * pCCT    = NULL;
    volatile uint32_t * pCST    = NULL; /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    uint8_t             channel = 0;

#if RHSIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != data_read);
    FSP_ASSERT(NULL != data_read->rx_data);
    FSP_ASSERT(0U != data_read->data_length);                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    /* If bus is busy, return error */ /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((false == p_ctrl->rx_busy), FSP_ERR_IN_USE);

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2; /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    /*Map registers by channel*/
    /* PRQA S 0310 ++ */ /* Register address cast required for hardware access */
    volatile uint32_t * const csc[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CSC0, (volatile uint32_t *) &p_reg_l2->CSC1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CSC2, (volatile uint32_t *) &p_reg_l2->CSC3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const car[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CAR0, (volatile uint32_t *) &p_reg_l2->CAR1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CAR2, (volatile uint32_t *) &p_reg_l2->CAR3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cct[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CCT0, (volatile uint32_t *) &p_reg_l2->CCT1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CCT2, (volatile uint32_t *) &p_reg_l2->CCT3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cst[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CST0, (volatile uint32_t *) &p_reg_l2->CST1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CST2, (volatile uint32_t *) &p_reg_l2->CST3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };

    /* PRQA S 0310 -- */
    pCSC = csc[channel];
    pCAR = car[channel];
    pCCT = cct[channel];
    pCST = cst[channel];

    /* Set read parameters */
    p_ctrl->rx_busy      = true;
    p_ctrl->buffer       = data_read->rx_data;
    p_ctrl->length       = data_read->data_length;
    p_ctrl->index        = 0;
    p_ctrl->base_addr    = data_read->rx_address;
    p_ctrl->cct_cmd_read = data_read->cct_cmd_read;
    p_ctrl->step         = data_read->offset;

    /* Wait for the initiator ready */
    FSP_HARDWARE_REGISTER_WAIT(*pCST & RHSIF_CST_RDY, RHSIF_CST_RDY);

    /* Clear All Window Status */
    *pCSC = RHSIF_CLEAR_STATUS_MASK;   /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    /* Set data, address and command */
    *pCAR = p_ctrl->base_addr;

    /* Set command to transmit with read command */
    *pCCT = RHSIF_TRANSMIT_CTYW | p_ctrl->cct_cmd_read; /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Receive stream data from target address via RHSIF DMA. Implements @ref rhsif_api_t::streamRead
 *
 * @retval  FSP_SUCCESS                    Stream read started successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 * @retval  FSP_ERR_IN_USE                 The RHSIF stream RX is currently in use.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid channel or data length alignment.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_StreamRead (rhsif_ctrl_t * const p_api_ctrl, rhsif_stream_data_read_t * const p_stream_read) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                                     /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */

    uint32_t num_unit = 0;

#if RHSIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_stream_read);
    FSP_ASSERT(NULL != p_stream_read->rx_data);
    FSP_ASSERT(0U != p_stream_read->data_length);                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((RHSIF_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((RHSIF_CHANNEL2 == p_ctrl->p_cfg->channel), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Pointer to RHSIF L2 register block */
    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend);   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */
    R_RHSIF0_L2_Type     * p_reg_l2;
    p_reg_l2 = p_ctrl->p_reg_l2;

    /* Checking SRDE */
    FSP_ERROR_RETURN((0U == (p_reg_l2->SRCT & R_RHSIF0_L2_SRCT_SRDE_Msk)), FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /* Cache state */
    p_ctrl->buffer    = p_stream_read->rx_data;                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    p_ctrl->length    = p_stream_read->data_length;
    p_ctrl->base_addr = p_stream_read->rx_address;

    /* Checking stream data buffer */
    if (RHSIF_TRANSFER_BIT_128 == p_extend->stream_bit)
    {
        FSP_ERROR_RETURN(((p_ctrl->length) & RHSIF_STREAM_ALIGN_16_MASK) == 0U, FSP_ERR_INVALID_ARGUMENT);
    }
    else
    {
        FSP_ERROR_RETURN(((p_ctrl->length) & RHSIF_STREAM_ALIGN_32_MASK) == 0U, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    }

    /* Clear previous RX stream status */
    p_reg_l2->SRSC = RHSIF_CLEAR_STATUS_RX;                                                                /* PRQA S 1281, 0662 # DP_MSR_R-7.2_UC1, DP_MSR_D-1.1_UC1 */

    /* Stream interrupts enable */
    p_reg_l2->SRIE = RHSIF_STREAM_READ_INTERRUPT_ENABLE;                                                   /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /* Store stream read data */
    p_reg_l2->SRDA = (p_reg_l2->SRDA & ~R_RHSIF0_L2_SRDA_SRDA_Msk) |                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
                     (((p_ctrl->base_addr >> R_RHSIF0_L2_SRDA_SRDA_Pos) << R_RHSIF0_L2_SRDA_SRDA_Pos) &
                      R_RHSIF0_L2_SRDA_SRDA_Msk);

    /* Store destination area size (SRDS = size - 1) and trigger byte count, both in 16-byte units */
    num_unit       = p_ctrl->length / RHSIF_STREAM_UNIT_SIZE_16;
    p_reg_l2->SRDS = (p_reg_l2->SRDS & ~R_RHSIF0_L2_SRDS_SRDS_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
                     (((num_unit - 1U) << R_RHSIF0_L2_SRDS_SRDS_Pos) & R_RHSIF0_L2_SRDS_SRDS_Msk);
    p_reg_l2->SRBC = (p_reg_l2->SRBC & ~R_RHSIF0_L2_SRBC_SRBC_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
                     (((num_unit) << R_RHSIF0_L2_SRBC_SRBC_Pos) & R_RHSIF0_L2_SRBC_SRBC_Msk);

    /* Enable RX DMA */
    p_reg_l2->SRCT_b.SRDE = RHSIF_STREAM_ENABLE;                     /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Send stream data to target address via RHSIF DMAC. Implements @ref rhsif_api_t::streamWrite
 *
 * @retval  FSP_SUCCESS                    Stream write started successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 * @retval  FSP_ERR_IN_USE                 The RHSIF stream TX is currently in use.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid channel or data length alignment.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_StreamWrite (rhsif_ctrl_t * const p_api_ctrl, rhsif_stream_data_write_t * const p_stream_write) /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl;                                        /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */

#if RHSIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_stream_write);
    FSP_ASSERT(NULL != p_stream_write->tx_data);
    FSP_ASSERT(0U != p_stream_write->data_length);                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((RHSIF_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((RHSIF_CHANNEL2 == p_ctrl->p_cfg->channel), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Pointer to RHSIF L2 register block */
    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend);   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */
    R_RHSIF0_L2_Type     * p_reg_l2 = p_ctrl->p_reg_l2;

    /* Checking write interrupt is enabled */
    FSP_ERROR_RETURN((0U == (p_reg_l2->STCT & R_RHSIF0_L2_STCT_STDE_Msk)), FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /* Cache state */
    p_ctrl->length    = p_stream_write->data_length;                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    p_ctrl->base_addr = p_stream_write->tx_address;

    /* Validate data 16 or 32 bytes */
    if (RHSIF_TRANSFER_BIT_128 == p_extend->stream_bit)                                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    {
        FSP_ERROR_RETURN(((p_ctrl->length) & RHSIF_STREAM_ALIGN_16_MASK) == 0U, FSP_ERR_INVALID_ARGUMENT);
    }
    else
    {
        FSP_ERROR_RETURN(((p_ctrl->length) & RHSIF_STREAM_ALIGN_32_MASK) == 0U, FSP_ERR_INVALID_ARGUMENT);
    }

    /* Clear stream status */
    p_reg_l2->STSC = RHSIF_CLEAR_STATUS_TX;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /* Enable desired interrupts */
    p_reg_l2->STIE = RHSIF_STREAM_WRITE_INTERRUPT_ENABLE;            /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /* Store stream write data */
    p_reg_l2->STSA = (p_reg_l2->STSA & ~R_RHSIF0_L2_STSA_STSA_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
                     (((((uint32_t) (uintptr_t) p_stream_write->tx_data) >> R_RHSIF0_L2_STSA_STSA_Pos) <<
                       R_RHSIF0_L2_STSA_STSA_Pos) & R_RHSIF0_L2_STSA_STSA_Msk);

    /* Store stream write counter */
    p_reg_l2->STBC = (p_reg_l2->STBC & ~R_RHSIF0_L2_STBC_STBC_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
                     (((p_ctrl->length >> R_RHSIF0_L2_STBC_STBC_Pos) << R_RHSIF0_L2_STBC_STBC_Pos) &
                      R_RHSIF0_L2_STBC_STBC_Msk);

    /* Start internal DMAC */
    p_reg_l2->STCT = RHSIF_STREAM_ENABLE; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Performs a Event command to the target device. Implements @ref rhsif_api_t::eventCommand
 *
 * The caller will be notified when the operation has completed (successfully) by an
 * RHSIF_EVENT_TX_COMPLETE in the callback.
 *
 * @retval  FSP_SUCCESS                    Event command sent successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to RHSIF control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN               The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_EventCommand (rhsif_ctrl_t * const p_api_ctrl)           /* PRQA S 3673, 1505 # DP_MSR_R-8.13_UC1, DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* PRQA S 0306 -- */
    volatile uint32_t * pCSC    = NULL;
    volatile uint32_t * pCCT    = NULL;
    volatile uint32_t * pCST    = NULL; /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    uint8_t             channel = 0;

#if RHSIF_CFG_PARAM_CHECKING_ENABLE     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_ctrl);         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /* Map registers by channel */
    /* PRQA S 0310 ++ */ /* Register address cast required for hardware access */
    volatile uint32_t * const csc[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CSC0, (volatile uint32_t *) &p_reg_l2->CSC1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CSC2, (volatile uint32_t *) &p_reg_l2->CSC3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cct[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CCT0, (volatile uint32_t *) &p_reg_l2->CCT1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CCT2, (volatile uint32_t *) &p_reg_l2->CCT3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cst[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CST0, (volatile uint32_t *) &p_reg_l2->CST1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CST2, (volatile uint32_t *) &p_reg_l2->CST3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };

    /* PRQA S 0310 -- */

    pCSC = csc[channel];
    pCCT = cct[channel];
    pCST = cst[channel];

    /* Wait for the initiator ready */
    FSP_HARDWARE_REGISTER_WAIT(*pCST & RHSIF_CST_RDY, RHSIF_CST_RDY);

    /* Clear All Window Status */
    *pCSC = RHSIF_CLEAR_STATUS_MASK;               /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    /* Set command to transmit with event command */
    *pCCT = RHSIF_TRANSMIT_CTYW | RHSIF_EVENT_CMD; /* PRQA S 4542, 1841, 4522 # DP_MSR_R-10.1_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 * Implements rhsif_api_t::callbackSet
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_CallbackSet (rhsif_ctrl_t * const          p_api_ctrl,                           /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
                               void (                      * p_callback)(rhsif_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                               void                        * p_context,
                               rhsif_callback_args_t * const p_callback_memory)
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */

#if RHSIF_CFG_PARAM_CHECKING_ENABLE                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(p_ctrl);                                                    /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ASSERT(p_callback);                                                /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the RHSIF driver. Implements @ref rhsif_api_t::close
 *
 * @retval  FSP_SUCCESS             Channel was closed successfully.
 * @retval  FSP_ERR_ASSERTION       p_api_ctrl is NULL.
 * @retval  FSP_ERR_NOT_OPEN        Handle is not initialized.  Call R_RHSIF_Open to initialize the control block.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_Close (rhsif_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
{
    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */

#if (RHSIF_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    r_rhsif_hw_disable(p_ctrl);

    /* The device is now considered closed */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disables TX/RX and the RHSIF interrupts. Used by Close and by the Open error path.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 **********************************************************************************************************************/
static void r_rhsif_hw_disable (rhsif_instance_ctrl_t * const p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    volatile uint32_t * pCIE    = NULL;
    uint8_t             channel = 0;

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /*Map registers by channel*/
    /* PRQA S 0310 ++ */ /* Register address cast required for hardware access */
    volatile uint32_t * const cie[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CIE0, (volatile uint32_t *) &p_reg_l2->CIE1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CIE2, (volatile uint32_t *) &p_reg_l2->CIE3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };

    /* PRQA S 0310 -- */
    pCIE = cie[channel];

    /*
     *  Disable TxD and RxD
     */
    p_ctrl->p_reg_l1->TXRXCR = 0UL;                    /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /*
     * Disable the RHSIF interrupt sources of L1 and L2 .
     * See the hardware user's manual for detailed bit definitions and interrupt factors.
     */
    p_ctrl->p_reg_l2->AEIE = RHSIF_DISABLE_ALL_INT;    /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    *pCIE = RHSIF_DISABLE_ALL_INT;                     /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    p_ctrl->p_reg_l1->TXCMPIE = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->RXCMPIE = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->TXERRIE = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->RXERRIE = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->RXICIE  = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l2->SRIE    = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l2->STIE    = RHSIF_DISABLE_ALL_INT; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /* TXRXCR was cleared above, so disable all TX/RX IRQs unconditionally. */
    R_BSP_IrqDisable(p_ctrl->p_cfg->txi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->tei_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->rxi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->iri_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->rei_irq);

    R_BSP_IrqDisable(p_ctrl->p_cfg->esi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->chi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->str_irq);
}

/*******************************************************************************************************************//**
 * Reconfigure the window setting for RHSIF driver. Implements @ref rhsif_api_t::windowReconfig
 *
 * @retval  FSP_SUCCESS                    Window reconfigured successfully.
 * @retval  FSP_ERR_ASSERTION              p_api_ctrl is NULL, or window ID, size or permission is out of range.
 * @retval  FSP_ERR_NOT_OPEN               Handle is not initialized. Call R_RHSIF_Open to initialize the control block.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid window address or size configuration.
 **********************************************************************************************************************/
fsp_err_t R_RHSIF_WindowReconfig (rhsif_ctrl_t * const p_api_ctrl, /* PRQA S 1505 # DP_MSR_R-8.7_UC1 */
                                  rhsif_window_id_t    window_id,
                                  uint32_t             start_address,
                                  rhsif_mws_size_t     window_size,
                                  rhsif_window_perm_t  window_permission)
{
    fsp_err_t           err     = FSP_SUCCESS;
    volatile uint32_t * pCMD    = NULL;
    uint8_t             channel = 0;

    /* PRQA S 0306 ++ */ /* void pointer cast required by API interface */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* PRQA S 0306 -- */

#if (RHSIF_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(NULL != p_ctrl);                                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(RHSIF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(window_id <= RHSIF_WINDOW_ID_D);
    FSP_ASSERT(window_size <= RHSIF_MWS_SIZE_4GB);
    FSP_ASSERT(window_permission <= RHSIF_WINDOW_PERM_RW);
    FSP_ASSERT(0U != g_rhsif_mws_reg[window_size]);
#endif

    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* Update runtime window configuration */
    p_extend->window_cfg->window_id   = window_id;
    p_extend->window_cfg->start_addr  = start_address;
    p_extend->window_cfg->mws_size    = window_size;
    p_extend->window_cfg->window_perm = window_permission;
    channel = p_ctrl->p_cfg->channel;

    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /* PRQA S 0310 ++ */ /* Register address cast required for hardware access */
    volatile uint32_t * const cmd[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CMD0, (volatile uint32_t *) &p_reg_l2->CMD1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CMD2, (volatile uint32_t *) &p_reg_l2->CMD3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };

    /* PRQA S 0310 -- */
    pCMD = cmd[channel];

    /* Disable transmission and reception command */
    *pCMD &= ~(RHSIF_CMD_TX_EN | RHSIF_CMD_RX_EN);

    /* Apply configuration to L2 registers */
    err = r_rhsif_l2_set_window(p_ctrl); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Enable transmission and reception command */
    *pCMD = RHSIF_ENABLE_TX_RX;          /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Configures the RHSIF L1 registers based on the input configurations.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 * @param[in]  p_cfg      Pointer to RHSIF  configuration structure.
 *
 * @retval  FSP_SUCCESS                    Configuration successful.
 **********************************************************************************************************************/
static fsp_err_t r_rhsif_l1_config (rhsif_instance_ctrl_t * const p_ctrl, rhsif_cfg_t const * const p_cfg)
{
    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_cfg->p_extend);   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* Set PLL to Standby*/
    p_ctrl->p_reg_l1->PCR_b.PLLSTBY = RHSIF_PLL_STANDBY;                            /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /* Wait for PLL to be Standby*/
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_l1->PCR_b.PLLSTBY, RHSIF_PLL_STANDBY); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /* Master / slave selection */
    p_ctrl->p_reg_l1->MDCR_b.MST = p_extend->mode;                                  /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /* Set clock  */
    p_ctrl->p_reg_l1->MDCR |= p_extend->clksel;                                     /* PRQA S 4522, 0662 # DP_MSR_R-10.1_UC1, DP_MSR_D-1.1_UC1 */

    /* Flow control setting */
    p_ctrl->p_reg_l1->MDCR_b.CTSEN = p_extend->flow_ctrl;                           /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /* RxD and TxD enable setting */
    p_ctrl->p_reg_l1->TXRXCR = p_extend->txrx_ctrl;                                 /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    /*
     * Enable the primary RHSIF interrupt sources .
     * See the hardware user's manual for detailed bit definitions and interrupt factors.
     * Set valid interrupt contexts and user provided priority. Enable the interrupts at the NVIC
     */
    if (0UL != (p_ctrl->p_reg_l1->TXRXCR & RHSIF_TXRX_CTRL_TX))                     /* PRQA S 4522, 0662 # DP_MSR_R-10.1_UC1, DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->TXCMPIE = RHSIF_INT_ENABLE;                               /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->TXERRIE = RHSIF_TX_INT_ERROR_ENABLE;                      /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        R_BSP_IrqCfgEnable(p_cfg->txi_irq, p_cfg->txi_ipl, p_ctrl);
    }

    if (0UL != (p_ctrl->p_reg_l1->TXRXCR & RHSIF_TXRX_CTRL_RX))                     /* PRQA S 4522, 0662 # DP_MSR_R-10.1_UC1, DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXCMPIE = RHSIF_INT_ENABLE;                               /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->RXERRIE = RHSIF_RX_INT_ERROR_ENABLE;                      /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->RXICIE  = RHSIF_ICLC_INT_ENABLE;                          /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        R_BSP_IrqCfgEnable(p_cfg->iri_irq, p_cfg->iri_ipl, p_ctrl);
        R_BSP_IrqCfgEnable(p_cfg->rxi_irq, p_cfg->rxi_ipl, p_ctrl);
    }

    /* Configure error interrupts */
    R_BSP_IrqCfgEnable(p_cfg->tei_irq, p_cfg->tei_ipl, p_ctrl);
    R_BSP_IrqCfgEnable(p_cfg->rei_irq, p_cfg->rei_ipl, p_ctrl);
    R_BSP_IrqCfgEnable(p_cfg->esi_irq, p_cfg->esi_ipl, p_ctrl);
    R_BSP_IrqCfgEnable(p_cfg->str_irq, p_cfg->str_ipl, p_ctrl);

    /* Configure channel interrupt */
    R_BSP_IrqCfgEnable(p_cfg->chi_irq, p_cfg->chi_ipl, p_ctrl);

    /* Configure speed mode and baud rate */
    p_ctrl->p_reg_l1->SPCR_b.FMBR = p_extend->txrx_speed_mode->baud; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    if (RHSIF_SPEED_MODE_SLOW == p_extend->txrx_speed_mode->speed_mode)
    {
        p_ctrl->p_reg_l1->SPCR_b.TXSP = RHSIF_SLOW_MODE;             /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.RXSP = RHSIF_SLOW_MODE;             /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    if (RHSIF_SPEED_MODE_FAST == p_extend->txrx_speed_mode->speed_mode)
    {
        p_ctrl->p_reg_l1->SPCR_b.TXSP = RHSIF_FAST_MODE;                           /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.RXSP = RHSIF_FAST_MODE;                           /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

        /* Activate PLL */
        p_ctrl->p_reg_l1->PCR = RHSIF_PLL_ACTIVE;                                  /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        R_BSP_SoftwareDelay(RHSIF_PLL_ACTIVE_DELAY, BSP_DELAY_UNITS_MICROSECONDS); /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Configures the RHSIF L2 registers based on the input configurations.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 * @param[in]  p_cfg      Pointer to RHSIF specific configuration structure.
 *
 * @retval  FSP_SUCCESS                    Configuration successful.
 * @retval  FSP_ERR_ASSERTION              A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid argument in configuration structure.
 **********************************************************************************************************************/
static fsp_err_t r_rhsif_l2_config (rhsif_instance_ctrl_t * const p_ctrl, rhsif_cfg_t const * const p_cfg)
{
    fsp_err_t              err;
    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    volatile uint32_t * pCMD    = NULL;
    volatile uint32_t * pCIE    = NULL;
    uint8_t             channel = 0;

#if (RHSIF_CFG_PARAM_CHECKING_ENABLE)  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(0U != p_extend->reply_time->counter);
#endif

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /*Map registers by channel*/
    /* PRQA S 0310 ++ */ /* Register address cast required for hardware access */
    volatile uint32_t * const cie[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CIE0, (volatile uint32_t *) &p_reg_l2->CIE1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CIE2, (volatile uint32_t *) &p_reg_l2->CIE3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cmd[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CMD0, (volatile uint32_t *) &p_reg_l2->CMD1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CMD2, (volatile uint32_t *) &p_reg_l2->CMD3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };

    /* PRQA S 0310 -- */
    pCIE = cie[channel];
    pCMD = cmd[channel];

    /* Module Reply Timeout Time Register*/
    p_ctrl->p_reg_l2->MRT_b.RCNT = p_extend->reply_time->counter;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l2->MRT_b.RSCL = p_extend->reply_time->reply_clock_scale; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    if (RHSIF_CHANNEL2 == channel)
    {
        /* Setting for streamming data */
        if (RHSIF_TRANSFER_BIT_128 == p_extend->stream_bit)
        {
            /* Setting stream bit data */
            p_reg_l2->STMD_b.STPS = RHSIF_TRANSFER_BIT_128; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
            p_reg_l2->SRMD_b.SRPS = RHSIF_TRANSFER_BIT_128; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        }
        else
        {
            /* Setting stream bit data */
            p_reg_l2->STMD_b.STPS = RHSIF_TRANSFER_BIT_256; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
            p_reg_l2->SRMD_b.SRPS = RHSIF_TRANSFER_BIT_256; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        }
    }

    err = r_rhsif_l2_set_window(p_ctrl);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Enable transmission and reception command */
    *pCMD = RHSIF_ENABLE_TX_RX;                             /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    /* Enable interrupt for channel  */
    *pCIE = RHSIF_ENABLE_INT_CHANNEL;                       /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    /* Enable authentical error interrupt */
    p_ctrl->p_reg_l2->AEIE = RHSIF_AEIE_ENABLE;             /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Sets the RHSIF L2 memory window based on the input configurations.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 *
 * @retval  FSP_SUCCESS                    Configuration successful.
 * @retval  FSP_ERR_ASSERTION              A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid argument in configuration structure.
 **********************************************************************************************************************/
static fsp_err_t r_rhsif_l2_set_window (rhsif_instance_ctrl_t * const p_ctrl)             /* PRQA S 3673 # DP_MSR_R-8.13_UC1 */
{
    fsp_err_t              err;
    rhsif_extended_cfg_t * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */
    volatile uint32_t    * pMWA     = NULL;
    volatile uint32_t    * pMWS     = NULL;
    uint32_t               rewe_mask;
    uint32_t               mct;
    uint32_t               reg_val_mws;

#if (RHSIF_CFG_PARAM_CHECKING_ENABLE)         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_extend->window_cfg); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(p_extend->window_cfg->window_id <= RHSIF_WINDOW_ID_D, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_extend->window_cfg->mws_size <= RHSIF_MWS_SIZE_4GB, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_extend->window_cfg->window_perm <= RHSIF_WINDOW_PERM_RW, FSP_ERR_INVALID_ARGUMENT);
    FSP_ASSERT(0U != g_rhsif_mws_reg[p_extend->window_cfg->mws_size]);
#endif

    /* Validate MWA and MWS */
    reg_val_mws = g_rhsif_mws_reg[p_extend->window_cfg->mws_size];
    err         = r_rhsif_mwa_is_valid(p_extend->window_cfg->start_addr, reg_val_mws); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Map registers by window */
    if (p_extend->window_cfg->window_id == RHSIF_WINDOW_ID_A)
    {
        pMWA =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWAA); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
        pMWS =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWAS); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
    }
    else if (p_extend->window_cfg->window_id == RHSIF_WINDOW_ID_B)
    {
        pMWA =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWBA); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
        pMWS =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWBS); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
    }
    else if (p_extend->window_cfg->window_id == RHSIF_WINDOW_ID_C)
    {
        pMWA =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWCA); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
        pMWS =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWCS); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
    }
    else
    {
        pMWA =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWDA); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
        pMWS =
            (volatile uint32_t *) ((volatile uint8_t *) &p_ctrl->p_reg_l2->MWDS); /* PRQA S 0310, 3305, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    /* Disable RE/WE before programming MWS/MWA (required by HW) */
    rewe_mask             = RHSIF_WINDOW_DISABLE << (((uint32_t) p_extend->window_cfg->window_id) * RHSIF_WIN_OFFSET);
    mct                   = p_ctrl->p_reg_l2->MCT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    mct                  &= ~rewe_mask;
    p_ctrl->p_reg_l2->MCT = mct;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /* Program in order: Size -> Address */
    *pMWS = reg_val_mws;
    *pMWA = p_extend->window_cfg->start_addr;

    /* Mask 2-bit permission of window */
    uint32_t shift    = ((uint32_t) p_extend->window_cfg->window_id) * RHSIF_WIN_OFFSET;
    uint32_t mct_mask = (RHSIF_WINDOW_DISABLE << shift);

    /* Set permission for window selection */
    p_ctrl->p_reg_l2->MCT = (p_ctrl->p_reg_l2->MCT & ~mct_mask) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
                            (((uint32_t) p_extend->window_cfg->window_perm) << shift);

    return err;
}

/*******************************************************************************************************************//**
 * Validates the RHSIF L2 memory window address and size.
 *
 * @param[in]  addr      Start address of the memory window.
 * @param[in]  mws       Memory window size mask.
 *
 * @retval  FSP_SUCCESS                    Configuration successful.
 * @retval  FSP_ERR_INVALID_ARGUMENT       Invalid argument in configuration structure.
 **********************************************************************************************************************/
static fsp_err_t r_rhsif_mwa_is_valid (uint32_t addr, uint32_t mws) /* PRQA S 1330 # DP_MSR_R-8.3_UC1 */
{
    uint8_t  highest_bit_index = 0U;
    uint8_t  bit_pos;
    uint32_t must_be_ones;

    /* [1:0] must be 0 AND [6:2] must be 1 */
    if ((mws & RHSIF_MWS_ALIGNMENT_MASK) || /* PRQA S 4558 # DP_MSR_R-10.1_UC1 */
        ((mws & RHSIF_MWS_MANDATORY_ONES_MASK) != RHSIF_MWS_MANDATORY_ONES_MASK))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Find the highest set bit (highest_bit_index) in [31:2] */
    for (bit_pos = RHSIF_BIT_POS_MSB; bit_pos >= RHSIF_BIT_POS_SEARCH_LIMIT; --bit_pos) /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    {
        /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
        if (mws & (1u << bit_pos))                                                      /* PRQA S 3344, 1891 # DP_MSR_R-14.4_UC1, DP_MSR_R-10.7_UC1 */
        {
            highest_bit_index = bit_pos;
            break;
        }
    }

    /* The minimum allowed highest_bit_index is 7 */
    if (highest_bit_index < RHSIF_MWS_MIN_HIGHEST_BIT_INDEX)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Reconstruct the ideal mask and compare to check if the mask is valid */
    if (highest_bit_index == RHSIF_BIT_POS_MSB)
    {
        must_be_ones = RHSIF_MWS_FULL_MASK_NO_LOWER_BITS;                                   /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    }
    else
    {
        must_be_ones = ((1U << (highest_bit_index + 1U)) - 1U) & ~RHSIF_MWS_ALIGNMENT_MASK; /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */
    }

    if (mws != must_be_ones)
    {
        /* Invalid mask */
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Check if the address is valid */
    if (0UL != (addr & mws))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 *  Calls the user callback function to notify TX or RX error events.
 *
 * @param[in]       p_ctrl      Pointer to error that is ending.
 * @param[in]       error_mask  The error_mask of register pass to the callback.
 * @param[in]       event       The event code pass to the callback.
 **********************************************************************************************************************/
static void r_rhsif_notify (rhsif_instance_ctrl_t * p_ctrl, uint32_t error_mask, rhsif_event_t event) /* PRQA S 3673 # DP_MSR_R-8.13_UC1 */
{
    rhsif_callback_args_t args;

    rhsif_callback_args_t * p_args = p_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->event      = event;
    p_args->error_mask = error_mask;
    p_args->p_context  = p_ctrl->p_context;

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 *  Calls the user callback function to notify general events.
 *
 * @param[in]       p_ctrl      Pointer to transfer that is ending.
 * @param[in]       event       The event code to pass to the callback.
 **********************************************************************************************************************/
static void r_rhsif_call_callback (rhsif_instance_ctrl_t * const p_ctrl, rhsif_event_t const event) /* PRQA S 3673 # DP_MSR_R-8.13_UC1 */
{
    rhsif_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    rhsif_callback_args_t * p_args = p_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->p_context  = p_ctrl->p_context;
    p_args->event      = event;
    p_args->error_mask = 0U;

    /* Now do the callback here */
    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Handles write acknowledge by sending the next data until all data is sent.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 **********************************************************************************************************************/
static void r_rhsif_ack_write (rhsif_instance_ctrl_t * const p_ctrl)
{
    /* Map registers by channel */
    volatile uint32_t * pCWD    = NULL;
    volatile uint32_t * pCAR    = NULL;
    volatile uint32_t * pCCT    = NULL;
    uint8_t             channel = 0;

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /*Map registers by channel*/
    volatile uint32_t * const cwd[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CWD0, (volatile uint32_t *) &p_reg_l2->CWD1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CWD2, (volatile uint32_t *) &p_reg_l2->CWD3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const car[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CAR0, (volatile uint32_t *) &p_reg_l2->CAR1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CAR2, (volatile uint32_t *) &p_reg_l2->CAR3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cct[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CCT0, (volatile uint32_t *) &p_reg_l2->CCT1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CCT2, (volatile uint32_t *) &p_reg_l2->CCT3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    pCWD = cwd[channel];
    pCAR = car[channel];
    pCCT = cct[channel];

    /*  Sent remain data  */
    *pCAR = (uint32_t) ((uint8_t *) (p_ctrl->base_addr) + ((p_ctrl->step) * (p_ctrl->index))); /* PRQA S 0306, 0329, 0488 # DP_MSR_R-11.4_UC1, DP_MSR_R-11.4_UC1, DP_MSR_R-18.4_UC1 */
    if (RHSIF_CCT_CMD_WRITE_8BIT == p_ctrl->cct_cmd_write)
    {
        *pCWD = ((uint8_t *) p_ctrl->buffer)[p_ctrl->index];                                   /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else if (RHSIF_CCT_CMD_WRITE_16BIT == p_ctrl->cct_cmd_write)
    {
        *pCWD = ((uint16_t *) p_ctrl->buffer)[p_ctrl->index];                                  /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else if (RHSIF_CCT_CMD_WRITE_32BIT == p_ctrl->cct_cmd_write)
    {
        *pCWD = ((uint32_t *) p_ctrl->buffer)[p_ctrl->index];                                  /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else
    {
        /* Do nothing */
    }

    *pCCT           = RHSIF_TRANSMIT_CTYW | p_ctrl->cct_cmd_write; /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
    p_ctrl->tx_busy = true;
}

/*******************************************************************************************************************//**
 * Handles read acknowledge by receiving the next data until all data is received.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 **********************************************************************************************************************/
static void r_rhsif_read_ack (rhsif_instance_ctrl_t * const p_ctrl)
{
    /* Map registers by channel */
    volatile uint32_t * pCAR = NULL;
    volatile uint32_t * pCCT = NULL;
    volatile uint32_t * pCRD = NULL;   /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */

    uint8_t channel = 0;

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /*Map registers by channel*/

    volatile uint32_t * const car[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CAR0, (volatile uint32_t *) &p_reg_l2->CAR1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CAR2, (volatile uint32_t *) &p_reg_l2->CAR3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const cct[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CCT0, (volatile uint32_t *) &p_reg_l2->CCT1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CCT2, (volatile uint32_t *) &p_reg_l2->CCT3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const crd[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CRD0, (volatile uint32_t *) &p_reg_l2->CRD1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CRD2, (volatile uint32_t *) &p_reg_l2->CRD3  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    };

    pCAR = car[channel];
    pCCT = cct[channel];
    pCRD = crd[channel];

    if (RHSIF_CCT_CMD_READ_8BIT == p_ctrl->cct_cmd_read)
    {
        ((uint8_t *) p_ctrl->buffer)[p_ctrl->index] = (uint8_t) *pCRD;   /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else if (RHSIF_CCT_CMD_READ_16BIT == p_ctrl->cct_cmd_read)
    {
        ((uint16_t *) p_ctrl->buffer)[p_ctrl->index] = (uint16_t) *pCRD; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else if (RHSIF_CCT_CMD_READ_32BIT == p_ctrl->cct_cmd_read)
    {
        ((uint32_t *) p_ctrl->buffer)[p_ctrl->index] = (uint32_t) *pCRD; /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    }
    else
    {
        /* Do nothing */
    }

    p_ctrl->index++;

    /*  Check if all data received */
    if (p_ctrl->index >= p_ctrl->length)
    {
        p_ctrl->rx_busy = false;
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_CHANNEL_READ_COMPLETE);
    }
    else
    {
        *pCAR = (uint32_t) ((uint8_t *) (p_ctrl->base_addr) + ((p_ctrl->step) * (p_ctrl->index))); /* PRQA S 0306, 0329, 0488 # DP_MSR_R-11.4_UC1, DP_MSR_R-11.4_UC1, DP_MSR_R-18.4_UC1 */

        /* Set command to transmit with read command */
        *pCCT           = RHSIF_TRANSMIT_CTYW | p_ctrl->cct_cmd_read;                              /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        p_ctrl->rx_busy = true;
    }
}

/*******************************************************************************************************************//**
 * Handles slave specific ICLC commands.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 **********************************************************************************************************************/
static void r_rhsif_slave_iclc (rhsif_instance_ctrl_t * const p_ctrl)              /* PRQA S 3673 # DP_MSR_R-8.13_UC1 */
{
    /* ICLC PLL Start Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIPSRT)                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICPSRT = 1;                                    /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        /* Activate PLL */
        p_ctrl->p_reg_l1->PCR_b.PLLSTBY = RHSIF_PLL_ACTIVE;                        /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        R_BSP_SoftwareDelay(RHSIF_PLL_ACTIVE_DELAY, BSP_DELAY_UNITS_MICROSECONDS); /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    }

    /* ICLC PLL Stop Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIPSTP)                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICPSTP = 1;                                    /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        /* Deactivate PLL */
        p_ctrl->p_reg_l1->PCR_b.PLLSTBY = RHSIF_PLL_STANDBY;                       /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Select Slow Mode Rx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RISR)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICSR = 1;                                      /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.RXSP    = RHSIF_SLOW_MODE;                        /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Select Fast Mode Rx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIFR)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICFR = 1;                                      /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.RXSP    = RHSIF_FAST_MODE;                        /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Select Slow Mode Tx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIST)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICST = 1;                                      /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.TXSP    = RHSIF_SLOW_MODE;                        /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Select Fast Mode Tx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIFT)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICFT = 1;                                      /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->SPCR_b.TXSP    = RHSIF_FAST_MODE;                        /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Enable Tx Port Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIET)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICET = 1;                                      /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->TXRXCR_b.TXEN  = 1;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Disable Tx Port Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIDT)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICDT = 1;                                      /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_ctrl->p_reg_l1->TXRXCR_b.TXEN  = 0;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Handles master specific ICLC commands.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 **********************************************************************************************************************/
static void r_rhsif_master_iclc (rhsif_instance_ctrl_t * const p_ctrl)
{
    /* ICLC PLL Start Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIPSRT) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICPSRT = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC PLL Stop Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIPSTP) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICPSTP = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC Select Slow Mode Rx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RISR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICSR = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC Select Fast Mode Rx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIFR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICFR = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC Select Slow Mode Tx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIST) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICST = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC Select Fast Mode Tx Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIFT) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICFT = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC Enable Tx Port Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIET) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICET = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }

    /* ICLC Disable Tx Port Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIDT) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICDT = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_MASTER_UNSUPPORTED);
    }
}

/*******************************************************************************************************************//**
 * RHSIF Stream RX handler to copy data from HW buffer to user buffer.
 *
 * @param[in]  p_ctrl     Pointer to RHSIF control block.
 **********************************************************************************************************************/
static void r_rhsif_stream_rx_handler (rhsif_instance_ctrl_t * p_ctrl) /* PRQA S 3673 # DP_MSR_R-8.13_UC1 */
{
    /* Get pointer to RHSIF L2 register block */
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /* Read and write current pointer */
    uint32_t wp = p_reg_l2->SRWP;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    uint32_t rp = p_reg_l2->SRRP;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    uint32_t unit_size;

    /* Determine unit size based on SRPS configuration */
    if (p_reg_l2->SRMD_b.SRPS == 1U)                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        unit_size = RHSIF_STREAM_UNIT_SIZE_16;      /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    }
    else
    {
        unit_size = RHSIF_STREAM_UNIT_SIZE_32;      /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */
    }

    /* Source buffer HW stream memory */
    uint8_t * buf  = (uint8_t *) p_ctrl->base_addr; /* PRQA S 1257, 0306, 3678 # DP_MSR_R-10.3_UC1, DP_MSR_R-11.4_UC1, DP_MSR_R-8.13_UC1 */
    uint8_t * dest = p_ctrl->buffer;                /* PRQA S 0317 # DP_MSR_R-11.5_UC1 */

    /* Calculate number of units in the circular buffer */
    uint32_t depth = (p_ctrl->length / unit_size);

    /* Process data until read pointer catches up with write pointer */
    while (rp != wp)
    {
        /* Copy unit of data from HW buffer to user buffer */
        uint32_t offset = (rp % depth) * unit_size;
        memcpy(&dest[offset], &buf[offset], unit_size); /* PRQA S 3200 # DP_MSR_R-17.7_UC1 */
        rp++;

        /* Update read pointer in HW register to mark data as consumed */
        p_reg_l2->SRRP = wp;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * IRI for handling the ICLC Commands. This ISR handles for each received ICLC command the appropriate action.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_iri_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl   = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    rhsif_extended_cfg_t  * p_extend = ((rhsif_extended_cfg_t *) p_ctrl->p_cfg->p_extend); /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, DP_MSR_R-11.5_UC1, DP_MSR_R-8.13_UC1 */

    /* ICLC ping answer. */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIPA)                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICPA = 1;                                              /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_PING_ANSWER_RECEIVE);
    }

    /* ICLC Ping Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RIPG) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICPG = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_PING_RECEIVE);
    }

    if (RHSIF_MODE_SLAVE == p_extend->mode)
    {
        /* Slave specific ICLC commands */
        r_rhsif_slave_iclc(p_ctrl);
    }

    if (RHSIF_MODE_MASTER == p_extend->mode)
    {
        /* Slave specific ICLC commands */
        r_rhsif_master_iclc(p_ctrl);
    }

    /* ICLC Turn On Test Mode Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RITON) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICTON = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Turn Off Payload Loop Back Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RITOF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICTOF = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }

    /* ICLC Turn On Payload Loop Back Received */
    if (1UL == p_ctrl->p_reg_l1->RXICST_b.RITOL) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        p_ctrl->p_reg_l1->RXICSC_b.RICTOL = 1;   /* Clear interrupt flag */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * TXI ISR for handling transmit complete interrupts.
 * This ISR handles the transmit complete interrupts for TCL2, TCCT and TCIC.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_txi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    if (0UL != (p_ctrl->p_reg_l1->TXCMPST & R_RHSIF0_L1_TXCMPST_TCL2_Msk))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        /* Clear interrupt flag */
        p_ctrl->p_reg_l1->TXCMPSC_b.TCCL2 = 1UL;                                         /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_TX_ITCL2_COMPLETE);
    }

    if (0UL != (p_ctrl->p_reg_l1->TXCMPST & R_RHSIF0_L1_TXCMPST_TCCT_Msk))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        /* Clear interrupt flag */
        p_ctrl->p_reg_l1->TXCMPSC_b.TCCCT = 1UL;                                         /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_TX_TCCT_COMPLETE);
    }

    if (0UL != (p_ctrl->p_reg_l1->TXCMPST & R_RHSIF0_L1_TXCMPST_TCIC_Msk))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        /* Clear interrupt flag */
        p_ctrl->p_reg_l1->TXCMPSC_b.TCCIC = 1UL;                                         /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_TX_TCIC_COMPLETE);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * TEI ISR for handling transmit error interrupts.
 * When an TEI interrupt fires, the user callback function is called if it is registered in R_RHSIF_Open()
 * with the event code that triggered the interrupt.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_tei_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type     irq = R_FSP_CurrentIrqGet();
    rhsif_event_t event;
    uint32_t      error_mask;
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    event      = RHSIF_EVENT_TX_ERROR;                                                   /*General error */
    error_mask = p_ctrl->p_reg_l1->TXERRST;                                              /* Get error status */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    /* Clear error status */
    p_ctrl->p_reg_l1->TXERRSC = RHSIF_CLEAR_TX_ERROR;                                    /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    r_rhsif_notify(p_ctrl, error_mask, event);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * RXI ISR for handling receive complete interrupts. This ISR handles the receive complete interrupts for RCL2, RCCT and
 * RCIC.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_rxi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */

    if (0UL != (p_ctrl->p_reg_l1->RXCMPST & R_RHSIF0_L1_RXCMPST_RCL2_Msk))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        /* Clear interrupt flag */
        p_ctrl->p_reg_l1->RXCMPSC_b.RCCL2 = 1UL;                                         /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_RX_ITCL2_COMPLETE);
    }

    if (0UL != (p_ctrl->p_reg_l1->RXCMPST & R_RHSIF0_L1_RXCMPST_RCCT_Msk))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        /* Clear interrupt flag */
        p_ctrl->p_reg_l1->RXCMPSC_b.RCCCT = 1UL;                                         /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_RX_TCCT_COMPLETE);
    }

    if (0UL != (p_ctrl->p_reg_l1->RXCMPST & R_RHSIF0_L1_RXCMPST_RCIC_Msk))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    {
        /* Clear interrupt flag */
        p_ctrl->p_reg_l1->RXCMPSC_b.RCCIC = 1UL;                                         /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_RX_TCIC_COMPLETE);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * REI ISR for handling receive error interrupts. When an REI interrupt fires, the user callback function is called
 * if it is registered in R_RHSIF_Open() with the event code that triggered the interrupt.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_rei_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type     irq = R_FSP_CurrentIrqGet();
    rhsif_event_t event;
    uint32_t      error_mask;
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    event                     = RHSIF_EVENT_RX_ERROR;
    error_mask                = p_ctrl->p_reg_l1->RXERRST;                               /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */
    p_ctrl->p_reg_l1->RXERRSC = RHSIF_CLEAR_RX_ERROR;                                    /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

    r_rhsif_notify(p_ctrl, error_mask, event);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * CHI for handling receive ACK, Read Answer and Event. This ISR handles will check which event has occurred and call
 * the appropriate function to handle it.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_chi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Map registers by channel */
    volatile uint32_t * pCST    = NULL; /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    volatile uint32_t * pCSC    = NULL;
    uint8_t             channel = 0;

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /*Map registers by channel*/

    volatile uint32_t * cst[4] =                                                      /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    {
        (volatile uint32_t *) &p_reg_l2->CST0, (volatile uint32_t *) &p_reg_l2->CST1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CST2, (volatile uint32_t *) &p_reg_l2->CST3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * csc[4] =                                                      /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    {
        (volatile uint32_t *) &p_reg_l2->CSC0, (volatile uint32_t *) &p_reg_l2->CSC1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CSC2, (volatile uint32_t *) &p_reg_l2->CSC3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };

    pCST = cst[channel];
    pCSC = csc[channel];

    /* ACK detected */
    if (0UL != (*pCST & RHSIF_ACK))
    {
        *pCSC |= RHSIF_ACK;            /*Clear ACK status*/

        p_ctrl->index++;
        if (p_ctrl->index >= p_ctrl->length)
        {
            p_ctrl->tx_busy = false;
            r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_CHANNEL_WRITE_COMPLETE);
        }
        else
        {
            r_rhsif_ack_write(p_ctrl);
        }
    }

    /* Event detected */
    else if (0UL != (*pCST & RHSIF_EVENT))
    {
        *pCSC |= RHSIF_EVENT;          /*Clear Event status*/

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_CHANNEL_EVENT);
    }

    /* Read answer detected */
    else if (0UL != (*pCST & RHSIF_READ_ANSWER))
    {
        *pCSC |= RHSIF_READ_ANSWER;    /*Clear Read Answer status*/
        r_rhsif_read_ack(p_ctrl);
    }
    else
    {
        /* Do nothing */
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ESI for handling error events. When an ESI interrupt fires, the user callback function is called if it is registered
 * in R_RHSIF_Open() with the event code that triggered the interrupt.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_esi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rhsif_instance_ctrl_t * p_ctrl = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */

    /* Map registers by channel */
    volatile uint32_t * pCST    = NULL;                                                  /* PRQA S 3678 # DP_MSR_R-8.13_UC1 */
    volatile uint32_t * pCSC    = NULL;
    uint32_t            aest    = p_ctrl->p_reg_l2->AEST;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    uint8_t             channel = 0;

    /* Calculating RHSIF_WER and RHSIF_WEW offsets */
    volatile uint8_t RHSIF_WER;
    volatile uint8_t RHSIF_WEW;

    channel = p_ctrl->p_cfg->channel;
    R_RHSIF0_L2_Type * p_reg_l2 = p_ctrl->p_reg_l2;

    /* Read Stream TX and RX status registers */
    uint32_t stst = p_reg_l2->STST;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    uint32_t srst = p_reg_l2->SRST;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /*Map registers by channel*/

    volatile uint32_t * const cst[4] =
    {
        /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
        (volatile uint32_t *) &p_reg_l2->CST0, (volatile uint32_t *) &p_reg_l2->CST1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CST2, (volatile uint32_t *) &p_reg_l2->CST3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };
    volatile uint32_t * const csc[4] =
    {
        (volatile uint32_t *) &p_reg_l2->CSC0, (volatile uint32_t *) &p_reg_l2->CSC1, /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
        (volatile uint32_t *) &p_reg_l2->CSC2, (volatile uint32_t *) &p_reg_l2->CSC3  /* PRQA S 0311, 0662 # DP_MSR_R-11.8_UC1, DP_MSR_D-1.1_UC1 */
    };

    pCST = cst[channel];
    pCSC = csc[channel];

    RHSIF_WER = (20U + (p_ctrl->channel * 2U));
    RHSIF_WEW = (21U + (p_ctrl->channel * 2U));

    /* NACK detected */
    if (0UL != (*pCST & RHSIF_AKE))
    {
        *pCSC = RHSIF_AKE;             /* Clear NACK status */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_NACK_ERROR);
    }

    /*Reply timeout detected*/
    if (0UL != (*pCST & RHSIF_TOE))
    {
        *pCSC = RHSIF_TOE;             /* Clear RTOE status */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_REPLY_TIMEOUT);
    }

    /*Transaction ID error detected */
    if (0UL != (*pCST & RHSIF_IDE))
    {
        *pCSC = RHSIF_IDE;             /* Clear IDE status */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_ID_ERROR);
    }

    /*Other error detected */
    if (0UL != (*pCST & RHSIF_AOE))
    {
        *pCSC = RHSIF_AOE;             /* Clear AOE status */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_OTHERS_ERROR);
    }

    /*H-Bus error detected*/
    if (0UL != (*pCST & RHSIF_BRE))
    {
        *pCSC = RHSIF_BRE;             /* Clear BRE status */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_BUS_ERROR);
    }

    /*CRC error detected*/
    if (0UL != (*pCST & RHSIF_CRE))
    {
        *pCSC = RHSIF_CRE;             /* Clear CRE status */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_CRC_ERROR);
    }

    /* Write command does not hit any memory window */
    if (0UL != (aest & (1U << RHSIF_WEW)))          /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */
    {
        p_ctrl->p_reg_l2->AESC = (1U << RHSIF_WEW); /* PRQA S 4491, 0662 # DP_MSR_R-10.6_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_WRITE_WINDOW_ERROR);
    }

    /* Read command does not hit any memory window */
    if (0UL != (aest & (1U << RHSIF_WER)))          /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */
    {
        p_ctrl->p_reg_l2->AESC = (1U << RHSIF_WER); /* PRQA S 4491, 0662 # DP_MSR_R-10.6_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_READ_WINDOW_ERROR);
    }

    /* No response timeout */
    if (0UL != (stst & (1U << R_RHSIF0_L2_STST_STE1_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->STSC = (1U << R_RHSIF0_L2_STST_STE1_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_REPLY_TIMEOUT);
    }

    /* ID error */
    if (0UL != (stst & (1U << R_RHSIF0_L2_STST_STE2_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->STSC = (1U << R_RHSIF0_L2_STST_STE2_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_ID_ERROR);
    }

    /* H-Bus transfer error */
    if (0UL != (stst & (1U << R_RHSIF0_L2_STST_STE3_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->STSC = (1U << R_RHSIF0_L2_STST_STE3_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_BUS_ERROR);
    }

    /* Memory window error */
    if (0UL != (stst & (1U << R_RHSIF0_L2_STST_STE4_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->STSC = (1U << R_RHSIF0_L2_STST_STE4_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_READ_WINDOW_ERROR);
    }

    /* Others stream error */
    if (0UL != (srst & (1U << R_RHSIF0_L2_SRST_SRE0_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->SRSC = (1U << R_RHSIF0_L2_SRST_SRE0_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_OTHERS_ERROR);
    }

    /* Data discarded */
    if (0UL != (srst & (1U << R_RHSIF0_L2_SRST_SRE1_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->SRSC = (1U << R_RHSIF0_L2_SRST_SRE1_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_STREAM_DATA_DISCARDED);
    }

    /* Memory window error */
    if (0UL != (srst & (1U << R_RHSIF0_L2_SRST_SRE2_Pos)))  /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */
    {
        p_reg_l2->SRSC = (1U << R_RHSIF0_L2_SRST_SRE2_Pos); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 */

        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_READ_WINDOW_ERROR);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * This ISR handles will check which event has occurred and call the appropriate function to handle it.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsif_str_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Get control block from ISR context */
    rhsif_instance_ctrl_t * p_ctrl   = (rhsif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # DP_MSR_R-11.5_UC1 */
    R_RHSIF0_L2_Type      * p_reg_l2 = p_ctrl->p_reg_l2;

    /* Read Stream TX and RX status registers */
    uint32_t stst = p_reg_l2->STST;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    uint32_t srst = p_reg_l2->SRST;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

    /* Wait until transmission ends */
    FSP_HARDWARE_REGISTER_WAIT(p_reg_l2->STST, 1);                                         /* PRQA S 1843, 0662 # DP_MSR_R-10.4_UC1, DP_MSR_D-1.1_UC1 */

    /* Check Stream TX complete */
    if (0UL != (stst & (1U << R_RHSIF0_L2_STST_STC_Pos)))
    {
        /* Clear TX interrupt flag */
        p_reg_l2->STSC = (1U << R_RHSIF0_L2_STST_STC_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */

        /* Notify application that TX is complete */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_STREAM_TX_COMPLETE);

        /* Disable stream mode */
        p_reg_l2->STCT = RHSIF_STREAM_DISABLE; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

        /* Clear source */
        p_reg_l2->STSA_b.STSA = 0;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_reg_l2->STBC_b.STBC = 0;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }

    /* Check Stream RX complete */
    if ((0UL != (srst & (1U << R_RHSIF0_L2_SRST_SRC0_Pos))) || (0UL != (srst & (1U << R_RHSIF0_L2_SRST_SRC1_Pos))))
    {
        /* Read and process incoming stream data */
        r_rhsif_stream_rx_handler(p_ctrl);

        /* Notify application that RX is complete */
        r_rhsif_call_callback(p_ctrl, RHSIF_EVENT_STREAM_RX_COMPLETE);

        /* Disable RX data event interrupt */
        p_reg_l2->SRCT_b.SRDE = RHSIF_STREAM_DISABLE; /* PRQA S 1257, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 */

        /* Clear source */
        p_reg_l2->SRDA_b.SRDA = 0;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
        p_reg_l2->SRBC_b.SRBC = 0;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 */
    }

    FSP_CONTEXT_RESTORE
}
