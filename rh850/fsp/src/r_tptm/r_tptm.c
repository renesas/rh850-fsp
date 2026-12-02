/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_tptm.h"                         /* PRQA S 0380 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define TPTM_UP_TIMER_STATUS_MASK    (0xFU) /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_tptm_set_clock_div(tptm_instance_ctrl_t * const p_instance_ctrl, tptm_cfg_t const * const p_cfg);
static void r_tptm_config_counter(tptm_instance_ctrl_t * const p_instance_ctrl, uint32_t counter_value);
static void r_tptm_config_interrupt_interval_timer(tptm_instance_ctrl_t * const p_instance_ctrl,
                                                   tptm_cfg_t const * const     p_cfg);
static void r_tptm_config_reload_counter(tptm_instance_ctrl_t * const p_instance_ctrl, uint32_t reload_counter_value);
static void r_tptm_config_interrupt_up_timer(tptm_instance_ctrl_t * const p_instance_ctrl,
                                             tptm_cfg_t const * const     p_cfg);
static void r_tptm_disable_interrupt(tptm_instance_ctrl_t * const p_instance_ctrl, tptm_cfg_t const * const p_cfg);
static void r_tptm_config_compare_match(tptm_instance_ctrl_t * const p_instance_ctrl,
                                        tptm_compare_value_t         compare_value);
static void r_tptm_call_callback(tptm_instance_ctrl_t * p_ctrl, tptm_event_t event);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ */
BSP_INTERRUPT_ATTRIBUTE void tptm_counter_underflow_isr(void);
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_0_isr(void);
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_1_isr(void);
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_2_isr(void);
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_3_isr(void);
static void                  tptm_feint(bsp_grp_irq_t irq);

/* PRQA S 3449, 3451 -- */

/**********************************************************************************************************************
 * Private global variables
 *********************************************************************************************************************/
