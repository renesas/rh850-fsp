/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timere.h"              /* PRQA S 0380 # DP_MSR_R-1.1_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUE" in ASCII, used to determine if channel is open. */
#define ATU_TIMERE_OPEN               (0x41545545UL)
#define ATUENR_TEE_Pos                (5UL)          /*!< TEE (Bit 5)  */
#define ATU_TIMERE_TCRE_PSCSEL_Pos    (7UL)          /*!< PSCSEL (Bit 7)  */
#define ATU_TIMERE_INITIAL_CNT_VAL    (0x00000100UL) /*!< Initial counter value  */
#define ATU_TIMERE_CYCLE_MIN          (0x000001UL)   /*!< Minimum cycle value  */
#define ATU_TIMERE_CYCLE_MAX          (0xFFFFFFUL)   /*!< Maximum cycle value */
#define ATU_TIMERE_DUTY_MAX           (0xFFFFFFUL)   /*!< Maximum duty value */
#define ATU_TIMERE_CRLDE_CRLDE_Pos    (8UL)          /*!< CRLDE (Bit 8)  */
#define ATU_TIMERE_CYLRE_CYLRE_Pos    (8UL)          /*!< CYLRE (Bit 8)  */
#define ATU_TIMERE_DRLDE_DRLDE_Pos    (8UL)          /*!< DRLDE (Bit 8)  */
#define ATU_TIMERE_DTRE_DTRE_Pos      (8UL)          /*!< DTRE (Bit 8)  */
#define ATU_TIMERE_TSRE_OVFE_Pos      (4UL)          /*!< OVFE (Bit 4)  */
#define ATU_TIMERE_TSRE_DMFE_Pos      (8UL)          /*!< DMFE (Bit 8)  */
#define ATU_TIMERE_TIERE_DMEE_Pos     (8UL)          /*!< DMEE (Bit 8)  */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timere_common_open(atu_timere_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static void r_atu_timere_hardware_initialize(atu_timere_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg);
static void r_atu_timere_output_shutoff_configure(atu_timere_instance_ctrl_t * const      p_instance_ctrl,
                                                  atu_timere_extended_cfg_t const * const p_extend);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timere_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer E implementation of timer interface. */
