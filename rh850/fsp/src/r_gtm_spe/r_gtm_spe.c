/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_spe.h"                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_SPE_OPEN                (0x53504500U)
#define SPE_CLOSE                   (0U)
#define SPE_OUT_PAT_COUNT           (8u)
#define GTM_SPE_IRQ_VALID_MASK      (0x1FU)
#define GTM_SPE_FORCINT_DISABLED    (0U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_gtm_spe_common_open(gtm_spe_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static void r_gtm_spe_call_callback(gtm_spe_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture);
void        gtm_spe_int_isr(gtm_spe_instance_ctrl_t * p_instance_ctrl); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_spe_isr_context[GTM_SPE_ISR_MAX_ENTRIES];

/** GTM Implementation of General Timer Driver  */
const timer_api_t g_timer_on_gtm_spe =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_SPE_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_GTM_SPE_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_GTM_SPE_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_GTM_SPE_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_GTM_SPE_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_GTM_SPE_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_GTM_SPE_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_GTM_SPE_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_GTM_SPE_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_GTM_SPE_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_GTM_SPE_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_GTM_SPE_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_GTM_SPE_Close,           /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_SPE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM SPE module instance. Implements @ref timer_api_t::open.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_cfg                        Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                      SPE module is initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open.
 **********************************************************************************************************************/

