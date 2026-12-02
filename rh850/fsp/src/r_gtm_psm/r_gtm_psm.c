/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_psm.h"                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_PSM_CLOSE         (0u)

/* "PSM" in ASCII, used to determine if instance is open. */
#define GTM_PSM_OPEN          (0x50534DU)
#define GTM_PSM_UNITS         (3U)
#define GTM_PSM_CHANNELS      (8U)
#define GTM_PSM_INTR_TYPES    (4U)

/* Bound on hardware handshake polling loops (FIFO flush completion, F2A stream disable) so a stuck or
 * unclocked peripheral cannot hang the CPU forever. */

/* PRQA S 1534 ++ # Advisory R-2.5 */
#define GTM_PSM_HW_TIMEOUT    (0x10000U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
#define FIFO_SIZE             (1024U)
#define UPPER_WM              (768U)   /* PRQA S 1710 # Advisory D-4.5 */
#define LOWER_WM              (256U)   /* PRQA S 1710 # Advisory D-4.5 */
#define ARU_SAFE_ADDRESS      (0x000001FEU)

/* PRQA S 1534 -- */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void gtm_psm_common_open(gtm_psm_instance_ctrl_t * const p_instance_ctrl,
                                timer_cfg_t const * const       p_cfg);
static inline volatile R_GTM0_FIFO_CLS_CH_Type * r_gtm_fifo_ch_ptr(volatile R_GTM0_FIFO_CLS_Type * p_fifo_unit_cls,
                                                                   uint32_t                        channel);
static fsp_err_t r_gtm_fifo_channel_config_enable_isr(
    volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls,
    uint32_t                           channel,
    const gtm_fifo_t                 * p_fifo_cfg);
static fsp_err_t r_gtm_fifo_channel_config(
    volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls,
    uint32_t                           channel,
    const gtm_fifo_t                 * p_fifo_cfg);
static fsp_err_t r_gtm_f2a_config(volatile R_GTM0_F2A_CLS_Type * p_f2a_cls, /* PRQA S 3218 # Advisory R-8.9 */
                                  const gtm_psm_extended_cfg_t * p_extend);
static fsp_err_t r_gtm_f2a_disable_all_streams(volatile R_GTM0_F2A_CLS_Type * p_f2a_cls);

#if (GTM_PSM_CFG_PARAM_CHECKING_ENABLE)
static fsp_err_t r_GTM_PSM_OPEN_param_checking(gtm_psm_instance_ctrl_t * p_instance_ctrl,
                                               timer_cfg_t const * const p_cfg);
static fsp_err_t r_gtm_fifo_layout_checking(const gtm_fifo_t * p_fifo_cfg);

#endif

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
void gtm_psm_int_isr(gtm_psm_instance_ctrl_t * p_instance_ctrl, gtm_psm_fifo_channel_t channel); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_psm_isr_context[GTM_PSM_ISR_MAX_ENTRIES];

/** GTM Implementation of General Timer Driver  */
const timer_api_t g_timer_on_gtm_psm =    /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = R_GTM_PSM_Open,        /* PRQA S 3635 # Advisory R-17.12 */
    .start       = R_GTM_PSM_Start,       /* PRQA S 3635 # Advisory R-17.12 */
    .stop        = R_GTM_PSM_Stop,        /* PRQA S 3635 # Advisory R-17.12 */
    .reset       = R_GTM_PSM_Reset,       /* PRQA S 3635 # Advisory R-17.12 */
    .enable      = R_GTM_PSM_Enable,      /* PRQA S 3635 # Advisory R-17.12 */
    .disable     = R_GTM_PSM_Disable,     /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet     = R_GTM_PSM_InfoGet,     /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = R_GTM_PSM_StatusGet,   /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = R_GTM_PSM_CallbackSet, /* PRQA S 3635 # Advisory R-17.12 */
    .close       = R_GTM_PSM_Close        /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_PSM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM PSM module instance. Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization was successful and timer has started.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_TIM_OPEN has already been called for this p_ctrl.
 * @retval FSP_ERR_INVALID_ARGUMENT    p_cfg->p_extend->PSM_unit is out of range, or a FIFO channel's
 *                                     start/end address or watermarks are out of range or mis-ordered.
 * @retval FSP_ERR_TIMEOUT             Timed out waiting for hardware handshake (FIFO flush / F2A stream disable).
 **********************************************************************************************************************/

fsp_err_t R_GTM_PSM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t id_isr_context = (0U);

