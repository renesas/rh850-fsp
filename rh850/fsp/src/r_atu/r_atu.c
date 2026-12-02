/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "r_atu.h"                     /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#if ATU_CFG_TIMERA_OVERFLOW_ENABLE
 #include "r_atu_timera.h"
#endif
#if ATU_CFG_TIMERC_OVERFLOW_ENABLE
 #include "r_atu_timerc.h"
#endif
#if ATU_CFG_TIMERD_OVERFLOW_ENABLE
 #include "r_atu_timerd.h"
#endif
#if ATU_CFG_TIMERF_OVERFLOW_ENABLE
 #include "r_atu_timerf.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATU" in ASCII, used to determine if channel is open. */
#define ATU_OPEN            (0x41545500U)
#define ATU_TIMERA_OPEN     (0x41545541U)
#define ATU_TIMERC_OPEN     (0x41545543U)
#define ATU_TIMERD_OPEN     (0x41545544U)
#define ATU_TIMERF_OPEN     (0x41545546U)

#define ATUENR_PSCE_Pos     (0UL)      /*!< PSCE (Bit 0)  */
#define ATUENR_TCE_Pos      (3UL)      /*!< TCE (Bit 3)  */
#define ATUENR_TDE_Pos      (4UL)      /*!< TDE (Bit 4)  */
#define ATUENR_TEE_Pos      (5UL)      /*!< TEE (Bit 5)  */
#define ATUENR_TFE_Pos      (6UL)      /*!< TFE (Bit 6)  */
#define ATUENR_TGE_Pos      (7UL)      /*!< TGE (Bit 7)  */
#define CBCNT_CB4EG_Pos     (4UL)      /*!< CB4EG (Bit 4)  */
#define CBCNT_CB5SEL_Pos    (2UL)      /*!< CB5SEL (Bit 2)  */
#define NCMR_NCCSEL_Pos     (7UL)      /*!< NCCSEL (Bit 7)  */
#define NCMR_NCMSEL_Pos     (4UL)      /*!< NCMSEL (Bit 4)  */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
static void r_atu_common_open(atu_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static void r_atu_hardware_initialize(atu_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static void r_atu_apply_noise_mode(uint8_t                      * p_ncmr,
                                   atu_noise_cancellation_scope_t scope,
                                   atu_noise_cancellation_mode_t  noise_mode,
                                   uint8_t                        ncm_bit_pos);

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU implementation of timer interface. */
const timer_api_t g_timer_on_atu =     /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = R_ATU_Open,         /* PRQA S 3635 # Advisory R-17.12 */
    .start       = R_ATU_Start,        /* PRQA S 3635 # Advisory R-17.12 */
    .stop        = R_ATU_Stop,         /* PRQA S 3635 # Advisory R-17.12 */
    .enable      = R_ATU_Enable,       /* PRQA S 3635 # Advisory R-17.12 */
    .disable     = R_ATU_Disable,      /* PRQA S 3635 # Advisory R-17.12 */
    .reset       = R_ATU_Reset,        /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet     = R_ATU_InfoGet,      /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = R_ATU_StatusGet,    /* PRQA S 3635 # Advisory R-17.12 */
    .close       = R_ATU_Close,        /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = R_ATU_CallbackSet,  /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU implementation of the general timer can accept an atu_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_instance_ctrl_t * p_instance_ctrl = (atu_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initializes control structure. */
    r_atu_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU. */
    r_atu_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = ATU_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_Stop is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Stop (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_Start is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Start (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_Reset is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Reset (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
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
fsp_err_t R_ATU_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                             void (                      * p_callback)(timer_callback_args_t * args),
                             void * const                  p_context,
                             timer_callback_args_t * const p_callback_memory)
{
    atu_instance_ctrl_t * p_ctrl = (atu_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_CFG_PARAM_CHECKING_ENABLE                                      /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ATU_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_callback);
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_InfoGet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_StatusGet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Disables the ATU Common module and clears common configuration registers.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_Close (timer_ctrl_t * const p_ctrl)                         /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t             err             = FSP_SUCCESS;
    atu_instance_ctrl_t * p_instance_ctrl = (atu_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable timer operation. */
    p_instance_ctrl->p_reg->ATUENR = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* Clear Noise Cancellation Mode Register */
    p_instance_ctrl->p_reg->NCMR = 0U;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->CBCNT = 0U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR0 = 0U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR1 = 0U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR2 = 0U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR3 = 0U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable interrupts. */
    if (p_instance_ctrl->p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
    }

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_common_open (atu_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Get base address of the ATU Common module. */
    uint32_t base_address;
    base_address = (uint32_t) R_ATU_COMMON;                      /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */

    /* Set base address of ATU Common module */
    p_instance_ctrl->p_reg = (R_ATU_COMMON_Type *) base_address; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_hardware_initialize (atu_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save pointer to extended configuration structure. */
    atu_extended_cfg_t * p_extend = (atu_extended_cfg_t *) p_cfg->p_extend;                                          /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* ATU Master Enable Register */
    uint8_t atuenr_value = (0U);

    /* Set Prescaler enable bit. */
    atuenr_value |= (p_extend->atu_prescaler << ATUENR_PSCE_Pos);

    /* Set Timer C enable bit. */
    atuenr_value |= (p_extend->atu_timerc << ATUENR_TCE_Pos);

    /* Set Timer D enable bit. */
    atuenr_value |= (p_extend->atu_timerd << ATUENR_TDE_Pos);

    /* Set Timer E enable bit. */
    atuenr_value |= (p_extend->atu_timere << ATUENR_TEE_Pos);

    /* Set Timer F enable bit. */
    atuenr_value |= (p_extend->atu_timerf << ATUENR_TFE_Pos);

    /* Set Timer G enable bit. */
    atuenr_value |= (p_extend->atu_timerg << ATUENR_TGE_Pos);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Write setting data to ATUENR register. */
    p_instance_ctrl->p_reg->ATUENR = atuenr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* Clock Bus Control Register */
    uint8_t cbcnt_value = (0U);

    /* Set Clock bus 4 edge select bits. */
    cbcnt_value |= (uint8_t) ((uint32_t) p_extend->clock_bus_4_edge << CBCNT_CB4EG_Pos);

    /* Set Clock bus 5 source select bit. */
    cbcnt_value |= (uint8_t) ((uint32_t) p_extend->clock_bus_5_source << CBCNT_CB5SEL_Pos);

    /* Set Clock bus 5 edge select bits. */
    cbcnt_value |= (uint8_t) p_extend->clock_bus_5_edge;

    /* Write setting data to CBCNT register. */
    p_instance_ctrl->p_reg->CBCNT = cbcnt_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Noise Cancellation Mode Register. */
    uint8_t ncmr_value = (0U);

    /* Set Noise canceler counter clock select bit. */
    ncmr_value |= (uint8_t) ((uint8_t) p_extend->noise_canceler_counter_clock << NCMR_NCCSEL_Pos);

    /* Apply configured noise cancellation mode for Timer A/C/F. */
    r_atu_apply_noise_mode(&ncmr_value, p_extend->noise_cancellation_scope, p_extend->timer_noise_cancellation_mode,
                           (uint8_t) R_ATU_COMMON_NCMR_NCMA_Pos);

    /* Write setting data to NCMR register. */
    p_instance_ctrl->p_reg->NCMR = ncmr_value;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set prescaler divider values. */
    p_instance_ctrl->p_reg->PSCR0 = p_extend->clk0_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR1 = p_extend->clk1_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR2 = p_extend->clk2_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->PSCR3 = p_extend->clk3_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Applies the configured noise cancellation mode to the specified NCMR bit.
 *
 * @param[in,out] p_ncmr       Pointer to the NCMR register value to update.
 * @param[in]     scope        Noise cancellation scope setting.
 * @param[in]     noise_mode   Selected noise cancellation mode.
 * @param[in]     ncm_bit_pos  Target NCMR mode bit position for the timer.
 **********************************************************************************************************************/
static void r_atu_apply_noise_mode (uint8_t                      * p_ncmr,
                                    atu_noise_cancellation_scope_t scope,
                                    atu_noise_cancellation_mode_t  noise_mode,
                                    uint8_t                        ncm_bit_pos)
{
    if (ATU_NOISE_CANCELLATION_SCOPE_ALL_CHANNELS != scope)
    {
        /* When individual scope is selected, the common NCMR mode bit is cleared. */
        *p_ncmr &= (uint8_t) ~(1U << ncm_bit_pos);

        return;
    }

    switch (noise_mode)
    {
        case ATU_NOISE_CANCELLATION_PREMATURE_TRANSITION:
        {
            *p_ncmr &= (uint8_t) ~(1U << ncm_bit_pos);
            break;
        }

        case ATU_NOISE_CANCELLATION_MINIMUM_TIME_AT_LEVEL:
        {
            *p_ncmr |= (uint8_t) (1U << ncm_bit_pos);
            *p_ncmr &= (uint8_t) ~(1U << NCMR_NCMSEL_Pos);
            break;
        }

        case ATU_NOISE_CANCELLATION_LEVEL_ACCUMULATION:
        {
            *p_ncmr |= (uint8_t) (1U << ncm_bit_pos);
            *p_ncmr |= (uint8_t) (1U << NCMR_NCMSEL_Pos);
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}

#if (ATU_CFG_TIMERA_OVERFLOW_ENABLE || ATU_CFG_TIMERC_OVERFLOW_ENABLE || ATU_CFG_TIMERD_OVERFLOW_ENABLE || \
     ATU_CFG_TIMERF_OVERFLOW_ENABLE)

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATU instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_atu_call_callback (atu_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Setup parameters for the user-supplied callback function. */
    timer_callback_args_t callback_args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    timer_callback_args_t * p_args = p_ctrl->p_callback_memory;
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

    p_args->event     = event;
    p_args->capture   = capture;
    p_args->p_context = p_ctrl->p_context;

    p_ctrl->p_callback(p_args);

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = callback_args;
    }
}

#endif

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    atu_instance_ctrl_t * p_instance_ctrl = (atu_instance_ctrl_t *) R_FSP_IsrContextGet(irq);        /* PRQA S 0316 # Advisory R-11.5 */
    atu_extended_cfg_t  * p_extend        = (atu_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
#if (ATU_CFG_TIMERA_OVERFLOW_ENABLE || ATU_CFG_TIMERC_OVERFLOW_ENABLE || ATU_CFG_TIMERD_OVERFLOW_ENABLE || \
     ATU_CFG_TIMERF_OVERFLOW_ENABLE)
    uint32_t      capture = 0U;
    timer_event_t event   = TIMER_EVENT_CYCLE_END;
#endif

    /* Find the source of overflow interrupt */
    for (uint8_t i = 0; i < ATU_MAX_OVERFLOW_INSTANCES; i++) /* PRQA S 0771, 1710 # Advisory R-15.4, Advisory D-4.5 */
    {
        timer_instance_t const * p_instance = p_extend->p_overflow_instances[i];

        if (p_instance == NULL)
        {
            /* Reached the end of the overflow list */
            break;
        }

#if ATU_CFG_TIMERA_OVERFLOW_ENABLE

        /* Determine sub timer */
        if (p_instance->p_api == &g_timer_on_atu_timera)
        {
            atu_timera_instance_ctrl_t * p_timera_instance_ctrl = (atu_timera_instance_ctrl_t *) p_instance->p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

            /* Check if the instance Timer A open */
            if (p_timera_instance_ctrl->open == ATU_TIMERA_OPEN)
            {
                /* Get overflow flag. */
                uint8_t timera_overflow_flag = p_timera_instance_ctrl->p_reg->TSRA_b.OVFA; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timera_overflow_flag)
                {
                    p_timera_instance_ctrl->p_reg->TSCRA_b.OVFCA = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    /* Invoke the callback function if it is set. */
                    if (NULL != p_instance_ctrl->p_callback)
                    {
                        r_atu_call_callback(p_instance_ctrl, event, capture);
                    }

                    break;
                }
            }
        }
#endif

#if ATU_CFG_TIMERC_OVERFLOW_ENABLE
        if (p_instance->p_api == &g_timer_on_atu_timerc)
        {
            atu_timerc_instance_ctrl_t * p_timerc_instance_ctrl = (atu_timerc_instance_ctrl_t *) p_instance->p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

            /* Check if the instance Timer C open */
            if (p_timerc_instance_ctrl->open == ATU_TIMERC_OPEN)
            {
                atu_timerc_extended_cfg_t * p_timerc_extend =                                                        /* PRQA S 3678 # Advisory R-8.13 */
                                                              (atu_timerc_extended_cfg_t *) p_timerc_instance_ctrl-> /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
                                                              p_cfg->p_extend;

                /* Get overflow flag. */
                uint8_t timerc_overflow_flag =
                    p_timerc_instance_ctrl->p_reg->SB[p_timerc_extend->subblock].TSRC_b.OVFCx; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timerc_overflow_flag)
                {
                    p_timerc_instance_ctrl->p_reg->SB[p_timerc_extend->subblock].TSCRC_b.OVFCCx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    /* Invoke the callback function if it is set. */
                    if (NULL != p_instance_ctrl->p_callback)
                    {
                        r_atu_call_callback(p_instance_ctrl, event, capture);
                    }

                    break;
                }
            }
        }
#endif

#if ATU_CFG_TIMERD_OVERFLOW_ENABLE
        if (p_instance->p_api == &g_timer_on_atu_timerd)
        {
            atu_timerd_instance_ctrl_t * p_timerd_instance_ctrl = (atu_timerd_instance_ctrl_t *) p_instance->p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

            /* Check if the instance Timer D open */
            if (p_timerd_instance_ctrl->open == ATU_TIMERD_OPEN)
            {
                atu_timerd_extended_cfg_t * p_timerd_extend =                                                        /* PRQA S 3678 # Advisory R-8.13 */
                                                              (atu_timerd_extended_cfg_t *) p_timerd_instance_ctrl-> /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
                                                              p_cfg->p_extend;

                /* Get overflow flag. */
                uint8_t timerd_overflow1_flag =
                    p_timerd_instance_ctrl->p_reg->SB[p_timerd_extend->subblock].TSRD_b.OVF1Dx; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timerd_overflow1_flag)
                {
                    p_timerd_instance_ctrl->p_reg->SB[p_timerd_extend->subblock].TSCRD_b.OVFC1Dx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                uint8_t timerd_overflow2_flag =
                    p_timerd_instance_ctrl->p_reg->SB[p_timerd_extend->subblock].TSRD_b.OVF2Dx;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timerd_overflow2_flag)
                {
                    p_timerd_instance_ctrl->p_reg->SB[p_timerd_extend->subblock].TSCRD_b.OVFC2Dx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if ((1U == timerd_overflow1_flag) || (1U == timerd_overflow2_flag))
                {
                    /* Invoke the callback function if it is set. */
                    if (NULL != p_instance_ctrl->p_callback)
                    {
                        r_atu_call_callback(p_instance_ctrl, event, capture);
                    }

                    break;
                }
            }
        }
#endif

#if ATU_CFG_TIMERF_OVERFLOW_ENABLE
        if (p_instance->p_api == &g_timer_on_atu_timerf)
        {
            atu_timerf_instance_ctrl_t * p_timerf_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_instance->p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

            /* Check if the instance Timer C open */
            if (p_timerf_instance_ctrl->open == ATU_TIMERF_OPEN)
            {
                atu_timerf_extended_cfg_t * p_timerf_extend =                                                        /* PRQA S 3678 # Advisory R-8.13 */
                                                              (atu_timerf_extended_cfg_t *) p_timerf_instance_ctrl-> /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
                                                              p_cfg->p_extend;

                /* Get overflow flag A. */
                uint8_t timerf_overflowa_flag =
                    p_timerf_instance_ctrl->p_reg->SB[p_timerf_extend->subblock].TSRF_b.OVFAFx; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timerf_overflowa_flag)
                {
                    p_timerf_instance_ctrl->p_reg->SB[p_timerf_extend->subblock].TSCRF_b.OVFCAFx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                /* Get overflow flag B. */
                uint8_t timerf_overflowb_flag =
                    p_timerf_instance_ctrl->p_reg->SB[p_timerf_extend->subblock].TSRF_b.OVFBFx; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timerf_overflowb_flag)
                {
                    p_timerf_instance_ctrl->p_reg->SB[p_timerf_extend->subblock].TSCRF_b.OVFCBFx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                /* Get overflow flag C. */
                uint8_t timerf_overflowc_flag =
                    p_timerf_instance_ctrl->p_reg->SB[p_timerf_extend->subblock].TSRF_b.OVFCFx; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Clear overflow flag if set. */
                if (1U == timerf_overflowc_flag)
                {
                    p_timerf_instance_ctrl->p_reg->SB[p_timerf_extend->subblock].TSCRF_b.OVFCCFx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if ((1U == timerf_overflowa_flag) || (1U == timerf_overflowb_flag) || (1U == timerf_overflowc_flag))
                {
                    /* Invoke the callback function if it is set. */
                    if (NULL != p_instance_ctrl->p_callback)
                    {
                        r_atu_call_callback(p_instance_ctrl, event, capture);
                    }

                    break;
                }
            }
        }
#endif
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