fsp_err_t R_GTM_SPE_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_SPE_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    gtm_spe_extended_cfg_t const * p_ext = (gtm_spe_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((uint32_t) p_ext->unit < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE, FSP_ERR_INVALID_ARGUMENT);
#else
    gtm_spe_extended_cfg_t const * p_ext = (gtm_spe_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif
    uint8_t id_isr_context = (0U);

    /* Initializes control structure */
    r_gtm_spe_common_open(p_instance_ctrl, p_cfg);
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* Select Input for TIM*/
    p_spe_cls->SPE_CTRL_STAT_b.TIM_SEL = (uint32_t) (p_ext->tim_sel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select & configure input trigger */
    if (p_ext->trigger < GTM_SPE_TOM_CH6_TRIG_CCU1)
    {
        p_spe_cls->SPE_CTRL_STAT_b.ETRIG_SEL = (0U);                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_spe_cls->SPE_CTRL_STAT_b.TRIG_SEL  = (uint32_t) (p_ext->trigger); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (p_ext->trigger > GTM_SPE_TOM_CH2_TRIG_CCU1)
    {
        p_spe_cls->SPE_CTRL_STAT_b.ETRIG_SEL = 1u;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_spe_cls->SPE_CTRL_STAT_b.TRIG_SEL  = (uint32_t) (p_ext->trigger); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* No operation required. */
    }

    /* SPE control command*/
    p_spe_cls->SPE_CMD_b.SPE_CTRL_CMD = (uint32_t) (p_ext->ctrl_cmd);                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set input Revolution Counter */
    p_spe_cls->SPE_REV_CMP = p_ext->compare_value;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable GTM SPE enable input */
    p_spe_cls->SPE_CTRL_STAT_b.SIE0 = (uint32_t) (p_ext->tim_input_control_chx);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT_b.SIE1 = (uint32_t) (p_ext->tim_input_control_chy);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT_b.SIE2 = (uint32_t) (p_ext->tim_input_control_chz);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set input pattern */
    p_spe_cls->SPE_PAT_b.IP0_PAT = (uint32_t) (p_ext->Input_Pattern_0);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP1_PAT = (uint32_t) (p_ext->Input_Pattern_1);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP2_PAT = (uint32_t) (p_ext->Input_Pattern_2);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP3_PAT = (uint32_t) (p_ext->Input_Pattern_3);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP4_PAT = (uint32_t) (p_ext->Input_Pattern_4);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP5_PAT = (uint32_t) (p_ext->Input_Pattern_5);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP6_PAT = (uint32_t) (p_ext->Input_Pattern_6);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP7_PAT = (uint32_t) (p_ext->Input_Pattern_7);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set valid for each patterns*/
    p_spe_cls->SPE_PAT_b.IP0_VAL = (uint32_t) (p_ext->Input_Pattern_0_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP1_VAL = (uint32_t) (p_ext->Input_Pattern_1_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP2_VAL = (uint32_t) (p_ext->Input_Pattern_2_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP3_VAL = (uint32_t) (p_ext->Input_Pattern_3_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP4_VAL = (uint32_t) (p_ext->Input_Pattern_4_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP5_VAL = (uint32_t) (p_ext->Input_Pattern_5_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP6_VAL = (uint32_t) (p_ext->Input_Pattern_6_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_PAT_b.IP7_VAL = (uint32_t) (p_ext->Input_Pattern_7_Status);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    // Set value of output pattern 0 for TOM channels
    p_spe_cls->SPE_OUT_PAT[0] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_0) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_0) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_0) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_0) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_0) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_0) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_0) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_0) << 14U);

    // Set value of output pattern 1 for TOM channels
    p_spe_cls->SPE_OUT_PAT[1] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_1) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_1) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_1) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_1) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_1) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_1) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_1) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_1) << 14U);

    // Set value of output pattern 2 for TOM channels
    p_spe_cls->SPE_OUT_PAT[2] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_2) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_2) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_2) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_2) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_2) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_2) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_2) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_2) << 14U);

    // Set value of output pattern 3 for TOM channels
    p_spe_cls->SPE_OUT_PAT[3] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_3) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_3) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_3) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_3) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_3) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_3) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_3) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_3) << 14U);

    // Set value of output pattern 4 for TOM channels
    p_spe_cls->SPE_OUT_PAT[4] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_4) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_4) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_4) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_4) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_4) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_4) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_4) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_4) << 14U);

    // Set value of output pattern 5 for TOM channels
    p_spe_cls->SPE_OUT_PAT[5] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_5) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_5) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_5) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_5) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_5) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_5) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_5) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_5) << 14U);

    // Set value of output pattern 6 for TOM channels
    p_spe_cls->SPE_OUT_PAT[6] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_6) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_6) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_6) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_6) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_6) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_6) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_6) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_6) << 14U);

    // Set value of output pattern 7 for TOM channels
    p_spe_cls->SPE_OUT_PAT[7] = (uint32_t) (p_ext->Tom_channel_0_Output_Pattern_7) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((uint32_t) (p_ext->Tom_channel_1_Output_Pattern_7) << 2U) |
                                ((uint32_t) (p_ext->Tom_channel_2_Output_Pattern_7) << 4U) |
                                ((uint32_t) (p_ext->Tom_channel_3_Output_Pattern_7) << 6U) |
                                ((uint32_t) (p_ext->Tom_channel_4_Output_Pattern_7) << 8U) |
                                ((uint32_t) (p_ext->Tom_channel_5_Output_Pattern_7) << 10U) |
                                ((uint32_t) (p_ext->Tom_channel_6_Output_Pattern_7) << 12U) |
                                ((uint32_t) (p_ext->Tom_channel_7_Output_Pattern_7) << 14U);

    /* Setup value for Actual Pattern and Previous Pattern */
    p_spe_cls->SPE_CTRL_STAT_b.PIP          = p_ext->Initial_value_PIP;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT_b.AIP          = p_ext->Initial_value_AIP;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT_b.SPE_PAT_PTR  = p_ext->Initial_value_SPE_PAT_PTR;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT2_b.SPE_PAT_PTR = p_ext->Initial_value_SPE_PAT_PTR_BWD;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting GTM SPE set enable interrupt */
    p_spe_cls->SPE_IRQ_EN_b.SPE_NIPD_IRQ_EN = (uint32_t) (p_ext->npid_interrupt);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_IRQ_EN_b.SPE_DCHG_IRQ_EN = (uint32_t) (p_ext->dchg_interrupt);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_IRQ_EN_b.SPE_PERR_IRQ_EN = (uint32_t) (p_ext->perr_interrupt);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_IRQ_EN_b.SPE_BIS_IRQ_EN  = (uint32_t) (p_ext->bis_interrupt);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_IRQ_EN_b.SPE_RCMP_IRQ_EN = (uint32_t) (p_ext->rcmp_interrupt);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting GTM SPE set enable error interrupt */
    p_spe_cls->SPE_EIRQ_EN_b.SPE_NIPD_EIRQ_EN = (uint32_t) (p_ext->npid_err_interrupt); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_EIRQ_EN_b.SPE_DCHG_EIRQ_EN = (uint32_t) (p_ext->dchg_err_interrupt); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_EIRQ_EN_b.SPE_PERR_EIRQ_EN = (uint32_t) (p_ext->perr_err_interrupt); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_EIRQ_EN_b.SPE_BIS_EIRQ_EN  = (uint32_t) (p_ext->bis_err_interrupt);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_EIRQ_EN_b.SPE_RCMP_EIRQ_EN = (uint32_t) (p_ext->rcmp_err_interrupt); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting Enable Fast shutoff feature*/
    p_spe_cls->SPE_CTRL_STAT_b.FSOM = (uint32_t) (p_ext->fast_shutoff_control);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting level for Fast shutoff feature of TOM channel 0*/
    p_spe_cls->SPE_CTRL_STAT_b.FSOL = (uint32_t) (p_ext->fast_shutoff_level_ch0) |      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch1) << 1U) |
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch2) << 2U) |
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch3) << 3U) |
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch4) << 4U) |
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch5) << 5U) |
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch6) << 6U) |
                                      ((uint32_t) (p_ext->fast_shutoff_level_ch7) << 7U);

    /* Setting Interrupt mode */
    p_spe_cls->SPE_IRQ_MODE_b.IRQ_MODE = (uint32_t) (p_ext->interrupt_mode); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* SPE update trigger */
    p_spe_cls->SPE_CMD_b.SPE_UPD_TRIG = (uint32_t) (p_ext->update_trigger);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set callback and context pointers */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    p_instance_ctrl->open = GTM_SPE_OPEN;

    /* Save current control instance block to be used in interrupt service routines. */
    id_isr_context = (uint8_t) (p_ext->unit);
    gp_gtm_spe_isr_context[id_isr_context] = p_instance_ctrl;

    /* All done.  */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Compare the revolution counter with the compare value.
 * Implements @ref timer_api_t::compareMatchSet.
 *
 * @retval FSP_SUCCESS                      Compare match value is set successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                     uint32_t const              compare_match_value,
                                     timer_compare_match_t const match_channel)
{
    FSP_PARAMETER_NOT_USED(match_channel);

    /* Get pointer to instance control structure */
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(SPE_IS_VALID_COMPARE_VALUE(compare_match_value), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */
#endif

    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* Set Revolution counter compare value */
    p_spe_cls->SPE_REV_CMP = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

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
fsp_err_t R_GTM_SPE_CallbackSet (timer_ctrl_t * const          p_ctrl,              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 void (                      * p_callback)(timer_callback_args_t * p_args),
                                 void * const                  p_context,           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 timer_callback_args_t * const p_callback_memory)
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disable interrupt, SPE submodule, and clear open flag.
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Timer closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Close (timer_ctrl_t * const p_ctrl)                             /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t id_isr_context = (0U);

#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_spe_extended_cfg_t const * p_ext     = (gtm_spe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* Reset control status register */
    p_spe_cls->SPE_CTRL_STAT = (uint32_t) (0U);                                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset control status register 2*/
    p_spe_cls->SPE_CTRL_STAT2 = (uint32_t) (0U);                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset SPE Input Pattern Definition register */
    p_spe_cls->SPE_PAT = (uint32_t) (0U);                                                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset SPE Output definition register */
    for (uint32_t i = 0U; i < SPE_OUT_PAT_COUNT; i++)
    {
        p_spe_cls->SPE_OUT_PAT[i] = (uint32_t) (0U);      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Reset SPE Output Control register */
    p_spe_cls->SPE_OUT_CTRL = (uint32_t) (0U);            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset SPE Input Revolution Counter */
    p_spe_cls->SPE_REV_CNT = (uint32_t) (0U);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* SPE Revolution Counter Compare Value */
    p_spe_cls->SPE_REV_CMP = (uint32_t) (0U);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable GTM SPE interrupt and SPE error interrupt */
    p_spe_cls->SPE_IRQ_EN  = (uint32_t) (0U);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_EIRQ_EN = (uint32_t) (0U);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable interrupt configuration for SPE. */
    p_spe_cls->SPE_IRQ_MODE_b.IRQ_MODE = (uint32_t) (0U); /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear open flag. */
    p_instance_ctrl->open = SPE_CLOSE;

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = (uint8_t) (p_ext->unit);
    gp_gtm_spe_isr_context[id_isr_context] = NULL;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enable Sensor Pattern Evaluation SPE module.
 * Implements @ref timer_api_t::enable.
 *
 * @retval FSP_SUCCESS                 The SPE submodule is enabled.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Enable (timer_ctrl_t * const p_ctrl)                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* Enable SPE module */
    p_spe_cls->SPE_CTRL_STAT_b.EN = (1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disable Sensor Pattern Evaluation SPE module.
 * Implements   @ref timer_api_t::disable.
 *
 * @retval FSP_SUCCESS                 The SPE submodule is enabled.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Disable (timer_ctrl_t * const p_ctrl)                           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* Disable GTM SPE enable input */
    p_spe_cls->SPE_CTRL_STAT_b.EN = (0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Clear SPE interrupt notify bit.
 *
 * @retval FSP_SUCCESS                 Clear interrut notify bit.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Clear (timer_ctrl_t * const p_ctrl, gtm_spe_intr_type_t spe_intr) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((uint32_t) spe_intr <= (uint32_t) GTM_SPE_IRQ_INT_RCMP, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Clear GTM_SPE interrupt */
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;
    uint32_t spe_irq_notify = p_spe_cls->SPE_IRQ_NOTIFY;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear interrupt flag */
    p_spe_cls->SPE_IRQ_NOTIFY = ((uint32_t) 1U << (uint32_t) (spe_intr)) & spe_irq_notify; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Trigger GTM-SPE interrupt by software.
 *
 * @retval FSP_SUCCESS                 Trigger interrupt by software.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_GeneratePseudoIntr (timer_ctrl_t * const p_ctrl, gtm_spe_intr_type_t intr_source) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((uint32_t) intr_source <= (uint32_t) GTM_SPE_IRQ_INT_RCMP, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Generate Pseudo GTM interrupt */
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    uint32_t old_rf_prot;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    old_rf_prot = R_GTM0->GTM0_CTRL_b.RF_PROT;                                /* PRQA S 0306 # Advisory R-11.4 */

    /* Write-protection of gtm registers disabled. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = GTM_SPE_FORCINT_DISABLED;                   /* PRQA S 0662, 0306 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-11.4 */

    /* Trigger interrupt use software. */
    p_spe_cls->SPE_IRQ_FORCINT = ((uint32_t) 1U << (uint32_t) (intr_source)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write-protection of gtm registers enable. */
    R_GTM0->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                /* PRQA S 0662, 0306 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-11.4 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current status and counter value.
 * Implements   @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;                 /* PRQA S 3678 # Advisory R-8.13 */

    /* Return the status. */
    uint32_t operation_status = p_spe_cls->SPE_CTRL_STAT_b.EN;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->state   = (operation_status == 1U ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED); /* PRQA S 3396 # Advisory R-12.1 */
    p_status->counter = p_spe_cls->SPE_REV_CNT;                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::infoGet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Get current configuration settings.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_CommonInfoGet (timer_ctrl_t * const p_ctrl, gtm_spe_info_t * const p_info) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Get fast shut off level info */
    p_info->fsol_temp = p_spe_cls->SPE_CTRL_STAT_b.FSOL;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get input for TIM*/
    p_info->tim_sel = p_spe_cls->SPE_CTRL_STAT_b.TIM_SEL;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get select & configure input trigger info */
    p_info->etrig_sel = p_spe_cls->SPE_CTRL_STAT_b.ETRIG_SEL;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->trig_sel  = p_spe_cls->SPE_CTRL_STAT_b.TRIG_SEL;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get select & configure pattern for TOM output signals info */
    p_info->ctrl_cmd = p_spe_cls->SPE_CMD_b.SPE_CTRL_CMD;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get rev compare info */
    p_info->rev_compare = p_spe_cls->SPE_REV_CMP;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get enable interrupt & interrupt mode */
    p_info->irq_en  = p_spe_cls->SPE_IRQ_EN;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->eirq_en = p_spe_cls->SPE_EIRQ_EN;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get infor new input pattern */
    p_info->new_input_pattern = p_spe_cls->SPE_CTRL_STAT_b.NIP;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get infor actual input pattern */
    p_info->actual_input_pattern = p_spe_cls->SPE_CTRL_STAT_b.AIP;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get infor previous input pattern */
    p_info->previous_input_pattern = p_spe_cls->SPE_CTRL_STAT_b.PIP;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get infor Rotation direction */
    p_info->actual_direction = p_spe_cls->SPE_CTRL_STAT_b.ADIR;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get infor Previous rotation direction */
    p_info->previous_direction = p_spe_cls->SPE_CTRL_STAT_b.PDIR;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Pattern selectors for the TOM output signals */
    p_info->forward_pattern  = p_spe_cls->SPE_CTRL_STAT_b.SPE_PAT_PTR;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->backward_pattern = p_spe_cls->SPE_CTRL_STAT2_b.SPE_PAT_PTR;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset the revolution counter to zero.
 * Implements   @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Reset (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    volatile R_GTM0_SPE_CLS_Type * p_spe_cls;
    uint32_t enable;

    FSP_CRITICAL_SECTION_DEFINE;

    /* Initialize a pointer value to the SPE CLS register */
    p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    FSP_CRITICAL_SECTION_ENTER;

    /* Save the current SPE enable state */
    enable = p_spe_cls->SPE_CTRL_STAT_b.EN;

    /* Disable SPE operation so that the revolution counter can be written */
    p_spe_cls->SPE_CTRL_STAT_b.EN = (0U);

    /* Clear the revolution counter value (compare value is intentionally preserved) */
    p_spe_cls->SPE_REV_CNT = (0U);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore the previous SPE enable state */
    p_spe_cls->SPE_CTRL_STAT_b.EN = enable;

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::periodSet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::start is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Start (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::stop is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Stop (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_SPE_DutyCycleSet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Control direction for motor control.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Control_Command (timer_ctrl_t * const p_ctrl, gtm_spe_ctrl_cmd_t spe_ctrl_cmd) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;                /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* SPE control command */
    p_spe_cls->SPE_CMD_b.SPE_CTRL_CMD = (uint32_t) (spe_ctrl_cmd); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Trigger update data for SPE_OUT_CTRL.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Trigger_Update (timer_ctrl_t * const p_ctrl, gtm_spe_update_trigger_t spe_update_trigger) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;                           /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* SPE update trigger */
    p_spe_cls->SPE_CMD_b.SPE_UPD_TRIG = (uint32_t) (spe_update_trigger); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Setting for pattern init.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_SPE_Pattern_Init_Update (timer_ctrl_t * const p_ctrl, /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
                                         uint32_t             Initial_value_AIP,
                                         uint32_t             Initial_value_PIP,
                                         uint32_t             Initial_value_SPE_PAT_PTR,
                                         uint32_t             Initial_value_SPE_PAT_PTR_BWD)
{
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if GTM_SPE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_SPE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    /* Setting for pattern init */
    p_spe_cls->SPE_CTRL_STAT_b.PIP          = Initial_value_PIP;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT_b.AIP          = Initial_value_AIP;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT_b.SPE_PAT_PTR  = Initial_value_SPE_PAT_PTR;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_spe_cls->SPE_CTRL_STAT2_b.SPE_PAT_PTR = Initial_value_SPE_PAT_PTR_BWD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/** @} (end addtogroup GTM_SPE) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_SPE)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_gtm_spe_common_open (gtm_spe_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Save pointer to extended configuration structure. */
    gtm_spe_extended_cfg_t const * p_extend = (gtm_spe_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Set base address of GTM SPE module */
    uint32_t base_address_spe_n;

    /* Set Base address of GTM SPE module */
    base_address_spe_n = R_GTM0_SPE_BASE + (0x20000U * (uint32_t) (p_extend->unit)) - 0x4C00U;

    /* Set Base address of GTM SPE module instance*/
    p_instance_ctrl->p_spe_cls_reg = (R_GTM0_SPE_CLS_Type *) base_address_spe_n; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to SPE instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_gtm_spe_call_callback (gtm_spe_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Get pointer to instance control block */
    gtm_spe_instance_ctrl_t * p_instance_ctrl = (gtm_spe_instance_ctrl_t *) p_ctrl;                           /* PRQA S 3678 # Advisory R-8.13 */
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

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
void gtm_spe_int_isr (gtm_spe_instance_ctrl_t * p_instance_ctrl)                        /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    volatile R_GTM0_SPE_CLS_Type * p_spe_cls = p_instance_ctrl->p_spe_cls_reg;

    uint32_t const spe_irq_notify = p_spe_cls->SPE_IRQ_NOTIFY & GTM_SPE_IRQ_VALID_MASK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t const spe_irq_en     = p_spe_cls->SPE_IRQ_EN & GTM_SPE_IRQ_VALID_MASK;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t const spe_eirq_en    = p_spe_cls->SPE_EIRQ_EN & GTM_SPE_IRQ_VALID_MASK;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0U != (spe_irq_notify & spe_irq_en))
    {
        /* Write-1-to-clear only the sources that were actually read as pending on this channel. */
        p_spe_cls->SPE_IRQ_NOTIFY = spe_irq_notify; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            /* Report the source channel and the pending NIPD/DCHG/PERR/BIS/RCMP bits to the application. */
            r_gtm_spe_call_callback(p_instance_ctrl, TIMER_EVENT_CYCLE_END, spe_irq_notify);
        }
    }
    else if (0U != (spe_irq_notify & spe_eirq_en))  /* PRQA S 2004 # DP_MSR_R-15.7_UC1 */
    {
        /* Write-1-to-clear only the sources that were actually read as pending on this channel. */
        p_spe_cls->SPE_IRQ_NOTIFY = spe_irq_notify; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            /* Report the source channel and the pending NIPD/DCHG/PERR/BIS/RCMP bits to the application. */
            r_gtm_spe_call_callback(p_instance_ctrl, TIMER_EVENT_CYCLE_END, spe_irq_notify);
        }
    }
    else
    {
        /* No enabled normal or error FIFO interrupt source is pending. */
    }
}
