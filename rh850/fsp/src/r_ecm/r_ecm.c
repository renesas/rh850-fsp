/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/
#include "r_ecm.h"                     /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_api.h"

/**********************************************************************************************************************
 * Macro definitions
 *********************************************************************************************************************/

/** "ECM" in ASCII, used to detemine if the module is open */
#define ECM_OPEN                                 (0x0045434DU)

/* Allow writing to protected register */
#define ECM_ACCESS_PROTECTED_REGISTER_PERMIT     (0xA5A5A501U)

/* Prohibit accessing protected register */
#define ECM_ACCESS_PROTECTED_REGISTER_PREVENT    (0xA5A5A500U)

#define ECM_PRV_DIV32(x)     ((x) >> 5U)  /* PRQA S 3472 # Advisory D-4.9 */
#define ECM_PRV_REMAIN(x)    ((x) & 0x1F) /* PRQA S 3472 # Advisory D-4.9 */
#define ECM_INVALIDATION_CLOCK_CYCLES_MASK       (0x00FFFFFFU)
#define ECM_CLEAR_ERROR                          (0xFFFFFFFFU)

/* Substitutes for step 3 of the ECMmECLR sequence; a fixed delay cannot detect the
 * "a new error may have occurred" case that the manual's five-time readback is there to catch. */
#define ECM_ERROR_OUT_SETTLE_US                  (10U)
#define ECM_BITS_PER_INSTANCE                    (32U)
#define ECM_ERROR_FLAG_NOT_RAISE                 (0U)

/**********************************************************************************************************************
 * Private function prototypes
 *********************************************************************************************************************/
static void r_ecm_config_error_source(ecm_instance_ctrl_t * p_ctrl);
static void r_ecm_prv_clear_error_out(ecm_instance_ctrl_t * p_ctrl, ecm_error_source_t err_source);
static void r_ecm_prv_release_error_out(ecm_instance_ctrl_t * p_ctrl);
static void r_ecm_prv_get_err_src_and_int_type(ecm_err_src_int_type_t * p_err_src_int_type);
static void r_ecm_call_callback(ecm_instance_ctrl_t * p_ctrl, ecm_callback_args_t * p_arg);
static bool r_ecm_read_error_out_pin_state(ecm_instance_ctrl_t * p_ctrl);
static void r_ecm_dynamic_operation(ecm_instance_ctrl_t * p_ctrl);

#if ECM_CFG_PARAM_CHECKING_ENABLE
static fsp_err_t r_ecm_open_parameter_checking(ecm_instance_ctrl_t * p_ctrl, ecm_cfg_t const * const p_cfg);

#endif

/**********************************************************************************************************************
 * ISR prototypes
 *********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ecm_maskable_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */
static void                  ecm_maskable_feint(bsp_grp_irq_t irq);

/**********************************************************************************************************************
 * Private global variables
 *********************************************************************************************************************/
static ecm_instance_ctrl_t * gp_ecm_ctrl = NULL;

/**********************************************************************************************************************
 * Global variables
 *********************************************************************************************************************/

/* Implementation for ECM API */
const ecm_api_t g_ecm_on_ecm =                        /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                = R_ECM_Open,                /* PRQA S 3635 # Advisory R-17.12 */
    .close               = R_ECM_Close,               /* PRQA S 3635 # Advisory R-17.12 */
    .errorOutClear       = R_ECM_ErrorOutClear,       /* PRQA S 3635 # Advisory R-17.12 */
    .pseudoErrorGenerate = R_ECM_PseudoErrorGenerate, /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet         = R_ECM_CallbackSet,         /* PRQA S 3635 # Advisory R-17.12 */
    .loopbackExecute     = R_ECM_LoopbackExecute,     /* PRQA S 3635 # Advisory R-17.12 */
    .delayTimerStart     = R_ECM_DelayTimerStart,     /* PRQA S 3635 # Advisory R-17.12 */
    .delayTimerStop      = R_ECM_DelayTimerStop,      /* PRQA S 3635 # Advisory R-17.12 */
    .errorStatusRead     = R_ECM_ErrorStatusRead,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/******************************************************************************************************************//**
 * @addtogroup ECM
 * @{
 *********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Function
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * Configure ECM module. Implement @ref ecm_api_t::open
 *
 * Clears all error source status and releases the error output, which outputs the low (error) level after reset
 * release. On return the error output is at the inactive level while no error is present.
 *
 * In dynamic mode the application must start the OSTM timer after this function returns.
 *
 * @retval FSP_SUCCESS                    Successful open.
 * @retval FSP_ERR_ASSERTION              An input parameter is invalid.
 * @retval FSP_ERR_IRQ_BSP_DISABLED       The IRQ associated with the activation source is not enabled in the BSP.
 * @retval FSP_ERR_ALREADY_OPEN           The control structure is already opened.
 *********************************************************************************************************************/
