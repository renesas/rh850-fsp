/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timera.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "r_atu.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUA" in ASCII, used to determine if channel is open. */
#define ATU_TIMERA_OPEN               (0x41545541U)
#define ATUENR_TAE_Pos                (1UL)         /* TAE (Bit 1) */
#define ATU_TIMERA_INITIAL_CNT_VAL    (0x00000000U) /* Initial counter value */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timera_common_open(atu_timera_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static void r_atu_timera_hardware_initialize(atu_timera_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg);
static void r_atu_timera_noise_cancellation_initialize(atu_timera_instance_ctrl_t * const p_instance_ctrl,
                                                       timer_cfg_t const * const          p_cfg);
static void r_atu_timera_noise_operation_clock_set(atu_timera_instance_ctrl_t * const      p_instance_ctrl,
                                                   atu_timera_extended_cfg_t const * const p_extend);
static void r_atu_timera_noise_mode_set(atu_timera_instance_ctrl_t * const      p_instance_ctrl,
                                        atu_timera_extended_cfg_t const * const p_extend);
static void r_atu_timera_event_output_initialize(atu_timera_instance_ctrl_t * const      p_instance_ctrl,
                                                 atu_timera_extended_cfg_t const * const p_extend);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timera_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer A implementation of timer interface. */
const timer_api_t g_timer_on_atu_timera =   /* PRQA S 1533 # Advisory R-8.9 */
{
    .open        = R_ATU_TIMERA_Open,       /* PRQA S 3635 # Advisory R-17.12 */
    .start       = R_ATU_TIMERA_Start,      /* PRQA S 3635 # Advisory R-17.12 */
    .stop        = R_ATU_TIMERA_Stop,       /* PRQA S 3635 # Advisory R-17.12 */
    .enable      = R_ATU_TIMERA_Enable,     /* PRQA S 3635 # Advisory R-17.12 */
    .disable     = R_ATU_TIMERA_Disable,    /* PRQA S 3635 # Advisory R-17.12 */
    .reset       = R_ATU_TIMERA_Reset,      /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet     = R_ATU_TIMERA_InfoGet,    /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = R_ATU_TIMERA_StatusGet,  /* PRQA S 3635 # Advisory R-17.12 */
    .close       = R_ATU_TIMERA_Close,      /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = R_ATU_TIMERA_CallbackSet /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU Timer A implementation of the general timer can accept a atu_timera_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initializes control structure. */
    r_atu_timera_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU Timer A. */
    r_atu_timera_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = ATU_TIMERA_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note Timer A stop control affects the shared Timer A free-running counter (TCNTA).
 *       Stopping this instance stops the shared counter for all Timer A channels.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Stop (timer_ctrl_t * const p_ctrl)                                 /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Stop Timer A operation. */
    p_reg_common->ATUENR &= ~(1U << ATUENR_TAE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note Timer A start control affects the shared Timer A free-running counter (TCNTA).
 *       If multiple Timer A channels are used, starting this instance starts the shared counter.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Start (timer_ctrl_t * const p_ctrl)                                /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Start Timer A operation. */
    p_reg_common->ATUENR |= (1U << ATUENR_TAE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets the shared Timer A free-running counter.
 *
 * @note Timer A reset control affects the shared Timer A free-running counter (TCNTA).
 *       Resetting this instance resets the counter used by all Timer A subblocks.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Reset (timer_ctrl_t * const p_ctrl)                                /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Assign initial counter value to TCNTA register. */
    p_instance_ctrl->p_reg->TCNTA = ATU_TIMERA_INITIAL_CNT_VAL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERA_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERA_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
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
fsp_err_t R_ATU_TIMERA_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timera_instance_ctrl_t * p_ctrl = (atu_timera_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_callback);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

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
fsp_err_t R_ATU_TIMERA_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;    /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    /* Save pointer to extended configuration structure. */
    atu_timera_extended_cfg_t const * p_extend =
        (atu_timera_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint16_t pclk_divisor    = 0U;
    uint32_t pclk_freq_hz    = ATU_TIMERA_CFG_CLOCK;
    uint32_t clock_frequency = 0U;

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    switch (p_extend->operation_clk)
    {
        case ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_1:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_2:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_3:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_4:
        case ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_5:
        {
            /*
             * Clock bus 4 and clock bus 5 may be sourced from external or module-generated
             * clocks. Their effective frequency cannot be calculated from the ATU prescaler
             * registers in this driver.
             */
            clock_frequency = 0U;
            break;
        }

        /* Case of ATU_TIMERA_OPERATION_CLOCK_BUS_LINE_0. */
        default:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }
    }

    /* Store clock frequency. */
    p_info->clock_frequency = clock_frequency;

    /* Timer A uses a free-running counter, so period is not applicable. */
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
fsp_err_t R_ATU_TIMERA_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON; /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Get counter state. */
    p_status->state = (((p_reg_common->ATUENR & (1U << ATUENR_TAE_Pos)) > /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        0U) ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);

    FSP_CRITICAL_SECTION_EXIT;

    /* Get counter value. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->TCNTA; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the Timer A instance and clears settings for the configured subblock.
 *
 * @note Timer A uses a shared free-running counter (TCNTA). Closing one Timer A instance
 *       does not stop or reset the shared counter because other Timer A subblocks may
 *       still be in use. Call @ref timer_api_t::stop explicitly when the shared Timer A
 *       counter should be stopped.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timera_extended_cfg_t const * p_extend = (atu_timera_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t  subblock    = (uint8_t) p_extend->subblock;
    uint16_t tior1a_mask = (uint16_t) ((uint16_t) 0x3U << ((uint32_t) subblock * 2U));
    uint32_t ncea_mask   = (uint32_t) (1UL << (uint32_t) (R_ATU_TIMER_A_TIOR2A_NCEA_Pos + subblock));
    uint32_t ncka_mask   = (uint32_t) (1UL << (uint32_t) (R_ATU_TIMER_A_TIOR2A_NCKA_Pos + subblock));
    uint32_t nckga_mask  = (uint32_t) (1UL << (uint32_t) (R_ATU_TIMER_A_TIOR2A_NCKGA_Pos + subblock));
    uint8_t  channel_bit = (uint8_t) (1U << (uint32_t) subblock);

    /* Clear this subblock's IOAx field in TIOR1A. */
    p_instance_ctrl->p_reg->TIOR1A =                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     (uint16_t) (p_instance_ctrl->p_reg->TIOR1A & (uint16_t) ~tior1a_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear this subblock's noise canceler settings in TIOR2A. */
    p_instance_ctrl->p_reg->TIOR2A &= ~(ncea_mask | ncka_mask | nckga_mask);                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear this subblock's noise cancellation mode bits. */
    p_instance_ctrl->p_reg->NCMCR1A =                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                      (uint8_t) (p_instance_ctrl->p_reg->NCMCR1A & (uint8_t) ~channel_bit); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->NCMCR2A =                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                      (uint8_t) (p_instance_ctrl->p_reg->NCMCR2A & (uint8_t) ~channel_bit); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear this subblock's noise canceler register and counter. */
    p_instance_ctrl->p_reg->SB[subblock].NCRA  = 0U;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->SB[subblock].NCNTA = 0U;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable input capture interrupt for this subblock only. */
    p_instance_ctrl->p_reg->TIERA =                                                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    (uint16_t) ((uint16_t) p_instance_ctrl->p_reg->TIERA &                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                (uint16_t) ~(uint16_t) channel_bit);

    /* Clear pending input capture status flag for this subblock. */
    p_instance_ctrl->p_reg->TSCRA = channel_bit;                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable interrupts. */
    if (p_instance_ctrl->p_cfg->cycle_end_irq >= (IRQn_Type) 0)                                             /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
    }

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Read current channel input level from TILRA.
 *
 * @retval FSP_SUCCESS                   Current input level read successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERA_PinLevelGet (timer_ctrl_t * const p_ctrl, atu_io_level_t * const p_pin_value) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    atu_timera_instance_ctrl_t * p_instance_ctrl = (atu_timera_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_pin_value);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timera_extended_cfg_t const * p_extend = (atu_timera_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;
    uint8_t tilra    = p_instance_ctrl->p_reg->TILRA;                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t bit      = (uint8_t) ((tilra >> subblock) & (uint8_t) 0x01U);

    *p_pin_value = (0U == bit) ? ATU_IO_LEVEL_LOW : ATU_IO_LEVEL_HIGH;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU_TIMERA)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timera_common_open (atu_timera_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    uint32_t base_address;
    base_address = (uint32_t) R_ATU_TIMER_A;                      /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */

    /* Set base address of ATU Timer A module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_A_Type *) base_address; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU Timer A.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timera_hardware_initialize (atu_timera_instance_ctrl_t * const p_instance_ctrl,
                                              timer_cfg_t const * const          p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timera_extended_cfg_t const * p_extend = (atu_timera_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;                            /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    uint8_t subblock = p_extend->subblock;

    /* Set type of valid edge detection for input signal. */
    uint16_t tior1a_mask  = (uint16_t) ((uint16_t) 0x3U << ((uint16_t) subblock * 2U));
    uint16_t tior1a_value = (uint16_t) ((uint16_t) p_extend->edge_type << ((uint16_t) subblock * 2U));

    /* Clear only this subblock's IOAx field before setting the new edge type. */
    p_instance_ctrl->p_reg->TIOR1A =                                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     (uint16_t) ((p_instance_ctrl->p_reg->TIOR1A & (uint16_t) ~tior1a_mask) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 tior1a_value);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /*
     * CKSELA is shared by all Timer A subblocks. The MDF constrains all Timer A
     * stacks to use the same operation clock. Only write CKSELA while Timer A is stopped.
     */
    if (0U == (p_reg_common->ATUENR & (1U << ATUENR_TAE_Pos)))             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->TCR1A = (uint8_t) p_extend->operation_clk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Configure noise cancellation. */
    r_atu_timera_noise_cancellation_initialize(p_instance_ctrl, p_cfg);

    /* Configure Timer A event outputs. */
    r_atu_timera_event_output_initialize(p_instance_ctrl, p_extend);

    /* Configure ICRA2x capture source (Timer D counter selection). */
    p_instance_ctrl->p_reg->TCR5A = (uint8_t) p_extend->icra2_capture_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint16_t int_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) subblock);

    /* Clear pending input capture status flag for this subblock before enabling interrupt. */
    p_instance_ctrl->p_reg->TSCRA = int_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0U != p_extend->overflow_isr_enable)
    {
        int_mask |= (uint16_t) ((uint16_t) 1U << (uint16_t) R_ATU_TIMER_A_TIERA_OVEA_Pos);
    }

    if (0U == p_extend->input_capture_isr_enable)
    {
        int_mask &= ~((uint16_t) ((uint16_t) 1U << (uint16_t) subblock));
    }

    /* Enable/disable input capture interrupt for this Timer A subblock only. */
    if (0U != int_mask)
    {
        p_instance_ctrl->p_reg->TIERA |= int_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_reg->TIERA &=           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                         ~((uint16_t) (((uint16_t) 1U << (uint16_t) subblock) |
                                                       ((uint16_t) 1U << (uint16_t) R_ATU_TIMER_A_TIERA_OVEA_Pos)));
    }
}

