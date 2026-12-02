/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_dtm.h"                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static uint32_t r_gtm_dtm_bitmask(uint32_t const range);

static void r_gtm_dtm_write_channel_bit(volatile uint32_t * const p_reg,
                                        uint32_t const            bits_per_channel,
                                        uint32_t const            channel,
                                        uint32_t const            offset,
                                        uint32_t const            bit_range,
                                        uint32_t const            value);

static void r_gtm_dtm_clear_channel_bit(volatile uint32_t * const p_reg,
                                        uint32_t const            bits_per_channel,
                                        uint32_t const            channel,
                                        uint32_t const            offset,
                                        uint32_t const            bit_range);

static uint32_t r_gtm_dtm_get_channel_bit(volatile uint32_t const * const p_reg,
                                          uint32_t const                  bits_per_channel,
                                          uint32_t const                  channel,
                                          uint32_t const                  offset,
                                          uint32_t const                  bit_range);

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

static void r_gtm_dtm_ctrl2_write_channel(volatile uint32_t * const p_reg,
                                          uint32_t const            channel,
                                          uint32_t const            shutoff_sel,
                                          uint32_t const            shutoff_pol,
                                          uint32_t const            upd_mode);

static void r_gtm_dtm_ctrl2_clear_channel(volatile uint32_t * const p_reg, uint32_t const channel);

static void r_gtm_dtm_ctrl2_reset_channel(volatile uint32_t * const p_reg, uint32_t const channel);

#endif

static void r_gtm_dtm_reset_common(gtm_dtm_instance_ctrl_t const * const p_instance_ctrl);

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

static void r_gtm_dtm_reset_dead_time_shadow_register(gtm_dtm_instance_ctrl_t const * const p_instance_ctrl);

#endif

static void     r_gtm_dtm_asynchronous_update(gtm_dtm_instance_ctrl_t const * const p_instance_ctrl);
static void     r_gtm_dtm_reset_synchronous_shadow_register(gtm_dtm_instance_ctrl_t const * const p_instance_ctrl);
static void     r_gtm_dtm_update_micro_steps(gtm_dtm_instance_ctrl_t const * const p_instance_ctrl);
static uint32_t r_gtm_dtm_hres_set(uint32_t const sys_steps, uint32_t const microsteps);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* Note: The Dead Time Module (DTM) does not support the specific interrupt functionality. */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* GTM implementation of timer interface. */

const timer_api_t g_timer_on_gtm_dtm = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_DTM_Open, /* PRQA S 3635 ++ # Advisory R-17.12 */
    .start           = R_GTM_DTM_Start,
    .stop            = R_GTM_DTM_Stop,
    .reset           = R_GTM_DTM_Reset,
    .enable          = R_GTM_DTM_Enable,
    .disable         = R_GTM_DTM_Disable,
    .periodSet       = R_GTM_DTM_PeriodSet,
    .dutyCycleSet    = R_GTM_DTM_DutyCycleSet,
    .compareMatchSet = R_GTM_DTM_CompareMatchSet,
    .infoGet         = R_GTM_DTM_InfoGet,
    .statusGet       = R_GTM_DTM_StatusGet,
    .callbackSet     = R_GTM_DTM_CallbackSet,
    .close           = R_GTM_DTM_Close /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_DTM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the DTM instance according to the configuration.
 *
 * @note When synchronous update mode is selected,
 *       call R_GTM_DTM_SynchronousUpdate() after this API to set the initial output settings.
 *       The settings take effect when the selected input edge occurs.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialize the DTM instance successfully.
 * @retval FSP_ERR_ASSERTION           Required pointer was NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_DTM_Open has already been called for this p_ctrl.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_dtm_instance_ctrl_t * p_instance_ctrl = (gtm_dtm_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_DTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DTM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initialize the control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* DTM phase shift extension configuration. */
    gtm_dtm_phase_shift_extended_cfg_t const * p_phase_shift_extend = p_extend->p_phase_shift_extended_cfg;

    /* DTM shut-off individual extension configuration. */
    gtm_dtm_shutoff_extended_cfg_t const * p_shutoff_extend = p_extend->p_shutoff_extended_cfg;

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_cfg->channel;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit]; /* PRQA S 0306 # Advisory R-11.4 */

    /* Pointer points to dead time reload register of the specified DTM channel. */
    volatile R_GTM0_CDTM_CLS_DTM_CH_DTV_Type * p_dtv_reg = &p_cluster_index->CH_DTV[gtm_dtm_channel];

    /* ========== 1. Configure the clock source. ========== */

    /* Select the clock resolution for DTM. */
    p_cluster_index->CDTM_DTM_CTRL_b.CLK_SEL = (uint32_t) p_extend->gtm_dtm_clock_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ========== End of configure the clock source. ========== */

    /* ========== 2. Configure the dead time output path, output function, polarity,.. and dead time reload values. ========== */

    /* Configure the DTM update mode: Asynchronous Update / Synchronous Update / Shut-off Release.*/
    p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE = (uint32_t) p_extend->gtm_dtm_update_mode;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * - If UPD_MODE = 1xx (4, 5, 6, 7): Synchronous Update mode.
     *   The CH_CTRL2_SR register is used as the shadow register for CH_CTRL2.
     *   The shadow register value is loaded to CH_CTRL2 when triggered by an input edge on IN_EDGE[3:0].
     *
     * - If UPD_MODE = 000 (0): Asynchronous Update mode.
     *   The CH_CTRL2 register is updated directly and the change takes effect immediately.
     *
     * - If UPD_MODE = 001, 010, 011 (1, 2, 3): Shut-off mode (AN026).
     *   CH_CTRL2 is typically used for the active operation state, while CH_CTRL2_SR is used for safe state handling.
     */
    if (p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE <= (uint32_t) GTM_DTM_UPDATE_MODE_PSU_SHUT_OFF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Asynchronous Update or Shut-off Release mode:
         *    Update CH_CTRL2 directly to configure the dead time output path, output function, polarity
         *      and constant output level immediately. */
        r_gtm_dtm_asynchronous_update(p_instance_ctrl);
    }
    else
    {
        /* Synchronous Update mode:
         *    Update CH_CTRL2_SR as the shadow register.
         *    The new settings are applied to all four channels in parallel when triggered by
         *      one of the input edges on IN_EDGE[3:0].
         *
         *    Must call the R_GTM_DTM_SynchronousUpdate API after the DTM instance is opened successfully. */
    }

    /* Set the Output 1 function of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_O1F_OFFSET,
                                GTM_DTM_BIT_RANGE_2,
                                (uint32_t) p_extend->gtm_dtm_output_1_function);

    /* Select the Input 1 signal of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_I1SEL_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_input_1_signal_select);

    /* Select the Output 1 signal of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_O1SEL_OFFSET,
                                GTM_DTM_BIT_RANGE_2,
                                (uint32_t) p_extend->gtm_dtm_output_1_signal_select);

    /* Swap the output between DTM_OUT0[0] and DTM_OUT1[0] or not. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_SWAP_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_swap_output);

    /* Enable/Disable of the cross dead time for channels 0 and 1. */
    if (GTM_DTM_CHANNEL_1 == gtm_dtm_channel)
    {
        p_cluster_index->CDTM_DTM_CH_CTRL1_b.XDT_EN_0_1 = (uint32_t) p_extend->gtm_dtm_cross_dead_time_channels; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Enable/Disable of the cross dead time for channels 2 and 3. */
    if (GTM_DTM_CHANNEL_3 == gtm_dtm_channel)
    {
        p_cluster_index->CDTM_DTM_CH_CTRL1_b.XDT_EN_2_3 = (uint32_t) p_extend->gtm_dtm_cross_dead_time_channels; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Select the input signal for combinational logic path. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3,                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_TSEL1_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_input_combinational);

    /* Select the input signal for dead time / edge trigger generation. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_TSEL0_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_input_dead_time);

    /* Configure the combinational input select of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_CIS_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_combinational_input_select);

    /* Configure the combinational input invert of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_CII_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_combinational_input_invert);

    /* Enable/Disable of shadow register update, which is applied to the shut-off feature. */
    p_cluster_index->CDTM_DTM_CTRL_b.SR_UPD_EN = (uint32_t) p_extend->gtm_dtm_update_shadow_register; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_DTM_HRES_MODE_SUPPORT)

    /* Enable/Disable the high-resolution PWM (HRES mode). */
    p_dtv_reg->CDTM_DTM_CH_DTV_b.HRES = (uint32_t) p_extend->gtm_dtm_hres_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    if (GTM_DTM_HRES_MODE_ENABLE == p_extend->gtm_dtm_hres_mode)
    {
        /* HRES path. */
        r_gtm_dtm_update_micro_steps(p_instance_ctrl);
    }
    else
    {
        /* Non-HRES path (raw register values). */
        /* Configure rising edge dead time of the specified DTM channel (in DTM clock ticks). */
        p_dtv_reg->CDTM_DTM_CH_DTV_b.RELRISE = p_extend->gtm_dtm_dead_time_relrise_ticks; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure falling edge dead time of the specified DTM channel (in DTM clock ticks). */
        p_dtv_reg->CDTM_DTM_CH_DTV_b.RELFALL = p_extend->gtm_dtm_dead_time_relfall_ticks; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* ========== End of configure the dead time output path, function, polarity,.. and dead time reload values. ========== */

    /* ========== 3. Configure phase shift function. ========== */

    /* Enable/Disable the shift function of the specified DTM channel. */
    if (GTM_DTM_CHANNEL_0 != gtm_dtm_channel)
    {
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL1_SH_EN_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_phase_shift_extend->gtm_dtm_shift_channel);
    }

    /* Select the shift signal. */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.SHIFT_SEL = (uint32_t) p_phase_shift_extend->gtm_dtm_psu_shift_sel;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the input polarity for the Phase Shift Unit (PSU). */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.IN_POL = (uint32_t) p_phase_shift_extend->gtm_dtm_input_polarity;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure the input source for the Phase Shift Unit (PSU). */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.PSU_IN_SEL = (uint32_t) p_phase_shift_extend->gtm_dtm_psu_input_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_DTM_PSU_INPUT_SOURCE_TIM_CH_IN0_IN1 == p_phase_shift_extend->gtm_dtm_psu_input_source)
    {
        /* Select the TIM channel input (TIM_CH_IN0 or TIM_CH_IN1) as the Phase Shift Unit (PSU) shut-off source. */
        p_cluster_index->CDTM_DTM_PS_CTRL_b.TIM_SEL = (uint32_t) p_phase_shift_extend->gtm_dtm_psu_tim_input_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set the reload value for blanking window. */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.RELBLK = p_phase_shift_extend->gtm_dtm_reload_value;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ========== End of configure phase shift function. ========== */

    /* ========== 4. Configure shut-off function for all channels and individual channel. ========== */

    /* Select the DTM update and PSU shut-off trigger edge. */
    p_cluster_index->CDTM_DTM_CTRL_b.DTM_SEL = (uint32_t) p_shutoff_extend->gtm_dtm_shutoff_trigger_edge; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* Enable/Disable the individual shut-off feature. */
    p_cluster_index->CDTM_DTM_CTRL_b.CH_SHUTOFF_EN = (uint32_t) p_shutoff_extend->gtm_dtm_shutoff_individual; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_DTM_SHUTOFF_INDIVIDUAL_ENABLE == p_shutoff_extend->gtm_dtm_shutoff_individual)
    {
        r_gtm_dtm_ctrl2_write_channel(&p_cluster_index->CDTM_DTM_CTRL2,                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                      gtm_dtm_channel,
                                                                                                              /* Select the shut-off trigger source for an individual channel. */
                                      (uint32_t) p_shutoff_extend->gtm_dtm_shutoff_trigger_source,
                                                                                                              /* Configure the shut-off polarity for an individual channel. */
                                      (uint32_t) p_shutoff_extend->gtm_dtm_shutoff_polarity,
                                                                                                              /* Configure the update mode of the internal SHUTOFF_SYNC_[x] signal. */
                                      (uint32_t) p_shutoff_extend->gtm_dtm_shutoff_update_mode);
    }
