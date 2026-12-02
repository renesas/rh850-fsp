/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_tim.h"                 /* PRQA S 0380 # DP_MSR_D-1.1_C99 & DP_MSR_D-1.1_C11 */
#include "r_gtm.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_TIM_OPEN    (0x54494DU)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static inline volatile R_GTM0_TIM_CLS_CH_Type * r_gtm_tim_ch_ptr(volatile R_GTM0_TIM_CLS_Type * p_tim_unit_cls,
                                                                 uint32_t                       channel);

#if (BSP_FEATURE_GTM_MAP_NUMBER_INSTANCE > 0U)
static void gtm_tim_map_configure(volatile R_GTM0_MAP_Type * const p_map_reg, gtm_map_cfg_t const * const p_map_cfg);

static fsp_err_t gtm_tim_map_acquire(gtm_tim_instance_ctrl_t * const p_instance_ctrl,
                                     gtm_map_cfg_t const * const     p_requested_configuration);

static void gtm_tim_map_release(gtm_tim_instance_ctrl_t * const p_instance_ctrl);

#endif

static void r_gtm_tim_filter_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                       gtm_tim_filter_cfg_t const * const      p_filter_cfg);

static void r_gtm_tim_tdu_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                    gtm_tim_tdu_cfg_t const * const         p_tdu_cfg,
                                    gtm_tim_lut_mode_t                      lut_mode);

static void r_gtm_tim_aux_in_configure(R_GTM0_CCM_Type * const p_ccm,
                                       uint32_t                tim_unit,
                                       uint32_t                channel,
                                       gtm_tim_aux_in_source_t aux_in_source);

static void r_gtm_tim_gpr0_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                     gtm_tim_chx_cfg_t const * const         p_chx_cfg);

static void r_gtm_tim_gpr1_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                     gtm_tim_chx_cfg_t const * const         p_chx_cfg);

static void r_gtm_tim_advanced_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                         gtm_tim_extended_cfg_t const * const    p_tim_ext);

static void r_gtm_tim_clock_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                      gtm_tim_chx_cfg_t const * const         p_chx_cfg);

static void r_gtm_tim_extcap_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                       gtm_tim_extcap_cfg_t const * const      p_extcap_cfg);

static void r_gtm_tim_signal_level_configure(volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                             gtm_tim_chx_cfg_t const * const         p_chx_cfg);

static void r_gtm_tim_call_callback(gtm_tim_instance_ctrl_t * p_ctrl,
                                    timer_event_t             event,
                                    uint64_t                  capture);
static void     r_gtm_tim_counter_inc(volatile uint32_t * p_counter);
static uint64_t r_gtm_tim_sample_save(gtm_tim_instance_ctrl_t * p_ctrl, uint32_t active_irqs);
static void     r_gtm_tim_events_count(gtm_tim_instance_ctrl_t * p_ctrl, uint32_t active_irqs);
static void     r_gtm_tim_ecnt_check_init(gtm_tim_instance_ctrl_t      * p_ctrl,
                                          gtm_tim_extended_cfg_t const * p_tim_ext);
static void                    r_gtm_tim_lost_samples_calc(gtm_tim_instance_ctrl_t * p_ctrl, uint32_t gpr0);
static gtm_tim_gpr_data_type_t r_gtm_tim_gpr_data_type_get(uint32_t                egpr_sel,
                                                           uint32_t                gpr_sel,
                                                           gtm_tim_gpr_data_type_t sel3_type);

/* ISRs. */
void gtm_tim_int_isr(gtm_tim_instance_ctrl_t * p_instance_ctrl); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

#if (BSP_FEATURE_GTM_MAP_NUMBER_INSTANCE > 0U)

typedef struct st_gtm_tim_map_shared_state /* PRQA S 3213, 1536 # Advisory R-2.4, Advisory R-2.4 */
{
    bool     is_configured;
    uint32_t reference_count;
} gtm_tim_map_shared_state_t;

/*
 * MAP is a single shared hardware resource associated with TIM0.
 */
static gtm_tim_map_shared_state_t g_gtm_tim_map_shared_state =
{
    .is_configured   = false,
    .reference_count = 0U,
};

#endif

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_tim_isr_context[GTM_TIM_ISR_MAX_ENTRIES]; /* PRQA S 1504 # Advisory R-8.7 */

/** GTM Implementation of General Timer Driver  */
const timer_api_t g_timer_on_gtm_tim =                  /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_TIM_Open,                  /* PRQA S 3635 ++ # Advisory R-17.12 */
    .start           = R_GTM_TIM_Start,
    .stop            = R_GTM_TIM_Stop,
    .reset           = R_GTM_TIM_Reset,
    .enable          = R_GTM_TIM_Enable,
    .disable         = R_GTM_TIM_Disable,
    .periodSet       = R_GTM_TIM_PeriodSet,
    .dutyCycleSet    = R_GTM_TIM_DutyCycleSet,
    .compareMatchSet = R_GTM_TIM_CompareMatchSet,
    .infoGet         = R_GTM_TIM_InfoGet,
    .statusGet       = R_GTM_TIM_StatusGet,
    .callbackSet     = R_GTM_TIM_CallbackSet,
    .close           = R_GTM_TIM_Close /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_TIM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM TIM module instance. Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization was successful.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_GTM_TIM_OPEN has already been called for this p_ctrl.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t id_isr_context = (0U);

