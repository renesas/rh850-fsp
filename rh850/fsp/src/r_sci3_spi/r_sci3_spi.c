/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "r_sci3_spi.h"                /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SCIS" in ASCII, used to determine if channel is open. */
#define SCI3_SPI_OPEN                     (0x53434953U)
#define SCI3_SPI_REG_SIZE                 (0x1000U)
#define SCI3_SPI_MDDR_DISABLED            (256U)
#define SCI3_SPI_PRV_SEMR_DEFAULT         (0x04U)
#define SCI3_SPI_PRV_SCMR_DEFAULT         (0xF2U)
#define SCI3_SPI_PRV_MDDR_MIN             (128U)
#define SCI3_SPI_PRV_MDDR_MAX             (255U)
#define SCI3_SPI_PRV_BRR_MAX              (255U)

/* Sentinel that seeds the bit-rate error search */
#define SCI3_SPI_PRV_DELTA_ERROR_INIT     (0xFFFFFFFFU)
#define SCI3_SPI_PRV_CKS_MAX_ITER         (3)

/* Modulation-duty scale factor (fixed 256 steps) used by the bit-rate modulation calculation. */
#define SCI3_SPI_PRV_MDDR_SCALE           (256ULL)

/* Minimum total divider (4^(m+1) * (BRR + 1)) in clock synchronous mode. HWUM example bit rate table:
 * maximum serial clock = PCLK/16 (5 MHz at 80 MHz, m = 0, N = 3). Settings below PCLK/16 are prohibited. */
#define SCI3_SPI_PRV_MIN_CLOCK_DIVIDER    (16U)
#define SCI3_SPI_PRV_SCR_CKE_MASK         (0x03U)
#define SCI3_SPI_PRV_SCR_CKE_SLAVE        (0x02U)
#define SCI3_SPI_PRV_SCR_ENABLE_MASK      ((uint8_t) (R_SCI30_SCR_TE_Msk | R_SCI30_SCR_RE_Msk))
#define SCI3_SPI_PRV_SCR_INT_MASK         ((uint8_t) (R_SCI30_SCR_TIE_Msk | R_SCI30_SCR_RIE_Msk | \
                                                      R_SCI30_SCR_TEIE_Msk | R_SCI30_SCR_MPIE_Msk))
#define SCI3_SPI_PRV_SCR_STOP_MASK        ((uint8_t) (SCI3_SPI_PRV_SCR_ENABLE_MASK | SCI3_SPI_PRV_SCR_INT_MASK))
#define SCI3_SPI_PRV_SSR_CLEAR_VALUE      ((uint8_t) (R_SCI30_SSR_TDRE_Msk | R_SCI30_SSR_TEND_Msk))

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function declarations.
 **********************************************************************************************************************/
static inline bool r_sci3_spi_irq_valid(IRQn_Type irq);

static void      r_sci3_spi_hw_config(sci3_spi_instance_ctrl_t const * const p_ctrl);
static fsp_err_t r_sci3_spi_write_read_common(sci3_spi_instance_ctrl_t * const p_ctrl,
                                              void const                     * p_src,
                                              void                           * p_dest,
                                              uint32_t const                   length,
                                              spi_bit_width_t const            bit_width);

static void r_sci3_spi_start_transfer(sci3_spi_instance_ctrl_t * const p_ctrl);
static void r_sci3_spi_scr_modify(sci3_spi_instance_ctrl_t const * const p_ctrl,
                                  uint8_t                                clear_mask,
                                  uint8_t                                set_mask);
static void      r_sci3_spi_enable_tei(sci3_spi_instance_ctrl_t * const p_ctrl);
static fsp_err_t r_sci3_spi_stop(sci3_spi_instance_ctrl_t * const p_ctrl);
static void      r_sci3_spi_status_clear(sci3_spi_instance_ctrl_t const * const p_ctrl);
static void      r_sci3_spi_transmit(sci3_spi_instance_ctrl_t * const p_ctrl);
static void      r_sci3_spi_call_callback(sci3_spi_instance_ctrl_t const * p_ctrl, spi_event_t event);

#if SCI3_SPI_TRANSFER_SUPPORT_ENABLE
static fsp_err_t r_sci3_spi_transfer_config(sci3_spi_instance_ctrl_t * const p_ctrl);
static fsp_err_t r_sci3_spi_transfer_start(sci3_spi_instance_ctrl_t * const p_ctrl);
void             r_sci3_spi_rx_transfer_callback(transfer_callback_args_t * p_transfer_args);
void             r_sci3_spi_tx_transfer_callback(transfer_callback_args_t * p_transfer_args);

#endif

static void r_sci3_spi_txi_isr_process(sci3_spi_instance_ctrl_t * const p_ctrl);
static void r_sci3_spi_rxi_isr_process(sci3_spi_instance_ctrl_t * const p_ctrl);
static void r_sci3_spi_tei_isr_process(sci3_spi_instance_ctrl_t * const p_ctrl);
static void r_sci3_spi_eri_isr_process(sci3_spi_instance_ctrl_t * const p_ctrl);

/* PRQA S 3449, 3451 ++ # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_txi_isr(void);
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_rxi_isr(void);
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_tei_isr(void);
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_eri_isr(void);

/* PRQA S 3449, 3451 -- */

/***********************************************************************************************************************
 * Private global variables.
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* PRQA S 1502, 3635 ++ # Advisory R-2.8 & Advisory R-17.12 */
const spi_api_t g_spi_on_sci3 =
{
    .open        = R_SCI3_SPI_Open,
    .read        = R_SCI3_SPI_Read,
    .write       = R_SCI3_SPI_Write,
    .writeRead   = R_SCI3_SPI_WriteRead,
    .close       = R_SCI3_SPI_Close,
    .callbackSet = R_SCI3_SPI_CallbackSet
};

/* PRQA S 1502, 3635 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup SCI3_SPI
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
/* PRQA S 1505 ++ # Advisory R-8.7 */

