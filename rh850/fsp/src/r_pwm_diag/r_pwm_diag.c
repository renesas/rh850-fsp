/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_pwm_diag.h"                                           /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define PWM_DIAG_OPEN                               (0x50574D44U) // "PWMD" in ASCII

/* Number of PWGC unit support in this MCU */
#define PWM_DIAG_PRV_PWGC_NUM_OF_CH                 (BSP_FEATURE_PWM_DIAG_NUM_OF_CHANNEL)

/* Number of channels are configured per PWGCPRDSL register  */
#define PWM_DIAG_PRV_PWGCPRDSL_CH_PER_REG           (16U)

/* Number of bits to configure 1 channel in PWGCPRDSL register */
#define PWM_DIAG_PRV_PWGCPRDSL_BIT_PER_CH           (2U)

/* Mask to configures each channel in PWGCnPRDSLq registers (2 bits) */
#define PWM_DIAG_PRV_PWGCPRDSL_CH_MASK              (0x3U)

/* Number of channels are configured per PWGCINTF register  */
#define PWM_DIAG_PRV_PWGCINTF_CH_PER_REG            (32U)

/* Number of channels are configured per SLPWGC register  */
#define PWM_DIAG_PRV_SLPWGC_CH_PER_REG              (32U)

/* Total number of PWGCnPRDSL registers to configure for all PWGCn units */
#define PWM_DIAG_PRV_PWGCPRDSL_NUM_OF_PERIOD_SEL    (6U)

/* Number of SLPWGCn registers (n = 0, 1, 2) */
#define PWM_DIAG_PRV_SLPWGC_NUM_OF_REG              (3U)

/* The max period of PWGCn counter */
#define PWM_DIAG_PRV_PERIOD_LIMIT                   (0xFFFFU)

/* This macro is used as a divide by 0x8000 (maximum duty_cycle, maximum A/D trigger delay) */
#define PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV            (15U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Structure to store the common configurations for
 * PWM-Diag (Initialized channels, Interrupt, Callback)
 */
typedef struct st_pwm_diag_common_cfg  /* PRQA S 3213, 1536 # Advisory R-2.4 */
{
    /* Table to record number of channels have enabled the interrupt [factor][group] */
    uint32_t ch_group_init_cnt[PWM_DIAG_PWGC_NUM_OF_INTF_UNIT][PWM_DIAG_PWGC_NUM_OF_INTF];

    /* Variable to count to the number of initialized channels */
    uint32_t ch_init_cnt_total;

    /* Pointer to callback function that is called when
     * an event timer_event_t occurs.
     */
    void (* p_callback)(timer_callback_args_t * p_args);

    /* Pointer to context to be passed into callback function. */
    void * p_context;

    /* Pointer to non-secure memory that can be used to pass
     * arguments to a callback in non-secure memory.
     */
    timer_callback_args_t * p_callback_memory;
} pwm_diag_common_cfg_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_pwm_diag_common_channel_init(timer_cfg_t const * const p_cfg);
static void r_pwm_diag_common_channel_deinit(timer_cfg_t const * const p_cfg);
static void r_pwm_diag_call_callback(timer_callback_args_t * p_args);
static void r_pwm_diag_call_channel_callback(timer_callback_args_t    * p_args,
                                             pwm_diag_instance_ctrl_t * p_instance_ctrl);
static void     r_pwm_diag_dispatch_intf(uint32_t intf_flags, uint32_t ch_base, timer_event_t event);
static uint32_t r_pwm_diag_counter_clk_hz_get(pwm_diag_instance_ctrl_t * const p_instance_ctrl);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PWGC interrupt factor isr */
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_00_isr(void); /* PRQA S 3449, 3451 EOF # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_01_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_02_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_10_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_11_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_12_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_20_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_21_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_22_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_30_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_31_isr(void);
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_32_isr(void);

/* PWSD queue full isr */
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwsd_queue_full_isr(void);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* Pointer array to PWMCLKm cycle configuration registers (BRS0-BRS3) */
static volatile uint16_t * const g_pwm_diag_prv_brs_regs[PWM_DIAG_PWBA_NUM_OF_PRESCALER] =
{
    &R_PWBA0->PWBA0BRS0, &R_PWBA0->PWBA0BRS1, &R_PWBA0->PWBA0BRS2, &R_PWBA0->PWBA0BRS3 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
};

/* Pointer array to PWGC Synchronous Trigger registers (SLPWGC0-SLPWGC2) */
static volatile uint32_t * const g_pwm_diag_prv_slpwgc_regs[PWM_DIAG_PRV_SLPWGC_NUM_OF_REG] =
{
    &R_SLPW->SLPWGC0, &R_SLPW->SLPWGC1, &R_SLPW->SLPWGC2 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
};

/* Pointer array to PWGC Period Setting registers (PWGCPRD0-PWGCPRD3) */
static volatile uint16_t * const g_pwm_diag_prv_pwgcprd_regs[PWM_DIAG_SLPWGC_NUM_OF_PERIOD] =
{
    &R_SLPW->PWGCPRD0, &R_SLPW->PWGCPRD1, &R_SLPW->PWGCPRD2, &R_SLPW->PWGCPRD3 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
};

/* Pointer array to PWGC Period Selection registers (PWGCPRDSL0-PWGCPRDSL5) */
static volatile uint32_t * const g_pwm_diag_prv_pwgcprdsl_regs[PWM_DIAG_PRV_PWGCPRDSL_NUM_OF_PERIOD_SEL] =
{
    &R_SLPW->PWGCPRDSL0, &R_SLPW->PWGCPRDSL1, &R_SLPW->PWGCPRDSL2, /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    &R_SLPW->PWGCPRDSL3, &R_SLPW->PWGCPRDSL4, &R_SLPW->PWGCPRDSL5  /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
};