static tptm_instance_ctrl_t * gp_tptm_ctrl = NULL;

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* TPTM implementation of timer interface */
const tptm_api_t g_tptm_on_tptm =                    /* PRQA S 1502 # Advisory R-2.8 */
{
    .open               = R_TPTM_Open,               /* PRQA S 3635 # Advisory R-17.12 */
    .close              = R_TPTM_Close,              /* PRQA S 3635 # Advisory R-17.12 */
    .start              = R_TPTM_Start,              /* PRQA S 3635 # Advisory R-17.12 */
    .restart            = R_TPTM_Restart,            /* PRQA S 3635 # Advisory R-17.12 */
    .stop               = R_TPTM_Stop,               /* PRQA S 3635 # Advisory R-17.12 */
    .counterSet         = R_TPTM_CounterSet,         /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet    = R_TPTM_CompareMatchSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .reloadCounterSet   = R_TPTM_ReloadCounterSet,   /* PRQA S 3635 # Advisory R-17.12 */
    .clearFlagInterrupt = R_TPTM_ClearFlagInterrupt, /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet          = R_TPTM_StatusGet,          /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet        = R_TPTM_CallbackSet,        /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/******************************************************************************************************************//**
 * @addtogroup TPTM TPTM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/* PRQA S 1505 ++ # Advisory R-8.7 */

/*******************************************************************************************************************//**
 * Initialize TPTM module and applies configurations.
 * Implements @ref tptm_api_t::open.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_cfg                        Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                      TPTM module is initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_Open (tptm_ctrl_t * const p_ctrl, tptm_cfg_t const * const p_cfg) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                   /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_cfg);                                                                    /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                          /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN != ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

    p_instance_ctrl->p_cfg = p_cfg;

    tptm_extended_cfg_t const * p_extend = (tptm_extended_cfg_t const *) p_cfg->p_extend;         /* PRQA S 0316 # Advisory R-11.5 */

    p_instance_ctrl->p_reg = (R_TPTM_Type *) R_TPTM_BASE;                                         /* PRQA S 0306 */

    p_instance_ctrl->p_reg_tmtpsel = (R_INTIF_Type *) R_INTIF0_BASE;                              /* PRQA S 0306 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_cfg->type_control)
    {
        uint32_t register_mask = 0U;

        /* Clock dividing setting */
        r_tptm_set_clock_div(p_instance_ctrl, p_cfg);

        /* Initialize the counter control.*/
        r_tptm_config_counter(p_instance_ctrl, p_extend->counter_init_value);

        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_cfg->channel))
        {
            /* Clear status interval timer */
            register_mask = ~((uint32_t) 1U << (uint32_t) p_cfg->channel);
            p_instance_ctrl->p_reg->TPTMSIUSTR = register_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Set reload counter for interval timer */
            r_tptm_config_reload_counter(p_instance_ctrl, p_extend->reload_counter_init_value);

            /* Configuration interrupt for interval timer */
            r_tptm_config_interrupt_interval_timer(p_instance_ctrl, p_cfg);
        }
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_cfg->channel))
        {
            /* Configuration interrupt for up timer */
            r_tptm_config_interrupt_up_timer(p_instance_ctrl, p_cfg);

            /* Set compare value match */
            r_tptm_config_compare_match(p_instance_ctrl, p_extend->compare_value_init);
        }
        else
        {
            /* Do Nothing */
        }
    }
    else if (TPTM_TYPE_CONTROL_UP_TIMER_CONTROL_BY_OTHER_PEs == p_cfg->type_control)
    {
        /* Clock dividing setting */
        r_tptm_set_clock_div(p_instance_ctrl, p_cfg);

        /* Initialize the counter control.*/
        r_tptm_config_counter(p_instance_ctrl, p_extend->counter_init_value);

        /* Configuration interrupt for up timer */
        r_tptm_config_interrupt_up_timer(p_instance_ctrl, p_cfg);

        /* Set compare value match */
        r_tptm_config_compare_match(p_instance_ctrl, p_extend->compare_value_init);
    }
    else
    {
        for (uint8_t i = 0             /* PRQA S 1710 EOF # Advisory D-4.5 */
             ; i < TPTM_PE_NUM; i++)
        {
            /* Enable up timer interrupt for PEx */
            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv0_irq)
            {
                R_BSP_IrqCfgEnable(p_extend->pe_irq_cfg[i].cv0_irq, p_extend->pe_irq_cfg[i].cv0_ipl, p_instance_ctrl);
            }

            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv1_irq)
            {
                R_BSP_IrqCfgEnable(p_extend->pe_irq_cfg[i].cv1_irq, p_extend->pe_irq_cfg[i].cv1_ipl, p_instance_ctrl);
            }

            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv2_irq)
            {
                R_BSP_IrqCfgEnable(p_extend->pe_irq_cfg[i].cv2_irq, p_extend->pe_irq_cfg[i].cv2_ipl, p_instance_ctrl);
            }

            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv3_irq)
            {
                R_BSP_IrqCfgEnable(p_extend->pe_irq_cfg[i].cv3_irq, p_extend->pe_irq_cfg[i].cv3_ipl, p_instance_ctrl);
            }
        }
    }

    /* Mark driver as open. */
    p_instance_ctrl->open = TPTM_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 *  De-initialize TPTM module and clear internal driver data.
 * Implements @ref tptm_api_t::close.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      Successful close.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_Close (tptm_ctrl_t * const p_ctrl)
{
    fsp_err_t err           = FSP_SUCCESS;
    uint32_t  register_mask = 0U;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                   /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);                     /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t      * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    tptm_extended_cfg_t const * p_extend        = (tptm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Clear status interval timer */
            register_mask = ~((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel);
            p_instance_ctrl->p_reg->TPTMSIUSTR = register_mask;                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Stop timer of interval timer */
            p_instance_ctrl->p_reg->TPTMSISTP = ((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Disable interrupt */
            r_tptm_disable_interrupt(p_instance_ctrl, p_instance_ctrl->p_cfg);
        }
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
#if BSP_FEATURE_TPTM_COMPARISON_STATUS
            uint8_t bitfield = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 8U;

            /* Clear status interrupt for up timer */
            register_mask = ~((uint32_t) TPTM_UP_TIMER_STATUS_MASK << bitfield);
            p_instance_ctrl->p_reg->TPTMSUCSTR = register_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

            /* Check the register that controls the up timer */
            if (TPTM_TRIGGER_SELECT_UP_TIMER_GLOBAL_DISABLE == p_extend->trigger_select)
            {
                uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

                /* Stop timer of up timer */
                p_instance_ctrl->p_reg->TPTMSUSTP = ((uint32_t) 1U << channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                /* Start counter up timer using global channel */
                if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
                {
                    /* Stop global channel 0 */
                    p_instance_ctrl->p_reg->TPTMG0USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
                {
                    /* Stop global channel 1 */
                    p_instance_ctrl->p_reg->TPTMG1USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    /* Do Nothing */
                }
            }

            /* Disable interrupt */
            r_tptm_disable_interrupt(p_instance_ctrl, p_instance_ctrl->p_cfg);
        }
        else
        {
            /* Stop timer free-up */
            p_instance_ctrl->p_reg->TPTMSFSTP_b.FSTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else if (TPTM_TYPE_CONTROL_PE_CONTROL_UP_TIMER_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
#if BSP_FEATURE_TPTM_COMPARISON_STATUS
        uint8_t bitfield = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 8U;

        /* Clear status interrupt for up timer */
        register_mask = ~((uint32_t) TPTM_UP_TIMER_STATUS_MASK << bitfield);
        p_instance_ctrl->p_reg->TPTMSUCSTR = register_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

        /* Stop up timer control by global channel */
        if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
        {
            /* Stop global channel 0 */
            p_instance_ctrl->p_reg->TPTMG0USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
        {
            /* Stop global channel 1 */
            p_instance_ctrl->p_reg->TPTMG1USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }

        for (uint8_t i = 0; i < TPTM_PE_NUM; i++)
        {
            /* Disable up timer interrupt for PEx */
            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv0_irq)
            {
                R_BSP_IrqDisable(p_extend->pe_irq_cfg[i].cv0_irq);
            }

            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv1_irq)
            {
                R_BSP_IrqDisable(p_extend->pe_irq_cfg[i].cv1_irq);
            }

            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv2_irq)
            {
                R_BSP_IrqDisable(p_extend->pe_irq_cfg[i].cv2_irq);
            }

            if (FSP_INVALID_VECTOR != p_extend->pe_irq_cfg[i].cv3_irq)
            {
                R_BSP_IrqDisable(p_extend->pe_irq_cfg[i].cv3_irq);
            }
        }
    }
    else
    {
        /* Do Nothing */
    }

    /* Mark driver as close. */
    p_instance_ctrl->open = TPTM_CLOSE;

    return err;
}

/*******************************************************************************************************************//**
 * Start counter timer of TPTM module.
 * Implements @ref tptm_api_t::start.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      TPTM is started successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_Start (tptm_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                    /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);                      /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t const * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    tptm_extended_cfg_t const  * p_extend        = (tptm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Start counter timer */
    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Start timer of interval timer */
            p_instance_ctrl->p_reg->TPTMSIRUN = ((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Check the register that controls the up timer */
            if (TPTM_TRIGGER_SELECT_UP_TIMER_GLOBAL_DISABLE == p_extend->trigger_select)
            {
                uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

                /* Start counter timer using local channel */
                p_instance_ctrl->p_reg->TPTMSURUN = ((uint32_t) 1U << channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                /* Start counter up timer using global channel */
                if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
                {
                    /* Start global channel 0 */
                    p_instance_ctrl->p_reg->TPTMG0URUN_b.URUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
                {
                    /* Start global channel 1 */
                    p_instance_ctrl->p_reg->TPTMG1URUN_b.URUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    /* No operation */
                }
            }
        }
        else
        {
            /* Start timer free-up */
            p_instance_ctrl->p_reg->TPTMSFRUN_b.FRUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    /* Start counter up timer using global channel */
    else if (TPTM_TYPE_CONTROL_PE_CONTROL_UP_TIMER_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
        /* Start up timer control by global channel */
        if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
        {
            /* Start global channel 0 */
            p_instance_ctrl->p_reg->TPTMG0URUN_b.URUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
        {
            /* Start global channel 1 */
            p_instance_ctrl->p_reg->TPTMG1URUN_b.URUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }
    }
    else
    {
        /* Do Nothing */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Restart counter timer of TPTM module.
 * Implements @ref tptm_api_t::restart.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      TPTM is restarted successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_Restart (tptm_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                    /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);                      /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t const * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    tptm_extended_cfg_t const  * p_extend        = (tptm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Restart conters using local channel */
    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Restart timer of interval timer */
            p_instance_ctrl->p_reg->TPTMSIRRUN = ((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Check the register that controls the up timer */
            if (TPTM_TRIGGER_SELECT_UP_TIMER_GLOBAL_DISABLE == p_extend->trigger_select)
            {
                uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

                /* Restart timer of up timer */
                p_instance_ctrl->p_reg->TPTMSURRUN = ((uint32_t) 1U << channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                /* Restart counter up timer using global channel */
                if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
                {
                    /* Restart global channel 0 */
                    p_instance_ctrl->p_reg->TPTMG0URRUN_b.URRUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
                {
                    /* Restart global channel 1 */
                    p_instance_ctrl->p_reg->TPTMG1URRUN_b.URRUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    /* Do Nothing */
                }
            }
        }
        else
        {
            /* Restart timer free-up */
            p_instance_ctrl->p_reg->TPTMSFRRUN_b.FRRUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    /* Restart counter up timer using global channel */
    else if (TPTM_TYPE_CONTROL_PE_CONTROL_UP_TIMER_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
        /* Restart up timer control by global channel */
        if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
        {
            /* Restart global channel 0 */
            p_instance_ctrl->p_reg->TPTMG0URRUN_b.URRUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
        {
            /* Restart global channel 1 */
            p_instance_ctrl->p_reg->TPTMG1URRUN_b.URRUN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }
    }
    else
    {
        /* Do Nothing */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Stop counter timer of TPTM.
 * Implements @ref tptm_api_t::stop.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      TPTM is stopped successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_Stop (tptm_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                    /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);                      /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif
    tptm_instance_ctrl_t const * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    tptm_extended_cfg_t const  * p_extend        = (tptm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Stop timer of interval timer */
            p_instance_ctrl->p_reg->TPTMSISTP = ((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Check the register that controls the up timer */
            if (TPTM_TRIGGER_SELECT_UP_TIMER_GLOBAL_DISABLE == p_extend->trigger_select)
            {
                uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

                /* Stop timer of up timer */
                p_instance_ctrl->p_reg->TPTMSUSTP = ((uint32_t) 1U << channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
                {
                    /* Stop global channel 0 */
                    p_instance_ctrl->p_reg->TPTMG0USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
                {
                    /* Stop global channel 1 */
                    p_instance_ctrl->p_reg->TPTMG1USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    /* No operation */
                }
            }
        }
        else
        {
            /* Stop timer free-up */
            p_instance_ctrl->p_reg->TPTMSFSTP_b.FSTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    /* Stop counter up timer other PEs */
    else if (TPTM_TYPE_CONTROL_PE_CONTROL_UP_TIMER_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
        /* Stop up timer control by global channel */
        if (TPTM_USE_GLOBAL_CHANNEL_0 == p_extend->global_channel)
        {
            /* Stop global channel 0 */
            p_instance_ctrl->p_reg->TPTMG0USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (TPTM_USE_GLOBAL_CHANNEL_1 == p_extend->global_channel)
        {
            /* Stop global channel 1 */
            p_instance_ctrl->p_reg->TPTMG1USTP_b.USTP = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }
    }
    else
    {
        /* Do Nothing */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set counter value.
 * Implements @ref tptm_api_t::counterSet.
 *
 * @note Timer counter register can be written only when the TPTM operation is stopped.
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  counter_value                The value set in the counter register.
 *
 * @retval FSP_SUCCESS                      Counter value is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_INVALID_STATE            Timer operation is running. Therefore, timer reload counter register can not be written
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_CounterSet (tptm_ctrl_t * const p_ctrl, uint32_t counter_value) /* PRQA S 1710 # Advisory D-4.5 */
{
    fsp_err_t err          = FSP_SUCCESS;
    uint8_t   timer_status = TPTM_FALSE;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        /* Get the timer status */
        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Get the timer status.*/
            timer_status =
                (uint8_t) (p_instance_ctrl->p_reg->TPTMSISTR & (1UL << (uint32_t) p_instance_ctrl->p_cfg->channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

            /* Get the timer status.*/
            timer_status = (uint8_t) (p_instance_ctrl->p_reg->TPTMSUSTR & (1UL << (uint32_t) channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Get the timer status.*/
            timer_status = (uint8_t) p_instance_ctrl->p_reg->TPTMSFSTR_b.FSTR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else if (TPTM_TYPE_CONTROL_UP_TIMER_CONTROL_BY_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
        uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

        /* Get the timer status.*/
        timer_status = (uint8_t) (p_instance_ctrl->p_reg->TPTMSUSTR & (1UL << (uint32_t) channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do Nothing */
    }

    /* Update the counter value */
    if (TPTM_FALSE == timer_status)
    {
        r_tptm_config_counter(p_instance_ctrl, counter_value);
    }
    else
    {
        /* Timer operation is running. Therefore, timer reload counter register can not be written. */
        err = FSP_ERR_INVALID_STATE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set compare value for TPTM Up Timer.
 * Implements @ref tptm_api_t::compareMatchSet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  compare_value                The value set in the compare value.
 *
 * @retval FSP_SUCCESS                      The compare value updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_INVALID_STATE            Timer operation is running. Therefore, timer compare register can not be written.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_CompareMatchSet (tptm_ctrl_t * const p_ctrl, tptm_compare_value_t compare_value) /* PRQA S 1710 # Advisory D-4.5 */
{
    fsp_err_t err          = FSP_SUCCESS;
    uint8_t   timer_status = TPTM_TRUE;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

            /* Get the timer status.*/
            timer_status = (uint8_t) (p_instance_ctrl->p_reg->TPTMSUSTR & (1UL << (uint32_t) channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else if (TPTM_TYPE_CONTROL_UP_TIMER_CONTROL_BY_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
        uint8_t channel = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 1U;

        /* Get the timer status.*/
        timer_status = (uint8_t) (p_instance_ctrl->p_reg->TPTMSUSTR & (1UL << (uint32_t) channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do Nothing */
    }

    /* Update the compare match value */
    if (TPTM_FALSE == timer_status)
    {
        r_tptm_config_compare_match(p_instance_ctrl, compare_value);
    }
    else
    {
        /* Timer operation is running. Therefore, timer compare register can not be written. */
        err = FSP_ERR_INVALID_STATE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set reload counter for TPTM Interval Timer.
 *
 * @note Timer counter register can be written only when the TPTM Interval Timer is stopped.
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  reload_counter_value         The value set in the reload counter register.
 *
 * @retval FSP_SUCCESS                      Reload counter value is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_INVALID_STATE            Interval timer operation is running. Therefore, timer reload counter register can not be written.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_ReloadCounterSet (tptm_ctrl_t * const p_ctrl, uint32_t reload_counter_value) /* PRQA S 1710 # Advisory D-4.5 */
{
    fsp_err_t err          = FSP_SUCCESS;
    uint8_t   timer_status = TPTM_FALSE;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        /* Get the timer status.*/
        timer_status =
            (uint8_t) (p_instance_ctrl->p_reg->TPTMSISTR & (1UL << (uint32_t) p_instance_ctrl->p_cfg->channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (TPTM_FALSE == timer_status)
        {
            /* Set reload counter interval timer channel n */
            r_tptm_config_reload_counter(p_instance_ctrl, reload_counter_value);
        }
        else
        {
            /* Interval timer operation is running. Therefore, timer reload counter register can not be written. */
            err = FSP_ERR_INVALID_STATE;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Clear flag interrupt of TPTM timer.
 * Implements @ref tptm_api_t::clearFlagInterrupt.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      The interrupt flag has been cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_ClearFlagInterrupt (tptm_ctrl_t * const p_ctrl) /* QAC.3673 */
{
    fsp_err_t err           = FSP_SUCCESS;
    uint32_t  register_mask = 0U;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t const * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */

    if (TPTM_TYPE_CONTROL_PE_CONTROL_ITS_OWN_TIMER == p_instance_ctrl->p_cfg->type_control)
    {
        if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
            (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            /* Clear status interval timer */
            register_mask = ~((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel);
            p_instance_ctrl->p_reg->TPTMSIUSTR = register_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

#if BSP_FEATURE_TPTM_COMPARISON_STATUS
        else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ||
                 (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_instance_ctrl->p_cfg->channel))
        {
            uint8_t bitfield = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 8U;

            /* Clear status interrupt for up timer */
            register_mask = ~((uint32_t) TPTM_UP_TIMER_STATUS_MASK << bitfield);
            p_instance_ctrl->p_reg->TPTMSUCSTR = register_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
#endif
        else
        {
            /* Do Nothing */
        }
    }

#if BSP_FEATURE_TPTM_COMPARISON_STATUS
    else if (TPTM_TYPE_CONTROL_UP_TIMER_CONTROL_BY_OTHER_PEs == p_instance_ctrl->p_cfg->type_control)
    {
        uint8_t bitfield = (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_instance_ctrl->p_cfg->channel) ? 0U : 8U;

        /* Clear status interrupt for up timer */
        register_mask = ~((uint32_t) TPTM_UP_TIMER_STATUS_MASK << bitfield);
        p_instance_ctrl->p_reg->TPTMSUCSTR = register_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif

    else
    {
        /* Do Nothing */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Get the current statuses of TPTM and store them in p_status.
 * Implements @ref tptm_api_t::statusGet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_status                     Pointer to current status structure.
 *
 * @retval FSP_SUCCESS                      Current statuses of TPTM are updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_StatusGet (tptm_ctrl_t * const p_ctrl, tptm_status_t * const p_status)
{
    fsp_err_t err = FSP_SUCCESS;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t const * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */

    switch (p_instance_ctrl->p_cfg->channel)
    {
        case TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0:
        {
            /* Get current statuses and update to p_status for interval timer channel 0. */
            p_status->counter   = p_instance_ctrl->p_reg->TPTMSICNT0;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->state     = (tptm_counter_state_t) p_instance_ctrl->p_reg->TPTMSISTR_b.ISTR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */  /* PRQA S 4342 EOF # Advisory R-10.5 */
            p_status->underflow = p_instance_ctrl->p_reg->TPTMSIUSTR_b.IUSTR0;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1:
        {
            /* Get current statuses and update to p_status for interval timer channel 1. */
            p_status->counter   = p_instance_ctrl->p_reg->TPTMSICNT1;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->state     = (tptm_counter_state_t) p_instance_ctrl->p_reg->TPTMSISTR_b.ISTR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->underflow = p_instance_ctrl->p_reg->TPTMSIUSTR_b.IUSTR1;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case TPTM_CHANNEL_FREE_RUN_TIMER_CHANNEL:
        {
            /* Get current statuses and update to p_status for free run timer. */
            p_status->counter = p_instance_ctrl->p_reg->TPTMSFCNT;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->state   = (tptm_counter_state_t) p_instance_ctrl->p_reg->TPTMSFSTR_b.FSTR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case TPTM_CHANNEL_UP_TIMER_CHANNEL_0:
        {
            /* Get current statuses and update to p_status for up timer channel 0. */
            p_status->counter = p_instance_ctrl->p_reg->TPTMSUCNT0;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->state   = (tptm_counter_state_t) p_instance_ctrl->p_reg->TPTMSUSTR_b.USTR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if BSP_FEATURE_TPTM_COMPARISON_STATUS

            /* Get comparison Matching flag bit of Up timer channel 0 */
            p_status->comparison_matching_0 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U0CSTR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->comparison_matching_1 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U0CSTR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->comparison_matching_2 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U0CSTR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->comparison_matching_3 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U0CSTR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif
            break;
        }

        case TPTM_CHANNEL_UP_TIMER_CHANNEL_1:
        {
            /* Get current statuses and update to p_status for up timer channel 0. */
            p_status->counter = p_instance_ctrl->p_reg->TPTMSUCNT1;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->state   = (tptm_counter_state_t) p_instance_ctrl->p_reg->TPTMSUSTR_b.USTR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#if BSP_FEATURE_TPTM_COMPARISON_STATUS

            /* Get comparison Matching flag bit of Up timer channel 0 */
            p_status->comparison_matching_0 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U1CSTR0;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->comparison_matching_1 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U1CSTR1;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->comparison_matching_2 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U1CSTR2;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_status->comparison_matching_3 = p_instance_ctrl->p_reg->TPTMSUCSTR_b.U1CSTR3;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

            break;
        }

        default:
        {
            /* No operation */
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref tptm_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TPTM_CallbackSet (tptm_ctrl_t * const          p_ctrl,
                              void (                     * p_callback)(tptm_callback_args_t * p_args),
                              void * const                 p_context,
                              tptm_callback_args_t * const p_callback_memory)
{
    fsp_err_t err = FSP_SUCCESS;

#if TPTM_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_callback);                                                           /* PRQA S 3432 */
    FSP_ERROR_RETURN(TPTM_OPEN == ((tptm_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316, 1843 # DP_MSR_R-20.7_UC1, Advisory R-11.5, DP_MSR_R-10.4_UC1 */
#endif

    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    /* Store callback and context. */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return err;
}

/* PRQA S 1505 -- */

/*******************************************************************************************************************//**
 * @} (end addtogroup R_TPTM)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Configuration the clock dividing.
 **********************************************************************************************************************/
static void r_tptm_set_clock_div (tptm_instance_ctrl_t * const p_instance_ctrl, tptm_cfg_t const * const p_cfg) /* QAC.3673 */
{
    /* Save pointer to extended configuration structure. */
    tptm_extended_cfg_t const * p_extend = (tptm_extended_cfg_t const *) p_cfg->p_extend;                       /* PRQA S 0316 # Advisory R-11.5 */
    if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_cfg->channel) ||
        (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_cfg->channel))
    {
        /* Clock dividing setting of interval timer for all channels  */
        p_instance_ctrl->p_reg->TPTMSIDIV_b.IDIV = (uint8_t) p_extend->clk_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_cfg->channel) || (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_cfg->channel))
    {
        /* Clock dividing setting of up timer for all channels */
        p_instance_ctrl->p_reg->TPTMSUDIV_b.UDIV = (uint8_t) p_extend->clk_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Clock dividing setting of free-run timer */
        p_instance_ctrl->p_reg->TPTMSFDIV_b.FDIV = (uint8_t) p_extend->clk_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * Initialize the counter control.
 **********************************************************************************************************************/
static void r_tptm_config_counter (tptm_instance_ctrl_t * const p_instance_ctrl, uint32_t counter_value) /* QAC.3673 */
{
    /* Save pointer to extended configuration structure. */
    tptm_cfg_t const * p_cfg = (tptm_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Set the counter initial value */
    switch (p_cfg->channel)
    {
        /* Set the counter initial value of interval timer channel 0 */
        case TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0:
        {
            p_instance_ctrl->p_reg->TPTMSICNT0_b.ICNT = counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Set the counter initial value of interval timer channel 1 */
        case TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1:
        {
            p_instance_ctrl->p_reg->TPTMSICNT1_b.ICNT = counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Set the counter initial value of free-up timer */
        case TPTM_CHANNEL_FREE_RUN_TIMER_CHANNEL:
        {
            p_instance_ctrl->p_reg->TPTMSFCNT_b.FCNT = counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Set the counter initial value of up timer channel 0 */
        case TPTM_CHANNEL_UP_TIMER_CHANNEL_0:
        {
            p_instance_ctrl->p_reg->TPTMSUCNT0_b.UCNT = counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Set the counter initial value of up timer channel 1 */
        case TPTM_CHANNEL_UP_TIMER_CHANNEL_1:
        {
            p_instance_ctrl->p_reg->TPTMSUCNT1_b.UCNT = counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* No operation */
            break;
        }
    }
}

/***********************************************************************************************************************
 * Configuration the compare match value with up counter.
 **********************************************************************************************************************/
static void r_tptm_config_compare_match (tptm_instance_ctrl_t * const p_instance_ctrl,
                                         tptm_compare_value_t         compare_value) /* QAC.3673 */
{
    /* Save pointer to extended configuration structure. */
    tptm_cfg_t const * p_cfg = (tptm_cfg_t const *) p_instance_ctrl->p_cfg;

    if (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_cfg->channel)
    {
        p_instance_ctrl->p_reg->TPTMSUCMP00_b.UCMP = compare_value.compare_value_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUCMP01_b.UCMP = compare_value.compare_value_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUCMP02_b.UCMP = compare_value.compare_value_2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUCMP03_b.UCMP = compare_value.compare_value_3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_cfg->channel)
    {
        p_instance_ctrl->p_reg->TPTMSUCMP10_b.UCMP = compare_value.compare_value_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUCMP11_b.UCMP = compare_value.compare_value_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUCMP12_b.UCMP = compare_value.compare_value_2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUCMP13_b.UCMP = compare_value.compare_value_3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do Nothing */
    }
}

/***********************************************************************************************************************
 * Configuration the interval timmer.
 **********************************************************************************************************************/
static void r_tptm_config_interrupt_interval_timer (tptm_instance_ctrl_t * const p_instance_ctrl,
                                                    tptm_cfg_t const * const     p_cfg)
{
    /* Save pointer to extended configuration structure. */
    tptm_extended_cfg_t const * p_extend = (tptm_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize the reload counter control and configure the interrupt for the interval timer. */
    if (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_cfg->channel)
    {
        /* Initialize the reload counter control for the interval timer channel 0  */
        p_instance_ctrl->p_reg->TPTMSILD0_b.ILD = p_extend->reload_counter_init_value;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure the interrupt for the interval timer channel 0 */
        p_instance_ctrl->p_reg->TPTMSIIEN_b.IIEN0 = (uint8_t) p_extend->interrupt_interval_timer; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }
    else
    {
        /* Initialize the reload counter control for the interval timer channel 1  */
        p_instance_ctrl->p_reg->TPTMSILD1_b.ILD = p_extend->reload_counter_init_value;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure the interrupt for the interval timer channel 1 */
        p_instance_ctrl->p_reg->TPTMSIIEN_b.IIEN1 = (uint8_t) p_extend->interrupt_interval_timer; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }

    /* Enable interrupt */
    if (true == p_extend->interrupt_interval_timer)
    {
        if (TPTM_TYPE_INTERRUPT_FEINT == p_cfg->type_interrupt)
        {
            /* Config type interrupt for PEx */

            p_instance_ctrl->p_reg_tmtpsel->TPTMSEL &= ~(1UL << (uint32_t) (p_cfg->tptm_core)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Initialize global pointer to TPTM for FEINT callback use. */
            gp_tptm_ctrl             = (tptm_instance_ctrl_t *) p_instance_ctrl;
            gp_tptm_ctrl->p_callback = p_cfg->p_callback;
            gp_tptm_ctrl->p_context  = p_cfg->p_context;

            R_BSP_IrqEnable(VECTOR_NUMBER_TPTMFEINT);                       /* PRQA S 4332 EOF # Advisory R-10.5 */   /* PRQA S 4342 # Advisory R-10.5 */

            /* Set FEINT callback function */
            (void) R_BSP_GroupIrqWrite(BSP_GRP_IRQ_TPTM_FEINT, tptm_feint); /* PRQA S 3635 # Advisory R-17.2 */
        }
        else
        {
            /* Enable interrupt */
            if (FSP_INVALID_VECTOR != p_cfg->iov_irq)
            {
                /* Config type interrupt for PEx */

                p_instance_ctrl->p_reg_tmtpsel->TPTMSEL |= (1UL << (uint32_t) (p_cfg->tptm_core)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                R_BSP_IrqCfgEnable(p_cfg->iov_irq, p_cfg->iov_ipl, p_instance_ctrl);
            }
        }
    }
}

/***********************************************************************************************************************
 * Configuration the reload conter.
 **********************************************************************************************************************/
static void r_tptm_config_reload_counter (tptm_instance_ctrl_t * const p_instance_ctrl, uint32_t reload_counter_value) {
    /* QAC.3673 */
    /* Save pointer to extended configuration structure. */
    tptm_cfg_t const * p_cfg = (tptm_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Initialize the reload counter control and configure the interrupt for the interval timer. */
    if (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_cfg->channel)
    {
        /* Initialize the reload counter control for the interval timer channel 0  */
        p_instance_ctrl->p_reg->TPTMSILD0_b.ILD = reload_counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_cfg->channel)
    {
        /* Initialize the reload counter control for the interval timer channel 1  */
        p_instance_ctrl->p_reg->TPTMSILD1_b.ILD = reload_counter_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do Nothing */
    }
}

/***********************************************************************************************************************
 * Configuration the up timer.
 **********************************************************************************************************************/
static void r_tptm_config_interrupt_up_timer (tptm_instance_ctrl_t * const p_instance_ctrl,
                                              tptm_cfg_t const * const     p_cfg)
{
    /* Save pointer to extended configuration structure. */
    tptm_extended_cfg_t const * p_extend = (tptm_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Up timmer channel 0 */
    if (TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_cfg->channel)
    {
        /* TPTM up timer interrupt channel 0 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U0IEN0 = (uint8_t) p_extend->enable_compare_value_0; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U0IEN1 = (uint8_t) p_extend->enable_compare_value_1; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U0IEN2 = (uint8_t) p_extend->enable_compare_value_2; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U0IEN3 = (uint8_t) p_extend->enable_compare_value_3; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Select source triggerTPTM up timer interrupt channel 0 */
        p_instance_ctrl->p_reg->TPTMSUTRG_b.GTRGEN0 = (uint8_t) p_extend->trigger_select;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUTRG_b.GTRGCH0 = (uint8_t) p_extend->global_channel;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* TPTM up timer interrupt channel 1 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U1IEN0 = (uint8_t) p_extend->enable_compare_value_0; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U1IEN1 = (uint8_t) p_extend->enable_compare_value_1; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U1IEN2 = (uint8_t) p_extend->enable_compare_value_2; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_instance_ctrl->p_reg->TPTMSUIEN_b.U1IEN3 = (uint8_t) p_extend->enable_compare_value_3; /* PRQA S 0662, 4304 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Select source triggerTPTM up timer interrupt channel 1 */
        p_instance_ctrl->p_reg->TPTMSUTRG_b.GTRGEN1 = (uint8_t) p_extend->trigger_select;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TPTMSUTRG_b.GTRGCH1 = (uint8_t) p_extend->global_channel;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if BSP_FEATURE_TPTM_INTERRUPT_UP_TIMER
    p_instance_ctrl->p_reg->TPTMSUICFG_b.UICFG = (uint8_t) p_extend->config_interrupt_up_timer;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    if ((true == p_extend->enable_compare_value_0) ||
        (true == p_extend->enable_compare_value_1) ||
        (true == p_extend->enable_compare_value_2) ||
        (true == p_extend->enable_compare_value_3))
    {
        /* Enable interrupt */
        if (FSP_INVALID_VECTOR != p_cfg->cv0_irq)
        {
            R_BSP_IrqCfgEnable(p_cfg->cv0_irq, p_cfg->cv0_ipl, p_instance_ctrl);
        }

        if (FSP_INVALID_VECTOR != p_cfg->cv1_irq)
        {
            R_BSP_IrqCfgEnable(p_cfg->cv1_irq, p_cfg->cv1_ipl, p_instance_ctrl);
        }

        if (FSP_INVALID_VECTOR != p_cfg->cv2_irq)
        {
            R_BSP_IrqCfgEnable(p_cfg->cv2_irq, p_cfg->cv2_ipl, p_instance_ctrl);
        }

        if (FSP_INVALID_VECTOR != p_cfg->cv3_irq)
        {
            R_BSP_IrqCfgEnable(p_cfg->cv3_irq, p_cfg->cv3_ipl, p_instance_ctrl);
        }
    }
}

/***********************************************************************************************************************
 * Disable interrupt
 **********************************************************************************************************************/
static void r_tptm_disable_interrupt (tptm_instance_ctrl_t * const p_instance_ctrl, tptm_cfg_t const * const p_cfg) /* QAC.3673 */
{
    if ((TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_0 == p_cfg->channel) ||
        (TPTM_CHANNEL_INTERVAL_TIMER_CHANNEL_1 == p_cfg->channel))
    {
        if (TPTM_TYPE_INTERRUPT_FEINT == p_cfg->type_interrupt)
        {
            R_BSP_IrqDisable(VECTOR_NUMBER_TPTMFEINT); /* PRQA S 4342 # Advisory R-10.5 */
        }
        else
        {
            /* Disable interrupt */
            if (FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->iov_irq)
            {
                /* Disable interrupt */
                R_BSP_IrqDisable(p_instance_ctrl->p_cfg->iov_irq);
            }
        }
    }
    else if ((TPTM_CHANNEL_UP_TIMER_CHANNEL_0 == p_cfg->channel) ||
             (TPTM_CHANNEL_UP_TIMER_CHANNEL_1 == p_cfg->channel))
    {
        if (TPTM_TYPE_INTERRUPT_FEINT == p_cfg->type_interrupt)
        {
            R_BSP_IrqDisable(VECTOR_NUMBER_TPTMFEINT); /* PRQA S 4342 # Advisory R-10.5 */
        }
        else
        {
            /* Disable interrupt */
            if (FSP_INVALID_VECTOR != p_cfg->cv0_irq)
            {
                R_BSP_IrqDisable(p_cfg->cv0_irq);
            }

            if (FSP_INVALID_VECTOR != p_cfg->cv1_irq)
            {
                R_BSP_IrqDisable(p_cfg->cv1_irq);
            }

            if (FSP_INVALID_VECTOR != p_cfg->cv2_irq)
            {
                R_BSP_IrqDisable(p_cfg->cv2_irq);
            }

            if (FSP_INVALID_VECTOR != p_cfg->cv3_irq)
            {
                R_BSP_IrqDisable(p_cfg->cv3_irq);
            }
        }
    }
    else
    {
        /* Do Nothing */
    }
}

/***********************************************************************************************************************
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to TPTM instance control block.
 * @param[in]     event      Event code.
 **********************************************************************************************************************/
static void r_tptm_call_callback (tptm_instance_ctrl_t * p_ctrl, tptm_event_t event) /* QAC.3673 */
{
    tptm_instance_ctrl_t const * p_instance_ctrl = (tptm_instance_ctrl_t *) p_ctrl;

    /* Setup parameters for the user-supplied callback function. */
    tptm_callback_args_t callback_args;

    /* Store callback arguments in non-secure memory and can be accessed by a non-secure callback function. */
    tptm_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack. */
        p_args = &callback_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        callback_args = *p_args;
    }

    p_args->event     = event;
    p_args->p_context = p_instance_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security state in order to call the callback. */
    p_instance_ctrl->p_callback(p_args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tptm_counter_underflow_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    tptm_event_t event = TPTM_EVENT_UNDERFLOW;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_tptm_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* TPTM up timer interrupt for PEn with comparison value 0 */
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    tptm_event_t event = TPTM_EVENT_COMPARE_VALUE;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_tptm_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* TPTM up timer interrupt for PEn with comparison value 1 */
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    tptm_event_t event = TPTM_EVENT_COMPARE_VALUE;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_tptm_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* TPTM up timer interrupt for PEn with comparison value 2 */
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_2_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    tptm_event_t event = TPTM_EVENT_COMPARE_VALUE;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_tptm_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* TPTM up timer interrupt for PEn with comparison value 3 */
BSP_INTERRUPT_ATTRIBUTE void tptm_compare_3_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    tptm_instance_ctrl_t * p_instance_ctrl = (tptm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    tptm_event_t event = TPTM_EVENT_COMPARE_VALUE;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_tptm_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * TPTM (FE level) interrupt.
 **********************************************************************************************************************/
static void tptm_feint (bsp_grp_irq_t irq)
{
    FSP_PARAMETER_NOT_USED(irq);

    /* Clear pending flag */
    R_BSP_IrqStatusClear((IRQn_Type) VECTOR_NUMBER_TPTMFEINT); /* PRQA S 4342 # Advisory R-10.5 */

    /* Recover ISR context saved in open. */
    tptm_event_t event = TPTM_EVENT_UNDERFLOW;

    /* Invoke the callback function if it is set. */
    if (NULL != gp_tptm_ctrl->p_callback)
    {
        /* Call callback with provided error source and interrupt type */
        r_tptm_call_callback(gp_tptm_ctrl, event);
    }
}
