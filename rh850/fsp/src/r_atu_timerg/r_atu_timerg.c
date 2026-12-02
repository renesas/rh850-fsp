/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timerg.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUG" in ASCII, used to determine if channel is open. */
#define ATU_TIMERG_OPEN                          (0x41545547UL)

/** Reset value for Timer G counter registers. */
#define ATU_TIMERG_COUNTER_RESET_VALUE           (0U)

/** Reset value for Timer G 32-bit compare/reload registers. */
#define ATU_TIMERG_32BIT_REGISTER_RESET_VALUE    (0xFFFFFFFFU)

/** Compare match flag mask in TSRGx. */
#define ATU_TIMERG_TSRG_CMFG_MASK                (0x01U)

/** Compare match flag clear mask in TSCRGx. */
#define ATU_TIMERG_TSCRG_CMFCG_MASK              (0x01U)

/** Overflow flag clear mask in TSCRGx. */
#define ATU_TIMERG_TSCRG_OVFCG_MASK              (0x02U)

/** Status clear mask used to clear Timer G compare match and overflow flags. */
#define ATU_TIMERG_TSCRG_CLEAR_FLAGS_MASK        (ATU_TIMERG_TSCRG_CMFCG_MASK | ATU_TIMERG_TSCRG_OVFCG_MASK)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timerg_common_open(atu_timerg_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static void r_atu_timerg_hardware_initialize(atu_timerg_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timerg_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer G implementation of timer interface. */
const timer_api_t g_atu_on_timer_g =                 /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_ATU_TIMERG_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_ATU_TIMERG_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_ATU_TIMERG_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_ATU_TIMERG_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_ATU_TIMERG_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_ATU_TIMERG_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_ATU_TIMERG_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_ATU_TIMERG_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_ATU_TIMERG_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_ATU_TIMERG_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_ATU_TIMERG_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_ATU_TIMERG_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_ATU_TIMERG_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_G
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU Timer G implementation of the general timer can accept an atu_timerg_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerg_instance_ctrl_t * p_instance_ctrl = (atu_timerg_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initializes control structure. */
    r_atu_timerg_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU Timer G. */
    r_atu_timerg_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = ATU_TIMERG_OPEN; /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note Timer G start control affects the shared counter in the selected subblock.
 *       Starting this instance starts the counter for that subblock.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Start (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;

    /* Start current channel's counter operation. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRG |= (uint16_t) ((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note This function clears TSTRG.STRGx for the configured subblock.
 *    TCNTGx retains its value while stopped. This function does not clear ATUENR.TGE.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Stop (timer_ctrl_t * const p_ctrl)                                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;

    /* Stop current channel's counter operation. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRG &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset the counter to the initial value.
 *
 * @note This function writes 0 to the configured Timer G counter.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Reset (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    p_instance_ctrl->p_reg->SB[subblock].TCNTG = ATU_TIMERG_COUNTER_RESET_VALUE;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERG_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERG_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Sets the Timer G reload period value.
 *
 * @note This API updates RLDGx only when reload is enabled. The updated value is
 *       transferred to OCRGx by hardware on the next compare match.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] period                    Period value to write to RLDG.
 *
 * @retval FSP_SUCCESS                  Period value written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED          The reload function is disabled.
 * @retval FSP_ERR_INVALID_ARGUMENT     Period value is 0.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period)                 /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(ATU_TIMERG_COUNTER_RESET_VALUE != period, FSP_ERR_INVALID_ARGUMENT);
#endif

    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    if (true == p_extend->reload_enabled)
    {
        /* Write to RLDG Register. */
        p_instance_ctrl->p_reg->SB[subblock].RLDG = (uint32_t) period; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERG_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Get timer information and store it in provided pointer p_info.
 *
 * @note When clock bus 4 or clock bus 5 is selected, clock_frequency is returned as 0.
 *       These clock buses can be sourced from external or module-generated clocks, so their
 *       effective frequency cannot be calculated from the ATU prescaler registers by this driver.
 *
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                   Period, count direction, frequency written to caller's structure successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_info or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    R_ATU_COMMON_Type const * p_reg_common = (R_ATU_COMMON_Type const *) R_ATU_COMMON;                                 /* PRQA S 0306 # Advisory R-11.4 */

    /* Get ATU clock divider. */
    uint16_t pclk_divisor    = 0U;
    uint32_t pclk_freq_hz    = ATU_TIMERG_CFG_CLOCK;
    uint32_t clock_frequency = 0U;

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    switch (p_extend->operation_clk)
    {
        case ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_1:
        {
            pclk_divisor    = p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_2:
        {
            pclk_divisor    = p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_3:
        {
            pclk_divisor    = p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_4:
        case ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_5:
        {
            /*
             * Clock bus 4 and clock bus 5 may be sourced from external or module-generated
             * clocks. Their effective frequency cannot be calculated from the ATU prescaler
             * registers in this driver.
             */
            clock_frequency = 0U;
            break;
        }

        /* Case of ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_0. */
        default:
        {
            pclk_divisor    = p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }
    }

    /* Store clock frequency. */
    p_info->clock_frequency = clock_frequency;

    /* Store period counts. */
    p_info->period_counts = p_instance_ctrl->p_reg->SB[p_extend->subblock].OCRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current timer status and store it in provided pointer p_status.
 *
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                   Current timer state and counter value set successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    /* Get counter state. */
    p_status->state =
        (((p_instance_ctrl->p_reg->TSTRG & ((uint16_t) 1U << (uint16_t) subblock)) > /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
          0U) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);

    /* Get counter value. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].TCNTG;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops Timer G operation, clears hardware configuration registers, and disables interrupts.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerg_instance_ctrl_t * p_instance_ctrl = (atu_timerg_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;

    /* Disable channel counter operation. This also clears EVDTFGx in external event synchronization mode. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRG &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Reset Timer G control register. */
    p_instance_ctrl->p_reg->SB[subblock].TCRG = 0U;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset counter value. */
    p_instance_ctrl->p_reg->SB[subblock].TCNTG = ATU_TIMERG_COUNTER_RESET_VALUE;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear status flags. OVFGx and CMFGx are cleared by writing 1 to TSCRGx. */
    p_instance_ctrl->p_reg->SB[subblock].TSCRG = ATU_TIMERG_TSCRG_CLEAR_FLAGS_MASK;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore compare match register to reset value. */
    p_instance_ctrl->p_reg->SB[subblock].OCRG = ATU_TIMERG_32BIT_REGISTER_RESET_VALUE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear reload control for this subblock. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->RLDCRG &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Restore reload register to reset value. */
    p_instance_ctrl->p_reg->SB[subblock].RLDG = ATU_TIMERG_32BIT_REGISTER_RESET_VALUE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable compare match interrupt for this subblock. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TIERG &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Disable interrupts. */
    if (p_instance_ctrl->p_cfg->cycle_end_irq >= (IRQn_Type) 0)                           /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
    }

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return err;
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
fsp_err_t R_ATU_TIMERG_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timerg_instance_ctrl_t * p_ctrl = (atu_timerg_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(p_callback);            /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the active Timer G compare match value.
 *
 * @note This API updates OCRGx directly. The compare match value must not be 0 because
 *       compare match may occur at unintended timing.
 *
 * Implements @ref timer_api_t::compareMatchSet.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] compare_match_value       Compare match value to write to OCRG.
 * @param[in] match_channel             Compare match channel. Only TIMER_COMPARE_MATCH_A is supported.
 *
 * @retval FSP_SUCCESS                  Compare match value written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Compare match value is 0 or match_channel is not supported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERG_CompareMatchSet (timer_ctrl_t * const        p_ctrl,                           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                        uint32_t const              compare_match_value,
                                        timer_compare_match_t const match_channel)
{
    atu_timerg_instance_ctrl_t const * p_instance_ctrl = (atu_timerg_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERG_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(ATU_TIMERG_COUNTER_RESET_VALUE != compare_match_value, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(TIMER_COMPARE_MATCH_A == match_channel, FSP_ERR_INVALID_ARGUMENT);
#endif

#if !ATU_TIMERG_CFG_PARAM_CHECKING_ENABLE
    FSP_PARAMETER_NOT_USED(match_channel);
#endif

    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;

    p_instance_ctrl->p_reg->SB[subblock].OCRG = compare_match_value;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU_G)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerg_common_open (atu_timerg_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set Base address of ATU TIMER G module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_G_Type *) R_ATU_TIMER_G; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU Timer G.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerg_hardware_initialize (atu_timerg_instance_ctrl_t * const p_instance_ctrl,     /* PRQA S 3673 # Advisory R-8.13 */
                                              timer_cfg_t const * const          p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t  subblock      = p_extend->subblock;
    uint16_t subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) subblock);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Set Operation Clock for timer G. */
    p_instance_ctrl->p_reg->SB[subblock].TCRG_b.CKSELGx = (uint8_t) p_extend->operation_clk;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set External event synchronization mode. */
    p_instance_ctrl->p_reg->SB[subblock].TCRG_b.EVSYMGx = (uint8_t) p_extend->atu_timerg_function;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set value for Compare match register. */
    p_instance_ctrl->p_reg->SB[subblock].OCRG = (uint32_t) p_extend->ocrg_value;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set Enable reload control. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->RLDCRG =                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     (uint16_t) ((p_instance_ctrl->p_reg->RLDCRG & ~subblock_mask) |            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 ((uint16_t) p_extend->reload_enabled << (uint16_t) subblock)); /* PRQA S 4304 # Advisory R-10.5 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Set Reload value. */
    if (true == p_extend->reload_enabled)
    {
        p_instance_ctrl->p_reg->SB[subblock].RLDG = (uint32_t) p_extend->reload_value;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Clear pending status flags before enabling interrupt. */
    p_instance_ctrl->p_reg->SB[subblock].TSCRG = ATU_TIMERG_TSCRG_CLEAR_FLAGS_MASK;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set Enable Compare match interrupt. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TIERG =                                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    (uint16_t) ((p_instance_ctrl->p_reg->TIERG & ~subblock_mask) |       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                ((uint16_t) p_extend->compare_match_interrupt_enabled << /* PRQA S 4304 # Advisory R-10.5 */
                                                 (uint16_t) subblock));
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 **********************************************************************************************************************/
static void r_atu_timerg_call_callback (atu_timerg_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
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

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timerg_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    atu_timerg_instance_ctrl_t * p_instance_ctrl = (atu_timerg_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    /* Save pointer to extended configuration structure. */
    atu_timerg_extended_cfg_t const * p_extend = (atu_timerg_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;

    uint32_t      capture = (0U);
    timer_event_t event   = TIMER_EVENT_COMPARE_MATCH_0;

    /* Snapshot Timer G status flags for this subblock. */
    uint8_t status_snapshot = p_instance_ctrl->p_reg->SB[subblock].TSRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Timer G compare match interrupt is indicated by TSRGx.CMFGx. */
    bool cmfg_pending = (0U != (status_snapshot & ATU_TIMERG_TSRG_CMFG_MASK));

    if (cmfg_pending)
    {
        /*
         * Clear only the compare match flag.
         * OVFGx is not handled by this Timer G ISR.
         * EVDTFGx is cleared only when STRGx is set to 0.
         */
        p_instance_ctrl->p_reg->SB[subblock].TSCRG = ATU_TIMERG_TSCRG_CMFCG_MASK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            r_atu_timerg_call_callback(p_instance_ctrl, event, capture);
        }
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