#endif

    /* ========== End of configure shut-off function for all channels and individual channel. ========== */

    /* DTM opened successfully. */
    p_instance_ctrl->open = GTM_DTM_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_Start is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Start (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_Stop is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Stop (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Resets the shut-off signal.
 * Only applied for shut-off reset by SHUT_OFF_RST / SHUT_OFF_RST_[x].
 *
 * @note U2Ax devices do not support the DTM individual channel shut-off.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 The shut-off signal is reset successfully.
 * @retval FSP_ERR_ASSERTION           Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Reset (timer_ctrl_t * const p_ctrl)                                         /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_dtm_instance_ctrl_t const * p_instance_ctrl = (gtm_dtm_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_DTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_instance_ctrl->p_cfg->channel;
#endif

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit];                  /* PRQA S 0306 # Advisory R-11.4 */

    /* DTM Shut Off.
     * If the shut-off release condition depends on bit SHUT_OFF_RST. */
    if ((uint32_t) GTM_DTM_UPDATE_MODE_SHUT_OFF_RST == p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Shut-off reset by writing 1 to bit SHUT_OFF_RST (Resets signal SHUTOFF_SYNC_0). */
        p_cluster_index->CDTM_DTM_CTRL_b.SHUT_OFF_RST = GTM_DTM_SHUT_OFF_RESET;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* Get the update mode of the internal SHUTOFF_SYNC_[x] signal. */
    uint32_t current_shutoff_update_mode = r_gtm_dtm_get_channel_bit(&p_cluster_index->CDTM_DTM_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                     DTM_CTRL2_BITS_PER_CHANNEL,
                                                                     gtm_dtm_channel,
                                                                     DTM_CTRL2_UPD_MODE_OFFSET,
                                                                     GTM_DTM_BIT_RANGE_2);

    /* DTM Individual Channel Shut Off.
     * If the update mode of the internal SHUTOFF_SYNC_[x] signal depends on bit field SHUT_OFF_RST_[x]. */
    if ((uint32_t) GTM_DTM_SHUTOFF_UPDATE_MODE_SHUT_OFF_RST == current_shutoff_update_mode)
    {
        /* The internal SHUTOFF_SYNC_[x] signal is cleared depending on bit field SHUT_OFF_RST_[x]. */
        r_gtm_dtm_ctrl2_reset_channel(&p_cluster_index->CDTM_DTM_CTRL2, gtm_dtm_channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_PeriodSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_CompareMatchSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_CompareMatchSet (timer_ctrl_t * const        p_ctrl,        /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                     uint32_t const              compare_match_value,
                                     timer_compare_match_t const match_channel) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(compare_match_value);
    FSP_PARAMETER_NOT_USED(match_channel);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_InfoGet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_StatusGet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DTM_CallbackSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_CallbackSet (timer_ctrl_t * const          p_api_ctrl,        /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 void (                      * p_callback)(timer_callback_args_t * p_args),
                                 void * const                  p_context,         /* PRQA S 3673 # Advisory R-8.13 */
                                 timer_callback_args_t * const p_callback_memory) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_callback);
    FSP_PARAMETER_NOT_USED(p_context);
    FSP_PARAMETER_NOT_USED(p_callback_memory);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Closes the current DTM channel instance and clears its internal driver data.
 *
 * This API also resets the common settings of the associated DTM unit,
 * including the clock resolution, Phase Shift, and Shut Off settings.
 *
 * @note If multiple DTM channel instances use the same Cluster index and DTM unit,
 *       calling this API resets the common settings shared by all channels in that DTM unit.
 *       Call this API only when the channels in the same DTM unit are no longer in use.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Closed the DTM instance successfully.
 * @retval FSP_ERR_ASSERTION           Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_Close (timer_ctrl_t * const p_ctrl)                             /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_dtm_instance_ctrl_t * p_instance_ctrl = (gtm_dtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_DTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* Reset settings of dead time shadow registers. */
    r_gtm_dtm_reset_dead_time_shadow_register(p_instance_ctrl);
#endif

    /* Reset settings of shadow registers which used in synchronous update. */
    r_gtm_dtm_reset_synchronous_shadow_register(p_instance_ctrl);

    /* Common reset. */
    r_gtm_dtm_reset_common(p_instance_ctrl);

    /* DTM closed successfully. */
    p_instance_ctrl->open = GTM_DTM_CLEAR;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Update the dead time values via the mechanism of dead time shadow register.
 * Using the configuration provided by the pointer p_dead_time_update.
 *
 * @note This API is not applied for U2Ax devices.
 *
 * @retval FSP_SUCCESS                 The dead time values are updated successfully.
 * @retval FSP_ERR_ASSERTION           Required pointer was NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT    The dead time values are out of range
 *                                     (Must be in range 0..255 when HRES mode is enabled, or 0..8191 otherwise).
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED         The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_DeadTimeSet (timer_ctrl_t * const                     p_ctrl,               /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
                                 gtm_dtm_dead_time_shadow_t const * const p_dead_time_update)   /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
#if (1U == BSP_FEATURE_GTM_IP_GEN_4)
    gtm_dtm_instance_ctrl_t const * p_instance_ctrl = (gtm_dtm_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

 #if GTM_DTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_dead_time_update);
    FSP_ASSERT(NULL != p_instance_ctrl);
 #endif

    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

 #if GTM_DTM_CFG_PARAM_CHECKING_ENABLE

    /* In HRES mode, only the 8-bit sys_steps field is kept, so the dead time value must fit in 0..0xFF. */
    if (GTM_DTM_HRES_MODE_ENABLE == p_extend->gtm_dtm_hres_mode)
    {
        FSP_ERROR_RETURN((p_dead_time_update->dead_time_relrise_ticks <= (uint32_t) GTM_DTM_HRES_MAXIMUM_DEAD_TIME_VALUE) &&
                         (p_dead_time_update->dead_time_relfall_ticks <= (uint32_t) GTM_DTM_HRES_MAXIMUM_DEAD_TIME_VALUE),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    else
    {
        FSP_ERROR_RETURN((p_dead_time_update->dead_time_relrise_ticks <= (uint32_t) GTM_DTM_MAXIMUM_DEAD_TIME_VALUE) &&
                         (p_dead_time_update->dead_time_relfall_ticks <= (uint32_t) GTM_DTM_MAXIMUM_DEAD_TIME_VALUE),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    FSP_ERROR_RETURN((GTM_DTM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    uint32_t period_counts_hres_steps_fall = 0U;
    uint32_t period_counts_hres_steps_rise = 0U;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit]; /* PRQA S 0306 # Advisory R-11.4 */

    /* Pointer points to dead time shadow register of the specified DTM channel. */
    volatile R_GTM0_CDTM_CLS_DTM_CH_DTV_SR_Type * p_dtv_sr_reg =
        &p_cluster_index->CH_DTV_SR[p_instance_ctrl->p_cfg->channel];

    /* Enable update mechanism of RELRISE. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_UPD_EN = DTM_CH_DTV_SR_RELRISE_UPD_EN_ENABLE;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable update mechanism of RELFALL. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_UPD_EN = DTM_CH_DTV_SR_RELFALL_UPD_EN_ENABLE;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select the trigger edge that used to update the RELRISE. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_UPD_FE0RE1 = (uint32_t) p_dead_time_update->rising_trigger_edge;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select the trigger edge that used to update the RELFALL. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_UPD_FE0RE1 = (uint32_t) p_dead_time_update->falling_trigger_edge; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_DTM_HRES_MODE_ENABLE == p_extend->gtm_dtm_hres_mode)
    {
        period_counts_hres_steps_rise =
            r_gtm_dtm_hres_set((uint32_t) p_dead_time_update->dead_time_relrise_ticks,
                               (uint32_t) p_extend->gtm_dtm_hres_rise_sr_microstep);

        period_counts_hres_steps_fall =
            r_gtm_dtm_hres_set((uint32_t) p_dead_time_update->dead_time_relfall_ticks,
                               (uint32_t) p_extend->gtm_dtm_hres_fall_sr_microstep);

        p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_SR = period_counts_hres_steps_rise; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_SR = period_counts_hres_steps_fall; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Shadow value for rising edge dead time.
         * (The values of RELRISE are being updated and synchronized to a generated waveform) */
        p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_SR = p_dead_time_update->dead_time_relrise_ticks; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Shadow value for falling edge dead time.
         * (The values of RELFALL are being updated and synchronized to a generated waveform) */
        p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_SR = p_dead_time_update->dead_time_relfall_ticks; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
#elif BSP_FEATURE_GTM_IP_GEN_3
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_dead_time_update);

    /* This API is not applied for U2Ax devices. */
    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Synchronous update mechanism of Channel Control Register 2.
 * Using the configuration provided by the pointer p_synchronous_update.
 *
 * @note This API only takes effect when the DTM update mode is configured for synchronous update
 *       triggered by one of the signals IN_EDGE[3:0] (Bit field UPD_MODE = 1xx,
 *       i.e. GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_0 .. GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_3).
 *       In that case, CH_CTRL2_SR acts as the shadow register of CH_CTRL2 and
 *       CH_CTRL2 is updated from CH_CTRL2_SR on the next edge of the selected IN_EDGE[3:0] signal.
 *       Otherwise, this API has no effect on the hardware and returns FSP_ERR_UNSUPPORTED.
 *
 *       When the output mode control is set to constant output (Bit field OC0_[x]_SR / OC1_[x]_SR),
 *       the requested signal level is written to
 *       the shadow bit SL0_[x]_SR / SL1_[x]_SR (dead_time_path_output_x_signal_level_1st).
 *       If the shadow register update is also enabled (Bit field SR_UPD_EN),
 *       a second signal level (output_x_signal_level_2nd) is written to the CH_SR shadow register,
 *       so the constant output level can change again on the next IN_EDGE[3:0] trigger
 *       without calling this API a second time.
 *
 *       Any setting not routed through CH_CTRL2_SR (e.g. the HRES output bits) takes effect
 *       immediately, without waiting for an IN_EDGE[3:0] trigger.
 *
 * @retval FSP_SUCCESS                 Synchronous updated successfully.
 * @retval FSP_ERR_ASSERTION           Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED         The setting is not supported.
 *                                     Please re-check the setting of bit field SR_UPD_EN and UPD_MODE.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_SynchronousUpdate (timer_ctrl_t * const                    p_ctrl,               /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
                                       gtm_dtm_shadow_register_t const * const p_synchronous_update) /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_dtm_instance_ctrl_t const * p_instance_ctrl = (gtm_dtm_instance_ctrl_t const *) p_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_DTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_synchronous_update);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_instance_ctrl->p_cfg->channel;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit];                            /* PRQA S 0306 # Advisory R-11.4 */

    /* If the synchronous update triggered by one of the IN_EDGE signals. */
    if ((((uint32_t) GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_0 <= p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
         ((uint32_t) GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_3 >= p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE)))  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Enable/Disable the dead time path for Output 0 shadow. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR,                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_DT0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_synchronous_update->dead_time_path_output_0);

        /* Enable/Disable the dead time path for Output 1 shadow. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_DT1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_synchronous_update->dead_time_path_output_1);

        /* Configure polarity for Output 0 shadow. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_POL0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_synchronous_update->polarity_output_0);

        /* Configure polarity for Output 1 shadow. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_POL1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_synchronous_update->polarity_output_1);

        /* Configure the mode control of Output 0 shadow. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_OC0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_synchronous_update->output_0_mode_control);

        /* If the Output 0 shadow is a constant output defined by SL0_[x]_SR. */
        if (GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == p_synchronous_update->output_0_mode_control)
        {
            /* Configure the (Constant) signal level on Output 0 shadow. */
            r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                        gtm_dtm_channel,
                                        DTM_CH_CTRL2_SR_SL0_OFFSET,
                                        GTM_DTM_BIT_RANGE_1,
                                        (uint32_t) p_synchronous_update->output_0_signal_level_1st);

            /* If the shadow register update is enabled (Bit field SR_UPD_EN). */
            if ((uint32_t) GTM_DTM_SHADOW_REGISTER_UPDATE_ENABLE == p_cluster_index->CDTM_DTM_CTRL_b.SR_UPD_EN) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                /* Configure the shadow register for bit CH_CTRL2_SR.SL0_[x]_SR. */
                r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_SR,                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                            DTM_CH_SR_BITS_PER_CHANNEL,
                                            gtm_dtm_channel,
                                            DTM_CH_SR_SL0_OFFSET,
                                            GTM_DTM_BIT_RANGE_1,
                                            (uint32_t) p_synchronous_update->output_0_signal_level_2nd);
            }
        }

        /* Configure the mode control of Output 1 shadow. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_OC1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_synchronous_update->output_1_mode_control);

        /* If the Output 1 shadow is a constant output defined by SL1_[x]_SR. */
        if (GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == p_synchronous_update->output_1_mode_control)
        {
            /* Configure the (Constant) signal level on Output 1 shadow. */
            r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                        gtm_dtm_channel,
                                        DTM_CH_CTRL2_SR_SL1_OFFSET,
                                        GTM_DTM_BIT_RANGE_1,
                                        (uint32_t) p_synchronous_update->output_1_signal_level_1st);

            /* If the shadow register update is enabled (Bit field SR_UPD_EN). */
            if ((uint32_t) GTM_DTM_SHADOW_REGISTER_UPDATE_ENABLE == p_cluster_index->CDTM_DTM_CTRL_b.SR_UPD_EN) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                /* Configure the shadow register for bit CH_CTRL2_SR.SL1_[x]_SR. */
                r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_SR,                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                            DTM_CH_SR_BITS_PER_CHANNEL,
                                            gtm_dtm_channel,
                                            DTM_CH_SR_SL1_OFFSET,
                                            GTM_DTM_BIT_RANGE_1,
                                            (uint32_t) p_synchronous_update->output_1_signal_level_2nd);
            }
        }
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Update the DTM Phase Shift control settings at runtime.
 *
 * @retval FSP_SUCCESS                 Phase Shift settings updated successfully.
 * @retval FSP_ERR_ASSERTION           Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED         The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DTM_PhaseShiftSet (timer_ctrl_t * const p_ctrl, gtm_dtm_dead_psu_t const * const p_dead_time_psu_update) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_dtm_instance_ctrl_t const * p_instance_ctrl = (gtm_dtm_instance_ctrl_t const *) p_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_DTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_dead_time_psu_update);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;  /* PRQA S 0316 # Advisory R-11.5 */

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit];                                  /* PRQA S 0306 # Advisory R-11.4 */

    /* Select the shift signal. */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.SHIFT_SEL = (uint32_t) p_dead_time_psu_update->gtm_dtm_psu_shift_sel;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the input polarity for the Phase Shift Unit (PSU). */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.IN_POL = (uint32_t) p_dead_time_psu_update->gtm_dtm_input_polarity;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure the input source for the Phase Shift Unit (PSU). */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.PSU_IN_SEL = (uint32_t) p_dead_time_psu_update->gtm_dtm_psu_input_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_DTM_PSU_INPUT_SOURCE_TIM_CH_IN0_IN1 == p_dead_time_psu_update->gtm_dtm_psu_input_source)
    {
        /* Select the TIM channel input (TIM_CH_IN0 or TIM_CH_IN1) as the Phase Shift Unit (PSU) shut-off source. */
        p_cluster_index->CDTM_DTM_PS_CTRL_b.TIM_SEL = (uint32_t) p_dead_time_psu_update->gtm_dtm_psu_tim_input_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set the reload value for blanking window. */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.RELBLK = p_dead_time_psu_update->gtm_dtm_reload_value;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_DTM)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_bitmask
 *
 * Description   : Creates a mask with the lowest 'range' bits set to 1.
 *                 Equivalent to: (1 << range) - 1
 *                 Example: range = 3 -> 0b0111 (0x07)
 *
 * @param[in]  range  Number of lowest bits to set to 1.
 *
 * @return     The computed bit mask.
 **********************************************************************************************************************/