#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = r_GTM_PSM_OPEN_param_checking(p_instance_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    gtm_psm_extended_cfg_t const * p_ext = (gtm_psm_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initializes control structure */
    gtm_psm_common_open(p_instance_ctrl, p_cfg);

    /* Store the unit-level CLS register block pointer for the configured PSM unit. */
    p_instance_ctrl->p_fifo_unit_cls = &p_instance_ctrl->p_fifo_reg->CLS[p_ext->PSM_unit];

    /* Initialize F2A registers */
    volatile R_GTM0_F2A_CLS_Type * p_f2a_cls = p_instance_ctrl->p_f2a_reg;

    /* Configure FIFO for all channels */
    for (uint8_t channel = 0U; channel < GTM_PSM_CHANNELS; channel++)
    {
        volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                                  channel);
        fsp_err_t fifo_err = r_gtm_fifo_channel_config(p_fifo_channel_cls, channel, &p_ext->fifo_cfg);
        FSP_ERROR_RETURN(FSP_SUCCESS == fifo_err, fifo_err);
    }

    /* Configure F2A */
    fsp_err_t f2a_err = r_gtm_f2a_config(p_f2a_cls, p_ext);
    FSP_ERROR_RETURN(FSP_SUCCESS == f2a_err, f2a_err);

    p_instance_ctrl->open = GTM_PSM_OPEN;

    /* Save current control instance block to be used in interrupt service routines. */
    id_isr_context = (uint8_t) p_ext->PSM_unit;
    gp_gtm_psm_isr_context[id_isr_context] = p_instance_ctrl;

    /* All done.  */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************/ /**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void gtm_psm_common_open (gtm_psm_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Save pointer to extended configuration structure. */
    gtm_psm_extended_cfg_t const * p_extend = (gtm_psm_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Set base address of GTM PSM module */
    uint32_t base_address_f2a_n;
    uint32_t base_address_afd_n;

    /* Set Base address of GTM PSM module */
    base_address_f2a_n = R_GTM0_F2A_BASE + (0x20000UL * (uint32_t) p_extend->PSM_unit);
    base_address_afd_n = R_GTM0_AFD_BASE + (0x20000UL * (uint32_t) p_extend->PSM_unit);

    /* Set Base address of GTM PSM module instance */
    p_instance_ctrl->p_fifo_reg = R_GTM0_FIFO;                                /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_f2a_reg  = (R_GTM0_F2A_CLS_Type *) base_address_f2a_n; /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_afd_reg  = (R_GTM0_AFD_CLS_Type *) base_address_afd_n; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::start is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Start (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************/ /**
 * Trigger GTM-PSM interrupt by software.
 *
 * @retval FSP_SUCCESS                 Trigger interrupt by software.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    channel or intr_source is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_GeneratePseudoIntr (timer_ctrl_t * const p_ctrl, gtm_psm_intr_type_t intr_source, uint32_t channel) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl;                                     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(GTM_PSM_CHANNELS > channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_PSM_INTR_TYPES > (uint32_t) intr_source, FSP_ERR_INVALID_ARGUMENT);
#endif
    volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls =
        r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls, channel);

    uint32_t old_rf_prot = (0U);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Write-protection of gtm registers disabled. */
    old_rf_prot                 = R_GTM0->GTM0_CTRL_b.RF_PROT;                           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    R_GTM0->GTM0_CTRL_b.RF_PROT = 0U;                                                    /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Trigger interrupt use software. */
    p_fifo_channel_cls->FIFO_CH_IRQ_FORCINT = ((uint32_t) 1U << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers enable. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::stop is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Stop (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************/ /**
 * Enable Sensor Pattern Evaluation PSM module.
 * Implements @ref timer_api_t::enable.
 *
 * @retval FSP_SUCCESS                 The PSM submodule is enabled.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Enable (timer_ctrl_t * const p_ctrl)                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_psm_extended_cfg_t const * p_ext = (gtm_psm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    for (uint8_t channel = 0U; channel < GTM_PSM_CHANNELS; channel++)
    {
        volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                                  channel);
        (void) r_gtm_fifo_channel_config_enable_isr(p_fifo_channel_cls, channel, &p_ext->fifo_cfg);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************/ /**
 * Disable Sensor Pattern Evaluation PSM module.
 * Implements   @ref timer_api_t::disable.
 *
 * @retval FSP_SUCCESS                 The PSM submodule is disabled.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_TIMEOUT             Timed out waiting for F2A streams to disable.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Disable (timer_ctrl_t * const p_ctrl)                           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable FIFO channel interrupts and clear any pending notifications so the ISR/callback cannot keep
     * firing while the submodule is disabled. R_GTM_PSM_Enable() re-programs these from the stored
     * configuration, so this pairs cleanly with a later Enable() call. */
    for (uint8_t channel = 0U; channel < GTM_PSM_CHANNELS; channel++)
    {
        volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_n_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                                    channel);

        p_fifo_channel_n_cls->FIFO_CH_IRQ_EN     = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_fifo_channel_n_cls->FIFO_CH_EIRQ_EN    = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_fifo_channel_n_cls->FIFO_CH_IRQ_NOTIFY = 0xFU; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Disable all F2A streams so data transfer to/from the FIFO stops. */
    fsp_err_t f2a_err = r_gtm_f2a_disable_all_streams(p_instance_ctrl->p_f2a_reg);
    FSP_ERROR_RETURN(FSP_SUCCESS == f2a_err, f2a_err);

    /* Disable direct RAM write access to the memory mapped FIFO region. Only channel 0's WULOCK is
     * functional; it gates direct writes to the whole shared FIFO RAM region for this unit. */
    volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_0_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls, 0U);
    p_fifo_channel_0_cls->FIFO_CH_CTRL_b.WULOCK = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Clear PSM interrupt notify bit.
 *
 * @retval FSP_SUCCESS                 Clear interrut notify bit.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    psm_intr is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Clear (timer_ctrl_t * const p_ctrl, gtm_psm_intr_type_t psm_intr) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl;   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(GTM_PSM_INTR_TYPES > (uint32_t) psm_intr, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Clear GTM_PSM interrupt */
    for (uint8_t channel = 0; channel < GTM_PSM_CHANNELS; channel++)
    {
        volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                                  channel);                   /* PRQA S 3673 # Advisory R-8.13 */

        uint32_t fifo_ch_irq_notify = p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        /* Clear interrupt flag */
        p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY = ((uint32_t) 1U << (uint32_t) psm_intr) & fifo_ch_irq_notify; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************/ /**
 * Disable interrupt, PSM submodule, and clear open flag.
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Timer closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_TIMEOUT             Timed out waiting for F2A streams to disable.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Close (timer_ctrl_t * const p_ctrl)                             /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_psm_extended_cfg_t const * p_ext = (gtm_psm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t id_isr_context               = (0U);

    /* Disable FIFO channel interrupts and clear any pending notifications so no interrupt can fire once
     * the ISR context below is torn down. */
    for (uint8_t channel = 0U; channel < GTM_PSM_CHANNELS; channel++)
    {
        volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                                  channel);

        p_fifo_channel_cls->FIFO_CH_IRQ_EN     = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_fifo_channel_cls->FIFO_CH_EIRQ_EN    = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY = 0xFU; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Disable all F2A streams owned by this instance. */
    volatile R_GTM0_F2A_CLS_Type * p_f2a_cls = p_instance_ctrl->p_f2a_reg;
    fsp_err_t f2a_err = r_gtm_f2a_disable_all_streams(p_f2a_cls);
    FSP_ERROR_RETURN(FSP_SUCCESS == f2a_err, f2a_err);

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = (uint8_t) p_ext->PSM_unit;
    gp_gtm_psm_isr_context[id_isr_context] = NULL;

    /* Clear open flag. */
    p_instance_ctrl->open = GTM_PSM_CLOSE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************/ /**
 * Reset the revolution counter to zero.
 * Implements   @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_TIMEOUT             Timed out waiting for FIFO flush to complete.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Reset (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    for (uint8_t channel = 0U; channel < GTM_PSM_CHANNELS; channel++)
    {
        volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls = r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                                  channel);
        p_fifo_channel_cls->FIFO_CH_CTRL_b.FLUSH = 1U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        uint32_t timeout = GTM_PSM_HW_TIMEOUT;
        while ((0U != p_fifo_channel_cls->FIFO_CH_CTRL_b.FLUSH) && (0U < timeout)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            timeout--;
        }

        FSP_ERROR_RETURN(0U < timeout, FSP_ERR_TIMEOUT);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************/ /**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_CallbackSet (timer_ctrl_t * const          p_ctrl,              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 void (                      * p_callback)(timer_callback_args_t * p_args),
                                 void * const                  p_context,           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 timer_callback_args_t * const p_callback_memory)
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Enable corresponding F2A stream for the channel.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_F2A_Enable (timer_ctrl_t * const p_ctrl, uint32_t channel)          /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_F2A_CLS_Type * p_f2a_cls = p_instance_ctrl->p_f2a_reg;
    gtm_psm_extended_cfg_t const * p_extend  = (gtm_psm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t  units = (uint32_t) p_extend->PSM_unit;
    uint32_t  aru_addr;
    fsp_err_t err = FSP_SUCCESS;

    /***********************************************************************************************************************
     * F2A ARU Write Address Array
     **********************************************************************************************************************/
    static const uint32_t gtm_f2a_write_aru_addr[GTM_PSM_UNITS][GTM_PSM_CHANNELS] =
    {
        {0x00001001U, 0x00001002U, 0x00001003U, 0x00001004U, 0x00001005U, 0x00001006U, 0x00001007U, 0x00001008U},
        {0x00001009U, 0x0000100AU, 0x0000100BU, 0x0000100CU, 0x0000100DU, 0x0000100EU, 0x0000100FU, 0x00001010U},
        {0x00001011U, 0x00001012U, 0x00001013U, 0x00001014U, 0x00001015U, 0x00001016U, 0x00001017U, 0x00001018U}
    };

    /* F2A_ENABLE is a command/self-clearing register (see r_gtm_f2a_config()'s poll for it reading back to
     * 0). Each stream write below sets only that stream's 2 command bits and leaves every other stream's
     * bits 0 (no-op), instead of a bitfield assignment, which the compiler would implement as a
     * read-modify-write of the whole register and could re-issue another stream's in-flight command. */
    switch (channel)
    {
        case 0:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_0_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_0_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 0 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 0
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (0U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 1:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_1_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_1_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 1 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 1
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (1U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 2:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_2_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_2_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 2 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 2
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (2U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 3:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_3_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_3_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 3 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 3
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (3U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 4:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_4_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_4_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 4 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 4
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (4U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 5:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_5_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_5_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 5 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 5
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (5U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 6:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_6_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_6_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 6 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 6
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (6U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 7:
        {
            if (GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO == p_extend->f2a_cfg.f2a_channel_7_cfg.transfer_direction)
            {
                aru_addr = p_extend->f2a_cfg.f2a_channel_7_cfg.aru_addr_fifo;

                // Set ARU safe address for F2A stream 7 with auto-increment
                R_GTM0_ARU->ARU_ACCESS = ((uint32_t) 1U << 13) | (aru_addr & 0x1FFU); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                // Set ARU safe address for F2A stream 7
                R_GTM0_ARU->ARU_ACCESS = gtm_f2a_write_aru_addr[units][channel];              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_ENABLE << (7U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disable corresponding F2A stream for the channel.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_F2A_Disable (timer_ctrl_t * const p_ctrl, uint32_t channel)         /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_F2A_CLS_Type * p_f2a_cls = p_instance_ctrl->p_f2a_reg;
    fsp_err_t err = FSP_SUCCESS;

    /* F2A_ENABLE is a command/self-clearing register (see r_gtm_f2a_config()'s poll for it reading back to
     * 0). Each stream write below sets only that stream's 2 command bits and leaves every other stream's
     * bits 0 (no-op), instead of a bitfield assignment, which the compiler would implement as a
     * read-modify-write of the whole register and could re-issue another stream's in-flight command. */
    switch (channel)
    {
        case 0:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (0U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 1:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (1U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 2:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (2U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 3:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (3U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 4:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (4U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 5:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (5U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 6:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (6U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 7:
        {
            p_f2a_cls->F2A_ENABLE = (uint32_t) GTM_F2A_STREAM_ACTIVATION_DISABLE << (7U * 2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Write data to the corresponding AFD channel.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AFD_Write_Data (timer_ctrl_t * const p_ctrl, uint32_t channel, uint32_t data) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl;           /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_AFD_CLS_Type * p_afd_cls = p_instance_ctrl->p_afd_reg;
    fsp_err_t err = FSP_SUCCESS;

    switch (channel)
    {
        case 0:
        {
            p_afd_cls->AFD_CH0_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 1:
        {
            p_afd_cls->AFD_CH1_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 2:
        {
            p_afd_cls->AFD_CH2_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 3:
        {
            p_afd_cls->AFD_CH3_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 4:
        {
            p_afd_cls->AFD_CH4_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 5:
        {
            p_afd_cls->AFD_CH5_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 6:
        {
            p_afd_cls->AFD_CH6_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 7:
        {
            p_afd_cls->AFD_CH7_BUF_ACC = data; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************/ /**
 * @ref timer_api_t::infoGet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 3206, 1505 # Advisory R-8.13, Advisory R-2.7, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************/ /**
 * Get current status and counter value.
 * Implements   @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************/ /**
 * Get common status information.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in status_check.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    channel is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_CommonStatusGet (timer_ctrl_t * const           p_ctrl,         /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
                                     gtm_psm_status_check_t * const status_check,
                                     uint32_t                       channel)
{
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != status_check);
    FSP_ERROR_RETURN(GTM_PSM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(GTM_PSM_CHANNELS > channel, FSP_ERR_INVALID_ARGUMENT);
#endif
    volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls =                      /* PRQA S 3678 # Advisory R-8.13 */
                                                            r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls,
                                                                              channel);

    status_check->fifo_empty_flag = p_fifo_channel_cls->FIFO_CH_STATUS_b.EMPTY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    status_check->fifo_full_flag  = p_fifo_channel_cls->FIFO_CH_STATUS_b.FULL;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    status_check->fifo_lwm_flag   = p_fifo_channel_cls->FIFO_CH_STATUS_b.LOW_WM; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    status_check->fifo_uwm_flag   = p_fifo_channel_cls->FIFO_CH_STATUS_b.UP_WM;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

#if GTM_PSM_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************/ /**
 * Parameter checking for R_GTM_PSM_OPEN.
 *
 * @param[in] p_instance_ctrl          Pointer to instance control structure.
 * @param[in]  p_cfg                   Configuration structure for this instance
 *
 * @retval FSP_SUCCESS                 Initialization was successful and timer has started.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_PSM_OPEN has already been called for this p_ctrl.
 * @retval FSP_ERR_INVALID_ARGUMENT    p_cfg->p_extend->PSM_unit is out of range, or a FIFO channel's
 *                                     start/end address or watermarks are out of range or mis-ordered.
 **********************************************************************************************************************/
static fsp_err_t r_GTM_PSM_OPEN_param_checking (gtm_psm_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                timer_cfg_t const * const p_cfg)
{
 #if GTM_PSM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_PSM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);

    gtm_psm_extended_cfg_t const * p_extend = (gtm_psm_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(GTM_PSM_UNITS > (uint32_t) p_extend->PSM_unit, FSP_ERR_INVALID_ARGUMENT);

    fsp_err_t fifo_layout_err = r_gtm_fifo_layout_checking(&p_extend->fifo_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == fifo_layout_err, fifo_layout_err);
 #endif

    return FSP_SUCCESS;
}

/* PRQA S 1496 ++ # DP_MSR_R-21.15_UC1 */

/*******************************************************************************************************************/ /**
 * Validate FIFO channel RAM layout for R_GTM_PSM_OPEN.
 *
 * @param[in] p_fifo_cfg          Pointer to FIFO configuration for all channels.
 *
 * @retval FSP_SUCCESS                 Layout is valid.
 * @retval FSP_ERR_INVALID_ARGUMENT    A channel's addresses/watermarks are out of range or mis-ordered.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_fifo_layout_checking (const gtm_fifo_t * p_fifo_cfg)
{
    /* Channel 0-7 config structs are identical field-for-field (only the leading data-buffer member's name
     * differs); reference them as void * and copy into a genuinely gtm_fifo_channel_0_cfg_t-typed local
     * below instead of casting and dereferencing through an incompatible struct type (strict-aliasing UB). */
    const void * p_channel_cfg[GTM_PSM_CHANNELS] = /* PRQA S 3678 # Advisory R-8.13 */
    {
        &p_fifo_cfg->fifo_channel_0_cfg,
        &p_fifo_cfg->fifo_channel_1_cfg,
        &p_fifo_cfg->fifo_channel_2_cfg,
        &p_fifo_cfg->fifo_channel_3_cfg,
        &p_fifo_cfg->fifo_channel_4_cfg,
        &p_fifo_cfg->fifo_channel_5_cfg,
        &p_fifo_cfg->fifo_channel_6_cfg,
        &p_fifo_cfg->fifo_channel_7_cfg,
    };

    for (uint32_t channel = 0U; channel < GTM_PSM_CHANNELS; channel++)
    {
        gtm_fifo_channel_0_cfg_t cfg;
        (void) memcpy(&cfg, p_channel_cfg[channel], sizeof(cfg)); /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */

        uint32_t start    = cfg.fifo_start_addr;
        uint32_t end      = cfg.fifo_end_addr;
        uint32_t upper_wm = cfg.fifo_upper_watermark;             /* PRQA S 1710 # Advisory D-4.5 */
        uint32_t lower_wm = cfg.fifo_lower_watermark;             /* PRQA S 1710 # Advisory D-4.5 */

        FSP_ERROR_RETURN(FIFO_SIZE > start, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FIFO_SIZE > end, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(end >= start, FSP_ERR_INVALID_ARGUMENT);

        /* Watermarks are fill levels relative to the channel start: 0 <= WM <= END_ADDR - START_ADDR. */
        uint32_t max_watermark = end - start;

        FSP_ERROR_RETURN(upper_wm >= lower_wm, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(max_watermark >= upper_wm, FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

#endif                                                                                                        /* GTM_PSM_CFG_PARAM_CHECKING_ENABLE */

/*******************************************************************************************************************/ /**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to PSM instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_gtm_psm_call_callback (gtm_psm_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Get pointer to instance control block */
    gtm_psm_instance_ctrl_t * p_instance_ctrl = (gtm_psm_instance_ctrl_t *) p_ctrl;                           /* PRQA S 3678 # Advisory R-8.13 */
    timer_callback_args_t   * args            = p_instance_ctrl->p_callback_memory;
    timer_callback_args_t     callback_args   = {0};

    if (NULL == args)
    {
        /* Store callback arguments on stack when callback memory is not provided. */
        args = &callback_args;
    }

    args->event     = event;
    args->capture   = capture;
    args->p_context = p_instance_ctrl->p_context;

    p_instance_ctrl->p_callback(args);
}

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_PSM)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Get a pointer to the FIFO channel register block.
 *
 * @param[in]  p_fifo_unit_cls         Pointer to FIFO CLS register block.
 * @param[in]  channel                 FIFO channel number.
 *
 * @return Pointer to FIFO channel register block.
 **********************************************************************************************************************/
static inline volatile R_GTM0_FIFO_CLS_CH_Type * r_gtm_fifo_ch_ptr (volatile R_GTM0_FIFO_CLS_Type * p_fifo_unit_cls,
                                                                    uint32_t                        channel)
{
    return &p_fifo_unit_cls->CH[channel];
}

/*******************************************************************************************************************//**
 * Configure FIFO channel based on the provided configuration structure.
 *
 * @param[in]  p_fifo_channel_cls         Pointer to FIFO CLS register block.
 * @param[in]  channel                 FIFO channel number.
 * @param[in]  p_fifo_cfg              Pointer to FIFO configuration structure.
 *
 * @return Status of the operation.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_fifo_channel_config (volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls,
                                            uint32_t                           channel,
                                            const gtm_fifo_t                 * p_fifo_cfg)
{
    const void * p_cfg_void = NULL;
    fsp_err_t    err        = FSP_SUCCESS;

    switch (channel)
    {
        case 0:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_0_cfg;
            break;
        }

        case 1:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_1_cfg;
            break;
        }

        case 2:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_2_cfg;
            break;
        }

        case 3:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_3_cfg;
            break;
        }

        case 4:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_4_cfg;
            break;
        }

        case 5:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_5_cfg;
            break;
        }

        case 6:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_6_cfg;
            break;
        }

        case 7:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_7_cfg;
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    /* Channel 0-7 config structs are identical field-for-field (only the leading data-buffer member's name
     * differs); copy the bytes into a genuinely gtm_fifo_channel_0_cfg_t-typed local instead of casting and
     * dereferencing p_cfg_void through an incompatible struct type, which would be strict-aliasing UB. */
    gtm_fifo_channel_0_cfg_t cfg;
    (void) memcpy(&cfg, p_cfg_void, sizeof(cfg));                              /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */
    const gtm_fifo_channel_0_cfg_t * p_cfg = &cfg;

    p_fifo_channel_cls->FIFO_CH_CTRL_b.FLUSH = 1U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t timeout = GTM_PSM_HW_TIMEOUT;
    while ((0U != p_fifo_channel_cls->FIFO_CH_CTRL_b.FLUSH) && (0U < timeout)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        timeout--;
    }

    FSP_ERROR_RETURN(0U < timeout, FSP_ERR_TIMEOUT);

    p_fifo_channel_cls->FIFO_CH_CTRL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       ((uint32_t) p_cfg->fifo_ring_buffer_mode << 0U) |
                                       ((uint32_t) p_cfg->fifo_ram_access_priority << 1U) |
                                       ((uint32_t) p_cfg->fifo_flush_control << 2U) |
                                       ((uint32_t) p_cfg->fifo_ram_write_unlock << 3U);

    p_fifo_channel_cls->FIFO_CH_START_ADDR = p_cfg->fifo_start_addr;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_fifo_channel_cls->FIFO_CH_END_ADDR   = p_cfg->fifo_end_addr;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    timeout = GTM_PSM_HW_TIMEOUT;
    while ((0U != p_fifo_channel_cls->FIFO_CH_CTRL_b.FLUSH) && (0U < timeout)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        timeout--;
    }

    FSP_ERROR_RETURN(0U < timeout, FSP_ERR_TIMEOUT);

    p_fifo_channel_cls->FIFO_CH_UPPER_WM = p_cfg->fifo_upper_watermark;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_fifo_channel_cls->FIFO_CH_LOWER_WM = p_cfg->fifo_lower_watermark;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_fifo_channel_cls->FIFO_CH_IRQ_MODE = (uint32_t) p_cfg->fifo_irq_mode | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           ((uint32_t) p_cfg->fifo_dma_hysteresis_direction << 3U) |
                                           ((uint32_t) p_cfg->fifo_dma_hysteresis_enable << 2U);
    p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY = 0xFU;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Configure FIFO channel based on the provided configuration structure.
 *
 * @param[in]  p_fifo_channel_cls         Pointer to FIFO CLS register block.
 * @param[in]  channel                 FIFO channel number.
 * @param[in]  p_fifo_cfg              Pointer to FIFO configuration structure.
 *
 * @return Status of the operation.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_fifo_channel_config_enable_isr (volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls,
                                                       uint32_t                           channel,
                                                       const gtm_fifo_t                 * p_fifo_cfg)
{
    const void * p_cfg_void = NULL;
    fsp_err_t    err        = FSP_SUCCESS;

    switch (channel)
    {
        case 0:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_0_cfg;
            break;
        }

        case 1:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_1_cfg;
            break;
        }

        case 2:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_2_cfg;
            break;
        }

        case 3:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_3_cfg;
            break;
        }

        case 4:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_4_cfg;
            break;
        }

        case 5:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_5_cfg;
            break;
        }

        case 6:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_6_cfg;
            break;
        }

        case 7:
        {
            p_cfg_void = &p_fifo_cfg->fifo_channel_7_cfg;
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    /* Channel 0-7 config structs are identical field-for-field (only the leading data-buffer member's name
     * differs); copy the bytes into a genuinely gtm_fifo_channel_0_cfg_t-typed local instead of casting and
     * dereferencing p_cfg_void through an incompatible struct type, which would be strict-aliasing UB. */
    gtm_fifo_channel_0_cfg_t cfg;
    (void) memcpy(&cfg, p_cfg_void, sizeof(cfg));                                         /* PRQA S 1496 # DP_MSR_R-21.15_UC1 */
    const gtm_fifo_channel_0_cfg_t * p_cfg = &cfg;

    p_fifo_channel_cls->FIFO_CH_IRQ_EN = ((uint32_t) p_cfg->fifo_empty_interrupt << 0U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                         ((uint32_t) p_cfg->fifo_full_interrupt << 1U) |
                                         ((uint32_t) p_cfg->fifo_lower_watermark_interrupt << 2U) |
                                         ((uint32_t) p_cfg->fifo_upper_watermark_interrupt << 3U);

    p_fifo_channel_cls->FIFO_CH_EIRQ_EN = ((uint32_t) p_cfg->fifo_empty_error_interrupt << 0U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                          ((uint32_t) p_cfg->fifo_full_error_interrupt << 1U) |
                                          ((uint32_t) p_cfg->fifo_lower_watermark_error_interrupt << 2U) |
                                          ((uint32_t) p_cfg->fifo_upper_watermark_error_interrupt << 3U);

    return err;
}

/*******************************************************************************************************************//**
 * Issue the disable command for all 8 F2A streams and wait for the hardware to acknowledge it.
 * F2A_ENABLE is a command/self-clearing register: each stream's 2-bit field takes a command
 * (GTM_F2A_STREAM_ACTIVATION_DISABLE/ENABLE) and the hardware clears it back to 0 once processed, so this
 * writes the whole register in one shot (0x5555 = disable command replicated across all 8 fields) rather
 * than a per-stream bitfield assignment, which would read-modify-write the other streams' in-flight bits.
 *
 * @param[in]  p_f2a_cls         Pointer to F2A CLS register block.
 *
 * @retval FSP_SUCCESS                 All streams disabled.
 * @retval FSP_ERR_TIMEOUT             Timed out waiting for the disable command to be acknowledged.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_f2a_disable_all_streams (volatile R_GTM0_F2A_CLS_Type * p_f2a_cls)
{
    p_f2a_cls->F2A_ENABLE = 0x00005555U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t en;
    uint32_t timeout = GTM_PSM_HW_TIMEOUT;
    do
    {
        en = p_f2a_cls->F2A_ENABLE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        timeout--;
    } while ((0U != en) && (0U < timeout));

    FSP_ERROR_RETURN(0U == en, FSP_ERR_TIMEOUT);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Configure F2A channel based on the provided configuration structure.
 *
 * @param[in]  p_f2a_cls         Pointer to F2A CLS register block.
 * @param[in]  p_extend          Pointer to F2A extended configuration structure.
 *
 * @return Status of the operation.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_f2a_config (volatile R_GTM0_F2A_CLS_Type * p_f2a_cls, const gtm_psm_extended_cfg_t * p_extend)
{
    fsp_err_t err = r_gtm_f2a_disable_all_streams(p_f2a_cls);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Reset all streams */
    for (uint8_t i = 0; i < GTM_PSM_CHANNELS; i++)
    {
        p_f2a_cls->F2A_ARU_RD_FIFO_CH[i] = ARU_SAFE_ADDRESS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_f2a_cls->F2A_STR_CFG_CH[i]     = 0x00000000U;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_f2a_cls->F2A_CTRL =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          ((uint32_t) p_extend->f2a_cfg.f2a_channel_4_cfg.stream_control << 0U) |
                          ((uint32_t) p_extend->f2a_cfg.f2a_channel_5_cfg.stream_control << 2U) |
                          ((uint32_t) p_extend->f2a_cfg.f2a_channel_6_cfg.stream_control << 4U) |
                          ((uint32_t) p_extend->f2a_cfg.f2a_channel_7_cfg.stream_control << 6U);

    /* Config ARU address */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[0] = p_extend->f2a_cfg.f2a_channel_0_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[1] = p_extend->f2a_cfg.f2a_channel_1_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[2] = p_extend->f2a_cfg.f2a_channel_2_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[3] = p_extend->f2a_cfg.f2a_channel_3_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[4] = p_extend->f2a_cfg.f2a_channel_4_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[5] = p_extend->f2a_cfg.f2a_channel_5_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[6] = p_extend->f2a_cfg.f2a_channel_6_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_f2a_cls->F2A_ARU_RD_FIFO_CH[7] = p_extend->f2a_cfg.f2a_channel_7_cfg.aru_addr_fifo;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Config STR_CFG */
    p_f2a_cls->F2A_STR_CFG_CH[0] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_0_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_0_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[1] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_1_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_1_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[2] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_2_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_2_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[3] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_3_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_3_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[4] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_4_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_4_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[5] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_5_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_5_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[6] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_6_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_6_cfg.transfer_direction << 18U);
    p_f2a_cls->F2A_STR_CFG_CH[7] = ((uint32_t) p_extend->f2a_cfg.f2a_channel_7_cfg.transfer_mode << 16U) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   ((uint32_t) p_extend->f2a_cfg.f2a_channel_7_cfg.transfer_direction << 18U);

    /* Enable streams */
    p_f2a_cls->F2A_ENABLE =                                                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_0_cfg.stream_activation << 0U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_1_cfg.stream_activation << 2U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_2_cfg.stream_activation << 4U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_3_cfg.stream_activation << 6U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_4_cfg.stream_activation << 8U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_5_cfg.stream_activation << 10U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_6_cfg.stream_activation << 12U) |
                            ((uint32_t) p_extend->f2a_cfg.f2a_channel_7_cfg.stream_activation << 14U);

    return FSP_SUCCESS;
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
void gtm_psm_int_isr (gtm_psm_instance_ctrl_t * p_instance_ctrl, gtm_psm_fifo_channel_t channel) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
{
    volatile R_GTM0_FIFO_CLS_CH_Type * p_fifo_channel_cls =
        r_gtm_fifo_ch_ptr(p_instance_ctrl->p_fifo_unit_cls, (uint32_t) channel);

    /* Read the pending EMPTY/FULL/LWM/UWM sources before clearing so none are lost or misattributed. */
    uint32_t fifo_ch_irq_notify = p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY & 0xFU; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t fifo_ch_irq_en     = p_fifo_channel_cls->FIFO_CH_IRQ_EN & 0xFU;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t fifo_ch_eirq_en    = p_fifo_channel_cls->FIFO_CH_EIRQ_EN & 0xFU;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0U != (fifo_ch_irq_notify & fifo_ch_irq_en))
    {
        /* Write-1-to-clear only the sources that were actually read as pending on this channel. */
        p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY = fifo_ch_irq_notify; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            /* Report the source channel and the pending EMPTY/FULL/LWM/UWM bits to the application. */
            uint32_t capture = ((uint32_t) channel << 4U) | fifo_ch_irq_notify;
            r_gtm_psm_call_callback(p_instance_ctrl, TIMER_EVENT_CYCLE_END, capture);
        }
    }
    else if (0U != (fifo_ch_irq_notify & fifo_ch_eirq_en))
    {
        /* Write-1-to-clear only the sources that were actually read as pending on this channel. */
        p_fifo_channel_cls->FIFO_CH_IRQ_NOTIFY = fifo_ch_irq_notify; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            /* Report the source channel and the pending EMPTY/FULL/LWM/UWM bits to the application. */
            uint32_t capture = ((uint32_t) channel << 4U) | fifo_ch_irq_notify;
            r_gtm_psm_call_callback(p_instance_ctrl, TIMER_EVENT_CYCLE_END, capture);
        }
    }
    else
    {
        /* No enabled normal or error FIFO interrupt source is pending. */
    }
}