/*******************************************************************************************************************//**
 * Performs noise cancellation initialization of the ATU Timer A.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timera_noise_cancellation_initialize (atu_timera_instance_ctrl_t * const p_instance_ctrl,
                                                        timer_cfg_t const * const          p_cfg)
{
    atu_timera_extended_cfg_t const * p_extend = (atu_timera_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    /* Select noise canceler counter clock source. */
    r_atu_timera_noise_operation_clock_set(p_instance_ctrl, p_extend);

    /* Configure noise cancellation mode for this Timer A channel. */
    r_atu_timera_noise_mode_set(p_instance_ctrl, p_extend);

    /* Set the noise canceling period value. */
    p_instance_ctrl->p_reg->SB[subblock].NCRA = (uint16_t) p_extend->noise_period_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable noise canceler for this Timer A channel. */
    if (ATU_TIMERA_NOISE_ENABLED == p_extend->noise_enable)
    {
        p_instance_ctrl->p_reg->TIOR2A |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                          (uint32_t) (1UL << (R_ATU_TIMER_A_TIOR2A_NCEA_Pos + subblock));
    }
    else
    {
        p_instance_ctrl->p_reg->TIOR2A &= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                          (uint32_t) ~(1UL << (R_ATU_TIMER_A_TIOR2A_NCEA_Pos + subblock));
    }
}

