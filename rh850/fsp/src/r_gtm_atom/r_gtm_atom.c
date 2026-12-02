/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_atom.h"                /* PRQA S 0380 # DP_MSR_D-1.1_C99 & DP_MSR_D-1.1_C11 */
#include "r_gtm.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "ATOM" in ASCII, used to determine if instance is open. */

#define GTM_ATOM_OPEN             (0x41544F4DU)
#define GTM_ATOM_CLOSE            (0U)
#define GTM_ATOM_CM0_MIN_VALID    (2U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_ATOM_CHANNEL_MAX      (8U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_ATOM_UNIT_COUNT       (BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_gtm_atom_common_open(gtm_atom_instance_ctrl_t * const p_instance_ctrl,
                                   timer_cfg_t const * const        p_cfg);
static fsp_err_t                      r_gtm_atom_hardware_initialize(gtm_atom_instance_ctrl_t * const p_instance_ctrl);
static void                           r_gtm_atom_irq_init(gtm_atom_instance_ctrl_t * const p_instance_ctrl);
static inline gtm_atom_cls_ch_reg_t * r_gtm_atom_ch_ptr(gtm_atom_cls_reg_t * p_atom_unit_cls, uint32_t channel);
static fsp_err_t                      r_gtm_atom_clk_src_apply(gtm_atom_cls_ch_reg_t * p_atom_channel_cls,
                                                               gtm_atom_ch_clk_src_t   channel_clk_src,
                                                               bool                    gtm_atom_clk_src_group_sel);
static void r_gtm_atom_update_cm(gtm_atom_instance_ctrl_t * const p_instance_ctrl);
static void r_gtm_atom_upen_field_set(gtm_atom_instance_ctrl_t * const p_instance_ctrl,
                                      uint32_t                         field);

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
static void     r_gtm_atom_update_cm_micro_steps(gtm_atom_instance_ctrl_t * const p_instance_ctrl);
static uint32_t r_gtm_atom_hres_set(uint32_t sys_steps, uint32_t microsteps);

#endif
static fsp_err_t r_gtm_atom_get_channel_clock(gtm_atom_instance_ctrl_t * const p_instance_ctrl,
                                              uint32_t * const                 p_freq_hz);
static void r_gtm_atom_callback(gtm_atom_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture);

/* ISRs. */
void gtm_atom_int_isr(gtm_atom_instance_ctrl_t * p_instance_ctrl); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_atom_isr_context[GTM_ATOM_ISR_MAX_ENTRIES];           /* PRQA S 1504 # Advisory R-8.7 */

static uint32_t g_enable_channel_mask[GTM_ATOM_UNIT_COUNT]  = {0U}; /* PRQA S 0686 # DP_MSR_R-9.3_UC1 */
static uint8_t  g_agc_tbu_channel_mask[GTM_ATOM_UNIT_COUNT] = {0U}; /* PRQA S 0686 # DP_MSR_R-9.3_UC1 */