/* Pointer array to PWGC Interrupt Mask registers */
static volatile uint32_t * const g_pwm_diag_prv_pwgcintmsk_regs[PWM_DIAG_PWGC_NUM_OF_INTF_UNIT][
    PWM_DIAG_PWGC_NUM_OF_INTF] =
{
    {
        &R_PWGCINTF->PWGCINTMSK00, &R_PWGCINTF->PWGCINTMSK01, &R_PWGCINTF->PWGCINTMSK02 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
    {
        &R_PWGCINTF->PWGCINTMSK10, &R_PWGCINTF->PWGCINTMSK11, &R_PWGCINTF->PWGCINTMSK12 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
    {
        &R_PWGCINTF->PWGCINTMSK20, &R_PWGCINTF->PWGCINTMSK21, &R_PWGCINTF->PWGCINTMSK22 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
    {
        &R_PWGCINTF->PWGCINTMSK30, &R_PWGCINTF->PWGCINTMSK31, &R_PWGCINTF->PWGCINTMSK32 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
};

/* Pointer array to PWGC Interrupt Factor Clear registers */
static volatile uint32_t * const g_pwm_diag_prv_pwgcintfc_regs[PWM_DIAG_PWGC_NUM_OF_INTF_UNIT][PWM_DIAG_PWGC_NUM_OF_INTF
] =
{
    {
        &R_PWGCINTF->PWGCINTFC00, &R_PWGCINTF->PWGCINTFC01, &R_PWGCINTF->PWGCINTFC02 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
    {
        &R_PWGCINTF->PWGCINTFC10, &R_PWGCINTF->PWGCINTFC11, &R_PWGCINTF->PWGCINTFC12 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
    {
        &R_PWGCINTF->PWGCINTFC20, &R_PWGCINTF->PWGCINTFC21, &R_PWGCINTF->PWGCINTFC22 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
    {
        &R_PWGCINTF->PWGCINTFC30, &R_PWGCINTF->PWGCINTFC31, &R_PWGCINTF->PWGCINTFC32 /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
};

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* Timer API function pointers   */
const timer_api_t g_timer_on_pwm_diag = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = &R_PWM_DIAG_Open,
    .start           = &R_PWM_DIAG_Start,
    .stop            = &R_PWM_DIAG_Stop,
    .reset           = &R_PWM_DIAG_Reset,
    .enable          = &R_PWM_DIAG_Enable,
    .disable         = &R_PWM_DIAG_Disable,
    .periodSet       = &R_PWM_DIAG_PeriodSet,
    .dutyCycleSet    = &R_PWM_DIAG_DutyCycleSet,
    .compareMatchSet = &R_PWM_DIAG_CompareMatchSet,
    .infoGet         = &R_PWM_DIAG_InfoGet,
    .statusGet       = &R_PWM_DIAG_StatusGet,
    .callbackSet     = &R_PWM_DIAG_CallbackSet,
    .close           = &R_PWM_DIAG_Close,
};

/* Variable to store the PWM-Diag common configurations (Clock settings, Interrupt, Callback) */
static pwm_diag_common_cfg_t g_common_cfg;

/* Per-channel control block pointer array for ISR dispatch, indexed by channel number */
static pwm_diag_instance_ctrl_t * gp_pwm_diag_ctrls[PWM_DIAG_PRV_PWGC_NUM_OF_CH];

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup PWM_DIAG
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Open and configure the PWM-Diag channel for operation.
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                            Channel is opened successfully.
 * @retval FSP_ERR_ASSERTION                      A required pointer was NULL.
 * @retval FSP_ERR_ALREADY_OPEN                   Channel already open.
 * @retval FSP_ERR_INVALID_CHANNEL                Channel is not exist on this MCU.
 * @retval FSP_ERR_INVALID_ARGUMENT               The default offset or duty cyle or AD trigger delay is invalid.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_cfg));
    FSP_ASSERT((NULL != p_cfg->p_extend));

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Check if channel is already opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN != p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);

    /* Check if channel is available */
    FSP_ERROR_RETURN((p_cfg->channel < PWM_DIAG_PRV_PWGC_NUM_OF_CH), FSP_ERR_INVALID_CHANNEL);

    /* Check default duty cycle */
    FSP_ERROR_RETURN((p_extend->default_duty_cycle <= PWM_DIAG_DUTY_CYCLE_MAX), FSP_ERR_INVALID_ARGUMENT);

    /* Check default AD trigger delay */
    FSP_ERROR_RETURN((p_extend->default_ad_trigger_delay <= PWM_DIAG_AD_TRIGGER_DELAY_MAX), FSP_ERR_INVALID_ARGUMENT);

    /* Check default offset */
    FSP_ERROR_RETURN((p_extend->default_offset <= p_extend->slpw_periods[p_extend->ch_period_select]),
                     FSP_ERR_INVALID_ARGUMENT);
#else
    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif                                                                                            /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    uint32_t channel   = p_cfg->channel;
    uint32_t ch_period = 0U;
    uint32_t csdr      = 0U;
    uint32_t crdr      = 0U;
    uint32_t ctdr      = 0U;

    p_instance_ctrl->p_cfg      = p_cfg;
    p_instance_ctrl->p_pwgc_reg = (R_PWGC0_Type *) (R_PWGC0_BASE + channel * (R_PWGC1_BASE - R_PWGC0_BASE)); /* PRQA S 0306, 3395 # Advisory R-11.4, Advisory R-12.1 */

    /* Store per-channel callback from configuration */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
    gp_pwm_diag_ctrls[channel]         = p_instance_ctrl;

    /* Init setting with default data */
    p_instance_ctrl->duty_cycle       = p_extend->default_duty_cycle;
    p_instance_ctrl->ad_trigger_delay = p_extend->default_ad_trigger_delay;
    p_instance_ctrl->offset           = p_extend->default_offset;

    /* Setup clock prescaler, period, period selection, notification variables and interrupts.
     * This function also enable PWMCLKm clocks. Setting and enable PWSD operation.
     */
    r_pwm_diag_common_channel_init(p_cfg);

    /* Get the period of this channel from p_cfg */
    ch_period = p_extend->slpw_periods[p_extend->ch_period_select];

    /* Setting ADC conversion information */
    R_PWSD0->PWSD0PVCR[channel] = p_extend->pwsd_adc_cfg.pvcr;                               /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting default duty cycle */
    pwm_diag_pwm_polarity_t pwm_polarity = (pwm_diag_pwm_polarity_t) p_extend->pwm_polarity; /* PRQA S 4342 # Advisory R-10.5 */

    if (PWM_DIAG_PWM_POLARITY_HIGH == pwm_polarity)
    {
        if (0U == p_instance_ctrl->duty_cycle)
        {
            /* Set PWGCnCRDR is equal to PWGCnCSDR when duty cycle is 0% */
            p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = p_instance_ctrl->p_pwgc_reg->PWGCnCSDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (p_instance_ctrl->duty_cycle >= PWM_DIAG_DUTY_CYCLE_MAX)
        {
            /* Max duty cycle, set PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1 */
            p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Calculate the timing PWM output falling edge (value of compare register PWGCnCRDR)
             * The compare register value = counter_period * duty_cycle / max_duty_cycle
             */
            crdr = (ch_period * p_instance_ctrl->duty_cycle) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;

            /* Add offset for CRDR */
            crdr += p_instance_ctrl->offset;

            /* Check if the falling edge timing is in the next counter cycle */
            if (crdr > ch_period)
            {
                /* Adjust the falling edge timing */
                crdr -= ch_period;
            }

            /* Set rising edge and falling edge timing */
            if (p_instance_ctrl->offset <= ch_period)
            {
                p_instance_ctrl->p_pwgc_reg->PWGCnCSDR = p_instance_ctrl->offset; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_instance_ctrl->p_pwgc_reg->PWGCnCSDR = 0U;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = crdr;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        if (0U == p_instance_ctrl->duty_cycle)
        {
            /* Duty cycle 0%, set PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1 */
            p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (p_instance_ctrl->duty_cycle >= PWM_DIAG_DUTY_CYCLE_MAX)
        {
            /* Max duty cycle, set PWGCnCRDR = PWGCnCSDR */
            p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = p_instance_ctrl->p_pwgc_reg->PWGCnCSDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Calculate the timing PWM output rising edge (value of compare register PWGCnCSDR)
             * The compare register value = counter_period * duty_cycle / max_duty_cycle
             */
            csdr = (ch_period * p_instance_ctrl->duty_cycle) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;

            /* Add offset for CSDR */
            csdr += p_instance_ctrl->offset;

            /* Check if the rising edge timing is in the next counter cycle */
            if (csdr > ch_period)
            {
                /* Adjust the raising edge timing */
                csdr -= ch_period;
            }

            /* Set rising edge and falling edge timing */
            p_instance_ctrl->p_pwgc_reg->PWGCnCSDR = (uint16_t) csdr;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = p_instance_ctrl->offset; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Setting default A/D trigger output condition */
    ctdr = (p_instance_ctrl->ad_trigger_delay * ch_period) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;

    /* Add offset to A/D trigger output condition */
    ctdr += p_instance_ctrl->offset;
    if (ctdr > ch_period)
    {
        /* Adjust the output set condition value */
        ctdr -= ch_period;
    }

    /* Set the default A/D trigger output delay time */
    p_instance_ctrl->p_pwgc_reg->PWGCnCTDR = (uint16_t) ctdr;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting operation mode, the ADC trigger output is generated independent
     * of PWGC output level.
     */
    p_instance_ctrl->p_pwgc_reg->PWGCnCTL = (p_extend->pwgc_control.ctrl | (uint16_t) R_PWGC0_PWGCnCTL_OCL_Msk); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ADC output trigger is disabled by default after Open API is called.
     * It is enabled by @ref R_PWM_DIAG_ADTriggerEnable API.
     */
    p_instance_ctrl->p_pwgc_reg->PWGCnTCR = 0U;                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update the channel status to open */
    p_instance_ctrl->open = PWM_DIAG_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start the PWM-Diag channel.
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS               Channel is started successfully.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Start (timer_ctrl_t * const p_ctrl)                              /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    uint32_t channel           = p_instance_ctrl->p_cfg->channel;
    uint32_t ch_slpwgc_reg_num = 0U;
    uint32_t ch_slpwgc_bit_pos = 0U;
    uint32_t ch_slpwgc_mask    = 0U;

    ch_slpwgc_reg_num = channel / PWM_DIAG_PRV_SLPWGC_CH_PER_REG;
    ch_slpwgc_bit_pos = channel % PWM_DIAG_PRV_SLPWGC_CH_PER_REG;
    ch_slpwgc_mask    = ((uint32_t) 1U << ch_slpwgc_bit_pos);

    /* Because SPLWGCk are used by multiple channels so access to SLPWGCk must be atomic */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Start the PWGC channel */
    if (ch_slpwgc_reg_num < PWM_DIAG_PRV_SLPWGC_NUM_OF_REG)
    {
        *g_pwm_diag_prv_slpwgc_regs[ch_slpwgc_reg_num] |= ch_slpwgc_mask;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Request to stop the PWM-Diag channel.
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS               The stop request is successful.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Stop (timer_ctrl_t * const p_ctrl)                               /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                 /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    uint32_t channel           = p_instance_ctrl->p_cfg->channel;
    uint32_t ch_slpwgc_reg_num = 0U;
    uint32_t ch_slpwgc_bit_pos = 0U;
    uint32_t ch_slpwgc_mask    = 0U;

    ch_slpwgc_reg_num = channel / PWM_DIAG_PRV_SLPWGC_CH_PER_REG;
    ch_slpwgc_bit_pos = channel % PWM_DIAG_PRV_SLPWGC_CH_PER_REG;
    ch_slpwgc_mask    = ((uint32_t) 1U << ch_slpwgc_bit_pos);

    /* Because SPLWGCk are used by multiple channels so access to SLPWGCk must be atomic */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Request to stop the PWGC channel */
    if (ch_slpwgc_reg_num < PWM_DIAG_PRV_SLPWGC_NUM_OF_REG)
    {
        *g_pwm_diag_prv_slpwgc_regs[ch_slpwgc_reg_num] &= ~ch_slpwgc_mask;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::reset is not supported on PWM-Diag RH850 U2x.
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Reset (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::enable is not supported on PWM-Diag RH850 U2x.
 * Implements @ref timer_api_t::enable.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::disable is not supported on PWM-Diag RH850 U2x.
 * Implements @ref timer_api_t::disable.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::periodSet is not supported on PWM-Diag RH850 U2x.
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Set duty cycle for PWM-Diag channel.
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @param[in]  duty_cycle_counts           Set duty cycle. The value must be in range 0 to 0x8000.
 * @param[in]  pin                         Not use for PWM_Diag.
 * @retval     FSP_SUCCESS                 Operation succeeded.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_INVALID_ARGUMENT    The duty cycle input is not valid.
 * @retval     FSP_ERR_HW_LOCKED           The simultaneous rewrite hold flag is not 0.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;                                 /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    /* Check duty cycle input */
    FSP_ERROR_RETURN((duty_cycle_counts <= PWM_DIAG_DUTY_CYCLE_MAX), FSP_ERR_INVALID_ARGUMENT);
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_PWGC0_Type * p_pwgc_reg                = p_instance_ctrl->p_pwgc_reg;

    uint32_t ch_period = 0U;
    uint32_t crdr_reg  = 0U;
    uint32_t csdr_reg  = 0U;

    FSP_PARAMETER_NOT_USED(pin);

    /* Get the period of this channel from p_cfg */
    ch_period = p_extend->slpw_periods[p_extend->ch_period_select];

    /* Rewriting the compare register is possible only when PWGCnRSF is 0. */
    if (1U == p_pwgc_reg->PWGCnST_b.RSF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_HW_LOCKED;
    }

    /* Check the PWM polarity */
    pwm_diag_pwm_polarity_t pwm_polarity = (pwm_diag_pwm_polarity_t) p_extend->pwm_polarity; /* PRQA S 4342 # Advisory R-10.5 */

    if (PWM_DIAG_PWM_POLARITY_HIGH == pwm_polarity)
    {
        if (0U == duty_cycle_counts)
        {
            /* Set PWGCnCRDR is equal to PWGCnCSDR when duty cycle is 0% */
            p_pwgc_reg->PWGCnCRDR = p_pwgc_reg->PWGCnCSDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (duty_cycle_counts >= PWM_DIAG_DUTY_CYCLE_MAX)
        {
            /* Max duty cycle, set PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1 */
            p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Calculate the timing PWM output falling edge (value of compare register PWGCnCRDR)
             * The compare register value = counter_period * duty_cycle / max_duty_cycle
             */
            crdr_reg = (ch_period * duty_cycle_counts) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;

            /* Add offset for PWM output reset condition register */
            crdr_reg += p_instance_ctrl->offset;
            if (crdr_reg > ch_period)
            {
                /* The reset timing is in next counter cycle */
                crdr_reg -= ch_period;
            }

            /* Set rising edge and falling edge timing */
            if (p_instance_ctrl->offset <= ch_period)
            {
                p_pwgc_reg->PWGCnCSDR = p_instance_ctrl->offset; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                p_pwgc_reg->PWGCnCSDR = 0U;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_pwgc_reg->PWGCnCRDR = crdr_reg;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        if (0U == duty_cycle_counts)
        {
            /* Duty cycle 0%, set PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1 */
            p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (duty_cycle_counts >= PWM_DIAG_DUTY_CYCLE_MAX)
        {
            /* Max duty cycle, set PWGCnCRDR = PWGCnCSDR */
            p_pwgc_reg->PWGCnCRDR = p_pwgc_reg->PWGCnCSDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Calculate the timing PWM output rising edge (value of compare register PWGCnCSDR)
             * The compare register value = counter_period * duty_cycle / max_duty_cycle
             */
            csdr_reg = (ch_period * duty_cycle_counts) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;

            /* Add offset for PWM output set condition register */
            csdr_reg += p_instance_ctrl->offset;
            if (csdr_reg > ch_period)
            {
                /* The set timing is in next counter cycle */
                csdr_reg -= ch_period;
            }

            /* Set rising edge and falling edge timing */
            p_pwgc_reg->PWGCnCSDR = (uint16_t) csdr_reg;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_pwgc_reg->PWGCnCRDR = p_instance_ctrl->offset; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Save new data to instance control */
    p_instance_ctrl->duty_cycle = (uint16_t) duty_cycle_counts;

    /* Simultaneous rewrite request */
    p_pwgc_reg->PWGCnRDT_b.RDT = 1U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::compareMatchSet is not supported on PWM-Diag RH850 U2x.
 * Implements @ref timer_api_t::compareMatchSet.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                      uint32_t const              compare_match_value,
                                      timer_compare_match_t const match_channel)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(compare_match_value);
    FSP_PARAMETER_NOT_USED(match_channel);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Get the information about the PWM-Diag channel.
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval  FSP_SUCCESS                 Operation succeeded.
 * @retval  FSP_ERR_NOT_OPEN            Control block not open.
 * @retval  FSP_ERR_ASSERTION           A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 1505 # Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;   /* PRQA S 0316 # Advisory R-11.5 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_info));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t clock_frequency                 = 0U;
    uint32_t period_counts = 0U;

    /* Get the period of this channel from p_cfg */
    period_counts = (uint32_t) p_extend->slpw_periods[p_extend->ch_period_select] + 1U;

    /* Get the counter frequency */
    clock_frequency = r_pwm_diag_counter_clk_hz_get(p_instance_ctrl);

    /* Set the count_direction, period_counts and clock_frequency to p_info */
    p_info->count_direction = TIMER_DIRECTION_UP;
    p_info->period_counts   = period_counts;
    p_info->clock_frequency = clock_frequency;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current timer status and store it in the provided p_status.
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval  FSP_SUCCESS                 The operation is successfully.
 * @retval  FSP_ERR_NOT_OPEN            Control block not open.
 * @retval  FSP_ERR_ASSERTION           A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_status));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                                              /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    R_PWGC0_Type * p_pwgc_reg        = p_instance_ctrl->p_pwgc_reg; /* PRQA S 3678 # Advisory R-8.13 */
    uint32_t       channel           = p_instance_ctrl->p_cfg->channel;
    uint8_t        ch_slpwgc_reg_num = 0U;
    uint8_t        ch_slpwgc_bit_pos = 0U;
    uint32_t       ch_slpwgc_mask    = 0U;
    timer_state_t  state             = TIMER_STATE_STOPPED;
    uint32_t       counter           = 0U;
    uint32_t       reg_val           = 0U;
    bool           rewrite_status    = false;

    /* Get the timer state */
    ch_slpwgc_reg_num = (uint8_t) (channel / PWM_DIAG_PRV_SLPWGC_CH_PER_REG);
    ch_slpwgc_bit_pos = (uint8_t) (channel % PWM_DIAG_PRV_SLPWGC_CH_PER_REG);
    ch_slpwgc_mask    = (uint32_t) 0x1U << ch_slpwgc_bit_pos;

    if (ch_slpwgc_reg_num < PWM_DIAG_PRV_SLPWGC_NUM_OF_REG)
    {
        reg_val = *g_pwm_diag_prv_slpwgc_regs[ch_slpwgc_reg_num];
    }

    if (0U == (reg_val & ch_slpwgc_mask))
    {
        /* Enable bit for channel in SLPWGC is 0 so the timer is stopped or stopping */
        state = TIMER_STATE_STOPPED;
    }
    else
    {
        /* Enable bit for channel in SLPWGC is 1 so the timer is counting */
        state = TIMER_STATE_COUNTING;
    }

    /* Get the timer counter */
    counter = p_instance_ctrl->p_pwgc_reg->PWGCnCNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get the RSF value */
    if (1U == p_pwgc_reg->PWGCnST_b.RSF)             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        rewrite_status = true;
    }

    /* Set timer state and timer counter to p_status */
    p_status->state         = state;
    p_status->counter       = counter;
    p_status->is_rsf_active = rewrite_status;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             Control block not open.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_CallbackSet (timer_ctrl_t * const          p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                  void (                      * p_callback)(timer_callback_args_t * p_args),
                                  void * const                  p_context,
                                  timer_callback_args_t * const p_callback_memory)
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_callback));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                 /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Store callback and context per channel */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    /* Only the first channel could config callback of the queue-full ISR */
    if (1U == g_common_cfg.ch_init_cnt_total)
    {
        /* Update the shared callback used by the queue-full ISR */
        g_common_cfg.p_callback        = p_callback;
        g_common_cfg.p_context         = p_context;
        g_common_cfg.p_callback_memory = p_callback_memory;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Close the PWM-Diag channel.
 * Implements @ref timer_api_t::close.
 * @retval     FSP_SUCCESS               Channel is closed successfully.
 * @retval     FSP_ERR_NOT_OPEN          Control block not open.
 * @retval     FSP_ERR_ASSERTION         A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_Close (timer_ctrl_t * const p_ctrl)                              /* PRQA S 1505 # Advisory R-8.7 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                 /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    timer_cfg_t const * p_cfg   = (timer_cfg_t const *) p_instance_ctrl->p_cfg;
    uint32_t            channel = p_instance_ctrl->p_cfg->channel;

    /* Disable clock prescaler, period, period selection and interrupts */
    r_pwm_diag_common_channel_deinit(p_cfg);

    /* DeInitialize PWM-Diag mode A/D setting register */
    R_PWSD0->PWSD0PVCR[channel] = 0U;            /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the PWM output set condition register */
    p_instance_ctrl->p_pwgc_reg->PWGCnCSDR = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the PWM output reset condition register */
    p_instance_ctrl->p_pwgc_reg->PWGCnCRDR = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear the PWGC_TRGOUTn generation condition register for PWSD */
    p_instance_ctrl->p_pwgc_reg->PWGCnCTDR = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear control setting of PWGC channel */
    p_instance_ctrl->p_pwgc_reg->PWGCnCTL = 0U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable ADC output trigger */
    p_instance_ctrl->p_pwgc_reg->PWGCnTCR = 0U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Remove the per-channel control block pointer */
    gp_pwm_diag_ctrls[channel] = NULL;

    /* Set open variable to 0 to prevent other APIs to use this instance */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the PWM-Diag channel output to idle state.
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @retval     FSP_SUCCESS                 The operation is successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_HW_LOCKED           The simultaneous rewrite hold flag is not 0.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_OutputIdleSet (timer_ctrl_t * const p_ctrl)                      /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_PWGC0_Type * p_pwgc_reg                = p_instance_ctrl->p_pwgc_reg;

    /* Rewriting the compare register is possible only when PWGCnRSF is 0. */
    if (1U == p_pwgc_reg->PWGCnST_b.RSF)                                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_HW_LOCKED;
    }

    /* Checking PWM polarity */
    pwm_diag_pwm_polarity_t pwm_polarity = (pwm_diag_pwm_polarity_t) p_extend->pwm_polarity; /* PRQA S 4342 # Advisory R-10.5 */

    if (PWM_DIAG_PWM_POLARITY_HIGH == pwm_polarity)
    {
        /* Check if the current PWM cycle is finished in this PWGC count cycle */
        uint32_t csdr_val = (uint32_t) p_pwgc_reg->PWGCnCSDR;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        uint32_t crdr_val = p_pwgc_reg->PWGCnCRDR;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (csdr_val <= crdr_val)
        {
            /* Set the output rising edge at beginning of the next PWGC count cycle */
            p_pwgc_reg->PWGCnCSDR = 0U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Set bit 16 of the PWGCnCRDR register (falling edge timing) to 1 so that the PWM output always high */
        p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set PWGCnCRDR is equal to PWGCnCSDR when duty cycle is 0% */
        p_pwgc_reg->PWGCnCRDR = p_pwgc_reg->PWGCnCSDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Simultaneous rewrite request */
    p_pwgc_reg->PWGCnRDT_b.RDT = 1U;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the PWM offset for PWM-Diag channel. The new offset is applied immediately to the hardware registers.
 * This function also recalculates CRDR/CTDR based on the current duty cycle and trigger delay configurations.
 *
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @param[in]  offset                      New offset value. Must be in range 0 to channel period.
 * @retval     FSP_SUCCESS                 Offset is set successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_INVALID_ARGUMENT    Offset exceeds the configured channel period.
 * @retval     FSP_ERR_HW_LOCKED           The simultaneous rewrite hold flag is not 0.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_OffsetSet (timer_ctrl_t * const p_ctrl, const uint16_t offset)   /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    pwm_diag_extended_cfg_t const * p_extend_check = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Check that offset does not exceed the channel period */
    FSP_ERROR_RETURN((offset <= p_extend_check->slpw_periods[p_extend_check->ch_period_select]),
                     FSP_ERR_INVALID_ARGUMENT);
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_PWGC0_Type * p_pwgc_reg                = p_instance_ctrl->p_pwgc_reg;

    uint32_t ch_period = p_extend->slpw_periods[p_extend->ch_period_select];
    uint32_t crdr_reg  = 0U;
    uint32_t csdr_reg  = 0U;
    uint32_t ctdr_reg  = 0U;

    /* Rewriting the compare register is possible only when PWGCnRSF is 0. */
    if (1U == p_pwgc_reg->PWGCnST_b.RSF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_HW_LOCKED;
    }

    /* Recalculate CRDR/CSDR with the new offset, using current duty cycle from config */
    pwm_diag_pwm_polarity_t pwm_polarity = (pwm_diag_pwm_polarity_t) p_extend->pwm_polarity; /* PRQA S 4342 # Advisory R-10.5 */

    if (PWM_DIAG_PWM_POLARITY_HIGH == pwm_polarity)
    {
        if (0U == p_instance_ctrl->duty_cycle)
        {
            p_pwgc_reg->PWGCnCSDR = offset;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_pwgc_reg->PWGCnCRDR = p_pwgc_reg->PWGCnCSDR;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (p_instance_ctrl->duty_cycle >= PWM_DIAG_DUTY_CYCLE_MAX)
        {
            p_pwgc_reg->PWGCnCSDR = offset;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            crdr_reg  = (ch_period * p_instance_ctrl->duty_cycle) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;
            crdr_reg += offset;
            if (crdr_reg > ch_period)
            {
                crdr_reg -= ch_period;
            }

            p_pwgc_reg->PWGCnCSDR = offset;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_pwgc_reg->PWGCnCRDR = crdr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        if (0U == p_instance_ctrl->duty_cycle)
        {
            p_pwgc_reg->PWGCnCRDR = PWM_DIAG_PRV_PERIOD_LIMIT + 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (p_instance_ctrl->duty_cycle >= PWM_DIAG_DUTY_CYCLE_MAX)
        {
            p_pwgc_reg->PWGCnCRDR = offset;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            csdr_reg  = (ch_period * p_instance_ctrl->duty_cycle) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;
            csdr_reg += offset;
            if (csdr_reg > ch_period)
            {
                csdr_reg -= ch_period;
            }

            p_pwgc_reg->PWGCnCSDR = (uint16_t) csdr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_pwgc_reg->PWGCnCRDR = offset;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Recalculate CTDR with the new offset, using current trigger delay from config */
    ctdr_reg  = (p_instance_ctrl->ad_trigger_delay * ch_period) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;
    ctdr_reg += offset;
    if (ctdr_reg > ch_period)
    {
        ctdr_reg -= ch_period;
    }

    p_pwgc_reg->PWGCnCTDR = (uint16_t) ctdr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Save new data to instance control */
    p_instance_ctrl->offset = offset;

    /* Trigger simultaneous rewrite request */
    p_pwgc_reg->PWGCnRDT_b.RDT = 1U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Forcibly fix the PWGC_TOUTn output level immediately.
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @param[in]  level                       Forced output level: 0 = low, 1 = high.
 * @retval     FSP_SUCCESS                 Output level is forced successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_INVALID_ARGUMENT    The set level is not PWM_DIAG_OUTPUT_LEVEL_HIGH or PWM_DIAG_OUTPUT_LEVEL_LOW.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_ForceOutputSet (timer_ctrl_t * const p_ctrl, pwm_diag_output_level_t level) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
    fsp_err_t err = FSP_SUCCESS;

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                 /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    /* Set FOS bit in PWGCnCTL to select the forced output level (0 = low, 1 = high) */
    switch (level)
    {
        case PWM_DIAG_OUTPUT_LEVEL_HIGH:
        {
            p_instance_ctrl->p_pwgc_reg->PWGCnCTL |= (uint16_t) R_PWGC0_PWGCnCTL_FOS_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case PWM_DIAG_OUTPUT_LEVEL_LOW:
        {
            p_instance_ctrl->p_pwgc_reg->PWGCnCTL &= (uint16_t) ~R_PWGC0_PWGCnCTL_FOS_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    if (FSP_SUCCESS == err)
    {
        /* Write FOT trigger bit to apply forcible output level immediately */
        p_instance_ctrl->p_pwgc_reg->PWGCnFOT = (uint8_t) R_PWGC0_PWGCnFOT_FOT_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set ADC trigger delay for PWM-Diag channel.
 *
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @param[in]  delay                       The delay to be set. The value much be in range 0 to 0x8000.
 * @retval     FSP_SUCCESS                 The operation is successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_INVALID_ARGUMENT    Delay input is invalid.
 * @retval     FSP_ERR_HW_LOCKED           The simultaneous rewrite hold flag is not 0.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_TriggerDelaySet (timer_ctrl_t * const p_ctrl, const uint16_t delay) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    /* Check delay input */
    FSP_ERROR_RETURN((delay <= PWM_DIAG_AD_TRIGGER_DELAY_MAX), FSP_ERR_INVALID_ARGUMENT);
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_PWGC0_Type * p_pwgc_reg                = p_instance_ctrl->p_pwgc_reg;

    uint32_t ch_period = 0U;
    uint32_t ctdr_reg  = 0U;

    /* Rewriting the compare register is possible only when PWGCnRSF is 0. */
    if (1U == p_pwgc_reg->PWGCnST_b.RSF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_HW_LOCKED;
    }

    /* Get the period of this channel from p_cfg */
    ch_period = p_extend->slpw_periods[p_extend->ch_period_select];

    /* Calculate the trigger delay time  (value of compare register PWGCnCTDR)
     * The compare register value = counter_period * delay_time / max_delay_time
     * In this case, the max_delay_time = max_duty = 0x8000
     */
    ctdr_reg = (delay * ch_period) >> PWM_DIAG_PRV_DUTY_CYCLE_CALC_DIV;

    /* Add offset to A/D trigger output condition */
    ctdr_reg += p_instance_ctrl->offset;
    if (ctdr_reg > ch_period)
    {
        /* Adjust the output set condition value */
        ctdr_reg -= ch_period;
    }

    /* Setting A/D trigger timing */
    p_pwgc_reg->PWGCnCTDR = (uint16_t) ctdr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Save new data to instance control */
    p_instance_ctrl->ad_trigger_delay = delay;

    /* Trigger rewrite request for buffer registers */
    p_pwgc_reg->PWGCnRDT_b.RDT = 1U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enable ADC trigger generation for PWM-Diag channel. After open, the PWM-Diag channel ADC trigger generation
 * is disabled by default. User has to call this function to enable the ADC trigger generation.
 *
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @retval     FSP_SUCCESS                 The operation is successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_HW_LOCKED           The rewrite hold flag PWGCnRSFT is not 0.
 * @retval     FSP_ERR_NOT_ENABLED         The ADC trigger output enable update is disabled.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_ADTriggerEnable (timer_ctrl_t * const p_ctrl)                    /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    pwm_diag_pwgc_tcbr_update_t tcut = (pwm_diag_pwgc_tcbr_update_t) p_extend->pwgc_control.ctrl_b.tcut;           /* PRQA S 4342 # Advisory R-10.5 */

    /* Check if ADC trigger output enable update is enabled */
    FSP_ERROR_RETURN((PWM_DIAG_PWGC_TCBR_UPDATE_DISABLED != tcut), FSP_ERR_NOT_ENABLED);
#else
    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    pwm_diag_pwgc_tcbr_update_t tcut = (pwm_diag_pwgc_tcbr_update_t) p_extend->pwgc_control.ctrl_b.tcut;           /* PRQA S 4342 # Advisory R-10.5 */
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    R_PWGC0_Type * p_pwgc_reg = p_instance_ctrl->p_pwgc_reg;

    if (PWM_DIAG_PWGC_TCBR_UPDATE_IMMEDIATELY == tcut)
    {
        /* Enable ADC trigger for PWM-Diag channel */
        p_pwgc_reg->PWGCnTCR = 1U;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((PWM_DIAG_PWGC_TCBR_UPDATE_OUTPUT_RISING_EDGE == tcut) ||
             (PWM_DIAG_PWGC_TCBR_UPDATE_OUTPUT_FALLING_EDGE == tcut))
    {
        /* Check if is there any TCBR rewrite request on-going */
        if (1U == p_pwgc_reg->PWGCnST_b.RSFT) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            return FSP_ERR_HW_LOCKED;
        }
        else
        {
            /* Enable ADC trigger for PWM-Diag channel */
            p_pwgc_reg->PWGCnTCR = 1U;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Request rewrite buffer register */
            p_pwgc_reg->PWGCnRDT_b.RDTT = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        /* Enable ADC trigger output update is disable */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disable ADC trigger generation for PWM-Diag channel.
 *
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @retval     FSP_SUCCESS                 The operation is successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval     FSP_ERR_HW_LOCKED           The rewrite hold flag PWGCnRSFT is not 0.
 * @retval     FSP_ERR_NOT_ENABLED         The ADC trigger output enable update is disabled.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_ADTriggerDisable (timer_ctrl_t * const p_ctrl)                   /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_instance_ctrl));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);

    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    pwm_diag_pwgc_tcbr_update_t tcut = (pwm_diag_pwgc_tcbr_update_t) p_extend->pwgc_control.ctrl_b.tcut;           /* PRQA S 4342 # Advisory R-10.5 */

    /* Check if ADC trigger output enable update is enabled */
    FSP_ERROR_RETURN((PWM_DIAG_PWGC_TCBR_UPDATE_DISABLED != tcut), FSP_ERR_NOT_ENABLED);
#else
    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    pwm_diag_pwgc_tcbr_update_t tcut = (pwm_diag_pwgc_tcbr_update_t) p_extend->pwgc_control.ctrl_b.tcut;           /* PRQA S 4342 # Advisory R-10.5 */
#endif                                                                                                             /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    R_PWGC0_Type * p_pwgc_reg = p_instance_ctrl->p_pwgc_reg;

    if (PWM_DIAG_PWGC_TCBR_UPDATE_IMMEDIATELY == tcut)
    {
        /* Disable ADC trigger for PWM-Diag channel */
        p_pwgc_reg->PWGCnTCR = 0U;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((PWM_DIAG_PWGC_TCBR_UPDATE_OUTPUT_RISING_EDGE == tcut) ||
             (PWM_DIAG_PWGC_TCBR_UPDATE_OUTPUT_FALLING_EDGE == tcut))
    {
        /* Check if is there any TCBR rewrite request on-going */
        if (1U == p_pwgc_reg->PWGCnST_b.RSFT) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            return FSP_ERR_HW_LOCKED;
        }
        else
        {
            /* Disable ADC trigger for PWM-Diag channel */
            p_pwgc_reg->PWGCnTCR = 0U;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Trigger PWGCnTCBR rewrite request */
            p_pwgc_reg->PWGCnRDT_b.RDTT = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        /* Enable ADC trigger output update is disable */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read the A/D conversion result for PWM-Diag channel.
 *
 * @param[in]  p_ctrl                      Pointer to instance control block.
 * @param[out] p_result                    Pointer to variable to store A/D conversion result.
 * @retval     FSP_SUCCESS                 The operation is successfully.
 * @retval     FSP_ERR_NOT_OPEN            Control block not open.
 * @retval     FSP_ERR_ASSERTION           A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_PWM_DIAG_ADConvResultRead (timer_ctrl_t * const p_ctrl, uint16_t * const p_result) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    pwm_diag_instance_ctrl_t * p_instance_ctrl = (pwm_diag_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if PWM_DIAG_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_result));

    /* Check if channel is opened */
    FSP_ERROR_RETURN((PWM_DIAG_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif                                 /* PWM_DIAG_CFG_PARAM_CHECKING_ENABLE */

    uint32_t channel = p_instance_ctrl->p_cfg->channel;

    /* Read the ADCK/J conversion result from PWDDIR register and write it to p_result */
    *p_result = R_PWSD0->PWSD0PWDDIR_b[channel].PWDDR; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup PWM_DIAG)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Init the common configuration for channel.
 *
 * @param[in]     p_cfg     Pointer to configuration structure
 **********************************************************************************************************************/
static void r_pwm_diag_common_channel_init (timer_cfg_t const * const p_cfg)
{
    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t channel            = p_cfg->channel;
    uint32_t ch_prd_sel_reg_num = 0U;
    uint32_t ch_prd_sel_bit_pos = 0U;
    uint32_t tmp_pwgcprdsl      = 0U;
    uint32_t ch_intf_reg_num    = 0U;
    uint32_t ch_intf_bit_pos    = 0U;
    uint32_t ch_intf_mask       = 0U;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Check if this is the first initialized channel */
    if (0U == g_common_cfg.ch_init_cnt_total)
    {
        /* Set callback and context pointers, if configured */
        g_common_cfg.p_callback        = p_cfg->p_callback;
        g_common_cfg.p_context         = p_cfg->p_context;
        g_common_cfg.p_callback_memory = NULL;

        /* Setting prescalers */
        for (uint32_t index = 0U; index < PWM_DIAG_PWBA_NUM_OF_PRESCALER; index++)
        {
            *g_pwm_diag_prv_brs_regs[index] = p_extend->pwsa_prescalers[index];
        }

        /* Setting periods */
        for (uint32_t index = 0U; index < PWM_DIAG_SLPWGC_NUM_OF_PERIOD; index++)
        {
            *g_pwm_diag_prv_pwgcprd_regs[index] = p_extend->slpw_periods[index];
        }

        /* Enable PWMCLKm clocks */
        R_PWBA0->PWBA0TS |= ((uint8_t) R_PWBA0_PWBA0TS_TS0_Msk | /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                             (uint8_t) R_PWBA0_PWBA0TS_TS1_Msk |
                             (uint8_t) R_PWBA0_PWBA0TS_TS2_Msk |
                             (uint8_t) R_PWBA0_PWBA0TS_TS3_Msk);

        /* Setting PWSD operation */
        R_PWSD0->PWSD0CTL |= ((uint8_t) R_PWSD0_PWSD0CTL_ARSE_Msk | (uint8_t) R_PWSD0_PWSD0CTL_ENBL_Msk); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Setting PWSD queue full interrupt */
        if (BSP_IRQ_DISABLED != p_extend->qwsd_queue_full_ipl)
        {
            R_BSP_IrqCfgEnable(p_extend->qwsd_queue_full_irq, p_extend->qwsd_queue_full_ipl, NULL);
        }
    }

    /* Setting period selection for channel */
    ch_prd_sel_reg_num = channel / PWM_DIAG_PRV_PWGCPRDSL_CH_PER_REG;
    ch_prd_sel_bit_pos = PWM_DIAG_PRV_PWGCPRDSL_BIT_PER_CH * (channel % PWM_DIAG_PRV_PWGCPRDSL_CH_PER_REG);

    if (ch_prd_sel_reg_num < PWM_DIAG_PRV_PWGCPRDSL_NUM_OF_PERIOD_SEL)
    {
        tmp_pwgcprdsl  = *g_pwm_diag_prv_pwgcprdsl_regs[ch_prd_sel_reg_num];
        tmp_pwgcprdsl &= (~((uint32_t) PWM_DIAG_PRV_PWGCPRDSL_CH_MASK << ch_prd_sel_bit_pos));
        tmp_pwgcprdsl |= ((uint32_t) p_extend->ch_period_select & PWM_DIAG_PRV_PWGCPRDSL_CH_MASK) << ch_prd_sel_bit_pos;

        *g_pwm_diag_prv_pwgcprdsl_regs[ch_prd_sel_reg_num] = tmp_pwgcprdsl;
    }

    pwm_diag_pwgc_intf_cfg_t intf_cfg = (pwm_diag_pwgc_intf_cfg_t) p_extend->pwgc_control.ctrl_b.intf_cfg; /* PRQA S 4342 # Advisory R-10.5 */

    /* Enable PWGC interrupt factor IRQs for each individual channel */
    for (uint32_t index = 0U; index < PWM_DIAG_PWGC_NUM_OF_INTF_UNIT; index++)
    {
        /* Setting PWGC interrupt factor for channel */
        if ((PWM_DIAG_PWGC_INTF_CFG_DISABLED != intf_cfg) && (FSP_INVALID_VECTOR != p_extend->pwgc_int_irq[index]))
        {
            ch_intf_reg_num = (uint8_t) (channel / PWM_DIAG_PRV_PWGCINTF_CH_PER_REG);
            ch_intf_bit_pos = (uint8_t) (channel % PWM_DIAG_PRV_PWGCINTF_CH_PER_REG);
            ch_intf_mask    = ((uint32_t) 1U << ch_intf_bit_pos);

            /* Enable the channel interrupt factor */
            *g_pwm_diag_prv_pwgcintmsk_regs[index][ch_intf_reg_num] &= ~ch_intf_mask;

            /* Clear the channel interrupt factor flag */
            *g_pwm_diag_prv_pwgcintfc_regs[index][ch_intf_reg_num] |= ch_intf_mask;

            /* Setting PWGC interrupt factors */
            /* Check if this is the first channel of the factor group */
            if (0U == g_common_cfg.ch_group_init_cnt[index][ch_intf_reg_num])
            {
                R_BSP_IrqCfgEnable(p_extend->pwgc_int_irq[index], p_extend->pwgc_int_ipl[index], NULL);
            }

            /* Increase number of channel that use factor <index> */
            g_common_cfg.ch_group_init_cnt[index][ch_intf_reg_num]++;
        }
    }

    /* Increase the number of initialized channel by 1 */
    g_common_cfg.ch_init_cnt_total++;

    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * De-init common configuration for channel.
 *
 * @param[in]     p_cfg     Pointer to configuration structure
 **********************************************************************************************************************/
static void r_pwm_diag_common_channel_deinit (timer_cfg_t const * const p_cfg)
{
    pwm_diag_extended_cfg_t const * p_extend = (pwm_diag_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t channel           = p_cfg->channel;
    uint32_t ch_slpwgc_reg_num = 0U;
    uint32_t ch_slpwgc_bit_pos = 0U;
    uint32_t ch_slpwgc_mask    = 0U;
    uint32_t ch_intf_reg_num   = 0U;
    uint32_t ch_intf_bit_pos   = 0U;
    uint32_t ch_intf_mask      = 0U;

    /* Stop the channel */
    ch_slpwgc_reg_num = channel / PWM_DIAG_PRV_SLPWGC_CH_PER_REG;
    ch_slpwgc_bit_pos = channel % PWM_DIAG_PRV_SLPWGC_CH_PER_REG;
    ch_slpwgc_mask    = ((uint32_t) 1U << ch_slpwgc_bit_pos);
    ch_intf_reg_num   = channel / PWM_DIAG_PRV_PWGCINTF_CH_PER_REG;
    ch_intf_bit_pos   = channel % PWM_DIAG_PRV_PWGCINTF_CH_PER_REG;
    ch_intf_mask      = ((uint32_t) 1U << ch_intf_bit_pos);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Request to stop the channel */
    if (ch_slpwgc_reg_num < PWM_DIAG_PRV_SLPWGC_NUM_OF_REG)
    {
        *g_pwm_diag_prv_slpwgc_regs[ch_slpwgc_reg_num] &= ~ch_slpwgc_mask;
    }

    /* Decrease the number of initialized channel by 1 */
    g_common_cfg.ch_init_cnt_total--;

    pwm_diag_pwgc_intf_cfg_t intf_cfg = (pwm_diag_pwgc_intf_cfg_t) p_extend->pwgc_control.ctrl_b.intf_cfg; /* PRQA S 4342 # Advisory R-10.5 */

    /* Disable PWGC interrupt factor IRQs for each individual channel */
    for (uint32_t index = 0U; index < PWM_DIAG_PWGC_NUM_OF_INTF_UNIT; index++)
    {
        if ((PWM_DIAG_PWGC_INTF_CFG_DISABLED != intf_cfg) && (FSP_INVALID_VECTOR != p_extend->pwgc_int_irq[index]))
        {
            /* Minus channel from interrupt factor pool */
            if (0U != g_common_cfg.ch_group_init_cnt[index][ch_intf_reg_num])
            {
                g_common_cfg.ch_group_init_cnt[index][ch_intf_reg_num]--;
            }

            /* Check if this is the last channel of the factor group */
            if (0U == g_common_cfg.ch_group_init_cnt[index][ch_intf_reg_num])
            {
                R_BSP_IrqDisable(p_extend->pwgc_int_irq[index]);
            }

            /* Disable interrupt factor for channel */
            *g_pwm_diag_prv_pwgcintmsk_regs[index][ch_intf_reg_num] |= ch_intf_mask;

            /* Clear the channel interrupt factor flag */
            *g_pwm_diag_prv_pwgcintfc_regs[index][ch_intf_reg_num] |= ch_intf_mask;
        }
    }

    /* Check if this is the last channel */
    if (0U == g_common_cfg.ch_init_cnt_total)
    {
        /* Disable PWSD queue full interrupt */
        if (BSP_IRQ_DISABLED != p_extend->qwsd_queue_full_ipl)
        {
            R_BSP_IrqDisable(p_extend->qwsd_queue_full_irq);
        }

        /* Stop all clock */
        R_PWBA0->PWBA0TT = ((uint8_t) R_PWBA0_PWBA0TT_TT0_Msk | /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                            (uint8_t) R_PWBA0_PWBA0TT_TT1_Msk |
                            (uint8_t) R_PWBA0_PWBA0TT_TT2_Msk |
                            (uint8_t) R_PWBA0_PWBA0TT_TT3_Msk);

        /* Wait until all PWMCLKm counters are stopped */
        while (0U != R_PWBA0->PWBA0TE) /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Wait until the timer stops */
        }

        /* Disable PWSD operation only after the clock is stopped */
        R_PWSD0->PWSD0CTL &= (uint8_t) ~(R_PWSD0_PWSD0CTL_ARSE_Msk | R_PWSD0_PWSD0CTL_ENBL_Msk); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Reset prescalers */
        for (uint32_t index = 0U; index < PWM_DIAG_PWBA_NUM_OF_PRESCALER; index++)
        {
            *g_pwm_diag_prv_brs_regs[index] = 0U;
        }

        /* Reset periods */
        for (uint32_t index = 0U; index < PWM_DIAG_SLPWGC_NUM_OF_PERIOD; index++)
        {
            *g_pwm_diag_prv_pwgcprd_regs[index] = 0U;
        }

        /* Reset periods selection */
        for (uint32_t index = 0U; index < PWM_DIAG_PRV_PWGCPRDSL_NUM_OF_PERIOD_SEL; index++)
        {
            *g_pwm_diag_prv_pwgcprdsl_regs[index] = 0U;
        }
    }

    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_args     Pointer to arguments on stack
 **********************************************************************************************************************/
static void r_pwm_diag_call_callback (timer_callback_args_t * p_args)
{
    timer_callback_args_t args;

    /* Because PWM-Diag callback function is optional,
     * so check if the callback function is NULL before calling it */
    if (NULL == g_common_cfg.p_callback)
    {
        return;
    }

    /* Store callback arguments in memory provided by user if available. */
    timer_callback_args_t * p_args_memory = g_common_cfg.p_callback_memory;
    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    g_common_cfg.p_callback(p_args_memory);

    if (NULL != g_common_cfg.p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *g_common_cfg.p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Calls per-channel user callback.
 *
 * @param[in]     p_args             Pointer to arguments on stack
 * @param[in]     p_instance_ctrl    Pointer to the channel instance control block
 **********************************************************************************************************************/
static void r_pwm_diag_call_channel_callback (timer_callback_args_t    * p_args,
                                              pwm_diag_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    timer_callback_args_t args;

    if (NULL == p_instance_ctrl->p_callback)
    {
        return;
    }

    /* Store callback arguments in memory provided by user if available. */
    timer_callback_args_t * p_args_memory = p_instance_ctrl->p_callback_memory;
    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    p_instance_ctrl->p_callback(p_args_memory);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Dispatches a PWGC interrupt factor ISR to the correct per-channel user callback.
 *
 * @param[in]  intf_flags   Active (unmasked) interrupt factor bits.
 * @param[in]  ch_base      Channel number corresponding to bit 0 of intf_flags.
 * @param[in]  event        Event type to pass to the user callback.
 **********************************************************************************************************************/
static void r_pwm_diag_dispatch_intf (uint32_t intf_flags, uint32_t ch_base, timer_event_t event)
{
    uint32_t tmp = intf_flags;
    uint32_t bit = 0U;

    while (0U != tmp)
    {
        if (0U != (tmp & 1U))
        {
            uint32_t ch = ch_base + bit;
            if (ch < PWM_DIAG_PRV_PWGC_NUM_OF_CH)
            {
                pwm_diag_instance_ctrl_t * p_instance_ctrl = gp_pwm_diag_ctrls[ch];
                if (NULL != p_instance_ctrl)
                {
                    timer_callback_args_t args;
                    args.event     = event;
                    args.p_context = p_instance_ctrl->p_context;
                    args.channel   = ch;
                    r_pwm_diag_call_channel_callback(&args, p_instance_ctrl);
                }
            }
        }

        tmp >>= 1U;
        bit++;
    }
}

/*******************************************************************************************************************//**
 * Calculates the count clock frequency of PWM-Diag counter in Hz.
 *
 * @param[in]  p_instance_ctrl   Pointer to PWM-Diag instance control block.
 *
 * @return     The clock frequency of PWM-Diag channel counter in Hz.
 **********************************************************************************************************************/
static uint32_t r_pwm_diag_counter_clk_hz_get (pwm_diag_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint32_t clk_p040_clk_hz = 0U;
    uint32_t count_clk_hz    = 0U;
    uint32_t pwmclkm_sel     = (uint32_t) PWM_DIAG_PWGC_COUNT_CLK_PWMCLK0;
    uint32_t pwmclkm_brs     = 0U;

    /* Get the CLK_P040 clock frequency in Hz */
    clk_p040_clk_hz = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_LSB);

    /* Get the PWMCLKm this channel currently uses */
    pwmclkm_sel = p_instance_ctrl->p_pwgc_reg->PWGCnCTL_b.CKS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get the value of PWBAnBRSm register which is configuring for PWMCLKm clock */
    if (pwmclkm_sel < PWM_DIAG_PWBA_NUM_OF_PRESCALER)
    {
        pwmclkm_brs = (uint32_t) *g_pwm_diag_prv_brs_regs[pwmclkm_sel];
    }

    /* Calculate count_clk_hz from CLK_P040 and pwmclkm_brs */
    if (0U == pwmclkm_brs)
    {
        /* When BRS = 0, PWMCLKm clock is PCLK (CLK_P040) */
        count_clk_hz = clk_p040_clk_hz;
    }
    else
    {
        /* When BRS > 0, PWMCLKm = PCLK / (2 * BRS) */
        count_clk_hz = clk_p040_clk_hz / (2U * pwmclkm_brs);
    }

    return count_clk_hz;
}

/*******************************************************************************************************************//**
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 00 ISR (PWGC unit 0 of group 0 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_00_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF00;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK00; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC00 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 0U, TIMER_EVENT_PWGC_INTF_00);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 01 ISR (PWGC unit 0 of group 1 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_01_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF01;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK01; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC01 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 32U, TIMER_EVENT_PWGC_INTF_01);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 02 ISR (PWGC unit 0 of group 2 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_02_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF02;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK02; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC02 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 64U, TIMER_EVENT_PWGC_INTF_02);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 10 ISR (PWGC unit 1 of group 0 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_10_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF10;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK10; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC10 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 0U, TIMER_EVENT_PWGC_INTF_10);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 11 ISR (PWGC unit 1 of group 1 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_11_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF11;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK11; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC11 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 32U, TIMER_EVENT_PWGC_INTF_11);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 12 ISR (PWGC unit 1 of group 2 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_12_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF12;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK12; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC12 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 64U, TIMER_EVENT_PWGC_INTF_12);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 20 ISR (PWGC unit 2 of group 0 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_20_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF20;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK20; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC20 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 0U, TIMER_EVENT_PWGC_INTF_20);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 21 ISR (PWGC unit 2 of group 1 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_21_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF21;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK21; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC21 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 32U, TIMER_EVENT_PWGC_INTF_21);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 22 ISR (PWGC unit 2 of group 2 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_22_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF22;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK22; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC22 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 64U, TIMER_EVENT_PWGC_INTF_22);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 30 ISR (PWGC unit 3 of group 0 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_30_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF30;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK30; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC30 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 0U, TIMER_EVENT_PWGC_INTF_30);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 31 ISR (PWGC unit 3 of group 1 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_31_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF31;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK31; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC31 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 32U, TIMER_EVENT_PWGC_INTF_31);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSC Interrupt factor 32 ISR (PWGC unit 3 of group 2 interrupt).
 *
 * Saves context if RTOS is used, clears interrupt flags, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwgc_intf_32_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get the interrupts activated */
    uint32_t intf_val   = R_PWGCINTF->PWGCINTF32;   /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t mask_val   = R_PWGCINTF->PWGCINTMSK32; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t intf_flags = intf_val & ~mask_val;

    /* Clear the interrupts flags */
    R_PWGCINTF->PWGCINTFC32 = intf_flags;           /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Dispatch the interrupt to the per-channel callback */
    r_pwm_diag_dispatch_intf(intf_flags, 64U, TIMER_EVENT_PWGC_INTF_32);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * PWSD queue full isr.
 *
 * Saves context if RTOS is used, clears interrupts, calls user callback, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void pwm_diag_pwsd_queue_full_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* PWSD queue full interrupt is edge interrupt so clear
     * the interrupt flag at beginning of ISR.
     */
    R_BSP_IrqStatusClear(irq);

    /* Read all trigger queue entries before clearing status. Each byte holds the PWGC channel
     * number (0-95) that generated the A/D trigger:
     *   capture[7:0]  = PWSD0QUE0, capture[15:8]  = PWSD0QUE1,
     *   capture[23:16] = PWSD0QUE2, capture[31:24] = PWSD0QUE3,
     *   capture[39:32] = PWSD0QUE4, capture[47:40] = PWSD0QUE5,
     *   capture[55:48] = PWSD0QUE6, capture[63:56] = PWSD0QUE7.
     */
    uint64_t capture;
    capture  = (uint64_t) R_PWSD0->PWSD0QUE0;                                              /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE1 << 8U;                                        /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE2 << 16U;                                       /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE3 << 24U;                                       /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE4 << 32U;                                       /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE5 << 40U;                                       /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE6 << 48U;                                       /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    capture |= (uint64_t) R_PWSD0->PWSD0QUE7 << 56U;                                       /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear QNE and QFL status flags in PWSD0STR */
    R_PWSD0->PWSD0STC = (uint8_t) (R_PWSD0_PWSD0STC_CLFL_Msk | R_PWSD0_PWSD0STC_CLNE_Msk); /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    timer_callback_args_t args;
    args.event     = TIMER_EVENT_PWSD_QUEUE_FULL;
    args.p_context = g_common_cfg.p_context;
    args.channel   = PWM_DIAG_CHANNEL_NOT_APPLICABLE;
    args.capture   = capture;

    /* Call user callback to notify PWSD queue full has happened */
    r_pwm_diag_call_callback(&args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
