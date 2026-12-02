/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_dpll.h"                /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_DPLL_OPEN    (0x44504C4CU)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void     gtm_dpll_common_open(gtm_dpll_instance_ctrl_t * const p_instance_ctrl);
static void     r_gtm_dpll_subpulse_configure_smc0_normal(gtm_dpll_instance_ctrl_t * p_ctrl);
static void     r_gtm_dpll_subpulse_configure_smc0_emergency(gtm_dpll_instance_ctrl_t * p_ctrl);
static void     r_gtm_dpll_subpulse_configure_smc1_dual(gtm_dpll_instance_ctrl_t * p_ctrl);
static uint32_t r_gtm_dpll_calculate_past_values(gtm_dpll_ram_region_t region,
                                                 uint16_t              nute_or_nuse,
                                                 uint16_t              vtn_or_vsn);

/* ISR */
void dpll_int_isr(gtm_dpll_instance_ctrl_t * p_instance_ctrl); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_dpll_isr_context[GTM_DPLL_ISR_MAX_ENTRIES]; /* PRQA S 1504 # Advisory R-8.7 */

const timer_api_t g_timer_on_gtm_dpll =                   /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_DPLL_Open,                   /* PRQA S 3635 ++ # Advisory R-17.12 */
    .start           = R_GTM_DPLL_Start,
    .stop            = R_GTM_DPLL_Stop,
    .reset           = R_GTM_DPLL_Reset,
    .enable          = R_GTM_DPLL_Enable,
    .disable         = R_GTM_DPLL_Disable,
    .periodSet       = R_GTM_DPLL_PeriodSet,
    .dutyCycleSet    = R_GTM_DPLL_DutyCycleSet,
    .infoGet         = R_GTM_DPLL_InfoGet,
    .statusGet       = R_GTM_DPLL_StatusGet,
    .callbackSet     = R_GTM_DPLL_CallbackSet,
    .compareMatchSet = R_GTM_DPLL_CompareMatchSet,
    .close           = R_GTM_DPLL_Close /* PRQA S 3635 -- */
};

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @brief  Open and configure DPLL module. Implements @ref timer_api_t::open.
 *
 * Sequence per AN011 [4] and HW spec [6]:
 *  1. Wait for RAM initialization to complete (DPLL_RAM_INI = 0)
 *  2. Configure subpulse mode (SMC0_NORMAL / SMC0_EMERGENCY / SMC1_DUAL)
 *  3. Set IRQ mode and enable/error interrupt bits
 *
 * NOTE: Profile RAM (RAM2c / RAM1c3) must be written by the user AFTER Open
 *       and BEFORE calling Enable, using direct pointer access or
 *       R_GTM_DPLL_SetPointer() for synchronization.
 *
 * @retval FSP_SUCCESS                 Initialization successful.
 * @retval FSP_ERR_ASSERTION           Required pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        Module already opened.
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