const timer_api_t g_timer_on_atu_timere =      /* PRQA S 1502 # Advisory R-2.8 */
{
    .open         = R_ATU_TIMERE_Open,         /* PRQA S 3635 # Advisory R-17.2 */
    .start        = R_ATU_TIMERE_Start,        /* PRQA S 3635 # Advisory R-17.2 */
    .stop         = R_ATU_TIMERE_Stop,         /* PRQA S 3635 # Advisory R-17.2 */
    .enable       = R_ATU_TIMERE_Enable,       /* PRQA S 3635 # Advisory R-17.2 */
    .disable      = R_ATU_TIMERE_Disable,      /* PRQA S 3635 # Advisory R-17.2 */
    .reset        = R_ATU_TIMERE_Reset,        /* PRQA S 3635 # Advisory R-17.2 */
    .dutyCycleSet = R_ATU_TIMERE_DutyCycleSet, /* PRQA S 3635 # Advisory R-17.2 */
    .periodSet    = R_ATU_TIMERE_PeriodSet,    /* PRQA S 3635 # Advisory R-17.2 */
    .infoGet      = R_ATU_TIMERE_InfoGet,      /* PRQA S 3635 # Advisory R-17.2 */
    .statusGet    = R_ATU_TIMERE_StatusGet,    /* PRQA S 3635 # Advisory R-17.2 */
    .close        = R_ATU_TIMERE_Close,        /* PRQA S 3635 # Advisory R-17.2 */
    .callbackSet  = R_ATU_TIMERE_CallbackSet   /* PRQA S 3635 # Advisory R-17.2 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU Timer E implementation of the general timer can accept a atu_te_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 * @retval FSP_ERR_UNSUPPORTED           Output shutoff is enabled on an unsupported subblock.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Rule-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);

    atu_timere_extended_cfg_t const * p_extend = (atu_timere_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((ATU_TIMERE_OUTPUT_SHUTOFF_DISABLE == p_extend->output_shutoff) ||
                     (p_extend->subblock <= 5U),
                     FSP_ERR_UNSUPPORTED);
#endif

    /* Initializes control structure. */
    r_atu_timere_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU Timer E. */
    r_atu_timere_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }

    p_instance_ctrl->open = ATU_TIMERE_OPEN; /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Stops the configured Timer E channel.
 *
 * @note This function clears SSTRExy for the configured channel. TSTRE.STREx is cleared only when no channel
 *       in the subblock remains selected.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Stop (timer_ctrl_t * const p_ctrl)                                 /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    /* Initialize control structure. */
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint16_t subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);
    uint8_t  channel_mask  = (uint8_t) ((uint8_t) 1U << p_instance_ctrl->p_cfg->channel);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Stop only the configured channel. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop the subblock gate only when no channel in this subblock is running. */
    if (0U == (p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE & 0x0FU))        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->TSTRE &= (uint16_t) ~subblock_mask;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts the configured Timer E channel by setting SSTRExy. If the subblock is already running, this channel starts
 * independently.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Start (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    /* Initialize control structure. */
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint16_t subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);
    uint8_t  channel_mask  = (uint8_t) ((uint8_t) 1U << p_instance_ctrl->p_cfg->channel);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Start only the configured channel. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE |= channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable the configured subblock gate. */
    p_instance_ctrl->p_reg->TSTRE |= subblock_mask;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets the counter value for the configured Timer E channel.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Reset (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    /* Assign initial counter value to TCNTExy register. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].TCNTE =             /* PRQA S 0662, 1257 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
                                                                                               ATU_TIMERE_INITIAL_CNT_VAL;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERE_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERE_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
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
fsp_err_t R_ATU_TIMERE_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Rule-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timere_instance_ctrl_t * p_ctrl = (atu_timere_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(p_callback);            /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the PWM period value.
 *
 * If the reload function is enabled, the new value is written to the cycle reload register and takes effect
 * in the next PWM cycle. Otherwise, the value is written directly to the cycle-setting register.
 *
 * @note If the timer is running and the reload function is disabled, rewriting CYLRExy may cause unwanted PWM output.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] period                    Period value to set in counts.
 *
 * @retval FSP_SUCCESS                  Period value written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT     The period value is out of range.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period)     /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((period >= ATU_TIMERE_CYCLE_MIN) && (period <= ATU_TIMERE_CYCLE_MAX), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    if (ATU_TIMERE_RELOAD_FUNCTION_ENABLE == p_extend->reload_function)
    {
        /* Cycle Reload Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CRLDE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (period <<
                                                                                                               ATU_TIMERE_CRLDE_CRLDE_Pos);
    }
    else
    {
        /* Cycle-Setting Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CYLRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (period <<
                                                                                                               ATU_TIMERE_CYLRE_CYLRE_Pos);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the PWM duty cycle value.
 *
 * If the reload function is enabled, the new value is written to the duty reload register and takes effect
 * in the next PWM cycle. Otherwise, the value is written directly to the duty-setting register.
 *
 * @note If the timer is running and the reload function is disabled, rewriting DTRExy may cause duty match to be
 *       missed, resulting in unwanted PWM waveforms.
 *
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] duty_cycle_counts         Duty cycle value to set in counts.
 * @param[in] pin                       Unused in this implementation.
 *
 * @retval FSP_SUCCESS                  Duty cycle value written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT     The duty cycle value is out of range.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(pin);

    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl;                               /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(duty_cycle_counts <= ATU_TIMERE_DUTY_MAX, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    if (ATU_TIMERE_RELOAD_FUNCTION_ENABLE == p_extend->reload_function)
    {
        /* Duty Reload Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DRLDE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (
            duty_cycle_counts << ATU_TIMERE_DRLDE_DRLDE_Pos);
    }
    else
    {
        /* Duty Cycle Setting Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DTRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                  (uint32_t) (
            duty_cycle_counts << ATU_TIMERE_DTRE_DTRE_Pos);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get timer information and store it in provided pointer p_info.
 *
 * @note When clock bus 4 or clock bus 5 is selected, clock_frequency is returned as 0.
 *       These clock buses can be sourced from external or module-generated clocks, so their
 *       effective frequency cannot be calculated from the ATU prescaler registers by this driver.
 *
 * @note period_counts is the current active cycle period of the configured channel, read from CYLRExy.
 *       If the reload function is enabled and a new period has been written to CRLDExy, period_counts
 *       reflects the value after it has been transferred to CYLRExy at cycle match.
 *
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                   Period, count direction, frequency written to caller's structure successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_info or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;                                 /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    atu_timere_extended_cfg_t * p_extend =                                                                 /* PRQA S 3678 # Advisory R-8.13 */
                                           (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint16_t pclk_divisor    = 0U;
    uint32_t pclk_freq_hz    = ATU_TIMERE_CFG_CLOCK;
    uint32_t clock_frequency = 0U;

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    switch (p_extend->operation_clk)
    {
        case ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_1:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_2:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_3:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_4:
        case ATU_TIMERE_OPERATION_CLOCK_BUS_LINE_5:
        {
            /*
             * Clock bus 4 and clock bus 5 may be sourced from external or module-generated
             * clocks. Their effective frequency cannot be calculated from the ATU prescaler
             * registers in this driver.
             */
            clock_frequency = 0U;
            break;
        }

        default:
        {
            pclk_divisor    = (uint16_t) p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }
    }

    /* Store clock frequency. */
    p_info->clock_frequency = clock_frequency;

    /* Store period counts. */
    p_info->period_counts =
        (uint32_t) (p_instance_ctrl->p_reg->SB[p_extend->subblock].
                    C2[p_instance_ctrl->p_cfg->channel].CYLRE >> ATU_TIMERE_CYLRE_CYLRE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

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
fsp_err_t R_ATU_TIMERE_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 1505, 3673 # Rule-8.13, Rule-8.7 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;                                 /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint16_t const subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);
    uint8_t const  channel_mask  = (uint8_t) ((uint8_t) 1U << p_instance_ctrl->p_cfg->channel);

    p_status->state =
        (((p_reg_common->ATUENR & (1U << ATUENR_TEE_Pos)) > 0U) &&                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
         ((p_instance_ctrl->p_reg->TSTRE & subblock_mask) > 0U) &&                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
         ((p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE & channel_mask) > 0U)) ? /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        TIMER_STATE_COUNTING : TIMER_STATE_STOPPED;

    /* Get counter value. */
    p_status->counter =
        (uint32_t) p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].TCNTE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the configured Timer E channel.
 *
 * @note This function stops only the configured channel and clears per-channel settings where possible.
 *       Shared subblock settings such as PSCRE, TCRE, and SBRLENE are preserved.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Successful close.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Rule-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint16_t const subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);
    uint8_t const  channel_mask  = (uint8_t) ((uint8_t) 1U << p_instance_ctrl->p_cfg->channel);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Stop only the configured channel. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop the subblock gate only when no channel in this subblock is running. */
    if (0U == (p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE & 0x0FU))        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->TSTRE &= (uint16_t) ~subblock_mask;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Assign initial counter value to TCNTExy register. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].TCNTE =                  /* PRQA S 0662, 1257 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
                                                                                               ATU_TIMERE_INITIAL_CNT_VAL;

    /* Prescaler Channel Registers Exy. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C1[p_instance_ctrl->p_cfg->channel].PSCCRE = (uint8_t) (0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reload Control Registers Ex. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].RLDCRE &= (uint8_t) ~channel_mask;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0U == (p_instance_ctrl->p_reg->SB[p_extend->subblock].RLDCRE & 0x0FU))                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->SBRLENE &= (uint16_t) ~subblock_mask;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Output Shutoff Control Register Ex. */
    if (p_extend->subblock <= 5U)
    {
        uint8_t const channel = p_instance_ctrl->p_cfg->channel;

        uint16_t const poe_channel_mask =
            (uint16_t) (R_ATU_TIMER_E_SB_POECRE_POEENx0_Msk << channel);

        uint8_t const shutoff_level_mask =
            (uint8_t) (R_ATU_TIMER_E_SB_SOLVLE_PWMSLVx0_Msk << channel);

        uint16_t const poecre_data_mask =
            (uint16_t) (R_ATU_TIMER_E_SB_POECRE_POEENx0_Msk |
                        R_ATU_TIMER_E_SB_POECRE_POEENx1_Msk |
                        R_ATU_TIMER_E_SB_POECRE_POEENx2_Msk |
                        R_ATU_TIMER_E_SB_POECRE_POEENx3_Msk |
                        R_ATU_TIMER_E_SB_POECRE_POEPOLx_Msk);

        uint16_t const poecr_key =
            (uint16_t) (((uint16_t) 0x9CU << R_ATU_TIMER_E_SB_POECRE_POECRKEY_Pos) &
                        R_ATU_TIMER_E_SB_POECRE_POECRKEY_Msk);

        /*
         * Clear only POEENxy of the configured channel.
         * Preserve POEPOLx and POEEN bits of other channels in the same subblock.
         */
        FSP_CRITICAL_SECTION_ENTER;
        uint16_t poecre_data =
            (uint16_t) (p_instance_ctrl->p_reg->SB[p_extend->subblock].POECRE & poecre_data_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        poecre_data &= (uint16_t) ~poe_channel_mask;

        p_instance_ctrl->p_reg->SB[p_extend->subblock].POECRE =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint16_t) (poecr_key | poecre_data);

        /*
         * Clear only PWMSLVxy of the configured channel.
         * Preserve shutoff output level of other channels.
         */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].SOLVLE =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) (p_instance_ctrl->p_reg->SB[p_extend->subblock
                                                                           ].SOLVLE &              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           (uint8_t) ~shutoff_level_mask);
        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Timer Output Control Registers Ex. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].TOCRE &= (uint8_t) ~channel_mask;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Forced Compare Match Trigger Registers Ex. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].FCTRGE = (0U);                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Cycle Reload Registers Exy. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CRLDE = (0xFFFFFF00U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Duty Reload Registers Exy. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DRLDE = (0xFFFFFF00U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Cycle-Setting Registers Exy. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CYLRE = (0xFFFFFF00U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Duty Cycle Setting Registers Exy. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DTRE = (0xFFFFFF00U);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Timer Interrupt Enable Registers Ex. */
    uint16_t const interrupt_mask =
        (uint16_t) ((R_ATU_TIMER_E_SB_TIERE_CMEEx0_Msk << p_instance_ctrl->p_cfg->channel) |
                    (R_ATU_TIMER_E_SB_TIERE_DMEEx0_Msk << p_instance_ctrl->p_cfg->channel));

    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].TIERE &= (uint16_t) ~interrupt_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Disable interrupts. */
    if (p_instance_ctrl->p_cfg->cycle_end_irq >= (IRQn_Type) 0)                         /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
    }

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Starts multiple Timer E channels in the configured subblock synchronously.
 *
 * This function preselects channels by SSTREx and starts the subblock by TSTRE.STREx.
 *
 * @param[in] p_ctrl        Pointer to Timer E control block. The subblock is taken from this instance.
 * @param[in] channel_mask  Channel selection mask in the subblock:
 *                          bit0 = channel 0, bit1 = channel 1, bit2 = channel 2, bit3 = channel 3.
 *                          For example, 0x03 starts channels 0 and 1.
 *
 * @note This API requires the subblock gate TSTRE.STREx to be stopped before start.
 * @note All channels selected by channel_mask must be configured before this API is called.
 *
 * @retval FSP_SUCCESS              Channels were started synchronously.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT channel_mask does not select any channel.
 * @retval FSP_ERR_IN_USE           The subblock is already running.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_SynchronousStart (timer_ctrl_t * const p_ctrl, uint8_t const channel_mask) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(0U != (channel_mask & 0x0FU), FSP_ERR_INVALID_ARGUMENT);
#endif

    atu_timere_extended_cfg_t * p_extend =                                                                 /* PRQA S 3678 # Advisory R-8.13 */
                                           (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint16_t const subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    if (0U != (p_instance_ctrl->p_reg->TSTRE & subblock_mask)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        FSP_CRITICAL_SECTION_EXIT;

        return FSP_ERR_IN_USE;
    }
#endif

    /* Preselect channels while the subblock is stopped. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE = (uint8_t) (channel_mask & 0x0FU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Start all selected channels in the subblock synchronously. */
    p_instance_ctrl->p_reg->TSTRE |= subblock_mask;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops all Timer E channels in the configured subblock synchronously.
 *
 * This function clears TSTRE.STREx. SSTREx channel selection bits are retained.
 *
 * @param[in] p_ctrl    Pointer to Timer E control block. The subblock is taken from this instance.
 *
 * @note This API stops all channels in the configured subblock.
 *
 * @retval FSP_SUCCESS       Subblock was stopped synchronously.
 * @retval FSP_ERR_ASSERTION p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN  The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_SynchronousStop (timer_ctrl_t * const p_ctrl)                      /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timere_extended_cfg_t * p_extend =                                                                 /* PRQA S 3678 # Advisory R-8.13 */
                                           (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint16_t const subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Stop all channels in the subblock synchronously through the subblock gate. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->TSTRE &= (uint16_t) ~subblock_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enables or disables the output shutoff function for the configured Timer E channel.
 *
 * This function updates only POECREx.POEENxy for the configured channel. POECREx.POEPOLx and POEEN bits of other
 * channels in the same subblock are preserved.
 *
 * @note Output shutoff is supported only for Timer E subblocks E0 to E5.
 * @note POECRKEY and data bits must be written in the same write access.
 *
 * @retval FSP_SUCCESS                   Output shutoff setting was updated successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT      output_shutoff is invalid.
 * @retval FSP_ERR_UNSUPPORTED           Output shutoff is not supported for the configured subblock.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_OutputShutoffSet (timer_ctrl_t * const p_ctrl, atu_timere_output_shutoff_t const output_shutoff) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl;                               /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(output_shutoff <= ATU_TIMERE_OUTPUT_SHUTOFF_ENABLE, FSP_ERR_INVALID_ARGUMENT);
#endif

    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_extend->subblock <= 5U, FSP_ERR_UNSUPPORTED);
#endif

    uint8_t const channel = p_instance_ctrl->p_cfg->channel;

    uint16_t const poe_channel_mask =
        (uint16_t) (R_ATU_TIMER_E_SB_POECRE_POEENx0_Msk << channel);

    uint16_t const poecre_data_mask =
        (uint16_t) (R_ATU_TIMER_E_SB_POECRE_POEENx0_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEENx1_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEENx2_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEENx3_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEPOLx_Msk);

    uint16_t const poecr_key =
        (uint16_t) (((uint16_t) 0x9CU << R_ATU_TIMER_E_SB_POECRE_POECRKEY_Pos) &
                    R_ATU_TIMER_E_SB_POECRE_POECRKEY_Msk);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Preserve POEPOLx and POEEN bits of other channels. Update only POEENxy of the configured channel. */
    FSP_CRITICAL_SECTION_ENTER;
    uint16_t poecre_data =
        (uint16_t) (p_instance_ctrl->p_reg->SB[p_extend->subblock].POECRE & poecre_data_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    poecre_data &= (uint16_t) ~poe_channel_mask;
    poecre_data |= (uint16_t) (((uint16_t) output_shutoff << channel) & poe_channel_mask);

    p_instance_ctrl->p_reg->SB[p_extend->subblock].POECRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint16_t) (poecr_key | poecre_data);
    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Forcibly generates a cycle match for the configured Timer E channel.
 *
 * This function writes 1 to FCTRGEx.FCMTxy for the configured channel. FCTRGEx is a write-only trigger register, and
 * reading this register always returns 0.
 *
 * @note According to the hardware manual, FCMTxy can be set to 1 only when operation of TCNTExy is stopped.
 *       This means at least one of ATUENR.TEE, TSTRE.STREx, or SSTREx.SSTRExy must be 0.
 *
 * @retval FSP_SUCCESS              Forced cycle match was generated successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_IN_USE           The configured Timer E channel counter is running.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERE_ForcedCycleMatch (timer_ctrl_t * const p_ctrl)                     /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    atu_timere_instance_ctrl_t * p_instance_ctrl = (atu_timere_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    atu_timere_extended_cfg_t * p_extend =                                                                 /* PRQA S 3678 # Advisory R-8.13 */
                                           (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint8_t const channel = p_instance_ctrl->p_cfg->channel;

#if ATU_TIMERE_CFG_PARAM_CHECKING_ENABLE
    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;                             /* PRQA S 0306, 3678 # Advisory R-11.4, Advisory R-8.13 */

    uint32_t const tee_enabled =
        (uint32_t) (p_reg_common->ATUENR & ((uint32_t) 1U << (uint32_t) ATUENR_TEE_Pos));              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t const subblock_enabled =
        (uint32_t) (p_instance_ctrl->p_reg->TSTRE & ((uint32_t) 1U << (uint32_t) p_extend->subblock)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint8_t const channel_start_mask =
        (uint8_t) (R_ATU_TIMER_E_SB_SSTRE_SSTREx0_Msk << channel);                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint8_t const channel_enabled =
        (uint8_t) (p_instance_ctrl->p_reg->SB[p_extend->subblock].SSTRE & channel_start_mask);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * HWUM restriction:
     * FCMTxy can be set to 1 only when operation of TCNTExy is stopped.
     * TCNTExy is stopped when any of TEE, STREx, or SSTRExy is 0.
     */
    FSP_ERROR_RETURN((0U == tee_enabled) || (0U == subblock_enabled) || (0U == channel_enabled), FSP_ERR_IN_USE);
#endif

    /*
     * FCTRGEx is a write-only trigger register.
     * Write 1 only to the FCMTxy bit of the configured channel.
     */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].FCTRGE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint8_t) (R_ATU_TIMER_E_SB_FCTRGE_FCMTx0_Msk << channel);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU Timer E)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timere_common_open (atu_timere_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set base address of ATU Timer E module */
    uint32_t base_address;
    base_address = (uint32_t) R_ATU_TIMER_E;                      /* PRQA S 0306, 0329 # Advisory R-11.4 */

    /* Set sase address of ATU Timer E module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_E_Type *) base_address; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU Timer E.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timere_hardware_initialize (atu_timere_instance_ctrl_t * const p_instance_ctrl,
                                              timer_cfg_t const * const          p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timere_extended_cfg_t * p_extend = (atu_timere_extended_cfg_t *) p_cfg->p_extend; /* PRQA S 0311, 0316, 3678 # DP_MSR_R-11.8_UC1, Advisory R-11.5, Advisory R-8.13 */

    uint16_t const subblock_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) p_extend->subblock);
    uint8_t const  channel_mask  = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Prescaler Registers Ex. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].PSCRE = (uint8_t) (p_extend->clk_div);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Prescaler Channel Registers Exy. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].C1[p_instance_ctrl->p_cfg->channel].PSCCRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) (p_extend->
                                                                                                           clk_div_channel);

    /* Timer Control Register. */
    uint8_t tcre_value = (0U);

    /* Prescaler select. */
    tcre_value = (uint8_t) (p_extend->prescaler_select << ATU_TIMERE_TCRE_PSCSEL_Pos);

    /* Prescaler select. */
    tcre_value |= (uint8_t) p_extend->operation_clk;

    /* Write setting data to TCRE register. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].TCRE = tcre_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_ENTER;
    if (ATU_TIMERE_RELOAD_FUNCTION_ENABLE == p_extend->reload_function)
    {
        /*
         * Enable the shared subblock reload gate and this channel reload bit.
         * Reload becomes effective only when both SBRLDENEx and RLDENExy are 1.
         */
        p_instance_ctrl->p_reg->SBRLENE |= subblock_mask;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].RLDCRE |= channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /*
         * Disable reload for this channel only.
         */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].RLDCRE &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /*
         * Disable the shared subblock reload gate only when no channel in this subblock
         * still has RLDENExy enabled.
         */
        if (0U == (p_instance_ctrl->p_reg->SB[p_extend->subblock].RLDCRE & 0x0FU))        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SBRLENE &= (uint16_t) ~subblock_mask;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Timer Output Control Registers Ex. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].TOCRE |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint8_t) ((uint8_t) p_extend->output_inversion <<
                                                                       (uint8_t) p_instance_ctrl->p_cfg->channel);
    FSP_CRITICAL_SECTION_EXIT;

    /* Output shutoff configuration. */
    r_atu_timere_output_shutoff_configure(p_instance_ctrl, p_extend);

    uint32_t duty_cycle_counts = (0U);

    duty_cycle_counts = ((uint32_t) p_extend->duty_cycle * (uint32_t) p_extend->period) / (uint32_t) 100;
    if (ATU_TIMERE_RELOAD_FUNCTION_ENABLE == p_extend->reload_function)
    {
        /* Cycle-Setting Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CYLRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (p_extend
                                                                                                               ->period
                                                                                                               <<
                                                                                                               ATU_TIMERE_CYLRE_CYLRE_Pos);

        /* Duty Cycle Setting Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DTRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                  (uint32_t) (
            duty_cycle_counts << ATU_TIMERE_DTRE_DTRE_Pos);

        /* Cycle Reload Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CRLDE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (p_extend
                                                                                                               ->period
                                                                                                               <<
                                                                                                               ATU_TIMERE_CRLDE_CRLDE_Pos);

        /* Duty Reload Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DRLDE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (
            duty_cycle_counts << ATU_TIMERE_DRLDE_DRLDE_Pos);
    }
    else
    {
        /* Cycle-Setting Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].CYLRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                   (uint32_t) (p_extend
                                                                                                               ->period
                                                                                                               <<
                                                                                                               ATU_TIMERE_CYLRE_CYLRE_Pos);

        /* Duty Cycle Setting Registers Exy. */
        p_instance_ctrl->p_reg->SB[p_extend->subblock].C2[p_instance_ctrl->p_cfg->channel].DTRE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                  (uint32_t) (
            duty_cycle_counts << ATU_TIMERE_DTRE_DTRE_Pos);
    }

    /* Timer Interrupt Enable Registers Ex. */
    uint16_t tiere_value = (0U);

    /* Duty match interrupt enable. */
    tiere_value |= (uint16_t) p_extend->duty_match_isr_enable <<
                   ((uint16_t) p_instance_ctrl->p_cfg->channel + (uint16_t) ATU_TIMERE_TIERE_DMEE_Pos);

    /* Cycle match interrupt enable. */
    tiere_value |= (uint16_t) p_extend->cycle_match_isr_enable << (uint16_t) p_instance_ctrl->p_cfg->channel;

    /* Write setting data to TIEREx register. */
    uint16_t const interrupt_mask =
        (uint16_t) (((uint16_t) 1U << (uint16_t) p_instance_ctrl->p_cfg->channel) |
                    ((uint16_t) 1U <<
                     ((uint16_t) p_instance_ctrl->p_cfg->channel + (uint16_t) ATU_TIMERE_TIERE_DMEE_Pos)));

    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].TIERE =                                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                           (uint16_t) ((p_instance_ctrl->p_reg->SB[p_extend->subblock]. /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        TIERE & (uint16_t) ~interrupt_mask) |
                                                                       (tiere_value & interrupt_mask));
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Configures Timer E output shutoff for the configured channel.
 *
 * This function configures:
 * - POECREx.POEENxy  : output shutoff enable/disable for the configured channel
 * - POECREx.POEPOLx  : shutoff input active level shared by all channels in the same subblock
 * - SOLVLEx.PWMSLVxy : output level while output shutoff is active for the configured channel
 *
 * POECRKEY must be written together with POEENxy/POEPOLx data in the same write access.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_extend                Pointer to Timer E extended configuration.
 **********************************************************************************************************************/