fsp_err_t R_ECM_Open (ecm_ctrl_t const * p_api_ctrl, ecm_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Load module control from application */
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    err = r_ecm_open_parameter_checking(p_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    ecm_extended_cfg_t const * p_ecm_extend_cfg = (ecm_extended_cfg_t const *) p_cfg->p_extend;               /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_ecm_extend_cfg->p_ioport_instance);
    ioport_instance_t const * p_ioport_instance = (ioport_instance_t *) p_ecm_extend_cfg->p_ioport_instance;  /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
#else
    ecm_extended_cfg_t const * p_ecm_extend_cfg  = (ecm_extended_cfg_t const *) p_cfg->p_extend;              /* PRQA S 0316 # Advisory R-11.5 */
    ioport_instance_t const  * p_ioport_instance = (ioport_instance_t *) p_ecm_extend_cfg->p_ioport_instance; /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
#endif

    /* Explicitly initialize the ERRORIN noise filter setting (register reset values)
     * so the filter registers are not programmed from uninitialized stack data. */
    ioport_filter_cfg_t noisefilter_cfg =
    {
        .number_sample  = IOPORT_FILTER_SAMPLE_2,
        .sampling_clock = IOPORT_FILTER_CLOCK_DIV_1,
        .detection_mode = IOPORT_FILTER_DETECTION_DISABLE_EDGE,
        .bypass_mode    = IOPORT_FILTER_SELECT_SIGNAL
    };
    ioport_filter_signal_t errorin_start = BSP_FEATURE_ECM_ERRORIN_NF_0;

    /* Load configuration from application */
    p_ctrl->p_cfg = p_cfg;

    /* Set register ECM, ECMM and ECMC */
    p_ctrl->p_reg_ecm0  = (R_ECM0_Type *) R_ECM0;   /* PRQA S 0306 # Advisory R-11.4 */
    p_ctrl->p_reg_ecmm0 = (R_ECMM0_Type *) R_ECMM0; /* PRQA S 0306 # Advisory R-11.4 */
    p_ctrl->p_reg_ecmc0 = (R_ECMM0_Type *) R_ECMC0; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured */
    p_ctrl->p_callback        = p_ctrl->p_cfg->p_callback;
    p_ctrl->p_context         = p_ctrl->p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Start to write configuration parameters to ECM register */
    r_ecm_config_error_source(p_ctrl);

    if ((0U < p_ctrl->p_cfg->int1_irq) && (FSP_INVALID_VECTOR > p_ctrl->p_cfg->int1_irq)) /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
    {
        /* Enable ECM maskable interrupt (EI level) */
        R_BSP_IrqCfgEnable(p_ctrl->p_cfg->int1_irq, p_ctrl->p_cfg->ipl1, p_ctrl);
    }

    if ((0U < p_ctrl->p_cfg->int2_irq) && (FSP_INVALID_VECTOR > p_ctrl->p_cfg->int2_irq)) /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
    {
        /* Enable DCLS error interrupt (EI level) */
        R_BSP_IrqCfgEnable(p_ctrl->p_cfg->int2_irq, p_ctrl->p_cfg->ipl2, p_ctrl);
    }

    if (1U == p_ctrl->p_cfg->enable_feint)
    {
        /* Initialize global pointer to ECM for FEINT callback use. */
        gp_ecm_ctrl = (ecm_instance_ctrl_t *) p_ctrl;

        gp_ecm_ctrl->p_callback = p_cfg->p_callback;
        gp_ecm_ctrl->p_context  = p_cfg->p_context;

        R_BSP_IrqEnable((IRQn_Type) VECTOR_NUMBER_ECMFEINT);                  /* PRQA S 4332 # Advisory R-10.5 */

        /* Set FEINT callback function */
        R_BSP_GroupIrqWrite(BSP_GRP_IRQ_ECM_FEINT, ecm_maskable_feint);       /* PRQA S 3200, 3635 # DP_MSR_R-17.7_UC1, Advisory R-17.12 */
    }

    for ( ; errorin_start <= BSP_FEATURE_ECM_ERRORIN_NF_MAX; errorin_start++) /* PRQA S 4527 # DP_MSR_R-10.1_UC1 */
    {
        /* Call noise filter configure of IOPORT */
        p_ioport_instance->p_api->noiseFilterCfg(p_ioport_instance->p_ctrl, errorin_start, &noisefilter_cfg);
        p_ioport_instance->p_api->noiseFilterEnable(p_ioport_instance->p_ctrl, errorin_start);
    }

    /* Mark driver as open by initializing "ECM" in its ASCII equivalent. */
    p_ctrl->open = ECM_OPEN;

    return err;
}

