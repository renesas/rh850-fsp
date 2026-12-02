/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_enca.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void enca_call_callback(enca_instance_ctrl_t * p_ctrl, enca_event_t event, uint16_t capture);
static void enca_init_baseadd(enca_instance_ctrl_t * p_instance_ctrl);
static void enca_init_countercontrol(enca_instance_ctrl_t * p_instance_ctrl);
static void enca_init_clearcontrol(enca_instance_ctrl_t * p_instance_ctrl);
static void enca_init_capcom0(enca_instance_ctrl_t * p_instance_ctrl);
static void enca_init_capcom1(enca_instance_ctrl_t * p_instance_ctrl);
static void enca_init_irqs(enca_instance_ctrl_t * p_instance_ctrl, enca_cfg_t const * const p_cfg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void enca_counter_overflow_isr(void);
BSP_INTERRUPT_ATTRIBUTE void enca_counter_underflow_isr(void);
BSP_INTERRUPT_ATTRIBUTE void enca_capture_compare_0_isr(void);
BSP_INTERRUPT_ATTRIBUTE void enca_capture_compare_1_isr(void);
BSP_INTERRUPT_ATTRIBUTE void enca_clear_control_isr(void);

/* PRQA S 3449, 3451 -- */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* ENCA implementation of timer interface */
const enca_api_t g_enca_on_enca =              /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_ENCA_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_ENCA_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_ENCA_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_ENCA_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_ENCA_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_ENCA_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .counterSet      = R_ENCA_CounterSet,      /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_ENCA_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_ENCA_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ENCA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize ENCA module and applies configurations.
 * Implements @ref enca_api_t::open.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_cfg                        Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                      ENCA module is initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Open (enca_ctrl_t * const p_ctrl, enca_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((NULL != p_cfg));                                                                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN != ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_ALREADY_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) p_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */

    /* Set configuration pointer. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set ENCA and DFNA_ENCA registers base addresses. */
    enca_init_baseadd(p_instance_ctrl);

    /* Initialize the counter control. */
    enca_init_countercontrol(p_instance_ctrl);

    /* Initialize the clear control. */
    enca_init_clearcontrol(p_instance_ctrl);

    /* Initialize the capture/compare function of ENCAnCCR0. */
    enca_init_capcom0(p_instance_ctrl);

    /* Initialize the capture/compare function of ENCAnCCR1. */
    enca_init_capcom1(p_instance_ctrl);

    /* Set callback and context pointers. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Enable interrupts. */
    enca_init_irqs(p_instance_ctrl, p_cfg);

    /* Mark driver as open. */
    p_instance_ctrl->open = ENCA_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Set the status of ENCA module to Operation Enabled.
 * Implements @ref enca_api_t::start.
 *
 * @note Timer start trigger can be set only when the ENCA operation is stopped.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      ENCA is started successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_CALL             Invalid function call is made.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Start (enca_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err           = FSP_SUCCESS;
    uint8_t   timer_running = ENCA_FALSE;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the timer status. */
    timer_running = p_instance_ctrl->p_reg->ENCAnTE_b.ENCAnTE;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (ENCA_FALSE == timer_running)
    {
        /* Enable ENCA operation. */
        p_instance_ctrl->p_reg->ENCAnTS_b.ENCAnTS = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* ENCA operation is already run. Therefore, timer start trigger can not be set. */
        err = FSP_ERR_INVALID_CALL;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set the status of ENCA module to Operation Stopped.
 * Implements @ref enca_api_t::stop.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      ENCA is stopped successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Stop (enca_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

    /* Stop ENCA operation. */
    p_instance_ctrl->p_reg->ENCAnTT_b.ENCAnTT = 1U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * De-initialize ENCA module and clear internal driver data.
 * Implements @ref enca_api_t::close.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      ENCA module is de-initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Close (enca_ctrl_t * const p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ == 1U)
    uint8_t channel_used = (0U);
#endif

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316 # Advisory R-11.5 */

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ == 1U)

    /* Save pointer to extended configuration structure. */
    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the configured channel. */
    channel_used = p_instance_ctrl->p_cfg->channel;
#endif

    /* Stop ENCA operation. */
    p_instance_ctrl->p_reg->ENCAnTT_b.ENCAnTT = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear setting registers. */
    p_instance_ctrl->p_reg->ENCAnCTL  = 0U;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->ENCAnIOC0 = 0U;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->ENCAnIOC1 = 0U;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ == 1U)
    if (ENCA_CHANNEL_1 == channel_used)
    {
        /* Disable Interrupt Selection Configuration. */
        R_BSP_IntSel_CfgDisable(p_extend->iov_intsel_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->cc0_intsel_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->cc1_intsel_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->iud_intsel_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->iec_intsel_cfg);
    }
    else
    {
        /* Do nothing due to Interrupt Selection supports only ENCA channel 1. */
    }
#endif

    /* Disable Interrupts. */
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->iov_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cc0_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cc1_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->iud_irq);
    R_BSP_IrqDisable(p_instance_ctrl->p_cfg->iec_irq);

    /* Mark driver as close. */
    p_instance_ctrl->open = ENCA_CLOSE;

    return err;
}