/*******************************************************************************************************************//**
 * Initialize a channel for SPI communication mode.
 *
 * @param      p_api_ctrl               Pointer to the control structure.
 * @param      p_cfg                    Pointer to a configuration structure.
 *
 * @retval     FSP_SUCCESS              Channel initialized successfully.
 * @retval     FSP_ERR_ASSERTION        An input parameter is invalid or NULL, or an unsupported clock
 *                                      polarity/phase/mode-fault setting was requested.
 * @retval     FSP_ERR_ALREADY_OPEN     The instance has already been opened.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_Open (spi_ctrl_t * p_api_ctrl, spi_cfg_t const * const p_cfg)
{
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if SCI3_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(SCI3_SPI_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);

    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);

    FSP_ASSERT((0 <= (int32_t) p_cfg->rxi_irq) && (FSP_INVALID_VECTOR != p_cfg->rxi_irq));
    FSP_ASSERT((0 <= (int32_t) p_cfg->txi_irq) && (FSP_INVALID_VECTOR != p_cfg->txi_irq));
    FSP_ASSERT((0 <= (int32_t) p_cfg->tei_irq) && (FSP_INVALID_VECTOR != p_cfg->tei_irq));
    FSP_ASSERT((0 <= (int32_t) p_cfg->eri_irq) && (FSP_INVALID_VECTOR != p_cfg->eri_irq));

    sci3_spi_extended_cfg_t const * p_extend = (sci3_spi_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(NULL != p_extend->p_clk_div);

    /* Clock polarity, phase, and mode-fault detection are fixed by the SCI3 hardware in clock
     * synchronous mode and cannot be overridden. Reject configurations that assume other values. */
    FSP_ASSERT(SPI_CLK_POLARITY_HIGH == p_cfg->clk_polarity);
    FSP_ASSERT(SPI_CLK_PHASE_EDGE_EVEN == p_cfg->clk_phase);
    FSP_ASSERT(SPI_MODE_FAULT_ERROR_DISABLE == p_cfg->mode_fault);

    if (0U != p_extend->p_clk_div->brme)
    {
        FSP_ASSERT(SCI3_SPI_PRV_MDDR_MIN <= p_extend->p_clk_div->mddr);
    }

    /* Reject a channel index outside the range supported by this MCU. */
    FSP_ASSERT(p_cfg->channel < BSP_FEATURE_SCI3_CHANNEL_NUM);
#endif

    /* Compute the per-channel register base with a single-width unsigned multiply to avoid an implicit
     * conversion of a narrower composite expression to a wider unsigned type. */
    uint32_t const channel_offset = SCI3_SPI_REG_SIZE * (uint32_t) p_cfg->channel;
    p_instance_ctrl->p_reg = (R_SCI30_Type *) (R_SCI30_BASE + channel_offset); /* PRQA S 0306 # Advisory R-11.4 */

    /* Store user configuration and callback. */
    p_instance_ctrl->p_cfg              = p_cfg;
    p_instance_ctrl->p_callback         = p_cfg->p_callback;
    p_instance_ctrl->p_context          = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory  = NULL;
    p_instance_ctrl->p_src              = NULL;
    p_instance_ctrl->p_dest             = NULL;
    p_instance_ctrl->count              = 0U;
    p_instance_ctrl->tx_count           = 0U;
    p_instance_ctrl->rx_count           = 0U;
    p_instance_ctrl->tx_transfer_active = false;
    p_instance_ctrl->rx_transfer_active = false;
    p_instance_ctrl->tx_complete        = false;
    p_instance_ctrl->rx_complete        = false;

#if SCI3_SPI_TRANSFER_SUPPORT_ENABLE

    /* Configure DMA/DTC transfer support if enabled. */
    err = r_sci3_spi_transfer_config(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    /* Disable TX/RX before writing channel settings. */
    p_instance_ctrl->p_reg->SCR = 0U;

    /* Apply SPI configuration. */
    r_sci3_spi_hw_config(p_instance_ctrl);

    /* Register and enable interrupt handlers. */
    if (r_sci3_spi_irq_valid(p_cfg->rxi_irq))
    {
        R_BSP_IrqCfgEnable(p_cfg->rxi_irq, p_cfg->rxi_ipl, p_instance_ctrl);
    }

    if (r_sci3_spi_irq_valid(p_cfg->txi_irq))
    {
        R_BSP_IrqCfgEnable(p_cfg->txi_irq, p_cfg->txi_ipl, p_instance_ctrl);
    }

    if (r_sci3_spi_irq_valid(p_cfg->eri_irq))
    {
        R_BSP_IrqCfgEnable(p_cfg->eri_irq, p_cfg->eri_ipl, p_instance_ctrl);
    }

    if (r_sci3_spi_irq_valid(p_cfg->tei_irq))
    {
        R_BSP_IrqCfgEnable(p_cfg->tei_irq, p_cfg->tei_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = SCI3_SPI_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Receive data from an SPI device.
 *
 * @param      p_api_ctrl          Pointer to the control structure.
 * @param      p_dest              Pointer to the destination buffer.
 * @param[in]  length              The number of data units (frames) to transfer.
 * @param[in]  bit_width           Data bit width to be transferred (8-bit or 16-bit).
 *
 * @retval     FSP_SUCCESS                  Read operation successfully completed.
 * @retval     FSP_ERR_ASSERTION            A required pointer is NULL or a parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN             The channel has not been opened. Open the channel first.
 * @retval     FSP_ERR_UNSUPPORTED          The given bit_width is not supported.
 * @retval     FSP_ERR_INVALID_ARGUMENT     The requested length is zero.
 * @retval     FSP_ERR_IN_USE               A transfer is already in progress.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_Read (spi_ctrl_t * const    p_api_ctrl,
                           void                * p_dest,
                           uint32_t const        length,
                           spi_bit_width_t const bit_width)
{
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call the common helper function to perform SPI Read operation.*/
    return r_sci3_spi_write_read_common(p_instance_ctrl, NULL, p_dest, length, bit_width);
}

/*******************************************************************************************************************//**
 * Transmit data to a SPI device.
 *
 * @param      p_api_ctrl          Pointer to the control structure.
 * @param      p_src               Pointer to the source buffer.
 *
 * @param[in]  length              The number of data units (frames) to transfer.
 * @param[in]  bit_width           Data bit width to be transferred (8-bit or 16-bit).
 *
 * @retval     FSP_SUCCESS                  Write operation successfully completed.
 * @retval     FSP_ERR_ASSERTION            A required pointer is NULL or a parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN             The channel has not been opened. Open the channel first.
 * @retval     FSP_ERR_UNSUPPORTED          The given bit_width is not supported.
 * @retval     FSP_ERR_INVALID_ARGUMENT     The requested length is zero.
 * @retval     FSP_ERR_IN_USE               A transfer is already in progress.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_Write (spi_ctrl_t * const    p_api_ctrl,
                            void const          * p_src,
                            uint32_t const        length,
                            spi_bit_width_t const bit_width)
{
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call the common helper function to perform SPI Write operation. */
    return r_sci3_spi_write_read_common(p_instance_ctrl, p_src, NULL, length, bit_width);
}

/*******************************************************************************************************************//**
 * Simultaneously transmit data to SPI device while receiving data from SPI device (full duplex).
 *
 * @param      p_api_ctrl          Pointer to the control structure.
 * @param      p_src               Pointer to the source buffer.
 * @param      p_dest              Pointer to the destination buffer.
 *
 * @param[in]  length              The number of data units (frames) to transfer.
 * @param[in]  bit_width           Data bit width to be transferred (8-bit or 16-bit).
 *
 * @retval     FSP_SUCCESS                  Write/Read operation successfully completed.
 * @retval     FSP_ERR_ASSERTION            A required pointer is NULL or a parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN             The channel has not been opened. Open the channel first.
 * @retval     FSP_ERR_UNSUPPORTED          The given bit_width is not supported.
 * @retval     FSP_ERR_INVALID_ARGUMENT     The requested length is zero.
 * @retval     FSP_ERR_IN_USE               A transfer is already in progress.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_WriteRead (spi_ctrl_t * const    p_api_ctrl,
                                void const          * p_src,
                                void                * p_dest,
                                uint32_t const        length,
                                spi_bit_width_t const bit_width)
{
#if (SCI3_SPI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_src);
    FSP_ASSERT(NULL != p_dest);
#endif
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Call the common helper function to perform SPI Read/Write operation. */
    return r_sci3_spi_write_read_common(p_instance_ctrl, p_src, p_dest, length, bit_width);
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 *
 * @retval  FSP_SUCCESS              Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_CallbackSet (spi_ctrl_t * const          p_api_ctrl,
                                  void (                    * p_callback)(spi_callback_args_t * p_args),
                                  void * const                p_context,
                                  spi_callback_args_t * const p_callback_memory)
{
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (SCI3_SPI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(SCI3_SPI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disable the SCI3 channel and set the instance as not open.
 *
 * @param      p_api_ctrl        Pointer to an opened instance.
 *
 * @retval     FSP_SUCCESS       Channel successfully closed.
 * @retval     FSP_ERR_ASSERTION The parameter p_api_ctrl is NULL.
 * @retval     FSP_ERR_NOT_OPEN  The channel has not been opened. Open the channel first.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_Close (spi_ctrl_t * const p_api_ctrl)
{
    sci3_spi_instance_ctrl_t * p_ctrl = (sci3_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if SCI3_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCI3_SPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stop TX/RX. */
    err = r_sci3_spi_stop(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Disable interrupts. */
    if (r_sci3_spi_irq_valid(p_ctrl->p_cfg->txi_irq))
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->txi_irq);
    }

    if (r_sci3_spi_irq_valid(p_ctrl->p_cfg->rxi_irq))
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->rxi_irq);
    }

    if (r_sci3_spi_irq_valid(p_ctrl->p_cfg->eri_irq))
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->eri_irq);
    }

    if (r_sci3_spi_irq_valid(p_ctrl->p_cfg->tei_irq))
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->tei_irq);
    }