/******************************************************************************************************************//**
 * Clean up resource data, stop generating interrupt service routine . Implements @ref ecm_api_t::close.
 *
 * @retval FSP_SUCCESS           Successful close.
 * @retval FSP_ERR_ASSERTION     An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN      Handle is not initialized.  Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_Close (ecm_ctrl_t const * p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    uint8_t               ecm_instance;
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_ctrl->p_cfg);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the current coreID */
    uint8_t coreID = R_BSP_GetCoreID();

    if ((0U < p_ctrl->p_cfg->int1_irq) && (FSP_INVALID_VECTOR > p_ctrl->p_cfg->int1_irq)) /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
    {
        /* Clean up interrupt source and context */
        R_BSP_IrqDisable(p_ctrl->p_cfg->int1_irq);
        R_FSP_IsrContextSet(p_ctrl->p_cfg->int1_irq, NULL);
    }

    if ((0U < p_ctrl->p_cfg->int2_irq) && (FSP_INVALID_VECTOR > p_ctrl->p_cfg->int2_irq)) /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
    {
        /* Clean up interrupt source and context */
        R_BSP_IrqDisable(p_ctrl->p_cfg->int2_irq);
        R_FSP_IsrContextSet(p_ctrl->p_cfg->int2_irq, NULL);
    }

    if (1U == p_ctrl->p_cfg->enable_feint)
    {
        /* Clean up interrupt source and context */
        R_BSP_IrqDisable(VECTOR_NUMBER_ECMFEINT);                         /* PRQA S 4332 # Advisory R-10.5 */
    }

    /* Unlock protected configuration register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (ecm_instance = 0U; ecm_instance <= BSP_FEATURE_ECM_INSTANCE; ecm_instance++)
    {
        /* Clear all error source */
        p_ctrl->p_reg_ecm0->ECMESSTC[ecm_instance].ECMESSTC = ECM_CLEAR_ERROR;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Reset the configuration of interrupt notification type */
        p_ctrl->p_reg_ecm0->ECMISCFG[ecm_instance].ECMISCFG0 = 0U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Disable all interrupt notification */
        p_ctrl->p_reg_ecm0->ECMINCFG[coreID].CFG[ecm_instance] = 0U;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Disable internal reset */
        p_ctrl->p_reg_ecm0->ECMIRCFG[ecm_instance].ECMIRCFG = 0U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Disable all error mask at output */
        p_ctrl->p_reg_ecm0->ECMEMK[ecm_instance].ECMEMK = 0U;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Disable all error trigger n Mask at output */
        p_ctrl->p_reg_ecm0->ECMETMK[p_ctrl->p_cfg->error_trigger_sig].TMK[ecm_instance] = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Clear the timer compare value */
    p_ctrl->p_reg_ecm0->ECMDTMCMP = 0U;                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Release error out */
    r_ecm_prv_release_error_out(p_ctrl);

    /* Reset to non-dynamic mode */
    p_ctrl->p_reg_ecm0->ECMEPCFG_b.ECMSL0 = ECM_PULSE_CONFIG_NON_DYNAMIC;                        /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */

    /* Reset all config of clear invalidation function */
    FSP_HARDWARE_REGISTER_WAIT((p_ctrl->p_reg_ecm0->ECMEOCCFG & R_ECM0_ECMEOCCFG_CMPW_Msk), 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_reg_ecm0->ECMEOCCFG = 0U;                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop the delay timer */
    p_ctrl->p_reg_ecm0->ECMDTMCTL_b.DTMSTP = 1U;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Confirm the delay timer is stop */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_ecm0->ECMDTMCTL_b.DTMSTACNTCLK, 0U);                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Clear error source of control block. Implement @ref ecm_api_t::errorOutClear
 *
 * Clears the requested error source status and releases the error output. The error output returns to the inactive
 * level once the last error source not masked at the output is cleared, and stays LOW while the error output clear
 * invalidation counter is running.
 *
 * @retval FSP_SUCCESS              ECM output signal to error pin successfully.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized.  Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_ErrorOutClear (ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source) /* PRQA S 1505 # Advisory R-8.7 */
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    r_ecm_prv_clear_error_out(p_ctrl, err_source);

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Generate an error is identical to a real error source. Implement @ref ecm_api_t::pseudoErrorGenerate
 *
 * @retval FSP_SUCCESS              ECM output signal to error pin successfully.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized. Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_PseudoErrorGenerate (ecm_ctrl_t const * p_api_ctrl, ecm_error_source_t err_source) /* PRQA S 1505 # Advisory R-8.7 */
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* From error source, get ECM unit */
    uint8_t ecm_instance = (uint8_t) ECM_PRV_DIV32((uint32_t) err_source);              /* PRQA S 3469 # Advisory D-4.9 */

    /* From error source, find the bit correspond with the error source in ECM module index */
    uint8_t ecm_source_idx = (uint8_t) ECM_PRV_REMAIN((uint32_t) err_source);           /* PRQA S 1841, 3469, 4542 # DP_MSR_R-10.4_UC1, Advisory D-4.9, DP_MSR_R-10.1_UC1 */

    /* Allow to access protected register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate the pseudo error that control block hold */
    p_ctrl->p_reg_ecm0->ECMPE[ecm_instance].ECMPE |= (uint32_t) (1U << ecm_source_idx); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implement @ref ecm_api_t::callbackSet
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 *********************************************************************************************************************/
fsp_err_t R_ECM_CallbackSet (ecm_ctrl_t const          * p_api_ctrl,                         /* PRQA S 1505 # Advisory R-8.7 */
                             void (                    * p_callback)(ecm_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                             void const * const          p_context,
                             ecm_callback_args_t * const p_callback_memory)
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */

#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Delay timer starts
 *
 * @retval  FSP_SUCCESS                  Start delay timer successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 *********************************************************************************************************************/
fsp_err_t R_ECM_DelayTimerStart (ecm_ctrl_t const * p_api_ctrl)        /* PRQA S 1505 # Advisory R-8.7 */
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Allow to access protected register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Start delay timer */
    p_ctrl->p_reg_ecm0->ECMDTMCTL_b.DTMSTA = 1U;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for delay timer to start */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_ecm0->ECMDTMCTL_b.DTMSTACNTCLK, 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop request for delay timer is in progress
 *
 * @retval  FSP_SUCCESS                  Stop delay timer successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ECM_DelayTimerStop (ecm_ctrl_t const * p_api_ctrl)         /* PRQA S 1505 # Advisory R-8.7 */
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Allow to access protected register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop the delay timer */
    p_ctrl->p_reg_ecm0->ECMDTMCTL_b.DTMSTP = 1U;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Confirm the delay timer is stop */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg_ecm0->ECMDTMCTL_b.DTMSTACNTCLK, 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Check internal reset event
 *
 * @retval  FSP_SUCCESS                  Get event successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 *********************************************************************************************************************/
fsp_err_t R_ECM_InternalResetCheck (ecm_event_t * event) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != event);
#endif

    /* System reset by ECM has occurred */
    if (BSP_RESET_ECM_APPLICATION == R_BSP_McuResetGetFlags())
    {
        *event = ECM_EVENT_INTERNAL_RESET;
    }
    else
    {
        *event = ECM_EVENT_NONE;
    }

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * ECM Loopback Test using PPR register. Implement @ref ecm_api_t::loopbackExecute
 *
 * @retval FSP_SUCCESS              ECM output signal to error pin successfully.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized. Call R_ECM_Open to initialize the control block.
 * @retval FSP_ERR_ECM_LOOPBACK_TEST_FAIL Loopback test failed, ERROROUT pin state is not as expected.
 *********************************************************************************************************************/
