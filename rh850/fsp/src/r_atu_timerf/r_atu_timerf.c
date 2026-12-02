/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timerf.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUF" in ASCII, used to determine if channel is open. */
#define ATU_TIMERF_OPEN             (0x41545546U)
#define REG_SWITCHING_ACD           (0x7U)
#define INPUT_CAPTURE_DETECTED      (0x1U)
#define RESET_0                     (0x0U)
#define RESET_F                     (0xFFFFFFFFU)
#define PRKEY_CODE                  (0xC901)
#define ATU_TIMERF_MAX_COMPARE_B    (UINT16_MAX) /* PRQA S 1534 # Advisory R-2.5 */

/** Check if compare value is within valid range (16-bit) */
/* PRQA S 3472, 1534 ++ # Advisory D-4.9, Advisory R-2.5 */
#define ATU_TIMERF_IS_VALID_COMPARE_VALUE(value, match_channel) \
    (((value) > 0U) &&                                          \
     ((((match_channel) == TIMER_COMPARE_MATCH_B) &&            \
       ((value) <= ATU_TIMERF_MAX_COMPARE_B)) ||                \
      ((match_channel) != TIMER_COMPARE_MATCH_B)))

/* PRQA S 3472, 1534 -- */

/* Memory address of DNFA control and enable registers for ATU units . */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timerf_common_open(atu_timerf_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static void r_atu_timerf_hardware_initialize(atu_timerf_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg);

static fsp_err_t r_atu_timerf_register_comparematchset(atu_timerf_instance_ctrl_t * const p_instance_ctrl,
                                                       uint32_t const                     compare_match_value,
                                                       timer_compare_match_t const        match_channel);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timerf_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer f implementation of timer interface. */
const timer_api_t g_timer_on_atu_timerf =            /* PRQA S 1502, 1533 # Advisory R-2.8, Advisory R-8.9 */
{
    .open            = R_ATU_TIMERF_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_ATU_TIMERF_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_ATU_TIMERF_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_ATU_TIMERF_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_ATU_TIMERF_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_ATU_TIMERF_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_ATU_TIMERF_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_ATU_TIMERF_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_ATU_TIMERF_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_ATU_TIMERF_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_ATU_TIMERF_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_ATU_TIMERF_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_ATU_TIMERF_Close,           /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERF
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU implementation of the general timer can accept a atu_timerf_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initializes control structure. */
    r_atu_timerf_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU_TIMERF. */
    r_atu_timerf_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable interrupts. */
    if ((int32_t) p_cfg->cycle_end_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = ATU_TIMERF_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Stop (timer_ctrl_t * const p_ctrl)                                 /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    /* TSTRF - Timer Start Register F */
    p_instance_ctrl->p_reg->TSTRF &= ~((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Start (timer_ctrl_t * const p_ctrl)                                /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(!((ATU_TIMERF_ROTATION_SPEED_PULSE_MEASUREMENT == p_extend->operation_mode) &&
                       (p_extend->subblock < 3U)),
                     FSP_ERR_UNSUPPORTED);
#else
    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t subblock = p_extend->subblock;

    /* TSTRF - Timer Start Register F */
    p_instance_ctrl->p_reg->TSTRF |= ((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enables operational features and loads optional range compare/upper-limit settings.
 *
 * Implements @ref timer_api_t::enable.
 *
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Disables operational features and clears programmable registers related to
 * range compare, output compare, upper limits.
 *
 * Implements @ref timer_api_t::disable.
 *
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Sets the period for the down counter.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Resets internal state and counters according to the configuration.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Reset (timer_ctrl_t * const p_ctrl)                                /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    /* ECNTAFx - Time Measurement Counters CFx */
    p_instance_ctrl->p_reg->SB[subblock].ECNTAF = RESET_0;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ECNTBFx - Time Measurement Counters CFx */
    p_instance_ctrl->p_reg->SB[subblock].ECNTBF = RESET_0;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ECNTCFx - Time Measurement Counters CFx */
    p_instance_ctrl->p_reg->SB[subblock].ECNTCF = RESET_0;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_extend->operation_mode == ATU_TIMERF_ROTATION_SPEED_PULSE_MEASUREMENT)
    {
        p_instance_ctrl->p_reg->SB[subblock].GRDF = RESET_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERF_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
 * @retval FSP_SUCCESS                   Current timer state and counter value set successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;                                             /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    uint32_t pclk_freq_hz = ATU_TIMERF_CFG_CLOCK;

    /* Get ATU clock divider. */
    uint16_t pclk_divisor    = (0U);
    uint32_t clock_frequency = (0U);

    switch (p_extend->clock_source)
    {
        case ATU_TIMERF_CLOCK_CK1:
        {
            pclk_divisor    = p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERF_CLOCK_CK2:
        {
            pclk_divisor    = p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERF_CLOCK_CK3:
        {
            pclk_divisor    = p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERF_CLOCK_CK4:
        case ATU_TIMERF_CLOCK_CK5:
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

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    /* Set to 0 to indicate N/A. */
    p_info->period_counts = 0;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current timer status and store it in provided pointer p_status.
 *
 * @retval FSP_SUCCESS                   Current timer state and counter value set successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;

    /* Get counter state. */
    p_status->state =
        ((((uint32_t) p_instance_ctrl->p_reg->TSTRF & ((uint32_t) 1U << (uint32_t) p_extend->subblock)) > /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
          0U) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);

    /* Get counter value. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].ECNTAF;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads the captured values for counter 1 and counter 2.
 *
 * @param[in]  p_ctrl                    Pointer to the control block.
 * @param[in]  value                     Pointer to the measurement value structure.
 *
 * @retval FSP_SUCCESS                   Captured values read successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl, capture_val, or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Read (timer_ctrl_t * const p_ctrl, measurement_val_t * value)      /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != value);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    atu_timerf_extended_cfg_t const * p_extend =
        (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    measurement_val_t measure_val = p_instance_ctrl->measure_val;

    value->edge_cnt  = measure_val.edge_cnt;
    value->timer_cnt = measure_val.timer_cnt;

    if (p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_PWM_INPUT_WAVEFORM)
    {
        value->off_duty_cnt = measure_val.off_duty_cnt;
        value->pwm_cycle    = measure_val.pwm_cycle;
        if (p_extend->backup_save == ATU_TIMERF_SAVED)
        {
            value->bkp_off_duty_cnt = measure_val.bkp_off_duty_cnt;
            value->bkp_pwm_cycle    = measure_val.bkp_pwm_cycle;
        }
    }
    else if (p_extend->operation_mode == ATU_TIMERF_ROTATION_SPEED_PULSE_MEASUREMENT)
    {
        value->off_duty_cnt = measure_val.off_duty_cnt;
        value->pwm_cycle    = measure_val.pwm_cycle;
        if (p_extend->backup_save == ATU_TIMERF_SAVED)
        {
            value->bkp_off_duty_cnt = measure_val.bkp_off_duty_cnt;
            value->bkp_pwm_cycle    = measure_val.bkp_pwm_cycle;
            value->bkp_timer_cnt    = measure_val.bkp_timer_cnt;
        }
    }
    else if ((p_extend->operation_mode == ATU_TIMERF_UP_DOWN_EVENT_COUNT) ||
             (p_extend->operation_mode == ATU_TIMERF_FOUR_TIME_MULTIPLICATION_EVENT_COUNT))
    {
        value->ud_cnt = measure_val.ud_cnt;
    }
    else if ((p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_HIGH_LOW_INPUT) ||
             (p_extend->operation_mode == ATU_TIMERF_EDGE_COUNTING))
    {
        value->period_cnt = measure_val.period_cnt;
    }
    else if (p_extend->operation_mode == ATU_TIMERF_EFFECTIVE_EDGE_INTERVAL_COUNTING)
    {
        value->edge_cnt = measure_val.edge_cnt;
    }
    else
    {
        /* empty */
    }

    /* Return the unsupported error. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the compare match value for the specified compare match channel.
 *
 * In the ATU_TIMERF driver, the generic timer compare match channels are mapped as follows:
 * - TIMER_COMPARE_MATCH_A: GRAF register
 * - TIMER_COMPARE_MATCH_B: GRBF register
 * - TIMER_COMPARE_MATCH_D: GRDF register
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
 * @retval FSP_ERR_INVALID_MODE     Unsupported or incorrect mode.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT compare_match_value is invalid.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_CompareMatchSet (timer_ctrl_t * const        p_ctrl,               /* PRQA S 1505 # Advisory R-8.7 */
                                        uint32_t const              compare_match_value,
                                        timer_compare_match_t const match_channel)
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(ATU_TIMERF_IS_VALID_COMPARE_VALUE(compare_match_value, match_channel), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1842, 3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */
#endif

    fsp_err_t err = FSP_SUCCESS;

    err = r_atu_timerf_register_comparematchset(p_instance_ctrl, compare_match_value, match_channel);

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
fsp_err_t R_ATU_TIMERF_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timerf_instance_ctrl_t * p_ctrl = (atu_timerf_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(p_callback);            /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
#endif

    /* Store callback and context */

    p_ctrl->p_callback = p_callback;

    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops Timer F operation, clears hardware configuration registers, and disables interrupts.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                   Timer closed successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERF_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
    atu_timerf_instance_ctrl_t * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Disable interrupts */
    if ((int32_t) p_instance_ctrl->p_cfg->cycle_end_irq >= 0)
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
    }

    p_instance_ctrl->open = RESET_0;

    uint8_t subblock = p_extend->subblock;

    /* TSTRF - Timer Start Register F */
    p_instance_ctrl->p_reg->TSTRF &= ~((uint32_t) 1U << (uint32_t) subblock);   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TCR1Fx - Timer Control Registers 1Fx */
    p_instance_ctrl->p_reg->SB[subblock].TCR1F = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TCR2Fx - Timer Control Registers 2Fx */
    p_instance_ctrl->p_reg->SB[subblock].TCR2F = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* BKCRFx - Backup Control Register Fx */
    p_instance_ctrl->p_reg->SB[subblock].BKCRF = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIERFx - Timer Interrupt Enable Registers Fx */
    p_instance_ctrl->p_reg->SB[subblock].TIERF = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* NCCRF - Noise Canceller Control Register F */
    p_instance_ctrl->p_reg->NCCRF &= ~((uint32_t) 1U << (uint32_t) subblock);   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* NCMCR1F - Noise Cancellation Mode Channel Register 1F */
    p_instance_ctrl->p_reg->NCMCR1F &= ~((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* NCMCR2F - Noise Cancellation Mode Channel Register 2F */
    p_instance_ctrl->p_reg->NCMCR2F &= ~((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* NCRFAx - Noise Cancel Registers FAx */
    p_instance_ctrl->p_reg->SB[subblock].NCRFA = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* NCRFBx - Noise Cancel Registers FBx */
    p_instance_ctrl->p_reg->SB[subblock].NCRFB = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ECNTAFx - Time Measurement Counters AFx */
    p_instance_ctrl->p_reg->SB[subblock].ECNTAF = RESET_0;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ECNTBFx - Time Measurement Counters BFx */
    p_instance_ctrl->p_reg->SB[subblock].ECNTBF = RESET_0;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ECNTCFx - Time Measurement Counters CFx */
    p_instance_ctrl->p_reg->SB[subblock].ECNTCF = RESET_0;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* GRAFx - General Registers AFx */
    p_instance_ctrl->p_reg->SB[subblock].GRAF = RESET_F;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* GRBFx - General Registers BFx */
    p_instance_ctrl->p_reg->SB[subblock].GRBF = (uint16_t) RESET_F;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* GRDFx - General Registers DFx */
    p_instance_ctrl->p_reg->SB[subblock].GRDF = RESET_F;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU_TIMERF)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes compare match registers.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  compare_match_value     Compare match value.
 * @param[in]  match_channel           Compare match channel.
 **********************************************************************************************************************/
static fsp_err_t r_atu_timerf_register_comparematchset (atu_timerf_instance_ctrl_t * const p_instance_ctrl,            /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                                        uint32_t const                     compare_match_value,
                                                        timer_compare_match_t const        match_channel)
{
    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    if (((p_extend->operation_mode == ATU_TIMERF_EDGE_COUNTING) ||
         (p_extend->operation_mode == ATU_TIMERF_UP_DOWN_EVENT_COUNT) ||
         (p_extend->operation_mode == ATU_TIMERF_FOUR_TIME_MULTIPLICATION_EVENT_COUNT)) &&
        (match_channel == TIMER_COMPARE_MATCH_A))
    {
        /* GRAFx uses as a compare match in this function */
        p_instance_ctrl->p_reg->SB[subblock].GRAF = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (((p_extend->operation_mode == ATU_TIMERF_EFFECTIVE_EDGE_INTERVAL_COUNTING) ||
              (p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_HIGH_LOW_INPUT) ||
              (p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_PWM_INPUT_WAVEFORM) ||
              (p_extend->operation_mode == ATU_TIMERF_ROTATION_SPEED_PULSE_MEASUREMENT)) &&
             (match_channel == TIMER_COMPARE_MATCH_B))
    {
        /* GRBFx uses as a compare match in this function */
        p_instance_ctrl->p_reg->SB[subblock].GRBF = (uint16_t) compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((match_channel == TIMER_COMPARE_MATCH_D))
    {
        if ((p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_PWM_INPUT_WAVEFORM))
        {
            /* GRDFx uses as a compare match in this function */
            p_instance_ctrl->p_reg->SB[subblock].GRDF = compare_match_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            return FSP_ERR_INVALID_MODE;
        }
    }
    else
    {
        return FSP_ERR_INVALID_MODE;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerf_common_open (atu_timerf_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set Base address of ATU module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_F_Type *) R_ATU_TIMER_F; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU.
 *
 * @param[in]  p_instance_ctrl          Instance control block.
 * @param[in]  p_cfg                    Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerf_hardware_initialize (atu_timerf_instance_ctrl_t * const p_instance_ctrl,
                                              timer_cfg_t const * const          p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timerf_extended_cfg_t const * p_extend = (atu_timerf_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    uint32_t atu_reg = (0U);

    /* TCR1Fx - Timer Control Registers 1Fx */
    /* CKSELFx - Clock select Fx */
    atu_reg |= ((uint32_t) p_extend->clock_source << (uint32_t) R_ATU_TIMER_F_SB_TCR1F_CKSELFx_Pos);

    /* MDFx - Timer operation mode Fx */
    atu_reg |= ((uint32_t) p_extend->operation_mode << (uint32_t) R_ATU_TIMER_F_SB_TCR1F_MDFx_Pos);

    /* EGSELFx - Edge select Fx */
    atu_reg |= ((uint32_t) p_extend->edge_select << (uint32_t) R_ATU_TIMER_F_SB_TCR1F_EGSELFx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TCR1F = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = (0U);

    /* TCR2Fx - Timer Control Registers 2Fx */
    /* EISELEFx - Event input selection enable Fx */
    atu_reg |= ((uint32_t) p_extend->input_select << (uint32_t) R_ATU_TIMER_F_SB_TCR2F_EISELEFx_Pos);

    /* EISELFx - Event input selection Fx */
    atu_reg |= ((uint32_t) p_extend->select_event_signal << (uint32_t) R_ATU_TIMER_F_SB_TCR2F_EISELFx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TCR2F = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = (0U);

    /* PVFCRF - Private Function Control Register F */
    p_instance_ctrl->p_reg->PVFCRF = (uint16_t) ((uint16_t) PRKEY_CODE | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 ((uint16_t) p_extend->compare_match <<
                                                  (uint16_t) R_ATU_TIMER_F_PVFCRF_GRDFCMEN_Pos));

    atu_reg = (0U);

    if (p_extend->backup_save == ATU_TIMERF_SAVED)
    {
        /* BKENCFx - Backup enable C */
        atu_reg |= (0x1U << R_ATU_TIMER_F_SB_BKCRF_BKENCFx_Pos);

        if (subblock > 2U)
        {
            /* BKENDFx - Backup enable D */
            atu_reg |= (0x1U << R_ATU_TIMER_F_SB_BKCRF_BKENDFx_Pos);

            /* BKENAFx - Backup enable A */
            atu_reg |= (0x1U << R_ATU_TIMER_F_SB_BKCRF_BKENAFx_Pos);
        }
    }

    p_instance_ctrl->p_reg->SB[subblock].BKCRF = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = (0U);

    /* TIERFx - Timer Interrupt Enable Registers Fx */
    /* OVECFx - Overflow interrupt enable CFx */
    atu_reg |= ((uint32_t) p_extend->overflow_interrupt_cfx << (uint32_t) R_ATU_TIMER_F_SB_TIERF_OVECFx_Pos);

    /* OVEBFx - Overflow interrupt enable BFx */
    atu_reg |= ((uint32_t) p_extend->overflow_interrupt_bfx << (uint32_t) R_ATU_TIMER_F_SB_TIERF_OVEBFx_Pos);

    /* OVEAFx - Overflow interrupt enable AFx */
    atu_reg |= ((uint32_t) p_extend->overflow_interrupt_afx << (uint32_t) R_ATU_TIMER_F_SB_TIERF_OVEAFx_Pos);

    /* ICIEFx - Input capture interrupt enable Fx */
    atu_reg |= ((uint32_t) p_extend->input_capture_interrupt << (uint32_t) R_ATU_TIMER_F_SB_TIERF_ICIEFx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TIERF = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set timer compare match A */
    (void) r_atu_timerf_register_comparematchset(p_instance_ctrl, p_extend->timer_compare_match_a,
                                                 TIMER_COMPARE_MATCH_A);

    /* Set timer compare match B */
    (void) r_atu_timerf_register_comparematchset(p_instance_ctrl, p_extend->timer_compare_match_b,
                                                 TIMER_COMPARE_MATCH_B);

    /* Set timer compare match D */
    (void) r_atu_timerf_register_comparematchset(p_instance_ctrl, p_extend->timer_compare_match_d,
                                                 TIMER_COMPARE_MATCH_D);

    /* NCCRF - Noise Canceller Control Register F */
    /* NCEFx - Noise canceler enable Fx */
    if (p_extend->noise_cancellation_control == ATU_TIMERF_NOISE_CANCELLATION_IS_ENABLED)
    {
        p_instance_ctrl->p_reg->NCCRF |= ((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* NCMCR1F - Noise Cancellation Mode Channel Register 1F */
        /* NCM1Fx - Channel x Noise Cancel Mode */
        if (p_extend->noise_cancellation_mode != ATU_TIMERF_PREMATURE_TRANSITION_MODE)
        {
            p_instance_ctrl->p_reg->NCMCR1F |= ((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* NCMCR2F - Noise Cancellation Mode Channel Register 2F */
            /* NCM2Fx - Channel x Noise Cancel Mode */
            if (p_extend->noise_cancellation_mode == ATU_TIMERF_LEVEL_ACCUMULATION_MODE)
            {
                p_instance_ctrl->p_reg->NCMCR2F |= ((uint32_t) 1U << (uint32_t) subblock);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_instance_ctrl->p_reg->NCMCR2F &= ~((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
        else
        {
            p_instance_ctrl->p_reg->NCMCR1F &= ~((uint32_t) 1U << (uint32_t) subblock); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        p_instance_ctrl->p_reg->NCCRF &= ~((uint32_t) 1U << (uint32_t) subblock);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* NCRFAx - Noise Cancel Registers FAx */
    p_instance_ctrl->p_reg->SB[subblock].NCRFA = (p_extend->noise_period_count_a); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* NCRFBx - Noise Cancel Registers FBx */
    p_instance_ctrl->p_reg->SB[subblock].NCRFB = (p_extend->noise_period_count_b); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Measure value of ATU Timer F.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void r_atu_timerf_measure_val (atu_timerf_instance_ctrl_t * p_instance_ctrl)
{
    atu_timerf_extended_cfg_t const * p_extend =
        (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    measurement_val_t measure_val = {0};

    uint8_t subblock = p_extend->subblock;

    if ((p_extend->operation_mode == ATU_TIMERF_ROTATION_SPEED_PULSE_MEASUREMENT))
    {
        measure_val.off_duty_cnt = p_instance_ctrl->p_reg->SB[subblock].GRAF;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        measure_val.pwm_cycle    = p_instance_ctrl->p_reg->SB[subblock].GRCF;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        measure_val.edge_cnt     = p_instance_ctrl->p_reg->SB[subblock].ECNTBF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        measure_val.timer_cnt    = p_instance_ctrl->p_reg->SB[subblock].GRDF;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (p_extend->backup_save == ATU_TIMERF_SAVED)
        {
            /* ARSWAFx/ARSWCFx/ARSWDFx - Mapping to access register switching A/C/D */
            p_instance_ctrl->p_reg->SB[p_extend->subblock].BKCRF |= REG_SWITCHING_ACD;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            measure_val.bkp_pwm_cycle = p_instance_ctrl->p_reg->SB[subblock].GRCF;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            if (subblock >= 3U)
            {
                measure_val.bkp_off_duty_cnt = p_instance_ctrl->p_reg->SB[subblock].GRAF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                measure_val.bkp_timer_cnt    = p_instance_ctrl->p_reg->SB[subblock].GRDF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* ARSWAFx/ARSWCFx/ARSWDFx - Mapping to access register switching A/C/D */
            p_instance_ctrl->p_reg->SB[p_extend->subblock].BKCRF &= ~REG_SWITCHING_ACD;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else if (p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_PWM_INPUT_WAVEFORM)
    {
        measure_val.off_duty_cnt = p_instance_ctrl->p_reg->SB[subblock].GRAF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        measure_val.pwm_cycle    = p_instance_ctrl->p_reg->SB[subblock].GRCF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (p_extend->backup_save == ATU_TIMERF_SAVED)
        {
            /* ARSWAFx/ARSWCFx/ARSWDFx - Mapping to access register switching A/C/D */
            p_instance_ctrl->p_reg->SB[p_extend->subblock].BKCRF |= REG_SWITCHING_ACD;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            measure_val.bkp_pwm_cycle = p_instance_ctrl->p_reg->SB[subblock].GRCF;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            if (subblock >= 3U)
            {
                measure_val.bkp_off_duty_cnt = p_instance_ctrl->p_reg->SB[subblock].GRAF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* ARSWAFx/ARSWCFx/ARSWDFx - Mapping to access register switching A/C/D */
            p_instance_ctrl->p_reg->SB[p_extend->subblock].BKCRF &= ~REG_SWITCHING_ACD;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else if ((p_extend->operation_mode == ATU_TIMERF_MEASUREMENT_HIGH_LOW_INPUT) ||
             (p_extend->operation_mode == ATU_TIMERF_EDGE_COUNTING))
    {
        measure_val.period_cnt = p_instance_ctrl->p_reg->SB[subblock].CDRF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (p_extend->operation_mode == ATU_TIMERF_EFFECTIVE_EDGE_INTERVAL_COUNTING)
    {
        measure_val.edge_cnt = p_instance_ctrl->p_reg->SB[subblock].CDRF;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((p_extend->operation_mode == ATU_TIMERF_UP_DOWN_EVENT_COUNT) ||
             (p_extend->operation_mode == ATU_TIMERF_FOUR_TIME_MULTIPLICATION_EVENT_COUNT))
    {
        measure_val.ud_cnt = (uint16_t) p_instance_ctrl->p_reg->SB[subblock].GRBF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* empty */
    }

    p_instance_ctrl->measure_val = measure_val;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATU instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_atu_timerf_call_callback (atu_timerf_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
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
BSP_INTERRUPT_ATTRIBUTE void atu_timerf_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    atu_timerf_instance_ctrl_t      * p_instance_ctrl = (atu_timerf_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    atu_timerf_extended_cfg_t const * p_extend        =
        (atu_timerf_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                                    /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t      capture  = (0U);
    timer_event_t event    = TIMER_EVENT_CYCLE_END;
    uint8_t       subblock = p_extend->subblock;

    /* TSRFx - Timer Status Registers Fx */
    uint8_t status_flag = p_instance_ctrl->p_reg->SB[subblock].TSRF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    capture = p_instance_ctrl->p_reg->SB[subblock].CDRF;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if ((status_flag & INPUT_CAPTURE_DETECTED) != 0U)
    {
        event = TIMER_EVENT_INPUT_CAPTURE;
        r_atu_timerf_measure_val(p_instance_ctrl);
    }

    /* TSCRFx - Timer Status Clear Register Fx */
    if (status_flag != 0U)
    {
        p_instance_ctrl->p_reg->SB[subblock].TSCRF = 0x1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_atu_timerf_call_callback(p_instance_ctrl, event, capture);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