#if SCI3_SPI_TRANSFER_SUPPORT_ENABLE

    /* Close RX transfer instance if configured. */
    if (NULL != p_ctrl->p_cfg->p_transfer_rx)
    {
        err = p_ctrl->p_cfg->p_transfer_rx->p_api->close(p_ctrl->p_cfg->p_transfer_rx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Close TX transfer instance if configured. */
    if (NULL != p_ctrl->p_cfg->p_transfer_tx)
    {
        err = p_ctrl->p_cfg->p_transfer_tx->p_api->close(p_ctrl->p_cfg->p_transfer_tx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }
#endif

    /* Mark channel as closed. */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/*******************************************************************************************************************//**
 * Calculate the register settings required to achieve the desired bitrate.
 *
 * @param[in]  bitrate                   Target bitrate in bps (for example, 250,000; 500,000).
 * @param      sclk_div                  Pointer to sci3_spi_div_setting_t receiving the calculated CKS, BRR,
 *                                        MDDR, and BRME values.
 * @param[in]  use_mddr                  When true, bit rate modulation (MDDR) is evaluated for finer accuracy.
 *
 * @retval     FSP_SUCCESS               Divider settings calculated successfully.
 * @retval     FSP_ERR_ASSERTION         The sclk_div parameter is NULL.
 * @retval     FSP_ERR_INVALID_ARGUMENT  The bitrate is zero or cannot be achieved within the supported range.
 **********************************************************************************************************************/
fsp_err_t R_SCI3_SPI_CalculateBitrate (uint32_t bitrate, sci3_spi_div_setting_t * sclk_div, bool use_mddr) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
#if SCI3_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != sclk_div);
    FSP_ERROR_RETURN(0U != bitrate, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Peripheral clock feeding the SCI3 baud rate generator (CLK_HSB). */
    uint32_t const peripheral_clock = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_HSB);

    uint32_t divisor_bitrate_multiple = 0U;
    uint64_t divisor = 0U;
    int32_t  brr     = 0;
    int32_t  cks     = -1;
    uint16_t mddr    = (uint16_t) SCI3_SPI_MDDR_DISABLED;

    uint32_t actual_bitrate = 0U;
    uint32_t delta_error    = SCI3_SPI_PRV_DELTA_ERROR_INIT;

    /* Coarse tuning: select prescaler (CKS = m) and divider (BRR = N).
     *
     * The SCI3 clock synchronous bit rate follows the HWUM relation where the prescaler term
     * simplifies to the multiples 4, 16, 64 and 256; ignoring modulation the bit rate is the
     * peripheral clock divided by the prescaler multiple and by (N + 1). */
    for (int32_t cks_index = 0; cks_index <= SCI3_SPI_PRV_CKS_MAX_ITER; cks_index++)
    {
        cks++;

        /* Prescaler multiple for this CKS step. */
        divisor_bitrate_multiple = (uint32_t) (4UL << (2U * (uint32_t) cks_index));

        divisor = (uint64_t) divisor_bitrate_multiple * (uint64_t) bitrate;

        if (0U == divisor)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        /* Round the divider up so the generated bit rate never exceeds the target. */
        uint64_t const temp_val = ((uint64_t) peripheral_clock + divisor - 1U) / divisor;

        if (0U == temp_val)
        {
            brr = 0;
        }
        else if (((uint64_t) SCI3_SPI_PRV_BRR_MAX + 1ULL) < temp_val)
        {
            /* Beyond the representable BRR range for this prescaler; try the next CKS step. */
            brr = (int32_t) SCI3_SPI_PRV_BRR_MAX + 1;
        }
        else
        {
            brr = (int32_t) (uint32_t) temp_val - 1;
        }

        /* Enforce the maximum serial clock of PCLK/16 for clock synchronous mode. Only CKS = 0
         * (multiple = 4) can violate this, so BRR is raised to keep the total divider at PCLK/16. */
        if (SCI3_SPI_PRV_MIN_CLOCK_DIVIDER > divisor_bitrate_multiple)
        {
            uint32_t const brr_floor_u = (SCI3_SPI_PRV_MIN_CLOCK_DIVIDER / divisor_bitrate_multiple) - 1U;
            int32_t const  brr_floor   = (int32_t) brr_floor_u;

            if (brr < brr_floor)
            {
                brr = brr_floor;
            }
        }

        /* Valid BRR found for this prescaler; stop searching. */
        if ((int32_t) SCI3_SPI_PRV_BRR_MAX >= brr)
        {
            break;
        }
    }

    /* Requested bitrate cannot be achieved within the supported CKS/BRR range. */
    if (((int32_t) SCI3_SPI_PRV_BRR_MAX < brr) || (0 > brr))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Actual bitrate from the coarse setting. */
    uint64_t const brr_plus_one = (uint64_t) (uint32_t) brr + 1ULL;
    uint64_t const denominator  = (uint64_t) divisor_bitrate_multiple * brr_plus_one;
    actual_bitrate = (uint32_t) ((uint64_t) peripheral_clock / denominator);

    delta_error = (bitrate > actual_bitrate) ? (bitrate - actual_bitrate) : (actual_bitrate - bitrate);

    /* Fine tuning with bit rate modulation (MDDR), MDDR in [128, 255]. Bit rate modulation must not be used
     * with the maximum speed setting; that combination is already excluded by the PCLK/16 floor above. */
    if (use_mddr)
    {
        /* Keep the total divider at or above the PCLK/16 limit while reducing BRR. */
        int32_t temp_brr_min = 0;
        if (SCI3_SPI_PRV_MIN_CLOCK_DIVIDER > divisor_bitrate_multiple)
        {
            uint32_t const brr_min_u = (SCI3_SPI_PRV_MIN_CLOCK_DIVIDER / divisor_bitrate_multiple) - 1U;
            temp_brr_min = (int32_t) brr_min_u;
        }

        for (int32_t temp_brr = brr; temp_brr >= temp_brr_min; temp_brr--)
        {
            uint64_t const temp_brr_plus_one = (uint64_t) (uint32_t) temp_brr + 1ULL;

            /* Modulation duty value that best approximates the target at this BRR. */
            uint64_t const numerator = divisor * SCI3_SPI_PRV_MDDR_SCALE * temp_brr_plus_one;
            uint16_t const temp_mddr = (uint16_t) (numerator / (uint64_t) peripheral_clock);

            if (SCI3_SPI_PRV_MDDR_MIN > temp_mddr)
            {
                /* Lower BRR values only reduce MDDR further; stop searching. */
                break;
            }

            if (SCI3_SPI_PRV_MDDR_MAX < temp_mddr)
            {
                continue;
            }

            /* Generated bit rate for this modulation setting. */
            uint64_t const calc_num = (uint64_t) peripheral_clock * (uint64_t) temp_mddr;
            uint64_t const calc_den = (uint64_t) divisor_bitrate_multiple *
                                      SCI3_SPI_PRV_MDDR_SCALE * temp_brr_plus_one;
            uint32_t const calculated_bitrate = (uint32_t) (calc_num / calc_den);

            uint32_t const new_delta_error =
                (bitrate > calculated_bitrate) ? (bitrate - calculated_bitrate) : (calculated_bitrate - bitrate);

            /* Keep the higher-BRR combination on ties for more stable clock generation. */
            if (new_delta_error < delta_error)
            {
                actual_bitrate = calculated_bitrate;
                delta_error    = new_delta_error;
                brr            = temp_brr;
                mddr           = temp_mddr;
            }
        }
    }

    /* Write results. Modulation is enabled only when a valid MDDR was found. */
    if (SCI3_SPI_PRV_MDDR_MAX < mddr)
    {
        sclk_div->mddr = 0U;

        /* Modulation disabled. */
        sclk_div->brme = 0U;
    }
    else
    {
        sclk_div->mddr = (uint8_t) mddr;

        /* Modulation enabled. */
        sclk_div->brme = 1U;
    }

    sclk_div->brr = (uint8_t) (uint32_t) brr;
    sclk_div->cks = (uint8_t) (uint32_t) cks;

    return FSP_SUCCESS;
}

/* PRQA S 1503 -- */

/*******************************************************************************************************************//**
 * @} (end addtogroup SCI3_SPI)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configures SCI3 registers based on the user configuration.
 * @param      p_ctrl          Pointer to control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_hw_config (sci3_spi_instance_ctrl_t const * const p_ctrl)
{
    sci3_spi_extended_cfg_t const * p_extend = (sci3_spi_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* SMR: clock synchronous mode + prescaler. */
    uint32_t smr = R_SCI30_SMR_CM_Msk | ((uint32_t) p_extend->p_clk_div->cks << R_SCI30_SMR_CKS_Pos);

    /* SCR: clock source (master = internal SCK output, slave = external SCK input). */
    uint32_t scr_cke = (SPI_MODE_SLAVE == p_ctrl->p_cfg->operating_mode) ? SCI3_SPI_PRV_SCR_CKE_SLAVE : 0U;

    /* SCMR: bit order. */
    uint32_t scmr = SCI3_SPI_PRV_SCMR_DEFAULT;
    if (SPI_BIT_ORDER_MSB_FIRST == p_ctrl->p_cfg->bit_order)
    {
        scmr |= R_SCI30_SCMR_SDIR_Msk;
    }

    /* Write mode settings. */
    p_ctrl->p_reg->SCR  = (uint8_t) scr_cke;
    p_ctrl->p_reg->SMR  = (uint8_t) smr;
    p_ctrl->p_reg->SCMR = (uint8_t) scmr;

    /* Write baud rate settings (MDDRS = 0 selects BRR). */
    uint8_t semr_val = SCI3_SPI_PRV_SEMR_DEFAULT;

    p_ctrl->p_reg->SEMR = semr_val;

    /* Write BRR. */
    p_ctrl->p_reg->BRR = p_extend->p_clk_div->brr;

    /* Apply MDDR if modulation is enabled. */
    if (0U != p_extend->p_clk_div->brme)
    {
        /* Enable BRME and switch to MDDR register. */
        semr_val |= (uint8_t) (R_SCI30_SEMR_BRME_Msk | R_SCI30_SEMR_MDDRS_Msk);

        p_ctrl->p_reg->SEMR = semr_val;

        /* Write MDDR. */
        p_ctrl->p_reg->MDDR = p_extend->p_clk_div->mddr;
    }
}

/*******************************************************************************************************************//**
 * Starts a SPI read, write, or write-read request.
 *
 * This common routine prepares the SCI3 transfer state, transfer width, optional transfer interfaces, and then starts
 * the hardware request.
 *
 * @param[in]  p_ctrl             Pointer to the control block.
 * @param[in]  p_src              Pointer to the transmit buffer. NULL selects dummy transmission for receive requests.
 * @param[out] p_dest             Pointer to the receive buffer. NULL selects transmit-only operation.
 * @param[in]  length             Number of SPI data units requested by the user.
 * @param[in]  bit_width          SPI data width selected by the user.
 *
 * @retval     FSP_SUCCESS                  Transfer request started successfully.
 * @retval     FSP_ERR_ASSERTION            A required pointer is NULL or a parameter is invalid.
 * @retval     FSP_ERR_NOT_OPEN             The channel has not been opened. Open the channel first.
 * @retval     FSP_ERR_UNSUPPORTED          The given bit_width is not supported.
 * @retval     FSP_ERR_INVALID_ARGUMENT     The requested length is zero.
 * @retval     FSP_ERR_IN_USE               A transfer is already in progress.
 **********************************************************************************************************************/
static fsp_err_t r_sci3_spi_write_read_common (sci3_spi_instance_ctrl_t * const p_ctrl,
                                               void const                     * p_src,
                                               void                           * p_dest,
                                               uint32_t const                   length,
                                               spi_bit_width_t const            bit_width)
{
#if SCI3_SPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(SCI3_SPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((SPI_BIT_WIDTH_8_BITS == bit_width) || (SPI_BIT_WIDTH_16_BITS == bit_width), FSP_ERR_UNSUPPORTED);
    FSP_ASSERT((NULL != p_src) || (NULL != p_dest));
#endif                                 /* SCI3_SPI_CFG_PARAM_CHECKING_ENABLE */

    /* A zero-length request would enable TE/RE with nothing to clock, leaving the channel busy
     * indefinitely. This guard is unconditional so the protection remains when parameter checking
     * or BSP assertions are disabled. */
    FSP_ERROR_RETURN(0U != length, FSP_ERR_INVALID_ARGUMENT);

    /* Reject if a transfer is already active. */
    FSP_ERROR_RETURN(0U == (p_ctrl->p_reg->SCR & (R_SCI30_SCR_RE_Msk | R_SCI30_SCR_TE_Msk)), FSP_ERR_IN_USE);

    /* Clear status flags. */
    r_sci3_spi_status_clear(p_ctrl);

    /* Save transfer parameters. */
    p_ctrl->count              = length;
    p_ctrl->tx_count           = 0U;
    p_ctrl->rx_count           = 0U;
    p_ctrl->p_src              = p_src;
    p_ctrl->p_dest             = p_dest;
    p_ctrl->tx_transfer_active = false;
    p_ctrl->rx_transfer_active = false;
    p_ctrl->tx_complete        = false;
    p_ctrl->rx_complete        = (NULL == p_dest);

    /* Read current settings to update only transfer width. */
    uint8_t scmr = p_ctrl->p_reg->SCMR;

    if (SPI_BIT_WIDTH_8_BITS == bit_width)
    {
        /* 8-bit transfer width. */
        scmr |= (uint8_t) R_SCI30_SCMR_CHR1_Msk;
        p_ctrl->bytes_per_transfer = 1U;
    }
    else
    {
        /* 16-bit transfer width. */
        scmr &= (uint8_t) ~R_SCI30_SCMR_CHR1_Msk;
        p_ctrl->bytes_per_transfer = 2U;
    }

    /* Apply updated transfer width. */
    p_ctrl->p_reg->SCMR = scmr;

#if SCI3_SPI_TRANSFER_SUPPORT_ENABLE
    fsp_err_t err = r_sci3_spi_transfer_start(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        (void) r_sci3_spi_stop(p_ctrl);

        return err;
    }
#endif

    /* Start the transfer. */
    r_sci3_spi_start_transfer(p_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enables and disables receive/transmit based on the current configuration and transfer mode. For CPU-driven
 * receive requests, the first (and in slave mode the second) transmit unit is preloaded to kick-start the exchange.
 *
 * @param[in]  p_ctrl   Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_start_transfer (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    bool const receive_requested = (NULL != p_ctrl->p_dest);
    bool const tx_dma_active     = p_ctrl->tx_transfer_active;
    bool const rx_dma_active     = p_ctrl->rx_transfer_active;
    uint8_t    scr               = (uint8_t) (p_ctrl->p_reg->SCR & SCI3_SPI_PRV_SCR_CKE_MASK);

    /* Always enable TX (drives the SPI clock). */
    scr |= (uint8_t) R_SCI30_SCR_TE_Msk;

    /* TXI drives TX-only CPU transfers, TX DMA requests, and dummy clocks when RX uses DMA without TX DMA. */
    if ((NULL == p_ctrl->p_dest) || tx_dma_active || rx_dma_active)
    {
        scr |= (uint8_t) R_SCI30_SCR_TIE_Msk;
    }

    /* Enable RE + RXI/ERI only when a receive buffer is provided. RXI may feed CPU or transfer requests. */
    if (receive_requested)
    {
        scr |= (uint8_t) (R_SCI30_SCR_RE_Msk | R_SCI30_SCR_RIE_Msk);
    }

    /* CPU-driven RX path: disable RXI BEFORE enabling RIE in SCR so that, in slave mode, an external
     * master cannot clock in a byte and fire RXI before the first TX unit is preloaded. */
    if (receive_requested && !tx_dma_active && !rx_dma_active)
    {
        /* Disable RXI while preloading first TX data. */
        R_BSP_IrqDisable(p_ctrl->p_cfg->rxi_irq);

        /* Start transfer. */
        p_ctrl->p_reg->SCR = scr;

        /* Load first TX data unit. */
        r_sci3_spi_transmit(p_ctrl);

        /* Slave mode: preload second TX unit for back-to-back transfer. */
        if ((SPI_MODE_SLAVE == p_ctrl->p_cfg->operating_mode) && (1U < p_ctrl->count))
        {
            r_sci3_spi_transmit(p_ctrl);
        }

        /* Re-enable RXI. */
        R_BSP_IrqEnable(p_ctrl->p_cfg->rxi_irq);
    }
    else
    {
        /* Start transfer. */
        p_ctrl->p_reg->SCR = scr;
    }
}

/*******************************************************************************************************************//**
 * Atomically updates SCR interrupt enable bits. SCR is read-modify-written from TXI/RXI ISRs and transfer callbacks
 * which may nest at different priorities.
 *
 * @param      p_ctrl          Pointer to the control structure.
 * @param[in]  clear_mask      SCR bits to clear.
 * @param[in]  set_mask        SCR bits to set.
 **********************************************************************************************************************/
static void r_sci3_spi_scr_modify (sci3_spi_instance_ctrl_t const * const p_ctrl, uint8_t clear_mask, uint8_t set_mask)
{
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    uint8_t scr = p_ctrl->p_reg->SCR;
    scr               &= (uint8_t) ~clear_mask;
    scr               |= set_mask;
    scr               &= (uint8_t) ~R_SCI30_SCR_MPIE_Msk;
    p_ctrl->p_reg->SCR = scr;

    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Completes the transfer once both transmit and receive payload movement has finished.
 *
 * @param[in]  p_ctrl   Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_enable_tei (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    bool complete_now = false;

    if (p_ctrl->tx_complete && p_ctrl->rx_complete)
    {
        FSP_CRITICAL_SECTION_DEFINE;
        FSP_CRITICAL_SECTION_ENTER;

        if (0U != (p_ctrl->p_reg->SSR & R_SCI30_SSR_TEND_Msk))
        {
            /* Transmission has already ended, so the TEI edge would be missed. Disable the transfer and all
             * interrupt sources here (mirroring the TEI stop path) and report completion in software below. */
            uint8_t scr = p_ctrl->p_reg->SCR;
            scr               &= (uint8_t) ~SCI3_SPI_PRV_SCR_STOP_MASK;
            p_ctrl->p_reg->SCR = scr;

            complete_now = true;
        }
        else
        {
            /* Transmission is still in progress; enable TEI so completion is reported on the TEND edge. */
            uint8_t scr = p_ctrl->p_reg->SCR;
            scr               &= (uint8_t) ~(R_SCI30_SCR_TIE_Msk | R_SCI30_SCR_RIE_Msk | R_SCI30_SCR_MPIE_Msk);
            scr               |= (uint8_t) R_SCI30_SCR_TEIE_Msk;
            p_ctrl->p_reg->SCR = scr;
        }

        FSP_CRITICAL_SECTION_EXIT;
    }

    if (complete_now)
    {
        /* The TEI interrupt will not fire because TEIE was not enabled above, so drive completion directly. */
        (void) r_sci3_spi_stop(p_ctrl);
        r_sci3_spi_call_callback(p_ctrl, SPI_EVENT_TRANSFER_COMPLETE);
    }
}

/*******************************************************************************************************************//**
 * Stops the active transfer, disables DMA/DTC instances if in use, and clears software transfer state.
 *
 * @param[in]  p_ctrl   Pointer to the control structure.
 *
 * @retval     FSP_SUCCESS   Transfer stopped successfully.
 * @return                   Error code propagated from the transfer driver disable call, if any.
 **********************************************************************************************************************/
static fsp_err_t r_sci3_spi_stop (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

#if SCI3_SPI_TRANSFER_SUPPORT_ENABLE
    if ((NULL != p_ctrl->p_cfg) && p_ctrl->tx_transfer_active && (NULL != p_ctrl->p_cfg->p_transfer_tx))
    {
        err = p_ctrl->p_cfg->p_transfer_tx->p_api->disable(p_ctrl->p_cfg->p_transfer_tx->p_ctrl);
    }

    if ((FSP_SUCCESS == err) && (NULL != p_ctrl->p_cfg) &&
        p_ctrl->rx_transfer_active && (NULL != p_ctrl->p_cfg->p_transfer_rx))
    {
        err = p_ctrl->p_cfg->p_transfer_rx->p_api->disable(p_ctrl->p_cfg->p_transfer_rx->p_ctrl);
    }
#endif

    r_sci3_spi_scr_modify(p_ctrl, SCI3_SPI_PRV_SCR_STOP_MASK, 0U);
    p_ctrl->tx_transfer_active = false;
    p_ctrl->rx_transfer_active = false;
    p_ctrl->tx_complete        = false;
    p_ctrl->rx_complete        = false;
    p_ctrl->p_src              = NULL;
    p_ctrl->p_dest             = NULL;

    return err;
}

/*******************************************************************************************************************//**
 * Reads and clears the SCI3 status/error flags in preparation for a new transfer.
 *
 * @param[in]  p_ctrl   Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_status_clear (sci3_spi_instance_ctrl_t const * const p_ctrl)
{
    /* Check whether unread receive data remains in RDR. */
    volatile uint8_t ssr = p_ctrl->p_reg->SSR;

    /* Read RDR to clear RDRF before clearing SSR status flags. */
    if (0U != (ssr & R_SCI30_SSR_RDRF_Msk))
    {
        (void) p_ctrl->p_reg->RDR;
    }

    /* Read SSR before writing the status clear value. */
    (void) p_ctrl->p_reg->SSR;

    /* Clear SCI3 SPI status flags while preserving TDRE/TEND. */
    p_ctrl->p_reg->SSR = SCI3_SPI_PRV_SSR_CLEAR_VALUE;
}

#if SCI3_SPI_TRANSFER_SUPPORT_ENABLE

/*******************************************************************************************************************//**
 * Opens and registers the DMA/DTC transfer instances used by the SPI channel (when transfer support is enabled).
 *
 * @param[in]  p_ctrl                Pointer to the control structure.
 *
 * @retval     FSP_SUCCESS           Transfer instances opened and configured successfully.
 * @retval     FSP_ERR_ASSERTION     A required pointer is NULL or a parameter is invalid.
 * @return                           Any error code propagated from the transfer driver open/callbackSet calls.
 **********************************************************************************************************************/
static fsp_err_t r_sci3_spi_transfer_config (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    transfer_instance_t const * p_transfer_rx = p_ctrl->p_cfg->p_transfer_rx;
    transfer_instance_t const * p_transfer_tx = p_ctrl->p_cfg->p_transfer_tx;

    if (NULL != p_transfer_rx)
    {
        /* Open RX transfer instance. The volatile-qualified register address is retained through the
         * intermediate cast before the required conversion to the transfer void pointer. */
        p_transfer_rx->p_cfg->p_info->p_src = (void *) (volatile void *) &p_ctrl->p_reg->RDR; /* PRQA S 0312 # DP_MSR_R-11.8_UC1 */
        err = p_transfer_rx->p_api->open(p_transfer_rx->p_ctrl, p_transfer_rx->p_cfg);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        err = p_transfer_rx->p_api->callbackSet(p_transfer_rx->p_ctrl, &r_sci3_spi_rx_transfer_callback, p_ctrl, NULL);
    }

    if ((FSP_SUCCESS == err) && (NULL != p_transfer_tx))
    {
        /* Open TX transfer instance. */
        p_transfer_tx->p_cfg->p_info->p_dest = (void *) (volatile void *) &p_ctrl->p_reg->TDR; /* PRQA S 0312 # DP_MSR_R-11.8_UC1 */

        err = p_transfer_tx->p_api->open(p_transfer_tx->p_ctrl, p_transfer_tx->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err =
                p_transfer_tx->p_api->callbackSet(p_transfer_tx->p_ctrl, &r_sci3_spi_tx_transfer_callback, p_ctrl,
                                                  NULL);
            if (FSP_SUCCESS != err)
            {
                (void) p_transfer_tx->p_api->close(p_transfer_tx->p_ctrl);
            }
        }
    }

    /* Close the transfer instance on failure */
    if ((FSP_SUCCESS != err) && (NULL != p_transfer_rx))
    {
        (void) p_transfer_rx->p_api->close(p_transfer_rx->p_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Configures and enables the DMA/DTC transfer instances for the active SPI request.
 *
 * @param[in]  p_ctrl   Pointer to the control structure.
 *
 * @retval     FSP_SUCCESS   Transfer instances configured and enabled successfully.
 * @return                   Error code propagated from the transfer driver, if any.
 **********************************************************************************************************************/
static fsp_err_t r_sci3_spi_transfer_start (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t       err = FSP_SUCCESS;
    transfer_size_t transfer_size;

    static uint32_t dummy_tx_data = 0U;
    static uint32_t dummy_rx_data;

    if (1U == p_ctrl->bytes_per_transfer)
    {
        transfer_size = TRANSFER_SIZE_1_BYTE;
    }
    else
    {
        transfer_size = TRANSFER_SIZE_2_BYTE;
    }

    /* Update data for reception transfer. */
    if ((NULL != p_ctrl->p_cfg->p_transfer_rx) && (NULL != p_ctrl->p_dest))
    {
        transfer_instance_t const * p_transfer_rx = p_ctrl->p_cfg->p_transfer_rx;
        transfer_info_t           * p_info        = p_transfer_rx->p_cfg->p_info;

        p_info->number_transfer = p_ctrl->count;

        p_info->transfer_mode_cfg.transfer_mode_b.src_trans_size           = transfer_size;                 /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->transfer_mode_cfg.transfer_mode_b.des_trans_size           = transfer_size;                 /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->transfer_control_cfg.transfer_control_b.transfer_data_size = transfer_size;                 /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */

        /* Source is always the RX data register (fixed address). */
        p_info->transfer_mode_cfg.transfer_mode_b.src_addr_mode            = TRANSFER_ADDR_MODE_FIXED;      /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->transfer_control_cfg.transfer_control_b.src_addr_direction = TRANSFER_DTSC_ADDR_MODE_FIXED; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->p_src = (void *) (volatile void *) &p_ctrl->p_reg->RDR;                                     /* PRQA S 0312 # DP_MSR_R-11.8_UC1 */

        if (NULL == p_ctrl->p_dest)
        {
            /* No destination buffer; discard RX data into a fixed dummy buffer. */
            p_info->transfer_mode_cfg.transfer_mode_b.des_addr_mode            = TRANSFER_ADDR_MODE_FIXED;      /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->transfer_control_cfg.transfer_control_b.des_addr_direction = TRANSFER_DTSC_ADDR_MODE_FIXED; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->p_dest = (void *) &dummy_rx_data;
        }
        else
        {
            /* Store RX data into the destination buffer (incremented address). */
            p_info->transfer_mode_cfg.transfer_mode_b.des_addr_mode            = TRANSFER_ADDR_MODE_INCREMENTED;      /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->transfer_control_cfg.transfer_control_b.des_addr_direction = TRANSFER_DTSC_ADDR_MODE_INCREMENTED; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->p_dest = p_ctrl->p_dest;
        }

        /* Reconfigure and enable RX transfer. */
        err = p_transfer_rx->p_api->reconfigure(p_transfer_rx->p_ctrl, p_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        err = p_transfer_rx->p_api->enable(p_transfer_rx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        p_ctrl->rx_transfer_active = true;
        p_ctrl->rx_complete        = false;
    }

    /* Update data for transmission transfer */
    if (NULL != p_ctrl->p_cfg->p_transfer_tx)
    {
        transfer_instance_t const * p_transfer_tx = p_ctrl->p_cfg->p_transfer_tx;
        transfer_info_t           * p_info        = p_transfer_tx->p_cfg->p_info;

        p_info->number_transfer = p_ctrl->count;

        p_info->transfer_mode_cfg.transfer_mode_b.src_trans_size           = transfer_size;                 /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->transfer_mode_cfg.transfer_mode_b.des_trans_size           = transfer_size;                 /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->transfer_control_cfg.transfer_control_b.transfer_data_size = transfer_size;                 /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */

        /* Destination is always the TX data register (fixed address). */
        p_info->transfer_mode_cfg.transfer_mode_b.des_addr_mode            = TRANSFER_ADDR_MODE_FIXED;      /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->transfer_control_cfg.transfer_control_b.des_addr_direction = TRANSFER_DTSC_ADDR_MODE_FIXED; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
        p_info->p_dest = (void *) (volatile void *) &p_ctrl->p_reg->TDR;                                    /* PRQA S 0312 # DP_MSR_R-11.8_UC1 */

        if (NULL == p_ctrl->p_src)
        {
            /* No source buffer; send a fixed dummy TX pattern. */
            p_info->transfer_mode_cfg.transfer_mode_b.src_addr_mode            = TRANSFER_ADDR_MODE_FIXED;      /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->transfer_control_cfg.transfer_control_b.src_addr_direction = TRANSFER_DTSC_ADDR_MODE_FIXED; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->p_src = (void const *) &dummy_tx_data;
        }
        else
        {
            /* Send data from the source buffer (incremented address). */
            p_info->transfer_mode_cfg.transfer_mode_b.src_addr_mode            = TRANSFER_ADDR_MODE_INCREMENTED;      /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->transfer_control_cfg.transfer_control_b.src_addr_direction = TRANSFER_DTSC_ADDR_MODE_INCREMENTED; /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
            p_info->p_src = p_ctrl->p_src;
        }

        /* Reconfigure and enable TX transfer. */
        err = p_transfer_tx->p_api->reconfigure(p_transfer_tx->p_ctrl, p_info);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        err = p_transfer_tx->p_api->enable(p_transfer_tx->p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        p_ctrl->tx_transfer_active = true;
        p_ctrl->tx_complete        = false;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Handles completion of an RX transfer (DMA/DTC) for the active SPI request.
 *
 * @param[in]  p_transfer_args   Pointer to the transfer callback arguments (control block via p_context).
 **********************************************************************************************************************/
void r_sci3_spi_rx_transfer_callback (transfer_callback_args_t * p_transfer_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Recover the driver control block from the context supplied by this driver at configuration time. The
     * transfer callback argument carries it as a plain void pointer. */
    sci3_spi_instance_ctrl_t * p_instance_ctrl =
        (sci3_spi_instance_ctrl_t *) p_transfer_args->p_context;                  /* PRQA S 0316, 0311 # Advisory R-11.5, DP_MSR_R-11.8_UC1 */

    if ((0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_COMPLETION)) ||
        (0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_END_FLAG)))
    {
        p_instance_ctrl->rx_count    = p_instance_ctrl->count;
        p_instance_ctrl->rx_complete = true;
        r_sci3_spi_scr_modify(p_instance_ctrl, (uint8_t) R_SCI30_SCR_RIE_Msk, 0U);
        r_sci3_spi_enable_tei(p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Handles completion of a TX transfer (DMA/DTC) for the active SPI request.
 *
 * @param[in]  p_transfer_args   Pointer to the transfer callback arguments (control block via p_context).
 **********************************************************************************************************************/
void r_sci3_spi_tx_transfer_callback (transfer_callback_args_t * p_transfer_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Recover the driver control block from the context supplied by this driver at configuration time. */
    sci3_spi_instance_ctrl_t * p_instance_ctrl =
        (sci3_spi_instance_ctrl_t *) p_transfer_args->p_context;                  /* PRQA S 0316, 0311 # Advisory R-11.5, DP_MSR_R-11.8_UC1 */

    if ((0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_COMPLETION)) ||
        (0U != ((uint32_t) p_transfer_args->event & (uint32_t) TRANSFER_EVENT_TRANS_END_FLAG)))
    {
        p_instance_ctrl->tx_count    = p_instance_ctrl->count;
        p_instance_ctrl->tx_complete = true;
        r_sci3_spi_scr_modify(p_instance_ctrl, (uint8_t) R_SCI30_SCR_TIE_Msk, 0U);
        r_sci3_spi_enable_tei(p_instance_ctrl);
    }
}

#endif

/* PRQA S 1505 -- */

/*******************************************************************************************************************//**
 * Loads one SPI data unit into the transmit data register when the hardware is ready.
 *
 * @param      p_ctrl          Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_transmit (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    uint16_t tx_data = 0U;
    uint8_t  ssr     = p_ctrl->p_reg->SSR;

    /* All data sent, nothing more to do. */
    if (p_ctrl->tx_count >= p_ctrl->count)
    {
        return;
    }

    /* TX buffer busy, skip. */
    if (0U == (ssr & R_SCI30_SSR_TDRE_Msk))
    {
        return;
    }

    if (NULL != p_ctrl->p_src)
    {
        if (2U == p_ctrl->bytes_per_transfer)
        {
            tx_data = ((uint16_t const *) p_ctrl->p_src)[p_ctrl->tx_count];           /* PRQA S 0316 # Advisory R-11.5 */
        }
        else
        {
            tx_data = (uint16_t) ((uint8_t const *) p_ctrl->p_src)[p_ctrl->tx_count]; /* PRQA S 0316 # Advisory R-11.5 */
        }
    }

    p_ctrl->p_reg->TDR = tx_data;
    p_ctrl->tx_count   = p_ctrl->tx_count + 1U;

    if (p_ctrl->tx_count >= p_ctrl->count)
    {
        p_ctrl->tx_complete = true;
    }
}

/*******************************************************************************************************************//**
 * Checks whether the specified IRQ number is assigned (non-negative and not the invalid vector).
 *
 * @param[in]  irq   Interrupt number to validate.
 *
 * @return     true if the IRQ is assigned; false otherwise.
 **********************************************************************************************************************/
static inline bool r_sci3_spi_irq_valid (IRQn_Type irq)
{
    return (0 <= (int32_t) irq) && (FSP_INVALID_VECTOR != irq);
}

/*******************************************************************************************************************//**
 * Invokes the user callback, optionally using caller-provided memory so arguments survive nested interrupts.
 *
 * @param[in]  p_ctrl   Pointer to the control structure.
 * @param[in]  event    SPI event reported to the callback.
 **********************************************************************************************************************/
static void r_sci3_spi_call_callback (sci3_spi_instance_ctrl_t const * p_ctrl, spi_event_t event)
{
    spi_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    spi_callback_args_t * p_args = p_ctrl->p_callback_memory;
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

    p_args->channel   = p_ctrl->p_cfg->channel;
    p_args->event     = event;
    p_args->p_context = p_ctrl->p_context;

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore static callback memory. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Processes the SCI3 SPI transmit buffer empty interrupt.
 *
 * @param[in]  p_ctrl    Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_txi_isr_process (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    if (!p_ctrl->tx_transfer_active)
    {
        r_sci3_spi_transmit(p_ctrl);

        if (p_ctrl->tx_complete)
        {
            r_sci3_spi_scr_modify(p_ctrl, (uint8_t) R_SCI30_SCR_TIE_Msk, 0U);
        }

        r_sci3_spi_enable_tei(p_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Processes the SCI3 SPI receive buffer full interrupt.
 *
 * @param[in]  p_ctrl    Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_rxi_isr_process (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    /* RX data is handled by the transfer driver when RX transfer is active. */
    if (!p_ctrl->rx_transfer_active)
    {
        /* Read received data first to clear the receive-buffer-full condition. */
        uint16_t const data_received = p_ctrl->p_reg->RDR;

        /* Queue the next transmit data unit for CPU-driven transfers. */
        if (!p_ctrl->tx_transfer_active)
        {
            r_sci3_spi_transmit(p_ctrl);
        }

        /* Store received data to the destination buffer. */
        if (p_ctrl->rx_count < p_ctrl->count)
        {
            if (2U == p_ctrl->bytes_per_transfer)
            {
                ((uint16_t *) p_ctrl->p_dest)[p_ctrl->rx_count] = data_received;          /* PRQA S 0316 # Advisory R-11.5 */
            }
            else
            {
                ((uint8_t *) p_ctrl->p_dest)[p_ctrl->rx_count] = (uint8_t) data_received; /* PRQA S 0316 # Advisory R-11.5 */
            }

            p_ctrl->rx_count++;
        }

        /* Disable RXI and enable TEI when all receive data has been stored. */
        if (p_ctrl->rx_count >= p_ctrl->count)
        {
            p_ctrl->rx_complete = true;

            r_sci3_spi_scr_modify(p_ctrl, (uint8_t) R_SCI30_SCR_RIE_Msk, 0U);
            r_sci3_spi_enable_tei(p_ctrl);
        }
    }
}

/*******************************************************************************************************************//**
 * Processes the SCI3 SPI transmit end interrupt.
 *
 * @param[in]  p_ctrl    Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_tei_isr_process (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    (void) r_sci3_spi_stop(p_ctrl);

    r_sci3_spi_call_callback(p_ctrl, SPI_EVENT_TRANSFER_COMPLETE);
}

/*******************************************************************************************************************//**
 * Processes the SCI3 SPI error interrupt.
 *
 * @param[in]  p_ctrl    Pointer to the control structure.
 **********************************************************************************************************************/
static void r_sci3_spi_eri_isr_process (sci3_spi_instance_ctrl_t * const p_ctrl)
{
    (void) r_sci3_spi_stop(p_ctrl);

    r_sci3_spi_status_clear(p_ctrl);

    /* Notify an SPI overrun error.
     * An overrun occurs when received data is overwritten before it is read.
     */
    r_sci3_spi_call_callback(p_ctrl, SPI_EVENT_ERR_OVERRUN);
}

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/*******************************************************************************************************************//**
 * ISR called when the SCI3 SPI transmit data register is empty.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_txi_isr (void)
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Get current IRQ. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear the TXI interrupt flag. */
    R_BSP_IrqStatusClear(irq);

    /* Get control structure. */
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Process TXI interrupt. */
    r_sci3_spi_txi_isr_process(p_instance_ctrl);

    /* Restore RTOS context. */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ISR called when the SCI3 SPI receive data register is full.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_rxi_isr (void)
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Get current IRQ. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear the RXI interrupt flag. */
    R_BSP_IrqStatusClear(irq);

    /* Get control structure. */
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Process RXI interrupt. */
    r_sci3_spi_rxi_isr_process(p_instance_ctrl);

    /* Restore RTOS context. */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ISR called when the SCI3 SPI transmit operation is complete.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_tei_isr (void)
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Get current IRQ. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear the TEI interrupt flag. */
    R_BSP_IrqStatusClear(irq);

    /* Get control structure. */
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Process TEI interrupt. */
    r_sci3_spi_tei_isr_process(p_instance_ctrl);

    /* Restore RTOS context. */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ISR called when an SCI3 SPI error occurs.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void sci3_spi_eri_isr (void)
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Get current IRQ. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear the ERI interrupt flag. */
    R_BSP_IrqStatusClear(irq);

    /* Get control structure. */
    sci3_spi_instance_ctrl_t * p_instance_ctrl = (sci3_spi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Process ERI interrupt. */
    r_sci3_spi_eri_isr_process(p_instance_ctrl);

    /* Restore RTOS context. */
    FSP_CONTEXT_RESTORE
}

/* PRQA S 0662 -- */
/* PRQA S 1503 -- */
