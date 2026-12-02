/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timerc.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "r_atu.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUC" in ASCII. Used to determine if the control block is open. */
#define ATU_TIMERC_OPEN    (0x41545543U)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timerc_common_open(atu_timerc_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static void r_atu_timerc_hardware_initialize(atu_timerc_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timerc_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer C implementation of timer interface. */
const timer_api_t g_timer_on_atu_timerc =            /* PRQA S 1533 # Advisory R-8.9 */
{
    .open            = R_ATU_TIMERC_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_ATU_TIMERC_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_ATU_TIMERC_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_ATU_TIMERC_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_ATU_TIMERC_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_ATU_TIMERC_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_ATU_TIMERC_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_ATU_TIMERC_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_ATU_TIMERC_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_ATU_TIMERC_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_ATU_TIMERC_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_ATU_TIMERC_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_ATU_TIMERC_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU Timer C implementation of the general timer can accept an atu_timerc_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerc_instance_ctrl_t * p_instance_ctrl = (atu_timerc_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initializes control structure. */
    r_atu_timerc_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU Timer C. */
    r_atu_timerc_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = ATU_TIMERC_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note Timer C start control affects the shared counter in the selected subblock.
 *       Starting this instance starts the counter for all channels in that subblock.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Start (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_CRITICAL_SECTION_DEFINE;

    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    /* Start the selected subblock counter operation. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRC |= (uint16_t) ((uint16_t) 1U << p_extend->subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Trigger one-shot pulse output if configured. */
    if (ATU_TIMERC_FUNCTION_ONE_SHOT_PULSE == p_extend->atu_timerc_function)
    {
        /* Set the timing to activate the output pin. */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OCRC = (uint32_t) p_extend->ocrc_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Write GRCxy last because this triggers one-shot pulse output. */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = (uint32_t) p_extend->grc_value;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note Timer C stop control affects the shared counter in the selected subblock.
 *       Stopping this instance stops the counter for all channels in that subblock.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Stop (timer_ctrl_t * const p_ctrl)                                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_CRITICAL_SECTION_DEFINE;

    /* Stop the selected subblock counter operation. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRC &= (uint16_t) ~((uint16_t) 1U << p_extend->subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset the counter to the initial value.
 *
 * @note Reset control affects the shared counter in the selected subblock.
 *       Resetting this instance resets the counter for all channels in that subblock.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Reset (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;

    p_instance_ctrl->p_reg->SB[subblock].TCNTC = 0x0U;                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_PeriodSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
fsp_err_t R_ATU_TIMERC_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend =
        (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;          /* PRQA S 0316 # Advisory R-11.5 */

    R_ATU_COMMON_Type const * p_reg_common = (R_ATU_COMMON_Type const *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */

    uint16_t pclk_divisor    = 0U;
    uint32_t pclk_freq_hz    = ATU_TIMERC_CFG_CLOCK;
    uint32_t clock_frequency = 0U;

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    switch (p_extend->operation_clk)
    {
        case ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_1:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_2:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_3:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_4:
        case ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_5:
        {
            /*
             * Clock bus 4 and clock bus 5 may be sourced from external or module-generated
             * clocks. Their effective frequency cannot be calculated from the ATU prescaler
             * registers in this driver.
             */
            clock_frequency = 0U;
            break;
        }

        /* Case of ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_0. */
        default:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }
    }

    /* Store clock frequency. */
    p_info->clock_frequency = clock_frequency;

    /* Set to 0 to indicate N/A. */
    p_info->period_counts = 0U;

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
fsp_err_t R_ATU_TIMERC_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;

    /* Get counter state. */
    p_status->state =
        (((p_instance_ctrl->p_reg->TSTRC & ((uint16_t) 1U << p_extend->subblock)) > /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
          0U) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);

    /* Get counter value. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].TCNTC;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the configured Timer C channel and clears channel-owned settings.
 *
 * @note Timer C uses a subblock-shared counter and several subblock-shared configuration registers.
 *       This function does not stop or reset the subblock counter. Call R_ATU_TIMERC_Stop()
 *       and R_ATU_TIMERC_Reset() before close if the subblock counter should be stopped or cleared.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    atu_timerc_instance_ctrl_t * p_instance_ctrl = (atu_timerc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    uint16_t tiorc_shift = (uint16_t) ((uint16_t) channel * (uint16_t) 4U);
    uint16_t tiorc_mask  = (uint16_t) ((uint16_t) 0xFU << tiorc_shift);

    uint8_t nccrc_mask =
        (uint8_t) ((1U << channel) | (1U << (4U + channel)));

    FSP_CRITICAL_SECTION_DEFINE;

    /* Clear only this channel's NCECxy/NCKCxy bits while preserving other channels. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->NCCRC[subblock] =                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                              (uint8_t) (p_instance_ctrl->p_reg->NCCRC[subblock] & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) ~nccrc_mask);
    FSP_CRITICAL_SECTION_EXIT;

    /* Clear this channel's noise canceler period register. */
    p_instance_ctrl->p_reg->SB[subblock].C3[channel].NCRC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint16_t tierc_mask =
        (uint16_t) (((uint16_t) 1U << (R_ATU_TIMER_C_SB_TIERC_OCRCEx0_Pos + (uint16_t) channel)) |
                    ((uint16_t) 1U << (R_ATU_TIMER_C_SB_TIERC_GRCEx0_Pos + (uint16_t) channel)));

    /* Clear only this channel's interrupt enable bits while preserving other channels. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[subblock].TIERC =                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) (p_instance_ctrl->p_reg->SB[subblock].TIERC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                             (uint16_t) ~tierc_mask);
    FSP_CRITICAL_SECTION_EXIT;

    /* Clear only this channel's TIORC. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) (p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                             (uint16_t) ~tiorc_mask);
    FSP_CRITICAL_SECTION_EXIT;

    /* Clear the value in GRCxy. */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the value in OCRCxy. */
    p_instance_ctrl->p_reg->SB[subblock].C2[channel].OCRC = 0U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear this channel's noise canceler counter. */
    p_instance_ctrl->p_reg->SB[subblock].C3[channel].NCNTC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear this channel's IMFCxy and OCMFCxy flags. */
    uint16_t tscrc_mask =
        (uint16_t) (((uint16_t) 1U << (R_ATU_TIMER_C_SB_TSCRC_IMFCCx0_Pos + (uint16_t) channel)) |
                    ((uint16_t) 1U << (R_ATU_TIMER_C_SB_TSCRC_OCMFCCx0_Pos + (uint16_t) channel)));

    p_instance_ctrl->p_reg->SB[subblock].TSCRC = tscrc_mask;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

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
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timerc_instance_ctrl_t * p_ctrl = (atu_timerc_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_callback);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the compare match value for the specified compare match channel.
 *
 * This function is supported only when ATU_TIMERC is configured for compare match mode
 * or one-shot pulse mode.
 *
 * In the ATU_TIMERC driver, the generic timer compare match channels are mapped as follows:
 * - TIMER_COMPARE_MATCH_A: GRCxy register
 * - TIMER_COMPARE_MATCH_B: OCRCxy register
 *
 * Other compare match channels are not supported.
 *
 * Implements @ref timer_api_t::compareMatchSet
 *
 * @param[in] p_ctrl               Pointer to control block.
 * @param[in] compare_match_value  Compare match value to set.
 * @param[in] match_channel        Compare match channel.
 *
 * @retval FSP_SUCCESS              Compare match value written successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT The compare match value is out of range, or the channel is unsupported.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED      The configured function does not support this API.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_CompareMatchSet (timer_ctrl_t * const        p_ctrl,                           /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                        uint32_t const              compare_match_value,
                                        timer_compare_match_t const match_channel)
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(((ATU_TIMERC_FUNCTION_COMPARE_MATCH == p_extend->atu_timerc_function) ||
                      (ATU_TIMERC_FUNCTION_ONE_SHOT_PULSE == p_extend->atu_timerc_function)),
                     FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN((TIMER_COMPARE_MATCH_A == match_channel) ||
                     (TIMER_COMPARE_MATCH_B == match_channel),
                     FSP_ERR_INVALID_ARGUMENT);
#else
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    if (TIMER_COMPARE_MATCH_A == match_channel)
    {
        /* Write to GRCxy Register. */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Write to OCRCxy Register. */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OCRC = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets forced compare match request bits for the configured Timer C channel.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] forced_compare_FOCMC      Set true to request a forced OCRC compare match.
 * @param[in] forced_compare_FCMC       Set true to request a forced GRC compare match.
 *
 * @retval FSP_SUCCESS                  Forced compare match request updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_ForcedCompareSet (timer_ctrl_t * const p_ctrl,                                 /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
                                         bool const           forced_compare_FOCMC,
                                         bool const           forced_compare_FCMC)
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#else
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint16_t mask     = 0U;
    uint8_t  subblock = p_extend->subblock;
    uint8_t  channel  = p_instance_ctrl->p_cfg->channel;

    if (forced_compare_FOCMC)
    {
        mask |= (uint16_t) ((uint16_t) 1U << ((uint16_t) 12U + (uint16_t) channel));
    }

    if (forced_compare_FCMC)
    {
        mask |= (uint16_t) ((uint16_t) 1U << ((uint16_t) 4U + (uint16_t) channel));
    }

    if (0U == mask)
    {
        return FSP_SUCCESS;
    }

    volatile uint16_t * p_tcrc = &p_instance_ctrl->p_reg->SB[subblock].TCRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    *p_tcrc |= mask;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the counter upper-limit value for the configured subblock.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] upper_limit_value         Upper-limit value to write to CUCRC.
 *
 * @retval FSP_SUCCESS                  Upper-limit value written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT     upper_limit_value is 0.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED          Counter upper-limit function is not enabled in the configuration.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_UpperLimitSet (timer_ctrl_t * const p_ctrl, uint32_t const upper_limit_value)  /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    atu_timerc_extended_cfg_t const * p_extend =
        (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(ATU_TIMERC_COUNTER_UPPER_LIMIT_ENABLE == p_extend->counter_upper_limit, FSP_ERR_UNSUPPORTED);

    FSP_ERROR_RETURN(0U != upper_limit_value, FSP_ERR_INVALID_ARGUMENT);
#else
    atu_timerc_extended_cfg_t const * p_extend =
        (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t subblock = p_extend->subblock;

    p_instance_ctrl->p_reg->SB[subblock].CUCRC = (uint32_t) upper_limit_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read current channel input level from TILRC0/TILRC1.
 *
 * @retval FSP_SUCCESS                   Input level read successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_pin_value is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PinLevelGet (timer_ctrl_t * const p_ctrl, atu_io_level_t * const p_pin_value)  /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_pin_value);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t  subblock  = p_extend->subblock;
    uint8_t  channel   = (uint8_t) p_instance_ctrl->p_cfg->channel;
    uint8_t  bit_index = 0U;                                                                                           /* PRQA S 1710 # Advisory D-4.5 */ /* Similar identifier names in this block are intentional. Each identifier represents a distinct entity and is unambiguous in context.*/
    uint32_t tilrc     = 0U;
    uint32_t bit_value = 0U;                                                                                           /* PRQA S 1710 # Advisory D-4.5 */

    if (subblock < 8U)
    {
        /* TILRC0 corresponds to subblocks C0 to C7. */
        tilrc     = p_instance_ctrl->p_reg->TILRC0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        bit_index = (uint8_t) ((subblock * 4U) + channel);
    }
    else
    {
        /* TILRC1 corresponds to subblocks C8 to C(SBC-1). */
        tilrc     = p_instance_ctrl->p_reg->TILRC1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        bit_index = (uint8_t) (((subblock - 8U) * 4U) + channel);
    }

    bit_value = (tilrc >> bit_index) & 0x1U;

    *p_pin_value = (0U == bit_value) ? ATU_IO_LEVEL_LOW : ATU_IO_LEVEL_HIGH;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Changes the active polarity for one-shot pulse output and initializes the output pin.
 *
 * @note This API is supported only when the instance is configured for one-shot pulse mode.
 * @note The selected Timer C subblock counter must be stopped before calling this API.
 *       This API does not stop or start the counter.
 *
 * @param[in] p_ctrl    Pointer to the control block.
 * @param[in] polarity  One-shot output active polarity.
 *
 * @retval FSP_SUCCESS              Polarity changed successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED      The instance is not configured for one-shot pulse mode.
 * @retval FSP_ERR_IN_USE           The selected subblock counter is running.
 * @retval FSP_ERR_INVALID_ARGUMENT polarity is invalid.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_OneShotPolaritySet (timer_ctrl_t * const p_ctrl, atu_timerc_output_logic_t polarity) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    atu_timerc_instance_ctrl_t const * p_instance_ctrl = (atu_timerc_instance_ctrl_t const *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerc_extended_cfg_t const * p_extend =
        (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                                        /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(ATU_TIMERC_FUNCTION_ONE_SHOT_PULSE == p_extend->atu_timerc_function, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(0U == (p_instance_ctrl->p_reg->TSTRC & ((uint16_t) 1U << p_extend->subblock)), FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN((ATU_TIMERC_ONE_SHOT_OUTPUT_ACTIVE_HIGH == polarity) ||
                     (ATU_TIMERC_ONE_SHOT_OUTPUT_ACTIVE_LOW == polarity),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    uint8_t  subblock = p_extend->subblock;
    uint8_t  channel  = p_instance_ctrl->p_cfg->channel;
    uint16_t shift    = (uint16_t) ((uint16_t) channel * (uint16_t) 4U);
    uint16_t mask     = (uint16_t) ((uint16_t) 0xFU << shift);

    FSP_CRITICAL_SECTION_DEFINE;

    uint16_t ioc_value =
        (ATU_TIMERC_ONE_SHOT_OUTPUT_ACTIVE_HIGH == polarity) ? 10U : 11U;

    /* Change active polarity while timer operation is stopped. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) ((p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint16_t) ~mask) |
                                                             (uint16_t) (ioc_value << shift));
    FSP_CRITICAL_SECTION_EXIT;

    /* Initialize output pin (TOCxy) after polarity change. */
    p_instance_ctrl->p_reg->SB[subblock].TCRC |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) ((uint16_t) 1U <<
                                                             (R_ATU_TIMER_C_SB_TCRC_FCMCx0_Pos + (uint16_t) channel));

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU_TIMERC)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerc_common_open (atu_timerc_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set Base address of ATU TIMER C module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_C_Type *) R_ATU_TIMER_C; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU Timer C.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerc_hardware_initialize (atu_timerc_instance_ctrl_t * const p_instance_ctrl,     /* PRQA S 3673 # Advisory R-8.13 */
                                              timer_cfg_t const * const          p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    uint16_t shift = (uint16_t) ((uint16_t) channel * (uint16_t) 4U);
    uint16_t mask  = (uint16_t) ((uint16_t) 0xFU << shift);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Select operation clock for Timer C subblock. */
    p_instance_ctrl->p_reg->SB[subblock].TCRC_b.CKSELCx = (uint16_t) p_extend->operation_clk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ---------------- Noise Cancellation ---------------- */

    uint8_t nccrc_mask =
        (uint8_t) ((1U << channel) | (1U << (4U + channel)));

    uint8_t nccrc_value = 0U;

    /* Select noise cancellation operation clock for the configured channel. */
    nccrc_value |= (uint8_t) ((uint8_t) p_extend->noise_operation_clk << (4U + channel));

    /* Enable or disable noise canceler for the configured channel. */
    nccrc_value |= (uint8_t) ((uint8_t) p_extend->noise_enable << channel);

    /* Update only this channel's NCECxy/NCKCxy bits while preserving other channels. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->NCCRC[subblock] =                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                              (uint8_t) ((p_instance_ctrl->p_reg->NCCRC[subblock] & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                          (uint8_t) ~nccrc_mask) |
                                                         nccrc_value);
    FSP_CRITICAL_SECTION_EXIT;

    /* Setting premature-transition cancellation mode. */
    FSP_CRITICAL_SECTION_ENTER;
    if (ATU_TIMERC_PREMATURE_TRANSITION == p_extend->noise_mode)
    {
        p_instance_ctrl->p_reg->NCMCR1C &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    /* Setting minimum time-at-level cancellation mode. */
    else if (ATU_TIMERC_MINIMUM_TIME_AT_LEVEL == p_extend->noise_mode)
    {
        p_instance_ctrl->p_reg->NCMCR1C |= (uint16_t) ((uint16_t) 1U << (uint16_t) subblock);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->NCMCR2C &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    /* Setting level accumulation cancellation mode. */
    else
    {
        p_instance_ctrl->p_reg->NCMCR1C |= (uint16_t) ((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->NCMCR2C |= (uint16_t) ((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Set the noise canceling period value. */
    p_instance_ctrl->p_reg->SB[subblock].C3[channel].NCRC = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint16_t) p_extend->noise_period_counts;

    /* ---------------- Mode and I/O selection ---------------- */

    /* Clear IOCxy[3:0] for the configured channel while preserving other channels. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) (p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                             (uint16_t) ~mask);
    FSP_CRITICAL_SECTION_EXIT;

    /* Input capture mode. */
    if (ATU_TIMERC_FUNCTION_INPUT_CAPTURE == p_extend->atu_timerc_function)
    {
        /* Source select: external pin or timer A event output. */
        if (ATU_TIMERC_INPUT_EDGE_OCRCx_CMP_GRCx_BOTH >= p_extend->edge_type)
        {
            /* External pin. */
            FSP_CRITICAL_SECTION_ENTER;
            p_instance_ctrl->p_reg->SB[subblock].TIORC |= (uint16_t) ((uint16_t) 4U << shift); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            FSP_CRITICAL_SECTION_EXIT;
        }
        else
        {
            /* Timer A event output. */
            FSP_CRITICAL_SECTION_ENTER;
            p_instance_ctrl->p_reg->SB[subblock].TIORC |= (uint16_t) ((uint16_t) 12U << shift); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            FSP_CRITICAL_SECTION_EXIT;
        }
    }
    /* Compare match mode. Keep IOCxy[3:2] cleared. IOCxy[1:0] is configured after GRC/OCRC initialization. */
    else if (ATU_TIMERC_FUNCTION_COMPARE_MATCH == p_extend->atu_timerc_function)
    {
        /* Do nothing. */
    }
    /* One-shot pulse mode. */
    else
    {
        FSP_CRITICAL_SECTION_ENTER;
        p_instance_ctrl->p_reg->SB[subblock].TIORC |= (uint16_t) ((uint16_t) 8U << shift); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Input capture edge selection. */
    if (ATU_TIMERC_FUNCTION_INPUT_CAPTURE == p_extend->atu_timerc_function)
    {
        if (ATU_TIMERC_INPUT_EDGE_OCRCx_CMP_GRCx_BOTH >= p_extend->edge_type)
        {
            /* External pin edges. */
            FSP_CRITICAL_SECTION_ENTER;
            p_instance_ctrl->p_reg->SB[subblock].TIORC |= (uint16_t) ((uint16_t) p_extend->edge_type << shift); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            FSP_CRITICAL_SECTION_EXIT;
        }
        else
        {
            /* Timer A event output edges. */
            FSP_CRITICAL_SECTION_ENTER;
            p_instance_ctrl->p_reg->SB[subblock].TIORC |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                          (uint16_t) (((uint16_t) p_extend->edge_type -
                                                                       (uint16_t) 4U) << shift);
            FSP_CRITICAL_SECTION_EXIT;
        }
    }

    /* Set one-shot pulse mode and initialize output pin. */
    if (ATU_TIMERC_FUNCTION_ONE_SHOT_PULSE == p_extend->atu_timerc_function)
    {
        uint16_t ioc_value = 0U;

        if (ATU_TIMERC_ONE_SHOT_OUTPUT_ACTIVE_HIGH == p_extend->output_logic)
        {
            ioc_value = 10U;           /* IOCxy[3:0] = 1010 */
        }
        else
        {
            ioc_value = 11U;           /* IOCxy[3:0] = 1011 */
        }

        /* Set actual one-shot pulse mode while timer operation is stopped. */
        FSP_CRITICAL_SECTION_ENTER;
        p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     (uint16_t) ((p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                  (uint16_t) ~mask) |
                                                                 (uint16_t) (ioc_value << shift));
        FSP_CRITICAL_SECTION_EXIT;

        /* Initialize output pin (TOCxy) by forced GRC compare while timer operation is stopped. */
        p_instance_ctrl->p_reg->SB[subblock].TCRC |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     (uint16_t) ((uint16_t) 1U <<
                                                                 (R_ATU_TIMER_C_SB_TCRC_FCMCx0_Pos +
                                                                  (uint16_t) channel));
    }

    if (ATU_TIMERC_FUNCTION_COMPARE_MATCH == p_extend->atu_timerc_function)
    {
        /* Set the value in GRCxy before enabling compare output/interrupts. */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = (uint32_t) p_extend->grc_value;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the value in OCRCxy before enabling compare output/interrupts. */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OCRC = (uint32_t) p_extend->ocrc_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((ATU_TIMERC_FUNCTION_INPUT_CAPTURE == p_extend->atu_timerc_function) &&
             ((ATU_TIMERC_INPUT_EDGE_OCRCx_CMP == p_extend->edge_type) ||
              (ATU_TIMERC_INPUT_EDGE_EVENT_OCRCx_CMP == p_extend->edge_type)))
    {
        /* Set the value in OCRCxy before starting the counter. */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OCRC = (uint32_t) p_extend->ocrc_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    /* Range compare configuration. */
    if (ATU_TIMERC_FUNCTION_INPUT_CAPTURE != p_extend->atu_timerc_function)
    {
        p_instance_ctrl->p_reg->SB[subblock].RCR1C = (uint8_t) p_extend->range_compare_value1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->SB[subblock].RCR2C = (uint8_t) p_extend->range_compare_value2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    /* Configure counter upper-limit function for this subblock. */
    if (ATU_TIMERC_COUNTER_UPPER_LIMIT_ENABLE == p_extend->counter_upper_limit)
    {
        /* Set CUCRCx before enabling CLRCx. */
        p_instance_ctrl->p_reg->SB[subblock].CUCRC =            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     (uint32_t) p_extend->counter_upper_limit_value;

        p_instance_ctrl->p_reg->SB[subblock].TCRC_b.CLRCx = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_reg->SB[subblock].TCRC_b.CLRCx = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    uint16_t tscrc_mask =
        (uint16_t) (((uint16_t) 1U << (R_ATU_TIMER_C_SB_TSCRC_IMFCCx0_Pos + (uint16_t) channel)) |
                    ((uint16_t) 1U << (R_ATU_TIMER_C_SB_TSCRC_OCMFCCx0_Pos + (uint16_t) channel)));

    /*
     * Writing GRCxy/OCRCxy while range compare is enabled can set IMFCxy/OCMFCxy.
     * Clear any initialization-time flags before enabling compare output/interrupts.
     */
    p_instance_ctrl->p_reg->SB[subblock].TSCRC = tscrc_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable compare match output level after compare/range values are initialized. */
    if (ATU_TIMERC_FUNCTION_COMPARE_MATCH == p_extend->atu_timerc_function)
    {
        FSP_CRITICAL_SECTION_ENTER;
        p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                     (uint16_t) ((p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                  (uint16_t) ~mask) |
                                                                 (uint16_t) ((uint16_t) p_extend->output_logic <<
                                                                             shift));
        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Prepare TIERCx interrupt enable settings for the configured channel. */
    uint16_t tierc_mask =
        (uint16_t) (((uint16_t) 1U << (R_ATU_TIMER_C_SB_TIERC_OCRCEx0_Pos + (uint16_t) channel)) |
                    ((uint16_t) 1U << (R_ATU_TIMER_C_SB_TIERC_GRCEx0_Pos + (uint16_t) channel)) |
                    ((uint16_t) 1U << R_ATU_TIMER_C_SB_TIERC_OVCEx_Pos));

    uint16_t tierc_value = 0U;

    /* OCRC interrupt enable for the configured channel. */
    tierc_value |=
        (uint16_t) ((uint16_t) p_extend->ocrc_interrupt_enabled << /* PRQA S 4304 # Advisory R-10.5 */
                    (R_ATU_TIMER_C_SB_TIERC_OCRCEx0_Pos + (uint16_t) channel));

    /* GRC interrupt enable for the configured channel. */
    tierc_value |=
        (uint16_t) ((uint16_t) p_extend->grc_interrupt_enabled << /* PRQA S 4304 # Advisory R-10.5 */
                    (R_ATU_TIMER_C_SB_TIERC_GRCEx0_Pos + (uint16_t) channel));

    /* Overflow interrupt enable for the configured subblock. */
    tierc_value |=
        (uint16_t) ((uint16_t) p_extend->overflow_interrupt_enabled << /* PRQA S 4304 # Advisory R-10.5 */
                    R_ATU_TIMER_C_SB_TIERC_OVCEx_Pos);

    /* Update only this channel's interrupt enable bits while preserving other channels. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[subblock].TIERC =                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) ((p_instance_ctrl->p_reg->SB[subblock].TIERC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint16_t) ~tierc_mask) |
                                                             tierc_value);
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATU timer C instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_atu_timerc_call_callback (atu_timerc_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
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
BSP_INTERRUPT_ATTRIBUTE void atu_timerc_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    atu_timerc_instance_ctrl_t * p_instance_ctrl = (atu_timerc_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_cfg_t const * p_extend = (atu_timerc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    uint32_t      capture = (0U);
    timer_event_t event   = TIMER_EVENT_CYCLE_END;

    /* Snapshot status flags. */
    uint16_t status_snapshot = p_instance_ctrl->p_reg->SB[subblock].TSRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Determine which flags are pending for this instance. */
    uint16_t imfc_mask  = (uint16_t) ((uint16_t) 1U << (R_ATU_TIMER_C_SB_TSRC_IMFCx0_Pos + (uint16_t) channel));
    uint16_t ocmfc_mask = (uint16_t) ((uint16_t) 1U << (R_ATU_TIMER_C_SB_TSRC_OCMFCx0_Pos + (uint16_t) channel));

    bool imfc_pending  = (0U != (status_snapshot & imfc_mask));
    bool ocmfc_pending = (0U != (status_snapshot & ocmfc_mask));

    /* Read capture data before clearing flags. */
    if (imfc_pending || ocmfc_pending)
    {
        if (ATU_TIMERC_FUNCTION_INPUT_CAPTURE == p_extend->atu_timerc_function)
        {
            if ((ATU_TIMERC_INPUT_EDGE_OCRCx_CMP == p_extend->edge_type) ||
                (ATU_TIMERC_INPUT_EDGE_EVENT_OCRCx_CMP == p_extend->edge_type))
            {
                event = TIMER_EVENT_COMPARE_MATCH_0;
            }
            else
            {
                event = TIMER_EVENT_INPUT_CAPTURE;
            }
        }
        else if (ATU_TIMERC_FUNCTION_COMPARE_MATCH == p_extend->atu_timerc_function)
        {
            event = TIMER_EVENT_COMPARE_MATCH_0;
        }
        else
        {
            /* Do nothing. */
        }
    }

    /* Clear only relevant pending flags in TSCRC */
    uint16_t clear_mask = 0U;

    if (imfc_pending)
    {
        clear_mask |= imfc_mask;
        capture     = p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (ocmfc_pending)
    {
        clear_mask |= ocmfc_mask;
        capture     = p_instance_ctrl->p_reg->SB[subblock].C2[channel].OCRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (0U != clear_mask)
    {
        p_instance_ctrl->p_reg->SB[subblock].TSCRC = clear_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Invoke the callback function if it is set. */
    if ((0U != clear_mask) && (NULL != p_instance_ctrl->p_callback))
    {
        r_atu_timerc_call_callback(p_instance_ctrl, event, capture);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
