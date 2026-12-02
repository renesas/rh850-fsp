/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0380 ++ # DP_MSR_D-1.1_UC1 */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_ltsc.h"
#include "r_ltsc_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "LTSC" in ASCII, used to determine if channel is open. */
#define LTSC_OPEN                           (0x4C545343UL)

/* Common macro to set counter value */
#define LTSC_COUNTER_START                  (1U)
#define LTSC_COUNTER_STOP                   (1U)

/* Maximum value of the lower 32-bit counter field (CNTL). */
#define LTSC_PERIOD_COUNT_LOW_MAX_VALUE     (UINT32_MAX)

/* Maximum value of the upper 32-bit counter field (CNTH). */
#define LTSC_PERIOD_COUNT_HIGH_MAX_VALUE    (UINT32_MAX)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* Filled in Interface API structure for this Instance. */
const timer_api_t g_timer_on_ltsc =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_LTSC_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_LTSC_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_LTSC_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_LTSC_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_LTSC_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_LTSC_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_LTSC_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_LTSC_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_LTSC_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_LTSC_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_LTSC_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_LTSC_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_LTSC_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC3 */

/*******************************************************************************************************************//**
 * @addtogroup LTSC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Open the LTSC driver module.
 *
 *
 * Implements @ref timer_api_t::open
 *
 * Open the LTSC driver module and initialize the driver control block according to the passed-in
 * configuration structure.
 *
 * @retval FSP_SUCCESS                    Successful open.
 * @retval FSP_ERR_ASSERTION              An input parameter is invalid.
 * @retval FSP_ERR_ALREADY_OPEN           The control structure is already opened.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */ /* PRQA S 3673 # Advisory R-8.13 */
{
    ltsc_instance_ctrl_t * p_instance_ctrl = (ltsc_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */

#if LTSC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);

    /* Verify the control block has not already been initialized. */
    FSP_ERROR_RETURN(LTSC_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif
    ltsc_extended_cfg_t const * p_extend = (ltsc_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */ /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */ /* PRQA S 3673 # Advisory R-8.13 */

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->p_reg = (R_LTSC_Type *) R_LTSC;                                      /* PRQA S 0316 # Advisory R-11.5 */ /* PRQA S 0306 # Advisory R-11.4 */

    /* Set the reset mask */
    p_instance_ctrl->p_reg->RMSK = p_extend->reset_mask;                                  /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0U == p_instance_ctrl->p_reg->CSTR)                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Set the initial lower 32-bit counter value. */
        p_instance_ctrl->p_reg->CNTL = p_extend->start_counter_low;                       /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the initial upper 32-bit counter value. The 64-bit update takes effect on this write. */
        p_instance_ctrl->p_reg->CNTH = p_extend->start_counter_high;                      /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Mark driver as open by initializing "LTSC" in its ASCII equivalent. */
    p_instance_ctrl->open = LTSC_OPEN;                                                    /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start timer counter the LTSC module driver.
 *
 * Implements @ref timer_api_t::start
 *
 * @retval FSP_SUCCESS             The timer counter was started successfully.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 * @retval FSP_ERR_IN_USE          The timer counter is already running.
 *
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Start (timer_ctrl_t * const p_ctrl)                                      /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    ltsc_instance_ctrl_t const * p_instance_ctrl = (ltsc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LTSC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(LTSC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (0U == p_instance_ctrl->p_reg->CSTR)               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Starting the timer counter */
        p_instance_ctrl->p_reg->TCS = LTSC_COUNTER_START; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Return error to notify that timer counter started */
        err = FSP_ERR_IN_USE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Stop timer counter the LTSC module driver.
 *
 * Implements @ref timer_api_t::stop
 *
 * @retval FSP_SUCCESS             The timer counter was stopped successfully.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 *
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Stop (timer_ctrl_t * const p_ctrl)                                       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    ltsc_instance_ctrl_t const * p_instance_ctrl = (ltsc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LTSC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(LTSC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stopping the timer counter */
    p_instance_ctrl->p_reg->TCT = LTSC_COUNTER_STOP; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Return the current status.
 *
 * Implements @ref timer_api_t::statusGet
 *
 * @retval FSP_SUCCESS             The measurement value was obtained successfully.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 *
 **********************************************************************************************************************/
fsp_err_t R_LTSC_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    ltsc_instance_ctrl_t const * p_instance_ctrl = (ltsc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LTSC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(LTSC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the current state */
    p_status->state = (timer_state_t) p_instance_ctrl->p_reg->CSTR; /* PRQA S 4342 # Advisory R-10.5 */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * Read the lower 32 bits first.
     *
     * Per HW specification, reading CNTL captures a coherent 64-bit snapshot
     * of the running counter. CNTH subsequently returns the upper 32 bits from
     * the same captured snapshot, preventing rollover inconsistencies between
     * the two register reads.
     */
    p_status->counter = (p_instance_ctrl->p_reg->CNTL);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get the upper 32-bit counter high value. */
    p_status->counter_high = (p_instance_ctrl->p_reg->CNTH);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Initialize simultaneous rewrite status */
    p_status->is_rsf_active = false;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Gets timer information and store it in provided pointer p_info. Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                 Period, count direction, and frequency stored in p_info.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    ltsc_instance_ctrl_t const * p_instance_ctrl = (ltsc_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LTSC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(LTSC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    FSP_PARAMETER_NOT_USED(p_instance_ctrl);
#endif

    /* Get the timer information */
    p_info->count_direction    = TIMER_DIRECTION_UP;
    p_info->clock_frequency    = R_FSP_SystemClockHzGet(BSP_FEATURE_LTSC_CLOCK_SOURCE);
    p_info->period_counts      = LTSC_PERIOD_COUNT_LOW_MAX_VALUE;  /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    p_info->period_counts_high = LTSC_PERIOD_COUNT_HIGH_MAX_VALUE; /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Close the LTSC module driver.
 *
 * Implements @ref timer_api_t::close
 *
 * @retval FSP_SUCCESS             The close API was successful.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Close (timer_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    ltsc_instance_ctrl_t * p_instance_ctrl = (ltsc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LTSC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(LTSC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stopping the timer counter */
    p_instance_ctrl->p_reg->TCT = LTSC_COUNTER_STOP;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait until the timer counter is stopped */
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->CSTR, TIMER_STATE_STOPPED); /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear lower 32-bit counter value. */
    p_instance_ctrl->p_reg->CNTL = 0U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the upper 32-bit counter value. The 64-bit update takes effect on this write. */
    p_instance_ctrl->p_reg->CNTH = 0U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Mark driver as closed */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::reset not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Reset (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::enable is not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::disable is not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::periodSet is not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::dutyCycleSet is not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::callbackSet is not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_CallbackSet (timer_ctrl_t * const          p_api_ctrl,                                  /* PRQA S 3673, 1505 # Advisory R-8.13, R-8.7 */
                              void (                      * p_callback)(timer_callback_args_t * p_args), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                              void * const                  p_context,                                   /* PRQA S 3673 # Advisory R-8.13 */
                              timer_callback_args_t * const p_callback_memory)                           /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_callback);
    FSP_PARAMETER_NOT_USED(p_context);
    FSP_PARAMETER_NOT_USED(p_callback_memory);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::compareMatchSet is not supported on the module LTSC.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_LTSC_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
 * @} (end addtogroup LTSC)
 **********************************************************************************************************************/

/* PRQA S 0380 -- */