/*******************************************************************************************************************//**
 * Reset the counter to the initial value.
 * Implements @ref enca_api_t::reset.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      Counter value is reset successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_CALL             Invalid function call is made.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Reset (enca_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err           = FSP_SUCCESS;
    uint8_t   timer_running = ENCA_FALSE;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((NULL != ((enca_instance_ctrl_t *) p_ctrl)->p_cfg->p_extend));                                      /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                    /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */
    const enca_extended_cfg_t  * p_extend        = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the timer status. */
    timer_running = p_instance_ctrl->p_reg->ENCAnTE_b.ENCAnTE;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (ENCA_TRUE == timer_running)
    {
        /* ENCA operation is running. Therefore, timer counter register can not be written. */
        err = FSP_ERR_INVALID_CALL;
    }
    else
    {
        /* Reset timer counter value to the initial value. */
        p_instance_ctrl->p_reg->ENCAnCNT = p_extend->counter_init_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Get the current statuses of ENCA and store them in p_status.
 * Implements @ref enca_api_t::statusGet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_status                     Pointer to current status structure.
 *
 * @retval FSP_SUCCESS                      Current statuses of ENCA are updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_StatusGet (enca_ctrl_t * const p_ctrl, enca_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((NULL != p_status));                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

    /* Get current statuses and update to p_status. */
    p_status->counter   = p_instance_ctrl->p_reg->ENCAnCNT;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->state     = (enca_state_t) p_instance_ctrl->p_reg->ENCAnTE_b.ENCAnTE;             /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_status->direction = (enca_direction_t) p_instance_ctrl->p_reg->ENCAnFLG_b.ENCAnCSF;       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_status->overflow  = (bool) p_instance_ctrl->p_reg->ENCAnFLG_b.ENCAnOVF;                   /* PRQA S 0662, 4340 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_status->underflow = (bool) p_instance_ctrl->p_reg->ENCAnFLG_b.ENCAnUDF;                   /* PRQA S 0662, 4340 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    return err;
}

/*******************************************************************************************************************//**
 * Set counter value.
 * Implements @ref enca_api_t::counterSet.
 *
 * @note Timer counter register can be written only when the ENCA operation is stopped.
 *
 * @retval FSP_SUCCESS                      Counter value is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_CALL             Invalid function call is made.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_CounterSet (enca_ctrl_t * const p_ctrl, uint16_t counter) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err           = FSP_SUCCESS;
    uint8_t   timer_running = ENCA_FALSE;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    /* Get the timer status. */
    timer_running = p_instance_ctrl->p_reg->ENCAnTE_b.ENCAnTE;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (ENCA_FALSE == timer_running)
    {
        /* Update timer counter value. */
        p_instance_ctrl->p_reg->ENCAnCNT = counter; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* ENCA operation is running. Therefore, timer counter register can not be written. */
        err = FSP_ERR_INVALID_CALL;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set a compare match value in raw counts for ENCAnCCR0/ENCAnCCR1.
 * Implements @ref enca_api_t::compareMatchSet.
 *
 * @note ENCAnCCR0/ENCAnCCR1 can be rewritten during the ENCA operation is running.
 *
 * @retval FSP_SUCCESS                      Compare match value is set successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_MODE             Register configuration is unsupported or incorrect mode.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_CompareMatchSet (enca_ctrl_t * const p_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                  uint16_t const      compare_match_value,
                                  uint8_t const       match_register)
{
    fsp_err_t           err      = FSP_SUCCESS;
    enca_reg_function_t reg_func = ENCA_FUNC_UNUSED;

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));                                                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((NULL != p_instance_ctrl->p_cfg->p_extend));                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(((ENCA_CCR0 == match_register) || (ENCA_CCR1 == match_register)), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;        /* PRQA S 0316 # Advisory R-11.5 */

    if (ENCA_CCR0 == match_register)
    {
        /* Get the configured function of ENCAnCCR0. */
        reg_func = p_extend->capcom_0_func;

        if (ENCA_FUNC_COMPARE == reg_func)
        {
            /* Set compare match value to ENCAnCCR0 register. */
            p_instance_ctrl->p_reg->ENCAnCCR0 = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* ENCAnCCR0 is configured as Capture function. Therefore, ENCAnCCR0 value can not be set. */
            err = FSP_ERR_INVALID_MODE;
        }
    }
    else
    {
        /* Get the configured function of ENCAnCCR1. */
        reg_func = p_extend->capcom_1_func;

        if (ENCA_FUNC_COMPARE == reg_func)
        {
            /* Set compare match value to ENCAnCCR1 register. */
            p_instance_ctrl->p_reg->ENCAnCCR1 = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* ENCAnCCR1 is configured as Capture function. Therefore, ENCAnCCR1 value can not be set. */
            err = FSP_ERR_INVALID_MODE;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref enca_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_CallbackSet (enca_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                              void (                     * p_callback)(enca_callback_args_t * p_args),
                              void * const                 p_context,
                              enca_callback_args_t * const p_callback_memory)
{
    fsp_err_t err = FSP_SUCCESS;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_api_ctrl));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((NULL != p_callback));                                                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_api_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
#endif

    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) p_api_ctrl;                   /* PRQA S 0316 # Advisory R-11.5 */

    /* Store callback and context. */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return err;
}

/*******************************************************************************************************************//**
 * Select the input edge detection of capture trigger 0 and 1 (ENCAnTTIN0/ENCAnTTIN1) for ENCAnCCR0/ENCAnCCR1.
 *
 * @retval FSP_SUCCESS                      Input edge selection is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_MODE             Register configuration is unsupported or incorrect mode.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_InputEdgeCaptureSelect (enca_ctrl_t * const         p_ctrl, /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                         enca_edge_detection_t const input_edge_select,
                                         uint8_t const               match_register)
{
    fsp_err_t           err              = FSP_SUCCESS;
    enca_reg_function_t reg_func         = ENCA_FUNC_UNUSED;
    uint8_t             capture_by_clear = ENCA_FALSE;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                                                 /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(((ENCA_CCR0 == match_register) || (ENCA_CCR1 == match_register)), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */

    if (ENCA_CCR0 == match_register)
    {
        /* Get the configured function of ENCAnCCR0. */
        reg_func = (enca_reg_function_t) p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM0; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        if (ENCA_FUNC_CAPTURE == reg_func)
        {
            /* Update input edge detection for ENCAnTTIN0. */
            p_instance_ctrl->p_reg->ENCAnIOC0_b.ENCAnTIS10 = (uint8_t) input_edge_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* ENCAnCCR0 is configured as Compare function.
             * Therefore, input edge selection for capture trigger 0 (ENCAnTTIN0) can not be set.
             */
            err = FSP_ERR_INVALID_MODE;
        }
    }
    else
    {
        /* Get the configured function of ENCAnCCR1. */
        reg_func         = (enca_reg_function_t) p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM1; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        capture_by_clear = (uint8_t) p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCTS;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if ((ENCA_FUNC_CAPTURE == reg_func) && (ENCA_FALSE == capture_by_clear))
        {
            /* Update input edge detection for ENCAnTTIN1. */
            p_instance_ctrl->p_reg->ENCAnIOC0_b.ENCAnTIS32 = (uint8_t) input_edge_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* ENCAnCCR1 is configured as Capture function using clear operation as capture trigger signal,
             * or ENCAnCCR1 is configured as Compare function.
             * Therefore, input edge selection for capture trigger 1 (ENCAnTTIN1) can not be set.
             */
            err = FSP_ERR_INVALID_MODE;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Clear the overflow/underflow flag during the ENCA operation is running.
 *
 * @retval FSP_SUCCESS                      Overflow/underflow flag is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Clear (enca_ctrl_t * const p_ctrl, uint8_t const clear_flag) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if ENCA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));                                                                                 /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((ENCA_OPEN == ((enca_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316, 3432 # Advisory R-11.5, DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(((ENCA_OVF_FLAG == clear_flag) || (ENCA_UDF_FLAG == clear_flag)), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */

    if (ENCA_OVF_FLAG == clear_flag)
    {
        /* Set bit ENCAnCLOV to clear the Overflow Flag. */
        p_instance_ctrl->p_reg->ENCAnFGC_b.ENCAnCLOV = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set bit ENCAnCLUD to clear the Underflow Flag. */
        p_instance_ctrl->p_reg->ENCAnFGC_b.ENCAnCLUD = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ENCA)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Initialize the base address for ENCA register
 **********************************************************************************************************************/
static void enca_init_baseadd (enca_instance_ctrl_t * p_instance_ctrl)
{
    uint8_t channel_used = (0U);

    channel_used = p_instance_ctrl->p_cfg->channel;

    /* Set base address for ENCA0 register. */
#if defined(R_ENCA0)
    if (ENCA_CHANNEL_0 == channel_used)
    {
        p_instance_ctrl->p_reg = (R_ENCAn_Type *) R_ENCA0; /* PRQA S 0306 # Advisory R-11.4 */
    }
    else
    {
        /* Do nothing due to ENCA channel 0 is not used. */
    }
#endif

/* Set base address for ENCA1 register. */
#if defined(R_ENCA1)
    if (ENCA_CHANNEL_1 == channel_used)
    {
        p_instance_ctrl->p_reg = (R_ENCAn_Type *) R_ENCA1; /* PRQA S 0306 # Advisory R-11.4 */
    }
    else
    {
        /* Do nothing due to ENCA channel 1 is not used. */
    }
#endif
}

/***********************************************************************************************************************
 * Initialize the counter control.
 **********************************************************************************************************************/
static void enca_init_countercontrol (enca_instance_ctrl_t * p_instance_ctrl)                              /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save pointer to extended configuration structure. */
    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the configured counter mode. */
    enca_counter_mode_t counter_mode = p_extend->counter_mode;

    /* Configure the up/down count mode. */
    p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnUDS = (uint8_t) counter_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if ((ENCA_COUNTER_MODE_0 == counter_mode) || (ENCA_COUNTER_MODE_1 == counter_mode))
    {
        /* Configure the valid input edge detection
         * for ENCA_COUNTER_MODE_0 and ENCA_COUNTER_MODE_1.
         */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnEIS = (uint8_t) p_extend->counter_edge; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Configure input edge detection is invalid
         * for ENCA_COUNTER_MODE_2 and ENCA_COUNTER_MODE_3.
         */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnEIS = (uint8_t) ENCA_EDGE_DETECTION_NONE;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set the counter initial value. */
    p_instance_ctrl->p_reg->ENCAnCNT = p_extend->counter_init_value;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***********************************************************************************************************************
 * Initialize the clear control.
 **********************************************************************************************************************/
static void enca_init_clearcontrol (enca_instance_ctrl_t * p_instance_ctrl)                                /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save pointer to extended configuration structure. */
    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the configured clear mode. */
    enca_clear_mode_t clear_mode = p_extend->clear_mode;

    if (ENCA_CLEAR_MODE_1 == clear_mode)
    {
        /* Configure clear control as mode 1. */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnSCE = (uint8_t) ENCA_CLEAR_MODE_1;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure valid clear input level detection of ENCAnEC, ENCAnE1, ENCAnE0. */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnZCL = (uint8_t) p_extend->clear_level_input_z; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnBCL = (uint8_t) p_extend->clear_level_input_b; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnACL = (uint8_t) p_extend->clear_level_input_a; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (ENCA_CLEAR_MODE_0 == clear_mode)
    {
        /* Configure clear control as mode 0 */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnSCE = (uint8_t) ENCA_CLEAR_MODE_0;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure valid clear input edge detection of ENCAnEC. */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnECS = (uint8_t) p_extend->clear_edge; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Configure clear control as value after reset */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnSCE = (uint8_t) 0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure valid clear input edge detection of ENCAnEC as value after reset. */
        p_instance_ctrl->p_reg->ENCAnIOC1_b.ENCAnECS = (uint8_t) 0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * Initialize the capture/compare functions of ENCAnCCR0.
 **********************************************************************************************************************/
static void enca_init_capcom0 (enca_instance_ctrl_t * p_instance_ctrl)                                     /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save pointer to extended configuration structure. */
    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the configured function of ENCAnCCR0. */
    enca_reg_function_t func = p_extend->capcom_0_func;                                                    /* PRQA S 1710 # Advisory D-4.5 */

    if (ENCA_FUNC_CAPTURE == func)
    {
        /* Configure ENCAnCCR0 as capture register. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM0 = (uint8_t) ENCA_FUNC_CAPTURE;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Reset the value of ENCAnCCR0. */
        p_instance_ctrl->p_reg->ENCAnCCR0 = 0U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Select valid input edge for ENCAnTTIN0. */
        p_instance_ctrl->p_reg->ENCAnIOC0_b.ENCAnTIS10 = (uint8_t) p_extend->capcom_0_capture_edge; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (ENCA_FUNC_COMPARE == func)
    {
        /* Configure ENCAnCCR0 as compare register or unused. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM0 = (uint8_t) ENCA_FUNC_COMPARE;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the value to be compared with the timer counter value. */
        p_instance_ctrl->p_reg->ENCAnCCR0 = p_extend->capcom_0_match_value;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/Disable clear operation upon compare match of ENCAnCCR0. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnECM0 = (uint8_t) p_extend->capcom_0_match_clear;   /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Enable/Disable the loading counter function upon underflow. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnLDE = (uint8_t) p_extend->capcom_0_underflow_load; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }
    else
    {
        /* Configure ENCAnCCR0 as unused. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM0 = (uint8_t) 0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the value to be compared with the timer counter value. */
        p_instance_ctrl->p_reg->ENCAnCCR0 = (uint16_t) 0;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/Disable clear operation upon compare match of ENCAnCCR0. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnECM0 = (uint8_t) 0; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Enable/Disable the loading counter function upon underflow. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnLDE = (uint8_t) 0;  /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }
}

/***********************************************************************************************************************
 * Initialize the capture/compare functions of ENCAnCCR1.
 **********************************************************************************************************************/
static void enca_init_capcom1 (enca_instance_ctrl_t * p_instance_ctrl)                                     /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save pointer to extended configuration structure. */
    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the configured function of ENCAnCCR1. */
    enca_reg_function_t func = p_extend->capcom_1_func;

    if (ENCA_FUNC_CAPTURE == func)
    {
        /* Configure ENCAnCCR1 as capture register. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM1 = (uint8_t) ENCA_FUNC_CAPTURE;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Reset the value of ENCAnCCR1. */
        p_instance_ctrl->p_reg->ENCAnCCR1 = 0U;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/Disable using clear control as the capture trigger to ENCAnCCR1. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCTS = (uint8_t) p_extend->capcom_1_capture_by_clear; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Select valid input edge for ENCAnTTIN1. */
        p_instance_ctrl->p_reg->ENCAnIOC0_b.ENCAnTIS32 = (uint8_t) p_extend->capcom_1_capture_edge;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (ENCA_FUNC_COMPARE == func)
    {
        /* Configure ENCAnCCR1 as compare register. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM1 = (uint8_t) ENCA_FUNC_COMPARE;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the value to be compared with the timer counter value. */
        p_instance_ctrl->p_reg->ENCAnCCR1 = p_extend->capcom_1_match_value;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/Disable clear operation upon compare match of ENCAnCCR1. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnECM1 = (uint8_t) p_extend->capcom_1_match_clear;     /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Enable/Disable the compare 1 match interrupt mask function. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCME = (uint8_t) p_extend->capcom_1_mask_func;        /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Enable/Disable the trigger for cancelling masking of compare 1 match interrupt. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnMCS = (uint8_t) p_extend->capcom_1_mask_func_cancel; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }
    else
    {
        /* Configure ENCAnCCR1 as unused. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCRM1 = (uint8_t) 0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the value to be compared with the timer counter value. */
        p_instance_ctrl->p_reg->ENCAnCCR1 = (uint16_t) 0;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/Disable clear operation upon compare match of ENCAnCCR1. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnECM1 = (uint8_t) 0; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Enable/Disable the compare 1 match interrupt mask function. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnCME = (uint8_t) 0;  /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Enable/Disable the trigger for cancelling masking of compare 1 match interrupt. */
        p_instance_ctrl->p_reg->ENCAnCTL_b.ENCAnMCS = (uint8_t) 0;  /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }
}

/***********************************************************************************************************************
 * Enable interrupts for ENCA module.
 **********************************************************************************************************************/
static void enca_init_irqs (enca_instance_ctrl_t * p_instance_ctrl, enca_cfg_t const * const p_cfg)
{
    /* Save pointer to extended configuration structure. */
    const enca_extended_cfg_t * p_extend = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ == 1U)
    uint8_t channel_used = (0U);

    /* Get the configured channel. */
    channel_used = p_instance_ctrl->p_cfg->channel;

    if (ENCA_CHANNEL_1 == channel_used)
    {
        /* Enable Interrupt Selection Configuration. */
        R_BSP_IntSel_CfgEnable(p_extend->iov_intsel_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->iud_intsel_cfg);

        if (ENCA_FUNC_UNUSED != p_extend->capcom_0_func)
        {
            R_BSP_IntSel_CfgEnable(p_extend->cc0_intsel_cfg);
        }
        else
        {
            /* Do nothing due to ENCAnCCR0 is configured as unused. */
        }

        if (ENCA_FUNC_UNUSED != p_extend->capcom_1_func)
        {
            R_BSP_IntSel_CfgEnable(p_extend->cc1_intsel_cfg);
        }
        else
        {
            /* Do nothing due to ENCAnCCR1 is configured as unused. */
        }

        if (ENCA_CLEAR_MODE_UNUSED != p_extend->clear_mode)
        {
            R_BSP_IntSel_CfgEnable(p_extend->iec_intsel_cfg);
        }
        else
        {
            /* Do nothing due to ENCAnCCR1 is configured as unused. */
        }
    }
    else
    {
        /* Do nothing due to Interrupt Selection supports only ENCA channel 1. */
    }
#endif                                 // (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)

    /* Enable Interrupts. */
    R_BSP_IrqCfgEnable(p_cfg->iov_irq, p_cfg->iov_ipl, p_instance_ctrl);
    R_BSP_IrqCfgEnable(p_cfg->iud_irq, p_cfg->iud_ipl, p_instance_ctrl);

    if (ENCA_FUNC_UNUSED != p_extend->capcom_0_func)
    {
        R_BSP_IrqCfgEnable(p_cfg->cc0_irq, p_cfg->cc0_ipl, p_instance_ctrl);
    }
    else
    {
        /* Do nothing due to ENCAnCCR0 is configured as unused. */
    }

    if (ENCA_FUNC_UNUSED != p_extend->capcom_1_func)
    {
        R_BSP_IrqCfgEnable(p_cfg->cc1_irq, p_cfg->cc1_ipl, p_instance_ctrl);
    }
    else
    {
        /* Do nothing due to ENCAnCCR1 is configured as unused. */
    }

    if (ENCA_CLEAR_MODE_UNUSED != p_extend->clear_mode)
    {
        R_BSP_IrqCfgEnable(p_cfg->iec_irq, p_cfg->iec_ipl, p_instance_ctrl);
    }
    else
    {
        /* Do nothing due to ENCAnCCR1 is configured as unused. */
    }
}

/***********************************************************************************************************************
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ENCA instance control block.
 * @param[in]     event      Event code.
 * @param[in]     capture    Event capture counts (if applicable).
 **********************************************************************************************************************/
static void enca_call_callback (enca_instance_ctrl_t * p_ctrl, enca_event_t event, uint16_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    const enca_instance_ctrl_t * p_instance_ctrl = (const enca_instance_ctrl_t *) p_ctrl;

    /* Setup parameters for the user-supplied callback function. */
    enca_callback_args_t callback_args;

    /* Store callback arguments in non-secure memory and can be accessed by a non-secure callback function. */
    enca_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack. */
        p_args = &callback_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        callback_args = *p_args;
    }

    p_args->event     = event;
    p_args->capture   = capture;
    p_args->p_context = p_instance_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security state in order to call the callback. */
    p_instance_ctrl->p_callback(p_args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/* Overflow Interrupt Handler. */
BSP_INTERRUPT_ATTRIBUTE void enca_counter_overflow_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    enca_event_t event       = ENCA_EVENT_OVERFLOW;
    uint16_t     counter_val = (0U);

    /* Get current counter value upon occurrence of overflow interrupt. */
    counter_val = p_instance_ctrl->p_reg->ENCAnCNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        enca_call_callback(p_instance_ctrl, event, counter_val);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* Underflow Interrupt Handler. */
BSP_INTERRUPT_ATTRIBUTE void enca_counter_underflow_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    enca_event_t event       = ENCA_EVENT_UNDERFLOW;
    uint16_t     counter_val = (0U);

    /* Get current counter value upon occurrence of underflow interrupt. */
    counter_val = p_instance_ctrl->p_reg->ENCAnCNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        enca_call_callback(p_instance_ctrl, event, counter_val);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* Capture/Compare Match Interrupt 0 Handler. */
BSP_INTERRUPT_ATTRIBUTE void enca_capture_compare_0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    enca_instance_ctrl_t      * p_instance_ctrl = (enca_instance_ctrl_t *) R_FSP_IsrContextGet(irq);              /* PRQA S 0316 # Advisory R-11.5 */
    const enca_extended_cfg_t * p_extend        = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    enca_event_t event       = ENCA_EVENT_COMPARE_0;
    uint16_t     counter_val = (0U);

    /* Get the configured function of ENCAnCCR0. */
    enca_reg_function_t func = p_extend->capcom_0_func;

    if (ENCA_FUNC_CAPTURE == func)
    {
        /* Update event occurrence. */
        event = ENCA_EVENT_CAPTURE_0;

        /* Get captured value in ENCAnCCR0 upon occurrence of capture interrupt 0. */
        counter_val = p_instance_ctrl->p_reg->ENCAnCCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Get current counter value upon occurrence of compare match interrupt 0. */
        counter_val = p_instance_ctrl->p_reg->ENCAnCNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        enca_call_callback(p_instance_ctrl, event, counter_val);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* Capture/Compare Match Interrupt 1 Handler. */
BSP_INTERRUPT_ATTRIBUTE void enca_capture_compare_1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    enca_instance_ctrl_t      * p_instance_ctrl = (enca_instance_ctrl_t *) R_FSP_IsrContextGet(irq);              /* PRQA S 0316 # Advisory R-11.5 */
    const enca_extended_cfg_t * p_extend        = (const enca_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    enca_event_t event       = ENCA_EVENT_COMPARE_1;
    uint16_t     counter_val = (0U);

    /* Get the configured function of ENCAnCCR1. */
    enca_reg_function_t func = p_extend->capcom_1_func;

    if (ENCA_FUNC_CAPTURE == func)
    {
        /* Update event occurrence. */
        event = ENCA_EVENT_CAPTURE_1;

        /* Get captured value in ENCAnCCR1 upon occurrence of capture interrupt 1. */
        counter_val = p_instance_ctrl->p_reg->ENCAnCCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Get current counter value upon occurrence of compare match interrupt 1. */
        counter_val = p_instance_ctrl->p_reg->ENCAnCNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        enca_call_callback(p_instance_ctrl, event, counter_val);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* Clear Interrupt Handler. */
BSP_INTERRUPT_ATTRIBUTE void enca_clear_control_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    enca_instance_ctrl_t * p_instance_ctrl = (enca_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    enca_event_t event       = ENCA_EVENT_CLEAR;
    uint16_t     counter_val = (0U);

    /* Get current counter value upon occurrence of encoder clear interrupt. */
    counter_val = p_instance_ctrl->p_reg->ENCAnCNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        enca_call_callback(p_instance_ctrl, event, counter_val);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}