static uint32_t r_gtm_dtm_bitmask (uint32_t const range)
{
    uint32_t const shifted_value = (GTM_DTM_ONE << range) - GTM_DTM_ONE;

    return shifted_value;
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_write_channel_bit
 *
 * Description   : Write bits corresponding to a specific channel into a 32-bit register.
 *                 This function computes the absolute bit position from (bits_per_channel, channel, offset);
 *                 clears that bit range, then writes the provided value masked by bit_range.
 *
 * @param[in]  p_reg             The pointer to the target register (volatile).
 * @param[in]  bits_per_channel  Number of bits allocated per channel in the register.
 * @param[in]  channel           Channel index.
 * @param[in]  offset            Bit offset within the channel's bit slice.
 * @param[in]  bit_range         Number of bits to write (e.g., 1, 2, 3).
 * @param[in]  value             Bit values to write (masked by bit_range).
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_write_channel_bit (volatile uint32_t * const p_reg,
                                         uint32_t const            bits_per_channel,
                                         uint32_t const            channel,
                                         uint32_t const            offset,
                                         uint32_t const            bit_range,
                                         uint32_t const            value)
{
    uint32_t const bit_position = offset + (bits_per_channel * channel);
    uint32_t const mask         = r_gtm_dtm_bitmask(bit_range) << bit_position;
    uint32_t       reg_value    = *p_reg;

    /* Clear the bit range and set the masked value. */
    reg_value = (reg_value & ~mask) | ((value << bit_position) & mask);

    *p_reg = reg_value;
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_clear_channel_bit
 *
 * Description   : Clear bits corresponding to a specific channel into a 32-bit register.
 *                 This function computes the absolute bit position from (bits_per_channel, channel, offset);
 *                 and clears that bit range.
 *
 * @param[in]  p_reg             The pointer to the target register (volatile).
 * @param[in]  bits_per_channel  Number of bits allocated per channel in the register.
 * @param[in]  channel           Channel index.
 * @param[in]  offset            Bit offset within the channel's bit slice.
 * @param[in]  bit_range         Number of bits to write (e.g., 1, 2, 3).
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_clear_channel_bit (volatile uint32_t * const p_reg,
                                         uint32_t const            bits_per_channel,
                                         uint32_t const            channel,
                                         uint32_t const            offset,
                                         uint32_t const            bit_range)
{
    uint32_t const bit_position = offset + (bits_per_channel * channel);
    uint32_t const mask         = r_gtm_dtm_bitmask(bit_range) << bit_position;

    *p_reg &= ~mask;                   /* Clear the bit range. */
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_get_channel_bit
 *
 * Description   : Read bits corresponding to a specific channel from a 32-bit register.
 *                 This function computes the absolute bit position from (bits_per_channel, channel, offset);
 *                 and extracts that bit range and returns the value.
 *
 * @param[in]  p_reg             The pointer to the target register (volatile).
 * @param[in]  bits_per_channel  Number of bits allocated per channel in the register.
 * @param[in]  channel           Channel index.
 * @param[in]  offset            Bit offset within the channel's bit slice.
 * @param[in]  bit_range         Number of bits to read (e.g., 1, 2, 3).
 *
 * @return     Extracted value from the specified bit range.
 **********************************************************************************************************************/
static uint32_t r_gtm_dtm_get_channel_bit (volatile uint32_t const * const p_reg,
                                           uint32_t const                  bits_per_channel,
                                           uint32_t const                  channel,
                                           uint32_t const                  offset,
                                           uint32_t const                  bit_range)
{
    uint32_t const bit_position = offset + (bits_per_channel * channel);
    uint32_t const mask         = r_gtm_dtm_bitmask(bit_range);

    return (*p_reg >> bit_position) & mask;
}

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_ctrl2_write_channel
 *
 * Description   : Writes all configuration fields of a specific DTM channel
 *                 into the CDTM_DTM_CTRL2 register in a single read-modify-write operation.
 *
 *                 Unlike r_gtm_dtm_write_channel_bit(), which updates only one field at a time,
 *                 this function constructs a combined bit-mask covering the channel-specific fields:
 *                     - SHUTOFF_SEL_[x]   (3-bit)
 *                     - SHUTOFF_POL_[x]   (1-bit)
 *                     - UPD_MODE_[x]      (2-bit)
 *                     - WR_EN_[x]         (1-bit, write-enable latch on bus only)
 *
 *                 All targeted fields are written simultaneously to ensure consistent configuration and
 *                 to avoid intermediate partial updates across multiple cycles.
 *
 *                 The function calculates the absolute bit position for each field using:
 *                     base = bits_per_channel * channel
 *                 and shifts each field into the proper channel slice within the 32-bit register.
 *
 *                 WR_EN_[x] is automatically written as '1' in the same transaction to enable updates for
 *                 the protected fields (SHUTOFF_SEL_[x], SHUTOFF_POL_[x], UPD_MODE_[x]).
 *                 Note: WR_EN_[x] always reads back as zero because no storage element exists for this bit.
 *
 * @param[in]  p_reg        Pointer to the target 32-bit register (volatile), i.e., CDTM_DTM_CTRL2.
 * @param[in]  channel      Channel index inside the CDTM_DTM_CTRL2 register (0...3).
 * @param[in]  shutoff_sel  3-bit value written to SHUTOFF_SEL_[x].
 * @param[in]  shutoff_pol  1-bit value written to SHUTOFF_POL_[x].
 * @param[in]  upd_mode     2-bit value written to UPD_MODE_[x].
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_ctrl2_write_channel (volatile uint32_t * const p_reg,
                                           uint32_t const            channel,
                                           uint32_t const            shutoff_sel, /* 3-bit */
                                           uint32_t const            shutoff_pol, /* 1-bit */
                                           uint32_t const            upd_mode)    /* 1-bit */
{
    uint32_t const base = DTM_CTRL2_BITS_PER_CHANNEL * channel;

    /* Create masks for all fields including WR_EN_[x]. */
    uint32_t const mask_sel = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_3) << (base + DTM_CTRL2_SHUTOFF_SEL_OFFSET);
    uint32_t const mask_pol = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1) << (base + DTM_CTRL2_SHUTOFF_POL_OFFSET);
    uint32_t const mask_upd = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_2) << (base + DTM_CTRL2_UPD_MODE_OFFSET);

    uint32_t const mask_all = mask_sel | mask_pol | mask_upd;

    /* Construct the combined write value for all fields. */
    uint32_t const val_sel = (shutoff_sel & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_3)) <<
                             (base + DTM_CTRL2_SHUTOFF_SEL_OFFSET);
    uint32_t const val_pol = (shutoff_pol & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1)) <<
                             (base + DTM_CTRL2_SHUTOFF_POL_OFFSET);
    uint32_t const val_upd = (upd_mode & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_2)) <<
                             (base + DTM_CTRL2_UPD_MODE_OFFSET);

    /* Force write-enable in the same transaction. */
    uint32_t const val_wren = (uint32_t) (DTM_CTRL2_WR_EN_ENABLE & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1)) <<
                              (base + DTM_CTRL2_WR_EN_OFFSET);

    uint32_t const value_all = val_sel | val_pol | val_upd | val_wren;

    /* A single operation: Clear all affected bits and write new values for a specific DTM channel. */
    *p_reg = (*p_reg & ~mask_all) | value_all;
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_ctrl2_clear_channel
 *
 * Description   : Clears (sets to zero) all configuration fields of a specific DTM channel
 *                 in the CDTM_DTM_CTRL2 register in a single read-modify-write operation.
 *
 *                 This function constructs a combined bit-mask covering the channel-specific fields to be cleared:
 *                     - SHUTOFF_SEL_[x]   (3-bit) -> Cleared to '0'
 *                     - SHUTOFF_POL_[x]   (1-bit) -> Cleared to '0'
 *                     - UPD_MODE_[x]      (2-bit) -> Cleared to '0'
 *                     - WR_EN_[x]         (1-bit, write-enable latch on bus only)
 *
 *                 All targeted fields are cleared simultaneously to avoid intermediate partial updates
 *                 across multiple cycles.
 *
 *                 The function calculates the absolute bit position for each field using:
 *                     base = bits_per_channel * channel
 *                 and applies the combined clear mask to the 32-bit register.
 *
 *                 Note: WR_EN_[x] always reads back as zero because no storage element exists for this bit.
 *                       It is driven on the bus in the same write to permit clearing the protected fields.
 *
 * @param[in]  p_reg            Pointer to the target 32-bit register (volatile), i.e., CDTM_DTM_CTRL2.
 * @param[in]  bits_per_channel Number of bits allocated per channel slice (e.g., 8).
 * @param[in]  channel          Channel index inside the CDTM_DTM_CTRL2 register (0...3).
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_ctrl2_clear_channel (volatile uint32_t * const p_reg, uint32_t const channel)
{
    uint32_t const base = DTM_CTRL2_BITS_PER_CHANNEL * channel;

    /* Create masks for fields to clear and for WR_EN_[x]. */
    uint32_t const mask_sel = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_3) << (base + DTM_CTRL2_SHUTOFF_SEL_OFFSET);
    uint32_t const mask_pol = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1) << (base + DTM_CTRL2_SHUTOFF_POL_OFFSET);
    uint32_t const mask_upd = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_2) << (base + DTM_CTRL2_UPD_MODE_OFFSET);

    /* Combined clear mask for SHUTOFF_SEL_[x], SHUTOFF_POL_[x], UPD_MODE_[x]. */
    uint32_t const mask_clear = mask_sel | mask_pol | mask_upd;

    /* Force write-enable in the same transaction. */
    uint32_t const val_wren = (uint32_t) (DTM_CTRL2_WR_EN_ENABLE & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1)) <<
                              (base + DTM_CTRL2_WR_EN_OFFSET);

    /* Single operation:
     * - Clear selected fields to zero: (*p_reg & ~mask_clear).
     * - Assert WR_EN_[x] in the same transaction: OR with val_wren. */
    *p_reg = (*p_reg & ~mask_clear) | val_wren;
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_ctrl2_reset_channel
 *
 * Description   : Writes only the SHUT_OFF_RST_[x] field of a specific DTM channel in the CDTM_DTM_CTRL2 register,
 *                 asserting WR_EN_[x] in the same read-modify-write transaction to allow the protected write.
 *
 *                 Targeted fields:
 *                     - SHUT_OFF_RST_[x]  (1-bit) -> Written to '1'
 *                     - WR_EN_[x]         (1-bit, write-enable latch on bus only)
 *
 *                 No other channel fields (SHUTOFF_SEL_[x], SHUTOFF_POL_[x], UPD_MODE_[x])
 *                 are modified by this function.
 *
 *                 The function calculates the absolute bit position using:
 *                     base = bits_per_channel * channel
 *                 and writes only the intended bit slice of the 32-bit register.
 *
 *                 Note: WR_EN_[x] always reads back as zero because no storage element exists for this bit.
 *                       It must be asserted on the bus together with the SHUT_OFF_RST_[x] write.
 *
 * @param[in]  p_reg            Pointer to the target 32-bit register (volatile), i.e., CDTM_DTM_CTRL2.
 * @param[in]  channel          Channel index inside the CDTM_DTM_CTRL2 register (0...3).
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_ctrl2_reset_channel (volatile uint32_t * const p_reg, uint32_t const channel)
{
    uint32_t const base = DTM_CTRL2_BITS_PER_CHANNEL * channel;

    /* Create masks for SHUT_OFF_RST_[x] and WR_EN_[x]. */
    uint32_t const mask_rst = r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1) << (base + DTM_CTRL2_SHUT_OFF_RST_OFFSET);

    /* Construct values to write. */
    uint32_t const val_rst = (uint32_t) (GTM_DTM_SHUT_OFF_RESET & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1)) <<
                             (base + DTM_CTRL2_SHUT_OFF_RST_OFFSET);

    /* Force write-enable in the same transaction. */
    uint32_t const val_wren = (uint32_t) (DTM_CTRL2_WR_EN_ENABLE & r_gtm_dtm_bitmask(GTM_DTM_BIT_RANGE_1)) <<
                              (base + DTM_CTRL2_WR_EN_OFFSET);

    uint32_t const value_all = val_rst | val_wren;

    /* A single operation: Clear and write '1' for SHUT_OFF_RST_[x]. */
    *p_reg = (*p_reg & ~mask_rst) | value_all;
}