fsp_err_t R_GTM_DPLL_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    uint32_t id_isr_context = (0U);

    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;
    gtm_dpll_common_open(p_instance_ctrl);

    gtm_dpll_extended_cfg_t const * p_ext  = (gtm_dpll_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_GTM0_DPLL_Type              * p_dpll = p_instance_ctrl->p_dpll_reg;

    /* ----------------------------------------------------------------
     * Step 1: Wait for RAM initialization [4]
     * DPLL_RAM_INI must be 0 before any RAM access
     * ---------------------------------------------------------------- */
    uint32_t timeout = GTM_DPLL_RAM_INIT_TIMEOUT;
    while (0U != p_dpll->DPLL_RAM_INI) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (0U == timeout)
        {
            return FSP_ERR_TIMEOUT;
        }

        timeout--;
    }

    /* ----------------------------------------------------------------
     * Step 2: Configure subpulse mode
     * COA bit (correction strategy) applies to all modes [4]
     * ---------------------------------------------------------------- */
    if (GTM_DPLL_SUBPULSE_CORRECTION_STRATEGY_ASAP == p_ext->gtm_dpll_subpulse_cfg.correction_strategy)
    {
        p_dpll->DPLL_CTRL_1_b.COA = 0U; /* Missing pulses sent immediately at CMU_CLK0 [4] */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.COA = 1U; /* Distribute missing pulses over next increment */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    uint32_t value = (uint32_t) R_GTM0_DPLL_DPLL_CTRL_12_WSUBINC_MUX_SEL_Msk;

    /* Optional: mux SUB_INC2 output to SUB_INC1 path (DPLL_CTRL_12) [6] */
    if (p_ext->gtm_dpll_subpulse_cfg.mux_subinc2_to_subinc1)
    {
        value |= DPLL_CTRL_12_SUBINC_MUX_SEL_Msk;
    }

    p_dpll->DPLL_CTRL_12 = value;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Automatic end mode (DMO=0) per AN011 [4] */
    if (p_ext->gtm_dpll_subpulse_cfg.automatic_end_mode)
    {
        p_dpll->DPLL_CTRL_1_b.DMO = 0U; /* automatic end mode */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.DMO = 1U; /* Continue mode */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    gtm_dpll_subpulse_mode_t const mode = p_ext->gtm_dpll_subpulse_cfg.mode;

    if (GTM_DPLL_SUBPULSE_MODE_SMC0_NORMAL == mode)
    {
        r_gtm_dpll_subpulse_configure_smc0_normal(p_instance_ctrl);
    }
    else if (GTM_DPLL_SUBPULSE_MODE_SMC0_EMERGENCY == mode)
    {
        r_gtm_dpll_subpulse_configure_smc0_emergency(p_instance_ctrl);
    }
    else
    {
        r_gtm_dpll_subpulse_configure_smc1_dual(p_instance_ctrl);
    }

    /* ----------------------------------------------------------------
     * Step 3: Configure IRQ mode and enable bits
     * ---------------------------------------------------------------- */
    p_dpll->DPLL_IRQ_MODE = (uint32_t) p_ext->gtm_dpll_intr_type; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t dpll_irq_en  = 0U;
    uint32_t dpll_eirq_en = 0U;
    for (uint32_t intr_num = 0U; intr_num < GTM_DPLL_INTR_NUMBER; intr_num++)
    {
        if (GTM_DPLL_DISABLE != p_ext->gtm_dpll_intf_en[intr_num])
        {
            dpll_irq_en |= (1UL << intr_num);
        }

        if (GTM_DPLL_DISABLE != p_ext->gtm_dpll_eintf_en[intr_num])
        {
            dpll_eirq_en |= (1UL << intr_num);
        }
    }

    p_dpll->DPLL_IRQ_EN  = dpll_irq_en;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_EIRQ_EN = dpll_eirq_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Store callback */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    p_instance_ctrl->open = GTM_DPLL_OPEN;

    /* Save current control instance block to be used in interrupt service routines. */
    id_isr_context = p_ext->gtm_dpll_unit;
    gp_gtm_dpll_isr_context[id_isr_context] = p_instance_ctrl;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Enable DPLL (set DEN=1, TEN/SEN based on mode).
 *         Implements @ref timer_api_t::enable.
 *
 * Per AN011 [4]: DPLL_CTRL_1 must be written in two steps:
 *   Step 1 (before DEN=1): Configure write-protected bits (TSL, SYN_NT, etc.)
 *   Step 2 (DEN=1):        Enable DPLL
 *
 * @retval FSP_SUCCESS      DPLL enabled.
 * @retval FSP_ERR_NOT_OPEN Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Enable (timer_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_dpll_extended_cfg_t const * p_ext  = (gtm_dpll_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_GTM0_DPLL_Type              * p_dpll = p_instance_ctrl->p_dpll_reg;

    gtm_dpll_subpulse_mode_t const mode = p_ext->gtm_dpll_subpulse_cfg.mode;

    /* Enable the DPLL after input selection has been configured. */
    p_dpll->DPLL_CTRL_1_b.DEN = 1U;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_DPLL_SUBPULSE_MODE_SMC0_NORMAL == mode)
    {
        p_dpll->DPLL_CTRL_0_b.SEN = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_CTRL_0_b.TEN = 1U; /* TRIGGER stream enable */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (GTM_DPLL_SUBPULSE_MODE_SMC0_EMERGENCY == mode)
    {
        p_dpll->DPLL_CTRL_0_b.TEN = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_CTRL_0_b.SEN = 1U; /* STATE stream enable */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                /*  GTM_DPLL_SUBPULSE_MODE_SMC1_DUAL */
    {
        p_dpll->DPLL_CTRL_0_b.TEN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_CTRL_0_b.SEN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Disable DPLL (clear DEN, TEN, SEN).
 *         Implements @ref timer_api_t::disable.
 *
 * Per spec [6]: Disabling DPLL stops calculations and resets DPLL_STATUS.
 *
 * @retval FSP_SUCCESS      DPLL disabled.
 * @retval FSP_ERR_NOT_OPEN Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Disable (timer_ctrl_t * const p_ctrl)                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    p_dpll->DPLL_CTRL_1_b.DEN = 0U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.TEN = 0U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.SEN = 0U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Start SUB_INC generation (set SGE1 and/or SGE2).
 *         Implements @ref timer_api_t::start.
 *
 * Per AN011 [4]: SGE1 is set AFTER gap detection and APT_2C synchronization.
 * User must call R_GTM_DPLL_SetPointer() first, then R_GTM_DPLL_Start().
 *
 * @retval FSP_SUCCESS      SUB_INC generation started.
 * @retval FSP_ERR_NOT_OPEN Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Start (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_dpll_extended_cfg_t const * p_ext  = (gtm_dpll_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_GTM0_DPLL_Type              * p_dpll = p_instance_ctrl->p_dpll_reg;

    gtm_dpll_subpulse_mode_t const mode = p_ext->gtm_dpll_subpulse_cfg.mode;
    if (GTM_DPLL_SUBPULSE_MODE_SMC0_NORMAL == mode)
    {
        p_dpll->DPLL_CTRL_1_b.SGE1 = 1U; /* Enable SUB_INC1/SUB_INC1C [4] */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_CTRL_1_b.SGE2 = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (GTM_DPLL_SUBPULSE_MODE_SMC0_EMERGENCY == mode)
    {
        p_dpll->DPLL_CTRL_1_b.SGE1 = 1U; /* SUB_INC1 from STATE in emergency mode */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_CTRL_1_b.SGE2 = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.SGE1 = 1U; /* SUB_INC1 from TRIGGER [5] */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_CTRL_1_b.SGE2 = 1U; /* SUB_INC2 from STATE [5] */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Stop SUB_INC generation (clear SGE1 and/or SGE2).
 *         Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS      SUB_INC generation stopped.
 * @retval FSP_ERR_NOT_OPEN Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Stop (timer_ctrl_t * const p_ctrl)                               /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    p_dpll->DPLL_CTRL_1 &= ~(DPLL_CTRL_1_SGE1_Msk | DPLL_CTRL_1_SGE2_Msk); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Software reset of DPLL registers.
 *         Implements @ref timer_api_t::reset.
 *
 * Per spec : SWR bit resets all DPLL registers when DEN=0.
 * DPLL must be disabled before calling this function.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_IN_USE              DPLL is currently enabled, cannot perform software reset
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Reset (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    /* SWR only works when DEN=0 [6] */
    if (1U == p_dpll->DPLL_CTRL_1_b.DEN) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_IN_USE;
    }

    p_dpll->DPLL_CTRL_1_b.SWR = 1U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Close DPLL module, disable all interrupts.
 *         Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS      Module closed.
 * @retval FSP_ERR_NOT_OPEN Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Close (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    uint32_t id_isr_context = (0U);

    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gtm_dpll_extended_cfg_t const * p_ext = (gtm_dpll_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    /* Clear SGE1 and SGE2 */
    p_dpll->DPLL_CTRL_1 &= ~(DPLL_CTRL_1_SGE1_Msk | DPLL_CTRL_1_SGE2_Msk); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TEN/SEN and DEN */
    p_dpll->DPLL_CTRL_1_b.DEN = 0U;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.TEN = 0U;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.SEN = 0U;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable interrupt and error interrupt */
    p_dpll->DPLL_IRQ_EN  = 0U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_EIRQ_EN = 0U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear interrupt */
    p_dpll->DPLL_IRQ_NOTIFY = 0x0FFFFFFFU;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear open status variable */
    p_instance_ctrl->open = 0U;

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = p_ext->gtm_dpll_unit;
    gp_gtm_dpll_isr_context[id_isr_context] = NULL;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Get DPLL module information
 *
 * @retval FSP_SUCCESS                 Period, count direction, and frequency stored in p_info.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_ModuleInfoGet (timer_ctrl_t * const p_ctrl, gtm_dpll_info_t * const p_info) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Past values for each RAM region */
    for (uint32_t i = 0U; i < GTM_DPLL_REGION_NUMBER; i++)
    {
        if ((uint32_t) DPLL_RAM_REGION_2D >= i)
        {
            uint16_t nute = p_dpll->DPLL_NUTC_b.NUTE;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            uint16_t vtn  = p_dpll->DPLL_NUTC_b.VTN;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_info->gtm_dpll_past_values[i] =
                r_gtm_dpll_calculate_past_values((gtm_dpll_ram_region_t) i, nute, vtn); /* PRQA S 4342 # Advisory R-10.5 */
        }
        else
        {
            uint16_t nuse = p_dpll->DPLL_NUSC_b.NUSE;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            uint16_t vsn  = p_dpll->DPLL_NUSC_b.VSN;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_info->gtm_dpll_past_values[i] =
                r_gtm_dpll_calculate_past_values((gtm_dpll_ram_region_t) i, nuse, vsn); /* PRQA S 4342 # Advisory R-10.5 */
        }
    }

    /* ADD_IN source: DLM1=1 -> CPU-loaded, DLM1=0 -> calculated */
    uint32_t dlm1 = p_dpll->DPLL_CTRL_1_b.DLM1;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (1U == dlm1)
    {
        p_info->gtm_dpll_sub_inc1_add_in = p_dpll->DPLL_ADD_IN_LD1_b.ADD_IN_LD1;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_info->gtm_dpll_sub_inc1_add_in = p_dpll->DPLL_ADD_IN_CAL1_b.ADD_IN_CAL1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    uint32_t dlm2 = p_dpll->DPLL_CTRL_1_b.DLM2;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (1U == dlm2)
    {
        p_info->gtm_dpll_sub_inc2_add_in = p_dpll->DPLL_ADD_IN_LD2_b.ADD_IN_LD2;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_info->gtm_dpll_sub_inc2_add_in = p_dpll->DPLL_ADD_IN_CAL2_b.ADD_IN_CAL2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_info->gtm_dpll_inc_cnt1 = p_dpll->DPLL_INC_CNT1;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_dpll_inc_cnt2 = p_dpll->DPLL_INC_CNT2;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Get DPLL module status
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_ModuleStatusGet (timer_ctrl_t * const p_ctrl, gtm_dpll_status_t * const p_status) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;                          /* PRQA S 3678 # Advisory R-8.13 */

    p_status->ram_init_status = (0U == (p_dpll->DPLL_RAM_INI & 0x17U));               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->smc             = (0U != (p_dpll->DPLL_CTRL_1 & DPLL_CTRL_1_SMC_Msk));  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->gen1_enabled    = (0U != (p_dpll->DPLL_CTRL_1 & DPLL_CTRL_1_SGE1_Msk)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->gen2_enabled    = (0U != (p_dpll->DPLL_CTRL_1 & DPLL_CTRL_1_SGE2_Msk)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->ftd             = (0U != p_dpll->DPLL_STATUS_b.FTD);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->fsd             = (0U != p_dpll->DPLL_STATUS_b.FSD);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->err             = (0U != p_dpll->DPLL_STATUS_b.ERR);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->rct             = (0U != p_dpll->DPLL_STATUS_b.RCT);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->rcs             = (0U != p_dpll->DPLL_STATUS_b.RCS);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->lock1           = (0U != p_dpll->DPLL_STATUS_b.LOCK1);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->lock2           = (0U != p_dpll->DPLL_STATUS_b.LOCK2);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->bwd1            = (0U != p_dpll->DPLL_STATUS_b.BWD1);                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->bwd2            = (0U != p_dpll->DPLL_STATUS_b.BWD2);                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->syt             = (0U != p_dpll->DPLL_STATUS_b.SYT);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->sys             = (0U != p_dpll->DPLL_STATUS_b.SYS);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Set RAM pointer (APT_2C for Trigger, APS_1C3 for State)
 *
 * Per AN011 : APT_2C must be set after gap detection to synchronize DPLL.
 * Per spec : Writing APT_2C sets STATUS.SYT; writing APS_1C3 sets STATUS.SYS.
 *
 * @param[in]   p_ctrl        Pointer to DPLL control structure
 * @param[in]   input_event   Input event type
 * @param[in]   pointer_val   Value
 *
 * @retval FSP_SUCCESS                  Update successful
 * @retval FSP_ERR_ASSERTION            NULL pointer passed
 * @retval FSP_ERR_NOT_OPEN             Module not open
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_SetPointer (timer_ctrl_t * const p_ctrl, dpll_input_event_t input_event, uint32_t pointer_val) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;                               /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll    = p_instance_ctrl->p_dpll_reg;
    uint32_t           reg_value = pointer_val << 2U;

    if (DPLL_INPUT_EVENT_TRIGGER == input_event)
    {
        /* Set APT_2C: synchronize Trigger stream  */
        reg_value            = (pointer_val & 0x3FFU) << 2U;
        p_dpll->DPLL_APT_2C |= reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (DPLL_INPUT_EVENT_STATE == input_event)
    {
        /* Set APS_1C3: synchronize State stream  */
        reg_value             = (pointer_val & 0x3FU) << 2U;
        p_dpll->DPLL_APS_1C3 |= reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Generate software trigger/state input event via DPLL_SW_TRIG register.
 *
 * Per spec [6] DPLL_SW_TRIG struct:
 *   Bit 0: TRIG_EVENT   - Request active TRIGGER event
 *   Bit 1: WTRIG_EVENT  - Write enable for TRIG_EVENT
 *   Bit 2: TRIG_LEVEL   - Signal level for TRIGGER
 *   Bit 3: WTRIG_LEVEL  - Write enable for TRIG_LEVEL
 *   Bit 4: STATE_EVENT  - Request active STATE event
 *   Bit 5: WSTATE_EVENT - Write enable for STATE_EVENT
 *   Bit 6: STATE_LEVEL  - Signal level for STATE
 *   Bit 7: WSTATE_LEVEL - Write enable for STATE_LEVEL
 *
 * Correct sequence (rising edge = ACTIVE slope):
 *   active=true:  Set LEVEL=1 + EVENT=1 + both WEN bits simultaneously
 *   active=false: Clear EVENT, keep LEVEL (or set LEVEL=0 for falling edge)
 *
 * @param[in]   p_ctrl      Pointer to DPLL control structure
 * @param[in]   input_event   Input event type
 * @param[in]   active   Assert or clear the specified software input event
 *
 * @retval FSP_SUCCESS       Event set.
 * @retval FSP_ERR_ASSERTION p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN  Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_SetSwInputEvent (timer_ctrl_t * const p_ctrl, dpll_input_event_t input_event, bool active) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;                           /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    /* Bit definitions */
    const uint32_t TRIG_EVENT   = (1U << 0U);
    const uint32_t WTRIG_EVENT  = (1U << 1U);
    const uint32_t TRIG_LEVEL   = (1U << 2U);
    const uint32_t WTRIG_LEVEL  = (1U << 3U);
    const uint32_t STATE_EVENT  = (1U << 4U);
    const uint32_t WSTATE_EVENT = (1U << 5U);
    const uint32_t STATE_LEVEL  = (1U << 6U);
    const uint32_t WSTATE_LEVEL = (1U << 7U);

    if (DPLL_INPUT_EVENT_TRIGGER == input_event)
    {
        if (active)
        {
            /*
             * Rising edge (ACTIVE TRIGGER slope) -> Step 1 pipeline [1]
             * WTRIG_LEVEL=1, TRIG_LEVEL=1, WTRIG_EVENT=1, TRIG_EVENT=1 = 0x0F
             */
            p_dpll->DPLL_SW_TRIG = (WTRIG_LEVEL | TRIG_LEVEL | WTRIG_EVENT | TRIG_EVENT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /*
             * Falling edge (INACTIVE TRIGGER slope) -> ALWAYS BLOCK A [1]
             * WTRIG_LEVEL=1, TRIG_LEVEL=0, WTRIG_EVENT=1, TRIG_EVENT=1 = 0x0B
             */
            p_dpll->DPLL_SW_TRIG = (WTRIG_LEVEL | WTRIG_EVENT | TRIG_EVENT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Clear event after falling edge: 0x0A */
            p_dpll->DPLL_SW_TRIG = (WTRIG_LEVEL | WTRIG_EVENT);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else if (DPLL_INPUT_EVENT_STATE == input_event)
    {
        if (active)
        {
            /*
             * Rising edge (ACTIVE STATE slope) -> Step 21 pipeline [1]
             * WSTATE_LEVEL=1, STATE_LEVEL=1, WSTATE_EVENT=1, STATE_EVENT=1 = 0xF0
             */
            p_dpll->DPLL_SW_TRIG = (WSTATE_LEVEL | STATE_LEVEL | WSTATE_EVENT | STATE_EVENT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /*
             * Falling edge (INACTIVE STATE slope) -> ALWAYS BLOCK A: IRQ SISI [1]
             * WSTATE_LEVEL=1, STATE_LEVEL=0, WSTATE_EVENT=1, STATE_EVENT=1 = 0xB0
             */
            p_dpll->DPLL_SW_TRIG = (WSTATE_LEVEL | WSTATE_EVENT | STATE_EVENT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Clear event after falling edge: 0xA0 */
            p_dpll->DPLL_SW_TRIG = (WSTATE_LEVEL | WSTATE_EVENT);               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        /* DUAL: both TRIGGER and STATE simultaneously */
        if (active)
        {
            /* Rising edges for both: 0xFF */
            p_dpll->DPLL_SW_TRIG = (WSTATE_LEVEL | STATE_LEVEL | WSTATE_EVENT | STATE_EVENT | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    WTRIG_LEVEL | TRIG_LEVEL | WTRIG_EVENT | TRIG_EVENT);
        }
        else
        {
            /* Falling edges for both: 0xBB */
            p_dpll->DPLL_SW_TRIG = (WSTATE_LEVEL | WSTATE_EVENT | STATE_EVENT |               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    WTRIG_LEVEL | WTRIG_EVENT | TRIG_EVENT);

            /* Clear both events: 0xAA */
            p_dpll->DPLL_SW_TRIG = (WSTATE_LEVEL | WSTATE_EVENT | WTRIG_LEVEL | WTRIG_EVENT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Clear DPLL interrupt flag.
 *
 * @retval FSP_SUCCESS                 Clear DPLL interrupt flag.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Clear (timer_ctrl_t * const p_ctrl, gtm_dpll_intr_src_t intr_source) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_INTR_NUMBER > (uint32_t) intr_source, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    /* Clear interrupt flag by writing 1 to DPLL_IRQ_NOTIFY (write-1-to-clear) */
    p_dpll->DPLL_IRQ_NOTIFY = (1UL << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Generate pseudo (forced) DPLL interrupt via DPLL_IRQ_FORCINT.
 *
 * Per spec : DPLL_IRQ_FORCINT bits are write-protected by GTM_CTRL.RF_PROT.
 *
 * @retval FSP_SUCCESS      Pseudo interrupt generated.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN Module not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_GeneratePseudoIntr (timer_ctrl_t * const p_ctrl, gtm_dpll_intr_src_t intr_source) /* PRQA S 3673, 1503 # Advisory R-8.13, Advisory R-2.1 */
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_DPLL_INTR_NUMBER > (uint32_t) intr_source, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_GTM0_Type      * p_gtm0 = p_instance_ctrl->p_gtm0_reg;
    R_GTM0_DPLL_Type * p_dpll = p_instance_ctrl->p_dpll_reg;

    uint32_t old_rf_prot = p_gtm0->GTM0_CTRL_b.RF_PROT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection */
    p_gtm0->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DPLL_DISABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Force interrupt */
    p_dpll->DPLL_IRQ_FORCINT = (1UL << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Re-enable write-protection */
    p_gtm0->GTM0_CTRL_b.RF_PROT = old_rf_prot;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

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
fsp_err_t R_GTM_DPLL_CallbackSet (timer_ctrl_t * const          p_ctrl,               /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                  void (                      * p_callback)(timer_callback_args_t * const p_args),
                                  void * const                  p_context,            /* PRQA S 3673 # Advisory R-8.13 */
                                  timer_callback_args_t * const p_callback_memory)
{
    gtm_dpll_instance_ctrl_t * p_instance_ctrl = (gtm_dpll_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_DPLL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_DPLL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DPLL_PeriodSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DPLL_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DPLL_InfoGet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DPLL_CompareMatchSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
 * @ref timer_api_t::R_GTM_DPLL_StatusGet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/***********************************************************************************************************************
 * Private helper implementations
 **********************************************************************************************************************/

static void gtm_dpll_common_open (gtm_dpll_instance_ctrl_t * const p_instance_ctrl)
{
    p_instance_ctrl->p_gtm0_reg   = (R_GTM0_Type *) R_GTM0;                   /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_gtm0_1_reg = (R_GTM0_1_Type *) R_GTM0_1;               /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_dpll_reg   = (R_GTM0_DPLL_Type *) R_GTM0_DPLL;         /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_dpll_rr2   = (R_GTM0_DPLL_RR2_Type *) R_GTM0_DPLL_RR2; /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_tbu_reg    = (R_GTM0_TBU_Type *) R_GTM0_TBU;           /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_ccm0_reg   = (R_GTM0_CCM_Type *) R_GTM0_CCM;           /* PRQA S 0306 # Advisory R-11.4 */
}

static uint32_t r_gtm_dpll_calculate_past_values (gtm_dpll_ram_region_t region,
                                                  uint16_t              nute_or_nuse,
                                                  uint16_t              vtn_or_vsn)
{
    switch (region)
    {
        case DPLL_RAM_REGION_2A:
        case DPLL_RAM_REGION_2D:
        case DPLL_RAM_REGION_1C1:
        case DPLL_RAM_REGION_1C4:
        {
            return (uint32_t) nute_or_nuse - (uint32_t) vtn_or_vsn;
        }

        default:                       /* DPLL_RAM_REGION_2B DPLL_RAM_REGION_1C2 */ /* PRQA S 2023, 2024 # DP_MSR_R-16.3_UC1, DP_MSR_R-16.3_UC1 */
            return (uint32_t) nute_or_nuse;
    }
}

static void r_gtm_dpll_subpulse_configure_smc0_normal (gtm_dpll_instance_ctrl_t * p_ctrl)                               /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_dpll_extended_cfg_t const             * p_ext      = (gtm_dpll_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_GTM0_DPLL_Type                          * p_dpll     = p_ctrl->p_dpll_reg;
    gtm_dpll_subpulse_smc0_normal_cfg_t const * p_mode_cfg =
        &p_ext->gtm_dpll_subpulse_cfg.gtm_dpll_subpulse_smc0_normal_cfg;

    /* SMC=0, RMO=0: TRIGGER drives SUB_INC1 [4] */
    p_dpll->DPLL_CTRL_1      &= ~DPLL_CTRL_1_SMC_Msk;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.RMO = 0U;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_1_b.DMO = 0U;                                               /* Automatic end mode [4] */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_mode_cfg->ts0_hrt)
    {
        p_dpll->DPLL_CTRL_1 |= DPLL_CTRL_1_TS0_HRT_Msk;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1 &= ~DPLL_CTRL_1_TS0_HRT_Msk;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* AMT / PCM1 */
    p_dpll->DPLL_CTRL_0_b.AMT  = p_mode_cfg->amt_enable ? 1U : 0U;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_1_b.PCM1 = p_mode_cfg->pcm1_enable ? 1U : 0U;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* MLT, MPVAL1, RCDT_TX, INC_CNT1 */
    p_dpll->DPLL_CTRL_0 = (p_dpll->DPLL_CTRL_0 & ~(uint32_t) DPLL_TRIG_MLT_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          ((p_mode_cfg->mlt & DPLL_TRIG_MLT_Msk));
    p_dpll->DPLL_MPVAL1   = p_mode_cfg->mpval1;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_INC_CNT1 = p_mode_cfg->inc_cnt1_init;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ADD_IN source */
    if (GTM_DPLL_SUBPULSE_ADD_IN_SOURCE_CPU_LOADED == p_mode_cfg->add_in_source_ch1)
    {
        p_dpll->DPLL_CTRL_1_b.DLM1 = 1U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_ADD_IN_LD1    = p_mode_cfg->add_in_ld1 & GTM_DPLL_SUBPULSE_ADD_IN_MASK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.DLM1 = 0U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

static void r_gtm_dpll_subpulse_configure_smc0_emergency (gtm_dpll_instance_ctrl_t * p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_dpll_extended_cfg_t const * p_ext =
        (gtm_dpll_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;                           /* PRQA S 0316 # Advisory R-11.5 */
    R_GTM0_DPLL_Type * p_dpll = p_ctrl->p_dpll_reg;
    gtm_dpll_subpulse_smc0_emergency_cfg_t const * p_mode_cfg =
        &p_ext->gtm_dpll_subpulse_cfg.gtm_dpll_subpulse_smc0_emergency_cfg;

    /* SMC=0, RMO=1: STATE drives SUB_INC1 (emergency) [4] */
    p_dpll->DPLL_CTRL_1      &= ~DPLL_CTRL_1_SMC_Msk;                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.RMO = 1U;                                                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_1_b.DMO = 0U;                                                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_mode_cfg->ts0_hrs)
    {
        p_dpll->DPLL_CTRL_1 |= DPLL_CTRL_1_TS0_HRS_Msk;                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1 &= ~DPLL_CTRL_1_TS0_HRS_Msk;                                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_dpll->DPLL_CTRL_0_b.AMS  = p_mode_cfg->ams_enable ? 1U : 0U;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_1_b.PCM1 = p_mode_cfg->pcm1_enable ? 1U : 0U;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_dpll->DPLL_MLS1     = p_mode_cfg->mls1;                                                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_MPVAL1   = p_mode_cfg->mpval1;                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_INC_CNT1 = p_mode_cfg->inc_cnt1_init;                                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_DPLL_SUBPULSE_ADD_IN_SOURCE_CPU_LOADED == p_mode_cfg->add_in_source_ch1)
    {
        p_dpll->DPLL_CTRL_1_b.DLM1 = 1U;                                                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_ADD_IN_LD1    = p_mode_cfg->add_in_ld1 & GTM_DPLL_SUBPULSE_ADD_IN_MASK;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.DLM1 = 0U;                                                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

static void r_gtm_dpll_subpulse_configure_smc1_dual (gtm_dpll_instance_ctrl_t * p_ctrl)                               /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_dpll_extended_cfg_t const           * p_ext      = (gtm_dpll_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_GTM0_DPLL_Type                        * p_dpll     = p_ctrl->p_dpll_reg;
    gtm_dpll_subpulse_smc1_dual_cfg_t const * p_mode_cfg =
        &p_ext->gtm_dpll_subpulse_cfg.gtm_dpll_subpulse_smc1_dual_cfg;

    /* SMC=1: Both TRIGGER->SUB_INC1 and STATE->SUB_INC2 [5] */
    p_dpll->DPLL_CTRL_1 |= DPLL_CTRL_1_SMC_Msk;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* RMO=1: STATE stream active for SUB_INC2 [1] */
    p_dpll->DPLL_CTRL_0_b.RMO = 1U;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Automatic end mode [4] */
    p_dpll->DPLL_CTRL_1_b.DMO = 0U;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_mode_cfg->ts0_hrt)
    {
        p_dpll->DPLL_CTRL_1 |= DPLL_CTRL_1_TS0_HRT_Msk;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1 &= ~DPLL_CTRL_1_TS0_HRT_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (p_mode_cfg->ts0_hrs)
    {
        p_dpll->DPLL_CTRL_1 |= DPLL_CTRL_1_TS0_HRS_Msk;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1 &= ~DPLL_CTRL_1_TS0_HRS_Msk;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* AMT/AMS/PCM1/PCM2 */
    p_dpll->DPLL_CTRL_0_b.AMT  = p_mode_cfg->amt_enable ? 1U : 0U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_0_b.AMS  = p_mode_cfg->ams_enable ? 1U : 0U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_1_b.PCM1 = p_mode_cfg->pcm1_enable ? 1U : 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_CTRL_1_b.PCM2 = p_mode_cfg->pcm2_enable ? 1U : 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* MLS1, MLS2, MPVAL1, MPVAL2, RCDT_TX, RCDT_SX, INC_CNT1, INC_CNT2 */
    p_dpll->DPLL_MLS1     = p_mode_cfg->mls1;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_MLS2     = p_mode_cfg->mls2;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_MPVAL1   = p_mode_cfg->mpval1;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_MPVAL2   = p_mode_cfg->mpval2;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_INC_CNT1 = p_mode_cfg->inc_cnt1_init;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_dpll->DPLL_INC_CNT2 = p_mode_cfg->inc_cnt2_init;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ADD_IN source for channel 1 (TRIGGER) */
    if (GTM_DPLL_SUBPULSE_ADD_IN_SOURCE_CPU_LOADED == p_mode_cfg->add_in_source_ch1)
    {
        p_dpll->DPLL_CTRL_1_b.DLM1 = 1U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_ADD_IN_LD1    = p_mode_cfg->add_in_ld1 & GTM_DPLL_SUBPULSE_ADD_IN_MASK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.DLM1 = 0U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* ADD_IN source for channel 2 (STATE) */
    if (GTM_DPLL_SUBPULSE_ADD_IN_SOURCE_CPU_LOADED == p_mode_cfg->add_in_source_ch2)
    {
        p_dpll->DPLL_CTRL_1_b.DLM2 = 1U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_dpll->DPLL_ADD_IN_LD2    = p_mode_cfg->add_in_ld2 & GTM_DPLL_SUBPULSE_ADD_IN_MASK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_dpll->DPLL_CTRL_1_b.DLM2 = 0U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
void dpll_int_isr (gtm_dpll_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    /* Save context if RTOS is used */

    FSP_CONTEXT_SAVE

    /* Clear interrupts */
    R_GTM0_DPLL_Type * p_dpll_reg = p_instance_ctrl->p_dpll_reg;
    uint32_t           irq_status = p_dpll_reg->DPLL_IRQ_NOTIFY & 0x0FFFFFFFU; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear only captured pending flags. */
    p_dpll_reg->DPLL_IRQ_NOTIFY = irq_status;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        /* Setup parameters for the user-supplied callback function. */
        timer_callback_args_t callback_args;

        /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
         * stored in non-secure memory so they can be accessed by a non-secure callback function. */
        timer_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;
        if (NULL == p_args)
        {
            /* Store on stack */
            p_args = &callback_args;
        }
        else
        {
            /* Save current arguments on the stack in case this is a nested interrupt. */
            callback_args = *p_args;
        }

        p_args->event     = TIMER_EVENT_CYCLE_END;
        p_args->capture   = irq_status;
        p_args->p_context = p_instance_ctrl->p_context;

        /* If the project is not Trustzone Secure, no need to change security state in order to call the callback. */
        p_instance_ctrl->p_callback(p_args);

        if (NULL != p_instance_ctrl->p_callback_memory)
        {
            /* Restore callback memory in case this is a nested interrupt. */
            *p_instance_ctrl->p_callback_memory = callback_args;
        }
    }

    FSP_CONTEXT_RESTORE
}
