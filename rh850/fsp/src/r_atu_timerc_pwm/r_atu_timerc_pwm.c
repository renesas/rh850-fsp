/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timerc_pwm.h"          /* PRQA S 0380 # DP_MSR_R-1.1_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUP" in ASCII, used to determine if channel is open. */
#define ATU_TIMERC_PWM_OPEN    (0x41545550ULL) /* ATUP */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timerc_pwm_hardware_initialize(atu_timerc_pwm_instance_ctrl_t * const p_instance_ctrl,
                                                 timer_cfg_t const * const              p_cfg);
static void r_atu_timerc_pwm_master_channel_initialize(atu_timerc_pwm_instance_ctrl_t * const p_instance_ctrl,
                                                       timer_cfg_t const * const              p_cfg);
static void r_atu_timerc_pwm_slave_channels_initialize(atu_timerc_pwm_instance_ctrl_t * const p_instance_ctrl,
                                                       timer_cfg_t const * const              p_cfg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer C PWM implementation of timer interface. */
const timer_api_t g_timer_on_atu_timerc_pwm =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_ATU_TIMERC_PWM_Open,            /* PRQA S 3635 # Advisory R-17.2 */
    .start           = R_ATU_TIMERC_PWM_Start,           /* PRQA S 3635 # Advisory R-17.2 */
    .stop            = R_ATU_TIMERC_PWM_Stop,            /* PRQA S 3635 # Advisory R-17.2 */
    .enable          = R_ATU_TIMERC_PWM_Enable,          /* PRQA S 3635 # Advisory R-17.2 */
    .disable         = R_ATU_TIMERC_PWM_Disable,         /* PRQA S 3635 # Advisory R-17.2 */
    .reset           = R_ATU_TIMERC_PWM_Reset,           /* PRQA S 3635 # Advisory R-17.2 */
    .periodSet       = R_ATU_TIMERC_PWM_PeriodSet,       /* PRQA S 3635 # Advisory R-17.2 */
    .dutyCycleSet    = R_ATU_TIMERC_PWM_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.2 */
    .compareMatchSet = R_ATU_TIMERC_PWM_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.2 */
    .infoGet         = R_ATU_TIMERC_PWM_InfoGet,         /* PRQA S 3635 # Advisory R-17.2 */
    .statusGet       = R_ATU_TIMERC_PWM_StatusGet,       /* PRQA S 3635 # Advisory R-17.2 */
    .close           = R_ATU_TIMERC_PWM_Close,           /* PRQA S 3635 # Advisory R-17.2 */
    .callbackSet     = R_ATU_TIMERC_PWM_CallbackSet,     /* PRQA S 3635 # Advisory R-17.2 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_C_PWM
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU Timer C implementation of the general timer can accept an atu_timerc_extended_pwm_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg)    /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initialize control structure. */
    p_instance_ctrl->p_cfg             = p_cfg;
    p_instance_ctrl->p_callback        = NULL;
    p_instance_ctrl->p_context         = NULL;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Set Base address of ATU TIMER C module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_C_Type *) R_ATU_TIMER_C; /* PRQA S 0306 # Advisory R-11.4 */

    r_atu_timerc_pwm_hardware_initialize(p_instance_ctrl, p_cfg);

    p_instance_ctrl->open = ATU_TIMERC_PWM_OPEN;                   /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note Timer C PWM start control affects the shared counter in the selected subblock.
 *       Starting this instance starts the counter for all PWM channels in that subblock
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Start (timer_ctrl_t * const p_ctrl)                                    /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Start the selected subblock counter operation. */
    FSP_CRITICAL_SECTION_DEFINE;

    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRC |= (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note Timer C PWM stop control affects the shared counter in the selected subblock.
 *       Stopping this instance stops the counter for all PWM channels in that subblock.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Stop (timer_ctrl_t * const p_ctrl)                                     /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Stop the selected subblock counter operation. */
    FSP_CRITICAL_SECTION_DEFINE;

    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRC &= (uint16_t) ~((uint16_t) 1U << (uint16_t) p_extend->subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset the counter to the initial value.
 *
 * @note Reset control affects the shared counter in the selected subblock.
 *       Resetting this instance resets the counter for all PWM channels in that subblock.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Reset (timer_ctrl_t * const p_ctrl)                                    /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint8_t subblock = p_extend->subblock;

    p_instance_ctrl->p_reg->SB[subblock].TCNTC = 0x0U;                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_PWM_Enable is not supported on the ATU Timer C.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_PWM_Disable is not supported on the ATU Timer C.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Writes the configured period value to the master GRC register.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_SUCCESS                   Period value written successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period)         /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    /* Set the value in GRCxy before starting the counter. */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = (uint32_t) period; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets duty cycle on requested pin.
 *
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @param[in] p_ctrl                   Pointer to instance control block.
 * @param[in] duty_cycle_counts        Duty cycle to set in counts.
 * @param[in] pin                      PWM slave hardware channel to update. Valid values are 1, 2, and 3.
 *
 * @retval FSP_SUCCESS                   Duty cycle value written successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT      pin is not a valid PWM slave channel or the selected slave channel is not
 *                                       configured.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_DutyCycleSet (timer_ctrl_t * const p_ctrl,                             /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
                                         uint32_t const       duty_cycle_counts,
                                         uint32_t const       pin)
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* PWM slave channels are hardware channels 1 to 3. */
    FSP_ERROR_RETURN((pin >= 1U) && (pin <= 3U), FSP_ERR_INVALID_ARGUMENT);
#endif

    atu_timerc_extended_pwm_cfg_t * p_extend =                                                                     /* PRQA S 3678 # Advisory R-8.13 */
                                               (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;
    const atu_timerc_pwm_channel_cfg_t * p_slave_channel_cfg = NULL;

    /*
     * Search by hardware channel because p_slave_channel_cfgs[] order depends on
     * the order in which slave channels are added in the configurator.
     */
    for (uint8_t index = 0U; index < ATU_TIMERC_PWM_MAX_NUM_SLAVE_CHANNELS; index++)
    {
        if ((NULL != p_extend->p_slave_channel_cfgs[index]) &&
            (pin == p_extend->p_slave_channel_cfgs[index]->channel))
        {
            p_slave_channel_cfg = p_extend->p_slave_channel_cfgs[index];
            break;
        }
    }

/* Requested slave channel is not configured */
    if (NULL == p_slave_channel_cfg)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    uint8_t slave_channel = p_slave_channel_cfg->channel;

    /* Set the value in GRCxy for the selected slave channel. */
    p_instance_ctrl->p_reg->SB[subblock].C1[slave_channel].GRC = (uint32_t) duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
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
fsp_err_t R_ATU_TIMERC_PWM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)     /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend =                                                                     /* PRQA S 3678 # Advisory R-8.13 */
                                               (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON; /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    uint16_t pclk_divisor    = 0U;
    uint32_t pclk_freq_hz    = ATU_TIMERC_PWM_CFG_CLOCK;
    uint32_t clock_frequency = 0U;

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    switch (p_extend->operation_clk)
    {
        case ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_1:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_2:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_3:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_4:
        case ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_5:
        {
            /*
             * Clock bus 4 and clock bus 5 may be sourced from external or module-generated
             * clocks. Their effective frequency cannot be calculated from the ATU prescaler
             * registers in this driver.
             */
            clock_frequency = 0U;
            break;
        }

        /* Case of ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_0. */
        default:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }
    }

    /* Store clock frequency. */
    p_info->clock_frequency = clock_frequency;

    /* Store active PWM period counts. */
    p_info->period_counts = p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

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
fsp_err_t R_ATU_TIMERC_PWM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl;   /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint8_t subblock = p_extend->subblock;

    /* Get counter state. */
    p_status->state =
        (((p_instance_ctrl->p_reg->TSTRC & ((uint16_t) 1U << (uint16_t) subblock)) > /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
          0U) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);

    /* Get counter value. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].TCNTC;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops the subblock counter and clears PWM configuration registers.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Close (timer_ctrl_t * const p_ctrl)                                    /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    atu_timerc_pwm_instance_ctrl_t * p_instance_ctrl = (atu_timerc_pwm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERC_PWM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERC_PWM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    /* Disable selected subblock counter operation. */
    FSP_CRITICAL_SECTION_DEFINE;

    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRC &= (uint16_t) ~((uint16_t) 1U << (uint16_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Clear Timer Interrupt Enable Registers. */
    p_instance_ctrl->p_reg->SB[subblock].TIERC = 0U;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer Counters. */
    p_instance_ctrl->p_reg->SB[subblock].TCNTC = 0U;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer Control Registers. */
    p_instance_ctrl->p_reg->SB[subblock].TCRC = 0U;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer I/O Control Register. */
    p_instance_ctrl->p_reg->SB[subblock].TIORC = 0U;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the value in GRCxy of channel 0. */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = 0U;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the value in GRCxy of channel 1, 2, 3. */
    for (uint8_t index = 0; index < ATU_TIMERC_PWM_MAX_NUM_SLAVE_CHANNELS; index++)
    {
        if (NULL != p_extend->p_slave_channel_cfgs[index])
        {
            const atu_timerc_pwm_channel_cfg_t * slave_channel_cfg = p_extend->p_slave_channel_cfgs[index];
            uint8_t slave_channel = slave_channel_cfg->channel;

            /* Clear the value in GRCxy for the configured slave channel. */
            p_instance_ctrl->p_reg->SB[subblock].C1[slave_channel].GRC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Clear ALL pending flags AFTER writing GRC = 0
     * Writing GRC = 0 when TCNTC = 0 causes IMFCC flag to set immediately.
     * Must clear TSCRC last to ensure no stale flags remain. */
    p_instance_ctrl->p_reg->SB[subblock].TSCRC = (uint16_t) ATU_TIMERC_PWM_PRV_TSCRC_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_PWM_CallbackSet is not supported by ATU Timer C PWM.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_CallbackSet (timer_ctrl_t * const          p_api_ctrl,        /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
                                        void (                      * p_callback)(timer_callback_args_t * args),
                                        void * const                  p_context,         /* PRQA S 3673 # Advisory R-8.13 */
                                        timer_callback_args_t * const p_callback_memory) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_callback);
    FSP_PARAMETER_NOT_USED(p_context);
    FSP_PARAMETER_NOT_USED(p_callback_memory);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERC_PWM_CompareMatchSet is not supported on the ATU Timer C PWM.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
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
 * @} (end addtogroup ATU_C_PWM)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU_TIMERC_PWM.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerc_pwm_hardware_initialize (atu_timerc_pwm_instance_ctrl_t * const p_instance_ctrl,
                                                  timer_cfg_t const * const              p_cfg)
{
    /* Setting for master channel */
    r_atu_timerc_pwm_master_channel_initialize(p_instance_ctrl, p_cfg);

    /* Setting for slave channels */
    r_atu_timerc_pwm_slave_channels_initialize(p_instance_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the master channel.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerc_pwm_master_channel_initialize (atu_timerc_pwm_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                        timer_cfg_t const * const              p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_cfg->p_extend;               /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint8_t subblock = p_extend->subblock;
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;

    /* Set operation clock for timer C. */
    p_instance_ctrl->p_reg->SB[subblock].TCRC_b.CKSELCx = (uint16_t) p_extend->operation_clk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint16_t shift = (uint16_t) ((uint16_t) channel * (uint16_t) 4U);
    uint16_t mask  = (uint16_t) ((uint16_t) 0xFU << (uint16_t) shift);

    /* Set compare match mode and output level for the master channel. */
    p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 (uint16_t) ((p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint16_t) ~mask) |
                                                             (uint16_t) ((uint16_t) p_extend->output_logic << shift));

    /* Set PWM mode */
    p_instance_ctrl->p_reg->SB[subblock].TCRC_b.PWMx0 = (uint16_t) p_extend->atu_timerc_pwm_enable;             /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the value in GRCxy before starting the counter. */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].GRC = (uint32_t) p_extend->grc_value;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear any pending flags caused by writing GRC = TCNTC. */
    p_instance_ctrl->p_reg->SB[subblock].TSCRC = (uint16_t) ATU_TIMERC_PWM_PRV_TSCRC_CLEAR_ALL;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the slave channels.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerc_pwm_slave_channels_initialize (atu_timerc_pwm_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                        timer_cfg_t const * const              p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timerc_extended_pwm_cfg_t * p_extend = (atu_timerc_extended_pwm_cfg_t *) p_cfg->p_extend;               /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */
    uint8_t subblock = p_extend->subblock;

    for (uint8_t index = 0; index < ATU_TIMERC_PWM_MAX_NUM_SLAVE_CHANNELS; index++)
    {
        if (NULL != p_extend->p_slave_channel_cfgs[index])
        {
            const atu_timerc_pwm_channel_cfg_t * slave_channel_cfg = p_extend->p_slave_channel_cfgs[index];
            uint8_t slave_channel = slave_channel_cfg->channel;

            uint16_t shift = (uint16_t) ((uint16_t) slave_channel * (uint16_t) 4U);
            uint16_t mask  = (uint16_t) ((uint16_t) 0xFU << (uint16_t) shift);

            /* Set compare match mode and output level for the slave channel. */
            p_instance_ctrl->p_reg->SB[subblock].TIORC =                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint16_t) ((p_instance_ctrl->p_reg->SB[subblock].TIORC & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint16_t) ~mask) |
                                                                     (uint16_t) ((uint16_t) slave_channel_cfg->
                                                                                 output_logic << shift));

            /* Set the value in GRCxy before starting the counter. */
            p_instance_ctrl->p_reg->SB[subblock].C1[slave_channel].GRC = (uint32_t) slave_channel_cfg->grc_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Clear any pending flags caused by writing GRC = TCNTC. */
            p_instance_ctrl->p_reg->SB[subblock].TSCRC = (uint16_t) ATU_TIMERC_PWM_PRV_TSCRC_CLEAR_ALL;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
}