#endif

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_reset_common
 *
 * Description   : Reset all registers configured during DTM initialization back to their default values.
 *                 (Only reset the writable bits)
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_reset_common (gtm_dtm_instance_ctrl_t const * const p_instance_ctrl)
{
    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_instance_ctrl->p_cfg->channel;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit]; /* PRQA S 0306 # Advisory R-11.4 */

    /* Pointer points to dead time reload register of the specified DTM channel. */
    volatile R_GTM0_CDTM_CLS_DTM_CH_DTV_Type * p_dtv_reg = &p_cluster_index->CH_DTV[gtm_dtm_channel];

    /* ========== 1. Reset setting for the clock source. ========== */

    /* Reset the clock resolution for DTM. */
    p_cluster_index->CDTM_DTM_CTRL_b.CLK_SEL = (uint32_t) GTM_DTM_CLOCK_SOURCE_CLS_CLK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ========== End of reset setting for the clock source. ========== */

    /* ========== 2. Reset setting for the dead time output path, function, polarity,.. and dead time reload values. ========== */

    /* Reset the dead time path for Output 0 of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_DT0_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the dead time path for Output 1 of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_DT1_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the polarity for Output 0 of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_POL0_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the polarity for Output 1 of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_POL1_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Get the mode control of Output 0. */
    uint32_t current_output_0_mode_control = r_gtm_dtm_get_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                                                       gtm_dtm_channel,
                                                                       DTM_CH_CTRL2_OC0_OFFSET,
                                                                       GTM_DTM_BIT_RANGE_1);

    /* If the Output 0 is a constant output defined by SL0_[x]. */
    if ((uint32_t) GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == current_output_0_mode_control)
    {
        /* Reset the signal level on Output 0 of the specified DTM channel. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SL0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);
    }

    /* Reset the mode control of Output 0 for the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_OC0_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Get the mode control of Output 1. */
    uint32_t current_output_1_mode_control = r_gtm_dtm_get_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                                                       gtm_dtm_channel,
                                                                       DTM_CH_CTRL2_OC1_OFFSET,
                                                                       GTM_DTM_BIT_RANGE_1);

    /* If the Output 1 is a constant output defined by SL1_[x]. */
    if ((uint32_t) GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == current_output_1_mode_control)
    {
        /* Reset the signal level on Output 1 of the specified DTM channel. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SL1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);
    }

    /* Reset the mode control of Output 1 for the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_OC1_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the Output 1 function of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_O1F_OFFSET,
                                GTM_DTM_BIT_RANGE_2);

    /* Reset the Input 1 signal of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_I1SEL_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the Output 1 signal of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_O1SEL_OFFSET,
                                GTM_DTM_BIT_RANGE_2);

    /* Reset swapping the output between DTM_OUT0[0] and DTM_OUT1[0]. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL1_SWAP_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the cross dead time for channels 0 and 1. */
    if (GTM_DTM_CHANNEL_1 == gtm_dtm_channel)
    {
        p_cluster_index->CDTM_DTM_CH_CTRL1_b.XDT_EN_0_1 = (uint32_t) GTM_DTM_CROSS_DEAD_TIME_CHANNELS_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reset the cross dead time for channels 2 and 3. */
    if (GTM_DTM_CHANNEL_3 == gtm_dtm_channel)
    {
        p_cluster_index->CDTM_DTM_CH_CTRL1_b.XDT_EN_2_3 = (uint32_t) GTM_DTM_CROSS_DEAD_TIME_CHANNELS_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reset the input signal for combinational logic path. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3,                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_TSEL1_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the input signal for dead time / edge trigger generation. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_TSEL0_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the combinational input select of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_CIS_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the combinational input invert of the specified DTM channel. */
    r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL3, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL3_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL3_CII_OFFSET,
                                GTM_DTM_BIT_RANGE_1);

    /* Reset the shadow register update, which is applied to the shut-off feature. */
    p_cluster_index->CDTM_DTM_CTRL_b.SR_UPD_EN = (uint32_t) GTM_DTM_SHADOW_REGISTER_UPDATE_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_DTM_HRES_MODE_SUPPORT)

    /* Reset the high-resolution PWM (HRES mode). */
    p_dtv_reg->CDTM_DTM_CH_DTV_b.HRES = (uint32_t) GTM_DTM_HRES_MODE_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Reset the rising edge dead time of the specified DTM channel (in DTM clock ticks). */
    p_dtv_reg->CDTM_DTM_CH_DTV_b.RELRISE = (uint32_t) GTM_DTM_ZERO;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the falling edge dead time of the specified DTM channel (in DTM clock ticks). */
    p_dtv_reg->CDTM_DTM_CH_DTV_b.RELFALL = (uint32_t) GTM_DTM_ZERO;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ========== End of reset setting for the dead time output path, function, polarity,.. and dead time reload values. ========== */

    /* ========== 3. Reset setting for phase shift function. ========== */

    /* Reset the shift function of the specified DTM channel. */
    if (GTM_DTM_CHANNEL_0 != gtm_dtm_channel)
    {
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL1_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL1_SH_EN_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);
    }

    /* Reset the shift signal. */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.SHIFT_SEL = (uint32_t) GTM_DTM_PSU_SHIFT_SEL_IN_EDGE_0;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the input polarity for the Phase Shift Unit (PSU). */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.IN_POL = (uint32_t) GTM_DTM_INPUT_POLARITY_NOT_INVERTED;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if ((uint32_t) GTM_DTM_PSU_INPUT_SOURCE_TIM_CH_IN0_IN1 == p_cluster_index->CDTM_DTM_PS_CTRL_b.PSU_IN_SEL) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Reset the selection of TIM channel input (TIM_CH_IN0 or TIM_CH_IN1) as the Phase Shift Unit (PSU) shut-off source. */
        p_cluster_index->CDTM_DTM_PS_CTRL_b.TIM_SEL = (uint32_t) GTM_DTM_PSU_TIM_INPUT_SELECT_CH_IN0;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reset the input source for the Phase Shift Unit (PSU). */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.PSU_IN_SEL = (uint32_t) GTM_DTM_PSU_INPUT_SOURCE_TIM_CH_IN0_IN1;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the reload value for blanking window. */
    p_cluster_index->CDTM_DTM_PS_CTRL_b.RELBLK = (uint32_t) GTM_DTM_ZERO;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ========== End of reset setting for phase shift function. ========== */

    /* ========== 4. Reset setting for shut-off function for all channels and individual channel. ========== */

    /* DTM Shut Off.
     * If the shut-off release condition depends on bit SHUT_OFF_RST. */
    if ((uint32_t) GTM_DTM_UPDATE_MODE_SHUT_OFF_RST == p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE)         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Shut-off reset by writing 1 to bit SHUT_OFF_RST (Resets signal SHUTOFF_SYNC_0). */
        p_cluster_index->CDTM_DTM_CTRL_b.SHUT_OFF_RST = GTM_DTM_SHUT_OFF_RESET;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reset the shut-off release condition. */
    p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE = (uint32_t) GTM_DTM_UPDATE_MODE_ASYNC_UPDATE;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the selection of shut-off trigger edge. */
    p_cluster_index->CDTM_DTM_CTRL_b.DTM_SEL = (uint32_t) GTM_DTM_SHUTOFF_TRIGGER_EDGE_CURR_FALLING_EDGE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* Get the update mode of the internal SHUTOFF_SYNC_[x] signal. */
    uint32_t current_shutoff_update_mode = r_gtm_dtm_get_channel_bit(&p_cluster_index->CDTM_DTM_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                     DTM_CTRL2_BITS_PER_CHANNEL,
                                                                     gtm_dtm_channel,
                                                                     DTM_CTRL2_UPD_MODE_OFFSET,
                                                                     GTM_DTM_BIT_RANGE_2);

    /* DTM Individual Channel Shut Off.
     * If the update mode of the internal SHUTOFF_SYNC_[x] signal depends on bit field SHUT_OFF_RST_[x]. */
    if ((uint32_t) GTM_DTM_SHUTOFF_UPDATE_MODE_SHUT_OFF_RST == current_shutoff_update_mode)
    {
        /* The internal SHUTOFF_SYNC_[x] signal is cleared depending on bit field SHUT_OFF_RST_[x]. */
        r_gtm_dtm_ctrl2_reset_channel(&p_cluster_index->CDTM_DTM_CTRL2, gtm_dtm_channel);               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if ((uint32_t) GTM_DTM_SHUTOFF_INDIVIDUAL_ENABLE == p_cluster_index->CDTM_DTM_CTRL_b.CH_SHUTOFF_EN) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Reset the shut-off trigger source for an individual channel   - Bit field SHUTOFF_SEL_[x].
         * Reset the shut-off polarity for an individual channel         - Bit field SHUTOFF_POL_[x].
         * Reset the update mode of the internal SHUTOFF_SYNC_[x] signal - Bit field UPD_MODE_[x]. */
        r_gtm_dtm_ctrl2_clear_channel(&p_cluster_index->CDTM_DTM_CTRL2, gtm_dtm_channel);               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reset the individual shut-off feature. */
    p_cluster_index->CDTM_DTM_CTRL_b.CH_SHUTOFF_EN = (uint32_t) GTM_DTM_SHUTOFF_INDIVIDUAL_DISABLE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* ========== End of reset setting for shut-off function for all channels and individual channel. ========== */
}

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_reset_dead_time_shadow_register
 *
 * Description   : Reset all dead time shadow registers back to their default values.
 *                 (Only reset the writable bits)
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_reset_dead_time_shadow_register (gtm_dtm_instance_ctrl_t const * const p_instance_ctrl)
{
    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit];                                 /* PRQA S 0306 # Advisory R-11.4 */

    /* Pointer points to dead time shadow register of the specified DTM channel. */
    volatile R_GTM0_CDTM_CLS_DTM_CH_DTV_SR_Type * p_dtv_sr_reg =
        &p_cluster_index->CH_DTV_SR[p_instance_ctrl->p_cfg->channel];

    /* Reset the update mechanism of RELRISE. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_UPD_EN = DTM_CH_DTV_SR_RELRISE_UPD_EN_DISABLE;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the update mechanism of RELFALL. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_UPD_EN = DTM_CH_DTV_SR_RELFALL_UPD_EN_DISABLE;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the trigger edge that used to update the RELRISE. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_UPD_FE0RE1 = (uint32_t) GTM_DTM_DEAD_TIME_UPDATE_TRIGGER_EDGE_FALLING; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the trigger edge that used to update the RELFALL. */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_UPD_FE0RE1 = (uint32_t) GTM_DTM_DEAD_TIME_UPDATE_TRIGGER_EDGE_FALLING; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the shadow value for rising edge dead time.
     * (The values of RELRISE are being updated and synchronized to a generated waveform) */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELRISE_SR = (uint32_t) GTM_DTM_ZERO;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset the shadow value for falling edge dead time.
     * (The values of RELFALL are being updated and synchronized to a generated waveform) */
    p_dtv_sr_reg->CDTM_DTM_CH_DTV_SR_b.RELFALL_SR = (uint32_t) GTM_DTM_ZERO;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

