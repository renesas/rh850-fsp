/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_tpba.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "TPBA" in ASCII. Used to determine if the control block is open. */
#define TPBA_OPEN            (0x54504241U)
#define TPBA_UNIT_COUNT      (2U)      /* PRQA S 1534 # Advisory R-2.5 */
#define TPBA_WAIT_TIMEOUT    (1000000U)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void      r_tpba_common_open(tpba_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static fsp_err_t r_tpba_hardware_initialize(tpba_instance_ctrl_t const * const p_instance_ctrl,
                                            timer_cfg_t const * const          p_cfg);
static void r_tpba_pattern_buffer_initialize(tpba_instance_ctrl_t const * const p_instance_ctrl,
                                             tpba_extended_cfg_t const        * p_extend);
static void r_tpba_interrupts_enable(tpba_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const    p_cfg);
static void      r_tpba_interrupts_disable(tpba_instance_ctrl_t const * const p_instance_ctrl);
static fsp_err_t r_tpba_wait_timer_stopped(tpba_instance_ctrl_t const * const p_instance_ctrl);

#if TPBA_CFG_PARAM_CHECKING_ENABLE
static uint16_t r_tpba_pattern_capacity_get(tpba_pattern_mode_t pattern_mode);
static uint16_t r_tpba_pattern_duty_max_get(tpba_pattern_mode_t pattern_mode);
static uint32_t r_tpba_period_max_get(tpba_pattern_mode_t pattern_mode);

#endif

static void r_tpba_call_callback(tpba_instance_ctrl_t const * p_ctrl, timer_event_t event, uint32_t capture);
static void r_tpba_interrupt_common(timer_event_t event);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void tpba_period_match_isr(void);
BSP_INTERRUPT_ATTRIBUTE void tpba_duty_match_isr(void);
BSP_INTERRUPT_ATTRIBUTE void tpba_pattern_match_isr(void);

