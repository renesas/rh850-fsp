/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_tom.h"                 /* PRQA S 0380 # DP_MSR_D-1.1_C99 & DP_MSR_D-1.1_C11 */
#include "r_gtm.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_TOM_OPEN                (0x544F4DU)
#define GTM_TOM_CLOSE               (0U)
#define GTM_TOM_UNIT_COUNT          (BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_TOM_CHANNEL_MAX         (16U)                                 /* PRQA S 1534 # Advisory R-2.5 */

/* TGC ENDIS_STAT read value of an enabled channel. */
#define GTM_TOM_TGC_STAT_ENABLED    (3U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* ISRs. */
void gtm_tom_int_isr(gtm_tom_instance_ctrl_t * p_ctrl); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/* Callback function */
static void r_gtm_tom_callback(gtm_tom_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_tom_isr_context[GTM_TOM_ISR_MAX_ENTRIES]; /* PRQA S 1504 # Advisory R-8.7 */

/** GTM TOM Implementation of General Timer Driver  */
const timer_api_t g_timer_on_gtm_tom =                  /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_TOM_Open,                  /* PRQA S 3635 ++ # Advisory R-17.12 */
    .start           = R_GTM_TOM_Start,
    .stop            = R_GTM_TOM_Stop,
    .reset           = R_GTM_TOM_Reset,
    .enable          = R_GTM_TOM_Enable,
    .disable         = R_GTM_TOM_Disable,
    .periodSet       = R_GTM_TOM_PeriodSet,
    .dutyCycleSet    = R_GTM_TOM_DutyCycleSet,
    .compareMatchSet = R_GTM_TOM_CompareMatchSet,
    .infoGet         = R_GTM_TOM_InfoGet,
    .statusGet       = R_GTM_TOM_StatusGet,
    .callbackSet     = R_GTM_TOM_CallbackSet,
    .close           = R_GTM_TOM_Close /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_TOM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM TOM instance according to the configuration.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization was successful.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_TOM_Open has already been called for this p_ctrl.
 * @retval FSP_ERR_UNSUPPORTED          The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_TOM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    gtm_tom_extended_cfg_t * p_ext = (gtm_tom_extended_cfg_t *) p_cfg->p_extend;         /* PRQA S 0316, 0311, 3678 # Advisory R-11.5, DP_MSR_R-11.8_UC1, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(GTM_TOM_IS_VALID_OPERATION_MODE(p_ext->mode), FSP_ERR_UNSUPPORTED); /* PRQA S 3469 # Advisory D-4.9 */
    FSP_ERROR_RETURN(GTM_TOM_UNIT_COUNT > p_ext->unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_TOM_CHANNEL_MAX > p_cfg->channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    uint8_t        id_isr_context = (0U);
    uint32_t const local_channel  = (uint32_t) p_cfg->channel & 0x7U;

    p_instance_ctrl->p_cfg = p_cfg;
    p_instance_ctrl->p_reg = R_GTM0_TOM;                                                  /* PRQA S 0306 ++ # Advisory R-11.4 */

    p_instance_ctrl->p_tom_tgc     = &R_GTM0_TOM->CLS[p_ext->unit].TGC[p_cfg->channel >> 3];
    p_instance_ctrl->p_tom_channel = &R_GTM0_TOM->CLS[p_ext->unit].CH[p_cfg->channel];    /* PRQA S 0306 -- */

    /* Reset channel */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL = (uint32_t) 1U << (8U + local_channel); /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set signal level shadow*/
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_SR_b.SL_SR = (uint32_t) p_ext->tom_signal_level_shadow;

    /* Set signal level */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SL = (uint32_t) p_ext->tom_signal_level;

    /* Select clock shadow for channel*/
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_SR_b.CLK_SRC_SR = (uint32_t) p_ext->tom_clk_src_shadow;

    /* Select clock for channel*/
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.CLK_SRC = (uint32_t) p_ext->tom_clk_src;

    /* Set SR0 init */
    p_instance_ctrl->p_tom_channel->TOM_CH_SR0 = p_ext->tom_sr0_init;

    /* Set SR1 init */
    p_instance_ctrl->p_tom_channel->TOM_CH_SR1 = p_ext->tom_sr1_init;

    /* Reset source of CCU0 */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.RST_CCU0 = (uint32_t) p_ext->ccu0_reset_src;

    /* Select TOM_EXT_TRIGIN[x:x] as trigger signal */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.EXT_TRIG = (uint32_t) p_ext->tom_ext_trig;

    /* Select TOM_EXT_TRIGIN[x:x] as potential output signal TOM_CH_TRIGOUT[x:x] */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.EXTTRIGOUT = (uint32_t) p_ext->tom_exttrigout_sel;

    /* Trigger output selection (output signal TOM_CH_TRIGOUT[x:x]) of module TOM channel [x] */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.TRIGOUT = (uint32_t) p_ext->tom_trigout_sel;

    /* SPE trigger to reset TOM[i]_CH[x]_CN0 */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPE_TRIG = (uint32_t) p_ext->tom_spe_trig_sel;

    /* SPE output mode enable for channel */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPEM = (uint32_t) p_ext->tom_spem_mode;

    /* Enable sr0 trigger */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SR0_TRIG = (uint32_t) p_ext->tom_sr0_trigger;

    /* Select trigger pulse */
    p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.TRIG_PULSE = (uint32_t) p_ext->tom_trigger_pulse; /* PRQA S 0662 -- */

    /* Enable freeze mode. */
    if (0U != (uint32_t) p_ext->gtm_tom_freeze_mode_enable)
    {
        p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.FREEZE = (uint32_t) p_ext->gtm_tom_freeze_mode_enable; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* The gated counter mode enabled */
    if (0U != (uint32_t) p_ext->gtm_tom_gated_counter_mode_enable)
    {
        p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.GCM = (uint32_t) p_ext->gtm_tom_gated_counter_mode_enable; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* SPE output mode disable for channel */
        p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPEM = (uint32_t) TOM_SPE_MODE_DISABLED;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (0U != (uint32_t) p_ext->gtm_tom_bldc_support_enable)
    {
        /* BLDC support */
        p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPEM = (uint32_t) TOM_SPE_MODE_ENABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (0U != (uint32_t) p_ext->gtm_tom_bldc_support_commutation_delay_enable)
        {
            if ((p_ext->mode == ONE_SHOT_COUNTING_UP_MODE) || (p_ext->mode == ONE_SHOT_COUNTING_UP_DOWN_MODE))
            {
                p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPE_TRIG = (uint32_t) TOM_SPE_TRIG_BY_CFG; /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPEM = (uint32_t) TOM_SPE_MODE_DISABLED;

                p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.SPE_TRIG = (uint32_t) TOM_SPE_TRIG_BY_NIPD; /* PRQA S 0662 -- */
            }
        }
    }

    switch (p_ext->mode)
    {
        case CONTINUOUS_COUNTING_UP_MODE:
        {
            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.UDMODE = 0x0;                            /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Set period and duty */
            p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1 = p_cfg->duty_cycle_counts;
            p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 = p_cfg->period_counts;               /* PRQA S 0662 -- */

            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.BITREV = (uint32_t) p_ext->tom_pcm_ctrl; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case CONTINUOUS_COUNTING_UP_DOWN_MODE:
        {
            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.UDMODE = (uint32_t) p_ext->udmode; /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Set period and duty */
            p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 = (p_cfg->period_counts >> 1) + 1U;
            p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1 =
                p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 - ((p_cfg->duty_cycle_counts + 1U) >> 1U); /* PRQA S 0662 -- */
            break;
        }

        case ONE_SHOT_COUNTING_UP_MODE:
        {
            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.UDMODE = 0x0; /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Set period and duty */
            p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1 = p_cfg->duty_cycle_counts;
            p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 = p_cfg->period_counts;

            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM      = 0x1;                               /* PRQA S 0662 -- */
            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM_TRIG = (uint32_t) p_ext->tom_osm_trigger; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.BITREV = (uint32_t) p_ext->tom_pcm_ctrl;      /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        default:
        {
            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.UDMODE = (uint32_t) p_ext->udmode; /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Set period and duty */
            p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 = (p_cfg->period_counts >> 1) + 1U;
            p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1 =
                p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 - ((p_cfg->duty_cycle_counts + 1U) >> 1U);

            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM      = 0x1;                               /* PRQA S 0662 -- */
            p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM_TRIG = (uint32_t) p_ext->tom_osm_trigger; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
    }

    if (0U == p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM) /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* CN0 init */
        p_instance_ctrl->p_tom_channel->TOM_CH_CN0_b.CN0 = p_ext->tom_cn0_init;
    }

    /* Enable update of register */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL =                                                      /* PRQA S 0662 -- */
                                                   ((uint32_t) p_ext->tom_upen_ctrl <<
                                                    (16U + (2U * ((uint32_t) p_cfg->channel & 0x7U)))); /* PRQA S 3395 # Advisory R-12.1 */

    /* Enable/disable control register. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_CTRL |=                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      ((uint32_t) p_ext->tom_endis_ctrl <<
                                                       (2U * ((uint32_t) p_cfg->channel & 0x7U)));

    /* Action time base register. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ACT_TB_b.ACT_TB = p_ext->tom_action_time_base; /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Selection of time base used for comparison. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ACT_TB_b.TBU_SEL = (uint32_t) p_ext->tom_tbu_sel;

    /* TOM TGC time-base trigger request. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ACT_TB_b.TB_TRIG = (uint32_t) p_ext->tom_tb_trig;

    /* Enable internal trigger. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_INT_TRIG = (uint32_t) p_ext->tom_int_trig_ctrl <<
                                                   (2U * ((uint32_t) p_ext->tom_int_channel_trig & 0x7U));

    /* Force update */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_FUPD_CTRL = (uint32_t) p_ext->tom_fupd_ctrl <<
                                                    (2U * ((uint32_t) p_cfg->channel & 0x7U));

    /* Reset CN0 on force update control */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_FUPD_CTRL = (uint32_t) p_ext->tom_rstcn0_ctrl <<               /* PRQA S 0662 -- */
                                                    (16U + (2U * ((uint32_t) p_cfg->channel & 0x7U))); /* PRQA S 3395 # Advisory R-12.1 */

    /* TOM TGC channel output enable control */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_OUTEN_CTRL |=                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      ((uint32_t) p_ext->tom_outen_ctrl <<
                                                       (2U * ((uint32_t) p_cfg->channel & 0x7U)));

    /* TOM TGC channel output enable/disable direct control */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_OUTEN_STAT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     ((uint32_t) p_ext->tom_outen_stat_ctrl <<
                                                      (2U * ((uint32_t) p_cfg->channel & 0x7U)));

    /* Interrupt configuration. */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_MODE_b.IRQ_MODE    = (uint32_t) p_ext->tom_irq_mode;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN = (uint32_t) p_ext->tom_interrupt_ccu0_enabled; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN = (uint32_t) p_ext->tom_interrupt_ccu1_enabled; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU0TC    = 1U;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU1TC    = 1U;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set callback and context. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Save current control instance block to be used in interrupt service routines. */
    id_isr_context = (p_ext->unit * 16U) + p_instance_ctrl->p_cfg->channel;
    gp_gtm_tom_isr_context[id_isr_context] = p_instance_ctrl;

    p_instance_ctrl->open = GTM_TOM_OPEN;

    /* All done.  */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts the timer.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_STATE       API or command not valid in the current state.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Start (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_tom_extended_cfg_t * p_ext = (gtm_tom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316, 0311, 3678 # Advisory R-11.5, DP_MSR_R-11.8_UC1, Advisory R-8.13 */

    if ((p_ext->tom_upen_ctrl == TOM_UPEN_CTRL_ENABLE) || (p_ext->tom_fupd_ctrl == TOM_FUPD_CTRL_ENABLE))
    {
        p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL_b.HOST_TRIG = 0x1;                           /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_STAT =
            ((uint32_t) p_ext->tom_endis_stat_ctrl << (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)));
    }

    if ((0U == p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM_TRIG) &&
        (0U != p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.OSM))
    {
        /* CN0 init */
        p_instance_ctrl->p_tom_channel->TOM_CH_CN0_b.CN0 = p_ext->tom_cn0_init; /* PRQA S 0662 -- */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops the timer.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                 Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Stop (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable channel.*/
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_STAT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     ((uint32_t) 0x1U <<
                                                      (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)));

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the period value for a GTM TOM channel operating in TOM Signal Output Mode PWM (SOMP).
 * If shadow update is enabled, the new period (and the preserved duty) is transferred on the next update event.
 * If shadow update is disabled and the channel is running, the period takes effect immediately (may cause glitches).
 *
 * R_GTM_TOM_PeriodSet support features: SOMP Continuous Counting Up mode,
 *                                        SOMP One-shot Counting Up mode,
 *                                        SOMP Continuous Counting Up-Down mode,
 *                                        SOMP One-shot Counting Up-Down mode,
 *                                        Pulse Count Modulation Mode,
 *                                        High-Resolution PWM Support (HRES mode, Continuous Counting Up only).
 *
 * For High-Resolution PWM Support: Only SOMP Continuous Counting Up mode is supported.
 *                                  period_counts is interpreted as sys_steps (19-bit):
 *                                  To change the microstep used by this function, configure these fields in
 *                                  gtm_TOM_extended_cfg_t before calling R_GTM_TOM_PeriodSet.
 *                                  The API itself does not modify microstep settings.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_SUCCESS                  Period value updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     The period_counts value is out of range for the selected mode.
 **********************************************************************************************************************/

fsp_err_t R_GTM_TOM_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_tom_extended_cfg_t * p_ext = (gtm_tom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316, 0311, 3678 # Advisory R-11.5, DP_MSR_R-11.8_UC1, Advisory R-8.13 */
#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    if (p_ext->mode == CONTINUOUS_COUNTING_UP_MODE)
    {
        if (p_ext->ccu0_reset_src == TOM_CCU0_RESET_ON_COMPARE_MATCH)
        {
            FSP_ERROR_RETURN(((period_counts >= (uint32_t) GTM_TOM_CM0_MIN_VALID) &&
                              (period_counts <= (uint32_t) GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_MODE)),
                             FSP_ERR_INVALID_ARGUMENT);
        }
        else
        {
            FSP_ERROR_RETURN(period_counts <= (uint32_t) GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_MODE,
                             FSP_ERR_INVALID_ARGUMENT);
        }
    }
    else if (p_ext->mode == CONTINUOUS_COUNTING_UP_DOWN_MODE)
    {
        if (p_ext->ccu0_reset_src == TOM_CCU0_RESET_ON_COMPARE_MATCH)
        {
            FSP_ERROR_RETURN(((period_counts >= (uint32_t) GTM_TOM_CM0_MIN_VALID) &&
                              (period_counts <= (uint32_t) GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_DOWN_MODE)),
                             FSP_ERR_INVALID_ARGUMENT);
        }
        else
        {
            FSP_ERROR_RETURN(period_counts <= (uint32_t) GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_DOWN_MODE,
                             FSP_ERR_INVALID_ARGUMENT);
        }
    }
    else
    {
        FSP_ERROR_RETURN((((ONE_SHOT_COUNTING_UP_MODE == p_ext->mode) && /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
                           ((period_counts >= p_ext->tom_cn0_init) &&
                            (period_counts <= GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_MODE))) ||
                          ((ONE_SHOT_COUNTING_UP_DOWN_MODE == p_ext->mode) &&
                           ((period_counts >= p_ext->tom_cn0_init) &&
                            (period_counts <= GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_DOWN_MODE)))),
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif

    uint32_t cm0_value = 0;

    switch (p_ext->mode)
    {
        case ONE_SHOT_COUNTING_UP_MODE:
        {
            cm0_value = period_counts;
            break;
        }

        case CONTINUOUS_COUNTING_UP_MODE:
        {
            cm0_value = period_counts;
            break;
        }

        default:
        {
            cm0_value = (period_counts >> 1) + 1U;
            break;
        }
    }

    /* Read current CM1 register value. */
    uint32_t current_cm1 = p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* If current duty is greater than the new period, adjust duty to match the new period before updating. */
    if (current_cm1 >= cm0_value)
    {
        current_cm1 = cm0_value;
    }
    else
    {
        /* Do nothing. */
    }

    if (TOM_UPEN_CTRL_ENABLE == p_ext->tom_upen_ctrl)
    {
        /* Disable update channel. */
        p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL =                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                       ((uint32_t) TOM_UPEN_CTRL_DISABLE <<
                                                        (16U +
                                                         (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)))); /* PRQA S 3395 # Advisory R-12.1 */

        /* Update shadow registers as a consistent pair. */
        p_instance_ctrl->p_tom_channel->TOM_CH_SR1_b.SR1 = current_cm1;                                                /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_tom_channel->TOM_CH_SR0_b.SR0 = cm0_value;

        /* Enable update channel. */
        p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL =                                                                 /* PRQA S 0662 -- */
                                                       ((uint32_t) TOM_UPEN_CTRL_ENABLE <<
                                                        (16U +
                                                         (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)))); /* PRQA S 3395 # Advisory R-12.1 */
    }
    else
    {
        /* Shadow update disabled: write CM0/CM1 directly (caller should avoid runtime writes to prevent glitch). */
        p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0 = cm0_value;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1 = current_cm1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the duty cycle value for a GTM TOM channel operating in TOM Signal Output Mode PWM (SOMP).
 * If shadow update is enabled, the new duty is transferred on the next update event.
 * If shadow update is disabled and the channel is running, the duty takes effect immediately (may cause glitches).
 *
 * R_GTM_TOM_DutyCycleSet support features: SOMP Continuous Counting Up mode,
 *                                           SOMP One-shot Counting Up mode,
 *                                           SOMP Continuous Counting Up-Down mode,
 *                                           SOMP One-shot Counting Up-Down mode,
 *                                           Pulse Count Modulation Mode,
 *                                           High-Resolution PWM Support (HRES mode, Continuous Counting Up only).
 *
 * For High-Resolution PWM Support: Only SOMP Continuous Counting Up mode is supported.
 *                                  duty_cycle_counts is interpreted against a 19-bit sys_steps period
 *                                  To change the microstep used by this function, configure these fields in
 *                                  gtm_TOM_extended_cfg_t before calling R_GTM_TOM_DutyCycleSet.
 *                                  The API itself does not modify microstep settings.
 *
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @retval FSP_SUCCESS                  Duty cycle updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     duty_cycle_counts is out of range for the selected mode.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;                                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((duty_cycle_counts <= (uint32_t) GTM_TOM_DUTY_CYCLE_COUNT_MAX), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    FSP_PARAMETER_NOT_USED(pin);

    gtm_tom_extended_cfg_t * p_ext = (gtm_tom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316, 0311, 3678 # Advisory R-11.5, DP_MSR_R-11.8_UC1, Advisory R-8.13 */

    uint32_t cm1_value = 0;

    /* Ensure the duty value does not exceed the current period before applying the update */
    uint32_t current_cm0_value = p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    switch (p_ext->mode)
    {
        case ONE_SHOT_COUNTING_UP_MODE:
        {
            cm1_value = duty_cycle_counts;
            break;
        }

        case CONTINUOUS_COUNTING_UP_MODE:
        {
            cm1_value = duty_cycle_counts;
            break;
        }

        default:
        {
            /* TOM[i]_CH[x]_CTRL.RST_CCU0=0 */
            if (p_ext->ccu0_reset_src == TOM_CCU0_RESET_ON_COMPARE_MATCH)
            {
                uint32_t const period_counts = (2U * (current_cm0_value - 1U));

                if (0U == duty_cycle_counts)
                {
                    /* 0% */
                    cm1_value = current_cm0_value;
                }
                else if (duty_cycle_counts >= period_counts)
                {
                    /* 100% */
                    cm1_value = 0U;
                }
                else
                {
                    /* pulse_width : 2 * (CM0 - CM1) - 1. */
                    cm1_value = current_cm0_value - ((duty_cycle_counts + 1U) >> 1U);
                }
            }
            else
            {
                /* Up-down mode, trigger-controlled direction change (RST_CCU0 = 1):
                 * The PWM period depends on trigger timing, not solely on CM0.
                 * Therefore the symmetric up-down pulse-width formula does NOT apply.
                 *
                 * Safe interpretation:
                 *   duty_cycle_counts is written as compare threshold CM1 directly.
                 *
                 * Spec for TOM_OUT:
                 *   CM1 = 0              => 100%
                 *   larger CM1 threshold => narrower active region
                 *
                 * No CM0-based remapping here.
                 */
                cm1_value = duty_cycle_counts;
            }

            break;
        }
    }

    if (TOM_UPEN_CTRL_ENABLE == p_ext->tom_upen_ctrl)
    {
        /* Disable update channel. */
        p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL =                                                                 /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                       ((uint32_t) TOM_UPEN_CTRL_DISABLE <<
                                                        (16U +
                                                         (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)))); /* PRQA S 3395 # Advisory R-12.1 */

        /* Update shadow registers as a consistent pair. */
        p_instance_ctrl->p_tom_channel->TOM_CH_SR1_b.SR1 = cm1_value;

        /* Enable update channel. */
        p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL =                                                                 /* PRQA S 0662 -- */
                                                       ((uint32_t) TOM_UPEN_CTRL_ENABLE <<
                                                        (16U +
                                                         (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)))); /* PRQA S 3395 # Advisory R-12.1 */
    }
    else
    {
        /* Shadow update disabled: write CM0/CM1 directly (caller should avoid runtime writes to prevent glitch). */
        p_instance_ctrl->p_tom_channel->TOM_CH_CM1_b.CM1 = cm1_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Gets timer information and store it in provided pointer p_info.
 *
 * R_GTM_TOM_InfoGet support features: TOM Signal Output Mode PWM (SOMP)
 *
 * Clock source note: Only CLK_SRC readback that selects CCM[i]_CLK_RES[0:0] to CCM[i]_CLK_RES[7:7] resolutions.
 *                    External-trigger selections and prohibited encodings are not supported.
 *
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                 Period, count direction, and frequency stored in p_info.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t                 err             = FSP_SUCCESS;
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_tom_extended_cfg_t * p_ext = (gtm_tom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316, 0311, 3678 # Advisory R-11.5, DP_MSR_R-11.8_UC1, Advisory R-8.13 */

    uint32_t          period_counts   = (0U);
    timer_direction_t count_direction = TIMER_DIRECTION_DOWN;
    uint32_t          cm0_reg         = p_instance_ctrl->p_tom_channel->TOM_CH_CM0_b.CM0;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    switch (p_ext->mode)
    {
        case ONE_SHOT_COUNTING_UP_MODE:
        case CONTINUOUS_COUNTING_UP_MODE:
        {
            /* Get and store period. */
            period_counts   = cm0_reg;
            count_direction = TIMER_DIRECTION_UP;
            break;
        }

        default:
        {
            /* Get and store period. */
            period_counts = (2U * (cm0_reg - 1U));
            break;
        }
    }

    /* Get and store period */
    p_info->period_counts = period_counts;

    /* Store count direction. */
    p_info->count_direction = count_direction;

    /* Reset clk */
    p_info->clock_frequency = 0;

    /* Store clk. */
    if (p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.CLK_SRC <= (uint32_t) TOM_CLK_SRC_FXCLK_4)       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_info->clock_frequency =
            gp_gtm_ccm_fxclk_freq[p_ext->unit][p_instance_ctrl->p_tom_channel->TOM_CH_CTRL_b.CLK_SRC]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Retrieves the current state and counter value stores them in p_status.
 *
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get counter state. */
    p_status->state =
        (((p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_STAT >>              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
           (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U))) &
          3U) == 3U ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);        /* PRQA S 3396 # Advisory R-12.1 */

    /* Read current counter value */
    p_status->counter = p_instance_ctrl->p_tom_channel->TOM_CH_CN0_b.CN0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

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
fsp_err_t R_GTM_TOM_CallbackSet (timer_ctrl_t * const          p_ctrl,              /* PRQA S 1505 # Advisory R-8.7 */
                                 void (                      * p_callback)(timer_callback_args_t * const p_args),
                                 void * const                  p_context,           /* PRQA S 3673 # Advisory R-8.13 */
                                 timer_callback_args_t * const p_callback_memory)
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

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
fsp_err_t R_GTM_TOM_Close (timer_ctrl_t * const p_ctrl)                             /* PRQA S 1505 # Advisory R-8.7 */
{
    uint8_t id_isr_context = (0U);

    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_tom_extended_cfg_t * p_ext = (gtm_tom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316, 0311, 3678 # Advisory R-11.5, DP_MSR_R-11.8_UC1, Advisory R-8.13 */

    /* Disable interrupt configuration for TOM */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_MODE_b.IRQ_MODE = 0U;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN = 0U;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN = 0U;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU0TC = 1U;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU1TC = 1U;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t const local_channel = (uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U;

    /* Disable update channel. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                   ((uint32_t) 0x1U <<
                                                    (16U + (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U))));

    /* Disable output. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_OUTEN_STAT =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     ((uint32_t) 0x1U <<
                                                      (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)));

    p_instance_ctrl->p_tom_tgc->TOM_TGC_OUTEN_CTRL &= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      ~((uint32_t) 0x3U <<
                                                        (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)));

    /* Disable Force update. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_FUPD_CTRL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    (uint32_t) 0x1U <<
                                                    (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U));

    /* Disable enable channel. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_STAT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     ((uint32_t) 0x1U <<
                                                      (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)));

    /* Disable control register. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_CTRL &= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      ~((uint32_t) 0x3U <<
                                                        (2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U)));

    /* Reset channel. */
    p_instance_ctrl->p_tom_tgc->TOM_TGC_GLB_CTRL = (uint32_t) 1U << (8U + local_channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Mark channel as closed */
    p_instance_ctrl->open = GTM_TOM_CLOSE;

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = (p_ext->unit * 16U) + p_instance_ctrl->p_cfg->channel;
    gp_gtm_tom_isr_context[id_isr_context] = NULL;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets the counter of a stopped channel. CN0 is reset to 0; tom_cn0_init is not restored.
 *
 * @note This API does not change the channel configuration, does not enable or disable the channel, and does not
 *       clear pending interrupts. Stop an enabled channel with R_GTM_TOM_Stop() before resetting it.
 * @note In CPU-triggered one-shot mode, R_GTM_TOM_Start() loads tom_cn0_init before each pulse.
 * @note Hardware-triggered one-shot operation (OSM_TRIG = 1) is not supported by this API; CN0 is not written.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_IN_USE              The channel is enabled. Stop the channel before resetting it.
 * @retval FSP_ERR_UNSUPPORTED         Hardware-triggered one-shot operation (OSM_TRIG = 1) is configured.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Reset (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_tom_extended_cfg_t const * const p_ext =
        (gtm_tom_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    bool const oneshot = (ONE_SHOT_COUNTING_UP_MODE == p_ext->mode) ||
                         (ONE_SHOT_COUNTING_UP_DOWN_MODE == p_ext->mode);

    /* A hardware-trigger one-shot must not be retriggered or reinitialized by a CN0 write. */
    FSP_ERROR_RETURN((!oneshot) || (!p_ext->tom_osm_trigger), FSP_ERR_UNSUPPORTED);

    uint32_t const ch_shift = 2U * ((uint32_t) p_instance_ctrl->p_cfg->channel & 0x7U);
    fsp_err_t      err      = FSP_SUCCESS;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    if (GTM_TOM_TGC_STAT_ENABLED ==
        ((p_instance_ctrl->p_tom_tgc->TOM_TGC_ENDIS_STAT >> ch_shift) & GTM_TOM_TGC_STAT_ENABLED)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* A CN0 write on a running channel restarts the period or starts a one-shot pulse. */
        err = FSP_ERR_IN_USE;
    }
    else
    {
        /* Reset only the counter of the stopped channel. */
        p_instance_ctrl->p_tom_channel->TOM_CH_CN0 = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TOM_Enable is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TOM_Disable is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TOM_CompareMatchSet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
 * @brief Clear GTM TOM interrupt.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_Clear (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Clear interrupt flags */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU0TC = 1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU1TC = 1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Generate Pseudo GTM interrupt.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TOM_GeneratePseudoIntr (timer_ctrl_t * const p_ctrl, gtm_tom_intr_type_t intr_source) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_TOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    uint32_t saved = R_GTM0->GTM0_CTRL_b.RF_PROT;                                                   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers disabled. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = 0;                                                                /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_FORCINT = ((uint32_t) 1U << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers enable. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = saved;                                                            /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/** @} (end addtogroup GTM_TOM) */

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to TOM instance control block.
 * @param[in]     event      Event code.
 * @param[in]     capture    Event capture counts (if applicable).
 **********************************************************************************************************************/
static void r_gtm_tom_callback (gtm_tom_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Get pointer to instance control block */
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;                      /* PRQA S 3678 # Advisory R-8.13 */
    timer_callback_args_t   * args            = p_instance_ctrl->p_callback_memory;

    timer_callback_args_t callback_args = {0};

    if (NULL == args)
    {
        /* Store on stack */
        args = &callback_args;
    }
    else
    {
        callback_args = *args;
    }

    args->event     = event;
    args->capture   = capture;
    args->p_context = p_instance_ctrl->p_context;

    p_instance_ctrl->p_callback(args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
void gtm_tom_int_isr (gtm_tom_instance_ctrl_t * p_ctrl) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    gtm_tom_instance_ctrl_t * p_instance_ctrl = (gtm_tom_instance_ctrl_t *) p_ctrl;

    /* Snapshot interrupt status before clearing. */
    uint32_t ccu0_pending = p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU0TC;    /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ccu1_pending = p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU1TC;

    uint32_t ccu0_enabled = p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN;
    uint32_t ccu1_enabled = p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN; /* PRQA S 0662 -- */

    bool ccu0_cause = ((0U != ccu0_pending) && (0U != ccu0_enabled));
    bool ccu1_cause = ((0U != ccu1_pending) && (0U != ccu1_enabled));

    timer_event_t event = TIMER_EVENT_CYCLE_END;

    /* Clear only the interrupt sources that are both pending and enabled. */
    if (ccu0_cause)
    {
        p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU0TC = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = TIMER_EVENT_COMPARE_MATCH_0;
    }
    else
    {
        /* Do nothing. */
    }

    if (ccu1_cause)
    {
        p_instance_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY_b.CCU1TC = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = TIMER_EVENT_COMPARE_MATCH_1;
    }
    else
    {
        /* Do nothing. */
    }

    uint32_t capture = 0U;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_gtm_tom_callback(p_instance_ctrl, event, capture);
    }
}