#endif

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_reset_synchronous_shadow_register
 *
 * Description   : Reset all shadow registers which used in synchronous update back to their default values.
 *                 (Only reset the writable bits)
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_reset_synchronous_shadow_register (gtm_dtm_instance_ctrl_t const * const p_instance_ctrl)
{
    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_instance_ctrl->p_cfg->channel;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit];                           /* PRQA S 0306 # Advisory R-11.4 */

    if (((uint32_t) GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_0 <= p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        ((uint32_t) GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_3 >= p_cluster_index->CDTM_DTM_CTRL_b.UPD_MODE))   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Reset the dead time path for Output 0 shadow. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR,                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_DT0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);

        /* Reset the dead time path for Output 1 shadow. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_DT1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);

        /* Reset the polarity for Output 0 shadow. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_POL0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);

        /* Reset the polarity for Output 1 shadow. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_POL1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);

        /* Get the mode control of Output 0. */
        uint32_t current_output_0_mode_control = r_gtm_dtm_get_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                                                           gtm_dtm_channel,
                                                                           DTM_CH_CTRL2_SR_OC0_OFFSET,
                                                                           GTM_DTM_BIT_RANGE_1);

        /* If the Output 0 shadow is a constant output defined by SL0_[x]_SR. */
        if ((uint32_t) GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == current_output_0_mode_control)
        {
            /* Reset the signal level on Output 0 shadow. */
            r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                        gtm_dtm_channel,
                                        DTM_CH_CTRL2_SR_SL0_OFFSET,
                                        GTM_DTM_BIT_RANGE_1);

            /* Reset the shadow register for bit CH_CTRL2_SR.SL0_[x]_SR. */
            r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        DTM_CH_SR_BITS_PER_CHANNEL,
                                        gtm_dtm_channel,
                                        DTM_CH_SR_SL0_OFFSET,
                                        GTM_DTM_BIT_RANGE_1);
        }

        /* Reset the mode control of Output 0 shadow. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_OC0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);

        /* Get the mode control of Output 1. */
        uint32_t current_output_1_mode_control = r_gtm_dtm_get_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                                                           gtm_dtm_channel,
                                                                           DTM_CH_CTRL2_SR_OC1_OFFSET,
                                                                           GTM_DTM_BIT_RANGE_1);

        /* If the Output 1 shadow is a constant output defined by SL1_[x]_SR. */
        if ((uint32_t) GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == current_output_1_mode_control)
        {
            /* Reset the signal level on Output 1 shadow. */
            r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                        gtm_dtm_channel,
                                        DTM_CH_CTRL2_SR_SL1_OFFSET,
                                        GTM_DTM_BIT_RANGE_1);

            /* Reset the shadow register for bit CH_CTRL2_SR.SL1_[x]_SR. */
            r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        DTM_CH_SR_BITS_PER_CHANNEL,
                                        gtm_dtm_channel,
                                        DTM_CH_SR_SL1_OFFSET,
                                        GTM_DTM_BIT_RANGE_1);
        }

        /* Reset the mode control of Output 1 shadow. */
        r_gtm_dtm_clear_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2_SR, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_SR_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SR_OC1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1);
    }
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_hres_set
 *
 * Description   : Update the channel compare register for DTM channel.
 *
 * @param[in]  sys_steps         Number of sysclk steps.
 * @param[in]  microsteps        Number of micro-steps.
 *
 * @return     Combined HRES value containing the masked system steps and microsteps.
 **********************************************************************************************************************/