/** GTM ATOM Implementation of General Timer Driver  */
const timer_api_t g_timer_on_gtm_atom =                             /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_ATOM_Open,                             /* PRQA S 3635 ++ # Advisory R-17.12 */
    .start           = R_GTM_ATOM_Start,
    .stop            = R_GTM_ATOM_Stop,
    .reset           = R_GTM_ATOM_Reset,
    .enable          = R_GTM_ATOM_Enable,
    .disable         = R_GTM_ATOM_Disable,
    .periodSet       = R_GTM_ATOM_PeriodSet,
    .dutyCycleSet    = R_GTM_ATOM_DutyCycleSet,
    .compareMatchSet = R_GTM_ATOM_CompareMatchSet,
    .infoGet         = R_GTM_ATOM_InfoGet,
    .statusGet       = R_GTM_ATOM_StatusGet,
    .callbackSet     = R_GTM_ATOM_CallbackSet,
    .close           = R_GTM_ATOM_Close /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_ATOM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM ATOM instance according to the configuration.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization was successful.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_ATOM_Open has already been called for this p_ctrl.
 * @retval FSP_ERR_INVALID_ARGUMENT    One or more configuration parameters are invalid or unsupported.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t id_isr_context = 0U;

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);

    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Validate basic parameters. */
    FSP_ERROR_RETURN(GTM_ATOM_UNIT_COUNT > p_ext->unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_ATOM_CHANNEL_MAX > p_cfg->channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_ATOM_IS_VALID_OPERATION_MODE(p_ext->gtm_atom_mode), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */
    FSP_ERROR_RETURN(((GTM_ATOM_MODE_SOMP != p_ext->gtm_atom_mode) ||                                   /* PRQA S 3469 # Advisory D-4.9 */
                      GTM_ATOM_SOMP_IS_VALID_OPERATION_MODE(p_ext->gtm_atom_somp_mode)),
                     FSP_ERR_INVALID_ARGUMENT);
#else
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_cfg->p_extend;                      /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#endif

    /* Cache the configuration and register block pointers. */
    r_gtm_atom_common_open(p_instance_ctrl, p_cfg);

    /* Initialize the ATOM channel hardware. */
    err = r_gtm_atom_hardware_initialize(p_instance_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set callback and context before the interrupt source is enabled. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Register the ISR context before enabling channel interrupts. */
    id_isr_context = ((uint32_t) p_ext->unit * GTM_ATOM_CHANNEL_MAX) + (uint32_t) p_cfg->channel;
    gp_gtm_atom_isr_context[id_isr_context] = p_instance_ctrl;

    /* Clear pending flags and enable the configured interrupt sources last. */
    r_gtm_atom_irq_init(p_instance_ctrl);

    /* Mark driver as open. */
    p_instance_ctrl->open = GTM_ATOM_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Starts the timer.
 *
 * When trigger-source synchronization is enabled, this function enables all opened channels registered in the
 * per-unit synchronized-start mask and applies the enable request through HOST_TRIG.
 *
 * When the TBU time-base trigger is enabled, this function prepares the same synchronized channel-enable command
 * but does not issue HOST_TRIG. Instead, it arms TB_TRIG and the command is applied when the selected TBU timestamp
 * reaches the configured ACT_TB value.
 *
 * @note All channels participating in synchronized start must be configured and opened before this function is called.
 * @note The selected TBU channel must be enabled, and ACT_TB must be configured for a subsequent TBU compare event
 * before calling this function.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started or armed for the configured TBU event.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    CM0 is below the minimum valid value for SOMP one-shot trigger operation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_Start (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#else
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#endif

    gtm_atom_cls_reg_t * const    p_atom_unit_cls    = p_instance_ctrl->p_atom_unit_cls;
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Clear pending interrupts for CCU0TC and CCU1TC. */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU0TC = GTM_ATOM_CLR_INTR_FLAG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU1TC = GTM_ATOM_CLR_INTR_FLAG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Detect SOMP one-shot. */
    bool somp_oneshot =
        (p_ext->gtm_atom_mode == GTM_ATOM_MODE_SOMP) &&
        ((p_ext->gtm_atom_somp_mode == GTM_ATOM_SOMP_MODE_ONE_SHOT_UP) ||
         (p_ext->gtm_atom_somp_mode == GTM_ATOM_SOMP_MODE_ONE_SHOT_UP_DOWN));

    if (somp_oneshot && (false != p_ext->gtm_atom_enable_osm_trigger))
    {
        uint32_t cm0 = p_atom_channel_cls->ATOM_CH_CM0_b.CM0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
        FSP_ERROR_RETURN(cm0 >= GTM_ATOM_CM0_MIN_VALID, FSP_ERR_INVALID_ARGUMENT);
#endif
        p_atom_channel_cls->ATOM_CH_CN0_b.CN0 = (cm0 - 1U);   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Enable channel depending on trigger source. */
    if (p_ext->gtm_atom_trigger_source_enabled)
    {
        /* Prepare the synchronized channel-enable command. */
        p_atom_unit_cls->ATOM_AGC_ENDIS_CTRL = g_enable_channel_mask[p_ext->unit]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (p_ext->gtm_atom_trigger_source_enabled && (false != p_ext->gtm_atom_time_base_trigger_enable))
        {
            /* Arm the configured TBU event. */
            p_atom_unit_cls->ATOM_AGC_ACT_TB_b.TB_TRIG = (uint32_t) p_ext->gtm_atom_time_base_trigger_enable; /* PRQA S 0662, 3673, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-8.13, Advisory R-10.5 */
        }
        else
        {
            p_atom_unit_cls->ATOM_AGC_GLB_CTRL_b.HOST_TRIG = GTM_ATOM_HOST_TRIG_SET_TRIGGER_REQUEST;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        p_atom_unit_cls->ATOM_AGC_ENDIS_STAT = ((uint32_t) p_ext->gtm_atom_channel_control << /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));
    }

    /* Writing CN0 triggers one-shot. */
    if (somp_oneshot && (false == p_ext->gtm_atom_enable_osm_trigger))
    {
        p_atom_channel_cls->ATOM_CH_CN0_b.CN0 = p_ext->gtm_atom_osm_init_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    switch (p_ext->gtm_atom_mode)
    {
        case GTM_ATOM_MODE_SOMI:
        {
            /* Immediate signal output. */
            p_atom_channel_cls->ATOM_CH_CTRL = (p_atom_channel_cls->ATOM_CH_CTRL & ~(1U << 4U)) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                               ((uint32_t) p_ext->gtm_atom_output_signal_level << 4U);
            break;
        }

        default:                       /* PRQA S 2016 # DP_MSR_R-16.4_UC1 */
        {
            break;
        }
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
fsp_err_t R_GTM_ATOM_Stop (timer_ctrl_t * const p_ctrl)                               /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_atom_cls_reg_t * const p_atom_unit_cls = p_instance_ctrl->p_atom_unit_cls;

    /* Stop counter. */
    p_atom_unit_cls->ATOM_AGC_ENDIS_STAT &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * This API updates the period compare value for SOMP channels whose counter is reset by CCU0 compare match
 * (SOMP.RST_CCU0 = 0). It is not supported when the effective PWM period is defined by a trigger input
 * (SOMP.RST_CCU0 = 1). Use R_GTM_ATOM_CompareValueSet() to update raw compare positions in trigger-defined
 * period configurations.
 * If shadow update is enabled, the new period (and the preserved duty) is transferred on the next update event.
 * If shadow update is disabled and the channel is running, the period takes effect immediately (may cause glitches).
 *
 * R_GTM_ATOM_PeriodSet support features: SOMP Continuous Counting Up mode,
 *                                        SOMP One-shot Counting Up mode,
 *                                        SOMP Continuous Counting Up-Down mode,
 *                                        SOMP One-shot Counting Up-Down mode,
 *                                        Pulse Count Modulation Mode,
 *                                        High-Resolution PWM Support (HRES mode, Continuous Counting Up only).
 *
 * For High-Resolution PWM Support: Only SOMP Continuous Counting Up mode is supported.
 *                                  period_counts is interpreted as sys_steps (19-bit):
 *                                  To change the microstep used by this function, configure these fields in
 *                                  gtm_atom_extended_cfg_t before calling R_GTM_ATOM_PeriodSet.
 *                                  The API itself does not modify microstep settings.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_SUCCESS                  Period value updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED          The setting is not supported.
 * @retval FSP_ERR_INVALID_ARGUMENT     The period_counts value is out of range for the selected mode.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN(GTM_ATOM_MODE_SOMP == p_ext->gtm_atom_mode, FSP_ERR_UNSUPPORTED);

    if (p_ext->gtm_atom_aru_enabled)
    {
        return FSP_ERR_UNSUPPORTED;
    }

 #if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    if (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_ext->gtm_atom_hres_enabled)
    {
        /* sys_steps is 19-bit */
        FSP_ERROR_RETURN(((period_counts >= GTM_ATOM_CM0_MIN_VALID) && /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
                          (period_counts <= GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_HRES_MODE)),
                         FSP_ERR_INVALID_ARGUMENT);

        FSP_ERROR_RETURN((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_ext->gtm_atom_somp_mode), FSP_ERR_UNSUPPORTED);
    }
 #endif
    FSP_ERROR_RETURN((((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_ext->gtm_atom_somp_mode) || /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
                       (GTM_ATOM_SOMP_MODE_ONE_SHOT_UP == p_ext->gtm_atom_somp_mode)) &&
                      ((period_counts >= GTM_ATOM_CM0_MIN_VALID) &&
                       (period_counts <= GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_CONTINUOUS_COUNTING_UP_MODE))) ||
                     (((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP_DOWN == p_ext->gtm_atom_somp_mode) ||
                       (GTM_ATOM_SOMP_MODE_ONE_SHOT_UP_DOWN == p_ext->gtm_atom_somp_mode)) &&
                      ((period_counts >= GTM_ATOM_CM0_MIN_VALID) &&
                       (period_counts <= GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_CONTINUOUS_COUNTING_UP_DOWN_MODE))),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_ATOM_RESET_CCU0 == p_ext->gtm_atom_somp_reset_ccu0, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(GTM_ATOM_SOMP_SR0_AS_SHADOW_CM0 == p_ext->gtm_atom_somp_sr0_trig, FSP_ERR_UNSUPPORTED);
#else
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#endif

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    bool hres_enabled = (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_ext->gtm_atom_hres_enabled);
#endif
    uint32_t cm0_value = 0U;
    switch (p_ext->gtm_atom_somp_mode)
    {
        case GTM_ATOM_SOMP_MODE_ONE_SHOT_UP:
        case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP:
        {
            /* period: CM0. */
            cm0_value = period_counts;
            break;
        }

        default:                       /* GTM_ATOM_SOMP_MODE_UP_DOWN */
        {
            /* period: 2*(CM0 - 1). */
            cm0_value = (period_counts >> 1U) + 1U;
            break;
        }
    }

    bool const counting_up =
        ((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_ext->gtm_atom_somp_mode) ||
         (GTM_ATOM_SOMP_MODE_ONE_SHOT_UP == p_ext->gtm_atom_somp_mode));
    bool const shadow_update =
        ((GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE == p_ext->gtm_atom_enable_update_shadow) &&
         (p_ext->gtm_atom_trigger_source_enabled));

    uint32_t const current_cm0 = shadow_update ? p_atom_channel_cls->ATOM_CH_SR0_b.SR0 : /* PRQA S 0662, 0404 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-1.3_UC1 & DP_MSR_R-13.2_UC1 */
                                 p_atom_channel_cls->ATOM_CH_CM0_b.CM0;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t const current_cm1 = shadow_update ? p_atom_channel_cls->ATOM_CH_SR1_b.SR1 : /* PRQA S 0662, 0404 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-1.3_UC1 & DP_MSR_R-13.2_UC1 */
                                 p_atom_channel_cls->ATOM_CH_CM1_b.CM1;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    uint32_t const current_cm1_sys = hres_enabled ? (current_cm1 >> 5U) : current_cm1;
    uint32_t       micro0          = 0U;
    uint32_t       micro1          = 0U;

    if (hres_enabled)
    {
        if (shadow_update)
        {
            micro0 = (uint32_t) p_ext->gtm_atom_somp_hres_sr0_microstep;
            micro1 = (uint32_t) p_ext->gtm_atom_somp_hres_sr1_microstep;
        }
        else
        {
            micro0 = (uint32_t) p_ext->gtm_atom_somp_hres_cm0_microstep;
            micro1 = (uint32_t) p_ext->gtm_atom_somp_hres_cm1_microstep;
        }
    }

    uint32_t cm0_reg_value = hres_enabled ? r_gtm_atom_hres_set(cm0_value, micro0) : cm0_value;
#else
    uint32_t const current_cm1_sys = current_cm1;
    uint32_t       cm0_reg_value   = cm0_value;
#endif
    uint32_t cm1_reg_value = 0U;

    if (counting_up)
    {
        if (0U == current_cm1_sys)
        {
            cm1_reg_value = 0U;
        }
        else if (current_cm1_sys >= cm0_value)
        {
            cm1_reg_value = cm0_reg_value;
        }
        else
        {
#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
            cm1_reg_value = hres_enabled ? r_gtm_atom_hres_set(current_cm1_sys, micro1) : current_cm1_sys;
#else
            cm1_reg_value = current_cm1_sys;
#endif
        }
    }
    else
    {
        if (0U == current_cm1)
        {
            cm1_reg_value = 0U;
        }
        else if ((current_cm1 >= current_cm0) || (current_cm1 >= cm0_value))
        {
            cm1_reg_value = cm0_reg_value;
        }
        else
        {
            cm1_reg_value = current_cm1;
        }
    }

    if (shadow_update)
    {
        /* Disable update channel. */
        r_gtm_atom_upen_field_set(p_instance_ctrl, (uint32_t) GTM_ATOM_CHANNEL_SHADOW_UPDATE_DISABLE);

        /* Update shadow registers as a consistent pair. */
        p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = cm1_reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = cm0_reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable update channel. */
        r_gtm_atom_upen_field_set(p_instance_ctrl, (uint32_t) GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE);
    }
    else
    {
        /* Shadow update disabled: write CM0/CM1 directly (caller should avoid runtime writes to prevent glitch). */
        p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = cm0_reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = cm1_reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * This API updates the duty compare value for SOMP channels whose counter is reset by CCU0 compare match
 * (SOMP.RST_CCU0 = 0). It is not supported when the effective PWM period is defined by a trigger input
 * (SOMP.RST_CCU0 = 1). Use R_GTM_ATOM_CompareValueSet() to update raw compare positions in trigger-defined
 * period configurations.
 * If shadow update is enabled, the new duty is transferred on the next update event.
 * If shadow update is disabled and the channel is running, the duty takes effect immediately (may cause glitches).
 *
 * R_GTM_ATOM_DutyCycleSet support features: SOMP Continuous Counting Up mode,
 *                                           SOMP One-shot Counting Up mode,
 *                                           SOMP Continuous Counting Up-Down mode,
 *                                           SOMP One-shot Counting Up-Down mode,
 *                                           Pulse Count Modulation Mode,
 *                                           High-Resolution PWM Support (HRES mode, Continuous Counting Up only).
 *
 * For High-Resolution PWM Support: Only SOMP Continuous Counting Up mode is supported.
 *                                  duty_cycle_counts is interpreted against a 19-bit sys_steps period
 *                                  To change the microstep used by this function, configure these fields in
 *                                  gtm_atom_extended_cfg_t before calling R_GTM_ATOM_DutyCycleSet.
 *                                  The API itself does not modify microstep settings.
 *
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @retval FSP_SUCCESS                  Duty cycle updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED          The setting is not supported.
 * @retval FSP_ERR_INVALID_ARGUMENT     duty_cycle_counts is out of range for the selected mode.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;                                 /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN(GTM_ATOM_MODE_SOMP == p_ext->gtm_atom_mode, FSP_ERR_UNSUPPORTED);

    /* ARU-driven mode: forbid CPU duty update to avoid conflict with the ARU pipeline. */
    if (p_ext->gtm_atom_aru_enabled)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    FSP_ERROR_RETURN(GTM_ATOM_RESET_CCU0 == p_ext->gtm_atom_somp_reset_ccu0, FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN(GTM_ATOM_SOMP_SR0_AS_TRIGGER != p_ext->gtm_atom_somp_sr0_trig, FSP_ERR_UNSUPPORTED);

 #if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    if (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_ext->gtm_atom_hres_enabled)
    {
        FSP_ERROR_RETURN((duty_cycle_counts <= GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_HRES_MODE), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */

        FSP_ERROR_RETURN((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_ext->gtm_atom_somp_mode), FSP_ERR_UNSUPPORTED);
    }
 #endif

    FSP_ERROR_RETURN((duty_cycle_counts <= GTM_ATOM_DUTY_CYCLE_COUNT_MAX), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
#else
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;   /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#endif

    FSP_PARAMETER_NOT_USED(pin);

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    bool const hres_enabled = (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_ext->gtm_atom_hres_enabled);
#endif

    uint32_t   cm1_value     = 0U;
    bool const shadow_update =
        ((GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE == p_ext->gtm_atom_enable_update_shadow) &&
         (p_ext->gtm_atom_trigger_source_enabled));
    uint32_t current_cm0_value = shadow_update ? p_atom_channel_cls->ATOM_CH_SR0_b.SR0 : /* PRQA S 0662, 0404 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-1.3_UC1 & DP_MSR_R-13.2_UC1 */
                                 p_atom_channel_cls->ATOM_CH_CM0_b.CM0;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    uint32_t current_cm0_sys = hres_enabled ? (current_cm0_value >> 5U) : current_cm0_value;
#else
    uint32_t current_cm0_sys = current_cm0_value;
#endif

    switch (p_ext->gtm_atom_somp_mode)
    {
        case GTM_ATOM_SOMP_MODE_ONE_SHOT_UP:
        case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP:
        {
            /* pulse width: CM1. */
            cm1_value = duty_cycle_counts;
            break;
        }

        default:                       /* GTM_ATOM_SOMP_MODE_UP_DOWN */
        {
            /*
             * In up-down mode:
             * duty_cycle_counts = 2 * (CM0 - CM1) - 1.
             *
             * Avoid unsigned underflow when the requested duty is equal to or greater
             * than the current period.
             */
            uint32_t const half_duty = ((duty_cycle_counts + 1U) >> 1U);

            if (half_duty >= current_cm0_sys)
            {
                /* 100% duty. */
                cm1_value = 0U;
            }
            else
            {
                cm1_value = current_cm0_sys - half_duty;
            }

            break;
        }
    }

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    uint32_t micro1 = 0U;

    if (hres_enabled)
    {
        if (shadow_update)
        {
            micro1 = (uint32_t) p_ext->gtm_atom_somp_hres_sr1_microstep;
        }
        else
        {
            micro1 = (uint32_t) p_ext->gtm_atom_somp_hres_cm1_microstep;
        }
    }
#endif

    if (0U == cm1_value)
    {
        /* 100% duty. */
        cm1_value = 0U;
    }
    else if (cm1_value >= current_cm0_sys)
    {
        /* 0% duty. */
        cm1_value = current_cm0_value;
    }
    else
    {
#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
        cm1_value = hres_enabled ? r_gtm_atom_hres_set(cm1_value, micro1) : cm1_value;
#endif
    }

    if (shadow_update)
    {
        /* Disable update channel. */
        r_gtm_atom_upen_field_set(p_instance_ctrl, (uint32_t) GTM_ATOM_CHANNEL_SHADOW_UPDATE_DISABLE);

        p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = cm1_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable update channel. */
        r_gtm_atom_upen_field_set(p_instance_ctrl, (uint32_t) GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE);
    }
    else
    {
        /* Shadow update disabled: write CM1 directly (caller should avoid runtime writes to prevent glitch). */
        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = cm1_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_ATOM_CompareMatchSet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
 * Gets timer information and stores it in the provided pointer p_info.
 *
 * R_GTM_ATOM_InfoGet supports ATOM Signal Output Mode PWM (SOMP). The channel CLK_SRC/CLK_SRC_SR selector is
 * resolved to CCM[unit]_CLK_RES[0..7], and the frequency is read from the GTM Common gp_gtm_ccm_clk_freq cache.
 * A zero cache entry means that the selected CCM clock is disabled or otherwise unsupported.
 *
 * On GTM IP generation 3, ECLK_SRC combinations that select reserved, stopped, or trigger-based sources remain
 * unsupported. On other generations, trigger-out and external-trigger CLK_SRC values remain unsupported.
 *
 * @retval FSP_SUCCESS              Period, count direction, and frequency stored in p_info.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The instance control structure is not opened.
 * @retval FSP_ERR_UNSUPPORTED      The selected clock source has no fixed cached CCM frequency.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;   /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    FSP_ERROR_RETURN(GTM_ATOM_MODE_SOMP == p_ext->gtm_atom_mode, FSP_ERR_UNSUPPORTED);
#else
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#endif

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;         /* PRQA S 3678 # Advisory R-8.13 */

    uint32_t gtm_atom_cm0 = p_atom_channel_cls->ATOM_CH_CM0_b.CM0;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    bool     hres_enabled = (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_ext->gtm_atom_hres_enabled);
    uint32_t cm0_reg      = hres_enabled ? (gtm_atom_cm0 >> 5U) : gtm_atom_cm0;
#else
    uint32_t cm0_reg = gtm_atom_cm0;
#endif
    uint32_t          period_counts   = (0U);
    timer_direction_t count_direction = TIMER_DIRECTION_DOWN;

    switch (p_ext->gtm_atom_somp_mode)
    {
        case GTM_ATOM_SOMP_MODE_ONE_SHOT_UP:
        case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP:
        {
            /* Get and store period. */
            period_counts   = cm0_reg;
            count_direction = TIMER_DIRECTION_UP;
            break;
        }

        default:                       /* GTM_ATOM_SOMP_MODE_UP_DOWN */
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

    p_info->clock_frequency = 0U;

    /* Get and store clock frequency */
    err = r_gtm_atom_get_channel_clock(p_instance_ctrl, &p_info->clock_frequency);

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
 * @retval FSP_ERR_UNSUPPORTED         The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    FSP_ERROR_RETURN(GTM_ATOM_MODE_SOMP == p_ext->gtm_atom_mode, FSP_ERR_UNSUPPORTED);
#endif

    gtm_atom_cls_reg_t * const    p_atom_unit_cls    = p_instance_ctrl->p_atom_unit_cls;     /* PRQA S 3678 # Advisory R-8.13 */
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;  /* PRQA S 3678 # Advisory R-8.13 */

    /* Get counter state. */
    p_status->state =
        (((p_atom_unit_cls->ATOM_AGC_ENDIS_STAT >> (2U * p_instance_ctrl->p_cfg->channel)) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
          3U) == 3U ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);                           /* PRQA S 3396 # Advisory R-12.1 */

    /* Read current counter value */
    p_status->counter = p_atom_channel_cls->ATOM_CH_CN0_b.CN0;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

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
fsp_err_t R_GTM_ATOM_CallbackSet (timer_ctrl_t * const          p_ctrl,               /* PRQA S 1505 # Advisory R-8.7 */
                                  void (                      * p_callback)(timer_callback_args_t * const p_args),
                                  void * const                  p_context,            /* PRQA S 3673 # Advisory R-8.13 */
                                  timer_callback_args_t * const p_callback_memory)
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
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
fsp_err_t R_GTM_ATOM_Close (timer_ctrl_t * const p_ctrl)                              /* PRQA S 1505 # Advisory R-8.7 */
{
    uint32_t id_isr_context = (0U);

    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    gtm_atom_cls_reg_t * const    p_atom_unit_cls    = p_instance_ctrl->p_atom_unit_cls;
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Disable interrupt configuration for ATOM. */
    p_atom_channel_cls->ATOM_CH_IRQ_MODE_b.IRQ_MODE    = 0U;                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN = GTM_ATOM_INTR_DISABLED;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN = GTM_ATOM_INTR_DISABLED;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU0TC = GTM_ATOM_CLR_INTR_FLAG;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU1TC = GTM_ATOM_CLR_INTR_FLAG;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear any pending AGC control. */
    p_atom_unit_cls->ATOM_AGC_ENDIS_CTRL &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_unit_cls->ATOM_AGC_OUTEN_CTRL &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_unit_cls->ATOM_AGC_FUPD_CTRL  &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_unit_cls->ATOM_AGC_INT_TRIG   &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable channel output and enable state directly in STAT registers. */
    p_atom_unit_cls->ATOM_AGC_ENDIS_STAT &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_unit_cls->ATOM_AGC_OUTEN_STAT &= ~((uint32_t) 2U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable update channel directly in GLB_CTRL. */
    p_atom_unit_cls->ATOM_AGC_GLB_CTRL &= ~((uint32_t) 2U << (16U + (2U * (uint32_t) p_instance_ctrl->p_cfg->channel))); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_ext->gtm_atom_trigger_source_enabled && p_ext->gtm_atom_time_base_trigger_enable)
    {
        uint8_t const agc_tbu_channel_bit =
            (uint8_t) ((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel);

        g_agc_tbu_channel_mask[p_ext->unit] &= (uint8_t) ~agc_tbu_channel_bit;

        if (0U == g_agc_tbu_channel_mask[p_ext->unit])
        {
            /* Last TBU user releases the unit-shared ACT_TB configuration. */
            p_atom_unit_cls->ATOM_AGC_ACT_TB_b.TB_TRIG = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_atom_unit_cls->ATOM_AGC_ACT_TB_b.TBU_SEL = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_atom_unit_cls->ATOM_AGC_ACT_TB_b.ACT_TB  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Clear software mirror for this channel in the current unit only. */
    g_enable_channel_mask[p_ext->unit] &= ~((uint32_t) 3U << (2U * (uint32_t) p_instance_ctrl->p_cfg->channel));

    /* Reset channel. */
    p_atom_unit_cls->ATOM_AGC_GLB_CTRL |= ((uint32_t) 1U << (8U + (uint32_t) p_instance_ctrl->p_cfg->channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Mark channel as closed. */
    p_instance_ctrl->open = GTM_ATOM_CLOSE;

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = ((uint32_t) p_ext->unit * GTM_ATOM_CHANNEL_MAX) + (uint32_t) p_instance_ctrl->p_cfg->channel;
    gp_gtm_atom_isr_context[id_isr_context] = NULL;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset ATOM Counter Register.
 *
 * @note To ensure a clean counter reset, this API shall be called only when the channel is disabled.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_Reset (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Reset counter to initial value. */
    p_atom_channel_cls->ATOM_CH_CN0_b.CN0 = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_ATOM_Enable is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_ATOM_Disable is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Clears GTM ATOM interrupt flags.
 *
 * @retval FSP_SUCCESS                 Interrupt flags cleared successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_Clear (timer_ctrl_t * const p_ctrl)                              /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Clear interrupt flags */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU0TC = GTM_ATOM_CLR_INTR_FLAG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU1TC = GTM_ATOM_CLR_INTR_FLAG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Generates a pseudo GTM ATOM interrupt.
 *
 * @retval FSP_SUCCESS                 Pseudo interrupt generated successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_GeneratePseudoIntr (timer_ctrl_t * const p_ctrl, gtm_atom_intr_type_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    uint32_t old_rf_prot;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    old_rf_prot = R_GTM0->GTM0_CTRL_b.RF_PROT;                                           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers disabled. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = GTM_ATOM_FORCINT_DISABLED;                             /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_atom_channel_cls->ATOM_CH_IRQ_FORCINT = ((uint32_t) 1U << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers enable. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the CM0 and CM1 compare values for a GTM ATOM channel operating in supported SOMP modes.
 *
 * This API updates CM0 and CM1 as one raw compare-value pair. It does not convert period counts or duty-cycle
 * counts. For standard period or duty updates, use R_GTM_ATOM_PeriodSet() or R_GTM_ATOM_DutyCycleSet().
 *
 * This API is intended for SOMP configurations where the counter is reset by a trigger input
 * (SOMP.RST_CCU0 = 1). In this configuration, the effective PWM period is defined by the trigger interval,
 * not by CM0. CM0 and CM1 are treated as raw compare positions within the trigger-defined period.
 *
 * In SOMP Continuous Counting Up mode with SOMP.RST_CCU0 configured to use a trigger input, CM0 and CM1
 * define the compare points used to generate output edges according to the current ATOM configuration.
 *
 * In SOMP Continuous Counting Up-Down mode with SOMP.RST_CCU0 configured to use a trigger input, CM1 defines
 * the compare threshold for ATOM_OUT and CM0 defines the compare threshold for ATOM_OUT_T. The trigger input
 * changes the counter direction from up-counting to down-counting, and the counter changes back to up-counting
 * when CN0 reaches 0.
 *
 * If shadow update is enabled, the values are written to SR0 and SR1 and are transferred to CM0 and CM1 by the
 * configured ATOM update mechanism. If shadow update is disabled, the values are written directly to CM0 and CM1.
 *
 * HRES support:
 * - HRES is supported only in SOMP Continuous Counting Up mode when SOMP.RST_CCU0 uses EXT_TRIGIN.
 * - In HRES mode, cm0_counts and cm1_counts are interpreted as raw HRES-encoded register values:
 *   bits [23:5] define the cluster-clock steps and bits [4:0] define the HRES microsteps.
 * - This API does not support HRES when SOMP.RST_CCU0 uses ATOM_CH_TRIGIN because that path depends on
 *   the preceding channel's HRES trigger chain.
 * - This API does not convert system-step and microstep values. The caller must provide cm0_counts and
 *   cm1_counts in the final register format.
 *
 * @note This API supports SOMP Continuous Counting Up mode and SOMP Continuous Counting Up-Down mode
 *       when SOMP.RST_CCU0 is configured to use a trigger input. When HRES is enabled, support is
 *       limited to SOMP Continuous Counting Up mode with EXT_TRIGIN as the reset trigger.
 * @note HRES support is limited to SOMP Continuous Counting Up mode with EXT_TRIGIN as the reset trigger.
 * @note This API does not calculate or validate the trigger interval. The application must ensure that
 *       cm0_counts and cm1_counts are valid for the actual trigger timing and selected clock resolution.
 * @note This API is not supported when ARU or PCM mode is enabled.
 * @note This API is not supported when SR0 is configured as a trigger source.
 *
 * @param[in]  p_ctrl       Pointer to the ATOM instance control block.
 * @param[in]  cm0_counts   Raw CM0 compare value. If shadow update is enabled, this value is written to SR0.
 *                          In HRES mode, this is a raw HRES-encoded value with cluster-clock steps in bits
 *                          [23:5] and HRES microsteps in bits [4:0].
 * @param[in]  cm1_counts   Raw CM1 compare value. If shadow update is enabled, this value is written to SR1.
 *                          In HRES mode, this is a raw HRES-encoded value with cluster-clock steps in bits
 *                          [23:5] and HRES microsteps in bits [4:0].
 *
 * @retval FSP_SUCCESS              Compare values updated successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED      The current configuration is not supported by this API.
 * @retval FSP_ERR_INVALID_ARGUMENT cm0_counts or cm1_counts is out of range or violates HRES constraints.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ATOM_CompareValueSet (timer_ctrl_t * const p_ctrl, uint32_t const cm0_counts, uint32_t const cm1_counts) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;                                    /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_ATOM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if GTM_ATOM_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(GTM_ATOM_MODE_SOMP == p_ext->gtm_atom_mode, FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN((((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_ext->gtm_atom_somp_mode) ||
                       (GTM_ATOM_SOMP_MODE_CONTINUOUS_UP_DOWN == p_ext->gtm_atom_somp_mode)) &&
                      (GTM_ATOM_RESET_CCU0 != p_ext->gtm_atom_somp_reset_ccu0)),
                     FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN(false == p_ext->gtm_atom_aru_enabled, FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN(false == p_ext->gtm_atom_pcm_mode_enabled, FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN(GTM_ATOM_SOMP_SR0_AS_SHADOW_CM0 == p_ext->gtm_atom_somp_sr0_trig, FSP_ERR_UNSUPPORTED);

 #if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)
    if (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_ext->gtm_atom_hres_enabled)
    {
        /*
         * HRES is supported by this API only in SOMP Continuous Counting Up mode
         * when RST_CCU0 uses EXT_TRIGIN. The ATOM_CH_TRIGIN path is not supported
         * because it depends on the preceding channel's HRES trigger chain.
         */
        FSP_ERROR_RETURN(GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_ext->gtm_atom_somp_mode, FSP_ERR_UNSUPPORTED);

        FSP_ERROR_RETURN(cm0_counts <= GTM_ATOM_COMPARE_VALUES_COUNT_MAX, FSP_ERR_INVALID_ARGUMENT);

        FSP_ERROR_RETURN(cm1_counts <= GTM_ATOM_COMPARE_VALUES_COUNT_MAX, FSP_ERR_INVALID_ARGUMENT);

        uint32_t const cm0_sys_steps  = (cm0_counts >> 5U);
        uint32_t const cm1_sys_steps  = (cm1_counts >> 5U);
        uint32_t const cm0_microsteps = (cm0_counts & GTM_ATOM_HRES_MICROSTEP_MASK);
        uint32_t const cm1_microsteps = (cm1_counts & GTM_ATOM_HRES_MICROSTEP_MASK);

        /* If the upper HRES bits [23:5] are zero, the lower HRES bits [4:0] must also be zero. */
        FSP_ERROR_RETURN(((0U != cm0_sys_steps) || (0U == cm0_microsteps)), FSP_ERR_INVALID_ARGUMENT);

        FSP_ERROR_RETURN(((0U != cm1_sys_steps) || (0U == cm1_microsteps)), FSP_ERR_INVALID_ARGUMENT);

        /*
         * HRES with RST_CCU0 = 1 allows CM1 <= CM0 - 32 or CM1 == CM0.
         * CM1 > CM0 is not allowed.
         */
        FSP_ERROR_RETURN(cm1_counts <= cm0_counts, FSP_ERR_INVALID_ARGUMENT);

        if (cm1_counts != cm0_counts)
        {
            FSP_ERROR_RETURN((cm0_counts - cm1_counts) >= 32U, FSP_ERR_INVALID_ARGUMENT);
        }
    }
    else
 #endif
    {
        FSP_ERROR_RETURN(cm0_counts <= GTM_ATOM_COMPARE_VALUES_COUNT_MAX, FSP_ERR_INVALID_ARGUMENT);

        FSP_ERROR_RETURN(cm1_counts <= GTM_ATOM_COMPARE_VALUES_COUNT_MAX, FSP_ERR_INVALID_ARGUMENT);
    }
#endif

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    if (GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE == p_ext->gtm_atom_enable_update_shadow)
    {
        /* Disable update channel. */
        r_gtm_atom_upen_field_set(p_instance_ctrl, (uint32_t) GTM_ATOM_CHANNEL_SHADOW_UPDATE_DISABLE);

        /* Update shadow registers as a consistent raw compare pair. */
        p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = cm0_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = cm1_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable update channel. */
        r_gtm_atom_upen_field_set(p_instance_ctrl, (uint32_t) GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE);
    }
    else
    {
        /* Shadow update disabled: write CM0/CM1 directly. */
        p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = cm0_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = cm1_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/** @} (end addtogroup GTM_ATOM) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Retrieves the resolved CCM clock frequency currently used by the specified ATOM channel.
 *
 * @param[in]  p_instance_ctrl   Pointer to the ATOM instance control block.
 * @param[out] p_freq_hz         Pointer to store the resolved clock frequency in Hz.
 *
 * @retval FSP_SUCCESS           A non-zero CCM clock frequency was returned.
 * @retval FSP_ERR_UNSUPPORTED   The selector is trigger-based/reserved or the CCM cache entry is zero.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_atom_get_channel_clock (gtm_atom_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                               uint32_t * const                 p_freq_hz)
{
    gtm_atom_cls_ch_reg_t * const   p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;    /* PRQA S 3678 # Advisory R-8.13 */
    gtm_atom_extended_cfg_t const * p_ext              =
        (gtm_atom_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                      /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t clk_src_index = 0U;

    *p_freq_hz = GTM_ATOM_CLOCK_FREQ_ZERO;

#if (1U == BSP_FEATURE_GTM_IP_GEN_3)                                       /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    uint32_t const eclk_src = p_atom_channel_cls->ATOM_CH_CTRL_b.ECLK_SRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    clk_src_index = p_atom_channel_cls->ATOM_CH_CTRL_b.CLK_SRC_SR;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ECLK_SRC=1 with CLK_SRC_SR 3..6 selects reserved, stopped, or trigger-based sources. */
    if ((0U != eclk_src) &&
        (clk_src_index >= GTM_ATOM_U2A_ECLK_NON_CMU_CLK_SRC_INDEX_3) &&
        (clk_src_index <= GTM_ATOM_U2A_ECLK_NON_CMU_CLK_SRC_INDEX_6))
    {
        return FSP_ERR_UNSUPPORTED;
    }

#else
    clk_src_index = p_atom_channel_cls->ATOM_CH_CTRL_b.CLK_SRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (clk_src_index > GTM_ATOM_CCM_CLK_RES_MAX)
    {
        return FSP_ERR_UNSUPPORTED;
    }
#endif

    *p_freq_hz = gp_gtm_ccm_clk_freq[(uint32_t) p_ext->unit][clk_src_index];

    if (GTM_ATOM_CLOCK_FREQ_ZERO == *p_freq_hz)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Caches the ATOM configuration and register block pointers in the instance control block.
 *
 * @param[in,out] p_instance_ctrl    Pointer to the ATOM instance control block.
 * @param[in]     p_cfg              Pointer to the timer configuration.
 **********************************************************************************************************************/
static void r_gtm_atom_common_open (gtm_atom_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    p_instance_ctrl->p_cfg = p_cfg;
    p_instance_ctrl->p_reg = R_GTM0_ATOM;                                          /* PRQA S 0306 # Advisory R-11.4 */

    /* Store the unit-level CLS register block pointer for the configured ATOM unit. */
    p_instance_ctrl->p_atom_unit_cls = &p_instance_ctrl->p_reg->CLS[p_ext->unit];

    /* Store the layout-mapped channel register block pointer for the configured channel. */
    p_instance_ctrl->p_atom_channel_cls = r_gtm_atom_ch_ptr(p_instance_ctrl->p_atom_unit_cls, p_cfg->channel);
}

/*******************************************************************************************************************//**
 * Initializes the ATOM channel hardware according to the cached configuration.
 *
 * @param[in,out] p_instance_ctrl    Pointer to the initialized ATOM instance control block.
 *
 * @retval FSP_SUCCESS              Hardware initialization completed successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT The configured channel clock source is unsupported.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_atom_hardware_initialize (gtm_atom_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t                 err   = FSP_SUCCESS;
    timer_cfg_t const * const p_cfg = p_instance_ctrl->p_cfg;
    gtm_atom_extended_cfg_t * p_ext = (gtm_atom_extended_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Use cached, layout-mapped register pointers to access CLS and channel registers. */
    gtm_atom_cls_reg_t * const    p_atom_unit_cls    = p_instance_ctrl->p_atom_unit_cls;
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Reset channel. */
    p_atom_unit_cls->ATOM_AGC_GLB_CTRL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                         ((uint32_t) GTM_ATOM_RST_CHANNEL <<
                                          (GTM_ATOM_RST_CH_POS + (uint32_t) p_cfg->channel));

    /* Set ATOM mode. */
    p_atom_channel_cls->ATOM_CH_CTRL_b.MODE = (uint32_t) p_ext->gtm_atom_mode;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)                                                       /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Set shadow signal level. */
    p_atom_channel_cls->ATOM_CH_CTRL_SR_b.SL_SR = (uint32_t) p_ext->gtm_atom_active_state; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Set signal level. */
    p_atom_channel_cls->ATOM_CH_CTRL_b.SL = (uint32_t) p_ext->gtm_atom_active_state;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable ARU. */
    p_atom_channel_cls->ATOM_CH_CTRL_b.ARU_EN = (uint32_t) p_ext->gtm_atom_aru_enabled;    /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ARU read address 0/1. */
    p_atom_channel_cls->ATOM_CH_RDADDR_b.RDADDR0 = p_ext->gtm_atom_aru_read_addr_0;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_atom_channel_cls->ATOM_CH_RDADDR_b.RDADDR1 = p_ext->gtm_atom_aru_read_addr_1;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure clock source for channel. */
    err = r_gtm_atom_clk_src_apply(p_atom_channel_cls,
                                   p_ext->gtm_atom_ch_clock_source,
                                   p_ext->gtm_atom_clk_src_group_sel);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)                                                               /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Configure control shadow clock source for channel */
    p_atom_channel_cls->ATOM_CH_CTRL_SR_b.CLK_SRC_SR = (uint32_t) p_ext->gtm_atom_ch_clock_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Enable freeze mode. */
    p_atom_channel_cls->ATOM_CH_CTRL_b.FREEZE = (uint32_t) p_ext->gtm_atom_freeze_mode_enable;     /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    switch (p_ext->gtm_atom_mode)
    {
        case GTM_ATOM_MODE_SOMP:
        {
            /* Select ARU data. */
            p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                ((uint32_t) p_ext->gtm_atom_aru_data_sel <<
                                                 GTM_ATOM_SOMP_ARU_DATA_SEL_POS);

            switch (p_ext->gtm_atom_somp_mode)
            {
                case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP:
                {
                    r_gtm_atom_update_cm(p_instance_ctrl);
                    p_atom_channel_cls->ATOM_CH_CTRL_b.UDMODE = GTM_ATOM_SOMP_UP_DOWN_COUNTER_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.OSM    = GTM_ATOM_OSM_CONTINUOUS;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP_DOWN:
                {
                    r_gtm_atom_update_cm(p_instance_ctrl);
                    p_atom_channel_cls->ATOM_CH_CTRL_b.UDMODE = (uint32_t) p_ext->gtm_atom_somp_udmode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.OSM    = GTM_ATOM_OSM_CONTINUOUS;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case GTM_ATOM_SOMP_MODE_ONE_SHOT_UP:
                {
                    r_gtm_atom_update_cm(p_instance_ctrl);
                    p_atom_channel_cls->ATOM_CH_CTRL_b.UDMODE = GTM_ATOM_SOMP_UP_DOWN_COUNTER_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.OSM    = GTM_ATOM_OSM_ONE_SHOT;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                default:
                {
                    r_gtm_atom_update_cm(p_instance_ctrl);
                    p_atom_channel_cls->ATOM_CH_CTRL_b.UDMODE = (uint32_t) p_ext->gtm_atom_somp_udmode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.OSM    = GTM_ATOM_OSM_ONE_SHOT;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }
            }

            /* OSM_TRIG valid only when OSM=1 and RST_CCU0=0. */
            if (GTM_ATOM_OSM_ONE_SHOT == p_atom_channel_cls->ATOM_CH_CTRL_b.OSM)                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                /* Force ARU off for one-shot. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.ARU_EN = GTM_ATOM_SOMP_ARU_INPUT_STREAM_DISABLED;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Force RST_CCU0 = 0 for one-shot so OSM_TRIG is valid. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.RST_CCU0 = GTM_ATOM_SOMP_RESET_CNT_ON_MATCHING_COMPARISON; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (false != p_ext->gtm_atom_enable_osm_trigger)
                {
                    /* Wait TRIGIN/EXT_TRIGIN. */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.OSM_TRIG = GTM_ATOM_SOMP_OSM_TRIGGER_ENABLE;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    /* ATOM_CH_TRIGIN = 0U, EXT_TRIGIN = 1.*/
                    p_atom_channel_cls->ATOM_CH_CTRL_b.EXT_TRIG = (uint32_t) p_ext->gtm_atom_trigger_osm; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    /* Software trigger by write CN0. */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.OSM_TRIG = GTM_ATOM_SOMP_OSM_TRIGGER_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }
            else
            {
                if (p_ext->gtm_atom_somp_reset_ccu0 == GTM_ATOM_RESET_CCU0)
                {
                    /* Reset counter on matching comparison. */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.RST_CCU0 = GTM_ATOM_SOMP_RESET_CNT_ON_MATCHING_COMPARISON; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    /* SR0 used for ATOM_OUT_T of instance i and channel x. */
                    p_atom_channel_cls->ATOM_CH_CTRL |=                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        ((uint32_t) p_ext->gtm_atom_somp_sr0_trig <<
                                                         GTM_ATOM_SOMP_SR0_TRIG_POS);

                    if (GTM_ATOM_SOMP_SR0_AS_TRIGGER == p_ext->gtm_atom_somp_sr0_trig)
                    {
                        p_atom_channel_cls->ATOM_CH_CTRL_b.TRIG_PULSE = (uint32_t) p_ext->gtm_atom_somp_sr0_trig_pulse; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
                else if (p_ext->gtm_atom_somp_reset_ccu0 == GTM_ATOM_RESET_TRIGGER_IN)
                {
                    /* Reset counter on trigger of ATOM_CH_TRIGOUT[x-1:x-1]. */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.RST_CCU0 = GTM_ATOM_SOMP_RESET_CNT_ON_TRIGGER;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.EXT_TRIG = GTM_ATOM_SOMP_TRIGGER_SOURCE_CHANNEL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    /* Reset counter on trigger of EXT_TRIGIN. */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.RST_CCU0 = GTM_ATOM_SOMP_RESET_CNT_ON_TRIGGER;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_CTRL_b.EXT_TRIG = GTM_ATOM_SOMP_TRIGGER_SOURCE_EXTERNAL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }

            /* Enable PCM. */
            if ((GTM_ATOM_SOMP_PCM_ODD_NUMBERED_CHANNELS == (p_cfg->channel % 2U)) &&
                ((p_ext->gtm_atom_somp_mode == GTM_ATOM_SOMP_MODE_CONTINUOUS_UP) ||
                 (p_ext->gtm_atom_somp_mode ==
                  GTM_ATOM_SOMP_MODE_ONE_SHOT_UP)))
            {
                p_atom_channel_cls->ATOM_CH_CTRL |=                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_pcm_mode_enabled << /* PRQA S 4304 # Advisory R-10.5 */
                                                     GTM_ATOM_SOMP_BITREV_POS);                     /* PRQA S 4304 # Advisory R-10.5 */
            }

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)

            /* Enable HRES. */
            p_atom_channel_cls->ATOM_CH_CTRL2_b.HRES = (uint32_t) p_ext->gtm_atom_hres_enabled; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

            /* Select trigger out. */
            if (p_ext->gtm_atom_trigout_sel == GTM_ATOM_TRIGOUT_SEL_CCU0)
            {
                /* Select trigger out is CCU0 compare match. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.TRIGOUT = GTM_ATOM_TRIGOUT_SOURCE_CCU0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else if (p_ext->gtm_atom_trigout_sel == GTM_ATOM_TRIGOUT_SEL_TRIGIN)
            {
                /* Select trigger out is trigger in. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.TRIGOUT    = GTM_ATOM_TRIGOUT_SOURCE_INPUT;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CTRL_b.EXTTRIGOUT = GTM_ATOM_TRIGOUT_INPUT_CHANNEL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                /* Select trigger out is external trigger in. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.TRIGOUT    = GTM_ATOM_TRIGOUT_SOURCE_INPUT;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CTRL_b.EXTTRIGOUT = GTM_ATOM_TRIGOUT_INPUT_EXTERNAL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            break;
        }

        case GTM_ATOM_MODE_SOMC:
        {
            if (!p_ext->gtm_atom_aru_enabled)
            {
                /* Signal level control. */
                p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_somc_signal_level_ctrl <<
                                                     GTM_ATOM_SOMC_SIGNAL_LEVEL_CTRL_POS);

                /* Compare strategy. */
                p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_somc_compare_strategy <<
                                                     GTM_ATOM_SOMC_COMPARE_STRATEGY_POS);
            }
            else
            {
                /* Aru blocking mode. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.ABM = (uint32_t) p_ext->gtm_atom_somc_aru_blocking_enable; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* Select time base for comparison. */
            p_atom_channel_cls->ATOM_CH_CTRL |=                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                ((uint32_t) p_ext->gtm_atom_somc_tb12_sel <<
                                                 GTM_ATOM_SOMC_TB12_SEL_POS);

            /* CCUx compare strategy. */
            p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                ((uint32_t) p_ext->gtm_atom_somc_cmp_ctrl <<
                                                 GTM_ATOM_SOMC_CMP_CTRL_POS);

            /* Extended update mode via CPU ARU. */
            p_atom_channel_cls->ATOM_CH_CTRL |= ((uint32_t) p_ext->gtm_atom_somc_eupm << GTM_ATOM_SOMC_EUPM_POS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Select trigger out. */
            if (p_ext->gtm_atom_somc_trigout == GTM_ATOM_SOMC_TRIGOUT_CCU0)
            {
                p_atom_channel_cls->ATOM_CH_CTRL_b.TRIGOUT = GTM_ATOM_TRIGOUT_SOURCE_CCU0;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else if (p_ext->gtm_atom_somc_trigout == GTM_ATOM_SOMC_TRIGOUT_TRIGIN)
            {
                p_atom_channel_cls->ATOM_CH_CTRL_b.TRIGOUT    = GTM_ATOM_TRIGOUT_SOURCE_INPUT;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CTRL_b.EXTTRIGOUT = GTM_ATOM_TRIGOUT_INPUT_CHANNEL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_atom_channel_cls->ATOM_CH_CTRL_b.TRIGOUT    = GTM_ATOM_TRIGOUT_SOURCE_INPUT;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CTRL_b.EXTTRIGOUT = GTM_ATOM_TRIGOUT_INPUT_EXTERNAL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* CCU0 compare value. */
            p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_ext->gtm_atom_somc_ccm0_compare;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* CCU1 compare value. */
            p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_ext->gtm_atom_somc_ccm1_compare;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case GTM_ATOM_MODE_SOMS:
        {
            /* Enable one shot mode. */
            p_atom_channel_cls->ATOM_CH_CTRL |= ((uint32_t) p_ext->gtm_atom_soms_osm_enable << GTM_ATOM_SOMS_OSM_POS); /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Select force update. */
            p_atom_channel_cls->ATOM_CH_CTRL |=                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                ((uint32_t) p_ext->gtm_atom_soms_ext_fupd <<
                                                 GTM_ATOM_SOMS_EXT_FUPD_POS);

            /* SR0 value. */
            p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_ext->gtm_atom_soms_sr0_value;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* SR1 value. */
            p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_ext->gtm_atom_soms_sr1_value;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* CM0 value. */
            p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_ext->gtm_atom_soms_ccm0_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* CM1 value. */
            p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_ext->gtm_atom_soms_ccm1_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            if (!p_ext->gtm_atom_aru_enabled)
            {
                /* Shift direction. */
                p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_soms_shift_direction <<
                                                     GTM_ATOM_SOMS_ACB0_POS);

                /* Double shift output. */
                p_atom_channel_cls->ATOM_CH_CTRL |=                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_soms_double_sift_enable << /* PRQA S 4304 # Advisory R-10.5 */
                                                     GTM_ATOM_SOMS_DSO_POS);                               /* PRQA S 4304 # Advisory R-10.5 */
            }

            break;
        }

        case GTM_ATOM_MODE_SOMB:
        {
            if (!p_ext->gtm_atom_aru_enabled)
            {
                p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_somb_signal_level_control <<
                                                     GTM_ATOM_SOMB_ACB10_POS);
                p_atom_channel_cls->ATOM_CH_CTRL |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    ((uint32_t) p_ext->gtm_atom_somb_compare_strategy <<
                                                     GTM_ATOM_SOMB_ACB42_POS);
            }
            else
            {
                /* Aru blocking mode. */
                p_atom_channel_cls->ATOM_CH_CTRL_b.ABM = (uint32_t) p_ext->gtm_atom_somb_aru_blocking_enable; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_ext->gtm_atom_somb_sr0_init_value;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_ext->gtm_atom_somb_sr1_init_value;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            p_atom_channel_cls->ATOM_CH_CTRL_b.SOMB = GTM_ATOM_SOMB_ENABLE;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Select time base for comparison. */
            p_atom_channel_cls->ATOM_CH_CTRL |=                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                ((uint32_t) p_ext->gtm_atom_somb_tb12_sel <<
                                                 GTM_ATOM_SOMB_TB12_SEL_POS);

            break;
        }

        default:                       /* SOMI mode. */
        {
            break;
        }
    }

    /* Trigger source configuration. */
    if (p_ext->gtm_atom_trigger_source_enabled)
    {
        if (p_ext->gtm_atom_time_base_trigger_enable)
        {
            uint8_t const agc_tbu_channel_bit = (uint8_t) ((uint32_t) 1U << (uint32_t) p_cfg->channel);

            if (0U == g_agc_tbu_channel_mask[p_ext->unit])
            {
                /* First TBU user owns the unit-shared ACT_TB configuration. */
                p_atom_unit_cls->ATOM_AGC_ACT_TB_b.TB_TRIG = GTM_ATOM_TB_TRIG_NO_TRIGGER_REQUEST;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_unit_cls->ATOM_AGC_ACT_TB_b.TBU_SEL = (uint32_t) p_ext->gtm_atom_timestamp_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_unit_cls->ATOM_AGC_ACT_TB_b.ACT_TB  = p_ext->gtm_atom_tbu_time_base;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            g_agc_tbu_channel_mask[p_ext->unit] |= agc_tbu_channel_bit;
        }

        /* Configure internal trigger command for this channel. */
        uint32_t const agc_shift        = GTM_ATOM_AGC_CHANNEL_CTRL_WIDTH * (uint32_t) p_cfg->channel;
        uint32_t const agc_field_mask   = (uint32_t) 3U << agc_shift;
        uint32_t const int_trig_command = p_ext->gtm_atom_internal_channel ? (uint32_t) 2U : (uint32_t) 1U;
        p_atom_unit_cls->ATOM_AGC_INT_TRIG = int_trig_command << agc_shift; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable channel. */
        g_enable_channel_mask[p_ext->unit] =
            (g_enable_channel_mask[p_ext->unit] & ~agc_field_mask) |
            ((uint32_t) p_ext->gtm_atom_channel_control << agc_shift);

        /* Enable output. */
        p_atom_unit_cls->ATOM_AGC_OUTEN_CTRL =                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                               (p_atom_unit_cls->ATOM_AGC_OUTEN_CTRL & ~agc_field_mask) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                               ((uint32_t) p_ext->gtm_atom_output_enable_control << agc_shift);

        /* Force update. */
        p_atom_unit_cls->ATOM_AGC_FUPD_CTRL =                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                              ((uint32_t) p_ext->gtm_atom_enable_force_update <<
                                               (GTM_ATOM_AGC_CHANNEL_CTRL_WIDTH * (uint32_t) p_cfg->channel));

        /* Enable update channel. */
        p_atom_unit_cls->ATOM_AGC_GLB_CTRL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                             ((uint32_t) p_ext->gtm_atom_enable_update_shadow <<
                                              (GTM_ATOM_AGC_UPEN_CTRL_POS +
                                               (GTM_ATOM_AGC_CHANNEL_CTRL_WIDTH *
                                                (uint32_t) p_instance_ctrl->p_cfg->channel)));
    }
    else
    {
        /* Enable output. */
        p_atom_unit_cls->ATOM_AGC_OUTEN_STAT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                               ((uint32_t) p_ext->gtm_atom_output_enable_control <<
                                                (GTM_ATOM_AGC_CHANNEL_CTRL_WIDTH *
                                                 (uint32_t) p_instance_ctrl->p_cfg->channel));
    }

    return err;
}

/*******************************************************************************************************************//**
 * Initializes the ATOM channel interrupt configuration.
 *
 * Pending flags are cleared before the configured interrupt sources are enabled.
 *
 * @param[in] p_instance_ctrl    Pointer to the initialized ATOM instance control block.
 **********************************************************************************************************************/
static void r_gtm_atom_irq_init (gtm_atom_instance_ctrl_t * const p_instance_ctrl)                                   /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_atom_extended_cfg_t     * p_ext              = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Keep interrupt sources disabled while mode and pending state are initialized. */
    p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN = GTM_ATOM_INTR_DISABLED;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN = GTM_ATOM_INTR_DISABLED;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_atom_channel_cls->ATOM_CH_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_ext->gtm_atom_irq_mode;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear stale pending flags before enabling the interrupt sources. */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU0TC = GTM_ATOM_CLR_INTR_FLAG;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU1TC = GTM_ATOM_CLR_INTR_FLAG;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable configured interrupt sources last. */
    p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN = (uint32_t) p_ext->gtm_atom_interrupt_ccu0_enabled;          /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN = (uint32_t) p_ext->gtm_atom_interrupt_ccu1_enabled;          /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Update Channel compare register for channel.
 *
 * @param[in]  p_instance_ctrl           Instance control block.
 **********************************************************************************************************************/
static void r_gtm_atom_update_cm (gtm_atom_instance_ctrl_t * const p_instance_ctrl)                                  /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_atom_extended_cfg_t     * p_extend           = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    bool const sr0_as_trigger    = (GTM_ATOM_SOMP_SR0_AS_TRIGGER == p_extend->gtm_atom_somp_sr0_trig);
    bool const reset_by_ccu0     = (GTM_ATOM_RESET_CCU0 == p_extend->gtm_atom_somp_reset_ccu0);
    bool const use_shadow_update =
        ((GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE == p_extend->gtm_atom_enable_update_shadow) &&
         (p_extend->gtm_atom_trigger_source_enabled));

    switch (p_extend->gtm_atom_somp_mode)
    {
        case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP:
        {
#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)

            /* HRES supported only in continuous up mode. */
            if (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_extend->gtm_atom_hres_enabled)
            {
                r_gtm_atom_update_cm_micro_steps(p_instance_ctrl);
                break;
            }
#endif

            if (sr0_as_trigger)
            {
                p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_sr0_init_value;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_sr1_init_value;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_instance_ctrl->p_cfg->period_counts;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_instance_ctrl->p_cfg->duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else                                                                                   /* GTM_ATOM_SOMP_SR0_AS_SHADOW_CM0 == p_extend->gtm_atom_somp_sr0_trig */
            {
                /* Non-HRES path (raw register values). */
                if (use_shadow_update)
                {
                    p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_sr0_init_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_sr1_init_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    if (reset_by_ccu0)
                    {
                        p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_instance_ctrl->p_cfg->period_counts;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_instance_ctrl->p_cfg->duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                    else
                    {
                        /* Use raw compare values when CN0 is controlled by trigger input. */
                        p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_extend->gtm_atom_somp_ccu0_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_extend->gtm_atom_somp_ccu1_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }

            break;
        }

        case GTM_ATOM_SOMP_MODE_ONE_SHOT_UP:
        {
            if (use_shadow_update)
            {
                p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_sr0_init_value;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_sr1_init_value;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_instance_ctrl->p_cfg->period_counts;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_instance_ctrl->p_cfg->duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            break;
        }

        case GTM_ATOM_SOMP_MODE_ONE_SHOT_UP_DOWN:
        {
            if (use_shadow_update)
            {
                p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_sr0_init_value;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_sr1_init_value;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = (uint32_t) ((p_instance_ctrl->p_cfg->period_counts >> 1U) + 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM1_b.CM1 =                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (uint32_t) (((p_instance_ctrl->p_cfg->period_counts >> 1U) +
                                                                     1U) -
                                                                    ((p_instance_ctrl->p_cfg->duty_cycle_counts + 1U) >>
                                                                     1U));
            }

            break;
        }

        case GTM_ATOM_SOMP_MODE_CONTINUOUS_UP_DOWN:
        {
            if (sr0_as_trigger)
            {
                p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_sr0_init_value;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_sr1_init_value;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = (uint32_t) ((p_instance_ctrl->p_cfg->period_counts >> 1U) + 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM1_b.CM1 =                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (uint32_t) (((p_instance_ctrl->p_cfg->period_counts >> 1U) +
                                                                     1U) -
                                                                    ((p_instance_ctrl->p_cfg->duty_cycle_counts + 1U) >>
                                                                     1U));
            }
            else                                                                                    /* GTM_ATOM_SOMP_SR0_AS_SHADOW_CM0 == p_extend->gtm_atom_somp_sr0_trig */
            {
                if (use_shadow_update)
                {
                    p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_sr0_init_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_sr1_init_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    if (reset_by_ccu0)
                    {
                        p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint32_t) ((p_instance_ctrl->p_cfg->period_counts >>
                                                                             1U) + 1U);
                        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint32_t) (((p_instance_ctrl->p_cfg->period_counts >>
                                                                              1U) + 1U) -
                                                                            ((p_instance_ctrl->p_cfg->duty_cycle_counts
                                                                              +
                                                                              1U) >> 1U));
                    }
                    else
                    {
                        /* Use raw compare values when CN0 is controlled by trigger input. */
                        p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_extend->gtm_atom_somp_ccu0_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_extend->gtm_atom_somp_ccu1_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }

            break;
        }

        default:                       /* PRQA S 2016 # DP_MSR_R-16.4_UC1 */
        {
            break;
        }
    }
}

#if (1U == BSP_FEATURE_GTM_ATOM_HRES_MODE_SUPPORT)

/*******************************************************************************************************************//**
 * Update Channel compare register for HRES Mode.
 *
 * @param[in]  p_instance_ctrl           Instance control block.
 **********************************************************************************************************************/
static void r_gtm_atom_update_cm_micro_steps (gtm_atom_instance_ctrl_t * const p_instance_ctrl)        /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_atom_extended_cfg_t * p_extend = (gtm_atom_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint32_t period_counts_hres_steps     = 0U;
    uint32_t duty_cycle_counts_hres_steps = 0U;

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    if ((GTM_ATOM_SOMP_MODE_CONTINUOUS_UP == p_extend->gtm_atom_somp_mode) &&
        (GTM_ATOM_SOMP_MODE_HRES_ENABLED == p_extend->gtm_atom_hres_enabled))
    {
        if (GTM_ATOM_RESET_CCU0 != p_extend->gtm_atom_somp_reset_ccu0)
        {
            /*
             * In HRES trigger-defined period mode, CM0/CM1 are raw HRES-encoded compare values.
             * The values already contain cluster-clock steps in bits [23:5] and HRES microsteps in bits [4:0].
             */
            if (GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE == p_extend->gtm_atom_enable_update_shadow)
            {
                p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = p_extend->gtm_atom_somp_ccu0_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = p_extend->gtm_atom_somp_ccu1_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = p_extend->gtm_atom_somp_ccu0_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = p_extend->gtm_atom_somp_ccu1_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
        else if ((GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE == p_extend->gtm_atom_enable_update_shadow) &&
                 (p_extend->gtm_atom_trigger_source_enabled))
        {
            /* Set shadow register SR0/SR1 init value as raw sys-clk steps and convert to HRES format. */
            period_counts_hres_steps = r_gtm_atom_hres_set((uint32_t) p_extend->gtm_atom_somp_sr0_init_value,
                                                           (uint32_t) p_extend->gtm_atom_somp_hres_sr0_microstep);

            duty_cycle_counts_hres_steps =
                r_gtm_atom_hres_set((uint32_t) p_extend->gtm_atom_somp_sr1_init_value,
                                    (uint32_t) p_extend->gtm_atom_somp_hres_sr1_microstep);

            if (duty_cycle_counts_hres_steps > period_counts_hres_steps)
            {
                duty_cycle_counts_hres_steps = period_counts_hres_steps;
            }

            p_atom_channel_cls->ATOM_CH_SR0_b.SR0 = period_counts_hres_steps;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_atom_channel_cls->ATOM_CH_SR1_b.SR1 = duty_cycle_counts_hres_steps; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Set period_counts/duty_cycle_counts as raw sys-clk steps and convert to HRES format. */
            period_counts_hres_steps = r_gtm_atom_hres_set((uint32_t) p_instance_ctrl->p_cfg->period_counts,
                                                           (uint32_t) p_extend->gtm_atom_somp_hres_cm0_microstep);

            duty_cycle_counts_hres_steps =
                r_gtm_atom_hres_set((uint32_t) p_instance_ctrl->p_cfg->duty_cycle_counts,
                                    (uint32_t) p_extend->gtm_atom_somp_hres_cm1_microstep);

            /* Clamp duty compare value to the period compare value. */
            if (duty_cycle_counts_hres_steps >= period_counts_hres_steps)
            {
                duty_cycle_counts_hres_steps = period_counts_hres_steps;
            }

            p_atom_channel_cls->ATOM_CH_CM0_b.CM0 = period_counts_hres_steps;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_atom_channel_cls->ATOM_CH_CM1_b.CM1 = duty_cycle_counts_hres_steps; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
}

/*******************************************************************************************************************//**
 * Update Channel compare register for channel.
 *
 * @param[in]  sys_steps           Number of sysclk steps.
 * @param[in]  microsteps          Number of micro-steps.
 **********************************************************************************************************************/
static uint32_t r_gtm_atom_hres_set (uint32_t sys_steps, uint32_t microsteps)
{
    uint32_t l_sys_steps  = sys_steps;
    uint32_t l_microsteps = microsteps;
    l_sys_steps  &= GTM_ATOM_HRES_SYS_STEPS_MASK;
    l_microsteps &= GTM_ATOM_HRES_MICROSTEP_MASK;

    return (l_sys_steps << 5U) | l_microsteps;
}

#endif

/*******************************************************************************************************************//**
 * Update Channel compare register for channel.
 *
 * @param[in]  p_instance_ctrl           Pointer to ATOM instance control block.
 * @param[in]  field                     Update enabled/disabled.
 **********************************************************************************************************************/
static void r_gtm_atom_upen_field_set (gtm_atom_instance_ctrl_t * const p_instance_ctrl, uint32_t field) /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_atom_cls_reg_t * const p_atom_unit_cls = p_instance_ctrl->p_atom_unit_cls;

    uint32_t pos  = 16U + (2U * (uint32_t) p_instance_ctrl->p_cfg->channel);
    uint32_t mask = (3U << pos);                         /* PRQA S 4491 # DP_MSR_R-10.6_UC1 */

    uint32_t l_reg = p_atom_unit_cls->ATOM_AGC_GLB_CTRL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    l_reg = (l_reg & ~mask) | ((field & 3U) << pos);
    p_atom_unit_cls->ATOM_AGC_GLB_CTRL = l_reg;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Get a pointer to the ATOM channel register block.
 *
 * @param[in]  p_atom_unit_cls         Pointer to ATOM CLS register block.
 * @param[in]  channel                 ATOM channel number.
 *
 * @return Pointer to ATOM channel register block.
 **********************************************************************************************************************/
static inline gtm_atom_cls_ch_reg_t * r_gtm_atom_ch_ptr (gtm_atom_cls_reg_t * p_atom_unit_cls, uint32_t channel)
{
#if (1U == BSP_FEATURE_GTM_IP_GEN_3)   /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    if (0U == channel)
    {

        /* Base address of Channel 0 block starting at ATOM_CH0_RDADDR. */
        return (gtm_atom_cls_ch_reg_t *) (&p_atom_unit_cls->ATOM_CH0_RDADDR); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        return &p_atom_unit_cls->CH[channel - 1U];
    }

#else

    return &p_atom_unit_cls->CH[channel];
#endif
}

/*******************************************************************************************************************//**
 * Set ATOM[i]_CH[x] clock source via CTRL/CTRL_SR (for GTM IP v3.5.0.2 and V4.1).
 *
 * @param[in]  p_atom_channel_cls               Pointer to the ATOM channel register block.
 * @param[in]  channel_clk_src                  Clock source.
 * @param[in]  gtm_atom_clk_src_group_sel       Select clock source group for U2Ax devices.
 *
 * @retval FSP_SUCCESS                Clock source was encoded and applied to the channel.
 * @retval FSP_ERR_INVALID_ARGUMENT   Unsupported clock source for the active device.
 **********************************************************************************************************************/
static fsp_err_t r_gtm_atom_clk_src_apply (gtm_atom_cls_ch_reg_t * p_atom_channel_cls,
                                           gtm_atom_ch_clk_src_t   channel_clk_src,
                                           bool                    gtm_atom_clk_src_group_sel) /* PRQA S 3206 # Advisory R-2.7 */
{
#if (1U == BSP_FEATURE_GTM_IP_GEN_3)                                                           /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    uint32_t eclk_src   = (uint32_t) gtm_atom_clk_src_group_sel;                               /* PRQA S 4304 # Advisory R-10.5 */
    uint32_t clk_src_sr = 0U;

    switch (channel_clk_src)
    {
        case GTM_ATOM_CH_CLK_SRC_CCM0:
        case GTM_ATOM_CH_CLK_SRC_CCM1:
        case GTM_ATOM_CH_CLK_SRC_CCM2:
        case GTM_ATOM_CH_CLK_SRC_CCM7:
        {
            clk_src_sr = (uint32_t) channel_clk_src & 0x7U;
            break;
        }

        case GTM_ATOM_CH_CLK_SRC_CCM3:
        case GTM_ATOM_CH_CLK_SRC_CCM4:
        case GTM_ATOM_CH_CLK_SRC_CCM5:
        case GTM_ATOM_CH_CLK_SRC_CCM6:
        {
            eclk_src   = 0U;
            clk_src_sr = (uint32_t) channel_clk_src & 0x7U;
            break;
        }

        case GTM_ATOM_CH_CLK_SRC_TRIGGER_OUT:
        {
            eclk_src   = 1U;
            clk_src_sr = 0x5U;         /* TRIG[x-1]. */
            break;
        }

        case GTM_ATOM_CH_CLK_SRC_EXT_TRIGGER:
        {
            eclk_src   = 1U;
            clk_src_sr = 0x6U;         /* TIM_EXT_CAPTURE[x]. */
            break;
        }

        default:                       /* PRQA S 2024 # DP_MSR_R-16.3_UC1 */

            return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Set Extend CLK_SRC. */
    p_atom_channel_cls->ATOM_CH_CTRL_b.ECLK_SRC = eclk_src;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* CMU clock source. */
    p_atom_channel_cls->ATOM_CH_CTRL_b.CLK_SRC_SR = clk_src_sr; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#else
    FSP_PARAMETER_NOT_USED(gtm_atom_clk_src_group_sel);

    uint32_t clk_src = 0U;

    switch (channel_clk_src)
    {
        case GTM_ATOM_CH_CLK_SRC_CCM0:
        case GTM_ATOM_CH_CLK_SRC_CCM1:
        case GTM_ATOM_CH_CLK_SRC_CCM2:
        case GTM_ATOM_CH_CLK_SRC_CCM3:
        case GTM_ATOM_CH_CLK_SRC_CCM4:
        case GTM_ATOM_CH_CLK_SRC_CCM5:
        case GTM_ATOM_CH_CLK_SRC_CCM6:
        case GTM_ATOM_CH_CLK_SRC_CCM7:
        {
            clk_src = (uint32_t) channel_clk_src & 0xFU;
            break;
        }

        case GTM_ATOM_CH_CLK_SRC_TRIGGER_OUT:
        {
            clk_src = (uint32_t) GTM_ATOM_CH_CLK_SRC_TRIGGER_OUT; /* TRIGOUT[x-1:x-1]. */
            break;
        }

        case GTM_ATOM_CH_CLK_SRC_EXT_TRIGGER:
        {
            clk_src = (uint32_t) GTM_ATOM_CH_CLK_SRC_EXT_TRIGGER; /* EXT_TRIGIN. */
            break;
        }

        default:                                                  /* PRQA S 2024 # DP_MSR_R-16.3_UC1 */

            return FSP_ERR_INVALID_ARGUMENT;
    }
    p_atom_channel_cls->ATOM_CH_CTRL_b.CLK_SRC = clk_src;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATOM instance control block.
 * @param[in]     event      Event code.
 * @param[in]     capture    Event capture counts (if applicable).
 **********************************************************************************************************************/
static void r_gtm_atom_callback (gtm_atom_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Get pointer to instance control block. */
    gtm_atom_instance_ctrl_t * p_instance_ctrl = (gtm_atom_instance_ctrl_t *) p_ctrl;                      /* PRQA S 3678 # Advisory R-8.13 */
    timer_callback_args_t    * args            = p_instance_ctrl->p_callback_memory;

    timer_callback_args_t callback_args = {0};

    if (NULL == args)
    {
        /* Store callback arguments on stack when callback memory is not provided. */
        args = &callback_args;
    }

    args->event     = event;
    args->capture   = capture;
    args->p_context = p_instance_ctrl->p_context;
    args->channel   = p_instance_ctrl->p_cfg->channel;

    p_instance_ctrl->p_callback(args);
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
void gtm_atom_int_isr (gtm_atom_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    gtm_atom_cls_ch_reg_t * const p_atom_channel_cls = p_instance_ctrl->p_atom_channel_cls;

    /* Snapshot interrupt status before clearing. */
    uint32_t ccu0_pending = p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU0TC;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ccu1_pending = p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU1TC;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t ccu0_enabled = p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU0TC_IRQ_EN; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ccu1_enabled = p_atom_channel_cls->ATOM_CH_IRQ_EN_b.CCU1TC_IRQ_EN; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    bool ccu0_cause = ((0U != ccu0_pending) && (0U != ccu0_enabled));
    bool ccu1_cause = ((0U != ccu1_pending) && (0U != ccu1_enabled));

    /* Clear each enabled pending source before invoking callbacks. */
    if (ccu0_cause)
    {
        p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU0TC = GTM_ATOM_CLR_INTR_FLAG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (ccu1_cause)
    {
        p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY_b.CCU1TC = GTM_ATOM_CLR_INTR_FLAG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    uint32_t capture = 0U;

    /* Invoke the callback function only if a valid enabled interrupt source was detected. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        if (ccu0_cause)
        {
            r_gtm_atom_callback(p_instance_ctrl, TIMER_EVENT_COMPARE_MATCH_0, capture);
        }

        if (ccu1_cause)
        {
            r_gtm_atom_callback(p_instance_ctrl, TIMER_EVENT_COMPARE_MATCH_1, capture);
        }
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