/* PRQA S 3449, 3451 -- */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* TPBA implementation of timer interface. */
const timer_api_t g_timer_on_tpba =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_TPBA_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_TPBA_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_TPBA_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_TPBA_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_TPBA_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_TPBA_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_TPBA_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_TPBA_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_TPBA_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_TPBA_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_TPBA_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_TPBA_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_TPBA_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup TPBA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the TPBA module and applies the configuration.
 *
 * The TPBA implementation of the general timer accepts a @ref tpba_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          The control block is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT      A configuration value is invalid.
 * @retval FSP_ERR_TIMEOUT               Hardware did not enter the stopped state.
 * @retval FSP_ERR_INVALID_MODE          Only TIMER_MODE_PWM is supported.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    tpba_instance_ctrl_t * p_instance_ctrl = (tpba_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(TPBA_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(TIMER_MODE_PWM == p_cfg->mode, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(p_cfg->channel < TPBA_UNIT_COUNT, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((TIMER_SOURCE_DIV_1 == p_cfg->source_div) ||
                     (TIMER_SOURCE_DIV_2 == p_cfg->source_div) ||
                     (TIMER_SOURCE_DIV_4 == p_cfg->source_div) ||
                     (TIMER_SOURCE_DIV_8 == p_cfg->source_div),
                     FSP_ERR_INVALID_ARGUMENT);

    tpba_extended_cfg_t const * p_extend = (tpba_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN((TPBA_PATTERN_MODE_16BIT_64 == p_extend->pattern_mode) ||
                     (TPBA_PATTERN_MODE_8BIT_128 == p_extend->pattern_mode),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((TPBA_ACTIVE_LEVEL_HIGH == p_extend->active_level) ||
                     (TPBA_ACTIVE_LEVEL_LOW == p_extend->active_level),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((TPBA_RELOAD_TIMING_PATTERN_END == p_extend->reload_timing) ||
                     (TPBA_RELOAD_TIMING_PERIOD_END == p_extend->reload_timing),
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ASSERT(NULL != p_extend->p_pattern);
    FSP_ERROR_RETURN((p_extend->pattern_count > 0U) &&
                     (p_extend->pattern_count <= r_tpba_pattern_capacity_get(p_extend->pattern_mode)),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_cfg->period_counts > 0U) &&
                     (p_cfg->period_counts <= r_tpba_period_max_get(p_extend->pattern_mode)),
                     FSP_ERR_INVALID_ARGUMENT);

    for (uint16_t pattern_check_index = 0U; pattern_check_index < p_extend->pattern_count; pattern_check_index++)
    {
        FSP_ERROR_RETURN(p_extend->p_pattern[pattern_check_index] <= r_tpba_pattern_duty_max_get(
                             p_extend->pattern_mode),
                         FSP_ERR_INVALID_ARGUMENT);
    }
#endif

    /* Initialize the software control structure. */
    r_tpba_common_open(p_instance_ctrl, p_cfg);

    /* Configure TPBA registers while the timer is stopped. */
    fsp_err_t err = r_tpba_hardware_initialize(p_instance_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Configure interrupt routing and enable the configured CPU interrupt requests. */
    r_tpba_interrupts_enable(p_instance_ctrl, p_cfg);

    p_instance_ctrl->open = TPBA_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts TPBA counting.
 *
 * Implements @ref timer_api_t::start.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Start (timer_ctrl_t * const p_ctrl)                                      /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_reg->TS_b.TS0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops TPBA counting.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer stopped successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN              The control block is not open.
 * @retval FSP_ERR_TIMEOUT               Hardware did not enter the stopped state.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Stop (timer_ctrl_t * const p_ctrl)                                       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_reg->TT_b.TT0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_ERROR_RETURN(FSP_SUCCESS == r_tpba_wait_timer_stopped(p_instance_ctrl), FSP_ERR_TIMEOUT);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::enable is not supported by TPBA.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::disable is not supported by TPBA.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::reset is not supported by TPBA.
 *
 * @retval FSP_ERR_UNSUPPORTED    Function not supported.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Reset (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Updates the PWM period by generating a CMP0/TOL reload request.
 *
 * The new period is applied at the reload timing configured by RDM0.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_SUCCESS               Period updated or reload request generated successfully.
 * @retval FSP_ERR_ASSERTION         p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN          The control block is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  period_counts is outside the selected pattern-mode range.
 * @retval FSP_ERR_IN_USE            A CMP0/TOL reload request is already pending.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts)    /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);

    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    tpba_extended_cfg_t const * p_extend =
        (tpba_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN((period_counts > 0U) &&
                     (period_counts <= r_tpba_period_max_get(p_extend->pattern_mode)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /*
     * RSF0 indicates that a previous reload request for CMP0/TOL
     * has not yet been completed.
     */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->RSF_b.RSF0, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->CMP0_b.CMP0 =
        (uint16_t) (period_counts - 1U);

    /* PRQA S 0662 -- */

    p_instance_ctrl->p_reg->RDT_b.RDT0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::dutyCycleSet is not supported by TPBA.
 *
 * Use @ref R_TPBA_PatternDutySet to update an indexed TPBA duty pattern.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::compareMatchSet is not supported by TPBA.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                  uint32_t const              compare_match_value,
                                  timer_compare_match_t const match_channel)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(compare_match_value);
    FSP_PARAMETER_NOT_USED(match_channel);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Gets TPBA timer information.
 *
 * Implements @ref timer_api_t::infoGet.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    uint32_t const prescaler = 1UL << (uint32_t) p_instance_ctrl->p_cfg->source_div;

    p_info->clock_frequency = TPBA_CFG_CLOCK / prescaler;
    p_info->count_direction = TIMER_DIRECTION_UP;
    p_info->period_counts   = (uint32_t) p_instance_ctrl->p_reg->CMP0_b.CMP0 + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Gets the current TPBA state and counter value.
 *
 * Implements @ref timer_api_t::statusGet.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_status->state   = (0U != p_instance_ctrl->p_reg->TE_b.TE0) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->counter = p_instance_ctrl->p_reg->CNT0_b.CNT0;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops TPBA, clears writable configuration registers, and disables interrupts.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                   TPBA closed successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN              The control block is not open.
 * @retval FSP_ERR_TIMEOUT               Hardware did not enter the stopped state.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Close (timer_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    tpba_instance_ctrl_t * p_instance_ctrl = (tpba_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable interrupts before stopping so they remain disabled if stopping times out. */
    r_tpba_interrupts_disable(p_instance_ctrl);

    p_instance_ctrl->p_reg->TT_b.TT0 = 1U;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == r_tpba_wait_timer_stopped(p_instance_ctrl), FSP_ERR_TIMEOUT);

    p_instance_ctrl->p_reg->CTL         = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->CMP0_b.CMP0 = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->CMP1_b.CMP1 = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->RDM_b.RDM0  = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->TO_b.TO0    = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->TOE_b.TOE0  = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->TOL_b.TOL0  = 0U;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (uint16_t buffer_index = 0U; buffer_index < TPBA_BUFFER_WORD_COUNT; buffer_index++)
    {
        p_instance_ctrl->p_reg->DUTY_BUF[buffer_index].BUF = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the callback and callback context.
 *
 * Implements @ref timer_api_t::callbackSet.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                              void (                      * p_callback)(timer_callback_args_t * p_args),
                              void * const                  p_context,
                              timer_callback_args_t * const p_callback_memory)
{
    tpba_instance_ctrl_t * p_ctrl = (tpba_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(TPBA_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates one logical duty-pattern entry while TPBA is running or stopped.
 *
 * In 16-bit mode, one logical pattern maps to one TPBAnBUF register. In 8-bit mode, two logical patterns are packed
 * into one TPBAnBUF register. The driver uses read-modify-write in 8-bit mode to preserve the adjacent pattern.
 *
 * Pattern entries outside the currently active pattern count may be initialized before increasing the active pattern
 * count with @ref R_TPBA_PatternCountSet. When increasing the active pattern count, the application must initialize all
 * newly activated pattern entries before calling @ref R_TPBA_PatternCountSet.
 *
 * TPBAnBUF entries are rewritten immediately. When deterministic replacement of a running pattern sequence is required,
 * the application is responsible for selecting an appropriate update point according to the TPBA CNT1/CMP1 operation
 * described in the hardware user's manual.
 *
 * @param[in] p_ctrl              Pointer to the control block.
 * @param[in] pattern_index       Logical duty-pattern index.
 * @param[in] duty_cycle_counts   Duty value in timer counts.
 *
 * @retval FSP_SUCCESS                   Duty-pattern entry updated successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN              The control block is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT      Pattern index or duty value is invalid.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_PatternDutySet (timer_ctrl_t * const p_ctrl,                             /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
                                 uint16_t const       pattern_index,
                                 uint16_t const       duty_cycle_counts)
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    tpba_extended_cfg_t const  * p_extend;

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_extend = (tpba_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(pattern_index < r_tpba_pattern_capacity_get(p_extend->pattern_mode), FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(duty_cycle_counts <= r_tpba_pattern_duty_max_get(p_extend->pattern_mode),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    if (TPBA_PATTERN_MODE_16BIT_64 == p_extend->pattern_mode)
    {
        /* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->DUTY_BUF[pattern_index].BUF =
            duty_cycle_counts;

        /* PRQA S 0662 -- */
    }
    else
    {
        uint16_t const word_index  = pattern_index >> 1U;
        uint16_t       packed_duty =
            p_instance_ctrl->p_reg->DUTY_BUF[word_index].BUF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (0U == (pattern_index & 1U))
        {
            /*
             * Even logical pattern:
             * update the lower byte and preserve the upper byte.
             */
            packed_duty = (uint16_t) ((packed_duty & 0xFF00U) |
                                      (duty_cycle_counts & 0x00FFU));
        }
        else
        {
            /*
             * Odd logical pattern:
             * update the upper byte and preserve the lower byte.
             */
            packed_duty = (uint16_t) ((packed_duty & 0x00FFU) |
                                      (uint16_t) ((duty_cycle_counts & 0x00FFU) << 8U));
        }

        p_instance_ctrl->p_reg->DUTY_BUF[word_index].BUF = packed_duty; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the number of active duty patterns.
 *
 * When TPBA is running, the new pattern count is transferred to the internal CMP1 buffer at the next pattern match
 * timing. The application must initialize any newly activated pattern entries with @ref R_TPBA_PatternDutySet before
 * increasing the active pattern count.
 *
 * When TPBA is stopped, the CMP1 data register is updated without generating a reload request. The new pattern count is
 * transferred to the internal CMP1 buffer when counting starts.
 *
 * @param[in] p_ctrl         Pointer to the control block.
 * @param[in] pattern_count  Number of active logical duty patterns.
 *
 * @retval FSP_SUCCESS               Pattern count updated or reload request generated successfully.
 * @retval FSP_ERR_ASSERTION         p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN          The control block is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  pattern_count is zero or exceeds the selected pattern-mode capacity.
 * @retval FSP_ERR_IN_USE            A CMP1 reload request is already pending.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_PatternCountSet (timer_ctrl_t * const p_ctrl, uint16_t const pattern_count) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);

    tpba_extended_cfg_t const * p_extend =
        (tpba_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN((pattern_count > 0U) &&
                     (pattern_count <= r_tpba_pattern_capacity_get(p_extend->pattern_mode)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /*
     * RSF1 indicates that a previous reload request for CMP1 has not
     * completed. CMP1 must not be rewritten while RSF1 is set.
     */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->RSF_b.RSF1, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * CMP1 contains the terminal pattern index. Therefore, an active
     * pattern count of N is represented by CMP1 = N - 1.
     *//* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->CMP1_b.CMP1 =
        (uint8_t) (pattern_count - 1U);

    /* PRQA S 0662 -- */

    /*
     * During operation, request transfer from CMP1 to CB1. The transfer
     * occurs at the next pattern match timing.
     *
     * When stopped, counting start transfers the configured initial
     * values, so no reload request is created.
     */
    if (0U != p_instance_ctrl->p_reg->TE_b.TE0)  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->RDT_b.RDT1 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Selects timer-controlled or software-controlled TPBA output.
 *
 * When @ref TPBA_OUTPUT_CONTROL_TIMER is selected, TPBAnO is controlled by timer operation and outputs the configured
 * PWM waveform.
 *
 * When @ref TPBA_OUTPUT_CONTROL_SOFTWARE is selected, timer-controlled output is disabled and TPBAnO outputs the level
 * specified by TPBAnTO. Use @ref R_TPBA_OutputLevelSet to update the software-controlled output level.
 *
 * This API does not start or stop counter operation and does not modify the TPBAnTO or TPBAnTOL setting.
 *
 * Switching from timer-controlled output to software-controlled output and subsequently setting a new output level
 * require separate register writes. A transient output level may be observable between the two operations.
 *
 * @param[in] p_ctrl          Pointer to the control block.
 * @param[in] output_control  Output control source.
 *
 * @retval FSP_SUCCESS               Output control source updated successfully.
 * @retval FSP_ERR_ASSERTION         p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN          The control block is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  output_control is invalid.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_OutputControlSet (timer_ctrl_t * const p_ctrl, tpba_output_control_t const output_control) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl;                   /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TPBA_OUTPUT_CONTROL_SOFTWARE == output_control) ||
                     (TPBA_OUTPUT_CONTROL_TIMER == output_control),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* TOE0 selects software-controlled output or timer-controlled PWM output. */
    p_instance_ctrl->p_reg->TOE_b.TOE0 = (uint8_t) output_control; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the TPBA software-controlled output level.
 *
 * The timer-controlled output must first be disabled by selecting @ref TPBA_OUTPUT_CONTROL_SOFTWARE with
 * @ref R_TPBA_OutputControlSet.
 *
 * When timer-controlled output is disabled, TPBAnO outputs the level specified by TPBAnTO:
 *
 * - @ref TPBA_OUTPUT_LEVEL_LOW sets TPBAnO to low.
 * - @ref TPBA_OUTPUT_LEVEL_HIGH sets TPBAnO to high.
 *
 * Writing TPBAnTO while timer-controlled output is enabled is ignored by the hardware. This API therefore returns
 * FSP_ERR_IN_USE when TPBAnTOE0 is set.
 *
 * This API does not start or stop counter operation and does not modify the TPBAnTOE or TPBAnTOL setting.
 *
 * @param[in] p_ctrl        Pointer to the control block.
 * @param[in] output_level  Software-controlled output level.
 *
 * @retval FSP_SUCCESS               Software-controlled output level updated successfully.
 * @retval FSP_ERR_ASSERTION         p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN          The control block is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  output_level is invalid.
 * @retval FSP_ERR_IN_USE            Timer-controlled output is enabled.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_OutputLevelSet (timer_ctrl_t * const p_ctrl, tpba_output_level_t const output_level) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TPBA_OUTPUT_LEVEL_LOW == output_level) ||
                     (TPBA_OUTPUT_LEVEL_HIGH == output_level),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* TO0 writes are ignored by hardware while timer-controlled output is enabled. */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->TOE_b.TOE0, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->TO_b.TO0 = (uint8_t) output_level;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the active level of the timer-controlled TPBA output.
 *
 * The new active level is written to TPBAnTOL. When TPBA is running, a CMP0/TOL reload request is generated and the new
 * active level is applied at the reload timing configured by TPBAnRDM0.
 *
 * When TPBA is stopped, TPBAnTOL is updated without generating a reload request. The new active level is transferred to
 * the internal output-level buffer when counting starts.
 *
 * TPBAnTOL shares the RSF0/RDT0 reload group with TPBAnCMP0. This API returns FSP_ERR_IN_USE if a previous period or
 * active-level reload request is still pending.
 *
 * This setting affects timer-controlled output when TPBAnTOE0 is set. It does not change the software-controlled output
 * level stored in TPBAnTO.
 *
 * @param[in] p_ctrl        Pointer to the control block.
 * @param[in] active_level  Active level of the timer-controlled PWM output.
 *
 * @retval FSP_SUCCESS               Active level updated or reload request generated successfully.
 * @retval FSP_ERR_ASSERTION         p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN          The control block is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  active_level is invalid.
 * @retval FSP_ERR_IN_USE            A CMP0/TOL reload request is already pending.
 **********************************************************************************************************************/
fsp_err_t R_TPBA_ActiveLevelSet (timer_ctrl_t * const p_ctrl, tpba_active_level_t const active_level) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    tpba_instance_ctrl_t const * p_instance_ctrl = (tpba_instance_ctrl_t const *) p_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */

#if TPBA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(TPBA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN((TPBA_ACTIVE_LEVEL_HIGH == active_level) ||
                     (TPBA_ACTIVE_LEVEL_LOW == active_level),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /*
     * TOL shares reload group 0 with CMP0. Neither register should be
     * rewritten while the previous reload request is pending.
     */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->RSF_b.RSF0, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->TOL_b.TOL0 = (uint8_t) active_level;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * Request transfer from TOL to TOLB only while TPBA is running.
     * When stopped, the configured value is transferred when counting
     * starts.
     */
    if (0U != p_instance_ctrl->p_reg->TE_b.TE0)                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->RDT_b.RDT0 = 1U;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup TPBA)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the TPBA software control block.
 **********************************************************************************************************************/
static void r_tpba_common_open (tpba_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    p_instance_ctrl->p_cfg             = p_cfg;
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
    p_instance_ctrl->p_reg             = (0U == p_cfg->channel) ? R_TPBA0 : R_TPBA1; /* PRQA S 0306 # Advisory R-11.4 */
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of TPBA.
 **********************************************************************************************************************/
static fsp_err_t r_tpba_hardware_initialize (tpba_instance_ctrl_t const * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg)
{
    tpba_extended_cfg_t const * p_extend = (tpba_extended_cfg_t const *) p_cfg->p_extend;             /* PRQA S 0316 # Advisory R-11.5 */

    /* CTL can be configured only while TE0 is 0. */
    p_instance_ctrl->p_reg->TT_b.TT0 = 1U;                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(FSP_SUCCESS == r_tpba_wait_timer_stopped(p_instance_ctrl), FSP_ERR_TIMEOUT);

    p_instance_ctrl->p_reg->CTL_b.DPS  = (uint8_t) p_extend->pattern_mode;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->CTL_b.PRS  = (uint8_t) p_cfg->source_div;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->RDM_b.RDM0 = (uint8_t) p_extend->reload_timing;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->CMP0_b.CMP0 = (uint16_t) (p_cfg->period_counts - 1U);                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->CMP1_b.CMP1 = (uint8_t) (p_extend->pattern_count - 1U);                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->TOL_b.TOL0 = (uint8_t) p_extend->active_level;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->TO_b.TO0   = (TPBA_ACTIVE_LEVEL_LOW == p_extend->active_level) ? 1U : 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->TOE_b.TOE0 = p_extend->output_enable ? 1U : 0U;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_tpba_pattern_buffer_initialize(p_instance_ctrl, p_extend);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initializes all physical TPBA duty-buffer words from the unpacked logical pattern array.
 **********************************************************************************************************************/
static void r_tpba_pattern_buffer_initialize (tpba_instance_ctrl_t const * const p_instance_ctrl,
                                              tpba_extended_cfg_t const        * p_extend)
{
    for (uint16_t word = 0U; word < TPBA_BUFFER_WORD_COUNT; word++)
    {
        uint16_t packed_duty = 0U;

        if (TPBA_PATTERN_MODE_16BIT_64 == p_extend->pattern_mode)
        {
            if (word < p_extend->pattern_count)
            {
                packed_duty = p_extend->p_pattern[word];
            }
        }
        else
        {
            uint16_t const lower_index = (uint16_t) (word * 2U);
            uint16_t const upper_index = (uint16_t) (lower_index + 1U);

            if (lower_index < p_extend->pattern_count)
            {
                packed_duty = (uint16_t) (p_extend->p_pattern[lower_index] & 0x00FFU);
            }

            if (upper_index < p_extend->pattern_count)
            {
                packed_duty |= (uint16_t) ((p_extend->p_pattern[upper_index] & 0x00FFU) << 8U);
            }
        }

        p_instance_ctrl->p_reg->DUTY_BUF[word].BUF = packed_duty; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Configures TPBA interrupt selection and enables configured CPU interrupt requests.
 **********************************************************************************************************************/
static void r_tpba_interrupts_enable (tpba_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    tpba_extended_cfg_t const * p_extend = (tpba_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)
    R_BSP_IntSel_CfgEnable(p_extend->iprd_intsel_cfg);
    R_BSP_IntSel_CfgEnable(p_extend->idty_intsel_cfg);
    R_BSP_IntSel_CfgEnable(p_extend->ipat_intsel_cfg);
#endif

    if (FSP_INVALID_VECTOR != p_cfg->cycle_end_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_extend->duty_match_irq)
    {
        R_BSP_IrqCfgEnable(p_extend->duty_match_irq, p_extend->duty_match_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_extend->pattern_match_irq)
    {
        R_BSP_IrqCfgEnable(p_extend->pattern_match_irq, p_extend->pattern_match_ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Disables TPBA interrupt selection and configured CPU interrupt requests.
 **********************************************************************************************************************/
static void r_tpba_interrupts_disable (tpba_instance_ctrl_t const * const p_instance_ctrl)
{
    timer_cfg_t const         * p_cfg    = p_instance_ctrl->p_cfg;
    tpba_extended_cfg_t const * p_extend = (tpba_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)
    R_BSP_IntSel_CfgDisable(p_extend->iprd_intsel_cfg);
    R_BSP_IntSel_CfgDisable(p_extend->idty_intsel_cfg);
    R_BSP_IntSel_CfgDisable(p_extend->ipat_intsel_cfg);
#endif

    if (FSP_INVALID_VECTOR != p_cfg->cycle_end_irq)
    {
        R_BSP_IrqDisable(p_cfg->cycle_end_irq);
    }

    if (FSP_INVALID_VECTOR != p_extend->duty_match_irq)
    {
        R_BSP_IrqDisable(p_extend->duty_match_irq);
    }

    if (FSP_INVALID_VECTOR != p_extend->pattern_match_irq)
    {
        R_BSP_IrqDisable(p_extend->pattern_match_irq);
    }
}

/*******************************************************************************************************************//**
 * Waits until TE0 indicates that TPBA is stopped.
 **********************************************************************************************************************/
static fsp_err_t r_tpba_wait_timer_stopped (tpba_instance_ctrl_t const * const p_instance_ctrl)
{
    uint32_t timeout = TPBA_WAIT_TIMEOUT;

    while ((0U != p_instance_ctrl->p_reg->TE_b.TE0) && (timeout > 0U)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        timeout--;
    }

    return (0U == p_instance_ctrl->p_reg->TE_b.TE0) ? FSP_SUCCESS : FSP_ERR_TIMEOUT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

#if TPBA_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************//**
 * Returns the maximum number of logical patterns for the selected mode.
 **********************************************************************************************************************/
static uint16_t r_tpba_pattern_capacity_get (tpba_pattern_mode_t pattern_mode)
{
    return (TPBA_PATTERN_MODE_8BIT_128 == pattern_mode) ?
           TPBA_PATTERN_COUNT_8BIT_MAX : TPBA_PATTERN_COUNT_16BIT_MAX;
}

/*******************************************************************************************************************//**
 * Returns the maximum logical duty value for the selected mode.
 **********************************************************************************************************************/
static uint16_t r_tpba_pattern_duty_max_get (tpba_pattern_mode_t pattern_mode)
{
    return (TPBA_PATTERN_MODE_8BIT_128 == pattern_mode) ?
           TPBA_DUTY_COUNTS_8BIT_MAX : TPBA_DUTY_COUNTS_16BIT_MAX;
}

/*******************************************************************************************************************//**
 * Returns the maximum period count for the selected mode.
 **********************************************************************************************************************/
static uint32_t r_tpba_period_max_get (tpba_pattern_mode_t pattern_mode)
{
    return (TPBA_PATTERN_MODE_8BIT_128 == pattern_mode) ?
           TPBA_PERIOD_COUNTS_8BIT_MAX : TPBA_PERIOD_COUNTS_16BIT_MAX;
}

#endif

/*******************************************************************************************************************//**
 * Calls the user callback.
 **********************************************************************************************************************/
static void r_tpba_call_callback (tpba_instance_ctrl_t const * p_ctrl, timer_event_t event, uint32_t capture)
{
    timer_callback_args_t   args;
    timer_callback_args_t * p_args = (NULL != p_ctrl->p_callback_memory) ? p_ctrl->p_callback_memory : &args;

    p_args->event     = event;
    p_args->capture   = capture;
    p_args->p_context = p_ctrl->p_context;

    p_ctrl->p_callback(p_args);
}

/*******************************************************************************************************************//**
 * Common TPBA interrupt processing.
 **********************************************************************************************************************/
static void r_tpba_interrupt_common (timer_event_t event)
{
    FSP_CONTEXT_SAVE;

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    tpba_instance_ctrl_t const * p_instance_ctrl =
        (tpba_instance_ctrl_t const *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    if ((NULL != p_instance_ctrl) && (NULL != p_instance_ctrl->p_callback))
    {
        r_tpba_call_callback(p_instance_ctrl, event, 0U);
    }

    FSP_CONTEXT_RESTORE;
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void tpba_period_match_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_tpba_interrupt_common(TIMER_EVENT_CYCLE_END);
}

BSP_INTERRUPT_ATTRIBUTE void tpba_duty_match_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_tpba_interrupt_common(TIMER_EVENT_COMPARE_MATCH_0);
}

BSP_INTERRUPT_ATTRIBUTE void tpba_pattern_match_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_tpba_interrupt_common(TIMER_EVENT_COMPARE_MATCH_1);
}
