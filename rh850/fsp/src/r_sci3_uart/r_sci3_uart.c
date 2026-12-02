/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/

#include "r_sci3_uart.h"               /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/**********************************************************************************************************************
 * Macro definitions
 *********************************************************************************************************************/
#define SCI3_UART_OPEN                  (0x53435541U)
#define SCI3_REG_SIZE                   (0x1000U)
#define SCI3_UART_SCMR_DEFAULT_VALUE    (0xF2U)
#define SCI3_UART_SEMR_DEFAULT_VALUE    (0x04U)
#define BSP_FEATURE_SCI3_CLOCK          (FSP_PRIV_CLOCK_CLK_HSB)
#define SCI3_WRITE_READ_NO_LIMITED      (0xFFFFFFFFU)

/* Register clear values. */
#define SCI3_UART_REG_CLEAR_VALUE       (0x00U)

/* Combination masks only. Single-bit masks/positions are used directly from R_SCI30_*_Msk / R_SCI30_*_Pos. */
#define SCI3_UART_SCR_RX_INT_MASK       ((uint8_t) (R_SCI30_SCR_RE_Msk | R_SCI30_SCR_RIE_Msk))
#define SCI3_UART_SCR_TX_SWITCH_MASK    ((uint8_t) (R_SCI30_SCR_TEIE_Msk | R_SCI30_SCR_TIE_Msk))
#define SCI3_UART_SSR_ERR_MASK          ((uint8_t) (R_SCI30_SSR_ORER_Msk | R_SCI30_SSR_FER_Msk | R_SCI30_SSR_PER_Msk))
#define SCI3_UART_SSR_RX_CLEAR_MASK     ((uint8_t) (R_SCI30_SSR_RDRF_Msk | R_SCI30_SSR_ORER_Msk | \
                                                    R_SCI30_SSR_FER_Msk | R_SCI30_SSR_PER_Msk))
#define SCI3_UART_SCR_CKE_MASK          (0x03U)

/* Baud rate calculation constants. */
#define SCI3_UART_DIVISOR_BASE          (32U)
#define SCI3_UART_BRR_MAX               (255ULL)
#define SCI3_UART_MDDR_MIN              (128ULL)
#define SCI3_UART_MDDR_MAX              (255ULL)
#define SCI3_UART_MDDR_DIVISOR          (256ULL)

/* Initial (disabled) modulation-duty value. */
#define SCI3_UART_MDDR_INIT             (255U)

/* Maximum CKS divisor index. */
#define SCI3_UART_CKS_MAX               (3U)

/* Maximum value of the ABCS/BGDM selection bits. */
#define SCI3_UART_DIV_SELECT_MAX        (1U)

/* Bit shift applied per CKS step. */
#define SCI3_UART_CKS_SHIFT_STEP        (2U)

/* Scale factor for parts-per-thousand error. */
#define SCI3_UART_ERROR_SCALE_X1000     (1000ULL)

/* Half-divisor used for symmetric rounding. */
#define SCI3_UART_ROUND_DIVISOR         (2ULL)

/* 100 percent expressed in parts-per-thousand. */
#define SCI3_UART_PERCENT_100_X1000     (100000U) /* PRQA S 1534 # Advisory R-2.5 */
/* Bit-rate modulation enabled flag. */
#define SCI3_UART_BRME_ENABLE           (1U)

/* Bit-rate modulation disabled flag. */
#define SCI3_UART_BRME_DISABLE          (0U)

/* Single-bit set value used in shifts. */
#define SCI3_UART_BIT_SET               (1U)

/* Sentinel that seeds the minimum-error search */
#define SCI3_UART_ERROR_INIT_X1000      (0xFFFFFFFFU)

/**********************************************************************************************************************
 * Type definitions
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Private function prototypes
 *********************************************************************************************************************/
static void r_sci3_uart_call_callback(sci3_uart_instance_ctrl_t const * p_instance_ctrl,
                                      uint32_t                          data,
                                      uart_event_t                      event);
static void r_sci3_uart_baud_setting_configure(sci3_uart_instance_ctrl_t const * const p_instance_ctrl,
                                               sci3_uart_extended_cfg_t const * const  p_extend);
static void r_sci3_uart_configure(sci3_uart_instance_ctrl_t * const p_instance_ctrl, uart_cfg_t const * const p_cfg);

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)
static fsp_err_t r_sci3_uart_transfer_config(sci3_uart_instance_ctrl_t * const p_ctrl);
void             r_sci3_uart_tx_transfer_callback(transfer_callback_args_t * p_transfer_args);
void             r_sci3_uart_rx_transfer_callback(transfer_callback_args_t * p_transfer_args);

#endif

/**********************************************************************************************************************
 * ISR prototypes
 *********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_txi_isr(void);
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_tei_isr(void);
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_eri_isr(void);
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_rxi_isr(void);

/* PRQA S 3449, 3451 -- */

/**********************************************************************************************************************
 * Global variables
 *********************************************************************************************************************/

/* PRQA S 1502, 3635 ++ # Advisory R-2.8 & Advisory R-17.12 */
const uart_api_t g_uart_on_sci3 =
{
    .open               = R_SCI3_UART_Open,
    .close              = R_SCI3_UART_Close,
    .write              = R_SCI3_UART_Write,
    .read               = R_SCI3_UART_Read,
    .infoGet            = R_SCI3_UART_InfoGet,
    .baudSet            = R_SCI3_UART_BaudSet,
    .communicationAbort = R_SCI3_UART_Abort,
    .callbackSet        = R_SCI3_UART_CallbackSet,
    .readStop           = R_SCI3_UART_ReadStop,
    .receiveSuspend     = R_SCI3_UART_ReceiveSuspend,
    .receiveResume      = R_SCI3_UART_ReceiveResume,
};

