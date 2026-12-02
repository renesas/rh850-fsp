/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_tsg3.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "TSG3" in ASCII, used to determine if channel is open */
#define TSG3_OPEN                        (0x54534733U)
#define TSG3_CLOSE                       (0U)

/* Deadtime rewrite protection code */
#define TSG3_DEADTIME_PROTECT_KEYCODE    (0x5A5AU)

/* Total of interrupt types in module TSG3 */
#define TSG3_INTERRUPT_NUMBER_TOTAL      (17U)

/* Number of timer control output pins */
#define TSG3_TIMER_CTRL_PIN_NUMBER       (6U)

/* Number of timer operation modes */
#define TSG3_OPERATION_MODE_NUMBER       (5U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void tsg3_hw_init(tsg3_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static void tsg3_output_pin_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_interrupt_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_rewrite_mode_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_adc_trigger_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_shift_width_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_duty_cycle_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_compare_match_config(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_output_pin_ctrl_get(tsg3_instance_ctrl_t * const p_instance_ctrl,
                                     tsg3_output_control_t      * p_pin_ctrl_info);
static void tsg3_output_low_level_set(tsg3_instance_ctrl_t * const p_instance_ctrl);
static void tsg3_call_callback(tsg3_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture);
static void tsg3_common_isr(timer_event_t event);
static void tsg3_get_interrupt_table(tsg3_instance_ctrl_t * const p_instance_ctrl,
                                     tsg3_interrupt_cfg_t       * p_interrupt_table);
static fsp_err_t tsg3_compare_register_write(tsg3_instance_ctrl_t * const p_instance_ctrl,
                                             timer_compare_match_t        cmp_reg_index,
                                             uint32_t                     compare_value);
static fsp_err_t   tsg3_trigger_reload_cmp_reg(tsg3_instance_ctrl_t * const p_instance_ctrl);
static inline bool tsg3_is_pending_reload_request(tsg3_instance_ctrl_t * const      p_instance_ctrl,
                                                  tsg3_extended_cfg_t const * const p_extend);

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE
static fsp_err_t tsg3_dma_initialize(tsg3_instance_ctrl_t * p_ctrl);

#endif

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/** Register base address table for TSG3 units */
static R_TSG31_Type * const g_tsg3_reg_table[3] = /* PRQA S 3218 # Advisory R-8.9 */
{
#ifdef R_TSG30

    /* TSG30 (Unit 0) */
    [TSG3_UNIT_0] = R_TSG30,           /* PRQA S 0306 # Advisory R-11.4 */
#endif
#ifdef R_TSG31

    /* TSG31 (Unit 1) */
    [TSG3_UNIT_1] = R_TSG31,           /* PRQA S 0306 # Advisory R-11.4 */
#endif
#ifdef R_TSG32

    /* TSG32 (Unit 2) */
    [TSG3_UNIT_2] = R_TSG32,           /* PRQA S 0306 # Advisory R-11.4 */
#endif
};

/** Number of noise filter pins that TSG3 unit support */
static uint8_t const g_tsg3_noise_filter_num_table[3] =                                             /* PRQA S 3218 # Advisory R-8.9 */
{
    [TSG3_UNIT_0] = 4U,                                                                             ///< Max number of noise filter that TSG30 supports
    [TSG3_UNIT_1] = 4U,                                                                             ///< Max number of noise filter that TSG31 supports
    [TSG3_UNIT_2] = 1U,                                                                             ///< Max number of noise filter that TSG32 supports
};

/** Table of Outputs (TSG3nO1-TSG3nO6) in each Operation Mode */
static uint16_t const g_tsg3_cmp_reg_mask[TSG3_OPERATION_MODE_NUMBER][TSG3_TIMER_CTRL_PIN_NUMBER] = /* PRQA S 3218 # Advisory R-8.9 */
{
    /* Bit mask is obtained from Compare register (0-12) and mapping corresponding in order from LSB */
    /* Pin         TSG3nO1, TSG3nO2, TSG3nO3, TSG3nO4, TSG3nO5, TSG3nO6 */

    /* Mode */
    [TSG3_OPERATION_MODE_PWM] =     {0x0006, 0x0018, 0x0060, 0x0180, 0x0600, 0x1800}, /* PWM*/

    [TSG3_OPERATION_MODE_HT_PWM] =  {0x0006, 0x0006, 0x0060, 0x0060, 0x0600, 0x0600}, /* HT_PWM */

    [TSG3_OPERATION_MODE_SP_PWM] =  {0x0006, 0x0006, 0x0060, 0x0060, 0x0600, 0x0600}, /* SP_PWM */

    [TSG3_OPERATION_MODE_120_DC] =  {0x0666, 0x1998, 0x0666, 0x1998, 0x0666, 0x1998}, /* 120_DC */

    [TSG3_OPERATION_MODE_HSP_PWM] = {0x0006, 0x0018, 0x0060, 0x0180, 0x0600, 0x1800}, /* HSP_PWM */
};

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** TSG3 Implementation of General Timer Driver  */
const timer_api_t g_timer_on_tsg3 =    /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_TSG3_Open,    /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close           = R_TSG3_Close,
    .start           = R_TSG3_Start,
    .stop            = R_TSG3_Stop,
    .reset           = R_TSG3_Reset,
    .enable          = R_TSG3_Enable,
    .disable         = R_TSG3_Disable,
    .periodSet       = R_TSG3_PeriodSet,
    .dutyCycleSet    = R_TSG3_DutyCycleSet,
    .compareMatchSet = R_TSG3_CompareMatchSet,
    .infoGet         = R_TSG3_InfoGet,
    .statusGet       = R_TSG3_StatusGet,
    .callbackSet     = R_TSG3_CallbackSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup TSG3
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the TSG3 module. Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                      Initialization was successful.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             The module is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid configuration parameters for specific mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg)      /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;                                /* PRQA S 0317 EOF # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != (p_cfg)));                                                        /* PRQA S 3432 EOF # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((NULL != (p_cfg->p_extend)));

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 EOF # Advisory R-11.5 */

    FSP_ASSERT((NULL != (p_instance_ctrl)));
    FSP_ERROR_RETURN((TSG3_OPEN != (p_instance_ctrl->open)), FSP_ERR_ALREADY_OPEN);

    /* Validate basic parameters */
    FSP_ERROR_RETURN((TSG3_UNIT_2 >= (p_extend->unit)), (FSP_ERR_INVALID_ARGUMENT));
    FSP_ERROR_RETURN((TSG3_IS_VALID_OPERATION_MODE(p_extend->operation_mode)), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 EOF # Advisory D-4.9 */
    FSP_ERROR_RETURN((TSG3_IS_VALID_INT_SKIPPING_RATE(p_extend->peak_valley_int_skipping_rate)),
                     FSP_ERR_INVALID_ARGUMENT);

    /* Validate HT-PWM mode specific parameters */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_CONFIG(p_extend->period_counts, (uint32_t) p_extend->deadtime_forward,
                                                     (uint32_t) p_extend->deadtime_reverse)),
                         FSP_ERR_INVALID_ARGUMENT);

        /* Validate duty cycle based on triangular wave mode */
        if (TSG3_TRIANGULAR_WAVE_SYMMETRIC == p_extend->triangular_wave_mode)
        {
            /* Validate symmetric duty cycle values if specified */
            if (0U != p_extend->u_phase_duty_cycle)
            {
                FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_DUTY_CYCLE(p_extend->u_phase_duty_cycle, p_extend->period_counts,
                                                                 p_extend->deadtime_forward,
                                                                 p_extend->deadtime_reverse)),
                                 FSP_ERR_INVALID_ARGUMENT);
            }

            if (0U != p_extend->v_phase_duty_cycle)
            {
                FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_DUTY_CYCLE(p_extend->v_phase_duty_cycle, p_extend->period_counts,
                                                                 p_extend->deadtime_forward,
                                                                 p_extend->deadtime_reverse)),
                                 FSP_ERR_INVALID_ARGUMENT);
            }

            if (0U != p_extend->w_phase_duty_cycle)
            {
                FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_DUTY_CYCLE(p_extend->w_phase_duty_cycle, p_extend->period_counts,
                                                                 p_extend->deadtime_forward,
                                                                 p_extend->deadtime_reverse)),
                                 FSP_ERR_INVALID_ARGUMENT);
            }
        }
        else
        {
            /* Validate asymmetric duty cycle configurations */
            if ((0U != p_extend->u_phase_asymmetric_duty.cmp_even_timing) ||
                (0U != p_extend->u_phase_asymmetric_duty.cmp_odd_timing))
            {
                FSP_ERROR_RETURN((TSG3_IS_VALID_ASYMMETRIC_DUTY_CONFIG(p_extend->u_phase_asymmetric_duty.cmp_odd_timing,
                                                                       p_extend->u_phase_asymmetric_duty.cmp_even_timing,
                                                                       p_extend->period_counts,
                                                                       (uint32_t) p_extend->deadtime_forward,
                                                                       (uint32_t) p_extend->deadtime_reverse)),
                                 FSP_ERR_INVALID_ARGUMENT);
            }

            if ((0U != p_extend->v_phase_asymmetric_duty.cmp_even_timing) ||
                (0U != p_extend->v_phase_asymmetric_duty.cmp_odd_timing))
            {
                FSP_ERROR_RETURN((TSG3_IS_VALID_ASYMMETRIC_DUTY_CONFIG(p_extend->v_phase_asymmetric_duty.cmp_odd_timing,
                                                                       p_extend->v_phase_asymmetric_duty.cmp_even_timing,
                                                                       p_extend->period_counts,
                                                                       (uint32_t) p_extend->deadtime_forward,
                                                                       (uint32_t) p_extend->deadtime_reverse)),
                                 FSP_ERR_INVALID_ARGUMENT);
            }

            if ((0U != p_extend->w_phase_asymmetric_duty.cmp_even_timing) ||
                (0U != p_extend->w_phase_asymmetric_duty.cmp_odd_timing))
            {
                FSP_ERROR_RETURN((TSG3_IS_VALID_ASYMMETRIC_DUTY_CONFIG(p_extend->w_phase_asymmetric_duty.cmp_odd_timing,
                                                                       p_extend->w_phase_asymmetric_duty.cmp_even_timing,
                                                                       p_extend->period_counts,
                                                                       (uint32_t) p_extend->deadtime_forward,
                                                                       (uint32_t) p_extend->deadtime_reverse)),
                                 FSP_ERR_INVALID_ARGUMENT);
            }
        }

        /* Validate Compare Match Interrupt Skipping parameters for HT-PWM mode */
        FSP_ERROR_RETURN((TSG3_IS_VALID_INT_SKIPPING_RATE(p_extend->compare_match_i3_skipping_rate)),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((TSG3_IS_VALID_INT_SKIPPING_RATE(p_extend->compare_match_i4_skipping_rate)),
                         FSP_ERR_INVALID_ARGUMENT);
    }

    /* Validate A/D trigger configuration if specified */
    if ((0U != (uint32_t) p_extend->adc_trigger_0_events) || (0U != (uint32_t) p_extend->adc_trigger_1_events))
    {
        FSP_ERROR_RETURN((TSG3_IS_VALID_ADC_TRIGGER_EVENTS(p_extend->operation_mode, p_extend->adc_trigger_0_events,
                                                           p_extend->deadtime_forward, p_extend->deadtime_reverse)),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((TSG3_IS_VALID_ADC_TRIGGER_EVENTS(p_extend->operation_mode, p_extend->adc_trigger_1_events,
                                                           p_extend->deadtime_forward, p_extend->deadtime_reverse)),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((TSG3_IS_VALID_ADC_SKIPPING_RATE(p_extend->adc_trigger_0_skipping_rate)),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((TSG3_IS_VALID_ADC_SKIPPING_RATE(p_extend->adc_trigger_1_skipping_rate)),
                         FSP_ERR_INVALID_ARGUMENT);
    }

#else

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 EOF # Advisory R-11.5 */
#endif

    /* Store configuration pointer in control block */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set register base address */
    p_instance_ctrl->p_reg = g_tsg3_reg_table[p_extend->unit];

    /* Set callback and context pointer */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Initialize hardware */
    tsg3_hw_init(p_instance_ctrl, p_cfg);

    if (NULL != p_extend->p_ioport)
    {
        uint8_t noise_filter_pin =
            (uint8_t) IOPORT_FILTER_SIGNAL_TSG30PTSI0 + ((uint8_t) p_extend->unit * 4U);

        for (uint8_t pin_idx = 0U; pin_idx < g_tsg3_noise_filter_num_table[p_extend->unit]; pin_idx++)
        {
            err = p_extend->p_ioport->p_api->noiseFilterEnable(p_extend->p_ioport->p_ctrl,
                                                               (ioport_filter_signal_t) noise_filter_pin); /* PRQA S 4342 EOF # Advisory R-10.5 */
            if (FSP_SUCCESS != err)
            {
                return err;
            }

            noise_filter_pin++;
        }
    }

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE
    if (NULL != p_extend->p_transfer)
    {
        err = tsg3_dma_initialize(p_instance_ctrl);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }
#endif

    /* Enable all configured interrupts */
    tsg3_interrupt_cfg_t interrupt_table[TSG3_INTERRUPT_NUMBER_TOTAL];
    tsg3_get_interrupt_table(p_instance_ctrl, interrupt_table);

    for (uint8_t int_idx = 0; int_idx < TSG3_INTERRUPT_NUMBER_TOTAL; int_idx++)
    {
        if ((interrupt_table[int_idx].irq >= (IRQn_Type) 0) && (interrupt_table[int_idx].ipl != BSP_IRQ_DISABLED)) /* PRQA S 4332 # Advisory R-10.5 */
        {
            R_BSP_IrqCfgEnable(interrupt_table[int_idx].irq, interrupt_table[int_idx].ipl, p_instance_ctrl);
        }
    }

    /* TSG3 module is initialized */
    p_instance_ctrl->open = TSG3_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops counter, disables interrupts, disables output pins, and clears internal driver data.  Implements
 * @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                  Module closed successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Close (timer_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;
    fsp_err_t err = FSP_SUCCESS;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Stop timer */
    p_instance_ctrl->p_reg->TSG3TRG1_b.TT = 1U; /* PRQA S 0662 EOF # DP_MSR_R-1.2_UC1 & DP_MSR_D-1.1_UC1 */

    /* Set TSG3nO1-6 output pins to Low level before closing */
    tsg3_output_low_level_set(p_instance_ctrl);

#if TSG3_CFG_DEADTIME_REWRITE_PROTECTION_ENABLE

    /* Disables deadtime rewriting of TSG3nDTC0 and TSG3nDTC1 */
    p_instance_ctrl->p_reg->TSG3DTPR_b.DTCM = 1U;
#endif

    /* Disable all configured interrupts */
    tsg3_interrupt_cfg_t interrupt_table[TSG3_INTERRUPT_NUMBER_TOTAL];
    tsg3_get_interrupt_table(p_instance_ctrl, interrupt_table);

    for (uint8_t int_idx = 0; int_idx < TSG3_INTERRUPT_NUMBER_TOTAL; int_idx++)
    {
        if ((interrupt_table[int_idx].irq >= (IRQn_Type) 0) && (interrupt_table[int_idx].ipl != BSP_IRQ_DISABLED)) /* PRQA S 4332 # Advisory R-10.5 */
        {
            R_BSP_IrqDisable(interrupt_table[int_idx].irq);
        }
    }

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_extend->p_transfer)
    {
        err = p_extend->p_transfer->p_api->close(p_extend->p_transfer->p_ctrl);
    }
#endif

    /* Clear instance control block */
    p_instance_ctrl->open = TSG3_CLOSE;

    return err;
}

/*******************************************************************************************************************//**
 * Starts the timer. Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                  Timer started successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Start (timer_ctrl_t * const p_ctrl)       /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Start timer */
    p_instance_ctrl->p_reg->TSG3TRG0_b.TS = 1U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops the timer. Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                  Timer stopped successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Stop (timer_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Stop timer */
    p_instance_ctrl->p_reg->TSG3TRG1_b.TT = 1U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset TSG3 Counter Register. Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Timer reset successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Reset (timer_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    if (TIMER_STATE_COUNTING == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
    {
        /* Trigger start timer again while timer is counting to restart */
        /* The 18-bit counter is initialized when restarted */
        p_instance_ctrl->p_reg->TSG3TRG0_b.TS = 1U;
    }
    else
    {
        /* Do Nothing */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates period. The new period is updated immediately and the counter is reset to the maximum value.
 * Implements @ref timer_api_t::periodSet.
 *
 * NOTE: RSF bit is only valid in SIMULTANEOUS rewrite mode (TSG3nRMC = 0).
 * NOTE: TSG3nCMP1E should be rewritten after TSG3nCMP0E register has been rewritten to enable reloading.
 *
 * @retval FSP_SUCCESS                      Set Period successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_ABORTED                  Update period is aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT         Period counts is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     There is a pending reload request.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_IS_VALID_CARRIER_PERIOD(period_counts)), FSP_ERR_INVALID_ARGUMENT);

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_CARRIER_PERIOD(period_counts)), FSP_ERR_INVALID_ARGUMENT);
    }

#else

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
    if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Handle period update based on rewrite mode */
    if (TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection)
    {
        /* Write new period value to TSG3nCMP0E register */
        p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E = period_counts;

        /* Trigger reload and return any error from the reload process */
        err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
    }
    else
    {
        /* Write the period value to TSG3nCMP0E register immediately in anytime rewrite mode */
        p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E = period_counts;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set duty cycle for PWM output. Implements @ref timer_api_t::R_TSG3_DutyCycleSet
 *
 * @note RSF bit is only valid in SIMULTANEOUS rewrite mode (TSG3nRMC = 0).
 * @note In SIMULTANEOUS rewrite mode and Reload Trigger Factor is Rewrite by compare register 1, set duty cycle for
 * phase U to trigger reload. Then, to set duty cycle for phase V and phase W, it is mandatory to call setting duty
 * cycle phase U after setting phase V and phase W for loading new value to buffer registers.
 * @note For updating only one phase per period, select Reload Trigger Factor is Independence mode.
 *
 * @param[in] p_ctrl            Pointer to instance control block.
 * @param[in] duty_cycle_counts Duty cycle to set in counts.
 * @param[in] pin               Use tsg3_pwm_phase_t to select TSG3_PWM_PHASE_U or TSG3_PWM_PHASE_V or TSG3_PWM_PHASE_W.
 *
 * @retval FSP_SUCCESS                      Duty cycle set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid duty cycle value or pin.
 * @retval FSP_ERR_INVALID_HW_CONDITION     There is a pending reload request.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;
    tsg3_pwm_phase_t             pin_out         = (tsg3_pwm_phase_t) pin;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((pin_out <= TSG3_PWM_PHASE_W), FSP_ERR_INVALID_ARGUMENT); /* Only U, V, W phases supported */
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
    if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
#if TSG3_CFG_PARAM_CHECKING_ENABLE
        uint32_t period_counts     = p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E;
        uint32_t deadtime_counts_0 = p_instance_ctrl->p_reg->TSG3DTC0W_b.DTC0;
        uint32_t deadtime_counts_1 = p_instance_ctrl->p_reg->TSG3DTC1W_b.DTC1;

        /* Validate duty cycle value against hardware constraints */
        FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_DUTY_CYCLE(duty_cycle_counts, period_counts, deadtime_counts_0,
                                                         deadtime_counts_1)),
                         FSP_ERR_INVALID_ARGUMENT);