fsp_err_t R_ECM_LoopbackExecute (ecm_ctrl_t const * p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    uint8_t               ecm_instance;
    uint8_t               cnt;
    fsp_err_t             err    = FSP_SUCCESS;
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    bool regValuePPR = false;

    /* Allow to access protected register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Read PPR. R_ECM_Open releases the error output, so a healthy module reads HIGH here */
    regValuePPR = r_ecm_read_error_out_pin_state(p_ctrl);
    if (true != regValuePPR)
    {
        err = FSP_ERR_ECM_LOOPBACK_TEST_FAIL;
    }

    /* Clear the all error sources of the error pin output. */
    for (ecm_instance = 0U; ecm_instance <= BSP_FEATURE_ECM_INSTANCE; ecm_instance++)
    {
        p_ctrl->p_reg_ecm0->ECMESSTC[ecm_instance].ECMESSTC = ECM_CLEAR_ERROR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Release ERROROUT to HIGH level */
    r_ecm_prv_release_error_out(p_ctrl);

    /* Wait for a while to ensure the ERROROUT pin is set to HIGH level */
    R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MICROSECONDS);

    /* Read ECM ERROROUT signal and check for state HIGH for 5 times */
    for (cnt = 0U; cnt < 5U; cnt++)    /* PRQA S 1862 # DP_MSR_R-10.4_UC1 */
    {
        regValuePPR = r_ecm_read_error_out_pin_state(p_ctrl);
    }

    if (true != regValuePPR)
    {
        err = FSP_ERR_ECM_LOOPBACK_TEST_FAIL;
    }

    /* ERROROUT pin is set to LOW level */
    p_ctrl->p_reg_ecmc0->ECMMESET = R_ECMM0_ECMMESET_ECMMEST_Msk; /* PRQA S 0662, 1257 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    p_ctrl->p_reg_ecmm0->ECMMESET = R_ECMM0_ECMMESET_ECMMEST_Msk; /* PRQA S 0662, 1257 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */

    /* Wait for a while to ensure the ERROROUT pin is set to LOW level */
    R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MICROSECONDS);

    /* Read ECM ERROROUT signal and check for state LOW */
    regValuePPR = r_ecm_read_error_out_pin_state(p_ctrl);
    if (false != regValuePPR)
    {
        err = FSP_ERR_ECM_LOOPBACK_TEST_FAIL;
    }

    /* Clear the all error sources of the error pin output. */
    for (ecm_instance = 0U; ecm_instance <= BSP_FEATURE_ECM_INSTANCE; ecm_instance++)
    {
        p_ctrl->p_reg_ecm0->ECMESSTC[ecm_instance].ECMESSTC = ECM_CLEAR_ERROR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/******************************************************************************************************************//**
 * ECM incorporates error source status registers, which can be used to confirm the error status from the
 * error flag. ECM can capture the error source without own clock. Implement @ref ecm_api_t::errorStatusRead
 *
 * @retval FSP_SUCCESS              ECM read error source status successfully.
 * @retval FSP_ERR_ASSERTION        An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN         Handle is not initialized. Call R_ECM_Open to initialize the control block.
 *********************************************************************************************************************/
fsp_err_t R_ECM_ErrorStatusRead (ecm_ctrl_t const  * p_api_ctrl,       /* PRQA S 1505 # Advisory R-8.7 */
                                 ecm_error_source_t  err_source,
                                 ecm_error_state_t * p_err_state)
{
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if ECM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ECM_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Error not occurred */
    *p_err_state = ECM_ERROR_STATE_NOT_OCCURRED;

    /* From error source, get ECM unit */
    uint8_t ecm_instance = (uint8_t) ECM_PRV_DIV32((uint32_t) err_source);                            /* PRQA S 3469 # Advisory D-4.9 */

    /* From error source, find the bit correspond with the error source in ECM module index */
    uint8_t  ecm_source_idx = (uint8_t) ECM_PRV_REMAIN((uint32_t) err_source);                        /* PRQA S 1841, 3469, 4542 # DP_MSR_R-10.4_UC1, Advisory D-4.9, DP_MSR_R-10.1_UC1 */
    uint32_t idx_match      = ((uint32_t) 1U << ecm_source_idx);                                      /* PRQA S 4543 # DP_MSR_R-10.1_UC1 */

    /* Read error status from checker */
    uint32_t ecm_checker_status = p_ctrl->p_reg_ecmc0->ECMMESSTR[ecm_instance].ECMMESSTR & idx_match; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Read error status from master */
    uint32_t ecm_master_status = p_ctrl->p_reg_ecmm0->ECMMESSTR[ecm_instance].ECMMESSTR & idx_match;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Combine master/checker error flags. */
    uint32_t combined_status = ecm_master_status & ecm_checker_status;

    /* Determine error source */
    if (idx_match == combined_status)
    {
        *p_err_state = ECM_ERROR_STATE_OCCURRED;
    }
    else if (idx_match == ecm_master_status)
    {
        *p_err_state = ECM_ERROR_STATE_MASTER_OCCURRED;
    }
    else if (idx_match == ecm_checker_status)
    {
        *p_err_state = ECM_ERROR_STATE_CHECKER_OCCURRED;
    }
    else
    {
        *p_err_state = ECM_ERROR_STATE_NOT_OCCURRED;
    }

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * @} (end addtogroup ECM)
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Private Functions
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * @brief Private function to clear error output
 *
 * @param[in] p_ctrl     Pointer to Control block structure
 * @param[in] err_source Error source to clear
 *
 *********************************************************************************************************************/
static void r_ecm_prv_clear_error_out (ecm_instance_ctrl_t * p_ctrl, ecm_error_source_t err_source) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* From error source, get ECM unit */
    uint8_t ecm_instance = (uint8_t) ECM_PRV_DIV32(err_source);                                     /* PRQA S 3469, 4393, 4523 # Advisory D-4.9, DP_MSR_R-10.8_UC1, DP_MSR_R-10.1_UC1 */

    /* From error source, find the bit correspond with the error source in ECM module index */
    uint8_t ecm_source_idx = (uint8_t) ECM_PRV_REMAIN(err_source);                                  /* PRQA S 3469, 4393, 4522, 4542 # Advisory D-4.9, DP_MSR_R-10.8_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Allow to access protected register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear only the error source that control block hold */
    p_ctrl->p_reg_ecm0->ECMESSTC[ecm_instance].ECMESSTC = ((uint32_t) 1U << ecm_source_idx);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Release the error output, otherwise ERROROUT stays LOW after the error source is cleared */
    r_ecm_prv_release_error_out(p_ctrl);

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/******************************************************************************************************************//**
 * @brief     Release the error output to inactive HIGH.
 * @param[in] p_ctrl     Pointer to Control block structure
 *********************************************************************************************************************/
static void r_ecm_prv_release_error_out (ecm_instance_ctrl_t * p_ctrl)            /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Mask ECM compare error before writing the clear trigger */
    p_ctrl->p_reg_ecm0->ECMPEM = R_ECM0_ECMPEM_MSKM_Msk | R_ECM0_ECMPEM_MSKC_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Release error output on both master and checker */
    p_ctrl->p_reg_ecmc0->ECMMECLR = R_ECMM0_ECMMECLR_ECMMECT_Msk;                 /* PRQA S 0662, 1257 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    p_ctrl->p_reg_ecmm0->ECMMECLR = R_ECMM0_ECMMECLR_ECMMECT_Msk;                 /* PRQA S 0662, 1257 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */

    /* Allow the error output to settle before unmasking */
    R_BSP_SoftwareDelay(ECM_ERROR_OUT_SETTLE_US, BSP_DELAY_UNITS_MICROSECONDS);

    /* Unmask ECM compare error */
    p_ctrl->p_reg_ecm0->ECMPEM = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/******************************************************************************************************************//**
 * @brief Configure error sources with following features:
 *
 *  Select interrupt notification type
 *  Enable or disable interrupt notification
 *  Enable or disable internal reset
 *  Configure to apply error mask at output
 *  Configure Error pin ERROROUT behaviour according to Pulse Configuration (dynamic or non-dynamic mode)
 *
 * @param[in] p_ctrl    Pointer to ECM instance of Control block
 *
 *********************************************************************************************************************/
static void r_ecm_config_error_source (ecm_instance_ctrl_t * p_ctrl)
{
    uint8_t ecm_instance;

    /* Get the current coreID */
    uint8_t coreID = R_BSP_GetCoreID();

    /* Unlock protected configuration register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (ecm_instance = 0; ecm_instance <= BSP_FEATURE_ECM_INSTANCE; ecm_instance++)
    {
        /* Clear all error before ECM start to work */
        p_ctrl->p_reg_ecm0->ECMESSTC[ecm_instance].ECMESSTC = ECM_CLEAR_ERROR;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure interrupt notification type */
        p_ctrl->p_reg_ecm0->ECMISCFG[ecm_instance].ECMISCFG0 = p_ctrl->p_cfg->int_type[ecm_instance];         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure interrupt notification enable */
        p_ctrl->p_reg_ecm0->ECMINCFG[coreID].CFG[ecm_instance] = p_ctrl->p_cfg->int_notify[ecm_instance];     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Delay timer configuration */
        p_ctrl->p_reg_ecm0->ECMDTMCFG[ecm_instance].ECMDTMCFG = p_ctrl->p_cfg->delay_timer_cfg[ecm_instance]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure internal reset */
        p_ctrl->p_reg_ecm0->ECMIRCFG[ecm_instance].ECMIRCFG = p_ctrl->p_cfg->internal_reset[ecm_instance];    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure to use error mask at output */
        p_ctrl->p_reg_ecm0->ECMEMK[ecm_instance].ECMEMK = p_ctrl->p_cfg->err_mask[ecm_instance];              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure error trigger n mask at output */
        p_ctrl->p_reg_ecm0->ECMETMK[p_ctrl->p_cfg->error_trigger_sig].TMK[ecm_instance] =                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          p_ctrl->p_cfg->err_trigger[
            ecm_instance];
    }

    /* Set timer compare value for delay timer */
    p_ctrl->p_reg_ecm0->ECMDTMCMP = p_ctrl->p_cfg->delay_timer_compare_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure Error pin ERROROUT behaviour according to Pulse Configuration */
    r_ecm_dynamic_operation(p_ctrl);

    /* Unlock before writing ECMEOCCFG  */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for any prior write to complete */
    FSP_HARDWARE_REGISTER_WAIT((p_ctrl->p_reg_ecm0->ECMEOCCFG & R_ECM0_ECMEOCCFG_CMPW_Msk), 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write the compare value and the enable bit in one 32-bit access */
    p_ctrl->p_reg_ecm0->ECMEOCCFG =                                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    (uint32_t) ((p_ctrl->p_cfg->clear_invalidation_clk_cycles &
                                                 ECM_INVALIDATION_CLOCK_CYCLES_MASK) |
                                                (((uint32_t) p_ctrl->p_cfg->clear_invalidation <<
                                                  R_ECM0_ECMEOCCFG_EOCIEN_Pos) &
                                                 R_ECM0_ECMEOCCFG_EOCIEN_Msk));

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/******************************************************************************************************************//**
 * @brief Configure Error pin ERROROUT behaviour according to Pulse Configuration (dynamic or non-dynamic mode)
 *
 * @param[in] p_ctrl    Pointer to ECM instance of Control block
 *
 *********************************************************************************************************************/
static void r_ecm_dynamic_operation (ecm_instance_ctrl_t * p_ctrl)         /* PRQA S 3673 # Advisory R-8.13 */
{
    uint8_t            ecm_instance;
    ecm_pulse_config_t mode = p_ctrl->p_cfg->dynamic_mode;

    /* Unlock protected configuration register */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PERMIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear error out status*/
    for (ecm_instance = 0; ecm_instance <= BSP_FEATURE_ECM_INSTANCE; ecm_instance++)
    {
        p_ctrl->p_reg_ecm0->ECMESSTC[ecm_instance].ECMESSTC = ECM_CLEAR_ERROR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (ECM_PULSE_CONFIG_DYNAMIC == mode)                                      // Pulse configuration dynamic
    {
        /* Release the error output to the high level before ECMSL0 selects dynamic mode */
        r_ecm_prv_release_error_out(p_ctrl);

        p_ctrl->p_reg_ecm0->ECMEPCFG_b.ECMSL0 = ECM_PULSE_CONFIG_DYNAMIC; /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    }
    else                                                                  // Pulse configuration non - dynamic
    {
        /* Release the error output latched at reset, before ECMSL0 selects the pulse configuration */
        r_ecm_prv_release_error_out(p_ctrl);

        p_ctrl->p_reg_ecm0->ECMEPCFG_b.ECMSL0 = ECM_PULSE_CONFIG_NON_DYNAMIC;               /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    }

    /* Access to protected register is prohibited */
    p_ctrl->p_reg_ecm0->ECMKCPROT = ECM_ACCESS_PROTECTED_REGISTER_PREVENT;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ECM instance control block
 * @param[in]     p_arg      Pointer to argument on stack
 *
 *********************************************************************************************************************/
static void r_ecm_call_callback (ecm_instance_ctrl_t * p_ctrl, ecm_callback_args_t * p_arg) /* PRQA S 3673 # Advisory R-8.13 */
{
    ecm_callback_args_t   args;
    ecm_callback_args_t * p_args_mem = p_ctrl->p_callback_memory;

    /* If there is no user provided to callback memory, this pointer will point to local arguments (on stack) */
    if (NULL == p_args_mem)
    {
        /* Store on stack */
        p_args_mem = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_mem;
    }

    p_args_mem->p_context       = p_ctrl->p_context;
    p_args_mem->interrupt_event = p_arg->interrupt_event;
    p_args_mem->error_source    = p_arg->error_source;

    p_ctrl->p_callback(p_args_mem);
    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/******************************************************************************************************************//**
 * Get error source number and maskable interrupt type.
 *
 * @param[out] p_err_src_int_type Pointer to structure contain interrupt type and error source number
 *
 *********************************************************************************************************************/
static void r_ecm_prv_get_err_src_and_int_type (ecm_err_src_int_type_t * p_err_src_int_type)
{
    uint8_t                 ecm_instance;
    R_ECM0_Type volatile  * ecm0_reg  = (R_ECM0_Type *) R_ECM0;   /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */
    R_ECMM0_Type volatile * ecmm0_reg = (R_ECMM0_Type *) R_ECMM0; /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */
    R_ECMM0_Type volatile * ecmc0_reg = (R_ECMM0_Type *) R_ECMC0; /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    /* Run for loop to find the bit relate to error source */
    for (ecm_instance = 0U; ecm_instance <= BSP_FEATURE_ECM_INSTANCE; ecm_instance++)
    {
        /* To store new shift bit value in while loop */
        uint32_t ecm_master_status  = ecmm0_reg->ECMMESSTR[ecm_instance].ECMMESSTR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        uint32_t ecm_checker_status = ecmc0_reg->ECMMESSTR[ecm_instance].ECMMESSTR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Combine master/checker error flags. */
        uint32_t combined_status = ecm_master_status | ecm_checker_status;

        /* If this register not equal ECM_ERROR_FLAG_NOT_RAISE, it means error flag had been raised */
        if (ECM_ERROR_FLAG_NOT_RAISE != combined_status)
        {
            uint32_t error_bit = 0U;

            /* Get bit correspond error source number */
            error_bit = SCH1R(combined_status) - 1U;                                                                 /* PRQA S 1820, 3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */

            /* Get error source number */
            p_err_src_int_type->err_src = (ecm_error_source_t) ((ecm_instance * ECM_BITS_PER_INSTANCE) + error_bit); /* PRQA S 1891, 4342, 4394 # Advisory R-10.6, Advisory R-10.5, DP_MSR_R-10.8_UC1 */

            uint32_t iscfg = 0U;

            /* Determine interrupt type from ECMISCFG */
            iscfg = ecm0_reg->ECMISCFG[ecm_instance].ECMISCFG0;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_err_src_int_type->int_type = (ecm_interrupt_type_t) ((iscfg >> error_bit) & 0x01U); /* PRQA S 4342, 4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */
        }
    }
}

/******************************************************************************************************************//**
 * @brief Private function to read ERROROUT Signal
 *
 * @param[in] p_ctrl    Pointer to Control block structure
 *
 * @retval    true      Pin level is HIGH.
 * @retval    false     Pin level is LOW.
 *
 *********************************************************************************************************************/
static bool r_ecm_read_error_out_pin_state (ecm_instance_ctrl_t * p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* If valid ERROROUT pin is configured, read it using BSP I/O API */
    bsp_io_level_t pin_level = BSP_IO_LEVEL_LOW;

    /* If valid ERROROUT pin is configured, read it using BSP I/O API */
    if (ECM_ERROROUT_PIN_NONE != p_ctrl->p_cfg->errorout_pin)                    /* PRQA S 4342 # Advisory R-10.5 */
    {
        pin_level = (bsp_io_level_t) R_BSP_PinRead(p_ctrl->p_cfg->errorout_pin); /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Return the error status based on the pin level */
    return (BSP_IO_LEVEL_LOW == pin_level) ? false : true;
}

#if ECM_CFG_PARAM_CHECKING_ENABLE

/******************************************************************************************************************//**
 * Parameter checking of R_ECM_Open.
 *
 * @param[in]   p_ctrl                    Pointer to control structure.
 * @param[in]   p_cfg                     Pointer to configuration structure. All elements of the structure must be
 *                                        set by user.
 *
 * @retval FSP_SUCCESS                    Input Parameters are Valid.
 * @retval FSP_ERR_ASSERTION              An input parameter is invalid.
 * @retval FSP_ERR_IRQ_BSP_DISABLED       Callback is NULL and the IRQ is not enabled.
 * @retval FSP_ERR_ALREADY_OPEN           The control structure is already opened.
 *********************************************************************************************************************/
static fsp_err_t r_ecm_open_parameter_checking (ecm_instance_ctrl_t * p_ctrl, ecm_cfg_t const * const p_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(ECM_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
    if ((NULL != p_cfg->p_callback))
    {
        FSP_ERROR_RETURN(((0U < p_cfg->int1_irq) && (FSP_INVALID_VECTOR >= p_cfg->int1_irq)), FSP_ERR_IRQ_BSP_DISABLED); /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
        FSP_ERROR_RETURN(((0U < p_cfg->int2_irq) && (FSP_INVALID_VECTOR >= p_cfg->int2_irq)), FSP_ERR_IRQ_BSP_DISABLED); /* PRQA S 1880 # DP_MSR_R-10.4_UC1 */
    }

    return FSP_SUCCESS;
}

#endif

/**********************************************************************************************************************
 * ECM ISR
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * ECM Maskable (EI level) ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 *********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ecm_maskable_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;
    ecm_callback_args_t    args;
    ecm_err_src_int_type_t err_src_int_type;

    /* Get control block from IRQ number */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear IRQ so the interrupt not triggered again */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    ecm_instance_ctrl_t * p_ctrl = (ecm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Get error source and interrupt type */
    r_ecm_prv_get_err_src_and_int_type(&err_src_int_type);

    /* Point to error source address to dereference at callback */
    args.error_source    = (uint32_t) err_src_int_type.err_src;
    args.interrupt_event = ECM_EVENT_INT_2;

    /* Clear the error source status */
    r_ecm_prv_clear_error_out(p_ctrl, err_src_int_type.err_src);

    /* Invoke the callback function if it is set. */
    if (NULL != p_ctrl->p_callback)
    {
        /* Call callback with provided error source and interrupt type */
        r_ecm_call_callback(p_ctrl, &args);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE;
}

/*******************************************************************************************************************//**
 * ECM Maskable (FE level) interrupt.
 **********************************************************************************************************************/
static void ecm_maskable_feint (bsp_grp_irq_t irq)
{
    ecm_callback_args_t    args;
    ecm_err_src_int_type_t err_src_int_type;

    FSP_PARAMETER_NOT_USED(irq);

    /* Clear pending flag */
    R_BSP_IrqStatusClear((IRQn_Type) VECTOR_NUMBER_ECMFEINT); /* PRQA S 4332 # Advisory R-10.5 */

    /* Get error source and interrupt type. */
    r_ecm_prv_get_err_src_and_int_type(&err_src_int_type);

    /* Point to error source address to dereference at callback */
    args.error_source    = (uint32_t) err_src_int_type.err_src;
    args.interrupt_event = ECM_EVENT_INT_1;

    /* Clear the error source status, as the maskable interrupt handler does. Without this the error source stays
     * set and the error output stays at the active level after the error has been reported. */
    r_ecm_prv_clear_error_out(gp_ecm_ctrl, err_src_int_type.err_src);

    /* Invoke the callback function if it is set. */
    if (NULL != gp_ecm_ctrl->p_callback)
    {
        /* Call callback with provided error source and interrupt type */
        r_ecm_call_callback(gp_ecm_ctrl, &args);
    }
}
