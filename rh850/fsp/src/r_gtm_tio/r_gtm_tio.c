/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1_UC1 */
#include "r_gtm_tio.h"
#include "r_gtm.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_gtm_tio_common_open(gtm_tio_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);

static fsp_err_t r_gtm_tio_hardware_initialize(gtm_tio_instance_ctrl_t * const p_instance_ctrl);
static void      r_gtm_tio_irq_init(gtm_tio_instance_ctrl_t * const p_instance_ctrl);

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE

static fsp_err_t r_gtm_tio_validate_instance(gtm_tio_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const       p_cfg);

static fsp_err_t r_gtm_tio_update_source_validate(gtm_tio_p_cls * const      p_cls,
                                                  uint8_t const              group,
                                                  uint8_t const              c,
                                                  gtm_tio_update_src_t const update_src);

#endif                                 /* End of #if GTM_TIO_CFG_PARAM_CHECKING_ENABLE */

static fsp_err_t r_gtm_tio_input_selection(gtm_tio_instance_ctrl_t * const p_instance_ctrl);
static void      r_gtm_tio_resource_select_config(gtm_tio_instance_ctrl_t * const p_instance_ctrl);
static void      r_gtm_tio_resolution_select_config(gtm_tio_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_gtm_tio_channel_processing(gtm_tio_instance_ctrl_t * const p_instance_ctrl);
static void      r_gtm_tio_trigger_output_control(gtm_tio_instance_ctrl_t * const p_instance_ctrl);
static void      r_gtm_tio_initial_state_preload(gtm_tio_instance_ctrl_t * const p_instance_ctrl);

static void r_gtm_tio_pl_processing(gtm_tio_instance_ctrl_t * const p_instance_ctrl);

static fsp_err_t r_gtm_tio_get_update_source_frequency(gtm_tio_instance_ctrl_t * const p_instance_ctrl,
                                                       uint32_t * const                p_freq_hz);
static void r_gtm_tio_write_one_set(volatile uint32_t * const reg_s, uint32_t mask);
static void r_gtm_tio_write_one_clear(volatile uint32_t * const reg_c, uint32_t mask);
static void r_gtm_tio_callback(gtm_tio_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture);

/* ISRs. */
void gtm_tio_int_isr(gtm_tio_instance_ctrl_t * p_instance_ctrl, gtm_tio_intr_type_t int_factor); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* Quad state table: [CLS][GROUP][QUAD]. */
static gtm_tio_quad_state_t g_quad_state[GTM_TIO_CLS_COUNT][GTM_TIO_GROUP_COUNT_MAX][GTM_TIO_QUAD_COUNT_PER_GROUP];

/* Group stat table: [CLS][GROUP]. */
static gtm_tio_group_state_t g_group_state[GTM_TIO_CLS_COUNT][GTM_TIO_GROUP_COUNT_MAX];

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_tio_isr_context[GTM_TIO_ISR_MAX_ENTRIES]; /* PRQA S 1504 # Advisory R-8.7 */

/** GTM TIO Implementation of General Timer Driver */
const timer_api_t g_timer_on_gtm_tio =                  /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_TIO_Open,                  /* PRQA S 3635 ++ # Advisory R-17.12 */
    .start           = R_GTM_TIO_Start,
    .stop            = R_GTM_TIO_Stop,
    .reset           = R_GTM_TIO_Reset,
    .enable          = R_GTM_TIO_Enable,
    .disable         = R_GTM_TIO_Disable,
    .periodSet       = R_GTM_TIO_PeriodSet,
    .dutyCycleSet    = R_GTM_TIO_DutyCycleSet,
    .compareMatchSet = R_GTM_TIO_CompareMatchSet,
    .infoGet         = R_GTM_TIO_InfoGet,
    .statusGet       = R_GTM_TIO_StatusGet,
    .callbackSet     = R_GTM_TIO_CallbackSet,
    .close           = R_GTM_TIO_Close /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_TIO
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM TIO instance according to the configuration.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization was successful and timer has started.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_TIO_Open has already been called for this p_ctrl.
 * @retval FSP_ERR_INVALID_ARGUMENT    One or more configuration parameters are invalid or unsupported.
 * @retval FSP_ERR_UNSUPPORTED         Feature or configuration is not supported on this device.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t                 err             = FSP_SUCCESS;
    gtm_tio_instance_ctrl_t * p_instance_ctrl = (gtm_tio_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_TIO_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);

    /* Validate basic parameters. */
    err = r_gtm_tio_validate_instance(p_instance_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    /* Initializes control structure. */
    r_gtm_tio_common_open(p_instance_ctrl, p_cfg);

    /* Initialize hardware configuration. */
    err = r_gtm_tio_hardware_initialize(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Enable interrupt. */
    r_gtm_tio_irq_init(p_instance_ctrl);

    /* Mark driver as open. */
    p_instance_ctrl->open = GTM_TIO_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Starts the output.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Calculated channel mask is invalid
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Start (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tio_instance_ctrl_t * p_instance_ctrl = (gtm_tio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#else
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    uint8_t const cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const c             = p_instance_ctrl->hw_reg_cache.c;

    gtm_tio_p_cls * const         p_cls = p_instance_ctrl->hw_reg_cache.p_cls;
    gtm_tio_group_state_t * const p_gs  = &g_group_state[cluster_index][group];

    /* Build enable mask. If caller opted-in multi, enable all opened & multi-enabled channels. */
    uint32_t enable_mask = p_extend->gtm_tio_endis_multi_enable ? (p_gs->endis_common_mask & p_gs->opened_mask) :
                           GTM_TIO_ATOMIC_MASK((c)); /* PRQA S 3469 # Advisory D-4.9 */
#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE

    /* Bound to 8 channels per group. */
    FSP_ERROR_RETURN(0U == (enable_mask & ~0xFFUL), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Do not re-enable channels already started. */
    enable_mask &= ~p_gs->started_mask;

    if (0U == enable_mask)
    {
        return FSP_SUCCESS;
    }

    /* Request for enabling channel. */
    r_gtm_tio_write_one_set(&p_cls->TIO_SENDIS, enable_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Track started channels. */
    p_gs->started_mask |= enable_mask;

    if (p_extend->gtm_tio_gate_out_on_start)
    {
        /* Channel [x] use gating of Trigger Output events. */
        r_gtm_tio_write_one_set(&p_cls->TIO_STRIG_OUT_GATE_EN, enable_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* TIO_PL PL Trigger Output Control. */
        if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
        {
            /* Channel [x] use gating of PL Trigger Output events (PL_TRIG_OUT). */
            r_gtm_tio_write_one_set(&p_cls->TIO_SPLTRIG_OUT_GATE_EN, enable_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops the output.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                 Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Calculated channel mask is invalid
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Stop (timer_ctrl_t * const p_ctrl)                                          /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tio_instance_ctrl_t const * p_instance_ctrl = (gtm_tio_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t const cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const c             = p_instance_ctrl->hw_reg_cache.c;

    gtm_tio_p_cls * const         p_cls = p_instance_ctrl->hw_reg_cache.p_cls;
    gtm_tio_group_state_t * const p_gs  = &g_group_state[cluster_index][group];

    /* Build disable mask. Only disable channels that are currently started. */
    uint32_t disable_mask = p_extend->gtm_tio_endis_multi_enable ? (p_gs->endis_common_mask & p_gs->opened_mask) :
                            GTM_TIO_ATOMIC_MASK((c)); /* PRQA S 3469 # Advisory D-4.9 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE

    /* Bound to 8 channels per group. */
    FSP_ERROR_RETURN(0U == (disable_mask & ~0xFFUL), FSP_ERR_INVALID_ARGUMENT);
#endif

    disable_mask &= p_gs->started_mask;

    if (0U == disable_mask)
    {
        return FSP_SUCCESS;
    }

    /* Request for disabling channel. */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CENDIS, disable_mask);            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Channel [x] use no gating of Trigger Output events. */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CTRIG_OUT_GATE_EN, disable_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIO_PL PL Trigger Output Control. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        /* Channel [x] use no gating of PL Trigger Output events (PL_TRIG_OUT). */
        r_gtm_tio_write_one_clear(&p_cls->TIO_CPLTRIG_OUT_GATE_EN, disable_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Clear mask. */
    p_gs->started_mask &= ~disable_mask;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops counter, disables interrupts, disables output pins, and clears internal driver data.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Timer closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Close (timer_ctrl_t * const p_ctrl)                             /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_tio_instance_ctrl_t * p_instance_ctrl = (gtm_tio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t id_isr_context = (0U);

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Release per-quad state: decrement ref_count and clear latched configuration when it reaches 0. */
    uint8_t const cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const q             = p_instance_ctrl->hw_reg_cache.q;
    uint8_t const c             = p_instance_ctrl->hw_reg_cache.c;

    gtm_tio_p_cls * const         p_cls   = p_instance_ctrl->hw_reg_cache.p_cls;
    gtm_tio_p_cls_ch * const      p_ch    = p_instance_ctrl->hw_reg_cache.p_ch;
    gtm_tio_quad_state_t * const  p_state = &g_quad_state[cluster_index][group][q];
    gtm_tio_group_state_t * const p_gs    = &g_group_state[cluster_index][group];

    /* De-initialize interrupt for TIO channel. */
    p_ch->TIO_G_CH_IRQ_EN     = 0U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_IRQ_NOTIFY = GTM_TIO_IRQ_NOTIFY_VALID_MASK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Per-quad latch release */
    if (p_state->configured && (p_state->ref_count > 0U))
    {
        p_state->ref_count--;
        if (0U == p_state->ref_count)
        {
            p_state->configured         = false;
            p_state->qout_sel           = 0U;
            p_state->lut3               = 0U;
            p_state->lut3in_mask        = 0U;
            p_state->lut2_k3_configured = false;
            p_state->lut2_k3            = 0U;
        }
    }

    /* Per-group multi ForceUpdate release. */
    if (p_extend->gtm_tio_fupd_multi_enable)
    {
        p_gs->fupd_common_mask &= ~GTM_TIO_ATOMIC_MASK((c));                            /* PRQA S 3469 # Advisory D-4.9 */
    }

    /* Ensure ENDIS for this channel is cleared. */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CENDIS, GTM_TIO_ATOMIC_MASK((c)));            /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */

    /* Ensure TRIG_OUT gate is closed for this channel. */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CTRIG_OUT_GATE_EN, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */

    /* TIO_PL PL Trigger Output Control. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        /* Ensure PL_TRIG_OUT gate is closed for this channel. */
        r_gtm_tio_write_one_clear(&p_cls->TIO_CPLTRIG_OUT_GATE_EN, GTM_TIO_ATOMIC_MASK((c)));        /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    /* Clear per-channel trigger enables (per-channel CH_CTRL). */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_S_RE      = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_S_FE      = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_O_RE      = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_O_FE      = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_PREV_TRIG = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear INPUT/CYCLIC/INVERT bit of this channel. */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CINPUT_MODE, GTM_TIO_ATOMIC_MASK((c)));                    /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CCYCLIC_MODE, GTM_TIO_ATOMIC_MASK((c)));                   /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CINVERT, GTM_TIO_ATOMIC_MASK((c)));                        /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */

    /* Clear signal level. */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CS, GTM_TIO_ATOMIC_MASK((c)));                             /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    r_gtm_tio_write_one_clear(&p_cls->TIO_CO, GTM_TIO_ATOMIC_MASK((c)));                             /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */

    /* Update runtime masks. */
    p_gs->started_mask      &= ~GTM_TIO_ATOMIC_MASK((c));                                            /* PRQA S 3469 # Advisory D-4.9 */
    p_gs->opened_mask       &= ~GTM_TIO_ATOMIC_MASK((c));                                            /* PRQA S 3469 # Advisory D-4.9 */
    p_gs->endis_common_mask &= ~GTM_TIO_ATOMIC_MASK((c));                                            /* PRQA S 3469 # Advisory D-4.9 */

    /* Restore IRQ mode after all interrupt sources are disabled. */
    p_ch->TIO_G_CH_IRQ_MODE_b.IRQ_MODE = (uint32_t) GTM_TIO_IRQ_MODE_LEVEL;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting of TIO_PL (TIO Plus extension). */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        /* Reset the setting of TIO_PL (TIO Plus extension) Resolution Selection. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_UPD_EN = (uint32_t) GTM_TIO_PLUS_PL_TRIG_OUT_UPD_EN_PL_UPDATE;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Reset the setting of TIO_PL (TIO Plus extension) Trigger Output Control. */
        p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_PL_EVT          = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_PREV_PL_TRIG    = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_S_RE         = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_S_FE         = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_O_RE         = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_O_FE         = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_PREV_TRIG    = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_PL_EVT       = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_PREV_PL_TRIG = (uint32_t) GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Software reset of the TIO_PL Processing block. Reset TIO_Plus resources of channel [x]. */
        r_gtm_tio_write_one_clear(&p_cls->TIO_PL_SWRST, GTM_TIO_ATOMIC_MASK((c)));                             /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    if (p_gs->ref_count > 0U)
    {
        p_gs->ref_count--;
        if (0U == p_gs->ref_count)
        {
            /* Last channel in the group: clear group-shared resource selection. */
            uint32_t const pos6 = (uint32_t) GTM_TIO_SEL_RSEL_CTRL1_CLKEN6_SHIFT + (uint32_t) group;
            uint32_t const pos7 = (uint32_t) GTM_TIO_SEL_RSEL_CTRL1_CLKEN7_SHIFT + (uint32_t) group;
            p_cls->TIO_RSEL_CTRL1 &= ~(((uint32_t) 1U << pos6) | ((uint32_t) 1U << pos7)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
            {
                uint32_t const tb1_pos = (uint32_t) GTM_TIO_RSEL_CTRL2_SEL_TB1_OFFSET + (uint32_t) group;
                uint32_t const tb2_pos = (uint32_t) GTM_TIO_RSEL_CTRL2_SEL_TB2_OFFSET + (uint32_t) group;
                p_cls->TIO_RSEL_CTRL2 &= ~(((uint32_t) 1U << tb1_pos) | ((uint32_t) 1U << tb2_pos)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_gs->fupd_common_mask = 0U;
        }
    }

    /* Clear interrupt-cause tracking. */
    p_instance_ctrl->interrupt_cause_latest      = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_NONE;
    p_instance_ctrl->interrupt_cause_accumulated = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_NONE;

    id_isr_context =
        (uint8_t) GTM_TIO_ISR_CTX_INDEX((p_instance_ctrl->hw_reg_cache.cluster_index), /* PRQA S 3469 # Advisory D-4.9 */
                                        (p_instance_ctrl->hw_reg_cache.group),
                                        (p_instance_ctrl->hw_reg_cache.c));

    gp_gtm_tio_isr_context[id_isr_context] = NULL;

    p_instance_ctrl->open = GTM_TIO_CLOSE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset TIO Register.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_ERR_UNSUPPORTED         Reset is not supported for GTM TIO.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Reset (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIO_Enable is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIO_Disable is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_ERR_UNSUPPORTED         Period setting is not supported for GTM TIO.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @retval FSP_ERR_UNSUPPORTED         Duty cycle setting is not supported for GTM TIO.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Gets timer information and stores it in the provided pointer p_info.
 *
 * The returned clock_frequency is calculated from the TIO channel update source selected by
 * TIO[i]_G[g]_CH[c]_CTRL.UPDATE_SRC.
 *
 * This API supports GTM_TIO_UPDATE_SRC_RS_CLKEN_0 through GTM_TIO_UPDATE_SRC_RS_CLKEN_7 only when the selected
 * RS_CLKEN source is backed by CCM_CLK_RES[0..7]. RS_CLKEN_6 and RS_CLKEN_7 remapped to local TRIG_OUT[6]/[7]
 * are not supported.
 *
 * Trigger/event based update sources such as TRIG_OUT, TRIG_OUT_PREV, PL_EVT, PL_TRIG_OUT_PREV, SYSCLK, OFF,
 * or reserved sources are not calculated by this API.
 *
 * @retval FSP_SUCCESS              Period, count direction, and frequency stored in p_info.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The instance control structure is not opened.
 * @retval FSP_ERR_UNSUPPORTED      The selected update source cannot be calculated by this API.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t                 err             = FSP_SUCCESS;
    gtm_tio_instance_ctrl_t * p_instance_ctrl = (gtm_tio_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* TIO does not use a free-running up/down counter.
     * Report one selected update-source event as one logical period unit.
     */
    p_info->period_counts   = 1U;
    p_info->count_direction = TIMER_DIRECTION_UP;
    p_info->clock_frequency = 0U;

    /* Resolve and return the frequency of the selected UPDATE_SRC. */
    err = r_gtm_tio_get_update_source_frequency(p_instance_ctrl, &p_info->clock_frequency);

    return err;
}

/*******************************************************************************************************************//**
 * Get the current Shift counter value and store it in provided pointer p_status.
 *
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)    /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tio_instance_ctrl_t const * p_instance_ctrl = (gtm_tio_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    uint8_t const                       cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const                       group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const                       c             = p_instance_ctrl->hw_reg_cache.c;
    gtm_tio_p_cls_ch * const            p_ch          = p_instance_ctrl->hw_reg_cache.p_ch; /* PRQA S 3678 # Advisory R-8.13 */
    gtm_tio_group_state_t const * const p_gs          = &g_group_state[cluster_index][group];
    uint32_t const                      channel_mask  = GTM_TIO_ATOMIC_MASK((c));           /* PRQA S 3469 # Advisory D-4.9 */
    p_status->counter = (uint32_t) p_ch->TIO_G_CH_SHIFTCNT_b.CNT;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->state   = (0U != (p_gs->started_mask & channel_mask)) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the compare value to compare register that could used to generate a correspond compare interrupt.
 * Implements @ref timer_api_t::compareMatchSet.
 *
 * @retval FSP_ERR_UNSUPPORTED         Compare match is not supported for GTM TIO.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                     uint32_t const              compare_match_value,
                                     timer_compare_match_t const match_channel)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(compare_match_value);
    FSP_PARAMETER_NOT_USED(match_channel);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Generate Pseudo TIO interrupt.
 *
 * @retval FSP_SUCCESS                 Pseudo interrupt generated successfully.
 * @retval FSP_ERR_UNSUPPORTED         Requested interrupt source is not supported.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_GeneratePseudoIntr (timer_ctrl_t const * p_ctrl, gtm_tio_intr_type_t intr_source) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    gtm_tio_instance_ctrl_t const * p_instance_ctrl = (gtm_tio_instance_ctrl_t const *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Cached pointers / indices. */
    gtm_tio_p_cls_ch * const p_ch = p_instance_ctrl->hw_reg_cache.p_ch;

    uint32_t old_rf_prot;

    /* Plus-only guard for PL_EVT (bit 5). */
    if (GTM_TIO_INTR_TYPE_TRG_PL_EVT_IRQ == intr_source)
    {
        FSP_ERROR_RETURN(GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus,
                         FSP_ERR_UNSUPPORTED);
    }

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    old_rf_prot = R_GTM0->GTM0_CTRL_b.RF_PROT;                           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of GTM global register disabled. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = GTM_TIO_GLOBAL_WRITE_PROTECT_DISABLE;  /* PRQA S 0662, 0306 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-11.4 */

    /* Trigger interrupt via software. */
    p_ch->TIO_G_CH_IRQ_FORCINT = GTM_TIO_IRQ_FORCINT_BIT((intr_source)); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */

    /* Write-protection of GTM global register enabled. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = old_rf_prot;                           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Returns interrupt-cause information for the TIO channel.
 *
 * - latest: Most recent single dispatcher cause latched by ISR.
 * - accumulated: Sticky OR of all causes since open/last clear; is_multi is derived from this mask.
 *
 * This API does not read the live hardware IRQ_NOTIFY register. It returns driver-latched software state.
 *
 * @param[in]  p_ctrl            Control block of this instance.
 * @param[out] p_status          Receives masks and decoded flags/summary (SW-latched).
 * @param[in]  clear_accumulated Clear the sticky OR after copying to p_status if true.
 *
 * @retval FSP_SUCCESS           Information returned successfully.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_InterruptCauseGet (timer_ctrl_t * const               p_ctrl,   /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                       gtm_tio_interrupt_status_t * const p_status,
                                       bool                               clear_accumulated)
{
    gtm_tio_instance_ctrl_t * p_instance_ctrl = (gtm_tio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    uint32_t latest;
    uint32_t accumulated;

    /* Snapshot and optionally clear accumulated causes atomically against the ISR. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    latest      = p_instance_ctrl->interrupt_cause_latest;
    accumulated = p_instance_ctrl->interrupt_cause_accumulated;
    if (clear_accumulated)
    {
        p_instance_ctrl->interrupt_cause_accumulated = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_NONE;
    }

    FSP_CRITICAL_SECTION_EXIT;

    p_status->latest      = latest;
    p_status->accumulated = accumulated;

    p_status->s_rising_edge  = (0U != (latest & (uint32_t) GTM_TIO_INTERRUPT_CAUSE_S_RE));
    p_status->s_falling_edge = (0U != (latest & (uint32_t) GTM_TIO_INTERRUPT_CAUSE_S_FE));
    p_status->o_rising_edge  = (0U != (latest & (uint32_t) GTM_TIO_INTERRUPT_CAUSE_O_RE));
    p_status->o_falling_edge = (0U != (latest & (uint32_t) GTM_TIO_INTERRUPT_CAUSE_O_FE));
    p_status->update         = (0U != (latest & (uint32_t) GTM_TIO_INTERRUPT_CAUSE_UPDATE));
    p_status->pl_evt         = (0U != (latest & (uint32_t) GTM_TIO_INTERRUPT_CAUSE_PL_EVT));

    p_status->has_s_edge   = (p_status->s_rising_edge || p_status->s_falling_edge);
    p_status->has_o_edge   = (p_status->o_rising_edge || p_status->o_falling_edge);
    p_status->has_any_edge = (p_status->has_s_edge || p_status->has_o_edge);

    p_status->is_update_only = (p_status->update &&
                                !p_status->has_any_edge &&
                                !p_status->pl_evt);

    p_status->is_edge_only = (p_status->has_any_edge &&
                              !p_status->update &&
                              !p_status->pl_evt);

    /* latest is one dispatcher cause; accumulated may contain multiple causes. */
    p_status->is_multi = ((accumulated & (accumulated - 1U)) != 0U);

    if (p_status->is_multi)
    {
        p_status->summary = GTM_TIO_INTERRUPT_CAUSE_SUMMARY_MULTI;
    }
    else if (p_status->has_s_edge)
    {
        p_status->summary = GTM_TIO_INTERRUPT_CAUSE_SUMMARY_S_EDGE;
    }
    else if (p_status->has_o_edge)
    {
        p_status->summary = GTM_TIO_INTERRUPT_CAUSE_SUMMARY_O_EDGE;
    }
    else if (p_status->update)
    {
        p_status->summary = GTM_TIO_INTERRUPT_CAUSE_SUMMARY_UPDATE;
    }
    else if (p_status->pl_evt)
    {
        p_status->summary = GTM_TIO_INTERRUPT_CAUSE_SUMMARY_PL_EVT;
    }
    else
    {
        p_status->summary = GTM_TIO_INTERRUPT_CAUSE_SUMMARY_NONE;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_CallbackSet (timer_ctrl_t * const          p_ctrl,              /* PRQA S 1505 # Advisory R-8.7 */
                                 void (                      * p_callback)(timer_callback_args_t * p_arg),
                                 void * const                  p_context,           /* PRQA S 3673 # Advisory R-8.13 */
                                 timer_callback_args_t * const p_callback_memory)
{
    gtm_tio_instance_ctrl_t * p_instance_ctrl = (gtm_tio_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Issue a software update pulse (FUPD) for this channel or for the multi-channel group.
 *
 * This function writes to TIO[i]_FUPD to generate a software-based UPDATE pulse.
 * The UPDATE pulse triggers the update of output register (TIO[i]_O) or sampling register (TIO[i]_S)
 * according to the configured resolution selection (UPDATE_SRC) of the channel.
 *
 * Multi-channel behavior (caller-gated):
 * - If multi ForceUpdate is NOT enabled for the caller channel, a single update pulse is issued
 *   for the caller channel only.
 * - If multi ForceUpdate is enabled for the caller channel, update pulses are issued for all channels
 *   that enabled multi ForceUpdate in the same (CLS, GROUP).
 *
 * @note The effective UPDATE pulse width depends on hardware behavior. If a forced update overlaps with another
 *       selected update source event, the high pulse may be longer than one TIO system clock cycle.
 *
 * @param[in] p_ctrl  Pointer to the control block for this instance.
 *
 * @retval FSP_SUCCESS                  Update pulse request was issued successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Internal mask is out of supported range for this device configuration.
 * @retval FSP_ERR_NOT_ENABLED          The channel is not started before force update.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIO_ForceUpdate (timer_ctrl_t * const p_ctrl)                                   /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_tio_instance_ctrl_t const * p_instance_ctrl = (gtm_tio_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TIO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t const cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const c             = p_instance_ctrl->hw_reg_cache.c;

    gtm_tio_p_cls * const         p_cls = p_instance_ctrl->hw_reg_cache.p_cls;
    gtm_tio_group_state_t const * p_gs  = &g_group_state[cluster_index][group];

    uint32_t const bit_self          = ((uint32_t) 1U << c);
    uint32_t       force_update_mask = 0U;

    if (!p_extend->gtm_tio_fupd_multi_enable)
    {
        /* Single force update requires the caller channel to be started. */
        FSP_ERROR_RETURN(0U != (p_gs->started_mask & bit_self), FSP_ERR_NOT_ENABLED);
        force_update_mask = bit_self;
    }
    else
    {
        /* Multi force update: only issue for channels that are both in multi mask and already started. */
        force_update_mask = (p_gs->fupd_common_mask & p_gs->started_mask);

        /* If mask is empty, fallback to caller but still require it to be started. */
        if (0U == force_update_mask)
        {
            FSP_ERROR_RETURN(0U != (p_gs->started_mask & bit_self), FSP_ERR_NOT_ENABLED);
            force_update_mask = bit_self;
        }
    }

    /* Force update. */
    p_cls->TIO_FUPD = force_update_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/** @} (end addtogroup GTM_TIO) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration, base register and base address for TIO module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_gtm_tio_common_open (gtm_tio_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Cache base register pointer. */
    p_instance_ctrl->hw_reg_cache.p_reg = (gtm_tio_p_reg *) R_GTM0_TIO; /* PRQA S 0306 # Advisory R-11.4 */

    /* Cache indices derived from configuration. */
    p_instance_ctrl->hw_reg_cache.cluster_index = (uint8_t) p_extend->gtm_tio_instance;
    p_instance_ctrl->hw_reg_cache.channel       = (uint8_t) p_cfg->channel;

    p_instance_ctrl->hw_reg_cache.group =
        (uint8_t) (p_instance_ctrl->hw_reg_cache.channel / GTM_TIO_CHANNELS_PER_GROUP);
    p_instance_ctrl->hw_reg_cache.c =
        (uint8_t) (p_instance_ctrl->hw_reg_cache.channel % GTM_TIO_CHANNELS_PER_GROUP);
    p_instance_ctrl->hw_reg_cache.q = (uint8_t) (p_instance_ctrl->hw_reg_cache.c / 4U);
    p_instance_ctrl->hw_reg_cache.k = (uint8_t) (p_instance_ctrl->hw_reg_cache.c % 4U);

    /* Cache register block pointers using decoded indices. */
    p_instance_ctrl->hw_reg_cache.p_cls =
        &p_instance_ctrl->hw_reg_cache.p_reg->CLS[p_instance_ctrl->hw_reg_cache.cluster_index];
    p_instance_ctrl->hw_reg_cache.p_g    = &p_instance_ctrl->hw_reg_cache.p_cls->G[p_instance_ctrl->hw_reg_cache.group];
    p_instance_ctrl->hw_reg_cache.p_ch   = &p_instance_ctrl->hw_reg_cache.p_g->CH[p_instance_ctrl->hw_reg_cache.c];
    p_instance_ctrl->hw_reg_cache.p_isel = &p_instance_ctrl->hw_reg_cache.p_g->ISEL[p_instance_ctrl->hw_reg_cache.q];

    /* Get the state of bit field TIO_PLUS in TIO[i]_HW_CONF register. */
    p_instance_ctrl->hw_reg_cache.tio_plus = p_instance_ctrl->hw_reg_cache.p_cls->TIO_HW_CONF_b.TIO_PLUS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Initialize interrupt-cause tracking. */
    p_instance_ctrl->interrupt_cause_latest      = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_NONE;
    p_instance_ctrl->interrupt_cause_accumulated = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_NONE;

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Initialize hardware configuration for TIO module.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 *
 * @retval FSP_SUCCESS               Hardware initialized successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid configuration or unsupported setting.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_tio_hardware_initialize (gtm_tio_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached indices / pointers (may be used by the called helpers). */
    uint8_t const cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const c             = p_instance_ctrl->hw_reg_cache.c;

    gtm_tio_group_state_t * const p_gs = &g_group_state[cluster_index][group];
    uint32_t const                bit  = GTM_TIO_ATOMIC_MASK((c)); /* PRQA S 3469 # Advisory D-4.9 */

    /* 1. Input Selection: ISEL channel-level. */
    err = r_gtm_tio_input_selection(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* 2. Resource Selection: RS_CLKEN[g]. */
    if (0U == p_gs->ref_count)
    {
        /* RSEL_CTRL1/2 are shared by all channels in this group. */
        r_gtm_tio_resource_select_config(p_instance_ctrl);
    }

    /* 3. Resolution Selection: UPDATE_SRC. */
    r_gtm_tio_resolution_select_config(p_instance_ctrl);

    /* 4. Channel Processing. */
    err = r_gtm_tio_channel_processing(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* 5. Preload initial sampled/output levels before enabling trigger sources. */
    r_gtm_tio_initial_state_preload(p_instance_ctrl);

    /* 6. Trigger Output Control. */
    r_gtm_tio_trigger_output_control(p_instance_ctrl);

    /* 7. TIO_PL Processing. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        r_gtm_tio_pl_processing(p_instance_ctrl);
    }

    /* Mark channel opened, not started yet. */
    p_gs->opened_mask  |= bit;
    p_gs->started_mask &= ~bit;

    /* Join multi start/stop mask when requested. */
    if (p_extend->gtm_tio_endis_multi_enable)
    {
        p_gs->endis_common_mask |= bit;
    }

    /* Join multi ForceUpdate mask when requested. */
    if (p_extend->gtm_tio_fupd_multi_enable)
    {
        p_gs->fupd_common_mask |= bit;
    }

    /* Increase group ref_count. */
    if (p_gs->ref_count < 0xFFU)
    {
        p_gs->ref_count++;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Enable IRQ for TIO module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 *
 * @retval FSP_SUCCESS               IRQ initialized successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid group or configuration.
 * @retval FSP_ERR_UNSUPPORTED       IRQ configuration not supported.
 **********************************************************************************************************************/
static void r_gtm_tio_irq_init (gtm_tio_instance_ctrl_t * const p_instance_ctrl)
{
    gtm_tio_extended_cfg_t const * p_extend =
        (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    gtm_tio_p_cls_ch * const p_ch = p_instance_ctrl->hw_reg_cache.p_ch;

    uint8_t const id_isr_context =
        (uint8_t) GTM_TIO_ISR_CTX_INDEX((p_instance_ctrl->hw_reg_cache.cluster_index), /* PRQA S 3469 # Advisory D-4.9 */
                                        (p_instance_ctrl->hw_reg_cache.group),
                                        (p_instance_ctrl->hw_reg_cache.c));

    /* Save TIO channel context for GTM common interrupt dispatcher. */

    gp_gtm_tio_isr_context[id_isr_context] = p_instance_ctrl;

    /* Clear old pending flags before enabling interrupts. */
    p_ch->TIO_G_CH_IRQ_NOTIFY = GTM_TIO_IRQ_NOTIFY_VALID_MASK;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_ch->TIO_G_CH_IRQ_EN_b.S_RE_IRQ_EN   = (uint32_t) p_extend->gtm_tio_s_re_irq_en;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_IRQ_EN_b.S_FE_IRQ_EN   = (uint32_t) p_extend->gtm_tio_s_fe_irq_en;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_IRQ_EN_b.O_RE_IRQ_EN   = (uint32_t) p_extend->gtm_tio_o_re_irq_en;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_IRQ_EN_b.O_FE_IRQ_EN   = (uint32_t) p_extend->gtm_tio_o_fe_irq_en;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIO_G_CH_IRQ_EN_b.UPDATE_IRQ_EN = (uint32_t) p_extend->gtm_tio_update_irq_en;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        p_ch->TIO_G_CH_IRQ_EN_b.PL_EVT_IRQ_EN = (uint32_t) p_extend->gtm_tio_pl_evt_irq_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_ch->TIO_G_CH_IRQ_MODE = (uint32_t) p_extend->gtm_tio_irq_mode;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

#if GTM_TIO_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************//**
 * Validate instance for TIO module.
 *
 * @param[in]  p_instance_ctrl   Pointer to the TIO instance control block.
 * @param[in]  p_cfg             Pointer to the timer configuration structure.
 *
 * @retval FSP_SUCCESS               Instance configuration is valid.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid instance number or configuration.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_tio_validate_instance (gtm_tio_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                              timer_cfg_t const * const       p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    FSP_PARAMETER_NOT_USED(p_instance_ctrl);

    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t const cluster_index = (uint8_t) p_extend->gtm_tio_instance;
    uint8_t const channel       = p_cfg->channel;

    uint32_t const max_channels =
        ((uint32_t) GTM_TIO_GROUP_COUNT_MAX) * ((uint32_t) GTM_TIO_CHANNELS_PER_GROUP);

    /* Guard array bounds. */
    FSP_ERROR_RETURN(cluster_index < GTM_TIO_CLS_COUNT, FSP_ERR_INVALID_ARGUMENT);

    /* Reject clusters not present on the device.. */
    FSP_ERROR_RETURN(GTM_TIO_CLS_IS_VALID((cluster_index)), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469, 0499 # Advisory D-4.9, DP_MSR_R-12.2_UC1 */

    /* Validate global channel index. */
    FSP_ERROR_RETURN(((uint32_t) channel) < max_channels, FSP_ERR_INVALID_ARGUMENT);

    uint8_t const group = (uint8_t) (channel / GTM_TIO_CHANNELS_PER_GROUP);
    uint8_t const c     = (uint8_t) (channel % GTM_TIO_CHANNELS_PER_GROUP);
    uint8_t const q     = (uint8_t) (c / 4U);

    /* Fix Group. */
 #if (GTM_TIO_GROUP_COUNT_MAX > 1U)
    FSP_ERROR_RETURN((group < GTM_TIO_GROUP_COUNT_MAX), FSP_ERR_INVALID_ARGUMENT);
 #endif

    /* Input selection: LUT3. */
    /* Boundary rules for QOUT_SEL */
    uint8_t const last_group = (uint8_t) (GTM_TIO_GROUP_COUNT_MAX - 1U);

    if (GTM_TIO_QOUT_SEL_ISEL_QOUT_PREV_Q == p_extend->gtm_tio_quad.qout_sel)
    {
        /* Previous QOUT source does not exist for the first input selection block (g=0, q=0). */
        FSP_ERROR_RETURN(!((0U == group) && (0U == q)), FSP_ERR_INVALID_ARGUMENT);
    }

    if (GTM_TIO_QOUT_SEL_ISEL_QOUT_NEXT_Q == p_extend->gtm_tio_quad.qout_sel)
    {
        /* Forbid NEXT(q=1,g=last) because g+1 does not exist. */
        FSP_ERROR_RETURN(!((last_group == group) && (1U == q)), FSP_ERR_INVALID_ARGUMENT);
    }

    gtm_tio_p_reg * p_reg = (gtm_tio_p_reg *) R_GTM0_TIO; /* PRQA S 0306 # Advisory R-11.4 */
    gtm_tio_p_cls * p_cls = &p_reg->CLS[cluster_index];

    /* Validate update source.*/
    err = r_gtm_tio_update_source_validate(p_cls, group, c, p_extend->gtm_tio_update_src);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return err;
}

/*******************************************************************************************************************//**
 * Validate update source for TIO module.
 *
 * @param[in]  p_cls         TIO Cluster.
 * @param[in]  group         TIO Group.
 * @param[in]  c             TIO channel.
 * @param[in]  update_src    TIO update source.
 *
 * @retval FSP_SUCCESS               Update source is valid.
 * @retval FSP_ERR_INVALID_ARGUMENT  Update source is not supported or invalid.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_tio_update_source_validate (gtm_tio_p_cls * const      p_cls, /* PRQA S 3673 # Advisory R-8.13 */
                                                   uint8_t const              group,
                                                   uint8_t const              c,
                                                   gtm_tio_update_src_t const update_src)
{
    /*
     * Optional allow-list: allow 0..11, 14, 15 only.
     * This check does not depend on hardware state, so keep it before TIO_HW_CONF access.
     */
    if (!((update_src <= (gtm_tio_update_src_t) GTM_TIO_UPDATE_SRC_PL_TRIG_OUT_PREV) ||
          (update_src == (gtm_tio_update_src_t) GTM_TIO_UPDATE_SRC_OFF) ||
          (update_src == (gtm_tio_update_src_t) GTM_TIO_UPDATE_SRC_SYSCLK)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /*
     * For (g=0,c=0), TRIG_OUT_PREV is tied to 0:
     * forbid it to avoid silent no-update.
     * This check also does not depend on TIO_PLUS.
     */
    if ((0U == group) && (0U == c))
    {
        if (update_src == (gtm_tio_update_src_t) GTM_TIO_UPDATE_SRC_TRIG_OUT_PREV)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    /*
     * TIO Basic: reject Plus-only sources.
     * Read TIO_PLUS only after checks that can return without hardware access.
     */
    uint8_t const tio_plus = (uint8_t) p_cls->TIO_HW_CONF_b.TIO_PLUS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    bool const is_tio_plus_update_source = ((GTM_TIO_UPDATE_SRC_PL_EVT == update_src) ||
                                            (GTM_TIO_UPDATE_SRC_PL_TRIG_OUT_PREV == update_src));

    if ((GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE != tio_plus) && is_tio_plus_update_source)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return FSP_SUCCESS;
}

#endif                                                                                       /* End of #if GTM_TIO_CFG_PARAM_CHECKING_ENABLE */

/*******************************************************************************************************************//**
 * Input Selection Configuration.
 *
 * Programs shared quad-level fields in CTRL2 and channel-local fields in CTRL1.
 * The configuration is treated as one transaction:
 * - validate and canonicalize quad-shared fields
 * - validate owner policy for LUT2_3 when QOUT_SEL = LUT2OUT
 * - commit g_quad_state only after successful completion
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 *
 * @retval FSP_SUCCESS               Input selection configured successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid or conflicting input-selection configuration.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_tio_input_selection (gtm_tio_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls_isel * const p_isel = p_instance_ctrl->hw_reg_cache.p_isel;

    uint8_t const cluster_index = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const group         = p_instance_ctrl->hw_reg_cache.group;
    uint8_t const q             = p_instance_ctrl->hw_reg_cache.q;
    uint8_t const k             = p_instance_ctrl->hw_reg_cache.k;

    /* Per-quad latched state. */
    gtm_tio_quad_state_t * const p_state    = &g_quad_state[cluster_index][group][q];
    gtm_tio_quad_state_t         next_state = *p_state;

    /* Decode requested quad-shared fields. */
    gtm_tio_qout_sel_t const req_qout_sel        = p_extend->gtm_tio_quad.qout_sel;
    uint8_t const            req_lut3_raw        = (uint8_t) p_extend->gtm_tio_quad.lut3_mode;
    uint8_t const            req_lut3in_mask_raw =
        GTM_TIO_PACK_LUT3IN_MASK((p_extend->gtm_tio_quad.lut3in_sel[0]), /* PRQA S 3469 # Advisory D-4.9 */
                                 (p_extend->gtm_tio_quad.lut3in_sel[1]),
                                 (p_extend->gtm_tio_quad.lut3in_sel[2]));

    /* Canonicalize inactive LUT3-related fields. */
    uint8_t eff_lut3        = req_lut3_raw;
    uint8_t eff_lut3in_mask = req_lut3in_mask_raw;

    if (GTM_TIO_QOUT_SEL_LUT3OUT != req_qout_sel)
    {
        eff_lut3        = 0U;
        eff_lut3in_mask = 0U;
    }

    /* Prepare requested owner LUT2_3 value if QOUT source is LUT2OUT[u+3]. */
    uint8_t const desired_lut2_k3 = ((uint8_t) p_extend->gtm_tio_quad.qout_lut2_mode_k3) & 0x0FU;
    uint8_t const local_lut2_mode = ((uint8_t) p_extend->gtm_tio_lut2_mode) & 0x0FU;
    uint8_t const local_out_sel   = ((uint8_t) p_extend->gtm_tio_out_sel) & 0x01U;

    /* Validate quad-shared state. */
    if (!next_state.configured)
    {
        next_state.configured  = true;
        next_state.qout_sel    = (uint8_t) req_qout_sel;
        next_state.lut3        = eff_lut3;
        next_state.lut3in_mask = eff_lut3in_mask;
        next_state.ref_count   = 1U;
    }
    else
    {
        if ((next_state.qout_sel != (uint8_t) req_qout_sel) ||
            (next_state.lut3 != eff_lut3) ||
            (next_state.lut3in_mask != eff_lut3in_mask))
        {
            err = FSP_ERR_INVALID_ARGUMENT;

            return err;
        }

        if (next_state.ref_count < 0xFFU)
        {
            next_state.ref_count++;
        }
    }

    /* Validate and prepare quad-owned LUT2_3 when QOUT source is LUT2OUT[u+3]. */
    bool program_owner_lut2_k3 = false;

    if (GTM_TIO_QOUT_SEL_LUT2OUT == req_qout_sel)
    {
        /* If current channel is k=3, its local LUT2 setting must match the quad-owned LUT2_3. */
        if ((3U == k) && (local_lut2_mode != desired_lut2_k3))
        {
            err = FSP_ERR_INVALID_ARGUMENT;

            return err;
        }

        if (!next_state.lut2_k3_configured)
        {
            next_state.lut2_k3_configured = true;
            next_state.lut2_k3            = desired_lut2_k3;
            program_owner_lut2_k3         = true;
        }
        else
        {
            if (next_state.lut2_k3 != desired_lut2_k3)
            {
                err = FSP_ERR_INVALID_ARGUMENT;

                return err;
            }
        }
    }

    /* Program CTRL2 only on first owner of this quad. */
    if (!p_state->configured)
    {
        uint32_t reg2 = p_isel->TIO_G_ISEL_CTRL2;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        reg2 &= ~GTM_TIO_ISEL_CTRL2_WRITE_MASK;
        reg2 |= GTM_TIO_ISEL_CTRL2_VALUE((eff_lut3), (req_qout_sel), (eff_lut3in_mask)); /* PRQA S 3469 # Advisory D-4.9 */

        p_isel->TIO_G_ISEL_CTRL2 = reg2;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Program quad-owned LUT2_3 if required and not already configured.
     * If the current channel is k=3, this will be folded into the local CTRL1 write below.
     */
    if (program_owner_lut2_k3 && (3U != k))
    {
        uint32_t reg1 = p_isel->TIO_G_ISEL_CTRL1;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        reg1 &= ~GTM_TIO_ISEL_CTRL1_LUT2_FIELD_MASK((3U));                           /* PRQA S 3469 # Advisory D-4.9 */
        reg1 |= ((uint32_t) desired_lut2_k3 << GTM_TIO_ISEL_CTRL1_LUT2_SHIFT((3U))); /* PRQA S 3469 # Advisory D-4.9 */
        reg1 |= GTM_TIO_ISEL_CTRL1_WRITE_EN_FIELD_MASK((3U));                        /* WRITE_EN3 */ /* PRQA S 3469 # Advisory D-4.9 */

        p_isel->TIO_G_ISEL_CTRL1 = reg1;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Program local LUT2_k and OUT_SEL_k for the current channel.
     * If k=3 and QOUT source is LUT2OUT[u+3], the local write also owns/programs LUT2_3.
     */
    {
        uint32_t reg1 = p_isel->TIO_G_ISEL_CTRL1;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        reg1 &= ~(GTM_TIO_ISEL_CTRL1_LUT2_FIELD_MASK((k)) |                          /* PRQA S 3469 # Advisory D-4.9 */
                  GTM_TIO_ISEL_CTRL1_OUT_SEL_FIELD_MASK((k)));                       /* PRQA S 3469 # Advisory D-4.9 */
        reg1 |= ((uint32_t) local_lut2_mode << GTM_TIO_ISEL_CTRL1_LUT2_SHIFT((k)));  /* PRQA S 3469 # Advisory D-4.9 */
        reg1 |= ((uint32_t) local_out_sel << GTM_TIO_ISEL_CTRL1_OUT_SEL_SHIFT((k))); /* PRQA S 3469 # Advisory D-4.9 */
        reg1 |= GTM_TIO_ISEL_CTRL1_WRITE_EN_FIELD_MASK((k));                         /* PRQA S 3469 # Advisory D-4.9 */

        p_isel->TIO_G_ISEL_CTRL1 = reg1;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Commit software state only after successful validation/programming. */
    *p_state = next_state;

    return err;
}

/*******************************************************************************************************************//**
 * Resource Selection Configuration.
 *
 * With TIO Basic:
 * - Programs RS_CLKEN[g] bits for the current group.
 *   (Depend on the setting of bit fields SEL_CLKEN6_[g], SEL_CLKEN7_[g] in TIO[i]_RSEL_CTRL1 register)
 *
 * With TIO Plus:
 * - Programs RS_TB1[g] and RS_TB2[g] bits for the current group.
 *   (Depend on the setting of bit fields SEL_TB1_[g], SEL_TB2_[g] in TIO[i]_RSEL_CTRL2 register)
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 **********************************************************************************************************************/
static void r_gtm_tio_resource_select_config (gtm_tio_instance_ctrl_t * const p_instance_ctrl)                   /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls * const p_cls = p_instance_ctrl->hw_reg_cache.p_cls;
    uint8_t const         group = p_instance_ctrl->hw_reg_cache.group;

    /* Build bit positions for CLKEN6/CLKEN7 of this group. */
    uint32_t const pos6 = (uint32_t) GTM_TIO_SEL_RSEL_CTRL1_CLKEN6_SHIFT + (uint32_t) group;
    uint32_t const pos7 = (uint32_t) GTM_TIO_SEL_RSEL_CTRL1_CLKEN7_SHIFT + (uint32_t) group;

    /* RMW: clear both bits then set from config (mask to 1-bit for safety). */
    uint32_t tio_rsel_ctrl1 = p_cls->TIO_RSEL_CTRL1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t const mask = ((uint32_t) 1U << pos6) | ((uint32_t) 1U << pos7);
    tio_rsel_ctrl1 &= ~mask;

    uint32_t const val6 = (((uint32_t) p_extend->gtm_tio_sel_clken6 & 0x1U) << pos6);
    uint32_t const val7 = (((uint32_t) p_extend->gtm_tio_sel_clken7 & 0x1U) << pos7);
    tio_rsel_ctrl1 |= (val6 | val7);

    p_cls->TIO_RSEL_CTRL1 = tio_rsel_ctrl1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting of TIO_PL (TIO Plus extension) Resource Selection. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        /* Build bit positions for SEL_TB1_[g] / SEL_TB2_[g] of this group. */
        uint32_t const sel_tb1_offset = (uint32_t) GTM_TIO_RSEL_CTRL2_SEL_TB1_OFFSET + (uint32_t) group;
        uint32_t const sel_tb2_offset = (uint32_t) GTM_TIO_RSEL_CTRL2_SEL_TB2_OFFSET + (uint32_t) group;

        /* RMW: clear both bits then set from config (mask to 1-bit for safety). */
        uint32_t tio_rsel_ctrl2 = p_cls->TIO_RSEL_CTRL2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear SEL_TB1_[g] / SEL_TB2_[g]. */
        uint32_t const mask_tio_rsel_ctrl2 = ((uint32_t) 1U << sel_tb1_offset) | ((uint32_t) 1U << sel_tb2_offset);
        tio_rsel_ctrl2 &= ~mask_tio_rsel_ctrl2;

        /* Set SEL_TB1_[g] / SEL_TB2_[g] as configuration. */
        uint32_t const val_sel_tb1 = (((uint32_t) p_extend->gtm_tio_plus_cfg.sel_tb1 & 0x1U) << sel_tb1_offset);
        uint32_t const val_sel_tb2 = (((uint32_t) p_extend->gtm_tio_plus_cfg.sel_tb2 & 0x1U) << sel_tb2_offset);
        tio_rsel_ctrl2 |= (val_sel_tb1 | val_sel_tb2);

        p_cls->TIO_RSEL_CTRL2 = tio_rsel_ctrl2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Resolution Selection Configuration.
 *
 * With TIO Basic:
 * - Programs UPDATE_SRC field in CH_CTRL after successful validation.
 *
 * With TIO Plus:
 * - Programs bit field PL_TRIG_OUT_UPD_EN in TIO[i]_G[g]_CH[c]_CTRL register.
 *   Used to select the output signal source PL_UPDATE[c:c] or PL_TRIG_OUT[c:c] for UPDATE[c:c].
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 **********************************************************************************************************************/
static void r_gtm_tio_resolution_select_config (gtm_tio_instance_ctrl_t * const p_instance_ctrl)                 /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls_ch * const p_ch = p_instance_ctrl->hw_reg_cache.p_ch;

    /* Program UPDATE_SRC for this channel. */
    p_ch->TIO_G_CH_CTRL_b.UPDATE_SRC = (uint32_t) p_extend->gtm_tio_update_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting of TIO_PL (TIO Plus extension) Resolution Selection. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        /* Select the signal PL_UPDATE[c:c] or PL_TRIG_OUT[c:c] as update source of UPDATE[c:c]. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_UPD_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_upd_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * TIO channel processing.
 *
 * @param[in]  p_instance_ctrl      Instance control block.
 *
 * @retval FSP_SUCCESS               Channel processing configured successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid channel processing mode.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_tio_channel_processing (gtm_tio_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls * const p_cls = p_instance_ctrl->hw_reg_cache.p_cls;
    uint8_t const         c     = p_instance_ctrl->hw_reg_cache.c;

    bool input_mode  = false;
    bool cyclic_mode = false;
    bool invert      = false;

    switch (p_extend->gtm_tio_channel_processing_mode)
    {
        case GTM_TIO_CHANNEL_PROCESSING_MODE_HOLD_STATE:
        {
            /* Keep current sampled state and use it as output. */
            input_mode  = false;
            cyclic_mode = false;
            invert      = false;
            break;
        }

        case GTM_TIO_CHANNEL_PROCESSING_MODE_SAMPLE_TO_OUTPUT:
        {
            /* Sample the selected input and drive the same state to output. */
            input_mode  = true;
            cyclic_mode = false;
            invert      = false;
            break;
        }

        case GTM_TIO_CHANNEL_PROCESSING_MODE_SAMPLE_TO_OUTPUT_INVERTED:
        {
            /* Sample the selected input and drive the inverted state to output. */
            input_mode  = true;
            cyclic_mode = false;
            invert      = true;
            break;
        }

        case GTM_TIO_CHANNEL_PROCESSING_MODE_FEEDBACK_OUTPUT_TO_STATE:
        {
            /* Update the sampled state from the current output state. */
            input_mode  = false;
            cyclic_mode = true;
            invert      = false;
            break;
        }

        case GTM_TIO_CHANNEL_PROCESSING_MODE_OUTPUT_HOLD_SELF:
        {
            /* Keep the current output state on each update event. */
            input_mode  = true;
            cyclic_mode = true;
            invert      = false;
            break;
        }

        case GTM_TIO_CHANNEL_PROCESSING_MODE_OUTPUT_TOGGLE_SELF:
        {
            /* Toggle the output state on each update event. */
            input_mode  = true;
            cyclic_mode = true;
            invert      = true;
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;

            break;
        }
    }

    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Configure input mode for channel [x]. */
    if (input_mode)
    {
        r_gtm_tio_write_one_set(&p_cls->TIO_SINPUT_MODE, GTM_TIO_ATOMIC_MASK((c)));   /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }
    else
    {
        r_gtm_tio_write_one_clear(&p_cls->TIO_CINPUT_MODE, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    /* Configure cyclic mode for channel [x]. */
    if (cyclic_mode)
    {
        r_gtm_tio_write_one_set(&p_cls->TIO_SCYCLIC_MODE, GTM_TIO_ATOMIC_MASK((c)));   /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }
    else
    {
        r_gtm_tio_write_one_clear(&p_cls->TIO_CCYCLIC_MODE, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    /* Configure signal inversion for channel [x]. */
    if (invert)
    {
        r_gtm_tio_write_one_set(&p_cls->TIO_SINVERT, GTM_TIO_ATOMIC_MASK((c)));   /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }
    else
    {
        r_gtm_tio_write_one_clear(&p_cls->TIO_CINVERT, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Trigger Output Control.
 *
 * With TIO Basic:
 * - Programs TIO[i]_G[g]_CH[c]_CTRL[4:0] and TIO[i]_TRIG_OUT_GATE_EN.CH[x]
 *   to control 5 signal sources for trigger generation on TRIG_OUT[c:c].
 *
 * With TIO Plus:
 * - Programs TIO[i]_G[g]_CH[c]_CTRL[6:0] and TIO[i]_TRIG_OUT_GATE_EN.CH[x].
 *   Having the PL_EVT[c:c] and PL_TRIG_OUT_PREV[c:c] which are additional events as inputs for the trigger selection.
 *
 * @param[in]  p_instance_ctrl      Instance control block.
 **********************************************************************************************************************/
static void r_gtm_tio_trigger_output_control (gtm_tio_instance_ctrl_t * const p_instance_ctrl)                   /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls_ch * const p_ch = p_instance_ctrl->hw_reg_cache.p_ch;

    /* Rising edge S_RE[c] enable. */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_S_RE = (uint32_t) p_extend->gtm_tio_trig_out_en_s_re;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Falling edge S_FE[c] enable. */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_S_FE = (uint32_t) p_extend->gtm_tio_trig_out_en_s_fe;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Rising edge O_RE[c] enable. */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_O_RE = (uint32_t) p_extend->gtm_tio_trig_out_en_o_re;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Falling edge O_FE[c] enable. */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_O_FE = (uint32_t) p_extend->gtm_tio_trig_out_en_o_fe;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable TRIG_OUT from PREV_TRIG if requested. */
    p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_PREV_TRIG = (uint32_t) p_extend->gtm_tio_trig_out_en_prev_trig; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting of TIO_PL (TIO Plus extension) Trigger Output Control. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        /* Enable the signal PL_EVT[c]. */
        p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_PL_EVT =       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                   (uint32_t) p_extend->gtm_tio_plus_cfg.trig_out_en_pl_evt;

        /* Enable the signal PL_TRIG_OUT_PREV[c:c]. */
        p_ch->TIO_G_CH_CTRL_b.TRIG_OUT_EN_PREV_PL_TRIG = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint32_t) p_extend->gtm_tio_plus_cfg.trig_out_en_prev_pl_trig;

        /* Setting of TIO_PL (TIO Plus extension) PL Trigger Output Control. */
        /* TIO[i] channel [c] PL_TRIG_OUT source: Rising edge S[c] enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_S_RE =         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_en_s_re;

        /* TIO[i] channel [c] PL_TRIG_OUT source: Falling edge S[c] enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_S_FE =         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_en_s_fe;

        /* TIO[i] channel [c] PL_TRIG_OUT source: Rising edge O[c] enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_O_RE =         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_en_o_re;

        /* TIO[i] channel [c] PL_TRIG_OUT source: Falling edge O[c] enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_O_FE =         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_en_o_fe;

        /* TIO[i] channel [c] PL_TRIG_OUT source: TRIG_OUT[c]-1 enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_PREV_TRIG =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_en_prev_trig;

        /* TIO[i] channel [c] PL_TRIG_OUT source: PL_EVT[c] enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_PL_EVT =       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      (uint32_t) p_extend->gtm_tio_plus_cfg.pl_trig_out_en_pl_evt;

        /* TIO[i] channel [c] PL_TRIG_OUT source: PL_TRIG_OUT[c]-1 enable. */
        p_ch->TIO_G_CH_CTRL_b.PL_TRIG_OUT_EN_PREV_PL_TRIG = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint32_t) p_extend->gtm_tio_plus_cfg.
                                                            pl_trig_out_en_prev_pl_trig;
    }
}

/*******************************************************************************************************************//**
 * Preload initial sampled/output state for the selected channel.
 *
 * This function is used during open-time initialization to:
 * - configure trigger output gating for the selected channel
 * - preload the initial sampled state
 * - preload the initial output state
 *
 * The preload step is performed only while trigger output gating is closed.
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 **********************************************************************************************************************/
static void r_gtm_tio_initial_state_preload (gtm_tio_instance_ctrl_t * const p_instance_ctrl)                    /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls * const p_cls = p_instance_ctrl->hw_reg_cache.p_cls;
    uint8_t const         c     = p_instance_ctrl->hw_reg_cache.c;

    /* TIO_PL PL Trigger Output Control. */
    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
    }

    /* Preload S/O before trigger sources are enabled. */
    if (GTM_TIO_SIGNAL_LEVEL_HIGH == p_extend->gtm_tio_signal_sampling)
    {
        /* Preload sampled state to high. */
        r_gtm_tio_write_one_set(&p_cls->TIO_SS, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }
    else
    {
        /* Preload sampled state to low. */
        r_gtm_tio_write_one_clear(&p_cls->TIO_CS, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    if (GTM_TIO_SIGNAL_LEVEL_HIGH == p_extend->gtm_tio_output)
    {
        /* Preload output state to high. */
        r_gtm_tio_write_one_set(&p_cls->TIO_SO, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }
    else
    {
        /* Preload output state to low. */
        r_gtm_tio_write_one_clear(&p_cls->TIO_CO, GTM_TIO_ATOMIC_MASK((c))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }
}

/*******************************************************************************************************************//**
 * TIO_PL Processing.
 *
 * With TIO Plus:
 * - Configure the S and O Resource functions.
 * - Configure the Operand Usage.
 * - Configure the Trigger Event Generation for S Resource and O Resource.
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 **********************************************************************************************************************/
static void r_gtm_tio_pl_processing (gtm_tio_instance_ctrl_t * const p_instance_ctrl)                            /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Extended configuration structure. */
    gtm_tio_extended_cfg_t const * p_extend = (gtm_tio_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Cached pointers / indices. */
    gtm_tio_p_cls_g * const  p_g  = p_instance_ctrl->hw_reg_cache.p_g;
    gtm_tio_p_cls_ch * const p_ch = p_instance_ctrl->hw_reg_cache.p_ch;
    uint8_t const            c    = p_instance_ctrl->hw_reg_cache.c;

    /* Select mode of operation for S resource channel [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_S_MODE = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_s_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select mode of operation for O resource channel [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_O_MODE = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_o_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Operand usage of S/O resource. */
    uint32_t const op_usage_shift = GTM_TIO_OP_USAGE_MODE_SHIFT(c);                    /* PRQA S 3469 # Advisory D-4.9 */

    uint32_t const op_usage_mask = GTM_TIO_OP_USAGE_MODE_MASK(c);                      /* PRQA S 3469 # Advisory D-4.9 */

    uint32_t const op_usage_write_en = GTM_TIO_OP_USAGE_WRITE_EN(c);                   /* PRQA S 3469 # Advisory D-4.9 */

    uint32_t const op_usage_mode = ((uint32_t) p_extend->gtm_tio_plus_cfg.op_usage_mode << op_usage_shift);

    /* Clear the old MODE[c]. */
    p_g->TIO_G_OP_USAGE = (((uint32_t) p_g->TIO_G_OP_USAGE & ~op_usage_mask) | op_usage_write_en); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the new MODE[c]. */
    p_g->TIO_G_OP_USAGE |= (op_usage_mode | op_usage_write_en);                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /******************** S resource functions. ********************/
    /* S resource function : Start buffer / Continue buffer. */
    if ((GTM_TIO_PLUS_PL_S_MODE_START_BUFFER == p_extend->gtm_tio_plus_cfg.pl_s_mode) ||
        (GTM_TIO_PLUS_PL_S_MODE_CONTINUE_BUFFER == p_extend->gtm_tio_plus_cfg.pl_s_mode))
    {
        /*
         * TIO[i] channel [c] resource S instruction register (buffer operation)
         * TIO[i]_G[g]_CH[c]_CTRL.PL_S_MODE = 0b0-
         *
         * Setting of TIO[i]_G[g]_CH[c]_SINST register.
         *
         * OP Operand [23 : 0]
         * CMD Command [29 : 24]
         * DATA_PUSH_EN Enable data capture [30 : 30]
         * INSTR_PULL_EN Enable instruction fetch [31 : 31]
         *//* Operand. */
        p_ch->TIO_G_CH_SINST_b.OP = (uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_op;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Command. */
        p_ch->TIO_G_CH_SINST_b.CMD = (uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_cmd; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    /* S resource function : Counter; enable stop on PL_TRIG_OUT[c:c] / Counter; disable stop on PL_TRIG_OUT[c:c]. */
    else
    {
        if ((GTM_TIO_PLUS_OP_USAGE_MODE_4 <= p_extend->gtm_tio_plus_cfg.op_usage_mode) &&
            (GTM_TIO_PLUS_OP_USAGE_MODE_6 >= p_extend->gtm_tio_plus_cfg.op_usage_mode))
        {
            /*
             * TIO[i] channel [c] resource S instruction register (counter operation)
             * TIO[i]_G[g]_CH[c]_CTRL.PL_S_MODE = 0b1-
             * and (TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b10- or TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b1-0)
             *
             * Setting of TIO[i]_G[g]_CH[c]_SINST_COUNT multiview register.
             * Register Reference: TIO[i]_G[g]_CH[c]_SINST.
             *
             * OP Operand [23 : 0]
             * CNT_COND Command [26 : 24]
             * CNT_ITERATIONS Number of activations [28 : 27]
             * CMD_ACTIVE Counter active [29 : 29]
             * DATA_PUSH_EN Enable data capture [30 : 30]
             * INSTR_PULL_EN Enable instruction fetch [31 : 31]
             *//* Operand. */
            p_ch->TIO_G_CH_SINST_b.OP = (uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_op;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Command. */
            uint32_t const sinst_cmd_value = GTM_TIO_WRITE_SINST_CMD(((uint32_t) p_extend->gtm_tio_plus_cfg. /* PRQA S 3469 # Advisory D-4.9 */
                                                                      s_resource_cnt_cond),
                                                                     ((uint32_t) p_extend->gtm_tio_plus_cfg.
                                                                      s_resource_cnt_iterations),
                                                                     ((uint32_t) p_extend->gtm_tio_plus_cfg.
                                                                      s_resource_cmd_active));
            p_ch->TIO_G_CH_SINST_b.CMD = sinst_cmd_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /*
             * TIO[i] channel [c] resource S instruction register (counter operation)
             * TIO[i]_G[g]_CH[c]_CTRL.PL_S_MODE = 0b1-
             * and !(TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b10- or TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b1-0)
             *
             * Setting of TIO[i]_G[g]_CH[c]_SINST_COUNT12 multiview register.
             * Register Reference: TIO[i]_G[g]_CH[c]_SINST.
             *
             * OPA Operand A [11 : 0]
             * OPB Operand B [23 : 12]
             * CNT_COND Command [26 : 24]
             * CNT_ITERATIONS Number of activations [28 : 27]
             * CMD_ACTIVE Counter active [29 : 29]
             * DATA_PUSH_EN Enable data capture [30 : 30]
             * INSTR_PULL_EN Enable instruction fetch [31 : 31]
             *//* Operand. */
            uint32_t const sinst_count12_op_value =
                GTM_TIO_WRITE_SINST_COUNT12_OP((p_extend->gtm_tio_plus_cfg.s_resource_opa),          /* PRQA S 3469 # Advisory D-4.9 */
                                               (p_extend->gtm_tio_plus_cfg.s_resource_opb));
            p_ch->TIO_G_CH_SINST_b.OP = sinst_count12_op_value;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Command. */
            uint32_t const sinst_count12_cmd_value =
                GTM_TIO_WRITE_SINST_CMD(((uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_cnt_cond), /* PRQA S 3469 # Advisory D-4.9 */
                                        ((uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_cnt_iterations),
                                        ((uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_cmd_active));
            p_ch->TIO_G_CH_SINST_b.CMD = sinst_count12_cmd_value;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Enable data capture. */
    p_ch->TIO_G_CH_SINST_b.DATA_PUSH_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_data_push_en;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable instruction fetch. */
    p_ch->TIO_G_CH_SINST_b.INSTR_PULL_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.s_resource_instr_pull_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /******************** O resource functions. ********************/
    /* O resource function : Start buffer / Continue buffer. */
    if ((GTM_TIO_PLUS_PL_O_MODE_START_BUFFER == p_extend->gtm_tio_plus_cfg.pl_o_mode) ||
        (GTM_TIO_PLUS_PL_O_MODE_CONTINUE_BUFFER == p_extend->gtm_tio_plus_cfg.pl_o_mode))
    {
        /*
         * TIO[i] channel [c] resource O instruction register (buffer operation)
         * TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b00-
         *
         * Setting of TIO[i]_G[g]_CH[c]_OINST register.
         *
         * OP Operand [23 : 0]
         * CMD Command [29 : 24]
         * DATA_PUSH_EN Enable data capture [30 : 30]
         * INSTR_PULL_EN Enable instruction fetch [31 : 31]
         *//* Operand. */
        p_ch->TIO_G_CH_OINST_b.OP = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_op;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Command. */
        p_ch->TIO_G_CH_OINST_b.CMD = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_cmd; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    /* O resource function : Shift left, Shift right. */
    else if ((GTM_TIO_PLUS_PL_O_MODE_SHIFT_LEFT == p_extend->gtm_tio_plus_cfg.pl_o_mode) ||
             (GTM_TIO_PLUS_PL_O_MODE_SHIFT_RIGHT == p_extend->gtm_tio_plus_cfg.pl_o_mode))
    {
        /*
         * TIO[i] channel [c] resource O instruction register (shift operation)
         * TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b01-
         *
         * Setting of TIO[i]_G[g]_CH[c]_OINST_SHIFT multiview register.
         * Register Reference: TIO[i]_G[g]_CH[c]_OINST.
         *
         * OP Operand [23 : 0]
         * SHIFT_LEN Number of bits to shift [1, ..., 31] [28 : 24]
         * CMD_ACTIVE Shift operation active [29 : 29]
         * DATA_PUSH_EN Enable data capture [30 : 30]
         * INSTR_PULL_EN Enable instruction fetch [31 : 31]
         *//* Operand. */
        p_ch->TIO_G_CH_OINST_b.OP = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_op;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Command. */
        uint32_t const oinst_shift_cmd_value =
            GTM_TIO_WRITE_OINST_SHIFT_CMD(((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_shift_len), /* PRQA S 3469 # Advisory D-4.9 */
                                          ((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_cmd_active));
        p_ch->TIO_G_CH_OINST_b.CMD = oinst_shift_cmd_value;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    /* O resource function : Capture. */
    else if (GTM_TIO_PLUS_PL_O_MODE_CAPTURE == p_extend->gtm_tio_plus_cfg.pl_o_mode)
    {
        /*
         * TIO[i] channel [c] resource O instruction register (capture operation)
         * TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b111
         *
         * Setting of TIO[i]_G[g]_CH[c]_OINST_CAP multiview register.
         * Register Reference: TIO[i]_G[g]_CH[c]_OINST.
         *
         * OP Operand [23 : 0]
         * O_ACTION Action on trigger [25 : 24]
         * SEL_TB TB Source selection [27 : 26]
         * CMD_ACTIVE_CC Capture function in use [29 : 28]
         * DATA_PUSH_EN Enable data capture [30 : 30]
         * INSTR_PULL_EN Enable instruction fetch [31 : 31]
         *//* Operand. */
        p_ch->TIO_G_CH_OINST_b.OP = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_op;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Command. */
        uint32_t const oinst_capture_cmd_value =
            GTM_TIO_WRITE_OINST_CAP_COMP_COMP12_CMD(((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_o_action), /* PRQA S 3469 # Advisory D-4.9 */
                                                    ((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_sel_tb),
                                                    ((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_cmd_active_cc));
        p_ch->TIO_G_CH_OINST_b.CMD = oinst_capture_cmd_value;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    /* O resource function : Compare "greater than or equal"; disable signal capture /
     *                       Compare "greater than or equal"; enable signal capture /
     *                       Compare "equal"; disable signal capture.
     */
    else
    {
        if ((GTM_TIO_PLUS_OP_USAGE_MODE_6 == p_extend->gtm_tio_plus_cfg.op_usage_mode) ||
            (GTM_TIO_PLUS_OP_USAGE_MODE_7 == p_extend->gtm_tio_plus_cfg.op_usage_mode))
        {
            /*
             * TIO[i] channel [c] resource O instruction register (compareaction operation)
             * (TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b10- or TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b110)
             * and TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b11-
             *
             * Setting of TIO[i]_G[g]_CH[c]_OINST_COMP multiview register.
             * Register Reference: TIO[i]_G[g]_CH[c]_OINST.
             *
             * OP Operand [23 : 0]
             * O_ACTION Action on compare [25 : 24]
             * SEL_TB TB Source selection [27 : 26]
             * CMD_ACTIVE_CC Compare function in use [29 : 28]
             * DATA_PUSH_EN Enable data capture [30 : 30]
             * INSTR_PULL_EN Enable instruction fetch [31 : 31]
             *//* Operand. */
            p_ch->TIO_G_CH_OINST_b.OP = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_op;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Command. */
            uint32_t const oinst_compare_cmd_value =
                GTM_TIO_WRITE_OINST_CAP_COMP_COMP12_CMD((p_extend->gtm_tio_plus_cfg.o_resource_o_action), /* PRQA S 3469 # Advisory D-4.9 */
                                                        (p_extend->gtm_tio_plus_cfg.o_resource_sel_tb),
                                                        (p_extend->gtm_tio_plus_cfg.o_resource_cmd_active_cc));
            p_ch->TIO_G_CH_OINST_b.CMD = oinst_compare_cmd_value;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /*
             * TIO[i] channel [c] resource O instruction register (compareaction operation)
             * (TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b10- or TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b110)
             * and !(TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b11-)
             *
             * Setting of TIO[i]_G[g]_CH[c]_OINST_COMP12 multiview register.
             * Register Reference: TIO[i]_G[g]_CH[c]_OINST.
             *
             * OPA Operand A [11 : 0]
             * OPB Operand B [23 : 12]
             * O_ACTION Action on compare [25 : 24]
             * SEL_TB TB Source selection [27 : 26]
             * CMD_ACTIVE_CC Compare function in use [29 : 28]
             * DATA_PUSH_EN Enable data capture [30 : 30]
             * INSTR_PULL_EN Enable instruction fetch [31 : 31]
             *//* Operand. */
            uint32_t const oinst_compare12_op_value =
                GTM_TIO_WRITE_OINST_COMP12_OP(((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_opa),     /* PRQA S 3469 # Advisory D-4.9 */
                                              ((uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_opb));
            p_ch->TIO_G_CH_OINST_b.OP = oinst_compare12_op_value;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Command. */
            uint32_t const oinst_compare12_cmd_value =
                GTM_TIO_WRITE_OINST_CAP_COMP_COMP12_CMD((p_extend->gtm_tio_plus_cfg.o_resource_o_action), /* PRQA S 3469 # Advisory D-4.9 */
                                                        (p_extend->gtm_tio_plus_cfg.o_resource_sel_tb),
                                                        (p_extend->gtm_tio_plus_cfg.o_resource_cmd_active_cc));
            p_ch->TIO_G_CH_OINST_b.CMD = oinst_compare12_cmd_value;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Enable data capture. */
    p_ch->TIO_G_CH_OINST_b.DATA_PUSH_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_data_push_en;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable instruction fetch. */
    p_ch->TIO_G_CH_OINST_b.INSTR_PULL_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.o_resource_instr_pull_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable change of TIO[i]_O.CH[x], bit x = [g] * 8 + [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_ODIS = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_odis;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select input source for O resource channel [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_SEL_IN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_sel_in;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_TIO_PLUS_PL_CYCLIC_BUFF_ENABLED == p_extend->gtm_tio_plus_cfg.pl_cyclic_buff)
    {
        /* Enable/Disable circular buffer functionality in channel [c]. */
        p_ch->TIO_G_CH_CTRL_b.PL_CYCLIC_BUFF = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_cyclic_buff; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Enable/Disable S buffer freeze in channel [c]. */
        p_ch->TIO_G_CH_CTRL_b.PL_FREEZE_S_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_freeze_s_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/Disable O buffer freeze in channel [c]. */
        p_ch->TIO_G_CH_CTRL_b.PL_FREEZE_O_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_freeze_o_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Trigger Event Generation for S Resource and O Resource. */
    /* Enable/Disable usage of TRIG_OUT[c:c] in instruction of S resource channel [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_S_TRIG_OUT_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_s_trig_out_en;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable usage of TRIG_OUT[c:c] in instruction of O resource channel [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_O_TRIG_OUT_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_o_trig_out_en;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable usage of TRIG_OUT[c:c] as init trigger of cyclic buffer functionality in channel [c]. */
    p_ch->TIO_G_CH_CTRL_b.PL_CYCLIC_INIT_TRIG_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.pl_cyclic_init_trig_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dual compare enable/disable in channel [c]. */
    p_ch->TIO_G_CH_CTRL2_b.DUAL_CMP_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.dual_cmp_en;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Specifies whether the O resource in channel [c] is master or slave in dual compare. */
    p_ch->TIO_G_CH_CTRL2_b.DUAL_CMP_MST_EN = (uint32_t) p_extend->gtm_tio_plus_cfg.dual_cmp_mst_en;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Resolves the effective CCM clock frequency for the selected TIO UPDATE_SRC.
 *
 * RS_CLKEN[0..5] map directly to CCM_CLK_RES[0..5]. RS_CLKEN_6 and RS_CLKEN_7 are supported only when RSEL
 * selects CCM_CLK_RES[6]/[7]; mappings to local TRIG_OUT are event-based and therefore unsupported.
 * The resolved frequency is read from the GTM Common gp_gtm_ccm_clk_freq cache. A zero cache entry is unsupported.
 *
 * @param[in]  p_instance_ctrl Pointer to the TIO instance control block.
 * @param[out] p_freq_hz       Resolved update-source frequency in Hz.
 *
 * @retval FSP_SUCCESS         Frequency resolved successfully.
 * @retval FSP_ERR_UNSUPPORTED The selected source is event-based, reserved, or has no cached frequency.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_tio_get_update_source_frequency (gtm_tio_instance_ctrl_t * const p_instance_ctrl,         /* PRQA S 3673 # Advisory R-8.13 */
                                                        uint32_t * const                p_freq_hz)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_tio_p_cls * const    p_cls = p_instance_ctrl->hw_reg_cache.p_cls;                             /* PRQA S 3678 # Advisory R-8.13 */
    gtm_tio_p_cls_ch * const p_ch  = p_instance_ctrl->hw_reg_cache.p_ch;                              /* PRQA S 3678 # Advisory R-8.13 */

    uint8_t const        cluster_index     = p_instance_ctrl->hw_reg_cache.cluster_index;
    uint8_t const        group             = p_instance_ctrl->hw_reg_cache.group;
    gtm_tio_update_src_t update_src        = (gtm_tio_update_src_t) p_ch->TIO_G_CH_CTRL_b.UPDATE_SRC; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    uint32_t             ccm_clk_res_index = 0U;

    *p_freq_hz = 0U;

    switch (update_src)
    {
        case GTM_TIO_UPDATE_SRC_RS_CLKEN_0:
        case GTM_TIO_UPDATE_SRC_RS_CLKEN_1:
        case GTM_TIO_UPDATE_SRC_RS_CLKEN_2:
        case GTM_TIO_UPDATE_SRC_RS_CLKEN_3:
        case GTM_TIO_UPDATE_SRC_RS_CLKEN_4:
        case GTM_TIO_UPDATE_SRC_RS_CLKEN_5:
        {
            ccm_clk_res_index = (uint32_t) update_src;
            break;
        }

        case GTM_TIO_UPDATE_SRC_RS_CLKEN_6:
        {
            uint32_t const pos6 = (uint32_t) GTM_TIO_SEL_RSEL_CTRL1_CLKEN6_SHIFT + (uint32_t) group;
            uint32_t const sel6 = (p_cls->TIO_RSEL_CTRL1 >> pos6) & 0x1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            if ((uint32_t) GTM_TIO_SEL_CLKEN6_CCM_CLK_RES_6 == sel6)
            {
                ccm_clk_res_index = 6U;
            }
            else
            {
                err = FSP_ERR_UNSUPPORTED;
            }

            break;
        }

        case GTM_TIO_UPDATE_SRC_RS_CLKEN_7:
        {
            uint32_t const pos7 = (uint32_t) GTM_TIO_SEL_RSEL_CTRL1_CLKEN7_SHIFT + (uint32_t) group;
            uint32_t const sel7 = (p_cls->TIO_RSEL_CTRL1 >> pos7) & 0x1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            if ((uint32_t) GTM_TIO_SEL_CLKEN7_CCM_CLK_RES_7 == sel7)
            {
                ccm_clk_res_index = 7U;
            }
            else
            {
                err = FSP_ERR_UNSUPPORTED;
            }

            break;
        }

        default:
        {
            err = FSP_ERR_UNSUPPORTED;
            break;
        }
    }

    if (FSP_SUCCESS == err)
    {
        *p_freq_hz = gp_gtm_ccm_clk_freq[(uint32_t) cluster_index][ccm_clk_res_index];

        if (0U == *p_freq_hz)
        {
            err = FSP_ERR_UNSUPPORTED;
        }
    }

    return err;
}

/***********************************************************************************************************************
 * Write-one-to-set (S*) register write - atomic per-bit.
 *
 * Sets all bits that are '1' in 'mask', '0' bits are unaffected.
 *
 * @param[in,out]  reg_s   Pointer to S-alias register.
 * @param[in]      mask    Channel bitmask.
 **********************************************************************************************************************/
static void r_gtm_tio_write_one_set (volatile uint32_t * const reg_s, uint32_t mask)
{
    *reg_s = mask;
}

/***********************************************************************************************************************
 * Write-one-to-clear (C*) register write - atomic per-bit.
 *
 * Clears all bits that are '1' in 'mask', '0' bits are unaffected.
 *
 * @param[in,out]  reg_c   Pointer to C-alias register.
 * @param[in]      mask    Channel bitmask.
 **********************************************************************************************************************/
static void r_gtm_tio_write_one_clear (volatile uint32_t * const reg_c, uint32_t mask)
{
    *reg_c = mask;
}

/***********************************************************************************************************************
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to TIO instance control block.
 * @param[in]     event      Event code.
 * @param[in]     capture    Event capture counts (if applicable).
 **********************************************************************************************************************/
static void r_gtm_tio_callback (gtm_tio_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Get pointer to instance control block. */
    gtm_tio_instance_ctrl_t const * p_instance_ctrl = (gtm_tio_instance_ctrl_t const *) p_ctrl;

    timer_callback_args_t * args = p_instance_ctrl->p_callback_memory;

    timer_callback_args_t callback_args = {0};

    if (NULL == args)
    {
        /* Store on stack. */
        args = &callback_args;
    }

    args->event     = event;
    args->capture   = capture;
    args->p_context = p_instance_ctrl->p_context;

    p_instance_ctrl->p_callback(args);
}

/***********************************************************************************************************************
 * Interrupt service routine for GTM TIO channel.
 **********************************************************************************************************************/
void gtm_tio_int_isr (gtm_tio_instance_ctrl_t * p_instance_ctrl, gtm_tio_intr_type_t int_factor) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    gtm_tio_p_cls_ch * const p_ch = p_instance_ctrl->hw_reg_cache.p_ch;

    uint32_t cause_mask = 0U;
    uint32_t valid_mask = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_MASK_BASIC;

    if ((uint32_t) int_factor <= (uint32_t) GTM_TIO_INTR_TYPE_TRG_PL_EVT_IRQ)
    {
        cause_mask = (uint32_t) 1U << (uint32_t) int_factor;
    }

    if (GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE == p_instance_ctrl->hw_reg_cache.tio_plus)
    {
        valid_mask = (uint32_t) GTM_TIO_INTERRUPT_CAUSE_MASK_PLUS;
    }

    cause_mask &= valid_mask;

    if (0U != cause_mask)
    {
        /*
         * Clear the dispatched hardware notify bit.
         */
        p_ch->TIO_G_CH_IRQ_NOTIFY = cause_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /*
         * Software-latched interrupt cause.
         */
        p_instance_ctrl->interrupt_cause_latest       = cause_mask;
        p_instance_ctrl->interrupt_cause_accumulated |= cause_mask;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_gtm_tio_callback(p_instance_ctrl, TIMER_EVENT_CYCLE_END, 0U);
        }
    }
}