#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are valid */
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_cfg));
    FSP_ASSERT((NULL != p_cfg->p_extend));

    /* Verify this unit has already been opened */
    FSP_ERROR_RETURN((GTM_TIM_OPEN != p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);
#endif
    gtm_tim_extended_cfg_t const * p_tim_ext = (gtm_tim_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initializes control structure */
    p_instance_ctrl->p_cfg        = p_cfg;
    p_instance_ctrl->p_tim_reg    = R_GTM0_TIM;                                                  /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->map_acquired = false;

#if (BSP_FEATURE_GTM_MAP_NUMBER_INSTANCE > 0U)
    p_instance_ctrl->p_map_reg = R_GTM0_MAP;                                                     /* PRQA S 0306 # Advisory R-11.4 */

    if (GTM_TIM_MAP_USAGE_USED == p_tim_ext->gtm_map_cfg.map_usage)
    {
        fsp_err_t map_error = gtm_tim_map_acquire(p_instance_ctrl, &p_tim_ext->gtm_map_cfg);

        FSP_ERROR_RETURN(FSP_SUCCESS == map_error, map_error);
    }
#endif
    p_instance_ctrl->p_ccm_reg = R_GTM0_CCM; /* PRQA S 0306 # Advisory R-11.4 */

    uint32_t channel = p_instance_ctrl->p_cfg->channel;

    /* Store the unit-level CLS register block pointer for the configured TIM unit. */
    p_instance_ctrl->p_tim_unit_cls = &p_instance_ctrl->p_tim_reg->CLS[p_tim_ext->gtm_tim_unit];

    /* Store the layout-mapped channel register block pointer for the configured channel. */
    p_instance_ctrl->p_tim_channel_cls = r_gtm_tim_ch_ptr(p_instance_ctrl->p_tim_unit_cls, channel);

    /* Use cached, layout-mapped register pointers to access CLS and channel registers. */
    volatile R_GTM0_TIM_CLS_Type    * p_tim_unit_cls    = p_instance_ctrl->p_tim_unit_cls;
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    /* TIM Select Channel Mode */
    p_tim_channel_cls->TIM_CH_CTRL_b.TIM_MODE = (uint8_t) p_tim_ext->channel_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*  Disable external capture before configuring the channel. */
    p_tim_channel_cls->TIM_CH_CTRL_b.EXT_CAP_EN = GTM_TIM_ZERO;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_tim_ext->channel_mode != GTM_TIM_BIT_COMPRESSION_MODE)
    {
        /* Input signal generation path select */
        p_tim_channel_cls->TIM_CH_ECTRL_b.USE_LUT = (uint8_t) p_tim_ext->gtm_tim_inputsrc_cfg.lut_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Calculate the bit shift position for the current channel */
        uint32_t shift = ((uint32_t) channel) * ((uint32_t) GTM_TIM_MODE_VAL_POS);

        /* Create a 4-bit mask shifted to the correct channel position */
        uint32_t mask = ((uint32_t) GTM_TIM_IN_SRC_CH_Msk) << shift;

        /* Get the current register value (preserves configurations of previously opened channels) */
        uint32_t reg_in_src = p_tim_unit_cls->TIM_IN_SRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear the 4 bits of the CURRENT channel, then insert the new lut_in0_source value */
        reg_in_src = (reg_in_src & ~mask) |
                     (((uint32_t) p_tim_ext->gtm_tim_inputsrc_cfg.lut_in0_source << shift) & mask);

        /* Write the modified value back to the hardware register */
        p_tim_unit_cls->TIM_IN_SRC = reg_in_src;                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Select input source: current channel or previous channel */
        p_tim_channel_cls->TIM_CH_ECTRL_b.USE_PREV_CH_IN = (uint8_t) p_tim_ext->gtm_tim_inputsrc_cfg.input_source_chx; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Lookup table compare value (only when LUT is enabled) */
        if (GTM_TIM_LUT_MODE_NOT_USE != p_tim_ext->gtm_tim_inputsrc_cfg.lut_mode)
        {
            p_tim_channel_cls->TIM_CH_TDUC_b.TO_CNT2 = (uint8_t) p_tim_ext->gtm_tim_inputsrc_cfg.lookup_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* GPR1 register input */
        r_gtm_tim_gpr1_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

        /* AUX_IN source */
        r_gtm_tim_aux_in_configure(p_instance_ctrl->p_ccm_reg,
                                   p_tim_ext->gtm_tim_unit,
                                   channel,
                                   p_tim_ext->gtm_tim_inputsrc_cfg.aux_in_source);
    }

    /* TIM_IN source */
    p_tim_channel_cls->TIM_CH_CTRL_b.CICTRL = (uint8_t) p_tim_ext->gtm_tim_inputsrc_cfg.channel_input_control; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIM Filter Functionality */
    r_gtm_tim_filter_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_filter_cfg);

    /* Timeout detection setting */
    r_gtm_tim_tdu_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_tdu_cfg, p_tim_ext->gtm_tim_inputsrc_cfg.lut_mode);

    /* GPR0 register input */
    r_gtm_tim_gpr0_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

    switch (p_tim_ext->channel_mode)
    {
        case GTM_TIM_PWM_MEASUREMENT_MODE: /* TPWM */
        {
            /* External capture configuration */
            r_gtm_tim_extcap_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_extcap_cfg);

            /* CMU clock source */
            r_gtm_tim_clock_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            /* Measurement level */
            p_tim_channel_cls->TIM_CH_CTRL_b.DSL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.signal_level_control;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Counter operating */
            p_tim_channel_cls->TIM_CH_CTRL_b.ECNT_RESET = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.ecnt_reset_mode0;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Start the measurement immediately */
            p_tim_channel_cls->TIM_CH_ECTRL_b.IMM_START = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.start_measurement; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Swap point in time of capturing CNTS and GPR1 */
            p_tim_channel_cls->TIM_CH_ECTRL_b.SWAP_CAPTURE = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.swap_point;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case GTM_TIM_PULSE_INTEGRATION_MODE: /* TPIM */
        {
            /* External capture configuration */
            r_gtm_tim_extcap_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_extcap_cfg);

            /* CMU clock source */
            r_gtm_tim_clock_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            /* Measurement level */
            p_tim_channel_cls->TIM_CH_CTRL_b.DSL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.signal_level_control;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Start the measurement immediately */
            p_tim_channel_cls->TIM_CH_ECTRL_b.IMM_START = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.start_measurement; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Swap point in time of capturing CNTS and GPR1 */
            p_tim_channel_cls->TIM_CH_ECTRL_b.SWAP_CAPTURE = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.swap_point;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case GTM_TIM_INPUT_EVENT_MODE: /* TIEM */
        {
            /* External capture configuration */
            r_gtm_tim_extcap_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_extcap_cfg);

            /* Signal level configuration */
            r_gtm_tim_signal_level_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            break;
        }

        case GTM_TIM_INPUT_PRESCALER_MODE: /* TIPM */
        {
            /* External capture configuration */
            r_gtm_tim_extcap_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_extcap_cfg);

            /* Signal level configuration */
            r_gtm_tim_signal_level_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            /* Detected edges before capturing */
            p_tim_channel_cls->TIM_CH_CNTS_b.CNTS = p_tim_ext->gtm_tim_chx_cfg.cnts_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* Input value range 0 ~ 16777215 */

            break;
        }

        case GTM_TIM_BIT_COMPRESSION_MODE: /* TBCM */
        {
            /* Capture configuration setting */
            /* External capture triggering source */
            if (p_tim_ext->gtm_tim_extcap_cfg.extcap_en != GTM_TIM_EXTCAP_EN_DISABLED)
            {
                /* External capture configuration */
                r_gtm_tim_extcap_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_extcap_cfg);

                /* Signal level configuration */
                r_gtm_tim_signal_level_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);
            }

            /* NEWVAL_IRQ event configure*/
            p_tim_channel_cls->TIM_CH_CNTS_b.CNTS = p_tim_ext->gtm_tim_chx_cfg.cnts_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* Input value range 0 ~ 16777215 */

            break;
        }

        case GTM_TIM_GATED_PERIODIC_SAMPLING_MODE: /* TGPS */
        {
            /* External capture configuration */
            r_gtm_tim_extcap_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_extcap_cfg);

            /* CMU clock source */
            r_gtm_tim_clock_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            /* Signal level configuration */
            r_gtm_tim_signal_level_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            /* Elapsed clocks before capturing */
            p_tim_channel_cls->TIM_CH_CNTS_b.CNTS = p_tim_ext->gtm_tim_chx_cfg.cnts_value;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* Input value range 0 ~ 16777215 */

            /* Counter operating */
            p_tim_channel_cls->TIM_CH_CTRL_b.ECNT_RESET = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.ecnt_reset_mode5; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case GTM_TIM_SERIAL_SHIFT_MODE: /* TSSM */
        {
            /* Capture configuration setting */
            /* Enable TSSM_EXT_CAPTURE function */
            if (p_tim_ext->gtm_tim_extcap_cfg.extcap_en != GTM_TIM_EXTCAP_EN_DISABLED)
            {
                /* Enables external capture mode */
                p_tim_channel_cls->TIM_CH_CTRL_b.EXT_CAP_EN = GTM_TIM_ONE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (p_tim_ext->gtm_tim_extcap_cfg.tssm_extcap_source == GTM_TIM_TSSM_EXTCAP_SOURCE_EXT_CAPTURE)
                {
                    /* External capture triggering source */
                    p_tim_channel_cls->TIM_CH_ECTRL_b.EXT_CAP_SRC = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                    (uint8_t) p_tim_ext->gtm_tim_extcap_cfg.
                                                                    gtm_tim_ext_cap_src;
                }
                else
                {
                    /* Clear existing field */
                    p_tim_channel_cls->TIM_CH_CNTS &= ~((uint32_t) GTM_TIM_MASK_2BIT << GTM_TIM_CNTS_EXTCAP_POS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    /* Write new mode */
                    p_tim_channel_cls->TIM_CH_CNTS |=                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      ((uint32_t) p_tim_ext->gtm_tim_extcap_cfg.tssm_extcap_source <<
                                                       GTM_TIM_CNTS_EXTCAP_POS);
                }
            }

            /* CMU clock source */
            r_gtm_tim_clock_configure(p_tim_channel_cls, &p_tim_ext->gtm_tim_chx_cfg);

            /* Clear existing bits */
            p_tim_channel_cls->TIM_CH_CNTS &= ~((uint32_t) GTM_TIM_MASK_2BIT << GTM_TIM_CNTS_SHIFTCLK_POS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Write new mode */
            p_tim_channel_cls->TIM_CH_CNTS |=                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                              ((uint32_t) p_tim_ext->gtm_tim_chx_cfg.cnts_shift_clk <<
                                               GTM_TIM_CNTS_SHIFTCLK_POS);

            /* TSSM_IN selection */
            p_tim_channel_cls->TIM_CH_CTRL_b.ISL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.tssm_in_sel;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            if (p_tim_ext->gtm_tim_chx_cfg.tssm_in_sel == GTM_TIM_TSSM_IN_USE_ECNT_RESET)
            {
                p_tim_channel_cls->TIM_CH_CTRL_b.ECNT_RESET = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.ecnt_reset_mode6; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* TSSM_OUT selection */
            /* Clear existing field */
            p_tim_channel_cls->TIM_CH_CNTS &= ~((uint32_t) GTM_TIM_MASK_2BIT << GTM_TIM_CNTS_TSSM_OUT_POS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Write new mode */
            p_tim_channel_cls->TIM_CH_CNTS |=                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                              ((uint32_t) p_tim_ext->gtm_tim_chx_cfg.tssm_out_sel <<
                                               GTM_TIM_CNTS_TSSM_OUT_POS);

            if ((p_tim_ext->gtm_tim_chx_cfg.tssm_out_sel == GTM_TIM_TSSM_OUT_USE_LATCHED_OUTPUT) ||
                (p_tim_ext->gtm_tim_chx_cfg.tssm_out_sel == GTM_TIM_TSSM_OUT_USE_REGISTERED_OUTPUT))
            {
                p_tim_channel_cls->TIM_CH_CTRL_b.CNTS_SEL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.cnts_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* Shift direction */
            p_tim_channel_cls->TIM_CH_CTRL_b.DSL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.shift_direction;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Elapsed clocks before capturing */
            /* Clear existing field */
            p_tim_channel_cls->TIM_CH_CNTS &= ~((uint32_t) GTM_TIM_MASK_8BIT << GTM_TIM_CNTS_VALUE_TSSM_POS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_tim_channel_cls->TIM_CH_CNTS |=                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                              ((uint32_t) p_tim_ext->gtm_tim_chx_cfg.cnts_value_tssm <<
                                               GTM_TIM_CNTS_VALUE_TSSM_POS);

            /* GPR0 operates as shadow register for CNT */
            /* Clear existing field */
            p_tim_channel_cls->TIM_CH_CNTS &= ~(GTM_TIM_MASK_1BIT << GTM_TIM_CNTS_GPR0_SHADOW_POS); /* PRQA S 0499, 0662 # DP_MSR_R-12.2_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Write new mode */
            p_tim_channel_cls->TIM_CH_CNTS |=                                                       /* PRQA S 0662, 1821, 4532 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1 */
                                              ((uint32_t) p_tim_ext->gtm_tim_chx_cfg.gpr0_shadow << /* PRQA S 4523 # DP_MSR_R-10.1_UC1 */
                                               GTM_TIM_CNTS_GPR0_SHADOW_POS);

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Common advanced settings */
    r_gtm_tim_advanced_configure(p_tim_channel_cls, p_tim_ext);

    /* Setting GTM TIM interrupt mode */
    p_tim_channel_cls->TIM_CH_IRQ_MODE = p_tim_ext->gtm_tim_intr_type; /* PRQA S 4424, 0662 # DP_MSR_R-10.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting GTM TIM interrupt enable */
    /* TIM_NEWVAL_IRQ interrupt enable */
    p_tim_channel_cls->TIM_CH_IRQ_EN_b.NEWVAL_IRQ_EN =                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                       (uint8_t) p_tim_ext->gtm_tim_interrupt_en.newval_irq_enable;

    /* TIM_ECNTOFL_IRQ interrupt enable */
    p_tim_channel_cls->TIM_CH_IRQ_EN_b.ECNTOFL_IRQ_EN =                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (uint8_t) p_tim_ext->gtm_tim_interrupt_en.ecntofl_irq_enable;

    /* TIM_CNTOFL_IRQ interrupt enable */
    p_tim_channel_cls->TIM_CH_IRQ_EN_b.CNTOFL_IRQ_EN =                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                       (uint8_t) p_tim_ext->gtm_tim_interrupt_en.cntofl_irq_enable;

    /* TIM_GPROFL_IRQ interrupt enable */
    p_tim_channel_cls->TIM_CH_IRQ_EN_b.GPROFL_IRQ_EN =                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                       (uint8_t) p_tim_ext->gtm_tim_interrupt_en.gprofl_irq_enable;

    /* TIM_TODET_IRQ interrupt enable */
    p_tim_channel_cls->TIM_CH_IRQ_EN_b.TODET_IRQ_EN =                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                      (uint8_t) p_tim_ext->gtm_tim_interrupt_en.todet_irq_enable;

    /* TIM_GLITCHDET_IRQ interrupt enable */
    p_tim_channel_cls->TIM_CH_IRQ_EN_b.GLITCHDET_IRQ_EN =              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                          (uint8_t) p_tim_ext->gtm_tim_interrupt_en.glitchdet_irq_enable;

    /* GTM error interrupt enable */
    /* TIM_NEWVAL_EIRQ error interrupt enable */
    p_tim_channel_cls->TIM_CH_EIRQ_EN_b.NEWVAL_EIRQ_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) p_tim_ext->gtm_tim_error_interrupt_en.
                                                         newval_eirq_enable;

    /* TIM_ECNTOFL_IRQ error interrupt enable */
    p_tim_channel_cls->TIM_CH_EIRQ_EN_b.ECNTOFL_EIRQ_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                          (uint8_t) p_tim_ext->gtm_tim_error_interrupt_en.
                                                          ecntofl_eirq_enable;

    /* TIM_CNTOFL_IRQ error interrupt enable */
    p_tim_channel_cls->TIM_CH_EIRQ_EN_b.CNTOFL_EIRQ_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) p_tim_ext->gtm_tim_error_interrupt_en.
                                                         cntofl_eirq_enable;

    /* TIM_GPROFL_IRQ error interrupt enable */
    p_tim_channel_cls->TIM_CH_EIRQ_EN_b.GPROFL_EIRQ_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) p_tim_ext->gtm_tim_error_interrupt_en.
                                                         gprofl_eirq_enable;

    /* TIM_TODET_IRQ error interrupt enable */
    p_tim_channel_cls->TIM_CH_EIRQ_EN_b.TODET_EIRQ_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (uint8_t) p_tim_ext->gtm_tim_error_interrupt_en.
                                                        todet_eirq_enable;

    /* TIM_GLITCHDET_IRQ error interrupt enable */
    p_tim_channel_cls->TIM_CH_EIRQ_EN_b.GLITCHDET_EIRQ_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint8_t) p_tim_ext->gtm_tim_error_interrupt_en.
                                                            glitchdet_eirq_enable;

    /* Clear interrupt */
    p_tim_channel_cls->TIM_CH_IRQ_NOTIFY = GTM_TIM_IRQ_NOTIFY_ALL_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set callback and context pointers */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Reset the last sample and the event counters before the interrupt can use them. */

    /* Clear the GPR0 data of the last sample. */
    p_instance_ctrl->last_sample.gpr0_value = 0U;

    /* Clear the GPR1 data of the last sample. */
    p_instance_ctrl->last_sample.gpr1_value = 0U;

    /* Clear the CNTS data of the last sample. */
    p_instance_ctrl->last_sample.cnts_value = 0U;

    /* Clear the CNT value that is read together with the sample. */
    p_instance_ctrl->last_sample.cnt_value = 0U;

    /* Clear the ECNT value that is read together with the sample. */
    p_instance_ctrl->last_sample.ecnt_value = 0U;

    /* Clear the IRQ flags that are handled together with the sample. */
    p_instance_ctrl->last_sample.trigger_irqs = 0U;

    /* Start the sample number from 0. The first stored sample gets number 1. */
    p_instance_ctrl->last_sample.sample_number = 0U;

    /* No CNT overflow is counted before the first sample. */
    p_instance_ctrl->last_sample.cnt_overflows = 0U;

    /* Clear the capture data that is passed to the callback. */
    p_instance_ctrl->last_sample.callback_capture = 0U;

    /* No sample is stored yet, so there is no unread sample. */
    p_instance_ctrl->last_sample.is_new = false;

    /* No sample is lost yet. */
    p_instance_ctrl->last_sample.prev_sample_lost = false;

    /* The GPR0 and GPR1 match result is set when the first sample is stored. */
    p_instance_ctrl->last_sample.gpr_match = false;

    /* The CNT overflow uncertainty is set when the first sample is stored. */
    p_instance_ctrl->last_sample.cnt_overflow_uncertain = false;

    /* No CNT overflow is waiting to be added to the next sample. */
    p_instance_ctrl->pending_cnt_overflows = 0U;

    /* No lost sample is counted yet. */
    p_instance_ctrl->last_sample.lost_samples = 0U;

    /* lost_samples is set when the second sample is stored. */
    p_instance_ctrl->last_sample.lost_samples_valid = false;

    /* Select how ECNT is used to count lost samples for the channel mode. */
    r_gtm_tim_ecnt_check_init(p_instance_ctrl, p_tim_ext);

    /* Clear the number of CNTOFL events counted since the channel was opened. */
    p_instance_ctrl->cntofl_count = 0U;

    /* Clear the number of ECNTOFL events counted since the channel was opened. */
    p_instance_ctrl->ecntofl_count = 0U;

    /* Clear the number of GPROFL events counted since the channel was opened. */
    p_instance_ctrl->gprofl_count = 0U;

    /* Clear the number of TODET events counted since the channel was opened. */
    p_instance_ctrl->todet_count = 0U;

    /* Clear the number of GLITCHDET events counted since the channel was opened. */
    p_instance_ctrl->glitch_count = 0U;

    p_instance_ctrl->open = GTM_TIM_OPEN;

    /* Save current control instance block to be used in interrupt service routines. */
    id_isr_context = (p_tim_ext->gtm_tim_unit * 8U) + p_instance_ctrl->p_cfg->channel;
    gp_gtm_tim_isr_context[id_isr_context] = p_instance_ctrl;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start the operation of TIM module. Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer started.
 * @retval FSP_ERR_ASSERTION           p_ctrl is null.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Start (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    /* TIM_EN = 1 clears ECNT, so the ECNT of the previous sample cannot be used to count lost samples. */
    p_instance_ctrl->ecnt_ref_valid = false;

    /* Enable GTM TIM for Channel n */
    p_tim_channel_cls->TIM_CH_CTRL_b.TIM_EN = GTM_TIM_ONE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop the operation of TIM module.  Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                 Timer stopped.
 * @retval FSP_ERR_ASSERTION           p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Stop (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    /* Disable GTM TIM Channel n */
    p_tim_channel_cls->TIM_CH_CTRL_b.TIM_EN = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Gets the last measured sample, the current input state and the event counters.
 * TIM-specific extension of @ref timer_api_t::infoGet. It is not in g_timer_on_gtm_tim: R_GTM_TIM_InfoGet returns
 * FSP_ERR_UNSUPPORTED.
 *
 * The sample fields keep the values measured at the capture moment. They do not change if this function is called
 * later, also from the callback. The input state fields (tim_in_val, fin_val, fout_val, ext_cap_src) and the event
 * counters show the state when this function is called. channel_mode, ext_cap_enabled, gpr0_data_type and
 * gpr1_data_type are also read from the registers when this function is called.
 *
 * @note newval_valid is true only the first time a sample is read. The sample fields always hold the last stored
 *       sample; newval_valid = false means that this sample was already read.
 * @note An unread sample is replaced by the next one (gap in sample_number). prev_sample_lost reports GPROFL only.
 * @note The sample fields and the event counters are updated only by the ISR. An event whose interrupt is disabled
 *       is not stored or counted.
 * @note The event counters count from R_GTM_TIM_Open and are not reset by this function.
 *
 * @param[in]   p_ctrl     Pointer to instance control block.
 * @param[out]  p_info     Pointer to store the sample, the input state and the event counters.
 *
 * @retval FSP_SUCCESS                 Information stored in p_info.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_CommonInfoGet (timer_ctrl_t * const p_ctrl, gtm_tim_info_t * const p_info) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_info));
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_Type    * p_tim_unit_cls    = p_instance_ctrl->p_tim_unit_cls;    /* PRQA S 3678 # Advisory R-8.13 */
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls; /* PRQA S 3678 # Advisory R-8.13 */

    /* Input state of the channel (read when this function is called) */
    uint32_t tim_inp_val = p_tim_unit_cls->TIM_INP_VAL;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Input signal values of the TIM channels after synchronization (TIM_IN field). */
    p_info->tim_in_val = (tim_inp_val >> GTM_TIM_INP_VAL_TIMIN_POS) & GTM_TIM_MASK_8BIT;

    /* Signal values at the input of the TIM filters (F_IN field). */
    p_info->fin_val = (tim_inp_val >> GTM_TIM_INP_VAL_FIN_POS) & GTM_TIM_MASK_8BIT;

    /* Signal values at the output of the TIM filters (F_OUT field). */
    p_info->fout_val = (tim_inp_val >> GTM_TIM_INP_VAL_FOUT_POS) & GTM_TIM_MASK_8BIT;

    /* External capture source selected in ECTRL */
    uint32_t ectrl_val    = p_tim_channel_cls->TIM_CH_ECTRL;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t temp_ext_cap = ectrl_val & GTM_TIM_MASK_4BIT;
    p_info->ext_cap_src = (gtm_tim_ext_cap_src_t) temp_ext_cap;                                                  /* PRQA S 4342 # Advisory R-10.5 */

    /*
     * Determine the data stored in GPR0 and GPR1 from the TIM mode and source selection.
     * Depending on EGPRx_SEL and GPRx_SEL, these registers may contain timestamp, counter,
     * input-level, or parallel-data values instead of pulse-width and period values.
     */
    uint32_t ctrl_mode   = (uint32_t) p_tim_channel_cls->TIM_CH_CTRL_b.TIM_MODE;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ctrl_extcap = (uint32_t) p_tim_channel_cls->TIM_CH_CTRL_b.EXT_CAP_EN;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ctrl_egpr0  = (uint32_t) p_tim_channel_cls->TIM_CH_CTRL_b.EGPR0_SEL;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ctrl_gpr0   = (uint32_t) p_tim_channel_cls->TIM_CH_CTRL_b.GPR0_SEL;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ctrl_egpr1  = (uint32_t) p_tim_channel_cls->TIM_CH_CTRL_b.EGPR1_SEL;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ctrl_gpr1   = (uint32_t) p_tim_channel_cls->TIM_CH_CTRL_b.GPR1_SEL;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t channel_no  = (uint32_t) p_instance_ctrl->p_cfg->channel;
    uint32_t cnts_shadow = (p_tim_channel_cls->TIM_CH_CNTS >> GTM_TIM_CNTS_GPR0_SHADOW_POS) & GTM_TIM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_info->channel_mode    = (gtm_tim_channel_mode_t) ctrl_mode;                                                /* PRQA S 4342 # Advisory R-10.5 */
    p_info->ext_cap_enabled = (GTM_TIM_ZERO != ctrl_extcap);

    /* GPR0 holds the source selected by EGPR0_SEL and GPR0_SEL. Exceptions: TGPS channel 0 with GPR0_SEL = 3 (F_OUT of
     * all 8 channels) and TSSM with CNTS[22] = 1 (GPR0 is the shadow register of CNT, no capture data). */
    p_info->gpr0_data_type = r_gtm_tim_gpr_data_type_get(ctrl_egpr0, ctrl_gpr0, GTM_TIM_GPR_DATA_TYPE_CNTS);

    if (((uint32_t) GTM_TIM_GATED_PERIODIC_SAMPLING_MODE == ctrl_mode) && (GTM_TIM_ZERO == channel_no) &&
        (GTM_TIM_ZERO == ctrl_egpr0) && ((uint32_t) GTM_TIM_GPR0_SOURCE_USE_CNTS_AS_INPUT == ctrl_gpr0))
    {
        p_info->gpr0_data_type = GTM_TIM_GPR_DATA_TYPE_TIM_INPUTS;
    }
    else if (((uint32_t) GTM_TIM_SERIAL_SHIFT_MODE == ctrl_mode) && (GTM_TIM_ZERO != cnts_shadow))
    {
        p_info->gpr0_data_type = GTM_TIM_GPR_DATA_TYPE_SHADOW;
    }
    else
    {
        /* GPR0 data type as selected */
    }

    /*
     * GPR1 stores the source selected by EGPR1_SEL and GPR1_SEL.
     * In TBCM, GPR1 contains the parallel input state of all eight channels and
     * GPR1_SEL is ignored. In TGPS and TSSM, GPR1 also provides the CNTS shadow value.
     */
    p_info->gpr1_data_type = r_gtm_tim_gpr_data_type_get(ctrl_egpr1, ctrl_gpr1, GTM_TIM_GPR_DATA_TYPE_CNT);

    if ((uint32_t) GTM_TIM_BIT_COMPRESSION_MODE == ctrl_mode)
    {
        p_info->gpr1_data_type = GTM_TIM_GPR_DATA_TYPE_PARALLEL_DATA;
    }

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Return the GPR0 data of the last sample. The meaning depends on the channel mode and the GPR0 source. In TPWM
     * mode it is normally the pulse width. */
    p_info->pulse_width = p_instance_ctrl->last_sample.gpr0_value;

    /* Return the GPR1 data of the last sample. The meaning depends on the channel mode and the GPR1 source. In TPWM
     * mode it is normally the period. */
    p_info->period = p_instance_ctrl->last_sample.gpr1_value;

    /* Return the CNTS data of the last sample. The meaning depends on the channel mode. */
    p_info->counters_value = p_instance_ctrl->last_sample.cnts_value;

    /* Return the CNT value that was read when the last sample was stored. */
    p_info->counter_value = p_instance_ctrl->last_sample.cnt_value;

    /* Return the ECNT value that was read when the last sample was stored. */
    p_info->ecounter_value = p_instance_ctrl->last_sample.ecnt_value;

    /* Return the capture data of the last sample. It is the same value that is passed to the
     * TIMER_EVENT_INPUT_CAPTURE callback, with the problem flags and the sample number. */
    p_info->capture = p_instance_ctrl->last_sample.callback_capture;

    /* Return the number of the last sample. It increases by 1 for each stored sample, so a gap between two reads
     * means that samples were not read. */
    p_info->sample_number = p_instance_ctrl->last_sample.sample_number;

    /* Return the IRQ flags that were handled together with the last sample. */
    p_info->trigger_irqs = p_instance_ctrl->last_sample.trigger_irqs;

    /* Return the number of CNT overflows that were counted between the previous sample and the last sample. */
    p_info->cnt_overflows = p_instance_ctrl->last_sample.cnt_overflows;

    /* Indicate whether CNTOFL was handled together with NEWVAL for the last sample. In this case the overflow is
     * counted for the next sample, so cnt_overflows of the last sample may be 1 lower than the real number. */
    p_info->cnt_overflow_uncertain = p_instance_ctrl->last_sample.cnt_overflow_uncertain;

    /* Indicate whether GPROFL was handled together with the last sample. This means that the previous sample was
     * overwritten by the hardware before it was read. */
    p_info->prev_sample_lost = p_instance_ctrl->last_sample.prev_sample_lost;

    /* Indicate whether ECNT[7:1] of GPR0 and GPR1 were equal when the last sample was stored. If they were not equal,
     * GPR0 and GPR1 may belong to different samples. */
    p_info->gpr_match = p_instance_ctrl->last_sample.gpr_match;

    /* Return the number of samples that were lost before the last sample. It is 0 when lost_samples_valid is
     * false. */
    p_info->lost_samples = p_instance_ctrl->last_sample.lost_samples;

    /* Indicate whether lost_samples could be computed from ECNT for the last sample. */
    p_info->lost_samples_valid = p_instance_ctrl->last_sample.lost_samples_valid;

    /* Return the number of CNTOFL events counted by the ISR since the channel was opened. */
    p_info->cntofl_count = p_instance_ctrl->cntofl_count;

    /* Return the number of ECNTOFL events counted by the ISR since the channel was opened. */
    p_info->ecntofl_count = p_instance_ctrl->ecntofl_count;

    /* Return the number of GPROFL events counted by the ISR since the channel was opened. */
    p_info->gprofl_count = p_instance_ctrl->gprofl_count;

    /* Return the number of TODET events counted by the ISR since the channel was opened. */
    p_info->todet_count = p_instance_ctrl->todet_count;

    /* Return the number of GLITCHDET events counted by the ISR since the channel was opened. */
    p_info->glitch_count = p_instance_ctrl->glitch_count;

    /* Indicate whether the last sample is read for the first time. It is set when the sample is stored and is
     * cleared below, so newval_valid is true only once for each sample. */
    p_info->newval_valid = p_instance_ctrl->last_sample.is_new;

    /* Mark the last sample as read. newval_valid stays false until another sample is stored. */
    p_instance_ctrl->last_sample.is_new = false;

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads TIM_CH_IRQ_NOTIFY and returns the pending IRQ flags in p_status. TIM-specific extension of
 * @ref timer_api_t::statusGet. It is not in g_timer_on_gtm_tim: R_GTM_TIM_StatusGet returns FSP_ERR_UNSUPPORTED.
 *
 * @retval FSP_SUCCESS                 Pending IRQ flags stored in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_CommonStatusGet (timer_ctrl_t * const p_ctrl, gtm_tim_status_t * const p_status) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_status));
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls; /* PRQA S 3678 # Advisory R-8.13 */

    uint32_t irq_notify =
        p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if GLITCHDET Interrupt was raised */
    p_status->glitch_irq_pending =
        ((irq_notify & GTM_TIM_IRQ_GLITCHDET_Msk) != GTM_TIM_ZERO);

    /* Check if TODET Interrupt was raised */
    p_status->todet_irq_pending =
        ((irq_notify & GTM_TIM_IRQ_TODET_Msk) != GTM_TIM_ZERO);

    /* Check if NEWVAL Interrupt was raised */
    p_status->newval_irq_pending =
        ((irq_notify & GTM_TIM_IRQ_NEWVAL_Msk) != GTM_TIM_ZERO);

    /* Check if GPROFL Interrupt was raised */
    p_status->gprofl_irq_pending =
        ((irq_notify & GTM_TIM_IRQ_GPROFL_Msk) != GTM_TIM_ZERO);

    /* Check if CNTOFL Interrupt was raised */
    p_status->cntofl_irq_pending =
        ((irq_notify & GTM_TIM_IRQ_CNTOFL_Msk) != GTM_TIM_ZERO);

    /* Check if ECNTOFL Interrupt was raised */
    p_status->ecntofl_irq_pending =
        ((irq_notify & GTM_TIM_IRQ_ECNTOFL_Msk) != GTM_TIM_ZERO);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_CallbackSet (timer_ctrl_t * const          p_ctrl,              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 void (                      * p_callback)(timer_callback_args_t * const p_args),
                                 void * const                  p_context,           /* PRQA S 3673 # Advisory R-8.13 */
                                 timer_callback_args_t * const p_callback_memory)
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_callback));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop the operation, disables interrupts, and clears internal driver data. Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Timer closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Close (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    uint8_t id_isr_context = (0U);

#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    gtm_tim_extended_cfg_t const * p_tim_ext = (gtm_tim_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    /* Disable GTM TIM Channel n */
    p_tim_channel_cls->TIM_CH_CTRL_b.TIM_EN = GTM_TIM_ZERO;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * Disable external capture before closing the channel.
     * Other CTRL fields are preserved, so EXT_CAP_EN must be cleared to prevent an
     * external capture event from controlling NEWVAL when the channel is opened again.
     */
    p_tim_channel_cls->TIM_CH_CTRL_b.EXT_CAP_EN = GTM_TIM_ZERO;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable GTM Interrupt - GTM_IRQ_EN  */
    p_tim_channel_cls->TIM_CH_IRQ_EN = GTM_TIM_ZERO;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable GTM Error Interrupt - GTM_EIRQ_EN  */
    p_tim_channel_cls->TIM_CH_EIRQ_EN = GTM_TIM_ZERO;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear interrupt */
    p_tim_channel_cls->TIM_CH_IRQ_NOTIFY = GTM_TIM_IRQ_NOTIFY_ALL_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = (p_tim_ext->gtm_tim_unit * 8U) + p_instance_ctrl->p_cfg->channel;
    gp_gtm_tim_isr_context[id_isr_context] = NULL;

#if (BSP_FEATURE_GTM_MAP_NUMBER_INSTANCE > 0U)

    /*
     * Release the shared MAP reference after the local channel has
     * stopped. MAP is cleared only if this is the last user.
     */
    gtm_tim_map_release(p_instance_ctrl);
#endif

    /* Mark the instance as closed. */
    p_instance_ctrl->open = GTM_TIM_ZERO;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset TIM register current channels. Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Reset (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_Type * p_tim_unit_cls = p_instance_ctrl->p_tim_unit_cls;

    /* Software Reset of Channels */
    /* Write trigger to reset for specific channel of TIM */
    p_tim_unit_cls->TIM_RST = ((uint32_t) GTM_TIM_ONE << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* The reset clears ECNT, so the ECNT of the previous sample cannot be used to count lost samples. */
    p_instance_ctrl->ecnt_ref_valid = false;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Clears one IRQ flag of the channel (TIM_CH_IRQ_NOTIFY), only if the flag is set.
 *
 * @retval FSP_SUCCESS                 Flag cleared.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL or intr_source is not valid.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Clear (timer_ctrl_t * const p_ctrl, gtm_tim_intr_src_t intr_source) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((intr_source < GTM_TIM_INTR_NONE));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    /* Clear GTM interrupt */
    uint32_t gtm_irq_notify = p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write 1 to clear the selected flag, only if it is set. The sample and the event counters are not updated. */
    p_tim_channel_cls->TIM_CH_IRQ_NOTIFY = (1U << (uint32_t) intr_source) & gtm_irq_notify; /* PRQA S 0662, 1891 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.7_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Forces one TIM interrupt source by software (TIM_CH_IRQ_FORCINT).
 *
 * @retval FSP_SUCCESS                 Interrupt forced.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL or intr_source is not valid.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_GeneratePseudoIntr (timer_ctrl_t * const p_ctrl, gtm_tim_intr_src_t intr_source) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_TIM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((intr_source < GTM_TIM_INTR_NONE));
    FSP_ERROR_RETURN((GTM_TIM_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    /* Get current value RF_PROT */
    uint32_t old_rf_prot = R_GTM0->GTM0_CTRL_b.RF_PROT; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Write-protection of gtm registers disabled. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = GTM_TIM_ZERO;                                        /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Trigger interrupt use software. */
    p_tim_channel_cls->TIM_CH_IRQ_FORCINT = (uint32_t) (1U << (uint32_t) intr_source); /* PRQA S 4391, 0662 # DP_MSR_R-10.8_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers enable. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                         /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIM_DutyCycleSet is not supported by the TIM driver.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIM_PeriodSet is not supported by the TIM driver.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIM_CompareMatchSet is not supported by the TIM driver.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
 * @ref timer_api_t::R_GTM_TIM_Enable is not supported by the TIM driver.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIM_Disable is not supported by the TIM driver.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIM_InfoGet is not supported by the TIM driver. Use R_GTM_TIM_CommonInfoGet.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_TIM_StatusGet is not supported by the TIM driver. Use R_GTM_TIM_CommonStatusGet.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TIM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_TIM)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Get a pointer to the TIM channel register block.
 *
 * @param[in]  p_tim_unit_cls         Pointer to TIM CLS register block.
 * @param[in]  channel                 TIM channel number.
 *
 * @return Pointer to TIM channel register block.
 **********************************************************************************************************************/
static inline volatile R_GTM0_TIM_CLS_CH_Type * r_gtm_tim_ch_ptr (volatile R_GTM0_TIM_CLS_Type * p_tim_unit_cls,
                                                                  uint32_t                       channel)
{
#if (1U == BSP_FEATURE_GTM_IP_GEN_3)
    if (0U == channel)
    {

        /* Base address of Channel 0 block starting at TIM_CH0_GPR0. */
        return (volatile R_GTM0_TIM_CLS_CH_Type *) (&p_tim_unit_cls->TIM_CH0_GPR0); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        return &p_tim_unit_cls->CH[channel - 1U];
    }

#else                                  // (BSP_FEATURE_GTM_IP_GEN_4)
    return &p_tim_unit_cls->CH[channel];
#endif
}

/*******************************************************************************************************************//**
 * Calls the user callback.
 *
 * @param[in]  p_ctrl     Pointer to instance control block.
 * @param[in]  event      Event code.
 * @param[in]  capture    Capture data. 0 for events other than TIMER_EVENT_INPUT_CAPTURE.
 **********************************************************************************************************************/
static void r_gtm_tim_call_callback (gtm_tim_instance_ctrl_t * p_ctrl, timer_event_t event, uint64_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Get pointer to instance control block */
    gtm_tim_instance_ctrl_t * p_instance_ctrl = (gtm_tim_instance_ctrl_t *) p_ctrl;                           /* PRQA S 3678 # Advisory R-8.13 */
    timer_callback_args_t   * args            = p_instance_ctrl->p_callback_memory;
    timer_callback_args_t     callback_args   = {0};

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
    args->channel   = (uint32_t) p_instance_ctrl->p_cfg->channel;
    args->p_context = p_instance_ctrl->p_context;

    if (NULL != p_instance_ctrl->p_callback)
    {
        p_instance_ctrl->p_callback(args);
    }

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/*******************************************************************************************************************//**
 * Increments an event counter. The counter stops at GTM_TIM_COUNTER_MAX instead of wrapping to 0.
 *
 * @param[in,out] p_counter  Pointer to the counter
 **********************************************************************************************************************/
static void r_gtm_tim_counter_inc (volatile uint32_t * p_counter)
{
    if (GTM_TIM_COUNTER_MAX != *p_counter)
    {
        *p_counter = *p_counter + 1U;
    }
}

/*******************************************************************************************************************//**
 * Reads the measurement registers and stores them as the last sample.
 * Must be called while NEWVAL is still set, before TIM_CH_IRQ_NOTIFY is written (write 1 to clear).
 *
 * @param[in]  p_ctrl       Pointer to instance control block.
 * @param[in]  active_irqs  Active IRQ flags.
 *
 * @return Capture data for the TIMER_EVENT_INPUT_CAPTURE callback.
 **********************************************************************************************************************/
static uint64_t r_gtm_tim_sample_save (gtm_tim_instance_ctrl_t * p_ctrl, uint32_t active_irqs)
{
    volatile R_GTM0_TIM_CLS_CH_Type const * p_ch = p_ctrl->p_tim_channel_cls;

    /* Read GPR1 before GPR0. With ARU_EN = 0, the GPR0 read acknowledges that the CPU consumed the GPR0/GPR1 data. */
    uint32_t gpr1 = p_ch->TIM_CH_GPR1;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t gpr0 = p_ch->TIM_CH_GPR0;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t cnts = p_ch->TIM_CH_CNTS;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t cnt  = (uint32_t) p_ch->TIM_CH_CNT_b.CNT;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t ecnt = (uint32_t) p_ch->TIM_CH_ECNT_b.ECNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t gpr0_data = gpr0 & GTM_TIM_MASK_24BIT;
    uint32_t gpr1_data = gpr1 & GTM_TIM_MASK_24BIT;

    /* Store the GPR0 data. Only bits 23:0 are kept, because bits 31:24 hold ECNT and are used only for the match
     * check below. */
    p_ctrl->last_sample.gpr0_value = gpr0_data;

    /* Store the GPR1 data. Only bits 23:0 are kept, because bits 31:24 hold ECNT and are used only for the match
     * check below. */
    p_ctrl->last_sample.gpr1_value = gpr1_data;

    /* Store the CNTS data. Only bits 23:0 are kept. */
    p_ctrl->last_sample.cnts_value = cnts & GTM_TIM_MASK_24BIT;

    /* Store the CNT value that is read together with the sample. */
    p_ctrl->last_sample.cnt_value = cnt;

    /* Store the TIM_CH_ECNT register value read in the ISR. It is not the ECNT latched in GPRx[31:24] and can be
     * higher when edges came after the capture. It is not used for lost_samples. */
    p_ctrl->last_sample.ecnt_value = ecnt;

    /* Store the IRQ flags that are handled together with the sample. */
    p_ctrl->last_sample.trigger_irqs = active_irqs;

    /* Give the sample the next sample number. The first sample after the channel is opened gets number 1. */
    p_ctrl->last_sample.sample_number = p_ctrl->last_sample.sample_number + 1U;

    /* Store the number of CNT overflows that were counted since the previous sample. */
    p_ctrl->last_sample.cnt_overflows = p_ctrl->pending_cnt_overflows;

    /* Start counting the CNT overflows again for the next sample. */
    p_ctrl->pending_cnt_overflows = 0U;

    /* Set when CNTOFL is handled together with NEWVAL. The overflow is counted for the next sample, so cnt_overflows
     * of this sample may be 1 lower than the real number. */
    p_ctrl->last_sample.cnt_overflow_uncertain = (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_CNTOFL_Msk));

    /*
     * GPRx[31:24] contains the ECNT value captured with the GPR sample.
     * GPR0 and GPR1 belong to the same capture event when ECNT[7:1] matches.
     * ECNT[0] represents the captured input level and is therefore excluded.
     */
    p_ctrl->last_sample.gpr_match =
        (((gpr0 >> GTM_TIM_GPR_ECNT_POS) & GTM_TIM_GPR_ECNT_CHK_Msk) ==
         ((gpr1 >> GTM_TIM_GPR_ECNT_POS) & GTM_TIM_GPR_ECNT_CHK_Msk));

    /* Set when GPROFL is handled together with NEWVAL. This means that the previous sample was overwritten before it
     * was read. */
    p_ctrl->last_sample.prev_sample_lost = (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_GPROFL_Msk));

    /* Count the samples that were lost before this sample. prev_sample_lost must be set before this call. */
    r_gtm_tim_lost_samples_calc(p_ctrl, gpr0);

    /* Mark the sample as not read yet. R_GTM_TIM_CommonInfoGet returns newval_valid = true once and then clears
     * this flag. */
    p_ctrl->last_sample.is_new = true;

    /* Put the GPR0 data in bits 23:0 and the GPR1 data in bits 55:32 of the capture data. Both values are cast to
     * uint64_t before the shift and the OR, so that no bit of GPR1 is lost. */
    uint64_t capture = (((uint64_t) gpr1_data) << GTM_TIM_CAPTURE_GPR1_POS) | ((uint64_t) gpr0_data);

    /* Set the overrun flag when GPROFL is handled together with NEWVAL. The previous sample was overwritten before
     * it was read. */
    if (p_ctrl->last_sample.prev_sample_lost)
    {
        capture |= GTM_TIM_CAPTURE_FLAG_OVERRUN;
    }

    /* Set the inconsistent flag when the ECNT[7:1] fields of GPR0 and GPR1 are not equal. GPR0 and GPR1 may then
     * belong to different samples. */
    if (!p_ctrl->last_sample.gpr_match)
    {
        capture |= GTM_TIM_CAPTURE_FLAG_INCONSISTENT;
    }

    /* Set the wrap ambiguous flag when CNTOFL is handled together with NEWVAL. It is not known if the overflow came
     * before or after the sample, so cnt_overflows of this sample may be 1 lower than the real number. */
    if (p_ctrl->last_sample.cnt_overflow_uncertain)
    {
        capture |= GTM_TIM_CAPTURE_FLAG_WRAP_AMBIGUOUS;
    }

    /* Set the samples lost flag when lost_samples is valid and not 0. One or more samples were lost before this
     * sample. */
    if (p_ctrl->last_sample.lost_samples_valid && (GTM_TIM_ZERO != p_ctrl->last_sample.lost_samples))
    {
        capture |= GTM_TIM_CAPTURE_FLAG_SAMPLES_LOST;
    }

    /* Add the low bits of the sample number. The user can compare this value between two captures to detect lost
     * samples. */
    capture |= (((uint64_t) p_ctrl->last_sample.sample_number) & ((uint64_t) GTM_TIM_CAPTURE_SEQ_Msk)) <<
               GTM_TIM_CAPTURE_SEQ_POS;

    /* Keep the capture data, so that R_GTM_TIM_CommonInfoGet returns the same value as the callback. */
    p_ctrl->last_sample.callback_capture = capture;

    return capture;
}

/*******************************************************************************************************************//**
 * Selects how ECNT[7:0] in GPR0[31:24] is used to count the samples that are lost between two stored samples.
 * ECNT[7:1] counts the falling edges and ECNT[0] is the input level, so ECNT[7:0] increments by 1 for each edge.
 *  - TPWM, TPIM: one sample per input period, ECNT[7:1] increments by 1 for each sample.
 *  - TIEM: one sample per edge. ECNT[7:0] is used when both edges are counted, else ECNT[7:1].
 *  - TIPM: one sample per CNTS + 1 edges. ECNT[7:0] or ECNT[7:1] is selected as for TIEM.
 *  - TBCM: ECNT[7:0] increments by 1 for each NEWVAL.
 *  - TGPS, TSSM and external capture in TPWM, TPIM, TIEM, TIPM: ECNT does not follow the samples, not supported.
 *
 * @param[in]  p_ctrl       Pointer to instance control block.
 * @param[in]  p_tim_ext    Pointer to the extended configuration.
 **********************************************************************************************************************/
static void r_gtm_tim_ecnt_check_init (gtm_tim_instance_ctrl_t * p_ctrl, gtm_tim_extended_cfg_t const * p_tim_ext)
{
    bool extcap_used = (GTM_TIM_EXTCAP_EN_DISABLED != p_tim_ext->gtm_tim_extcap_cfg.extcap_en);
    bool both_edges  = (GTM_TIM_IGNORE_SIGNAL_LEVEL_IGNORE_DSL == p_tim_ext->gtm_tim_chx_cfg.ignore_signal_level);

    /* Default: lost_samples is not supported. ECNT[7:1] is compared. */
    p_ctrl->ecnt_step  = 0U;
    p_ctrl->ecnt_shift = GTM_TIM_ONE;
    p_ctrl->ecnt_mask  = GTM_TIM_ECNT_7BIT_Msk;

    switch (p_tim_ext->channel_mode)
    {
        case GTM_TIM_PWM_MEASUREMENT_MODE:
        case GTM_TIM_PULSE_INTEGRATION_MODE:
        {
            /* One falling edge and one sample for each input period. */
            if (!extcap_used)
            {
                p_ctrl->ecnt_step = GTM_TIM_ONE;
            }

            break;
        }

        case GTM_TIM_INPUT_EVENT_MODE:
        {
            if (!extcap_used)
            {
                /* One sample for each counted edge. When both edges are counted, all bits of ECNT are compared. */
                if (both_edges)
                {
                    p_ctrl->ecnt_shift = GTM_TIM_ZERO;
                    p_ctrl->ecnt_mask  = GTM_TIM_MASK_8BIT;
                }

                p_ctrl->ecnt_step = GTM_TIM_ONE;
            }

            break;
        }

        case GTM_TIM_INPUT_PRESCALER_MODE:
        {
            if (!extcap_used)
            {
                /* One sample for each CNTS + 1 counted edges. When both edges are counted, all bits of ECNT are
                 * compared. */
                if (both_edges)
                {
                    p_ctrl->ecnt_shift = GTM_TIM_ZERO;
                    p_ctrl->ecnt_mask  = GTM_TIM_MASK_8BIT;
                }

                /* The edges of one sample must fit in the compared ECNT field. */
                if (p_tim_ext->gtm_tim_chx_cfg.cnts_value < p_ctrl->ecnt_mask)
                {
                    p_ctrl->ecnt_step = p_tim_ext->gtm_tim_chx_cfg.cnts_value + 1U;
                }
            }

            break;
        }

        case GTM_TIM_BIT_COMPRESSION_MODE:
        {
            /* ECNT increments by 1 for each NEWVAL, also with external capture. ECNT[0] is part of the count. */
            p_ctrl->ecnt_shift = GTM_TIM_ZERO;
            p_ctrl->ecnt_mask  = GTM_TIM_MASK_8BIT;
            p_ctrl->ecnt_step  = GTM_TIM_ONE;
            break;
        }

        default:
        {
            /* TGPS and TSSM: ECNT does not follow the samples. */
            break;
        }
    }

    /* No previous sample yet. */
    p_ctrl->ecnt_ref       = 0U;
    p_ctrl->ecnt_ref_valid = false;
}

/*******************************************************************************************************************//**
 * Counts the samples that were lost between the previous stored sample and this sample, from ECNT[7:0] in
 * GPR0[31:24]. GPR0[31:24] holds the ECNT value that the hardware latched when the sample was captured. Edges
 * that come after the capture do not change it, so a late ISR does not change the result.
 * The result is valid only when:
 *  - the channel mode and configuration are supported (ecnt_step is not 0),
 *  - a previous sample was stored after the last enable of the channel,
 *  - the ECNT difference is not 0 and is a multiple of ecnt_step,
 *  - the result does not conflict with GPROFL.
 * The ECNT field wraps, so the result is correct only when fewer than (ecnt_mask + 1) / ecnt_step - 1 samples
 * are lost. Must be called after prev_sample_lost is set.
 *
 * @param[in]  p_ctrl       Pointer to instance control block.
 * @param[in]  gpr0         GPR0 value read for this sample.
 **********************************************************************************************************************/
static void r_gtm_tim_lost_samples_calc (gtm_tim_instance_ctrl_t * p_ctrl, uint32_t gpr0)
{
    /* Use the ECNT latched with this sample in GPR0[31:24], not the TIM_CH_ECNT register value. */
    uint32_t ecnt_now = (gpr0 >> GTM_TIM_GPR_ECNT_POS) & GTM_TIM_MASK_8BIT;
    uint32_t lost     = 0U;
    bool     valid    = false;

    if ((GTM_TIM_ZERO != p_ctrl->ecnt_step) && p_ctrl->ecnt_ref_valid)
    {
        /* ECNT steps since the previous sample. The unsigned subtraction and the mask give the right result also
         * when the ECNT field wrapped once. */
        uint32_t delta = ((ecnt_now >> p_ctrl->ecnt_shift) - (p_ctrl->ecnt_ref >> p_ctrl->ecnt_shift)) &
                         p_ctrl->ecnt_mask;

        /* A difference of 0 or a difference that is not a multiple of ecnt_step cannot be decoded. */
        if ((GTM_TIM_ZERO != delta) && (GTM_TIM_ZERO == (delta % p_ctrl->ecnt_step)))
        {
            lost  = (delta / p_ctrl->ecnt_step) - 1U;
            valid = true;
        }
    }

    /* GPROFL means that at least one sample was overwritten. If ECNT shows no lost sample, the result is not used. */
    if (valid && (GTM_TIM_ZERO == lost) && p_ctrl->last_sample.prev_sample_lost)
    {
        valid = false;
    }

    /* Keep the latched ECNT of this sample as the reference for the next sample. */
    p_ctrl->ecnt_ref       = ecnt_now;
    p_ctrl->ecnt_ref_valid = true;

    /* Store the result. lost_samples is 0 when the result is not valid. */
    p_ctrl->last_sample.lost_samples       = valid ? lost : 0U;
    p_ctrl->last_sample.lost_samples_valid = valid;
}

/*******************************************************************************************************************//**
 * Gets the data type that a GPR0 or GPR1 register holds, from its source selection (EGPRx_SEL, GPRx_SEL).
 *  - EGPRx_SEL = 0: GPRx_SEL 0, 1, 2 select TBU_TS0, TBU_TS1, TBU_TS2. GPRx_SEL 3 selects CNTS for GPR0 and CNT for GPR1.
 *  - EGPRx_SEL = 1: GPRx_SEL 0 selects ECNT and 1 selects INP_VAL. GPRx_SEL 2 and 3 are prohibited.
 *
 * @param[in]  egpr_sel   EGPRx_SEL field of TIM_CH_CTRL.
 * @param[in]  gpr_sel    GPRx_SEL field of TIM_CH_CTRL.
 * @param[in]  sel3_type  Data type for GPRx_SEL = 3 without extension (CNTS for GPR0, CNT for GPR1).
 *
 * @return Data type of the register.
 **********************************************************************************************************************/
static gtm_tim_gpr_data_type_t r_gtm_tim_gpr_data_type_get (uint32_t                egpr_sel,
                                                            uint32_t                gpr_sel,
                                                            gtm_tim_gpr_data_type_t sel3_type)
{
    gtm_tim_gpr_data_type_t data_type;

    if (GTM_TIM_ZERO == egpr_sel)
    {
        /* GPRx_SEL 0, 1 and 2 have the same values as GTM_TIM_GPR_DATA_TYPE_TBU_TS0, _TS1 and _TS2. */
        data_type = (gpr_sel < (uint32_t) GTM_TIM_GPR_DATA_TYPE_CNTS) ? (gtm_tim_gpr_data_type_t) gpr_sel : sel3_type; /* PRQA S 4342 # Advisory R-10.5 */
    }
    else if (GTM_TIM_ZERO == gpr_sel)
    {
        data_type = GTM_TIM_GPR_DATA_TYPE_ECNT;
    }
    else if (GTM_TIM_ONE == gpr_sel)
    {
        data_type = GTM_TIM_GPR_DATA_TYPE_INP_VAL;
    }
    else
    {
        data_type = GTM_TIM_GPR_DATA_TYPE_PROHIBITED;
    }

    return data_type;
}                                      /* End of function r_gtm_tim_gpr_data_type_get */

/*******************************************************************************************************************//**
 * Updates the event counters for the IRQ flags that are being handled.
 * A CNTOFL is also kept in pending_cnt_overflows until the next sample is stored.
 *
 * @param[in]  p_ctrl       Pointer to instance control block.
 * @param[in]  active_irqs  IRQ flags that are being handled.
 **********************************************************************************************************************/
static void r_gtm_tim_events_count (gtm_tim_instance_ctrl_t * p_ctrl, uint32_t active_irqs)
{
    if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_CNTOFL_Msk))
    {
        /* Count the CNTOFL event in the total since the channel was opened. */
        r_gtm_tim_counter_inc(&p_ctrl->cntofl_count);

        /* Keep the CNT overflow until the next sample is stored. It is then added to cnt_overflows of that sample. */
        r_gtm_tim_counter_inc(&p_ctrl->pending_cnt_overflows);
    }

    if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_ECNTOFL_Msk))
    {
        /* Count the ECNTOFL event in the total since the channel was opened. */
        r_gtm_tim_counter_inc(&p_ctrl->ecntofl_count);
    }

    if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_GPROFL_Msk))
    {
        /* Count the GPROFL event in the total since the channel was opened. */
        r_gtm_tim_counter_inc(&p_ctrl->gprofl_count);
    }

    if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_TODET_Msk))
    {
        /* Count the TODET event in the total since the channel was opened. */
        r_gtm_tim_counter_inc(&p_ctrl->todet_count);
    }

    if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_GLITCHDET_Msk))
    {
        /* Count the GLITCHDET event in the total since the channel was opened. */
        r_gtm_tim_counter_inc(&p_ctrl->glitch_count);
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * TIM channel interrupt service routine.
 * Stores the last sample (also when no callback is registered), counts the events, clears the handled IRQ flags and
 * then calls the user callback for each active event type, in this order:
 *  - TIMER_EVENT_INPUT_CAPTURE: NEWVAL
 *  - TIMER_EVENT_ERROR_DETECTION: GPROFL, TODET
 *  - TIMER_EVENT_WARNING_DETECTION: ECNTOFL, CNTOFL, GLITCHDET
 *
 * @param[in]  p_instance_ctrl  Pointer to instance control block.
 **********************************************************************************************************************/
void gtm_tim_int_isr (gtm_tim_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls = p_instance_ctrl->p_tim_channel_cls;

    uint32_t irq_notify = p_tim_channel_cls->TIM_CH_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t irq_en     = p_tim_channel_cls->TIM_CH_IRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t active_irqs = irq_notify & irq_en;
    uint64_t capture     = 0U;

    /* Read and store the sample while NEWVAL is still set. This is done also when no callback is registered, so
     * that R_GTM_TIM_CommonInfoGet can return the last sample. */
    if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_NEWVAL_Msk))
    {
        capture = r_gtm_tim_sample_save(p_instance_ctrl, active_irqs);
    }

    /* Update the event counters for the handled IRQ flags. */
    r_gtm_tim_events_count(p_instance_ctrl, active_irqs);

    /* Clear only the IRQ flags that were read above (write 1 to clear). A flag that is set after the read stays set
     * and is handled by the next interrupt. */
    p_tim_channel_cls->TIM_CH_IRQ_NOTIFY = active_irqs; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Call the callback once per handled event type: INPUT_CAPTURE for NEWVAL, ERROR_DETECTION for GPROFL and TODET,
     * WARNING_DETECTION for ECNTOFL, CNTOFL and GLITCHDET. Only INPUT_CAPTURE passes capture data, others pass 0. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_NEWVAL_Msk))
        {
            r_gtm_tim_call_callback(p_instance_ctrl, TIMER_EVENT_INPUT_CAPTURE, capture);
        }

        if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_ERROR_Msk))
        {
            r_gtm_tim_call_callback(p_instance_ctrl, TIMER_EVENT_ERROR_DETECTION, 0U);
        }

        if (GTM_TIM_ZERO != (active_irqs & GTM_TIM_IRQ_WARN_Msk))
        {
            r_gtm_tim_call_callback(p_instance_ctrl, TIMER_EVENT_WARNING_DETECTION, 0U);
        }
    }

    /* Restore context if RTOS is used */

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Configures the TIM Filter functionality (FLT_EN, FLT_MODE, FLT_CTR, FLT_RE, FLT_FE) for a TIM channel.
 *
 * @param[in]  p_ch             Pointer to the TIM channel register block.
 * @param[in]  p_filter_cfg     Pointer to the TIM filter configuration structure.
 **********************************************************************************************************************/