/*******************************************************************************************************************//**
 * Selects the noise canceler counter clock source for Timer A.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to extended configuration.
 **********************************************************************************************************************/
static void r_atu_timera_noise_operation_clock_set (atu_timera_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                    atu_timera_extended_cfg_t const * const p_extend)
{
    uint8_t  subblock   = p_extend->subblock;
    uint32_t ncka_mask  = (uint32_t) (1UL << (R_ATU_TIMER_A_TIOR2A_NCKA_Pos + subblock));
    uint32_t nckga_mask = (uint32_t) (1UL << (R_ATU_TIMER_A_TIOR2A_NCKGA_Pos + subblock));

    switch (p_extend->noise_operation_clk)
    {
        case ATU_TIMERA_NOISE_OPERATION_CLOCK_NOISE_COUNT:
        {
            /*
             * NCKGAx = 0, NCKAx = 0
             * NCNTAx uses noise canceler count clock selected by NCMR.NCCSEL.
             */
            p_instance_ctrl->p_reg->TIOR2A &= ~nckga_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_reg->TIOR2A &= ~ncka_mask;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERA_NOISE_OPERATION_CLOCK_BUS_LINE_5:
        {
            /*
             * NCKGAx = 0, NCKAx = 1
             * NCNTAx uses clock-bus line 5.
             */
            p_instance_ctrl->p_reg->TIOR2A &= ~nckga_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_reg->TIOR2A |= ncka_mask;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERA_NOISE_OPERATION_CLOCK_AGCK1:
        {
            /*
             * NCKGAx = 1
             * NCNTAx uses AGCK1.
             * NCKAx is cleared for deterministic configuration.
             */
            p_instance_ctrl->p_reg->TIOR2A |= nckga_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_reg->TIOR2A &= ~ncka_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Do nothing. */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Configures the noise cancellation mode for Timer A.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to extended configuration.
 **********************************************************************************************************************/
static void r_atu_timera_noise_mode_set (atu_timera_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                         atu_timera_extended_cfg_t const * const p_extend)
{
    uint8_t  subblock    = p_extend->subblock;
    uint16_t channel_bit = (uint16_t) ((uint16_t) 1U << (uint16_t) subblock);

    if (ATU_TIMERA_NOISE_MODE_PREMATURE_TRANSITION == p_extend->noise_mode)
    {
        /*
         * NCM1Ax = 0
         * Premature-transition cancellation mode.
         */
        p_instance_ctrl->p_reg->NCMCR1A &= (uint8_t) ~channel_bit; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->NCMCR2A &= (uint8_t) ~channel_bit; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (ATU_TIMERA_NOISE_MODE_MINIMUM_TIME_AT_LEVEL == p_extend->noise_mode)
    {
        /*
         * NCM1Ax = 1, NCM2Ax = 0
         * Minimum time-at-level cancellation mode.
         */
        p_instance_ctrl->p_reg->NCMCR1A |= (uint8_t) channel_bit;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->NCMCR2A &= (uint8_t) ~channel_bit; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /*
         * NCM1Ax = 1, NCM2Ax = 1
         * Level accumulation cancellation mode.
         */
        p_instance_ctrl->p_reg->NCMCR1A |= (uint8_t) channel_bit; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->NCMCR2A |= (uint8_t) channel_bit; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Configures Timer A event output selection.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to extended configuration.
 **********************************************************************************************************************/
static void r_atu_timera_event_output_initialize (atu_timera_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                  atu_timera_extended_cfg_t const * const p_extend)
{
    /*
     * Use extension selection for all Timer A event output configurations.
     * A channel mask of 0 disables the corresponding event output.
     */
    p_instance_ctrl->p_reg->TCR2A =                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    (uint16_t) (R_ATU_TIMER_A_TCR2A_EVOSELE1E_Msk |
                                                p_extend->event_output_1_0_channel_mask);

    p_instance_ctrl->p_reg->TCR2AS1 = p_extend->event_output_1_1_channel_mask;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->TCR2AS2 = p_extend->event_output_1_2_channel_mask;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->TCR3A =                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    (uint16_t) (R_ATU_TIMER_A_TCR3A_EVOSELE2AE_Msk |
                                                p_extend->event_output_2a_channel_mask);

    p_instance_ctrl->p_reg->TCR4A =                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                    (uint16_t) (R_ATU_TIMER_A_TCR4A_EVOSELE2BE_Msk |
                                                p_extend->event_output_2b_channel_mask);
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATU Timer A instance control block.
 * @param[in]     event      Event code.
 * @param[in]     capture    Event capture counts (if applicable).
 **********************************************************************************************************************/
static void r_atu_timera_call_callback (atu_timera_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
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
 * Interrupt service routines.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timera_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    atu_timera_instance_ctrl_t * p_instance_ctrl =
        (atu_timera_instance_ctrl_t *) R_FSP_IsrContextGet(irq);              /* PRQA S 0316 # Advisory R-11.5 */

    /* Save pointer to extended configuration structure. */
    atu_timera_extended_cfg_t const * p_extend =
        (atu_timera_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t const channel = p_extend->subblock;

    uint16_t const icfa_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) channel);

    /* Snapshot status flags before clearing. */
    uint16_t const status_snapshot = p_instance_ctrl->p_reg->TSRA; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    bool const icfa_pending = (0U != (status_snapshot & icfa_mask));

    uint32_t      capture           = 0U;
    timer_event_t event             = TIMER_EVENT_INPUT_CAPTURE;
    bool          callback_required = false;

    /*
     * ICFAx is the Timer A per-channel interrupt source.
     * Read capture data before clearing ICFAx.
     */
    if (icfa_pending)
    {
        capture           = p_instance_ctrl->p_reg->SB[channel].ICRA; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        callback_required = true;

        /* Clear only ICFAx for this channel. */
        p_instance_ctrl->p_reg->TSCRA = icfa_mask;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Invoke callback only when the configured channel has a pending input capture event. */
    if ((callback_required) && (NULL != p_instance_ctrl->p_callback))
    {
        r_atu_timera_call_callback(p_instance_ctrl, event, capture);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