#endif

        /* Set duty cycle based on pin selection */
        switch (pin_out)
        {
            case TSG3_PWM_PHASE_U:
            {
                /* U Phase - TSG3nO1/TSG3nO2 */
                /* Writing to CMPUE can automatically trigger reload */
                p_instance_ctrl->p_reg->TSG3CMPUE_b.CMPUE = duty_cycle_counts;
                break;
            }

            case TSG3_PWM_PHASE_V:
            {
                /* V Phase - TSG3nO3/TSG3nO4 */
                p_instance_ctrl->p_reg->TSG3CMPVE_b.CMPVE = duty_cycle_counts;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            case TSG3_PWM_PHASE_W:
            {
                /* W Phase - TSG3nO5/TSG3nO6 */
                p_instance_ctrl->p_reg->TSG3CMPWE_b.CMPWE = duty_cycle_counts;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            default:
            {
                /* Invalid pin selection */
                err = FSP_ERR_INVALID_ARGUMENT;
                break;
            }
        }

        if (FSP_SUCCESS == err)
        {
            /* For anytime rewrite mode in HT-PWM operation, trigger immediate reflection if enabled */
            if (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection)
            {
                /* Write 1 to TSG3nIMT to forcibly set/clear PWM output depending on the modified set value */
                /* This triggers immediate reflection of duty changes for U, V, W phases */
                p_instance_ctrl->p_reg->TSG3TRG2_b.IMT = 1U;
            }
        }
    }
    else if (TSG3_OPERATION_MODE_SP_PWM == p_extend->operation_mode)
    {
        /* Set duty cycle based on pin selection */
        switch (pin_out)
        {
            case TSG3_PWM_PHASE_U:
            {
#if TSG3_CFG_PARAM_CHECKING_ENABLE

                /* Validate duty cycle value against hardware constraints */
                FSP_ERROR_RETURN((TSG3_IS_VALID_SP_PWM_DUTY_CYCLE(duty_cycle_counts,
                                                                  p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E)),
                                 FSP_ERR_INVALID_ARGUMENT);
#endif

                /* Configure U Phase duty cycle (TSG3nUPWE) */
                /* Writing to TSG3nUPWE can automatically trigger reload */
                p_instance_ctrl->p_reg->TSG3UPWE_b.UPWE = duty_cycle_counts;
                break;
            }

            case TSG3_PWM_PHASE_V:
            {
#if TSG3_CFG_PARAM_CHECKING_ENABLE

                /* Validate duty cycle value against hardware constraints */
                FSP_ERROR_RETURN((TSG3_IS_VALID_SP_PWM_DUTY_CYCLE(duty_cycle_counts,
                                                                  p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E)),
                                 FSP_ERR_INVALID_ARGUMENT);
#endif

                /* Configure V Phase duty cycle (TSG3nVPWE) */
                p_instance_ctrl->p_reg->TSG3VPWE_b.VPWE = duty_cycle_counts;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            case TSG3_PWM_PHASE_W:
            {
#if TSG3_CFG_PARAM_CHECKING_ENABLE

                /* Validate duty cycle value against hardware constraints */
                FSP_ERROR_RETURN((TSG3_IS_VALID_SP_PWM_DUTY_CYCLE(duty_cycle_counts,
                                                                  p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E)),
                                 FSP_ERR_INVALID_ARGUMENT);
#endif

                /* Configure W Phase duty cycle (TSG3nWPWE) */
                p_instance_ctrl->p_reg->TSG3WPWE_b.WPWE = duty_cycle_counts;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            default:
            {
                /* Invalid pin selection */
                err = FSP_ERR_INVALID_ARGUMENT;
                break;
            }
        }
    }
    else if (TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode)
    {
#if TSG3_CFG_PARAM_CHECKING_ENABLE
        uint32_t period_counts     = p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E;
        uint32_t deadtime_counts_0 = p_instance_ctrl->p_reg->TSG3DTC0W_b.DTC0;
        uint32_t deadtime_counts_1 = p_instance_ctrl->p_reg->TSG3DTC1W_b.DTC1;

        /* Validate duty cycle value against hardware constraints */
        FSP_ERROR_RETURN((TSG3_IS_VALID_HSP_PWM_DUTY_CYCLE(duty_cycle_counts, period_counts, deadtime_counts_0,
                                                           deadtime_counts_1)),
                         FSP_ERR_INVALID_ARGUMENT);
#endif

        /* Set duty cycle based on pin selection */
        switch (pin_out)
        {
            case TSG3_PWM_PHASE_U:
            {
                /* Configure U Phase duty cycle (TSG3nHSPCMUE) */
                /* Writing to TSG3nHSPCMUE can automatically trigger reload */
                p_instance_ctrl->p_reg->TSG3HSPCMUE_b.HSPCMUE = duty_cycle_counts;
                break;
            }

            case TSG3_PWM_PHASE_V:
            {
                /* Configure V Phase duty cycle (TSG3nHSPCMVE) */
                p_instance_ctrl->p_reg->TSG3HSPCMVE_b.HSPCMVE = duty_cycle_counts;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            case TSG3_PWM_PHASE_W:
            {
                /* Configure W Phase duty cycle (TSG3nHSPCMWE) */
                p_instance_ctrl->p_reg->TSG3HSPCMWE_b.HSPCMWE = duty_cycle_counts;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            default:
            {
                /* Invalid pin selection */
                err = FSP_ERR_INVALID_ARGUMENT;
                break;
            }
        }
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set the compare value to compare register that could used to generate a correspond compare interrupt.
 *
 * In the TSG3 driver, the compare match channels are mapped in order from TIMER_COMPARE_MATCH_1 to
 * TIMER_COMPARE_MATCH_12, corresponding to TSG3 compare registers 1 through 12.
 *
 * Other compare match channels are not supported.
 *
 * Implements @ref timer_api_t::compareMatchSet.
 *
 * @retval FSP_SUCCESS              Compare value has been set successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Compare match channel is out of range or invalid compare value.
 * @retval FSP_ERR_UNSUPPORTED      Compare register is currently used by PWM output pins.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_CompareMatchSet (timer_ctrl_t * const        p_ctrl,
                                  uint32_t const              compare_match_value,
                                  timer_compare_match_t const match_channel)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

    /* Get compare register index */
    uint16_t cmp_reg_index = (uint16_t) match_channel;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_IS_VALID_COMPARE_REGISTER((uint32_t) cmp_reg_index)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((TSG3_IS_VALID_COMPARE_VALUE(compare_match_value)), FSP_ERR_INVALID_ARGUMENT);

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (TSG3_OPERATION_MODE_120_DC == p_extend->operation_mode)
    {
        FSP_ERROR_RETURN((TSG3_IS_VALID_120_DC_COMPARE_VALUE(compare_match_value,
                                                             p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E)),
                         FSP_ERR_INVALID_ARGUMENT);
    }

#else

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
    if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Writing to compare register in modes other than PWM and 120-DC requires conflict check */
    if ((TSG3_OPERATION_MODE_PWM != p_extend->operation_mode) &&
        (TSG3_OPERATION_MODE_120_DC != p_extend->operation_mode))
    {
        /* Check if compare register conflicts with PWM output pins */
        /* Get output pin control information for all pins */
        tsg3_output_control_t pin_ctrl_info[TSG3_TIMER_CTRL_PIN_NUMBER];
        tsg3_output_pin_ctrl_get(p_instance_ctrl, pin_ctrl_info);

        /* Check each output pin (TSG3nO1-TSG3nO6) to see if any enabled pin uses this compare register */
        for (uint8_t pin_index = 0U; pin_index < TSG3_TIMER_CTRL_PIN_NUMBER; pin_index++)
        {
            /* Get register mask for this pin in current operation mode */
            uint16_t reg_mask = g_tsg3_cmp_reg_mask[p_extend->operation_mode][pin_index];

            /* Check if this compare register is used by current pin */
            if (0U != (cmp_reg_index & reg_mask))
            {
                /* If this pin is disabled, there is a conflict */
                if (TSG3_OUTPUT_CONTROL_DISABLE == pin_ctrl_info[pin_index])
                {
                    return FSP_ERR_UNSUPPORTED;
                }
            }
        }
    }

    uint16_t cmp_reg;

    /* Flag to track whether CMP1E was written.
     * Writing to CMP1E automatically triggers hardware reload, so software trigger is not needed in that case. */
    bool cmp_reg1_written = false;

    /* Rewrite multiple compare registers (bit 1 = CMP1E, ..., bit 12 = CMP12E) */
    for (uint8_t cmp_reg_pos = 12U; cmp_reg_pos > 0U; cmp_reg_pos--)
    {
        /* Get every single compare register that need to be set */
        cmp_reg = cmp_reg_index & ((uint16_t) 1U << cmp_reg_pos);

        if (0U != cmp_reg)
        {
            /* Set compare value to the specified register */
            err = tsg3_compare_register_write(p_instance_ctrl, (timer_compare_match_t) cmp_reg, compare_match_value);

            if (1U == cmp_reg_pos)
            {
                /* Writing to CMP1E automatically triggers hardware reload, no software trigger needed */
                cmp_reg1_written = true;
            }
        }
    }

    /* In INDEPENDENCE mode, trigger software reload after all registers are written.
     * Skip if CMP1E was written, since writing CMP1E already triggered hardware reload automatically. */
    if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
        (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger) &&
        (false == cmp_reg1_written))
    {
        /* Trigger reload and return any error from the reload process */
        err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Gets timer information and store it in provided pointer p_info. Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                 Get the frequency, period and counter direction successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_info));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Get the frequency of the TSG3 clock */
    p_info->clock_frequency = TSG3_CFG_CLOCK;

    /* Get the counter period */
    p_info->period_counts = p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E;

    /* Get the counter direction for HT-PWM mode */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        /* Check the timer counter increment/decrement status output (TSG3nO0) signal */
        if (TSG3_O0_SIGNAL_18BIT_COUNTER == p_extend->output_pin_o0_counter_signal)
        {
            p_info->count_direction = \
                (1U == ((p_instance_ctrl->p_reg->TSG3STR0 &
                         R_TSG31_TSG3STR0_CUF_Msk) >>
                        R_TSG31_TSG3STR0_CUF_Pos)) ? TIMER_DIRECTION_DOWN : TIMER_DIRECTION_UP;
        }
        else
        {
            p_info->count_direction = \
                (1U == ((p_instance_ctrl->p_reg->TSG3STR0 &
                         R_TSG31_TSG3STR0_SUF_Msk) >>
                        R_TSG31_TSG3STR0_SUF_Pos)) ? TIMER_DIRECTION_DOWN : TIMER_DIRECTION_UP;
        }
    }
    else
    {
        /* Do nothing */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Retrieves the current state and counter value stores them in p_status. Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                 Get the current timer state and counter value successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_status));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Get counter state */
    p_status->state = (timer_state_t) p_instance_ctrl->p_reg->TSG3STR0_b.TE;

    /* Get counter value */
    p_status->counter = p_instance_ctrl->p_reg->TSG3CNTE_b.CNTE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_CallbackSet (timer_ctrl_t * const          p_api_ctrl,
                              void (                      * p_callback)(timer_callback_args_t * p_arg),
                              void * const                  p_context,
                              timer_callback_args_t * const p_callback_memory)
{
    tsg3_instance_ctrl_t * p_ctrl = (tsg3_instance_ctrl_t *) p_api_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT((NULL != p_callback));
    FSP_ERROR_RETURN((TSG3_OPEN == p_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enable TSG3 output pins (TSG3nO1-6). Sets output pins to timer output at the next TSG3nSBC peak/valley timing.
 * This function is available in HT-PWM mode only.
 * Implements @ref timer_api_t::enable.
 *
 * @retval FSP_SUCCESS              TSG3 output pins enabled successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Enable (timer_ctrl_t * const p_ctrl)
{
#if BSP_FEATURE_TSG3_OUTPUT_INACTIVE_FUNCTION_SUPPORT
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* TSG3nO1-6 inactive function is only available in HT-PWM mode */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        /* Enable TSG3nO1-6 output pins */
        /* Reload mode: set to timer output at the next TSG3nSBC peak/valley timing after the reload timing */
        /* Anytime rewrite mode: set to timer output at the next TSG3nSBC peak/valley timing */
        p_instance_ctrl->p_reg->TSG3IOC4_b.IASC = 0U;

        /* Check if the operation is in reload mode */
        if (TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection)
        {
            /* Trigger reload and return any error from the reload process */
            err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
        }
    }
    else
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Disable TSG3 output pins (TSG3nO1-6). Sets output pins to inactive level at the next TSG3nSBC peak/valley timing.
 * This function is available in HT-PWM mode only.
 * Implements @ref timer_api_t::disable.
 *
 * @retval FSP_SUCCESS              TSG3 output pins disabled successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_Disable (timer_ctrl_t * const p_ctrl)
{
#if BSP_FEATURE_TSG3_OUTPUT_INACTIVE_FUNCTION_SUPPORT
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* TSG3nO1-6 inactive function is only available in HT-PWM mode */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        /* Disable TSG3nO1-6 output pins */
        /* Reload mode: set to inactive level at the next TSG3nSBC peak/valley timing after the reload timing */
        /* Anytime rewrite mode: set to inactive level at the next TSG3nSBC peak/valley timing */
        p_instance_ctrl->p_reg->TSG3IOC4_b.IASC = 1U;

        /* Check if the operation is in reload mode */
        if (TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection)
        {
            /* Trigger reload and return any error from the reload process */
            err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
        }
    }
    else
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Rewrite the deadtime value with protection keycode.
 *
 * This function should be performed when rewrite method is simultaneous rewrite mode during timer operation.
 *
 * @retval FSP_SUCCESS                      Deadtime value rewritten successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_ABORTED                  Rewrite deadtime value has been aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid deadtime value.
 * @retval FSP_ERR_INVALID_HW_CONDITION     There is a pending reload request.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_DeadTimeReWrite (timer_ctrl_t * const p_ctrl, /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
                                  uint32_t const       deadtime_forward,
                                  uint32_t const       deadtime_reverse)
{
#if TSG3_CFG_DEADTIME_REWRITE_PROTECTION_ENABLE
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_IS_VALID_DEADTIME(deadtime_forward)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((TSG3_IS_VALID_DEADTIME(deadtime_reverse)), FSP_ERR_INVALID_ARGUMENT);

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_DEADTIME(deadtime_forward)), FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((TSG3_IS_VALID_HTPWM_DEADTIME(deadtime_reverse)), FSP_ERR_INVALID_ARGUMENT);
    }

    if (TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode)
    {
        FSP_ERROR_RETURN((TSG3_IS_VALID_HSP_PWM_DEADTIME(p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E,
                                                         (uint32_t) deadtime_forward, (uint32_t) deadtime_reverse)),
                         FSP_ERR_INVALID_ARGUMENT);
    }

 #else

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #endif

    /* Check if the timer is in running state and rewrite method is different from reload mode */
    if ((TIMER_STATE_COUNTING == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE)) &&
        (TSG3_REWRITE_MODE_SIMULTANEOUS != p_extend->rewrite_method_selection))
    {

        /* Deadtime rewrite should not be performed when rewrite method is not reload mode during timer operation */
        return FSP_ERR_ABORTED;
    }
    else
    {
        /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
        if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }

        /* Rewrite deadtime values with protection keycode */
        /* Rewrite Deadtime for forward switching (inactive to active transition) */
        p_instance_ctrl->p_reg->TSG3DTC0W = ((uint32_t) TSG3_DEADTIME_PROTECT_KEYCODE << R_TSG31_TSG3DTC0W_DTPR_Pos) |
                                            (deadtime_forward & TSG3_DTCW_MASK);

        /* Rewrite Deadtime for reverse switching (active to inactive transition) */
        p_instance_ctrl->p_reg->TSG3DTC1W = ((uint32_t) TSG3_DEADTIME_PROTECT_KEYCODE << R_TSG31_TSG3DTC1W_DTPR_Pos) |
                                            (deadtime_reverse & TSG3_DTCW_MASK);

        /* Trigger reload and return any error from the reload process (reload mode) */
        /* If it is anytime rewrite mode, trigger immediate at the update timing */
        err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(deadtime_forward);
    FSP_PARAMETER_NOT_USED(deadtime_reverse);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Set individual active level for TSG3 output pins (TSG3nO1-O6) when timer is stopped.
 *
 * Register Details:
 *
 * - TSG3IOC0: TSG3nTOE6-TSG3nTOE1 (bits 6-1) - Timer Output Enable
 *
 * - TSG3IOC2: TSG3nOL6-TSG3nOL1 (bits 14-9)  - Active Level Setting
 *
 * - TSG3IOC2: TSG3nTO6-TSG3nTO1 (bits 6-1)   - Latch Level Setting
 *
 * Output Level:
 *
 * | TSG3nOLm | TSG3nTOm | Output Level |
 * |----------|----------|--------------|
 * |    0     |    0     |  Low level   |
 * |    0     |    1     |  High level  |
 * |    1     |    0     |  High level  |
 * |    1     |    1     |  Low level   |
 *
 * Logic: Pin Output Level = High when (OLm != TOm), Low when (OLm == TOm)
 *
 * Hardware Constraints:
 *
 * - Timer must be STOPPED (TSG3nTE = 0) to change TOE register.
 *
 * - OL1-6 and TO1-6 bits can only be modified when corresponding TOE = 0 (Enables controlling of TSG3nO6-O1).
 *
 * @retval FSP_SUCCESS                  Output Active level set successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_IN_USE               Timer is currently running.
 * @retval FSP_ERR_INVALID_ARGUMENT     Invalid pin selection or active level value.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_OutputActiveLevelSet (timer_ctrl_t * const      p_ctrl,
                                       tsg3_pwm_pin_name_t const pin,
                                       tsg3_pin_level_t const    pin_level)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    /* TSG3nO1 - TSG3nO6 (pin 0-5) */
    FSP_ERROR_RETURN((pin <= TSG3_PWM_PIN_NAME_O6), FSP_ERR_INVALID_ARGUMENT);

    /* 0 = Low, 1 = High */
    FSP_ERROR_RETURN((pin_level <= TSG3_PIN_LEVEL_HIGH), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Check if timer is stopped */
    if (TIMER_STATE_COUNTING == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
    {
        return FSP_ERR_IN_USE;
    }

    /* Calculate TOE bit positions */
    uint32_t toe_bit_pos = R_TSG31_TSG3IOC0_TOE1_Pos + (uint32_t) pin;

    /* Calculate TO bit positions */
    uint32_t to_bit_pos = R_TSG31_TSG3IOC2_TO1_Pos + (uint32_t) pin;

    /* Calculate OL bit positions */
    uint32_t ol_bit_pos = R_TSG31_TSG3IOC2_OL1_Pos + (uint32_t) pin;

    /* Save current TOE state for the target pin */
    uint8_t original_toe = (p_instance_ctrl->p_reg->TSG3IOC0 >> toe_bit_pos) & 1U;

    /* Enable output (set TOE = 0) to allow TO and OL bits modification */
    p_instance_ctrl->p_reg->TSG3IOC0 &= ~(1U << toe_bit_pos);

    /* Read current TO (TSG3nTOm) value */
    uint16_t current_to = (p_instance_ctrl->p_reg->TSG3IOC2 >> to_bit_pos) & 1U;

    /* Calculate required OL (TSG3nOLm) value based on desired output level
     * From hardware table: Output = High when (OLm != TOm), Low when (OLm == TOm)
     * If desired_output = 0 (Low):  OLm should equal TOm
     * If desired_output = 1 (High): OLm should differ from TOm
     */
    uint16_t required_ol = 0U;
    required_ol = (pin_level == TSG3_PIN_LEVEL_LOW) ? current_to : ((uint16_t) (~current_to) & 1U);

    /* Set calculated OL value */
    if (0U != required_ol)
    {
        p_instance_ctrl->p_reg->TSG3IOC2 |= ((uint16_t) 1U << ol_bit_pos);
    }
    else
    {
        p_instance_ctrl->p_reg->TSG3IOC2 &= (~((uint16_t) 1U << ol_bit_pos));
    }

    /* Restore original TOE state */
    if (0U != original_toe)
    {
        p_instance_ctrl->p_reg->TSG3IOC0 |= (1U << toe_bit_pos);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set asymmetric duty cycle for PWM output in HT-PWM mode.
 *
 * This function allows setting different timing values for set and clear transitions,
 * enabling asymmetric triangular wave control.
 *
 * @retval FSP_SUCCESS                      Asymmetric duty cycle set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid timing values or pin.
 * @retval FSP_ERR_INVALID_HW_CONDITION     There is a pending reload request.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_AsymmetricDutyCycleSet (timer_ctrl_t * const p_ctrl,
                                         uint32_t const       cmp_odd_timing,
                                         uint32_t const       cmp_even_timing,
                                         uint32_t const       pin)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;
    tsg3_pwm_phase_t             pin_out         = (tsg3_pwm_phase_t) pin;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((pin_out <= TSG3_PWM_PHASE_W), FSP_ERR_INVALID_ARGUMENT); /* Only U, V, W phases supported */

    uint32_t period_counts     = p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E;
    uint32_t deadtime_counts_0 = p_instance_ctrl->p_reg->TSG3DTC0W_b.DTC0;
    uint32_t deadtime_counts_1 = p_instance_ctrl->p_reg->TSG3DTC1W_b.DTC1;

    /* Validate timing values */
    FSP_ERROR_RETURN((TSG3_IS_VALID_ASYMMETRIC_DUTY_CONFIG(cmp_odd_timing, cmp_even_timing, period_counts,
                                                           deadtime_counts_0, deadtime_counts_1)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Check if operation mode supports asymmetric duty cycle setting */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
        if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }

        /* Set asymmetric duty cycle based on pin selection */
        switch (pin_out)
        {
            case TSG3_PWM_PHASE_U:
            {
                /* U Phase - TSG3nO1 and TSG3nO2 */
                /* TSG3nCMP2E: TSG3nO1 set timing + TSG3nO2 clear timing */
                p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E = cmp_even_timing;

                /* TSG3nCMP1E: TSG3nO1 clear timing + TSG3nO2 set timing */
                p_instance_ctrl->p_reg->TSG3CMP1E_b.CMP1E = cmp_odd_timing;

                break;
            }

            case TSG3_PWM_PHASE_V:
            {
                /* V Phase - TSG3nO3 and TSG3nO4 */
                /* TSG3nCMP5E: TSG3nO3 clear timing + TSG3nO4 set timing */
                p_instance_ctrl->p_reg->TSG3CMP5E_b.CMP5E = cmp_odd_timing;

                /* TSG3nCMP6E: TSG3nO3 set timing + TSG3nO4 clear timing */
                p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E = cmp_even_timing;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            case TSG3_PWM_PHASE_W:
            {
                /* W Phase - TSG3nO5 and TSG3nO6 */
                /* TSG3nCMP9E: TSG3nO5 clear timing + TSG3nO6 set timing */
                p_instance_ctrl->p_reg->TSG3CMP9E_b.CMP9E = cmp_odd_timing;

                /* TSG3nCMP10E: TSG3nO5 set timing + TSG3nO6 clear timing */
                p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E = cmp_even_timing;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            default:
            {
                /* Invalid pin selection */
                err = FSP_ERR_INVALID_ARGUMENT;
                break;
            }
        }

        if (FSP_SUCCESS == err)
        {
            /* For anytime rewrite mode in HT-PWM operation, trigger immediate reflection if enabled */
            if (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection)
            {
                /* Write 1 to TSG3nIMT to forcibly set/clear PWM output depending on the modified set value */
                /* This triggers immediate reflection of duty changes for U, V, W phases */
                p_instance_ctrl->p_reg->TSG3TRG2_b.IMT = 1U;
            }
        }
    }
    else
    {

        /* Asymmetric duty cycle is only supported in HT-PWM mode */
        return FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Enable Software Output Control Function.
 *
 * Key Features:
 *
 * - Switch between 6 output patterns using TSG3nOPT1.TSG3nSPC2-0.
 *
 * - Control current direction with TSG3nOPT0.TSG3nIDC.
 *
 * - Automatic enable of software control (TSG3nOPT0.TSG3nSOC = 1).
 *
 * This function is not available in:
 *
 * - HSP-PWM mode.
 *
 * - 120-DC mode with output switch timing is set to Next cycle.
 *
 * - Anytime Rewrite.
 *
 * @retval FSP_SUCCESS                  Software output control configured and enabled successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_UNSUPPORTED          Function not supported in current operation mode or rewrite mode.
 * @retval FSP_ERR_INVALID_ARGUMENT     Invalid pattern or direction.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_SoftwareOutputControl (timer_ctrl_t * const                   p_ctrl,
                                        tsg3_software_output_direction_t const direction,
                                        tsg3_software_output_pattern_t const   pattern)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    /* Validate pattern and direction */
    FSP_ERROR_RETURN((pattern <= TSG3_SOFTWARE_OUTPUT_PATTERN_111), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((direction <= TSG3_SOFTWARE_OUTPUT_DIRECTION_REVERSED), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Software output control function is not available in HSP-PWM mode or anytime rewrite mode */
    if ((TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode) ||
        (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Software output control function is not available in 120-DC mode and output switch timing set to Next cycle */
    if ((TSG3_OPERATION_MODE_120_DC == p_extend->operation_mode) &&
        (TSG3_OUTPUT_SWITCH_TIMING_NEXT_CYCLE ==
         (tsg3_output_switch_timing_t) (p_instance_ctrl->p_reg->TSG3CTL8_b.S120DCO)))
    {
        return FSP_ERR_UNSUPPORTED;
    }

#if BSP_FEATURE_TSG3_EMU3S_IS_AVAILABLE

    /* Software output control function is not available in ESW function */
    if (1U == p_instance_ctrl->p_reg->TSG3OPT2_b.ESSC)
    {
        return FSP_ERR_UNSUPPORTED;
    }
#endif

    /* Set rotation direction with TSG3nOPT0.TSG3nIDC */
    p_instance_ctrl->p_reg->TSG3OPT0_b.IDC = (uint8_t) direction;

    /* Set the output pattern with TSG3nOPT1.TSG3nSPC2-0 */
    p_instance_ctrl->p_reg->TSG3OPT1_b.SPC = (uint8_t) pattern;

    /* TSG3nSTE should be clear while using Software Output Control Function to avoid unexpected output */
    if (TSG3_PATTERN_OUTPUT_TRIGGER_ENABLE == p_extend->pattern_control_trigger_enable)
    {
        /* The settings of the TSG3nOPT0.TSG3nSTE bit must not be changed while the timer is operating */
        if (TIMER_STATE_STOPPED != (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
        {
            /* If the counter is running, temporarily stop counter */
            p_instance_ctrl->p_reg->TSG3TRG1_b.TT = 1U;

            if (TIMER_STATE_STOPPED == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
            {
                /* Disables the TSG3nPTSI0 to TSG3nPTSI2 and TSG3nOPCI0, and TSG3nOPCI1 inputs. */
                p_instance_ctrl->p_reg->TSG3OPT0_b.STE = (uint8_t) TSG3_PATTERN_OUTPUT_TRIGGER_DISABLE;
            }
            else
            {

                /* If stopping counter fail, reject to avoid unexpected output */
                return FSP_ERR_ABORTED;
            }

            /* Restore previous state of counter */
            p_instance_ctrl->p_reg->TSG3TRG0_b.TS = 1U;
        }
        else
        {
            p_instance_ctrl->p_reg->TSG3OPT0_b.STE = (uint8_t) TSG3_PATTERN_OUTPUT_TRIGGER_DISABLE;
        }
    }

    /* Enable software output control */
    p_instance_ctrl->p_reg->TSG3OPT0_b.SOC = 1U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Release Software Output Control Function.
 *
 * This function implements the complete software output control release procedure according to the TSG3 hardware
 * specification and return to the previous operation mode.
 *
 * Release Procedure:
 *
 * - Set TSG3nSOC = 0 to start release process.
 *
 * - Execute reload to complete the release.
 *
 * This function is not available in:
 *
 * - HSP-PWM mode.
 *
 * - 120-DC mode with output switch timing is set to Next cycle.
 *
 * - Anytime Rewrite.
 *
 * @retval FSP_SUCCESS                  Software output control released successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION Reload request is pending.
 * @retval FSP_ERR_UNSUPPORTED          Function not supported in current operation mode or rewrite mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_SoftwareOutputControlRelease (timer_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Software output control function is not available in HSP-PWM mode or anytime rewrite mode */
    if ((TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode) ||
        (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Software output control function is not available in 120-DC mode and output switch timing set to Next cycle */
    if ((TSG3_OPERATION_MODE_120_DC == p_extend->operation_mode) &&
        (TSG3_OUTPUT_SWITCH_TIMING_NEXT_CYCLE ==
         (tsg3_output_switch_timing_t) (p_instance_ctrl->p_reg->TSG3CTL8_b.S120DCO)))
    {
        return FSP_ERR_UNSUPPORTED;
    }

#if BSP_FEATURE_TSG3_EMU3S_IS_AVAILABLE

    /* Software output control function is not available in ESW function */
    if (1U == p_instance_ctrl->p_reg->TSG3OPT2_b.ESSC)
    {
        return FSP_ERR_UNSUPPORTED;
    }
#endif

    /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
    if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* TSG3nSTE should be restored after using Software Output Control Function to avoid unexpected output */
    if (TSG3_PATTERN_OUTPUT_TRIGGER_ENABLE == p_extend->pattern_control_trigger_enable)
    {
        /* The settings of the TSG3nOPT0.TSG3nSTE bit must not be changed while the timer is operating */
        if (TIMER_STATE_STOPPED != (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
        {
            /* If the counter is running, temporarily stop counter */
            p_instance_ctrl->p_reg->TSG3TRG1_b.TT = 1U;

            if (TIMER_STATE_STOPPED == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
            {
                /* Enables the TSG3nPTSI0 to TSG3nPTSI2 and TSG3nOPCI0, and TSG3nOPCI1 inputs. */
                p_instance_ctrl->p_reg->TSG3OPT0_b.STE = (uint8_t) TSG3_PATTERN_OUTPUT_TRIGGER_ENABLE;
            }
            else
            {

                /* If stopping counter fail, reject to avoid unexpected output */
                return FSP_ERR_ABORTED;
            }

            /* Restore previous state of counter */
            p_instance_ctrl->p_reg->TSG3TRG0_b.TS = 1U;
        }
        else
        {
            /* Restore previous state of pattern output trigger */
            p_instance_ctrl->p_reg->TSG3OPT0_b.STE = (uint8_t) TSG3_PATTERN_OUTPUT_TRIGGER_ENABLE;
        }
    }

    /* Set TSG3nSOC = 0 to start software control release process */
    p_instance_ctrl->p_reg->TSG3OPT0_b.SOC = 0U;

    /* Execute reload to complete the release */
    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * Set the shift width of PWM output.
 *
 * This function is only supported in SP-PWM and HSP-PWM mode.
 *
 * @retval FSP_SUCCESS                      Shift width is set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid shift width or pin.
 * @retval FSP_ERR_INVALID_HW_CONDITION     There is a pending reload request.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_ShiftWidthSet (timer_ctrl_t * const p_ctrl, uint32_t const shift_width, tsg3_pwm_phase_t const phase)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_IS_VALID_COMPARE_VALUE(shift_width)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((TSG3_PWM_PHASE_W >= phase), FSP_ERR_INVALID_ARGUMENT); /* Only U, V, W phases supported */
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Check if operation mode supports set timing setting */
    if (TSG3_OPERATION_MODE_SP_PWM == p_extend->operation_mode)
    {
        /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
        if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }

        /* Set the set timing based on phase selection */
        switch (phase)
        {
            case TSG3_PWM_PHASE_U:
            {
                /* U Phase - TSG3nCMP2 */
                p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E = shift_width;
                break;
            }

            case TSG3_PWM_PHASE_V:
            {
                /* V Phase - TSG3nCMP6 */
                p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E = shift_width;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            case TSG3_PWM_PHASE_W:
            {
                /* W Phase - TSG3nCMP10 */
                p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E = shift_width;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            default:
            {
                /* Invalid phase selection */
                err = FSP_ERR_INVALID_ARGUMENT;
                break;
            }
        }
    }
    else if (TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode)
    {
#if TSG3_CFG_PARAM_CHECKING_ENABLE
        FSP_ERROR_RETURN((TSG3_IS_VALID_HSP_PWM_SHIFT_WIDTH(shift_width, p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E)),
                         FSP_ERR_INVALID_ARGUMENT);
#endif

        /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
        if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }

        /* Set the set timing based on phase selection */
        switch (phase)
        {
            case TSG3_PWM_PHASE_U:
            {
                /* U Phase - TSG3nHSPSHUE */
                p_instance_ctrl->p_reg->TSG3HSPSHUE_b.HSPSHUE = shift_width;
                break;
            }

            case TSG3_PWM_PHASE_V:
            {
                /* V Phase - TSG3nHSPSHVE */
                p_instance_ctrl->p_reg->TSG3HSPSHVE_b.HSPSHVE = shift_width;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            case TSG3_PWM_PHASE_W:
            {
                /* W Phase - TSG3nHSPSHWE */
                p_instance_ctrl->p_reg->TSG3HSPSHWE_b.HSPSHWE = shift_width;

                /* Check if the operation is in reload mode and rewrite trigger is independence */
                if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
                    (TSG3_REWRITE_TRIGGER_INDEPENDENCE == p_extend->rewrite_trigger))
                {
                    /* Trigger reload and return any error from the reload process */
                    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);
                }

                break;
            }

            default:
            {
                /* Invalid phase selection */
                err = FSP_ERR_INVALID_ARGUMENT;
                break;
            }
        }
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set output pattern of output pins (TSG3nSPC[2:0]) when software output function is enabled and in 120-DC mode.
 *
 * @retval FSP_SUCCESS                      Output pattern is set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid output pattern.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_OutputPatternSet (timer_ctrl_t * const p_ctrl, tsg3_software_output_pattern_t const output_pattern)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_SOFTWARE_OUTPUT_PATTERN_111 >= output_pattern), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Operation is not available in HSP-PWM mode or anytime rewrite mode */
    if ((TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode) ||
        (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection))
    {
        return FSP_ERR_UNSUPPORTED;
    }

#if BSP_FEATURE_TSG3_EMU3S_IS_AVAILABLE

    /* Operation is not available in ESW function */
    if (1U == p_instance_ctrl->p_reg->TSG3OPT2_b.ESSC)
    {
        return FSP_ERR_UNSUPPORTED;
    }
#endif

    /* Configure output pattern */
    p_instance_ctrl->p_reg->TSG3OPT1_b.SPC = (uint8_t) output_pattern;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set electric current direction of output pins (TSG3nIDC) when software output function is enabled or in 120-DC mode.
 *
 * @retval FSP_SUCCESS                      Electric current direction is set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid electric current direction.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_ElectricCurrentDirectionSet (timer_ctrl_t * const p_ctrl,
                                              tsg3_output_electric_current_direction_t const
                                              output_electric_current_direction)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_OUTPUT_ELECTRIC_CURRENT_DIRECTION_REVERSE >= output_electric_current_direction),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Operation is not available in HSP-PWM mode or anytime rewrite mode */
    if ((TSG3_OPERATION_MODE_HSP_PWM == p_extend->operation_mode) ||
        (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection))
    {
        return FSP_ERR_UNSUPPORTED;
    }

#if BSP_FEATURE_TSG3_EMU3S_IS_AVAILABLE

    /* Operation is not available in ESW function */
    if (1U == p_instance_ctrl->p_reg->TSG3OPT2_b.ESSC)
    {
        return FSP_ERR_UNSUPPORTED;
    }
#endif

    /* Configure electric current direction */
    p_instance_ctrl->p_reg->TSG3OPT0_b.IDC = (uint8_t) output_electric_current_direction;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set control method (pattern output trigger - TSG3nPOT) in 120-DC mode.
 *
 * This function is only supported in 120-DC mode and when the timer is not counting.
 *
 * @retval FSP_SUCCESS                      Control method is set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid control method.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_ControlMethodSet (timer_ctrl_t * const p_ctrl, tsg3_control_method_t const control_method)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_TRIGGER_SWITCH_METHOD >= control_method), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* This function is only available in 120-DC mode and when the timer is not counting */
    if ((TIMER_STATE_COUNTING == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE)) ||
        (TSG3_OPERATION_MODE_120_DC != p_extend->operation_mode))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Selects the pattern output trigger */
    p_instance_ctrl->p_reg->TSG3OPT0_b.POT = (uint8_t) control_method;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set pattern output order of output pins (TSG3nPSC) in 120-DC mode.
 *
 * This function is only supported in 120-DC mode.
 *
 * @retval FSP_SUCCESS                      Pattern output order is set successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid pattern output order.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Changing the pattern output order is not supported when timer is counting
 *                                          in the trigger switch method.
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_PatternOutputOrderSet (timer_ctrl_t * const              p_ctrl,
                                        tsg3_pattern_output_order_t const pattern_output_order)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_PATTERN_OUTPUT_ORDER_REVERSE >= pattern_output_order), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* This function is only available in 120-DC mode */
    if (TSG3_OPERATION_MODE_120_DC != p_extend->operation_mode)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Changing the pattern output order is not recommended when timer is counting in the trigger switch method */
    if (TSG3_TRIGGER_SWITCH_METHOD == (tsg3_control_method_t) (p_instance_ctrl->p_reg->TSG3OPT0_b.POT))
    {
        if (TIMER_STATE_COUNTING == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    /* Configure pattern output order direction */
    p_instance_ctrl->p_reg->TSG3OPT0_b.PSC = (uint8_t) pattern_output_order;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Retrieves the status flags from the TSG3 timer module instance.
 *
 * This function reads three status registers (TSG3STR0, TSG3STR1, TSG3STR2) and combines them into a single 32-bit
 * value.
 *
 * The flag position is defined at @ref tsg3_flags_pos_t, the flag mask is defined at @ref tsg3_flags_msk_t
 *
 * @retval FSP_SUCCESS           Flags were successfully retrieved.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_StatusFlagsGet (timer_ctrl_t * const p_ctrl, uint32_t * const flags)
{
    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

#if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != flags));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    /* Read volatile registers separately to avoid undefined behavior from unsequenced volatile accesses */
    uint32_t str0 = p_instance_ctrl->p_reg->TSG3STR0;
    uint32_t str1 = p_instance_ctrl->p_reg->TSG3STR1;
    uint32_t str2 = p_instance_ctrl->p_reg->TSG3STR2;

    /* Combine status flags from three registers */
    uint32_t status_flags = (str0 << 0U) | (str1 << 8U) | (str2 << 16U);

    /* Update flags */
    *flags = status_flags;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enable ESW function.
 *
 * This function is only available in mode HT-PWM with simultaneous rewrite. TSG32 does not support the ESW function.
 *
 * Key Features:
 *
 * - ESW function outputs PWM which is not generated using the counter/compare value of TSG3 but
 *   adding the set dead time to the rectangular waveform from EMU3S to TSG3.
 *
 * @retval FSP_SUCCESS                  ESW function enabled successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_UNSUPPORTED          Function is not supported by this device, current operation mode
 *                                      or rewrite mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_ESWFunctionEnable (timer_ctrl_t * const p_ctrl)
{
#if BSP_FEATURE_TSG3_EMU3S_IS_AVAILABLE

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

 #ifdef R_TSG32

    /* TSG32 does not support the ESW function */
    if (R_TSG32 == p_instance_ctrl->p_reg) /* PRQA S 0306 # Advisory R-11.4 */
    {
        return FSP_ERR_UNSUPPORTED;
    }
 #endif

    /* Software output control function is only available in HT-PWM mode and simultaneous rewrite mode */
    if ((TSG3_OPERATION_MODE_HT_PWM != p_extend->operation_mode) ||
        (TSG3_REWRITE_MODE_SIMULTANEOUS != p_extend->rewrite_method_selection))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* ESW function is not available in software output control function */
    if (1U == p_instance_ctrl->p_reg->TSG3OPT0_b.SOC)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Reset software output control function configuration bits */
    p_instance_ctrl->p_reg->TSG3OPT0_b.IDC = 0U;
    p_instance_ctrl->p_reg->TSG3OPT1_b.SPC = 0U;

    /* Enable ESW function */
    p_instance_ctrl->p_reg->TSG3OPT2_b.ESSC = 1U;

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Disable ESW function.
 *
 * This function is only available in mode HT-PWM with simultaneous rewrite. TSG32 does not support the ESW function.
 *
 * Release Procedure:
 *
 * - Set TSG3nESSC = 0 to start release process.
 *
 * - Execute reload to complete the release.
 *
 * @retval FSP_SUCCESS                  ESW function released successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION Reload request is pending.
 * @retval FSP_ERR_UNSUPPORTED          Function is not supported by this device, current operation mode
 *                                      or rewrite mode.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_ESWFunctionDisable (timer_ctrl_t * const p_ctrl)
{
#if BSP_FEATURE_TSG3_EMU3S_IS_AVAILABLE
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

 #ifdef R_TSG32

    /* TSG32 does not support the ESW function */
    if (R_TSG32 == p_instance_ctrl->p_reg) /* PRQA S 0306 # Advisory R-11.4 */
    {
        return FSP_ERR_UNSUPPORTED;
    }
 #endif

    /* Software output control function is only available in HT-PWM mode and simultaneous rewrite mode */
    if ((TSG3_OPERATION_MODE_HT_PWM != p_extend->operation_mode) ||
        (TSG3_REWRITE_MODE_SIMULTANEOUS != p_extend->rewrite_method_selection))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* ESW function is not available in software output control function */
    if (1U == p_instance_ctrl->p_reg->TSG3OPT0_b.SOC)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
    if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Set TSG3nESSC = 0 to disable ESW function */
    p_instance_ctrl->p_reg->TSG3OPT2_b.ESSC = 0U;

    /* Execute reload to complete the release */
    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Enable Terminal Control function.
 *
 * This function must be called when the timer is stopped.
 *
 * @retval FSP_SUCCESS                  Terminal Control function enabled successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_IN_USE               Timer is currently running.
 * @retval FSP_ERR_INVALID_ARGUMENT     Invalid terminal control method.
 * @retval FSP_ERR_UNSUPPORTED          Function is not supported by this device.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_TerminalControlEnable (timer_ctrl_t * const                 p_ctrl,
                                        tsg3_terminal_control_method_t const terminal_control_method)
{
#if BSP_FEATURE_TSG3_OUTPUT_CONTROL_BY_INTPUT_TERMINAL_SUPPORT

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TSG3_TERMINAL_CONTROL_METHOD_PI >= terminal_control_method), FSP_ERR_INVALID_ARGUMENT);
 #endif

    /* Check if timer is stopped */
    if (TIMER_STATE_COUNTING == (timer_state_t) (p_instance_ctrl->p_reg->TSG3STR0_b.TE))
    {
        return FSP_ERR_IN_USE;
    }

    /* Set Terminal Control method */
    p_instance_ctrl->p_reg->TSG3IOC1_b.ESEL = (uint8_t) terminal_control_method;

    /* Enable Terminal Control function */
    p_instance_ctrl->p_reg->TSG3OPT0_b.ETOC = 1U;

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(terminal_control_method);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Disable Terminal Control function.
 *
 * @retval FSP_SUCCESS                  Terminal Control function disabled successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION There is a pending reload request.
 * @retval FSP_ERR_UNSUPPORTED          Function is not supported by this device.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_TerminalControlDisable (timer_ctrl_t * const p_ctrl)
{
#if BSP_FEATURE_TSG3_OUTPUT_CONTROL_BY_INTPUT_TERMINAL_SUPPORT
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Abort rewrite if the operation is in reload mode and RSF bit is not reset */
    if (tsg3_is_pending_reload_request(p_instance_ctrl, p_extend))
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Disable Terminal Control function */
    p_instance_ctrl->p_reg->TSG3OPT0_b.ETOC = 0U;

    /* Execute reload to complete the release */
    err = tsg3_trigger_reload_cmp_reg(p_instance_ctrl);

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
#endif
}

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE

/*******************************************************************************************************************//**
 * Reconfigure DMA settings.
 * Note: This function should be called periodly.
 *
 * @retval FSP_SUCCESS                  Trigger DMA successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TSG3_TriggerDmaReload (timer_ctrl_t * const p_ctrl, transfer_info_t * p_info)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to instance control structure */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

 #if TSG3_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_info));
    FSP_ASSERT((NULL != p_info->p_dest));
    FSP_ASSERT((NULL != p_info->p_src));
    FSP_ERROR_RETURN((TSG3_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
 #endif

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_extend->p_transfer)
    {
        err = p_extend->p_transfer->p_api->reconfigure(p_extend->p_transfer->p_ctrl, p_info);

        if (FSP_SUCCESS == err)
        {
            err = p_extend->p_transfer->p_api->enable(p_extend->p_transfer->p_ctrl);
            if ((FSP_SUCCESS == err) &&
                (TRANSFER_REQUEST_AUTO == p_info->transfer_mode_cfg.transfer_mode_b.transfer_request_type)) /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
            {
                err = p_extend->p_transfer->p_api->softwareStart(p_extend->p_transfer->p_ctrl,
                                                                 TRANSFER_START_MODE_SINGLE);
            }
        }
    }
    else
    {
        return FSP_ERR_ASSERTION;
    }

    return err;
}

#endif

/** @} (end addtogroup TSG3) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize the hardware setting for TSG3.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void tsg3_hw_init (tsg3_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_cfg->p_extend;

    /* Ensure timer is stopped before configuration */
    p_instance_ctrl->p_reg->TSG3TRG1_b.TT = 1U;

    /* Configure timer hardware registers */
    /* Set count clock */
    p_instance_ctrl->p_reg->TSG3CTL2_b.CKS = (uint16_t) p_extend->count_clock;

    /* Set timer operation mode */
    p_instance_ctrl->p_reg->TSG3CTL0_b.MD = (uint8_t) p_extend->operation_mode;

    /* Release software output control */
    p_instance_ctrl->p_reg->TSG3OPT0_b.SOC = (uint32_t) 0U;

    /* Configure compare match values for TSG3nCMP1E-12E registers */
    tsg3_compare_match_config(p_instance_ctrl);

    /* Configure carrier period */
    /* Set TSG3nCMP0E compare registers */
    p_instance_ctrl->p_reg->TSG3CMP0E_b.CMP0E = (uint32_t) p_extend->period_counts;

    /* Configure dead time settings */
    /* Dead time for forward switching (inactive to active transition) */
    p_instance_ctrl->p_reg->TSG3DTC0W_b.DTC0 = (uint32_t) p_extend->deadtime_forward;

    /* Dead time for reverse switching (active to inactive transition) */
    p_instance_ctrl->p_reg->TSG3DTC1W_b.DTC1 = (uint32_t) p_extend->deadtime_reverse;

#if TSG3_CFG_DEADTIME_REWRITE_PROTECTION_ENABLE

    /* Enable deadtime rewrite protection and set protection keycode */
    p_instance_ctrl->p_reg->TSG3DTPR_b.DTCM = (uint16_t) 0U;
    p_instance_ctrl->p_reg->TSG3DTPR_b.DTPR = (uint16_t) TSG3_DEADTIME_PROTECT_KEYCODE;
#else

    /* Disables deadtime rewriting of TSG3nDTC0 and TSG3nDTC1 */
    p_instance_ctrl->p_reg->TSG3DTPR_b.DTCM = (uint16_t) 1U;
#endif

    /* Configure mode-specific settings */
    switch (p_extend->operation_mode)
    {
        case TSG3_OPERATION_MODE_HT_PWM:
        {
#if BSP_FEATURE_TSG3_OUTPUT_INACTIVE_FUNCTION_SUPPORT

            /* Reset TSG3nO1-6 inactive function bit */
            p_instance_ctrl->p_reg->TSG3IOC4_b.IASC = 0U;
#endif

            /* Configure initial duty cycle values for PWM phases */
            /* Set TSG3nCMPUE, TSG3nCMPVE, TSG3nCMPWE compare registers */
            tsg3_duty_cycle_config(p_instance_ctrl);

            break;
        }

        case TSG3_OPERATION_MODE_SP_PWM:
        {
            /* Configure shift width */
            tsg3_shift_width_config(p_instance_ctrl);

            /* Configure initial duty cycle values for PWM phases */
            /* Set TSG3nUPWE, TSG3nVPWE, TSG3nWPWE compare registers */
            tsg3_duty_cycle_config(p_instance_ctrl);

            break;
        }

        case TSG3_OPERATION_MODE_120_DC:
        {
            /* Configure output switch timing */
            p_instance_ctrl->p_reg->TSG3CTL8_b.S120DCO = (uint8_t) p_extend->output_switch_timing;

            /* Configure output pattern */
            p_instance_ctrl->p_reg->TSG3PAT0W_b.PAT0T = (uint32_t) p_extend->odd_output_pattern.pat0;
            p_instance_ctrl->p_reg->TSG3PAT0W_b.PAT1T = (uint32_t) p_extend->odd_output_pattern.pat1;
            p_instance_ctrl->p_reg->TSG3PAT0W_b.PAT2T = (uint32_t) p_extend->odd_output_pattern.pat2;
            p_instance_ctrl->p_reg->TSG3PAT0W_b.PAT3T = (uint32_t) p_extend->odd_output_pattern.pat3;
            p_instance_ctrl->p_reg->TSG3PAT0W_b.PAT4T = (uint32_t) p_extend->odd_output_pattern.pat4;
            p_instance_ctrl->p_reg->TSG3PAT0W_b.PAT5T = (uint32_t) p_extend->odd_output_pattern.pat5;

            p_instance_ctrl->p_reg->TSG3PAT1W_b.PAT0B = (uint32_t) p_extend->even_output_pattern.pat0;
            p_instance_ctrl->p_reg->TSG3PAT1W_b.PAT1B = (uint32_t) p_extend->even_output_pattern.pat1;
            p_instance_ctrl->p_reg->TSG3PAT1W_b.PAT2B = (uint32_t) p_extend->even_output_pattern.pat2;
            p_instance_ctrl->p_reg->TSG3PAT1W_b.PAT3B = (uint32_t) p_extend->even_output_pattern.pat3;
            p_instance_ctrl->p_reg->TSG3PAT1W_b.PAT4B = (uint32_t) p_extend->even_output_pattern.pat4;
            p_instance_ctrl->p_reg->TSG3PAT1W_b.PAT5B = (uint32_t) p_extend->even_output_pattern.pat5;

            /* Enables or disables control by the pattern output trigger */
            p_instance_ctrl->p_reg->TSG3OPT0_b.STE = (uint8_t) p_extend->pattern_control_trigger_enable;

            /* Selects the pattern output trigger */
            p_instance_ctrl->p_reg->TSG3OPT0_b.POT = (uint8_t) p_extend->control_method;

            /* Configure electric current direction */
            p_instance_ctrl->p_reg->TSG3OPT0_b.IDC = (uint8_t) p_extend->output_electric_current_direction;

            /* Configure pattern output order direction */
            p_instance_ctrl->p_reg->TSG3OPT0_b.PSC = (uint8_t) p_extend->pattern_output_order;

            /* Selects the pattern output order switch factor (switched by TSG3nPSC) */
            p_instance_ctrl->p_reg->TSG3OPT0_b.PSS = (uint8_t) 1U;

            break;
        }

        case TSG3_OPERATION_MODE_HSP_PWM:
        {
            /* Configure shift width */
            /* Set TSG3nHSPSHUE,, TSG3nHSPSHVE,, TSG3nHSPSHWE compare registers */
            tsg3_shift_width_config(p_instance_ctrl);

            /* Configure initial duty cycle values for PWM phases */
            /* Set TSG3nHSPCMUE,, TSG3nHSPCMVE,, TSG3nHSPCMWE compare registers */
            tsg3_duty_cycle_config(p_instance_ctrl);

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Configure timer output pins */
    tsg3_output_pin_config(p_instance_ctrl);

    /* Configure rewrite mode settings */
    tsg3_rewrite_mode_config(p_instance_ctrl);

    /* Configure interrupts generation */
    tsg3_interrupt_config(p_instance_ctrl);

    /* Configure A/D conversion trigger */
    tsg3_adc_trigger_config(p_instance_ctrl);
}

/*******************************************************************************************************************//**
 * Configure Output Pins from TSG3nO7 to TSG3nO0 for TSG3 module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_output_pin_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Configure timer output pins */
    /* TSG3nO7 output pin configuration (A/D Conversion Trigger and Diagnostic Output) */
    p_instance_ctrl->p_reg->TSG3IOC1_b.TGS = (uint8_t) p_extend->output_pin_o7_adc_signal;

    if (TSG3_O7_SIGNAL_DIAGNOSTIC == p_extend->output_pin_o7_adc_signal)
    {
        /* Select diagnostic output pulse width */
        p_instance_ctrl->p_reg->TSG3CTL0_b.DWD = (uint8_t) p_extend->diagnostic_output_pulse_width;
    }

    /* TSG3nO6 output pin configuration */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE6 = (uint8_t) p_extend->output_pin_o6.output_control;
    p_instance_ctrl->p_reg->TSG3IOC3_b.TOL6 = (uint32_t) p_extend->output_pin_o6.output_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL6  = (uint16_t) p_extend->output_pin_o6.active_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO6  = (uint16_t) p_extend->output_pin_o6.latch_level;

    /* TSG3nO5 output pin configuration */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE5 = (uint8_t) p_extend->output_pin_o5.output_control;
    p_instance_ctrl->p_reg->TSG3IOC3_b.TOL5 = (uint32_t) p_extend->output_pin_o5.output_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL5  = (uint16_t) p_extend->output_pin_o5.active_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO5  = (uint16_t) p_extend->output_pin_o5.latch_level;

    /* TSG3nO4 output pin configuration */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE4 = (uint8_t) p_extend->output_pin_o4.output_control;
    p_instance_ctrl->p_reg->TSG3IOC3_b.TOL4 = (uint32_t) p_extend->output_pin_o4.output_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL4  = (uint16_t) p_extend->output_pin_o4.active_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO4  = (uint16_t) p_extend->output_pin_o4.latch_level;

    /* TSG3nO3 output pin configuration */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE3 = (uint8_t) p_extend->output_pin_o3.output_control;
    p_instance_ctrl->p_reg->TSG3IOC3_b.TOL3 = (uint32_t) p_extend->output_pin_o3.output_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL3  = (uint16_t) p_extend->output_pin_o3.active_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO3  = (uint16_t) p_extend->output_pin_o3.latch_level;

    /* TSG3nO2 output pin configuration */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE2 = (uint8_t) p_extend->output_pin_o2.output_control;
    p_instance_ctrl->p_reg->TSG3IOC3_b.TOL2 = (uint32_t) p_extend->output_pin_o2.output_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL2  = (uint16_t) p_extend->output_pin_o2.active_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO2  = (uint16_t) p_extend->output_pin_o2.latch_level;

    /* TSG3nO1 output pin configuration */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE1 = (uint8_t) p_extend->output_pin_o1.output_control;
    p_instance_ctrl->p_reg->TSG3IOC3_b.TOL1 = (uint32_t) p_extend->output_pin_o1.output_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL1  = (uint16_t) p_extend->output_pin_o1.active_level;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO1  = (uint16_t) p_extend->output_pin_o1.latch_level;

    /* For only HT-PWM mode, TSG3nO0 selects counter for up/down count status */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        /* TSG3nO0 output pin configuration */
        p_instance_ctrl->p_reg->TSG3IOC1_b.TOS = (uint8_t) p_extend->output_pin_o0_counter_signal;
    }
    else
    {
        /* Do nothing */
    }
}

/*******************************************************************************************************************//**
 * Configure TSG3 interrupt generation for TSG3 module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_interrupt_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* ----------------------------- */
    /* Error Interrupt (INTTSG3nIER) */
    /* ----------------------------- */

    /* Configure error interrupt generation */
    p_instance_ctrl->p_reg->TSG3IOC1_b.EOC = (uint8_t) p_extend->error_interrupt_enable;

    /* Reset value of register TSG3CTL1 before setting new value */
    p_instance_ctrl->p_reg->TSG3CTL1 = (uint16_t) 0x0000U;

    /* Configure TSG3nO5 and TSG3nO6 simultaneous active states detection */
    p_instance_ctrl->p_reg->TSG3CTL1_b.TBA2 = (uint16_t) p_extend->o5_o6_simultaneous_active_detection;

    /* Configure TSG3nO3 and TSG3nO4 simultaneous active states detection */
    p_instance_ctrl->p_reg->TSG3CTL1_b.TBA1 = (uint16_t) p_extend->o3_o4_simultaneous_active_detection;

    /* Configure TSG3nO1 and TSG3nO2 simultaneous active states detection */
    p_instance_ctrl->p_reg->TSG3CTL1_b.TBA0 = (uint16_t) p_extend->o1_o2_simultaneous_active_detection;

    /* ------------------------------- */
    /* Warning Interrupt (INTTSG3nIWN) */
    /* ------------------------------- */

    /* Configure warning interrupt detection events */
    p_instance_ctrl->p_reg->TSG3CTL1 |= (uint16_t) p_extend->warning_interrupt_detection;

    /* Configure warning interrupt generation */
    p_instance_ctrl->p_reg->TSG3IOC1_b.WOC = (uint8_t) p_extend->warning_interrupt_enable;

    /* ------------------------------------------------- */
    /* Peak/Valley Interrupt (INTTSG3nIPEK/INTTSG3nIVLY) */
    /* ------------------------------------------------- */

    /* Configure peak interrupt generation */
    p_instance_ctrl->p_reg->TSG3CTL4_b.PIE = (uint32_t) p_extend->peak_interrupt_enable;

    /* Configure valley interrupt generation - valid only in HT-PWM mode */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        p_instance_ctrl->p_reg->TSG3CTL4_b.VIE = (uint32_t) p_extend->valley_interrupt_enable;
    }
    else
    {
        /* Valley interrupt is not valid in other modes */
        p_instance_ctrl->p_reg->TSG3CTL4_b.VIE = (uint32_t) TSG3_INTERRUPT_CONTROL_DISABLE;
    }

    /* --------------------------------------------------------------- */
    /* Peak Valley Interrupt Skipping Function (INTTSG3nI3/INTTSG3nI4) */
    /* --------------------------------------------------------------- */

    /* Interrupt Skipping function is available when peak/valley interrupts and interrupt skipping are enabled  */
    if (((TSG3_INTERRUPT_CONTROL_ENABLE == p_extend->peak_interrupt_enable) ||
         ((TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode) &&
          (TSG3_INTERRUPT_CONTROL_ENABLE == p_extend->valley_interrupt_enable))) &&
        (TSG3_INT_SKIPPING_RATE_1_1 != p_extend->peak_valley_int_skipping_rate))
    {
        /* Configure skipping function for peak/valley interrupts */
        p_instance_ctrl->p_reg->TSG3CTL4_b.RCC = (uint32_t) p_extend->peak_valley_int_skipping_rate;
    }
    else
    {
        /* Disable interrupt skipping function */
        p_instance_ctrl->p_reg->TSG3CTL4_b.RCC = (uint32_t) TSG3_INT_SKIPPING_RATE_1_1;
    }

    /* ----------------------------------------------------------------- */
    /* Compare Match Interrupt Skipping Function (INTTSG3nI3/INTTSG3nI4) */
    /* ----------------------------------------------------------------- */
#if BSP_FEATURE_TSG3_COMPARE_MATCH_INTERRUPT_SKIPPING_FUNCTION_SUPPORT

    /* Compare Match Interrupt Skipping Function is available only in HT-PWM mode */
    if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
    {
        /* Configure compare match interrupt skipping for Rewrite mode */
        if (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection)
        {
            /* INTTSG3nI3-4 skipping number is updated immediately on the timing written I3CC/I4CC */
            p_instance_ctrl->p_reg->TSG3IOC4_b.ICMC = 1U;
        }
        else
        {
            /* INTTSG3nI3-4 skipping number is updated on the next INTTSG3nI3-4 output timing */
            p_instance_ctrl->p_reg->TSG3IOC4_b.ICMC = 0U;
        }

        /* Configure compare match interrupt 3 skipping function */
        if (TSG3_INT_SKIPPING_RATE_1_1 != p_extend->compare_match_i3_skipping_rate)
        {
            p_instance_ctrl->p_reg->TSG3CTL9_b.I3CC = (uint8_t) p_extend->compare_match_i3_skipping_rate;
        }
        else
        {
            /* Disable Compare Match Interrupt 3 skipping */
            p_instance_ctrl->p_reg->TSG3CTL9_b.I3CC = (uint8_t) TSG3_INT_SKIPPING_RATE_1_1;
        }

        /* Configure Compare Match Interrupt 4 Skipping */
        if (TSG3_INT_SKIPPING_RATE_1_1 != p_extend->compare_match_i4_skipping_rate)
        {
            p_instance_ctrl->p_reg->TSG3CTL10_b.I4CC = (uint8_t) p_extend->compare_match_i4_skipping_rate;
        }
        else
        {
            /* Disable Compare Match Interrupt 4 skipping */
            p_instance_ctrl->p_reg->TSG3CTL10_b.I4CC = (uint8_t) TSG3_INT_SKIPPING_RATE_1_1;
        }
    }
    else
    {
        /* Compare Match Interrupt Skipping is not valid in other modes */
        p_instance_ctrl->p_reg->TSG3IOC4_b.ICMC  = 0U;
        p_instance_ctrl->p_reg->TSG3CTL9_b.I3CC  = (uint8_t) TSG3_INT_SKIPPING_RATE_1_1;
        p_instance_ctrl->p_reg->TSG3CTL10_b.I4CC = (uint8_t) TSG3_INT_SKIPPING_RATE_1_1;
    }
#endif
}

/*******************************************************************************************************************//**
 * Configure TSG3 rewrite mode settings for TSG3 module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_rewrite_mode_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Select rewrite mode */
    p_instance_ctrl->p_reg->TSG3CTL3_b.RMC = (uint8_t) p_extend->rewrite_method_selection;

    /* Select reload timing method - valid only in Reload mode */
    if (TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection)
    {
        /* Selects the reload timing of the compare register values */
        p_instance_ctrl->p_reg->TSG3CTL3_b.RIA = (uint8_t) p_extend->reload_timing_selection;

        /* Configure peak reload timing */
        p_instance_ctrl->p_reg->TSG3CTL4_b.PRE = (uint32_t) p_extend->peak_reload_enable;

        if (TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode)
        {
            /* Configure valley reload timing - only valid in HT-PWM mode */
            p_instance_ctrl->p_reg->TSG3CTL4_b.VRE = (uint32_t) p_extend->valley_reload_enable;
        }
        else
        {
            /* Valley reload timing is not valid in other modes */
            p_instance_ctrl->p_reg->TSG3CTL4_b.VRE = (uint32_t) TSG3_RELOAD_CONTROL_DISABLE;
        }
    }
    else
    {
        /* Do nothing */
    }
}

/*******************************************************************************************************************//**
 * Configure TSG3 A/D conversion trigger settings for TSG3 module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_adc_trigger_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* ---------------------------------------- */
    /* A/D Conversion Trigger Events Validation */
    /* ---------------------------------------- */

    uint16_t validated_adc_trigger_0_events = (uint16_t) p_extend->adc_trigger_0_events;
    uint16_t validated_adc_trigger_1_events = (uint16_t) p_extend->adc_trigger_1_events;

    /* Validate HT-PWM mode specific constraints */
    if (TSG3_OPERATION_MODE_HT_PWM != p_extend->operation_mode)
    {
        /* Clear HT-PWM mode only bits for Trigger 0 */
        validated_adc_trigger_0_events &= (~((uint16_t) TSG3_ADC_TRIGGER_PEAK_SUB_DOWN | /* AT09 */
                                             (uint16_t) TSG3_ADC_TRIGGER_VALLEY_SUB_UP | /* AT08 */
                                             (uint16_t) TSG3_ADC_TRIGGER_DCMP2E_DOWN |   /* AT07 */
                                             (uint16_t) TSG3_ADC_TRIGGER_DCMP1E_DOWN |   /* AT05 */
                                             (uint16_t) TSG3_ADC_TRIGGER_DCMP0E_DOWN |   /* AT03 */
                                             (uint16_t) TSG3_ADC_TRIGGER_VALLEY_INT));   /* AT00 */

        /* Clear HT-PWM mode only bits for Trigger 1 */
        validated_adc_trigger_1_events &= (~((uint16_t) TSG3_ADC_TRIGGER_PEAK_SUB_DOWN | /* AT19 */
                                             (uint16_t) TSG3_ADC_TRIGGER_VALLEY_SUB_UP | /* AT18 */
                                             (uint16_t) TSG3_ADC_TRIGGER_DCMP2E_DOWN |   /* AT17 */
                                             (uint16_t) TSG3_ADC_TRIGGER_DCMP1E_DOWN |   /* AT15 */
                                             (uint16_t) TSG3_ADC_TRIGGER_DCMP0E_DOWN |   /* AT13 */
                                             (uint16_t) TSG3_ADC_TRIGGER_VALLEY_INT));   /* AT10 */
    }
    else
    {
        /* Validate dead time constraints for sub-counter triggers in HT-PWM mode */
        /* AT09/AT19: Peak sub-counter - Do not set when DTC0W != 0 and DTC1W == 0 */
        if ((0U != p_extend->deadtime_forward) && (0U == p_extend->deadtime_reverse))
        {
            validated_adc_trigger_0_events &= (~((uint16_t) TSG3_ADC_TRIGGER_PEAK_SUB_DOWN));
            validated_adc_trigger_1_events &= (~((uint16_t) TSG3_ADC_TRIGGER_PEAK_SUB_DOWN));
        }

        /* AT08/AT18: Valley sub-counter - Do not set when DTC0W == 0 and DTC1W != 0 */
        if ((0U == p_extend->deadtime_forward) && (0U != p_extend->deadtime_reverse))
        {
            validated_adc_trigger_0_events &= (~((uint16_t) TSG3_ADC_TRIGGER_VALLEY_SUB_UP));
            validated_adc_trigger_1_events &= (~((uint16_t) TSG3_ADC_TRIGGER_VALLEY_SUB_UP));
        }
    }

    /* -------------------------------------- */
    /* A/D Conversion Trigger 0 (TSG3nADTRG0) */
    /* -------------------------------------- */

    /* Configure A/D Conversion Trigger 0 events */
    /* Clear all A/D trigger 0 events */
    p_instance_ctrl->p_reg->TSG3CTL5 &= (uint16_t) (~0x3FFU);

    /* Set A/D trigger 0 events based on validated configuration */
    p_instance_ctrl->p_reg->TSG3CTL5 |= (validated_adc_trigger_0_events & 0x3FFU);

    /* Configure A/D Conversion Trigger 0 skipping rate */
    p_instance_ctrl->p_reg->TSG3CTL5_b.ACC = (uint16_t) p_extend->adc_trigger_0_skipping_rate;

    /* -------------------------------------- */
    /* A/D Conversion Trigger 1 (TSG3nADTRG1) */
    /* -------------------------------------- */

    /* Configure A/D Conversion Trigger 1 events */
    /* Clear all A/D trigger 1 events */
    p_instance_ctrl->p_reg->TSG3CTL6 &= (uint16_t) (~0x3FFU);

    /* Set A/D trigger 1 events based on validated configuration */
    p_instance_ctrl->p_reg->TSG3CTL6 |= (validated_adc_trigger_1_events & 0x3FFU);

    /* Configure A/D Conversion Trigger 1 skipping rate */
    p_instance_ctrl->p_reg->TSG3CTL6_b.ACC = (uint16_t) p_extend->adc_trigger_1_skipping_rate;

    /* ----------------------------- */
    /* A/D Conversion Compare Values */
    /* ----------------------------- */

    /* Configure compare values for A/D conversion trigger timing */
    /* These values are used for match timing triggers */
    if (0U != p_extend->dcmp0e_value)
    {
        p_instance_ctrl->p_reg->TSG3DCMP0E_b.DCMP0E = p_extend->dcmp0e_value;
    }

    if (0U != p_extend->dcmp1e_value)
    {
        p_instance_ctrl->p_reg->TSG3DCMP1E_b.DCMP1E = p_extend->dcmp1e_value;
    }

    if (0U != p_extend->dcmp2e_value)
    {
        p_instance_ctrl->p_reg->TSG3DCMP2E_b.DCMP2E = p_extend->dcmp2e_value;
    }
}

/*******************************************************************************************************************//**
 * Configure TSG3 duty cycle settings for HT-PWM, SP-PWM mode, and HSP-PWM mode.
 *
 * For HT-PWM mode, this function sets the duty cycle values for U, V, and W phases using the TSG3nCMPUE,
 * TSG3nCMPVE, and TSG3nCMPWE extended registers. When writing to these extended registers, the hardware
 * automatically copies the values to the corresponding compare registers:
 * - TSG3nCMPUE -> TSG3nCMP1E and TSG3nCMP2E (for symmetric triangular waveform)
 * - TSG3nCMPVE -> TSG3nCMP5E and TSG3nCMP6E (for symmetric triangular waveform)
 * - TSG3nCMPWE -> TSG3nCMP9E and TSG3nCMP10E (for symmetric triangular waveform)
 *
 * For asymmetric triangular waveform, individual compare registers are set directly.
 *
 * For SP-PWM mode, this function sets the duty cycle values for U, V, and W phases using the TSG3nUPWE,
 * TSG3nVPWE, and TSG3nWPWE extended registers. When values are written to these extended registers, the
 * hardware automatically adds them to their corresponding compare registers and stores the result in the
 * target compare registers as follows:
 * - U Phase: TSG3nCMP1E = TSG3nUPWE + TSG3nCMP2E
 * - V Phase: TSG3nCMP5E = TSG3nVPWE + TSG3nCMP6E
 * - W Phase: TSG3nCMP9E = TSG3nWPWE + TSG3nCMP10E
 *
 * For HSP-PWM mode, this function sets the duty cycle values for U, V, and W phases using the
 * TSG3nHSPCMUE, VE and WE. With a write access to TSG3nHSPCMUE, VE, and WE, TSG3 calculates and sets the
 * values to TSG3nCMP1E-12E based on the values written to the followings:
 * - TSG3nCMP0E (PWM period setting)
 * - TSG3nDTC0 (dead time control 0)
 * - TSG3nDTC1 (dead time control 1)
 * - TSG3nHSPSHUE/VE/WE (PWM shift width setting)
 * - TSG3nHSPCMUE/VE/WE (PWM output width setting)
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_duty_cycle_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    switch (p_extend->operation_mode)
    {
        /* Configure duty cycle in HT-PWM mode */
        case TSG3_OPERATION_MODE_HT_PWM:
        {
            /* Check triangular wave control mode */
            if (TSG3_TRIANGULAR_WAVE_SYMMETRIC == p_extend->triangular_wave_mode)
            {
                /* Symmetric triangular wave control */
                /* Configure U Phase duty cycle (TSG3nCMPUE) */
                /* This writes to both TSG3nCMP1E and TSG3nCMP2E for symmetric triangular PWM */
                if (0U != p_extend->u_phase_duty_cycle)
                {
                    p_instance_ctrl->p_reg->TSG3CMPUE_b.CMPUE = p_extend->u_phase_duty_cycle;
                }

                /* Configure V Phase duty cycle (TSG3nCMPVE) */
                /* This writes to both TSG3nCMP5E and TSG3nCMP6E for symmetric triangular PWM */
                if (0U != p_extend->v_phase_duty_cycle)
                {
                    p_instance_ctrl->p_reg->TSG3CMPVE_b.CMPVE = p_extend->v_phase_duty_cycle;
                }

                /* Configure W Phase duty cycle (TSG3nCMPWE) */
                /* This writes to both TSG3nCMP9E and TSG3nCMP10E for symmetric triangular PWM */
                if (0U != p_extend->w_phase_duty_cycle)
                {
                    p_instance_ctrl->p_reg->TSG3CMPWE_b.CMPWE = p_extend->w_phase_duty_cycle;
                }
            }
            else
            {
                /* Asymmetric triangular wave control */
                /* Configure U Phase asymmetric duty cycle */
                if ((0U != p_extend->u_phase_asymmetric_duty.cmp_odd_timing) ||
                    (0U != p_extend->u_phase_asymmetric_duty.cmp_even_timing))
                {
                    /* TSG3nCMP1E: TSG3nO1 clear timing + TSG3nO2 set timing */
                    p_instance_ctrl->p_reg->TSG3CMP1E_b.CMP1E = p_extend->u_phase_asymmetric_duty.cmp_odd_timing;

                    /* TSG3nCMP2E: TSG3nO1 set timing + TSG3nO2 clear timing */
                    p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E = p_extend->u_phase_asymmetric_duty.cmp_even_timing;
                }

                /* Configure V Phase asymmetric duty cycle */
                if ((0U != p_extend->v_phase_asymmetric_duty.cmp_odd_timing) ||
                    (0U != p_extend->v_phase_asymmetric_duty.cmp_even_timing))
                {
                    /* TSG3nCMP5E: TSG3nO3 clear timing + TSG3nO4 set timing */
                    p_instance_ctrl->p_reg->TSG3CMP5E_b.CMP5E = p_extend->v_phase_asymmetric_duty.cmp_odd_timing;

                    /* TSG3nCMP6E: TSG3nO3 set timing + TSG3nO4 clear timing */
                    p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E = p_extend->v_phase_asymmetric_duty.cmp_even_timing;
                }

                /* Configure W Phase asymmetric duty cycle */
                if ((0U != p_extend->w_phase_asymmetric_duty.cmp_odd_timing) ||
                    (0U != p_extend->w_phase_asymmetric_duty.cmp_even_timing))
                {
                    /* TSG3nCMP9E: TSG3nO5 clear timing + TSG3nO6 set timing */
                    p_instance_ctrl->p_reg->TSG3CMP9E_b.CMP9E = p_extend->w_phase_asymmetric_duty.cmp_odd_timing;

                    /* TSG3nCMP10E: TSG3nO5 set timing + TSG3nO6 clear timing */
                    p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E = p_extend->w_phase_asymmetric_duty.cmp_even_timing;
                }
            }

            break;
        }

        /* Configure duty cycle in SP-PWM mode */
        case TSG3_OPERATION_MODE_SP_PWM:
        {
            /* Configure U Phase duty cycle (TSG3nUPWE) */
            /* The sum of TSG3nCMP2E and TSG3nUPWE are set to TSG3nCMP1E */
            if (0U != p_extend->u_phase_duty_cycle)
            {
                p_instance_ctrl->p_reg->TSG3UPWE_b.UPWE = p_extend->u_phase_duty_cycle;
            }

            /* Configure V Phase duty cycle (TSG3nVPWE) */
            /* The sum of TSG3nCMP6E and TSG3nVPWE are set to TSG3nCMP5E */
            if (0U != p_extend->v_phase_duty_cycle)
            {
                p_instance_ctrl->p_reg->TSG3VPWE_b.VPWE = p_extend->v_phase_duty_cycle;
            }

            /* Configure W Phase duty cycle (TSG3nWPWE) */
            /* The sum of TSG3nCMP10E and TSG3nWPWE are set to TSG3nCMP9E */
            if (0U != p_extend->w_phase_duty_cycle)
            {
                p_instance_ctrl->p_reg->TSG3WPWE_b.WPWE = p_extend->w_phase_duty_cycle;
            }

            break;
        }

        /* Configure duty cycle in HSP-PWM mode */
        case TSG3_OPERATION_MODE_HSP_PWM:
        {
            /* Configure U Phase duty cycle (TSG3nHSPCMUE) */
            if (0U != p_extend->u_phase_duty_cycle)
            {
                p_instance_ctrl->p_reg->TSG3HSPCMUE_b.HSPCMUE = p_extend->u_phase_duty_cycle;
            }

            /* Configure V Phase duty cycle (TSG3nHSPCMVE) */
            if (0U != p_extend->v_phase_duty_cycle)
            {
                p_instance_ctrl->p_reg->TSG3HSPCMVE_b.HSPCMVE = p_extend->v_phase_duty_cycle;
            }

            /* Configure W Phase duty cycle (TSG3nHSPCMWE) */
            if (0U != p_extend->w_phase_duty_cycle)
            {
                p_instance_ctrl->p_reg->TSG3HSPCMWE_b.HSPCMWE = p_extend->w_phase_duty_cycle;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Configure TSG3 shift width for SP-PWM and HSP-PWM mode.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_shift_width_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    switch (p_extend->operation_mode)
    {
        /* Configure shift width in SP-PWM mode */
        case TSG3_OPERATION_MODE_SP_PWM:
        {
            /* Configure U Phase shift width (TSG3nCMP2E) */
            if (0U != p_extend->u_phase_shift_width)
            {
                p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E = p_extend->u_phase_shift_width;
            }

            /* Configure V Phase shift width (TSG3nCMP6E) */
            if (0U != p_extend->v_phase_shift_width)
            {
                p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E = p_extend->v_phase_shift_width;
            }

            /* Configure V Phase shift width (TSG3nCMP10E) */
            if (0U != p_extend->w_phase_shift_width)
            {
                p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E = p_extend->w_phase_shift_width;
            }

            break;
        }

        /* Configure shift width in HSP-PWM mode */
        case TSG3_OPERATION_MODE_HSP_PWM:
        {
            /* Configure U Phase shift width (TSG3HSPSHUE) */
            if (0U != p_extend->u_phase_shift_width)
            {
                p_instance_ctrl->p_reg->TSG3HSPSHUE_b.HSPSHUE = p_extend->u_phase_shift_width;
            }

            /* Configure V Phase shift width (TSG3HSPSHVE) */
            if (0U != p_extend->v_phase_shift_width)
            {
                p_instance_ctrl->p_reg->TSG3HSPSHVE_b.HSPSHVE = p_extend->v_phase_shift_width;
            }

            /* Configure V Phase shift width (TSG3HSPSHWE) */
            if (0U != p_extend->w_phase_shift_width)
            {
                p_instance_ctrl->p_reg->TSG3HSPSHWE_b.HSPSHWE = p_extend->w_phase_shift_width;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Configure TSG3 compare match values for TSG3nCMP1E-12E registers.
 *
 * This function configures the compare match values for TSG3nCMP1E through TSG3nCMP12E registers.
 * Each register generates a corresponding interrupt (INTTSG3nI1 through INTTSG3nI12) when the
 * 18-bit counter matches the compare value.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_compare_match_config (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Configure TSG3nCMP1E-12E compare match values */

    p_instance_ctrl->p_reg->TSG3CMP1E_b.CMP1E   = p_extend->compare_match_values.cmp1e_value;
    p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E   = p_extend->compare_match_values.cmp2e_value;
    p_instance_ctrl->p_reg->TSG3CMP3E_b.CMP3E   = p_extend->compare_match_values.cmp3e_value;
    p_instance_ctrl->p_reg->TSG3CMP4E_b.CMP4E   = p_extend->compare_match_values.cmp4e_value;
    p_instance_ctrl->p_reg->TSG3CMP5E_b.CMP5E   = p_extend->compare_match_values.cmp5e_value;
    p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E   = p_extend->compare_match_values.cmp6e_value;
    p_instance_ctrl->p_reg->TSG3CMP7E_b.CMP7E   = p_extend->compare_match_values.cmp7e_value;
    p_instance_ctrl->p_reg->TSG3CMP8E_b.CMP8E   = p_extend->compare_match_values.cmp8e_value;
    p_instance_ctrl->p_reg->TSG3CMP9E_b.CMP9E   = p_extend->compare_match_values.cmp9e_value;
    p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E = p_extend->compare_match_values.cmp10e_value;
    p_instance_ctrl->p_reg->TSG3CMP11E_b.CMP11E = p_extend->compare_match_values.cmp11e_value;
    p_instance_ctrl->p_reg->TSG3CMP12E_b.CMP12E = p_extend->compare_match_values.cmp12e_value;
}

/*******************************************************************************************************************//**
 * Get TSG3 Pinout control information.
 *
 * @param[in]     p_instance_ctrl   Instance control block.
 * @param[out]    p_pin_ctrl_info   Pointer to get pinout control information.
 **********************************************************************************************************************/
static void tsg3_output_pin_ctrl_get (tsg3_instance_ctrl_t * const p_instance_ctrl,
                                      tsg3_output_control_t      * p_pin_ctrl_info)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Get TSG3 Pinout control information. */
    p_pin_ctrl_info[0] = p_extend->output_pin_o1.output_control;
    p_pin_ctrl_info[1] = p_extend->output_pin_o2.output_control;
    p_pin_ctrl_info[2] = p_extend->output_pin_o3.output_control;
    p_pin_ctrl_info[3] = p_extend->output_pin_o4.output_control;
    p_pin_ctrl_info[4] = p_extend->output_pin_o5.output_control;
    p_pin_ctrl_info[5] = p_extend->output_pin_o6.output_control;
}

/*******************************************************************************************************************//**
 * Trigger rewrite value to compare registers in reload mode.
 *
 * @param[in]     p_instance_ctrl   Instance control block.
 **********************************************************************************************************************/
static fsp_err_t tsg3_trigger_reload_cmp_reg (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Check if the operation is in reload mode */
    if (TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection)
    {
        /* Check RSF bit is only valid in reload mode */
        if (TSG3_RELOAD_REQUEST_COMPLETED == (tsg3_reload_request_t) (p_instance_ctrl->p_reg->TSG3STR0_b.RSF))
        {
            /* Writing to TSG3nCMP1E to enable reloading in reload mode */
            volatile uint32_t temp_cmp1e = p_instance_ctrl->p_reg->TSG3CMP1E_b.CMP1E;
            p_instance_ctrl->p_reg->TSG3CMP1E_b.CMP1E = temp_cmp1e;
        }
        else
        {

            /* return an error if there is a pending reload request */
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Write compare value to the specified compare register.
 *
 * @param[in]     p_instance_ctrl   Instance control block.
 * @param[in]     cmp_reg_index     Compare register index.
 * @param[in]     compare_value     Compare value to write.
 **********************************************************************************************************************/
static fsp_err_t tsg3_compare_register_write (tsg3_instance_ctrl_t * const p_instance_ctrl,
                                              timer_compare_match_t        cmp_reg_index,
                                              uint32_t                     compare_value)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Flag to track if this register needs IMT trigger for anytime rewrite mode */
    bool needs_imt_trigger = false;

    /* Write to the specified compare register */
    switch (cmp_reg_index)
    {
        case TIMER_COMPARE_MATCH_1:
        {
            p_instance_ctrl->p_reg->TSG3CMP1E_b.CMP1E = compare_value;
            needs_imt_trigger = true;
            break;
        }

        case TIMER_COMPARE_MATCH_2:
        {
            p_instance_ctrl->p_reg->TSG3CMP2E_b.CMP2E = compare_value;
            needs_imt_trigger = true;
            break;
        }

        case TIMER_COMPARE_MATCH_3:
        {
            p_instance_ctrl->p_reg->TSG3CMP3E_b.CMP3E = compare_value;
            break;
        }

        case TIMER_COMPARE_MATCH_4:
        {
            p_instance_ctrl->p_reg->TSG3CMP4E_b.CMP4E = compare_value;
            break;
        }

        case TIMER_COMPARE_MATCH_5:
        {
            p_instance_ctrl->p_reg->TSG3CMP5E_b.CMP5E = compare_value;
            needs_imt_trigger = true;
            break;
        }

        case TIMER_COMPARE_MATCH_6:
        {
            p_instance_ctrl->p_reg->TSG3CMP6E_b.CMP6E = compare_value;
            needs_imt_trigger = true;
            break;
        }

        case TIMER_COMPARE_MATCH_7:
        {
            p_instance_ctrl->p_reg->TSG3CMP7E_b.CMP7E = compare_value;
            break;
        }

        case TIMER_COMPARE_MATCH_8:
        {
            p_instance_ctrl->p_reg->TSG3CMP8E_b.CMP8E = compare_value;
            break;
        }

        case TIMER_COMPARE_MATCH_9:
        {
            p_instance_ctrl->p_reg->TSG3CMP9E_b.CMP9E = compare_value;
            needs_imt_trigger = true;
            break;
        }

        case TIMER_COMPARE_MATCH_10:
        {
            p_instance_ctrl->p_reg->TSG3CMP10E_b.CMP10E = compare_value;
            needs_imt_trigger = true;
            break;
        }

        case TIMER_COMPARE_MATCH_11:
        {
            p_instance_ctrl->p_reg->TSG3CMP11E_b.CMP11E = compare_value;
            break;
        }

        case TIMER_COMPARE_MATCH_12:
        {
            p_instance_ctrl->p_reg->TSG3CMP12E_b.CMP12E = compare_value;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* TSG3nCMP1E, 2E, 5E, 6E, 9E, 10E in HT-PWM mode using anytime rewrite method
     * need to trigger by setting IMT bit to 1 */
    if ((TSG3_OPERATION_MODE_HT_PWM == p_extend->operation_mode) &&
        (TSG3_REWRITE_MODE_ANYTIME == p_extend->rewrite_method_selection) &&
        (true == needs_imt_trigger))
    {
        /* Write 1 to TSG3nIMT to trigger immediate reflection of compare register changes */
        p_instance_ctrl->p_reg->TSG3TRG2_b.IMT = 1U;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get interrupt configuration table from extended configuration.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[out] p_interrupt_table      Interrupt configuration table to fill.
 **********************************************************************************************************************/
static void tsg3_get_interrupt_table (tsg3_instance_ctrl_t * const p_instance_ctrl,
                                      tsg3_interrupt_cfg_t       * p_interrupt_table)
{
    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Fill interrupt configuration table */
    p_interrupt_table[0] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_0_irq, p_extend->cmp_match_0_ipl
    };
    p_interrupt_table[1] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_1_irq, p_extend->cmp_match_1_ipl
    };
    p_interrupt_table[2] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_2_irq, p_extend->cmp_match_2_ipl
    };
    p_interrupt_table[3] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_3_irq, p_extend->cmp_match_3_ipl
    };
    p_interrupt_table[4] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_4_irq, p_extend->cmp_match_4_ipl
    };
    p_interrupt_table[5] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_5_irq, p_extend->cmp_match_5_ipl
    };
    p_interrupt_table[6] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_6_irq, p_extend->cmp_match_6_ipl
    };
    p_interrupt_table[7] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_7_irq, p_extend->cmp_match_7_ipl
    };
    p_interrupt_table[8] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_8_irq, p_extend->cmp_match_8_ipl
    };
    p_interrupt_table[9] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_9_irq, p_extend->cmp_match_9_ipl
    };
    p_interrupt_table[10] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_10_irq, p_extend->cmp_match_10_ipl
    };
    p_interrupt_table[11] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_11_irq, p_extend->cmp_match_11_ipl
    };
    p_interrupt_table[12] = (tsg3_interrupt_cfg_t) {
        p_extend->cmp_match_12_irq, p_extend->cmp_match_12_ipl
    };
    p_interrupt_table[13] = (tsg3_interrupt_cfg_t) {
        p_extend->peak_irq, p_extend->peak_ipl
    };
    p_interrupt_table[14] = (tsg3_interrupt_cfg_t) {
        p_extend->valley_irq, p_extend->valley_ipl
    };
    p_interrupt_table[15] = (tsg3_interrupt_cfg_t) {
        p_extend->error_irq, p_extend->error_ipl
    };
    p_interrupt_table[16] = (tsg3_interrupt_cfg_t) {
        p_extend->warning_irq, p_extend->warning_ipl
    };
}

/*******************************************************************************************************************//**
 * Set TSG3nO1-6 output pins to Low level in reset state.
 *
 * Register Details:
 * - TSG3IOC0: TSG3nTOE6-TSG3nTOE1 (bits 6-1) - Timer Output Enable
 * - TSG3IOC2: TSG3nOL6-TSG3nOL1 (bits 14-9)  - Active Level Setting
 * - TSG3IOC2: TSG3nTO6-TSG3nTO1 (bits 6-1)   - Latch Level Setting
 *
 * Output Low Level:
 * | TSG3nOLm | TSG3nTOm | Output Level |
 * |----------|----------|--------------|
 * |    0     |    0     |  Low level   |
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void tsg3_output_low_level_set (tsg3_instance_ctrl_t * const p_instance_ctrl)
{
    /* Set all TSG3nO1-6 output pins to Low level */
    /* Enable output control */
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE1 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE2 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE3 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE4 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE5 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC0_b.TOE6 = 0U;

    /* Set the latch level of the corresponding output pins */
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO1 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO2 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO3 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO4 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO5 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.TO6 = 0U;

    /* Set the active level of the corresponding output pins */
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL1 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL2 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL3 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL4 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL5 = 0U;
    p_instance_ctrl->p_reg->TSG3IOC2_b.OL6 = 0U;
}

/*******************************************************************************************************************//**
 * Check if there is a pending reload request (TSG3nRSF = 1) in reload mode.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Extended configuration structure.
 **********************************************************************************************************************/
static inline bool tsg3_is_pending_reload_request (tsg3_instance_ctrl_t * const      p_instance_ctrl,
                                                   tsg3_extended_cfg_t const * const p_extend)
{
    if ((TSG3_REWRITE_MODE_SIMULTANEOUS == p_extend->rewrite_method_selection) &&
        (TSG3_RELOAD_REQUEST_PENDING == (tsg3_reload_request_t) (p_instance_ctrl->p_reg->TSG3STR0_b.RSF)))
    {
        return true;
    }

    return false;
}

#if TSG3_CFG_RELOAD_BY_DMA_ENABLE

/*******************************************************************************************************************//**
 * Configure TSG3 interrupt generation for TSG3 module.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static fsp_err_t tsg3_dma_initialize (tsg3_instance_ctrl_t * p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Get pointer to extended configuration structure */
    tsg3_extended_cfg_t const * p_extend = (tsg3_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    err = p_extend->p_transfer->p_api->open(p_extend->p_transfer->p_ctrl, p_extend->p_transfer->p_cfg);

    return err;
}

#endif

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Instance control block.
 * @param[in]     event      Event code.
 * @param[in]     capture    Event capture counts (if applicable).
 **********************************************************************************************************************/
static void tsg3_call_callback (tsg3_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture)
{
    /* Get pointer to instance control block */
    tsg3_instance_ctrl_t * const p_instance_ctrl = p_ctrl;

    /* Setup parameters for the user-supplied callback function */
    timer_callback_args_t callback_args = {0};

    /* Store callback arguments in non-secure memory and can be accessed by a non-secure callback function */
    timer_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &callback_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt */
        callback_args = *p_args;
    }

    p_args->event     = event;
    p_args->capture   = capture;
    p_args->p_context = p_instance_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security state in order to call the callback */
    p_instance_ctrl->p_callback(p_args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt */
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/*******************************************************************************************************************//**
 * Common ISR handler for all TSG3 interrupts.
 *
 * @param[in] event                Timer event to notify user callback
 **********************************************************************************************************************/
static void tsg3_common_isr (timer_event_t event)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    /* Return active interrupt vector number value */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open */
    tsg3_instance_ctrl_t * p_instance_ctrl = (tsg3_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_callback)
    {
        tsg3_call_callback(p_instance_ctrl, event, 0);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 0 Handler (INTTSG3nI0).
 * This interrupt handles TSG3 Period Interrupt (in HT-PWM mode only).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_0_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_0);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 1 Handler (INTTSG3nI1).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_1_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_1);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 2 Handler (INTTSG3nI2).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_2_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_2);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 3 Handler (INTTSG3nI3).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_3_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_3);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 4 Handler (INTTSG3nI4).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_4_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_4);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 5 Handler (INTTSG3nI5).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_5_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_5);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 6 Handler (INTTSG3nI6).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_6_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_6);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 7 Handler (INTTSG3nI7).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_7_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_7);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 8 Handler (INTTSG3nI8).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_8_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_8);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 9 Handler (INTTSG3nI9).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_9_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_9);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 10 Handler (INTTSG3nI10).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_10_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_10);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 11 Handler (INTTSG3nI11).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_11_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_11);
}

/*******************************************************************************************************************//**
 * TSG3 Compare Match Interrupt 12 Handler (INTTSG3nI12).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_compare_match_12_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_COMPARE_MATCH_12);
}

/*******************************************************************************************************************//**
 * TSG3 Peak Interrupt Handler (INTTSG3nIPEK).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_peak_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_PEAK_TIMING);
}

/*******************************************************************************************************************//**
 * TSG3 Valley Interrupt Handler (INTTSG3nIVLY).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_valley_isr (void)
{
    /* Call common ISR with specific event */
    tsg3_common_isr(TIMER_EVENT_VALLEY_TIMING);
}

/*******************************************************************************************************************//**
 * TSG3 Error Interrupt Handler (INTTSG3nIER).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_error_isr (void)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    /* Return active interrupt vector number value */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open */
    tsg3_instance_ctrl_t * p_instance_ctrl = (tsg3_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    /* Store error information before clear status flag */
    p_instance_ctrl->error_status.error_on_phase_u = p_instance_ctrl->p_reg->TSG3STR2_b.TBF0;
    p_instance_ctrl->error_status.error_on_phase_v = p_instance_ctrl->p_reg->TSG3STR2_b.TBF1;
    p_instance_ctrl->error_status.error_on_phase_w = p_instance_ctrl->p_reg->TSG3STR2_b.TBF2;

    /* Clear error flags TBF2, TBF1, TBF0 by writing to trigger bits */
    /* Writing 1 to TBRx clears corresponding TBFx flag regardless of current state */
    p_instance_ctrl->p_reg->TSG3STC_b.TBR0 = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.TBR1 = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.TBR2 = 1U;

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_callback)
    {
        tsg3_call_callback(p_instance_ctrl, TIMER_EVENT_ERROR_DETECTION, 0);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE;
}

/*******************************************************************************************************************//**
 * TSG3 Warning Interrupt Handler (INTTSG3nIWN).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tsg3_warning_isr (void)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    /* Return active interrupt vector number value */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open */
    tsg3_instance_ctrl_t * p_instance_ctrl = (tsg3_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    /* Store warning information before clear status flag */
    p_instance_ctrl->warning_status.abnormal_toggle          = p_instance_ctrl->p_reg->TSG3STR2_b.PTF;
    p_instance_ctrl->warning_status.reverse_pattern          = p_instance_ctrl->p_reg->TSG3STR2_b.PRF;
    p_instance_ctrl->warning_status.noise_detected           = p_instance_ctrl->p_reg->TSG3STR2_b.NDF;
    p_instance_ctrl->warning_status.simultaneous_trigger     = p_instance_ctrl->p_reg->TSG3STR2_b.TDF;
    p_instance_ctrl->warning_status.pattern_error            = p_instance_ctrl->p_reg->TSG3STR2_b.PEF;
    p_instance_ctrl->warning_status.pattern_phase_difference = p_instance_ctrl->p_reg->TSG3STR2_b.PPF;

    /* Clear warning flags PPF, PEF, TDF, NDF, PRF, PTF */
    p_instance_ctrl->p_reg->TSG3STC_b.PPR = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.PER = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.TDR = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.NDR = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.PRR = 1U;
    p_instance_ctrl->p_reg->TSG3STC_b.PTR = 1U;

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_callback)
    {
        tsg3_call_callback(p_instance_ctrl, TIMER_EVENT_WARNING_DETECTION, 0);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE;
}