static void r_gtm_tim_filter_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                        gtm_tim_filter_cfg_t const * const      p_filter_cfg)
{
    /* Enable GTM TIM Filter for Channel n */
    p_ch->TIM_CH_CTRL_b.FLT_EN = (uint8_t) p_filter_cfg->filter_enable;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_filter_cfg->filter_enable != GTM_TIM_FILTER_STATE_ENABLE)
    {
        return;                                                             /* Filter disabled, nothing more to configure */
    }

    /* Select FLT counter clock source */
    p_ch->TIM_CH_CTRL_b.FLT_CNT_FRQ = (uint8_t) p_filter_cfg->counter_freq; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* -------------------- Rising edge (RE) -------------------- */
    switch (p_filter_cfg->rising.filter_mode)
    {
        case GTM_TIM_FILTER_MODE_RISING_IMMEDIATE_EDGE_PROPAGATION:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_RE   = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_RE = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_RE  = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_TIM_FILTER_MODE_RISING_INDIVIDUAL_DEGLITCH_TIME_UPDOWN:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_RE   = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_RE = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_RE  = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_TIM_FILTER_MODE_RISING_INDIVIDUAL_DEGLITCH_TIME_HOLD:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_RE   = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_RE = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_RE  = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_TIM_FILTER_MODE_RISING_INDIVIDUAL_DEGLITCH_TIME_RESET:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_RE   = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_RE = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_RE  = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* -------------------- Falling edge (FE) -------------------- */
    switch (p_filter_cfg->falling.filter_mode)
    {
        case GTM_TIM_FILTER_MODE_FALLING_IMMEDIATE_EDGE_PROPAGATION:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_FE   = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_FE = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_FE  = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_TIM_FILTER_MODE_FALLING_INDIVIDUAL_DEGLITCH_TIME_UPDOWN:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_FE   = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_FE = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_FE  = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_TIM_FILTER_MODE_FALLING_INDIVIDUAL_DEGLITCH_TIME_HOLD:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_FE   = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_FE = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_FE  = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_TIM_FILTER_MODE_FALLING_INDIVIDUAL_DEGLITCH_TIME_RESET:
        {
            p_ch->TIM_CH_CTRL_b.FLT_CTR_FE   = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_ECTRL_b.EFLT_CTR_FE = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch->TIM_CH_CTRL_b.FLT_MODE_FE  = GTM_TIM_ONE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Filter time parameters (range: 0 ~ 16,777,215) */
    p_ch->TIM_CH_FLT_RE = p_filter_cfg->rising.filter_counts;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_FLT_FE = p_filter_cfg->falling.filter_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}                                                              /* End of function r_gtm_tim_filter_configure */

/*******************************************************************************************************************//**
 * Configures the Timeout Detection Unit (TDU) for a TIM channel.
 *
 * @param[in]  p_ch             Pointer to the TIM channel register block.
 * @param[in]  p_tdu_cfg        Pointer to the TDU configuration structure.
 * @param[in]  lut_mode         LUT mode used to select slicing_with_lut or slicing_without_lut branch.
 * @note       This function is applicable to all 7 TIM channel modes. For TBCM, which does not support LUT, the
 *             configuration must use GTM_TIM_LUT_MODE_NOT_USE.
 **********************************************************************************************************************/
static void r_gtm_tim_tdu_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                     gtm_tim_tdu_cfg_t const * const         p_tdu_cfg,
                                     gtm_tim_lut_mode_t                      lut_mode)
{
    if (p_tdu_cfg->tdu_enable != GTM_TIM_TDU_ENABLE)
    {
        p_ch->TIM_CH_CTRL_b.TOCTRL = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        return;
    }

    /* Common TDU setup */
    p_ch->TIM_CH_ECTRL_b.USE_PREV_TDU_IN   = (uint8_t) p_tdu_cfg->use_prev_in;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_CTRL_b.TOCTRL             = (uint8_t) p_tdu_cfg->toctrl;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_TDUV_b.TCS                = (uint8_t) p_tdu_cfg->tcs;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_TDUV_b.TDU_SAME_CNT_CLK   = (uint8_t) p_tdu_cfg->same_cnt_clk;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_TDUV_b.TCS_USE_SAMPLE_EVT = (uint8_t) p_tdu_cfg->use_sample_as_clk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_ECTRL_b.TDU_START         = (uint8_t) p_tdu_cfg->start_sel;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_ECTRL_b.TODET_IRQ_SRC     = (uint8_t) p_tdu_cfg->todet_irq_src;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Slicing configuration based on LUT mode */
    if (GTM_TIM_LUT_MODE_NOT_USE == lut_mode)
    {
        p_ch->TIM_CH_TDUV_b.SLICING = (uint8_t) p_tdu_cfg->slicing_without_lut; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        switch (p_tdu_cfg->slicing_without_lut)
        {
            case GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_SLICE2_1x24BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl01;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_1x16BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl01;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_SLICE2_3x8BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl23;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_2x8BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl23;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }

        /* Slice 2 holds the LUT value (TO_CNT2) when LUT is used, so TOV2 is written only without LUT. */
        p_ch->TIM_CH_TDUV_b.TOV2 = p_tdu_cfg->slice2_compare_value;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_ch->TIM_CH_TDUV_b.SLICING = (uint8_t) p_tdu_cfg->slicing_with_lut; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        switch (p_tdu_cfg->slicing_with_lut)
        {
            case GTM_TIM_SLICING_WITH_LUT_SLICE0_SLICE1_1x16BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl01;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case GTM_TIM_SLICING_WITH_LUT_SLICE0_SLICE1_2x8BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl23;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case GTM_TIM_SLICING_WITH_LUT_2x8BIT:
            {
                p_ch->TIM_CH_ECTRL_b.TDU_STOP   = (uint8_t) p_tdu_cfg->stop_sl23;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ch->TIM_CH_ECTRL_b.TDU_RESYNC = (uint8_t) p_tdu_cfg->resync_sl3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }
    }

    p_ch->TIM_CH_TDUV_b.TOV  = p_tdu_cfg->slice0_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ch->TIM_CH_TDUV_b.TOV1 = p_tdu_cfg->slice1_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}                                                               /* End of function r_gtm_tim_tdu_configure */

/*******************************************************************************************************************//**
 * Configures the AUX_IN source of one TIM channel in CCM_CLS[tim_unit].CCM_TIM_AUX_IN_SRC (SRC_CHx, SEL_OUT_N_CHx).
 *
 * @param[in]  p_ccm            Pointer to the CCM register block.
 * @param[in]  tim_unit         TIM unit number to configure.
 * @param[in]  channel          TIM channel number to configure.
 * @param[in]  aux_in_source    AUX_IN source selection for the specified channel.
 *
 * @note This function is not applicable to TBCM mode, which does not use AUX_IN.
 **********************************************************************************************************************/
static void r_gtm_tim_aux_in_configure (R_GTM0_CCM_Type * const p_ccm,
                                        uint32_t                tim_unit,
                                        uint32_t                channel,
                                        gtm_tim_aux_in_source_t aux_in_source)
{
    uint32_t sel_out_bit = channel + GTM_TIM_SEL_OUT_N_CH_POS;

    /* volatile is needed here because CCM_CLS[tim_unit] is a hardware register */
    volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls = &p_ccm->CCM_CLS[tim_unit];

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Read current CCM_TIM_AUX_IN_SRC value */
    uint32_t reg_tim_aux_in = p_ccm_cls->CCM_TIM_AUX_IN_SRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear SRC_CH[channel] and SEL_OUT_N_CH[channel] bits */
    reg_tim_aux_in &= ~((uint32_t) GTM_TIM_MASK_1BIT << channel);
    reg_tim_aux_in &= ~((uint32_t) GTM_TIM_MASK_1BIT << sel_out_bit);

    /* Set bits according to the selected source */
    switch (aux_in_source)
    {
        case GTM_TIM_AUX_IN_SOURCE_DTM4_OUT0:
        {
            /* SRC_CH = 1, SEL_OUT = 0 */
            reg_tim_aux_in |= ((uint32_t) GTM_TIM_MASK_1BIT << channel);
            break;
        }

        case GTM_TIM_AUX_IN_SOURCE_DTM0_OUT1:
        {
            /* SRC_CH = 0, SEL_OUT = 1 */
            reg_tim_aux_in |= ((uint32_t) GTM_TIM_MASK_1BIT << sel_out_bit);
            break;
        }

        case GTM_TIM_AUX_IN_SOURCE_DTM4_OUT1:
        {
            /* SRC_CH = 1, SEL_OUT = 1 */
            reg_tim_aux_in |= ((uint32_t) GTM_TIM_MASK_1BIT << channel);
            reg_tim_aux_in |= ((uint32_t) GTM_TIM_MASK_1BIT << sel_out_bit);
            break;
        }

        /* GTM_TIM_AUX_IN_SOURCE_DTM0_OUT0: SRC_CH = 0, SEL_OUT = 0 (already cleared) */
        default:
        {
            /* Do nothing. */
            break;
        }
    }

    /* Write back the modified register value */
    p_ccm_cls->CCM_TIM_AUX_IN_SRC = reg_tim_aux_in; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;
}                                                   /* End of function r_gtm_tim_aux_in_configure */

/*******************************************************************************************************************//**
 * Configures the GPR0 register input selection for a TIM channel.
 *
 * @param[in]  p_ch         Pointer to the TIM channel register block.
 * @param[in]  p_chx_cfg    Pointer to the channel configuration structure containing
 *                          extension_gpr0, gpr0, and gpr0_extension fields.
 *
 * @note This function is applicable to all 7 TIM channel modes.
 **********************************************************************************************************************/
static void r_gtm_tim_gpr0_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                      gtm_tim_chx_cfg_t const * const         p_chx_cfg)
{
    /* Extension GPR0 select */
    p_ch->TIM_CH_CTRL_b.EGPR0_SEL = (uint8_t) p_chx_cfg->extension_gpr0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* GPR0 source selection */
    if (GTM_TIM_EXTENSION_GPR0_0 == p_chx_cfg->extension_gpr0)
    {
        p_ch->TIM_CH_CTRL_b.GPR0_SEL = (uint8_t) p_chx_cfg->gpr0;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_ch->TIM_CH_CTRL_b.GPR0_SEL = (uint8_t) p_chx_cfg->gpr0_extension; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}                                                                           /* End of function r_gtm_tim_gpr0_configure */

/*******************************************************************************************************************//**
 * Configures the GPR1 register input selection for a TIM channel.
 *
 * @param[in]  p_ch         Pointer to the TIM channel register block.
 * @param[in]  p_chx_cfg    Pointer to the channel configuration structure containing
 *                          extension_gpr1, gpr1, and gpr1_extension fields.
 *
 * @note Not called for TBCM: in TBCM GPR1 always holds the parallel input data and GPR1_SEL is ignored.
 **********************************************************************************************************************/
static void r_gtm_tim_gpr1_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                      gtm_tim_chx_cfg_t const * const         p_chx_cfg)
{
    /* Extension GPR1 select */
    p_ch->TIM_CH_CTRL_b.EGPR1_SEL = (uint8_t) p_chx_cfg->extension_gpr1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* GPR1 source selection */
    if (GTM_TIM_EXTENSION_GPR1_0 == p_chx_cfg->extension_gpr1)
    {
        p_ch->TIM_CH_CTRL_b.GPR1_SEL = (uint8_t) p_chx_cfg->gpr1;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_ch->TIM_CH_CTRL_b.GPR1_SEL = (uint8_t) p_chx_cfg->gpr1_extension; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}                                                                           /* End of function r_gtm_tim_gpr1_configure */

/*******************************************************************************************************************//**
 * Configures the common advanced settings for a TIM channel.
 *
 * @param[in]  p_ch         Pointer to the TIM channel register block.
 * @param[in]  p_tim_ext    Pointer to the TIM extended configuration structure.
 *
 * @note Called for all 7 modes. CNTS_SEL is not written in TSSM.
 **********************************************************************************************************************/
static void r_gtm_tim_advanced_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                          gtm_tim_extended_cfg_t const * const    p_tim_ext)
{
    /* GPR0 and GPR1 values routed to ARU */
    p_ch->TIM_CH_CTRL_b.ARU_EN = (uint8_t) p_tim_ext->aru_en;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* One-shot mode */
    p_ch->TIM_CH_CTRL_b.OSM = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.one_shot_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_tim_ext->channel_mode != GTM_TIM_SERIAL_SHIFT_MODE)
    {
        /* CNTS register input source */
        p_ch->TIM_CH_CTRL_b.CNTS_SEL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.cnts_source;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* ECNT overflow behavior */
    p_ch->TIM_CH_CTRL_b.FR_ECNT_OFL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.ecnt_ovf_behavior; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TBU_TS0 bits select for GPR0/GPR1 (only when using TIM Unit 0) */
    if ((uint8_t) GTM_TIM_UNIT0 == p_tim_ext->gtm_tim_unit)
    {
        p_ch->TIM_CH_CTRL_b.TBU0_SEL = (uint8_t) p_tim_ext->gtm_tim_chx_cfg.gpr_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}                                                                                       /* End of function r_gtm_tim_advanced_configure */

/*******************************************************************************************************************//**
 * Configures the CMU clock source for a TIM channel.
 *
 * @param[in]  p_ch         Pointer to the TIM channel register block.
 * @param[in]  p_chx_cfg    Pointer to the channel configuration structure containing
 *                          eclk_sel and ccm_clk_res fields.
 *
 * @note This function is applicable to 4 TIM channel modes that use CMU clock source:
 *       TPWM, TPIM, TGPS, TSSM.
 *       Other modes (TIEM, TIPM, TBCM) do not need this configuration.
 **********************************************************************************************************************/
static void r_gtm_tim_clock_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                       gtm_tim_chx_cfg_t const * const         p_chx_cfg)
{
    /* External clock source selection (CMU or TDU) */
    p_ch->TIM_CH_ECTRL_b.ECLK_SEL = (uint8_t) p_chx_cfg->eclk_sel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* CMU clock source select for TIM channel */
    if (GTM_TIM_ECLK_SEL_USE_TDU == p_chx_cfg->eclk_sel)
    {
        /* TDU_SAMPLE_EVT of TDU selected */
        p_ch->TIM_CH_CTRL_b.CLK_SEL = GTM_TIM_CLK_SEL_TDU_SAMPLE_EVT;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_ch->TIM_CH_CTRL_b.CLK_SEL = (uint8_t) p_chx_cfg->ccm_clk_res; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}                                                                       /* End of function r_gtm_tim_clock_configure */

/*******************************************************************************************************************//**
 * Configures the standard external capture (ExtCap) settings for a TIM channel.
 *
 * @param[in]  p_ch           Pointer to the TIM channel register block.
 * @param[in]  p_extcap_cfg   Pointer to the external capture configuration structure.
 *
 * @note This function is applicable to 5 TIM channel modes that use standard ExtCap configuration:
 *       TPWM, TPIM, TIEM, TIPM, TGPS.
 *       TBCM and TSSM modes have specialized ExtCap logic.
 **********************************************************************************************************************/
static void r_gtm_tim_extcap_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                        gtm_tim_extcap_cfg_t const * const      p_extcap_cfg)
{
    if (GTM_TIM_EXTCAP_EN_DISABLED == p_extcap_cfg->extcap_en)
    {
        return;                                                                     /* External capture disabled, nothing to configure */
    }

    /* Enable external capture mode */
    p_ch->TIM_CH_CTRL_b.EXT_CAP_EN = GTM_TIM_ONE;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* External capture triggering source */
    p_ch->TIM_CH_ECTRL_b.EXT_CAP_SRC = (uint8_t) p_extcap_cfg->gtm_tim_ext_cap_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}                                                                                   /* End of function r_gtm_tim_extcap_configure */

/*******************************************************************************************************************//**
 * Configures the input signal level for a TIM channel (ISL + conditional DSL).
 * @param[in]  p_ch         Pointer to the TIM channel register block.
 * @param[in]  p_chx_cfg    Pointer to the channel configuration structure containing
 *                          ignore_signal_level and signal_level_control fields.
 *
 * @note This function is applicable to 4 TIM channel modes: TIEM, TIPM, TBCM, TGPS.
 *       - TPWM/TPIM use DSL directly (no ISL conditional logic).
 *       - TSSM reuses the DSL field for shift_direction with different semantics.
 **********************************************************************************************************************/
static void r_gtm_tim_signal_level_configure (volatile R_GTM0_TIM_CLS_CH_Type * const p_ch,
                                              gtm_tim_chx_cfg_t const * const         p_chx_cfg)
{
    /* Ignore Signal Level */
    p_ch->TIM_CH_CTRL_b.ISL = (uint8_t) p_chx_cfg->ignore_signal_level; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* set only when ISL is configured to use DSL */
    if (GTM_TIM_IGNORE_SIGNAL_LEVEL_USE_DSL == p_chx_cfg->ignore_signal_level)
    {
        p_ch->TIM_CH_CTRL_b.DSL = (uint8_t) p_chx_cfg->signal_level_control; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}                                                                            /* End of function r_gtm_tim_signal_level_configure */

#if (BSP_FEATURE_GTM_MAP_NUMBER_INSTANCE > 0U)

/*******************************************************************************************************************//**
 * Configures the GTM MAP register (TSPP0/TSPP1 trigger and state path processors).
 * @note MAP is connected to TIM0 only. R_GTM_TIM_Open does not check gtm_tim_unit: use map_usage = USED only
 *       for TIM0.
 *
 * @param[in]  p_map_reg    Pointer to the MAP register block.
 * @param[in]  p_map_cfg    Pointer to the MAP configuration structure.
 **********************************************************************************************************************/
static void gtm_tim_map_configure (volatile R_GTM0_MAP_Type * const p_map_reg, gtm_map_cfg_t const * const p_map_cfg)
{
    /* Select Trigger source */
    p_map_reg->MAP_CTRL_b.TSEL = (uint8_t) p_map_cfg->trigger_output_sel;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select State source */
    p_map_reg->MAP_CTRL_b.SSL = (uint8_t) p_map_cfg->state_output_sel;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select TIM_MAP_DATA6 input level selection */
    p_map_reg->MAP_CTRL_b.LSEL = (uint8_t) p_map_cfg->data6_input_sel;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TSPP0 subunit */
    p_map_reg->MAP_CTRL_b.TSPP0_EN  = (uint8_t) p_map_cfg->tspp0_mode;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP0_DLD = (uint8_t) p_map_cfg->tspp0_dir_level_def;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP0_I0V = (uint8_t) p_map_cfg->tspp0_input0_line_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP0_I1V = (uint8_t) p_map_cfg->tspp0_input1_line_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP0_I2V = (uint8_t) p_map_cfg->tspp0_input2_line_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TSPP1 subunit */
    p_map_reg->MAP_CTRL_b.TSPP1_EN  = (uint8_t) p_map_cfg->tspp1_mode;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP1_DLD = (uint8_t) p_map_cfg->tspp1_dir_level_def;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP1_I0V = (uint8_t) p_map_cfg->tspp1_input0_line_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP1_I1V = (uint8_t) p_map_cfg->tspp1_input1_line_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_map_reg->MAP_CTRL_b.TSPP1_I2V = (uint8_t) p_map_cfg->tspp1_input2_line_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}                                                                                  /* End of function gtm_tim_map_configure */

/*******************************************************************************************************************//**
 * Acquires one reference to the shared MAP resource.
 *
 * The first user configures MAP. Later users only add a reference: their MAP configuration is not compared
 * and is ignored, MAP keeps the configuration of the first user.
 *
 * @param[in,out] p_instance_ctrl           Pointer to the TIM instance control block.
 * @param[in]     p_requested_configuration Requested MAP configuration.
 *
 * @retval FSP_SUCCESS      MAP reference acquired.
 **********************************************************************************************************************/
static fsp_err_t gtm_tim_map_acquire (gtm_tim_instance_ctrl_t * const p_instance_ctrl,
                                      gtm_map_cfg_t const * const     p_requested_configuration)
{
    fsp_err_t error = FSP_SUCCESS;

    /* Protect the shared software state and MAP_CTRL access. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    if (!g_gtm_tim_map_shared_state.is_configured)
    {
        /* First MAP user. Configure the hardware before publishing the configured state. */
        gtm_tim_map_configure(p_instance_ctrl->p_map_reg, p_requested_configuration);

        g_gtm_tim_map_shared_state.reference_count = 1U;
        g_gtm_tim_map_shared_state.is_configured   = true;

        p_instance_ctrl->map_acquired = true;
    }
    else
    {
        /*
         * MAP is already configured by the first user. The requested configuration is not compared. Do not
         * write MAP_CTRL again; only add one reference.
         */
        g_gtm_tim_map_shared_state.reference_count++;
        p_instance_ctrl->map_acquired = true;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return error;
}

/*******************************************************************************************************************//**
 * Releases one reference to the shared MAP resource.
 *
 * MAP_CTRL is restored to its reset value only when the last MAP user
 * releases the resource.
 *
 * @param[in,out] p_instance_ctrl  Pointer to the TIM instance control block.
 **********************************************************************************************************************/
static void gtm_tim_map_release (gtm_tim_instance_ctrl_t * const p_instance_ctrl)
{
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    if (p_instance_ctrl->map_acquired)
    {
        if (g_gtm_tim_map_shared_state.reference_count > 0U)
        {
            g_gtm_tim_map_shared_state.reference_count--;
        }

        p_instance_ctrl->map_acquired = false;

        if (0U == g_gtm_tim_map_shared_state.reference_count)
        {
            /*
             * No remaining MAP users. Restore MAP_CTRL to its
             * hardware/GTM reset configuration.
             */
            p_instance_ctrl->p_map_reg->MAP_CTRL = GTM_TIM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            g_gtm_tim_map_shared_state.is_configured = false;
        }
    }

    FSP_CRITICAL_SECTION_EXIT;
}

#endif