/* PRQA S 1502, 3635 -- */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup SCI3_UART
 * @{
 *********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Public functions
 *********************************************************************************************************************/

/* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
/* PRQA S 1505 ++ # Advisory R-8.7 */

/*******************************************************************************************************************//**
 * Configures the UART driver based on the input configurations.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[in]  p_cfg                   Pointer to UART configuration structure.
 *
 * @retval     FSP_SUCCESS             Successful open.
 * @retval     FSP_ERR_ASSERTION       An assertion error has occurred.
 * @retval     FSP_ERR_ALREADY_OPEN    The channel is already opened.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_Open (uart_ctrl_t * const p_api_ctrl, uart_cfg_t const * const p_cfg)
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if SCI3_UART_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ASSERT((NULL != ((sci3_uart_extended_cfg_t const *) p_cfg->p_extend)->p_baud_setting)); /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT((0 <= (int32_t) p_cfg->rxi_irq) && (FSP_INVALID_VECTOR != p_cfg->rxi_irq));
    FSP_ASSERT((0 <= (int32_t) p_cfg->txi_irq) && (FSP_INVALID_VECTOR != p_cfg->txi_irq));
    FSP_ASSERT((0 <= (int32_t) p_cfg->tei_irq) && (FSP_INVALID_VECTOR != p_cfg->tei_irq));
    FSP_ASSERT((0 <= (int32_t) p_cfg->eri_irq) && (FSP_INVALID_VECTOR != p_cfg->eri_irq));
    FSP_ERROR_RETURN(SCI3_UART_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    sci3_uart_extended_cfg_t const * p_extend = (sci3_uart_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t scr = 0U;

    /* Calculate peripheral register base address for the configured channel */
    uint32_t const channel_offset = (uint32_t) SCI3_REG_SIZE * (uint32_t) p_cfg->channel;
    p_instance_ctrl->p_reg = (R_SCI30_Type *) (R_SCI30_BASE + channel_offset); /* PRQA S 0306 # Advisory R-11.4 */

    p_instance_ctrl->p_callback_memory = NULL;
    p_instance_ctrl->p_cfg             = p_cfg;
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;

    /* Initialize runtime state before enabling transfer drivers or interrupts. */
    p_instance_ctrl->p_tx_src  = NULL;
    p_instance_ctrl->p_rx_dest = NULL;
    p_instance_ctrl->tx_remain = 0U;
    p_instance_ctrl->rx_remain = 0U;
    p_instance_ctrl->id_byte   = false;

    p_instance_ctrl->p_reg->SCR = SCI3_UART_REG_CLEAR_VALUE;

#if SCI3_UART_TRANSFER_SUPPORT_ENABLE

    /* Config Transfer with DMA/DTS */
    fsp_err_t err = r_sci3_uart_transfer_config(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    r_sci3_uart_configure(p_instance_ctrl, p_cfg);

    /* Extract clock source configuration to prepare for serial operations */
    scr = (((uint8_t) p_extend->clock) & (uint8_t) SCI3_UART_SCR_CKE_MASK);

    /* Enable TX */
    if (0U != ((uint8_t) p_extend->operation & (uint8_t) UART_DIR_TX))
    {
        R_BSP_IrqCfgEnable(p_cfg->txi_irq, p_cfg->txi_ipl, p_instance_ctrl);
        R_BSP_IrqCfgEnable(p_cfg->tei_irq, p_cfg->tei_ipl, p_instance_ctrl);
    }

    /* Enable RX */
    if (0U != ((uint8_t) p_extend->operation & (uint8_t) UART_DIR_RX))
    {
        scr |= (uint8_t) (R_SCI30_SCR_RE_Msk | R_SCI30_SCR_RIE_Msk);

        R_BSP_IrqCfgEnable(p_cfg->rxi_irq, p_cfg->rxi_ipl, p_instance_ctrl);
        R_BSP_IrqCfgEnable(p_cfg->eri_irq, p_cfg->eri_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->p_reg->SCR = scr;
    p_instance_ctrl->open       = SCI3_UART_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the UART driver.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 *
 * @retval     FSP_SUCCESS             Successful close.
 * @retval     FSP_ERR_NOT_OPEN        The channel is not open.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_Close (uart_ctrl_t * const p_api_ctrl)
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable SCI3 UART operation first to stop new interrupt requests. */
    p_instance_ctrl->p_reg->SCR = SCI3_UART_REG_CLEAR_VALUE;

    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->rxi_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->eri_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->txi_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->tei_irq);

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)
    fsp_err_t err;
    if (NULL != p_instance_ctrl->p_cfg->p_transfer_rx)
    {
        transfer_instance_t const * p_transfer_rx = p_instance_ctrl->p_cfg->p_transfer_rx;
        err = p_transfer_rx->p_api->close(p_transfer_rx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    if (NULL != p_instance_ctrl->p_cfg->p_transfer_tx)
    {
        transfer_instance_t const * p_transfer_tx = p_instance_ctrl->p_cfg->p_transfer_tx;
        err = p_transfer_tx->p_api->close(p_transfer_tx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }
#endif

    p_instance_ctrl->p_reg->SMR  = SCI3_UART_REG_CLEAR_VALUE;
    p_instance_ctrl->p_reg->SCMR = SCI3_UART_SCMR_DEFAULT_VALUE;
    p_instance_ctrl->p_reg->SEMR = SCI3_UART_SEMR_DEFAULT_VALUE;

    p_instance_ctrl->p_tx_src  = NULL;
    p_instance_ctrl->p_rx_dest = NULL;
    p_instance_ctrl->tx_remain = 0U;
    p_instance_ctrl->rx_remain = 0U;
    p_instance_ctrl->id_byte   = false;
    p_instance_ctrl->open      = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Transmits data over UART.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[in]  p_src                   Pointer to source data buffer.
 * @param[in]  bytes                   Number of bytes to transmit.
 *
 * @retval     FSP_SUCCESS             Data transmission initiated successfully.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 * @retval     FSP_ERR_NOT_OPEN        UART channel is not open.
 * @retval     FSP_ERR_IN_USE          A write operation is already in progress.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_Write (uart_ctrl_t * const p_api_ctrl, uint8_t const * const p_src, uint32_t const bytes)
{
    sci3_uart_instance_ctrl_t * const p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    sci3_uart_extended_cfg_t const  * p_extend;
    uint8_t scr_temp;

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_src);
    FSP_ASSERT(0U != bytes);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Check if there is a write operation already in progress */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->tx_remain, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(0U != (p_instance_ctrl->p_reg->SSR & R_SCI30_SSR_TDRE_Msk), FSP_ERR_IN_USE);

    p_extend = (sci3_uart_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    p_instance_ctrl->p_tx_src  = p_src;
    p_instance_ctrl->tx_remain = bytes;

    /* Mark the next transmitted byte as an ID frame for Multi-Processor communications */
    if (SCI3_MULTI_PROCESSOR_ENABLED == p_extend->mp_mode_enabled)
    {
        p_instance_ctrl->id_byte = true;
    }

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)
    if (NULL != p_instance_ctrl->p_cfg->p_transfer_tx)
    {
        transfer_instance_t const * const p_transfer_tx = p_instance_ctrl->p_cfg->p_transfer_tx;
        fsp_err_t err;

        p_transfer_tx->p_cfg->p_info->p_src           = (void const *) p_src;
        p_transfer_tx->p_cfg->p_info->number_transfer = bytes;

        p_transfer_tx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.src_trans_size = TRANSFER_SIZE_1_BYTE; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_transfer_tx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.des_trans_size = TRANSFER_SIZE_1_BYTE; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_transfer_tx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.src_addr_mode  =                       /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                         TRANSFER_ADDR_MODE_INCREMENTED;
        p_transfer_tx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.des_addr_mode =                        /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                        TRANSFER_ADDR_MODE_FIXED;

        p_transfer_tx->p_cfg->p_info->transfer_control_cfg.transfer_control_b.transfer_data_size =             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                                   TRANSFER_SIZE_1_BYTE;
        p_transfer_tx->p_cfg->p_info->transfer_control_cfg.transfer_control_b.src_addr_direction =             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                                   TRANSFER_DTSC_ADDR_MODE_INCREMENTED;
        p_transfer_tx->p_cfg->p_info->transfer_control_cfg.transfer_control_b.des_addr_direction =             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                                   TRANSFER_DTSC_ADDR_MODE_FIXED;

        err = p_transfer_tx->p_api->reconfigure(p_transfer_tx->p_ctrl, p_transfer_tx->p_cfg->p_info);

        if (FSP_SUCCESS != err)
        {
            p_instance_ctrl->p_tx_src  = NULL;
            p_instance_ctrl->tx_remain = 0U;

            return err;
        }

        err = p_transfer_tx->p_api->enable(p_transfer_tx->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            p_instance_ctrl->p_tx_src  = NULL;
            p_instance_ctrl->tx_remain = 0U;

            return err;
        }

        /* Trigger transfer by manipulating the TX enable and interrupt flags */
        scr_temp  = p_instance_ctrl->p_reg->SCR;
        scr_temp &= (uint8_t) ~(R_SCI30_SCR_TE_Msk);
        p_instance_ctrl->p_reg->SCR = scr_temp;

        scr_temp |= (uint8_t) (R_SCI30_SCR_TIE_Msk | R_SCI30_SCR_TE_Msk);
        scr_temp &= (uint8_t) ~(R_SCI30_SCR_MPIE_Msk);
        p_instance_ctrl->p_reg->SCR = scr_temp;
    }
    else
#endif
    {
        /* Software transmission setup */
        scr_temp = p_instance_ctrl->p_reg->SCR;

        scr_temp &= (uint8_t) ~(R_SCI30_SCR_TE_Msk);
        p_instance_ctrl->p_reg->SCR = scr_temp;

        scr_temp |= (uint8_t) (R_SCI30_SCR_TIE_Msk | R_SCI30_SCR_TE_Msk);
        p_instance_ctrl->p_reg->SCR = scr_temp;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Receives data over UART.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[out] p_dest                  Pointer to destination data buffer.
 * @param[in]  bytes                   Number of bytes to receive.
 *
 * @retval     FSP_SUCCESS             Data reception initiated successfully.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 * @retval     FSP_ERR_NOT_OPEN        UART channel is not open.
 * @retval     FSP_ERR_IN_USE          A read operation is already in progress.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_Read (uart_ctrl_t * const p_api_ctrl, uint8_t * const p_dest, uint32_t const bytes)
{
    sci3_uart_instance_ctrl_t * const p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_dest);
    FSP_ASSERT(0U != bytes);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    FSP_ERROR_RETURN(0U == p_instance_ctrl->rx_remain, FSP_ERR_IN_USE);

    sci3_uart_extended_cfg_t const * const p_extend =
        (sci3_uart_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t ssr_temp = p_instance_ctrl->p_reg->SSR;
    uint8_t scr_temp;

    /* Clear error and diagnostic flags in SSR to prepare for new reception */
    ssr_temp &= (uint8_t) ~(SCI3_UART_SSR_RX_CLEAR_MASK);
    p_instance_ctrl->p_reg->SSR = ssr_temp;

    p_instance_ctrl->p_rx_dest = p_dest;
    p_instance_ctrl->rx_remain = bytes;

    scr_temp  = p_instance_ctrl->p_reg->SCR;
    scr_temp  = (uint8_t) (scr_temp & ((uint8_t) (~SCI3_UART_SCR_RX_INT_MASK)));
    scr_temp |= SCI3_UART_SCR_RX_INT_MASK;

    /* Enforce Multi-Processor mode interrupt filtering if enabled */
    if (SCI3_MULTI_PROCESSOR_ENABLED == p_extend->mp_mode_enabled)
    {
        scr_temp |= (uint8_t) R_SCI30_SCR_MPIE_Msk;
    }
    else
    {
        scr_temp &= (uint8_t) (~R_SCI30_SCR_MPIE_Msk);
    }

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)
    if ((NULL != p_instance_ctrl->p_cfg->p_transfer_rx) &&
        (SCI3_MULTI_PROCESSOR_ENABLED != p_extend->mp_mode_enabled))
    {
        transfer_instance_t const * const p_transfer_rx = p_instance_ctrl->p_cfg->p_transfer_rx;

        p_transfer_rx->p_cfg->p_info->p_dest          = (void *) p_dest;
        p_transfer_rx->p_cfg->p_info->number_transfer = bytes;
        p_transfer_rx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.src_trans_size = TRANSFER_SIZE_1_BYTE; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_transfer_rx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.des_trans_size = TRANSFER_SIZE_1_BYTE; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_transfer_rx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.src_addr_mode  =                       /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                         TRANSFER_ADDR_MODE_FIXED;
        p_transfer_rx->p_cfg->p_info->transfer_mode_cfg.transfer_mode_b.des_addr_mode =                        /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                        TRANSFER_ADDR_MODE_INCREMENTED;

        p_transfer_rx->p_cfg->p_info->transfer_control_cfg.transfer_control_b.transfer_data_size =             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                                   TRANSFER_SIZE_1_BYTE;
        p_transfer_rx->p_cfg->p_info->transfer_control_cfg.transfer_control_b.src_addr_direction =             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                                   TRANSFER_DTSC_ADDR_MODE_FIXED;
        p_transfer_rx->p_cfg->p_info->transfer_control_cfg.transfer_control_b.des_addr_direction =             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
                                                                                                   TRANSFER_DTSC_ADDR_MODE_INCREMENTED;

        err = p_transfer_rx->p_api->reconfigure(p_transfer_rx->p_ctrl, p_transfer_rx->p_cfg->p_info);
        if (FSP_SUCCESS != err)
        {
            p_instance_ctrl->p_rx_dest = NULL;
            p_instance_ctrl->rx_remain = 0U;

            return err;
        }

        err = p_transfer_rx->p_api->enable(p_transfer_rx->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            p_instance_ctrl->p_rx_dest = NULL;
            p_instance_ctrl->rx_remain = 0U;

            return err;
        }
    }
#endif

    p_instance_ctrl->p_reg->SCR = scr_temp;

    return err;
}

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/*******************************************************************************************************************//**
 * Calculates baud rate register settings for the specified baud rate.
 *
 * @param[in]  baudrate                Target baud rate in bps.
 * @param[in]  bitrate_modulation      Enable bitrate modulation (BRME) if true.
 * @param[in]  baud_rate_error_x_1000  Maximum baud rate error in parts per thousand.
 * @param[out] p_baud_setting          Pointer to structure for calculated settings.
 *
 * @retval     FSP_SUCCESS               Settings calculated successfully.
 * @retval     FSP_ERR_INVALID_ARGUMENT  Invalid parameter or no valid settings found.
 * @retval     FSP_ERR_ASSERTION         Pointer or parameter is NULL or invalid.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_BaudCalculate (uint32_t                    baudrate, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                     bool                        bitrate_modulation,
                                     uint32_t                    baud_rate_error_x_1000,
                                     sci3_baud_setting_t * const p_baud_setting)
{
#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_baud_setting);
    FSP_ERROR_RETURN(SCI3_UART_PERCENT_100_X1000 >= baud_rate_error_x_1000, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U != baudrate), FSP_ERR_INVALID_ARGUMENT);
#endif

    uint32_t const pclk_hz          = R_FSP_SystemClockHzGet(BSP_FEATURE_SCI3_CLOCK);
    bool           config_found     = false;
    uint32_t       error_min_x_1000 = SCI3_UART_ERROR_INIT_X1000;
    uint8_t        selected_abcs    = 0U;
    uint8_t        selected_bgdm    = 0U;
    uint8_t        selected_cks     = 0U;
    uint8_t        selected_brr     = 0U;
    uint8_t        selected_mddr    = SCI3_UART_MDDR_INIT;
    bool           selected_brme    = false;

    /* Iterate through ABCS, BGDM, and CKS divisor combinations to find the minimal baud rate error */
    for (uint8_t abcs = 0U; SCI3_UART_DIV_SELECT_MAX >= abcs; abcs++)
    {
        for (uint8_t bgdm = 0U; SCI3_UART_DIV_SELECT_MAX >= bgdm; bgdm++)
        {
            uint32_t divisor_base = SCI3_UART_DIVISOR_BASE;

            if (0U != abcs)
            {
                divisor_base >>= SCI3_UART_BIT_SET;
            }

            if (0U != bgdm)
            {
                divisor_base >>= SCI3_UART_BIT_SET;
            }

            for (uint8_t cks = 0U; SCI3_UART_CKS_MAX >= cks; cks++)
            {
                uint32_t const shift_amount  = SCI3_UART_CKS_SHIFT_STEP * (uint32_t) cks;
                uint32_t const divisor_total = (uint32_t) (divisor_base << shift_amount);
                uint64_t const numerator     = (uint64_t) pclk_hz;
                uint64_t const denominator   = (uint64_t) baudrate * (uint64_t) divisor_total;

                if (0U == denominator)
                {
                    continue;
                }

                uint64_t brr_rounded;

                /* Calculate Bit Rate Register (BRR) with half-denominator rounding for precision */
                if (numerator >= denominator)
                {
                    brr_rounded = (numerator + (denominator >> SCI3_UART_BIT_SET)) / denominator;

                    if (0U == brr_rounded)
                    {
                        brr_rounded = 1U;
                    }

                    brr_rounded -= 1U;
                }
                else
                {
                    brr_rounded = 0U;
                }

                if (SCI3_UART_BRR_MAX < brr_rounded)
                {
                    continue;
                }

                uint8_t const  brr           = (uint8_t) brr_rounded;
                uint64_t const brr_plus_one  = (uint64_t) brr + 1ULL;
                uint64_t const base_baudrate = (uint64_t) pclk_hz / ((uint64_t) divisor_total * brr_plus_one);
                uint64_t const baudrate_u64  = (uint64_t) baudrate;

                /* Test accuracy without Bit Rate Modulation */
                {
                    uint64_t const actual_baudrate = base_baudrate;
                    uint64_t const difference      = (actual_baudrate > baudrate_u64) ?
                                                     (actual_baudrate - baudrate_u64) :
                                                     (baudrate_u64 - actual_baudrate);

                    uint64_t const scaled_error = (difference * SCI3_UART_ERROR_SCALE_X1000) +
                                                  (baudrate_u64 / SCI3_UART_ROUND_DIVISOR);
                    uint32_t const error_x_1000 = (uint32_t) (scaled_error / baudrate_u64);

                    if (error_x_1000 <= baud_rate_error_x_1000)
                    {
                        if ((!config_found) || (error_x_1000 < error_min_x_1000))
                        {
                            config_found     = true;
                            error_min_x_1000 = error_x_1000;
                            selected_abcs    = abcs;
                            selected_bgdm    = bgdm;
                            selected_cks     = cks;
                            selected_brr     = brr;
                            selected_mddr    = SCI3_UART_MDDR_INIT;
                            selected_brme    = false;
                        }
                    }
                }

                /* Calculate Bit Rate Modulation (MDDR) to fine-tune fractional baud rate */
                if (bitrate_modulation)
                {
                    uint64_t const mddr_numerator   = SCI3_UART_MDDR_DIVISOR * base_baudrate;
                    uint64_t const mddr_denominator = baudrate_u64;

                    if (0U == mddr_denominator)
                    {
                        continue;
                    }

                    uint64_t mddr_rounded = (mddr_numerator + (mddr_denominator / SCI3_UART_ROUND_DIVISOR)) /
                                            mddr_denominator;

                    /* Clamp MDDR to hardware valid ranges */
                    if (SCI3_UART_MDDR_MIN > mddr_rounded)
                    {
                        mddr_rounded = SCI3_UART_MDDR_MIN;
                    }

                    if (SCI3_UART_MDDR_MAX < mddr_rounded)
                    {
                        mddr_rounded = SCI3_UART_MDDR_MAX;
                    }

                    uint8_t const  mddr            = (uint8_t) mddr_rounded;
                    uint64_t const actual_baudrate = (base_baudrate * SCI3_UART_MDDR_DIVISOR) / (uint64_t) mddr;
                    uint64_t const difference      = (actual_baudrate > baudrate_u64) ?
                                                     (actual_baudrate - baudrate_u64) :
                                                     (baudrate_u64 - actual_baudrate);

                    uint64_t const scaled_error = (difference * SCI3_UART_ERROR_SCALE_X1000) +
                                                  (baudrate_u64 / SCI3_UART_ROUND_DIVISOR);
                    uint32_t const error_x_1000 = (uint32_t) (scaled_error / baudrate_u64);

                    if (error_x_1000 <= baud_rate_error_x_1000)
                    {
                        if ((!config_found) || (error_x_1000 < error_min_x_1000))
                        {
                            config_found     = true;
                            error_min_x_1000 = error_x_1000;
                            selected_abcs    = abcs;
                            selected_bgdm    = bgdm;
                            selected_cks     = cks;
                            selected_brr     = brr;
                            selected_mddr    = mddr;
                            selected_brme    = true;
                        }
                    }
                }
            }
        }
    }

    if (!config_found)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    p_baud_setting->semr_baudrate_t.semr_baudrate_bits_b.abcs = selected_abcs;
    p_baud_setting->semr_baudrate_t.semr_baudrate_bits_b.bgdm = selected_bgdm;
    p_baud_setting->semr_baudrate_t.semr_baudrate_bits_b.brme =
        (uint8_t) (selected_brme ? SCI3_UART_BRME_ENABLE : SCI3_UART_BRME_DISABLE);
    p_baud_setting->cks  = selected_cks;
    p_baud_setting->brr  = selected_brr;
    p_baud_setting->mddr = selected_mddr;

    return FSP_SUCCESS;
}

/* PRQA S 1503 -- */

/*******************************************************************************************************************//**
 * Updates UART baud rate configuration.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[in]  p_baud_setting          Pointer to new baud rate configuration.
 *
 * @retval     FSP_SUCCESS             Baud rate updated successfully.
 * @retval     FSP_ERR_ASSERTION       Assertion failure occurred.
 * @retval     FSP_ERR_NOT_OPEN        Channel is not open.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_BaudSet (uart_ctrl_t * const p_api_ctrl, void const * const p_baud_setting)
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_baud_setting);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    sci3_uart_extended_cfg_t const * p_extend = (sci3_uart_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    sci3_uart_extended_cfg_t temp_extend = *p_extend;
    temp_extend.p_baud_setting = (sci3_baud_setting_t const *) p_baud_setting;                                       /* PRQA S 0316 # Advisory R-11.5 */

    /* Preserve interrupts state before altering baud settings */
    uint8_t preserved_scr = p_instance_ctrl->p_reg->SCR & (uint8_t) ~(R_SCI30_SCR_TIE_Msk | R_SCI30_SCR_TEIE_Msk);

    p_instance_ctrl->p_reg->SCR = preserved_scr &
                                  (uint8_t) ~(R_SCI30_SCR_TE_Msk | R_SCI30_SCR_RE_Msk | R_SCI30_SCR_RIE_Msk);
    p_instance_ctrl->p_tx_src  = NULL;
    p_instance_ctrl->tx_remain = 0U;

    r_sci3_uart_baud_setting_configure(p_instance_ctrl, &temp_extend);

    p_instance_ctrl->p_reg->SCR = preserved_scr;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Retrieves UART driver capability information.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[out] p_info                  Pointer to structure for UART information.
 *
 * @retval     FSP_SUCCESS             Information retrieved successfully.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_InfoGet (uart_ctrl_t * const p_api_ctrl, uart_info_t * const p_info) /* PRQA S 3673 # Advisory R-8.13 */
{
#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_info);
#endif

    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    p_info->read_bytes_max  = SCI3_WRITE_READ_NO_LIMITED;
    p_info->write_bytes_max = SCI3_WRITE_READ_NO_LIMITED;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides API to abort ongoing transfer. Transmission is aborted after the current character is transmitted.
 * Reception is still enabled after abort(). Any characters received after abort() and before the transfer
 * is reset in the next call to read(), will arrive via the callback function with event UART_EVENT_RX_CHAR.
 * Implements @ref uart_api_t::communicationAbort
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[in]  communication_to_abort  Direction of communication to abort (TX, RX, or both).
 *
 * @retval     FSP_SUCCESS             Successful abortion of communication.
 * @retval     FSP_ERR_UNSUPPORTED     The specified communication direction is not supported.
 * @retval     FSP_ERR_NOT_OPEN        The channel is not open.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_Abort (uart_ctrl_t * const p_api_ctrl, uart_dir_t communication_to_abort)
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_ERR_UNSUPPORTED;

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (0U != ((uint8_t) UART_DIR_TX & (uint8_t) communication_to_abort))
    {
        err = FSP_SUCCESS;
        p_instance_ctrl->p_reg->SCR &= (uint8_t) ~(R_SCI30_SCR_TIE_Msk | R_SCI30_SCR_TEIE_Msk);

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)

        /* Stop the TX transfer instance so DMA/DTC does not continue after abort. */
        if (NULL != p_instance_ctrl->p_cfg->p_transfer_tx)
        {
            err = p_instance_ctrl->p_cfg->p_transfer_tx->p_api->disable(p_instance_ctrl->p_cfg->p_transfer_tx->p_ctrl);
        }
#endif

        p_instance_ctrl->p_tx_src  = NULL;
        p_instance_ctrl->tx_remain = 0U;
    }

    if (0U != ((uint8_t) UART_DIR_RX & (uint8_t) communication_to_abort))
    {
        err = FSP_SUCCESS;

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)

        /* Stop the RX transfer instance so DMA/DTC does not continue after abort. */
        if (NULL != p_instance_ctrl->p_cfg->p_transfer_rx)
        {
            err = p_instance_ctrl->p_cfg->p_transfer_rx->p_api->disable(p_instance_ctrl->p_cfg->p_transfer_rx->p_ctrl);
        }
#endif

        p_instance_ctrl->p_rx_dest = NULL;
        p_instance_ctrl->rx_remain = 0U;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Sets the callback function for UART events.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[in]  p_callback              Pointer to user-defined callback function.
 * @param[in]  p_context               Pointer to user-defined context data.
 * @param[in]  p_callback_memory       Pointer to memory for callback arguments (if used).
 *
 * @retval     FSP_SUCCESS             Successful setting of callback function.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 * @retval     FSP_ERR_NOT_OPEN        The channel is not open.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_CallbackSet (uart_ctrl_t * const          p_api_ctrl,
                                   void (                     * p_callback)(uart_callback_args_t * p_args),
                                   void * const                 p_context,
                                   uart_callback_args_t * const p_callback_memory)
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides API to abort ongoing read. Reception is still enabled after abort(). Any characters received after abort()
 * and before the transfer is reset in the next call to read(), will arrive via the callback function with event
 * UART_EVENT_RX_CHAR.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 * @param[out] p_remaining_bytes       Pointer to variable where remaining byte count will be stored.
 *
 * @retval     FSP_SUCCESS             Successful stopping of read operation.
 * @retval     FSP_ERR_ASSERTION       Pointer or parameter is NULL or invalid.
 * @retval     FSP_ERR_NOT_OPEN        The channel is not open.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_ReadStop (uart_ctrl_t * const p_api_ctrl, uint32_t * p_remaining_bytes)
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_remaining_bytes);
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    *p_remaining_bytes         = p_instance_ctrl->rx_remain;
    p_instance_ctrl->rx_remain = 0U;

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)
    if (NULL != p_instance_ctrl->p_cfg->p_transfer_rx)
    {
        fsp_err_t err = p_instance_ctrl->p_cfg->p_transfer_rx->p_api->disable(
            p_instance_ctrl->p_cfg->p_transfer_rx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        transfer_properties_t transfer_info;
        err = p_instance_ctrl->p_cfg->p_transfer_rx->p_api->infoGet(p_instance_ctrl->p_cfg->p_transfer_rx->p_ctrl,
                                                                    &transfer_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
        *p_remaining_bytes = transfer_info.transfer_length_remaining;
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Suspends UART reception.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 *
 * @retval     FSP_SUCCESS             Reception suspended successfully.
 * @retval     FSP_ERR_NOT_OPEN        The channel is not open.
 * @retval     FSP_ERR_ASSERTION       Pointer to UART control block is NULL.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_ReceiveSuspend (uart_ctrl_t * const p_api_ctrl)                                   /* PRQA S 3673 # Advisory R-8.13 */
{
#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    sci3_uart_instance_ctrl_t const * p_assert_ctrl = (sci3_uart_instance_ctrl_t const *) p_api_ctrl;   /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_assert_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    sci3_uart_instance_ctrl_t const * p_instance_ctrl = (sci3_uart_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t scr_temp = p_instance_ctrl->p_reg->SCR;

    /* Disable receive interrupt */
    scr_temp &= (uint8_t) ~(R_SCI30_SCR_RIE_Msk);

    p_instance_ctrl->p_reg->SCR = scr_temp;

    /* Clear any pending status */
    R_BSP_IrqStatusClear(p_instance_ctrl->p_cfg->rxi_irq);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resumes UART reception.
 *
 * @param[in]  p_api_ctrl              Pointer to UART control block.
 *
 * @retval     FSP_SUCCESS             Reception resumed successfully.
 * @retval     FSP_ERR_NOT_OPEN        The channel is not open.
 * @retval     FSP_ERR_ASSERTION       Pointer to UART control block is NULL.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_ReceiveResume (uart_ctrl_t * const p_api_ctrl)                                    /* PRQA S 3673 # Advisory R-8.13 */
{
#if (SCI3_UART_CFG_PARAM_CHECKING_ENABLE == 1)
    FSP_ASSERT(NULL != p_api_ctrl);
    sci3_uart_instance_ctrl_t const * p_assert_ctrl = (sci3_uart_instance_ctrl_t const *) p_api_ctrl;   /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(SCI3_UART_OPEN == p_assert_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    sci3_uart_instance_ctrl_t const * p_instance_ctrl = (sci3_uart_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear any pending status */
    R_BSP_IrqStatusClear(p_instance_ctrl->p_cfg->rxi_irq);

    /* If there is any stale data remaining from before entering Suspend,
     * the RDRF flag may be set.
     * A dummy read of the RDR register is required to clear the RDRF flag*/
    volatile uint16_t dummy_read = p_instance_ctrl->p_reg->RDR;
    FSP_PARAMETER_NOT_USED(dummy_read);

    uint8_t ssr_temp = p_instance_ctrl->p_reg->SSR;

    ssr_temp &= (uint8_t) ~(SCI3_UART_SSR_RX_CLEAR_MASK);

    /* Clear error flags */
    p_instance_ctrl->p_reg->SSR = ssr_temp;

    uint8_t scr_temp = p_instance_ctrl->p_reg->SCR;

    /* Enable receive interrupt */
    scr_temp |= (uint8_t) (R_SCI30_SCR_RIE_Msk);

    p_instance_ctrl->p_reg->SCR = scr_temp;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * @} (end addtogroup SCI3_UART)
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Private functions
 *********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calls the user-defined callback function with the provided event and data.
 **********************************************************************************************************************/
static void r_sci3_uart_call_callback (sci3_uart_instance_ctrl_t const * p_instance_ctrl,
                                       uint32_t                          data,
                                       uart_event_t                      event)
{
    uart_callback_args_t   args;
    uart_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

    /* Assign memory space for callback context to ensure security state boundaries */
    if (NULL == p_args)
    {
        p_args = &args;
    }
    else
    {
        args = *p_args;
    }

    p_args->channel   = p_instance_ctrl->p_cfg->channel;
    p_args->data      = data;
    p_args->event     = event;
    p_args->p_context = p_instance_ctrl->p_context;

    if (NULL != p_instance_ctrl->p_callback)
    {
        p_instance_ctrl->p_callback(p_args);
    }

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        *p_instance_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Configures the SCI3 UART baud rate settings based on the provided baud setting structure.
 **********************************************************************************************************************/
static void r_sci3_uart_baud_setting_configure (sci3_uart_instance_ctrl_t const * const p_instance_ctrl,
                                                sci3_uart_extended_cfg_t const * const  p_extend)
{
    uint8_t const abcs = (uint8_t) p_extend->p_baud_setting->semr_baudrate_t.semr_baudrate_bits_b.abcs;
    uint8_t const bgdm = (uint8_t) p_extend->p_baud_setting->semr_baudrate_t.semr_baudrate_bits_b.bgdm;
    uint8_t const brme = (uint8_t) p_extend->p_baud_setting->semr_baudrate_t.semr_baudrate_bits_b.brme;
    uint8_t const brr  = (uint8_t) p_extend->p_baud_setting->brr;
    uint8_t const mddr = (uint8_t) p_extend->p_baud_setting->mddr;
    uint8_t const cks  = (uint8_t) ((uint8_t) R_SCI30_SMR_CKS_Msk & (uint8_t) p_extend->p_baud_setting->cks);

    uint8_t const semr_base = (uint8_t) (((uint32_t) abcs << R_SCI30_SEMR_ABCS_Pos) |
                                         ((uint32_t) bgdm << R_SCI30_SEMR_BGDM_Pos) |
                                         ((uint32_t) brme << R_SCI30_SEMR_BRME_Pos));

    p_instance_ctrl->p_reg->SEMR      = semr_base;
    p_instance_ctrl->p_reg->SMR_b.CKS = cks;
    p_instance_ctrl->p_reg->BRR       = brr;

    if (0U != brme)
    {
        uint8_t const semr_with_mddrs =
            (uint8_t) (semr_base | (uint8_t) ((uint32_t) SCI3_UART_BIT_SET << R_SCI30_SEMR_MDDRS_Pos));
        p_instance_ctrl->p_reg->SEMR = semr_with_mddrs;
        p_instance_ctrl->p_reg->MDDR = mddr;
    }
}

#if (SCI3_UART_TRANSFER_SUPPORT_ENABLE == 1)

/*******************************************************************************************************************//**
 * Configures SCI UART related transfer drivers (if enabled).
 *
 * @retval     FSP_SUCCESS             Operation successfully completed.
 * @retval     FSP_ERR_ASSERTION       One of the invalid parameters passed.
 **********************************************************************************************************************/
static fsp_err_t r_sci3_uart_transfer_config (sci3_uart_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Attach DMAC/DTC transfer blocks if configured by external instance */
    if (NULL != p_ctrl->p_cfg->p_transfer_rx)
    {
        transfer_instance_t const * p_transfer_rx = p_ctrl->p_cfg->p_transfer_rx;
        p_transfer_rx->p_cfg->p_info->p_src = (void *) (volatile void *) &p_ctrl->p_reg->RDR; /* PRQA S 0312 # DP_MSR_R-11.8_UC1 */

        err = p_transfer_rx->p_api->open(p_transfer_rx->p_ctrl, p_transfer_rx->p_cfg);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        err = p_transfer_rx->p_api->callbackSet(p_transfer_rx->p_ctrl, &r_sci3_uart_rx_transfer_callback, p_ctrl, NULL);
        if (FSP_SUCCESS != err)
        {
            (void) p_transfer_rx->p_api->close(p_transfer_rx->p_ctrl);

            return err;
        }
    }

    if (NULL != p_ctrl->p_cfg->p_transfer_tx)
    {
        transfer_instance_t const * p_transfer_tx = p_ctrl->p_cfg->p_transfer_tx;
        p_transfer_tx->p_cfg->p_info->p_dest = (void *) (volatile void *) &p_ctrl->p_reg->TDR; /* PRQA S 0312 # DP_MSR_R-11.8_UC1 */

        err = p_transfer_tx->p_api->open(p_transfer_tx->p_ctrl, p_transfer_tx->p_cfg);
        if (FSP_SUCCESS == err)
        {
            err = p_transfer_tx->p_api->callbackSet(p_transfer_tx->p_ctrl,
                                                    &r_sci3_uart_tx_transfer_callback,
                                                    p_ctrl,
                                                    NULL);

            if (FSP_SUCCESS != err)
            {
                (void) p_transfer_tx->p_api->close(p_transfer_tx->p_ctrl);
            }
        }

        if (FSP_SUCCESS != err)
        {
            /* Roll back the RX transfer instance opened above. */
            if (NULL != p_ctrl->p_cfg->p_transfer_rx)
            {
                (void) p_ctrl->p_cfg->p_transfer_rx->p_api->close(p_ctrl->p_cfg->p_transfer_rx->p_ctrl);
            }

            return err;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Handles the receive transfer completion events.
 **********************************************************************************************************************/
void r_sci3_uart_rx_transfer_callback (transfer_callback_args_t * p_transfer_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl =
        (sci3_uart_instance_ctrl_t *) p_transfer_args->p_context;                  /* PRQA S 0316, 0311 # Advisory R-11.5, DP_MSR_R-11.8_UC1 */

    /* Process hardware transfer completion status */
    if ((0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_COMPLETION)) ||
        (0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_END_FLAG)))
    {
        p_instance_ctrl->rx_remain = 0U;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_RX_COMPLETE);
        }
    }
}

/*******************************************************************************************************************//**
 * Handles the transmit transfer completion events.
 **********************************************************************************************************************/
void r_sci3_uart_tx_transfer_callback (transfer_callback_args_t * p_transfer_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    sci3_uart_instance_ctrl_t * p_instance_ctrl =
        (sci3_uart_instance_ctrl_t *) p_transfer_args->p_context;                  /* PRQA S 0316, 0311 # Advisory R-11.5, DP_MSR_R-11.8_UC1 */

    /* Re-enable Transmit End Interrupt (TEIE) once DMAC/DTC payload handles complete */
    if ((0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_COMPLETION)) ||
        (0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_END_FLAG)))
    {
        p_instance_ctrl->tx_remain = 0U;
        p_instance_ctrl->p_tx_src  = NULL;

        uint8_t scr_temp = p_instance_ctrl->p_reg->SCR;
        scr_temp &= (uint8_t) ~(R_SCI30_SCR_TIE_Msk);
        scr_temp |= (uint8_t) R_SCI30_SCR_TEIE_Msk;
        p_instance_ctrl->p_reg->SCR = scr_temp;
    }
}

#endif

/* PRQA S 1505 -- */

/*******************************************************************************************************************//**
 * Configures the UART hardware registers (SMR, SCMR, etc.) based on the user configuration.
 **********************************************************************************************************************/
static void r_sci3_uart_configure (sci3_uart_instance_ctrl_t * const p_instance_ctrl, uart_cfg_t const * const p_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    sci3_uart_extended_cfg_t const * p_extend;
    uint32_t smr;
    uint32_t scmr;

    p_extend = (sci3_uart_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    smr      = 0U;
    scmr     = (uint32_t) SCI3_UART_SCMR_DEFAULT_VALUE;

    /* Setting parity and stop bit */
    if (UART_PARITY_OFF != p_cfg->parity)
    {
        smr |= (uint8_t) R_SCI30_SMR_PE_Msk;

        if (UART_PARITY_ODD == p_cfg->parity)
        {
            smr |= (uint8_t) ((uint32_t) SCI3_UART_BIT_SET << R_SCI30_SMR_PM_Pos);
        }
    }

    smr |= ((uint32_t) p_cfg->stop_bits << R_SCI30_SMR_STOP_Pos);

    if (UART_DATA_BITS_7 == p_cfg->data_bits)
    {
        smr  |= (uint32_t) R_SCI30_SMR_CHR_Msk;
        scmr |= ((uint32_t) SCI3_UART_BIT_SET << R_SCI30_SCMR_CHR1_Pos);
    }
    else if (UART_DATA_BITS_8 == p_cfg->data_bits)
    {
        smr  &= (uint32_t) ~(R_SCI30_SMR_CHR_Msk);
        scmr |= ((uint32_t) SCI3_UART_BIT_SET << R_SCI30_SCMR_CHR1_Pos);
    }
    else
    {
        smr  &= (uint32_t) ~(R_SCI30_SMR_CHR_Msk);
        scmr &= (uint32_t) ~((uint32_t) SCI3_UART_BIT_SET << R_SCI30_SCMR_CHR1_Pos);
    }

    if (SCI3_MULTI_PROCESSOR_ENABLED == p_extend->mp_mode_enabled)
    {
        smr |= (uint32_t) R_SCI30_SMR_MP_Msk;
    }

    p_instance_ctrl->p_reg->SMR  = (uint8_t) smr;
    p_instance_ctrl->p_reg->SCMR = (uint8_t) scmr;
    r_sci3_uart_baud_setting_configure(p_instance_ctrl, p_extend);
}

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/*******************************************************************************************************************//**
 * ISR for SCI3 UART TXI interrupt. Transmits the next byte of data.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_txi_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq;
    sci3_uart_instance_ctrl_t * p_instance_ctrl;

    irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    p_instance_ctrl = (sci3_uart_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    if (0U < p_instance_ctrl->tx_remain)
    {
        uint8_t ssr_temp;

        ssr_temp = p_instance_ctrl->p_reg->SSR;

        /* Append Multi-Processor identification bit to outgoing frame if marked.
         * Only the MPBT bit is modified; the remaining bits keep the value read from SSR so that
         * no reserved bit is forced to 1. */
        if (true == p_instance_ctrl->id_byte)
        {
            ssr_temp                |= (uint8_t) R_SCI30_SSR_MPBT_Msk;
            p_instance_ctrl->id_byte = false;
        }
        else
        {
            ssr_temp &= (uint8_t) ~(R_SCI30_SSR_MPBT_Msk);
        }

        p_instance_ctrl->p_reg->SSR = ssr_temp;
        p_instance_ctrl->p_reg->TDR = *(p_instance_ctrl->p_tx_src);
        p_instance_ctrl->tx_remain  = p_instance_ctrl->tx_remain - 1U;
        p_instance_ctrl->p_tx_src   = &p_instance_ctrl->p_tx_src[1U];
    }

    if (0U == p_instance_ctrl->tx_remain)
    {
        uint8_t scr_temp;

        scr_temp = p_instance_ctrl->p_reg->SCR;

        /* Prepare to fire TEI interrupt when shift register finishes output */
        scr_temp &= (uint8_t) ~(SCI3_UART_SCR_TX_SWITCH_MASK);
        scr_temp |= (uint8_t) R_SCI30_SCR_TEIE_Msk;

        p_instance_ctrl->p_reg->SCR = scr_temp;
        p_instance_ctrl->p_tx_src   = NULL;
    }

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ISR for SCI3 UART TEI interrupt. Handles transmission completion.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_tei_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    sci3_uart_instance_ctrl_t * p_instance_ctrl = (sci3_uart_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    p_instance_ctrl->p_reg->SCR &= (uint8_t) ~R_SCI30_SCR_TEIE_Msk;

    if (NULL != p_instance_ctrl->p_callback)
    {
        r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_TX_COMPLETE);
    }

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ISR for SCI3 UART ERI interrupt. Handles reception errors.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_eri_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    sci3_uart_instance_ctrl_t * const p_instance_ctrl = (sci3_uart_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    uint8_t const ssr = p_instance_ctrl->p_reg->SSR;

    /* Overrun error detected. */
    if (0U != (ssr & (uint8_t) R_SCI30_SSR_ORER_Msk))
    {
        r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_ERR_OVERRUN);
    }

    /* Parity error detected. */
    if (0U != (ssr & (uint8_t) R_SCI30_SSR_PER_Msk))
    {
        r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_ERR_PARITY);
    }

    /* Framing error detected. */
    if (0U != (ssr & (uint8_t) R_SCI30_SSR_FER_Msk))
    {
        r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_ERR_FRAMING);

        if (0U == (p_instance_ctrl->p_reg->SEMR & (R_SCI30_SEMR_RXDMON_Msk)))
        {
            r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_BREAK_DETECT);
        }
    }

    p_instance_ctrl->p_reg->SSR = (uint8_t) (ssr & ~SCI3_UART_SSR_ERR_MASK);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ISR for SCI3 UART RXI interrupt. Handles data reception.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_uart_rxi_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    sci3_uart_instance_ctrl_t * const      p_instance_ctrl = (sci3_uart_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    sci3_uart_extended_cfg_t const * const p_extend        =
        (sci3_uart_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                                         /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t const ssr_temp = p_instance_ctrl->p_reg->SSR;
    uint8_t const data     = (uint8_t) (p_instance_ctrl->p_reg->RDR);

    bool mp_exit = false;

    /* Inspect Multi-Processor extension blocks for targeted payload matches */
    if (SCI3_MULTI_PROCESSOR_ENABLED == p_extend->mp_mode_enabled)
    {
        if (0U != (ssr_temp & (uint8_t) R_SCI30_SSR_MPB_Msk))
        {
            if ((NULL != p_instance_ctrl->p_rx_dest) &&
                (0U != p_instance_ctrl->rx_remain) && (data == *(p_instance_ctrl->p_rx_dest)))
            {
                p_instance_ctrl->rx_remain = p_instance_ctrl->rx_remain - 1U;
                if (NULL != p_instance_ctrl->p_callback)
                {
                    r_sci3_uart_call_callback(p_instance_ctrl, (uint32_t) data, UART_EVENT_ID_MATCH);
                }
            }
            else
            {
                /* Re-enable Multi-Processor interrupt filter if the ID mismatched */
                uint8_t scr_temp = p_instance_ctrl->p_reg->SCR;
                scr_temp |= (uint8_t) R_SCI30_SCR_MPIE_Msk;
                p_instance_ctrl->p_reg->SCR = scr_temp;
            }

            mp_exit = true;
        }
    }

    if (false == mp_exit)
    {
        if (0U == p_instance_ctrl->rx_remain)
        {
            if (NULL != p_instance_ctrl->p_callback)
            {
                r_sci3_uart_call_callback(p_instance_ctrl, (uint32_t) data, UART_EVENT_RX_CHAR);
            }
        }
        else
        {
            if (NULL != p_instance_ctrl->p_rx_dest)
            {
                *(p_instance_ctrl->p_rx_dest) = data;
                p_instance_ctrl->p_rx_dest    = &p_instance_ctrl->p_rx_dest[1U];
            }

            p_instance_ctrl->rx_remain = p_instance_ctrl->rx_remain - 1U;

            if (0U == p_instance_ctrl->rx_remain)
            {
                if (NULL != p_instance_ctrl->p_callback)
                {
                    r_sci3_uart_call_callback(p_instance_ctrl, 0U, UART_EVENT_RX_COMPLETE);
                }
            }
        }
    }

    FSP_CONTEXT_RESTORE
}

/* PRQA S 0662 -- */
/* PRQA S 1503 -- */