static uint32_t r_gtm_dtm_hres_set (uint32_t const sys_steps, uint32_t const microsteps)
{
    uint32_t const masked_sys_steps  = sys_steps & GTM_DTM_HRES_SYS_STEPS_MASK;
    uint32_t const masked_microsteps = microsteps & GTM_DTM_HRES_MICROSTEP_MASK;

    return (masked_sys_steps << 5U) | masked_microsteps;
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_update_micro_steps
 *
 * Description   : This function calculates and updates the dead-time reload values for
 *                 both rising (RELRISE) and falling (RELFALL) edges of a selected GTM DTM channel.
 *
 *                 The calculation combines the base dead-time tick values with
 *                 the configured high-resolution micro-step settings.
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_update_micro_steps (gtm_dtm_instance_ctrl_t const * const p_instance_ctrl)
{
    uint32_t period_counts_hres_steps_rise = 0U;
    uint32_t period_counts_hres_steps_fall = 0U;

    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_instance_ctrl->p_cfg->channel;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit]; /* PRQA S 0306 # Advisory R-11.4 */

    /* Pointer points to dead time reload register of the specified DTM channel. */
    volatile R_GTM0_CDTM_CLS_DTM_CH_DTV_Type * p_dtv_reg = &p_cluster_index->CH_DTV[gtm_dtm_channel];

    period_counts_hres_steps_rise = r_gtm_dtm_hres_set((uint32_t) p_extend->gtm_dtm_dead_time_relrise_ticks,
                                                       (uint32_t) p_extend->gtm_dtm_hres_rise_microstep);

    period_counts_hres_steps_fall = r_gtm_dtm_hres_set((uint32_t) p_extend->gtm_dtm_dead_time_relfall_ticks,
                                                       (uint32_t) p_extend->gtm_dtm_hres_fall_microstep);

    p_dtv_reg->CDTM_DTM_CH_DTV_b.RELRISE = period_counts_hres_steps_rise; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dtv_reg->CDTM_DTM_CH_DTV_b.RELFALL = period_counts_hres_steps_fall; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***********************************************************************************************************************
 * Function Name : r_gtm_dtm_asynchronous_update
 *
 * Description   : Updates the DTM Channel Control Register 2 for the selected DTM channel
 *                 in Asynchronous Update or Shut-off Release mode.
 *
 *                 This includes the dead time output path, output function, polarity,
 *                 and constant output level (if selected).
 *
 * @param[in]  p_instance_ctrl   Instance control block.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void r_gtm_dtm_asynchronous_update (gtm_dtm_instance_ctrl_t const * const p_instance_ctrl)
{
    /* DTM extension configuration. */
    gtm_dtm_extended_cfg_t const * p_extend = (gtm_dtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* DTM channel used. */
    uint8_t gtm_dtm_channel = p_instance_ctrl->p_cfg->channel;

    /* Pointer to the selected Dead Time Module (DTM) inside a specific Cluster Dead Time Module (CDTM). */
    volatile R_GTM0_CDTM_CLS_DTM_Type * p_cluster_index =
        &R_GTM0_CDTM->CLS[p_extend->gtm_cdtm_index].DTM[p_extend->gtm_dtm_unit]; /* PRQA S 0306 # Advisory R-11.4 */

    /* Enable/Disable the dead time path for Output 0 of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2,             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_DT0_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_dead_time_path_output_0);

    /* Enable/Disable the dead time path for Output 1 of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_DT1_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_dead_time_path_output_1);

    /* Configure polarity for Output 0 of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_POL0_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_polarity_output_0);

    /* Configure polarity for Output 1 of the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_POL1_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_polarity_output_1);

    /* Configure the mode control of Output 0 for the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_OC0_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_output_0_mode_control);

    /* If the Output 0 is a constant output defined by SL0_[x]. */
    if (GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == p_extend->gtm_dtm_output_0_mode_control)
    {
        /* Configure the (Constant) signal level on Output 0 of the specified DTM channel. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SL0_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_extend->gtm_dtm_output_0_signal_level);
    }

    /* Configure the mode control of Output 1 for the specified DTM channel. */
    r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                gtm_dtm_channel,
                                DTM_CH_CTRL2_OC1_OFFSET,
                                GTM_DTM_BIT_RANGE_1,
                                (uint32_t) p_extend->gtm_dtm_output_1_mode_control);

    /* If the Output 1 is a constant output defined by SL1_[x]. */
    if (GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT == p_extend->gtm_dtm_output_1_mode_control)
    {
        /* Configure the (Constant) signal level on Output 1 of the specified DTM channel. */
        r_gtm_dtm_write_channel_bit(&p_cluster_index->CDTM_DTM_CH_CTRL2, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    DTM_CH_CTRL2_BITS_PER_CHANNEL,
                                    gtm_dtm_channel,
                                    DTM_CH_CTRL2_SL1_OFFSET,
                                    GTM_DTM_BIT_RANGE_1,
                                    (uint32_t) p_extend->gtm_dtm_output_1_signal_level);
    }
}