static void r_atu_timere_output_shutoff_configure (atu_timere_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                   atu_timere_extended_cfg_t const * const p_extend)
{
    /* Output shutoff is supported only by subblocks E0 to E5. */
    if (p_extend->subblock > 5U)
    {
        return;
    }

    uint8_t const channel = p_instance_ctrl->p_cfg->channel;

    uint16_t const poe_channel_mask =
        (uint16_t) (R_ATU_TIMER_E_SB_POECRE_POEENx0_Msk << channel);

    uint8_t const shutoff_level_mask =
        (uint8_t) (R_ATU_TIMER_E_SB_SOLVLE_PWMSLVx0_Msk << channel);

    uint16_t const poecre_data_mask =
        (uint16_t) (R_ATU_TIMER_E_SB_POECRE_POEENx0_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEENx1_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEENx2_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEENx3_Msk |
                    R_ATU_TIMER_E_SB_POECRE_POEPOLx_Msk);

    uint16_t const poecr_key =
        (uint16_t) (((uint16_t) 0x9CU << R_ATU_TIMER_E_SB_POECRE_POECRKEY_Pos) &
                    R_ATU_TIMER_E_SB_POECRE_POECRKEY_Msk);

    FSP_CRITICAL_SECTION_DEFINE;

    /* Preserve POEEN bits of other channels and update this channel plus the shared POEPOLx setting. */
    FSP_CRITICAL_SECTION_ENTER;
    uint16_t poecre_data =
        (uint16_t) (p_instance_ctrl->p_reg->SB[p_extend->subblock].POECRE & poecre_data_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    poecre_data &= (uint16_t) ~poe_channel_mask;
    poecre_data |= (uint16_t) (((uint16_t) p_extend->output_shutoff << channel) & poe_channel_mask);

    poecre_data &= (uint16_t) ~R_ATU_TIMER_E_SB_POECRE_POEPOLx_Msk;
    poecre_data |= (uint16_t) (((uint16_t) p_extend->shutoff_input <<
                                (uint16_t) R_ATU_TIMER_E_SB_POECRE_POEPOLx_Pos) &
                               (uint16_t) R_ATU_TIMER_E_SB_POECRE_POEPOLx_Msk); /* PRQA S 1891 # DP_MSR_R-10.7_UC1 */

    /* POECRKEY is not retained. The key and data must be written together. */
    p_instance_ctrl->p_reg->SB[p_extend->subblock].POECRE =                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint16_t) (poecr_key | poecre_data);
    FSP_CRITICAL_SECTION_EXIT;

    /* Configure output level during shutoff for this channel only. */
    FSP_CRITICAL_SECTION_ENTER;
    p_instance_ctrl->p_reg->SB[p_extend->subblock].SOLVLE =                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                            (uint8_t) ((p_instance_ctrl->p_reg->SB[p_extend->subblock]. /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        SOLVLE & (uint8_t) ~shutoff_level_mask) |
                                                                       (uint8_t) (((uint8_t) p_extend->
                                                                                   output_shutoff_level << channel) &
                                                                                  shutoff_level_mask));
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATU Timer E instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_atu_timere_call_callback (atu_timere_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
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
BSP_INTERRUPT_ATTRIBUTE void atu_timere_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    atu_timere_instance_ctrl_t * p_instance_ctrl =
        (atu_timere_instance_ctrl_t *) R_FSP_IsrContextGet(irq);                                           /* PRQA S 0316 # Advisory R-11.5 */

    atu_timere_extended_cfg_t * p_extend =                                                                 /* PRQA S 3678 # Advisory R-8.13 */
                                           (atu_timere_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # Required R-11.8, Advisory R-11.5 */

    uint8_t const subblock = p_extend->subblock;
    uint8_t const channel  = p_instance_ctrl->p_cfg->channel;

    uint16_t const cmfe_mask = (uint16_t) ((uint16_t) 1U << (uint16_t) channel);
    uint16_t const ovfe_mask = (uint16_t) ((uint16_t) 1U << ((uint16_t) channel + ATU_TIMERE_TSRE_OVFE_Pos));
    uint16_t const dmfe_mask = (uint16_t) ((uint16_t) 1U << ((uint16_t) channel + ATU_TIMERE_TSRE_DMFE_Pos));

    /* Snapshot status flags before clearing. */
    uint16_t const status_snapshot = p_instance_ctrl->p_reg->SB[subblock].TSRE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    bool const cmfe_pending = (0U != (status_snapshot & cmfe_mask));
    bool const dmfe_pending = (0U != (status_snapshot & dmfe_mask));
    bool const ovfe_pending = (0U != (status_snapshot & ovfe_mask));

    timer_event_t event             = TIMER_EVENT_CYCLE_END;
    uint32_t      capture           = 0U;
    bool          callback_required = false;

    if (cmfe_pending)
    {
        event             = TIMER_EVENT_CYCLE_END;
        callback_required = true;
    }
    else if (dmfe_pending)
    {
        event             = TIMER_EVENT_COMPARE_MATCH_0;
        callback_required = true;
    }
    else                               /* PRQA S 2013 # DP_MSR_R-15.7_UC1 */
    {
        /* Do nothing */
    }

    /* Clear only pending flags for this channel. */
    uint16_t clear_mask = 0U;

    if (cmfe_pending)
    {
        clear_mask |= cmfe_mask;
    }

    if (dmfe_pending)
    {
        clear_mask |= dmfe_mask;
    }

    if (ovfe_pending)
    {
        clear_mask |= ovfe_mask;
    }

    if (0U != clear_mask)
    {
        p_instance_ctrl->p_reg->SB[subblock].TSCRE = clear_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Invoke callback only when a callback event source was detected. */
    if ((callback_required) && (NULL != p_instance_ctrl->p_callback))
    {
        r_atu_timere_call_callback(p_instance_ctrl, event, capture);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
