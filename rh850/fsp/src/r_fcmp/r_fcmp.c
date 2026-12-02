/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_fcmp.h"                    /* PRQA S 0380 # DP_MSR_D-1.1_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void fcmp_init_baseadd(fcmp_instance_ctrl_t * p_instance_ctrl);
static void fcmp_system_init(fcmp_instance_ctrl_t * p_instance_ctrl);
static void fcmp_comparator_init(fcmp_instance_ctrl_t * p_instance_ctrl);
static void fcmp_io_init(fcmp_instance_ctrl_t * p_instance_ctrl);
static void fcmp_dac_init(fcmp_instance_ctrl_t * p_instance_ctrl, fcmp_dac_data_update_t dac_data_update);
static void fcmp_config_trigger(fcmp_instance_ctrl_t * p_instance_ctrl);
static void fcmp_init_irqs(fcmp_instance_ctrl_t * p_instance_ctrl);
static void fcmp_disable_irqs(fcmp_instance_ctrl_t * p_instance_ctrl);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ */
BSP_INTERRUPT_ATTRIBUTE void fcmp_comparator_result_isr(void);

/* PRQA S 3449, 3451 -- */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const fcmp_api_t g_fcmp_on_fcmp =                    /* PRQA S 1502 */
{
    .open               = R_FCMP_Open,               /* PRQA S 3635 # Advisory R-17.12 */
    .start              = R_FCMP_Start,              /* PRQA S 3635 # Advisory R-17.12 */
    .stop               = R_FCMP_Stop,               /* PRQA S 3635 # Advisory R-17.12 */
    .close              = R_FCMP_Close,              /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet        = R_FCMP_CallbackSet,        /* PRQA S 3635 # Advisory R-17.12 */
    .clearFlagInterrupt = R_FCMP_ClearFlagInterrupt, /* PRQA S 3635 # Advisory R-17.12 */
    .clearStatusError   = R_FCMP_ClearStatusError,   /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet          = R_FCMP_StatusGet,          /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup FCMP
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize FCMP module and applies configurations.
 * Implements @ref fcmp_api_t::open.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_cfg                        Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                      FCMP module is initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_Open (fcmp_ctrl_t * const p_ctrl, fcmp_cfg_t const * const p_cfg) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                   /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_cfg);                                                                    /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                          /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN != ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    fcmp_instance_ctrl_t * p_instance_ctrl = (fcmp_instance_ctrl_t *) p_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

    /* Set configuration pointer. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Set FCMP channel and common registers base addresses. */
    fcmp_init_baseadd(p_instance_ctrl);

    /* System initialize. */
    fcmp_system_init(p_instance_ctrl);

    /* Comparator initialize. */
    fcmp_comparator_init(p_instance_ctrl);

    /* IO initialize. */
    fcmp_io_init(p_instance_ctrl);

    /* DAC initialize.*/
    fcmp_dac_init(p_instance_ctrl, p_extend->dac_data_update);

    /* Compare start type.*/
    fcmp_config_trigger(p_instance_ctrl);

    /* Enable interrupts. */
    fcmp_init_irqs(p_instance_ctrl);

    /* Mark driver as open. */
    p_instance_ctrl->open = FCMP_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Start comparison.
 * Implements @ref fcmp_api_t::start.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      FCMP is started successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_Start (fcmp_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                            /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);              /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif
    fcmp_instance_ctrl_t const * p_instance_ctrl = (fcmp_instance_ctrl_t const *) p_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */

    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if ((FCMP_COMPARE_REQUEST_SOFTWARE_TRIGGER == p_instance_ctrl->p_cfg->compare_start_type) ||
        (FCMP_COMPARE_REQUEST_COMBINED_TRIGGER == p_instance_ctrl->p_cfg->compare_start_type))
    {
        if (p_extend->config_trigger.sys_start_reg)
        {
            p_instance_ctrl->p_reg_common->FCMPCSTTRG = 1U; /* PRQA S 0662 */
        }
        else
        {
            /* Compare start request */
            p_instance_ctrl->p_reg_channel->FCMPnSTTRG = 1U; /* PRQA S 0662 */
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Stop comparison.
 * Implements @ref fcmp_api_t::stop.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      FCMP is stopped successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_Stop (fcmp_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                            /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);              /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    fcmp_instance_ctrl_t const * p_instance_ctrl = (fcmp_instance_ctrl_t const *) p_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */

    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if ((FCMP_COMPARE_REQUEST_SOFTWARE_TRIGGER == p_instance_ctrl->p_cfg->compare_start_type) ||
        (FCMP_COMPARE_REQUEST_COMBINED_TRIGGER == p_instance_ctrl->p_cfg->compare_start_type))
    {
        if (p_extend->config_trigger.sys_start_reg)
        {
            p_instance_ctrl->p_reg_common->FCMPCSPTRG = 1U; /* PRQA S 0662 */
        }
        else
        {
            /* Compare stop request */
            p_instance_ctrl->p_reg_channel->FCMPnSPTRG = 1U; /* PRQA S 0662 */
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Clear flag interrupt.
 * Implements @ref fcmp_api_t::clearFlagInterrupt.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      The interrupt flag has been cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_ClearFlagInterrupt (fcmp_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif
    fcmp_instance_ctrl_t const * p_instance_ctrl = (fcmp_instance_ctrl_t const *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear flag interrupt */
    p_instance_ctrl->p_reg_channel->FCMPnINTSTC = 1U;                                         /* PRQA S 0662 */

    return err;
}

/*******************************************************************************************************************//**
 * Clear status error.
 * Implements @ref fcmp_api_t::clearStatusError
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      The error status has been cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_ClearStatusError (fcmp_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif
    fcmp_instance_ctrl_t const * p_instance_ctrl = (fcmp_instance_ctrl_t const *) p_ctrl;     /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear All Error Status */
    p_instance_ctrl->p_reg_channel->FCMPnERRSTC = 7U;                                         /* PRQA S 0662 */

    return err;
}

/*******************************************************************************************************************//**
 *  De-initialize FCMP module and clear internal driver data.
 * Implements @ref fcmp_api_t::close.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      Successful close.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_Close (fcmp_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    fcmp_instance_ctrl_t * p_instance_ctrl = (fcmp_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear DAC Data and buffer */
    p_instance_ctrl->p_reg_channel->FCMPnDACBCLR = 1U;                                        /* PRQA S 0662 */

    /* Clear All Error Status */
    p_instance_ctrl->p_reg_channel->FCMPnERRSTC = 7U;                                         /* PRQA S 0662 */

    /* Clear flag interrupt */
    p_instance_ctrl->p_reg_channel->FCMPnINTSTC = 1U;                                         /* PRQA S 0662 */

    if ((FCMP_COMPARE_REQUEST_SOFTWARE_TRIGGER == p_instance_ctrl->p_cfg->compare_start_type) ||
        (FCMP_COMPARE_REQUEST_COMBINED_TRIGGER == p_instance_ctrl->p_cfg->compare_start_type))
    {
        if ((uint32_t) FCMP_ENABLE ==
            (uint32_t) (p_instance_ctrl->p_reg_common->FCMPCSYSTCTL & /* PRQA S 0662 */
                        ((uint32_t) 1U << p_instance_ctrl->p_cfg->channel)))
        {
            p_instance_ctrl->p_reg_common->FCMPCSPTRG = 1U;           /* PRQA S 0662 */
        }
        else
        {
            /* Compare stop request */
            p_instance_ctrl->p_reg_channel->FCMPnSPTRG = 1U; /* PRQA S 0662 */
        }
    }

    fcmp_disable_irqs(p_instance_ctrl);

    /* Mark driver as close. */
    p_instance_ctrl->open = FCMP_CLOSE;

    return err;
}

/*******************************************************************************************************************//**
 * Get the current statuses of FCMP and store them in p_status.
 * Implements @ref fcmp_api_t::statusGet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_status                     Pointer to current status structure.
 *
 * @retval FSP_SUCCESS                      Current statuses of FCMP are updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_StatusGet (fcmp_ctrl_t * const p_ctrl, fcmp_status_t * const p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);                                                                              /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_ctrl);                                                                                /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);                  /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif
    fcmp_instance_ctrl_t const * p_instance_ctrl = (fcmp_instance_ctrl_t const *) p_ctrl;                      /* PRQA S 0316 # Advisory R-11.5 */

    /* Get the result of the compare */
    p_status->output_compare = (fcmp_output_compare_t) p_instance_ctrl->p_reg_channel->FCMPnCHSTR2_b.SSDR;     /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get the Channel status */
    p_status->channel_status = (fcmp_channel_status_t) p_instance_ctrl->p_reg_channel->FCMPnCHSTR1_b.SSACT;    /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get the DAC data empty error flag */
    p_status->empty_error_status = (fcmp_error_status_t) p_instance_ctrl->p_reg_channel->FCMPnERRSTR_b.EMPF;   /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get the parity error flag */
    p_status->parity_error_status = (fcmp_error_status_t) p_instance_ctrl->p_reg_channel->FCMPnERRSTR_b.PRF;   /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get the ID error flag */
    p_status->id_error_status = (fcmp_error_status_t) p_instance_ctrl->p_reg_channel->FCMPnERRSTR_b.IDF;       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get the Comparator result interrupt flag */
    p_status->interrupt_status = (fcmp_interrupt_status_t) p_instance_ctrl->p_reg_channel->FCMPnINTSTR_b.INTF; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref fcmp_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 FCMP is not open.
 **********************************************************************************************************************/
fsp_err_t R_FCMP_CallbackSet (fcmp_ctrl_t * const          p_api_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                              void (                     * p_callback)(fcmp_callback_args_t * p_args),
                              void * const                 p_context,
                              fcmp_callback_args_t * const p_callback_memory)
{
    fsp_err_t              err             = FSP_SUCCESS;
    fcmp_instance_ctrl_t * p_instance_ctrl = (fcmp_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

#if FCMP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                               /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_callback);                                                               /* PRQA S 3432 */
    FSP_ERROR_RETURN(FCMP_OPEN == ((fcmp_instance_ctrl_t *) p_api_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    /* Store callback and context. */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup FCMP)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Initialize the base address for FCMP register.
 **********************************************************************************************************************/
static void fcmp_init_baseadd (fcmp_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 */
{
    uint8_t channel_used = (0U);

    channel_used = p_instance_ctrl->p_cfg->channel;

    /* Set base address for FCMP channel */
    switch (channel_used)
    {
        case FCMP_CHANNEL_0:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP0; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_1:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP1; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_2:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP2; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_3:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP3; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_4:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP4; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_5:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP5; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_6:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP6; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_7:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP7; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_8:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP8; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        case FCMP_CHANNEL_9:
        {
            p_instance_ctrl->p_reg_channel = (R_FCMPn_Type *) R_FCMP9; /* PRQA S 0306 # Advisory R-11.4 */
            break;
        }

        default:
        {
            /* No operation */
            break;
        }
    }

    /* Set base address for FCMP common */
    p_instance_ctrl->p_reg_common = (R_FCMPC_Type *) R_FCMPC;                                              /* PRQA S 0306 # Advisory R-11.4 */
}

/***********************************************************************************************************************
 * System initialize
 **********************************************************************************************************************/
static void fcmp_system_init (fcmp_instance_ctrl_t * p_instance_ctrl)                                      /* PRQA S 3673 */
{
    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting FCMPn Error Control Register. */
    p_instance_ctrl->p_reg_channel->FCMPnERRCTL_b.EMPEN = (uint8_t) p_extend->empty_error;                 /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnERRCTL_b.PREN  = (uint8_t) p_extend->parity_error;                /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnERRCTL_b.IDEN  = (uint8_t) p_extend->id_error;                    /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting FCMPn Interrupt Control Register 0. */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL0_b.ILHEN  = (uint8_t) p_extend->ilhen;                     /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL0_b.ILLEN  = (uint8_t) p_extend->illen;                     /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL0_b.ITHLEN = (uint8_t) p_extend->ithlen;                    /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL0_b.ITLHEN = (uint8_t) p_extend->itlhen;                    /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL0_b.INTMD  = (uint8_t) p_extend->intmd;                     /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL0_b.INTEN  = (uint8_t) p_extend->inten;                     /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting FCMPn Interrupt Control Register 1. */
    p_instance_ctrl->p_reg_channel->FCMPnINTCTL1 = (uint32_t) p_extend->dac_data_update_interrupt;         /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting FCMPn Actuator Current Control Register. */
    p_instance_ctrl->p_reg_channel->FCMPnACCCTL = (uint32_t) p_extend->actuator_current_control;           /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***********************************************************************************************************************
 * Comparator initialize
 **********************************************************************************************************************/
static void fcmp_comparator_init (fcmp_instance_ctrl_t * p_instance_ctrl)                                  /* PRQA S 3673 */
{
    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting FCMPn Comparator Channel Mode Register. */
    p_instance_ctrl->p_reg_channel->FCMPnCMPCMR_b.CMPWAIT = p_extend->cmpwait;                             /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnCMPCMR_b.DIAGMD  = (uint8_t) p_extend->self_diagnosis_mode;       /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnCMPCMR_b.CMPCHS  = (uint8_t) p_extend->analog_input;              /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnCMPCMR_b.CMPMD   = (uint8_t) p_extend->compare_mode;              /* PRQA S 0662 */

    /* Setting FCMPn Comparator Self-Diagnosis Control Register. */
    p_instance_ctrl->p_reg_channel->FCMPnCMPSDCTL_b.CMPRPLDN = (uint8_t) p_extend->cmprpldn;               /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnCMPSDCTL_b.CMPRPLUP = (uint8_t) p_extend->cmprplup;               /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnCMPSDCTL_b.CMPIPLDN = (uint8_t) p_extend->cmpipldn;               /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnCMPSDCTL_b.CMPIPLUP = (uint8_t) p_extend->cmpiplup;               /* PRQA S 0662 */
}

/***********************************************************************************************************************
 * IO initialize
 **********************************************************************************************************************/
static void fcmp_io_init (fcmp_instance_ctrl_t * p_instance_ctrl)                                          /* PRQA S 3673 */
{
    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting FCMPn IO Self-Diagnosis Control Register. */
    p_instance_ctrl->p_reg_channel->FCMPnIOSDCTL = (uint32_t) p_extend->io_init;                           /* PRQA S 0662 */
}

/***********************************************************************************************************************
 * DAC initialize
 **********************************************************************************************************************/
static void fcmp_dac_init (fcmp_instance_ctrl_t * p_instance_ctrl, fcmp_dac_data_update_t dac_data_update) /* PRQA S 3673 */
{
    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting FCMPn Actuator Current Control Configuration Register 0 */
    if (FCMP_COMPARE_MODE_1 == p_extend->compare_mode)
    {
        p_instance_ctrl->p_reg_channel->FCMPnACCCFG0_b.SLLMTYP = (uint8_t) dac_data_update.low_side_mosfet;  /* PRQA S 0662 */
        p_instance_ctrl->p_reg_channel->FCMPnACCCFG0_b.SLHMTYP = (uint8_t) dac_data_update.high_side_mosfet; /* PRQA S 0662 */
        p_instance_ctrl->p_reg_channel->FCMPnACCCFG0_b.BMDLY   = dac_data_update.boost_mosfet_delay;         /* PRQA S 0662 */
        p_instance_ctrl->p_reg_channel->FCMPnACCCFG0_b.SLBMTYP = (uint8_t) dac_data_update.boost_mosfet;     /* PRQA S 0662 */
    }

    /* Setting FCMPn DAC Configuration Register 0 */
    p_instance_ctrl->p_reg_channel->FCMPnDACCFG0_b.SLVAL = (uint8_t) dac_data_update.start_threshold;        /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnDACCFG0_b.DACVH = dac_data_update.dac_data_value_upper;             /* PRQA S 0662 */
    p_instance_ctrl->p_reg_channel->FCMPnDACCFG0_b.SLSET = (uint8_t) dac_data_update.dac_data_update_timing; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg_channel->FCMPnDACCFG0_b.DACVL = dac_data_update.dac_data_value_lower;             /* PRQA S 0662 */

    /* Setting FCMPn DAC data Update Interval Time Control Register */
    p_instance_ctrl->p_reg_channel->FCMPnDUITCTL = dac_data_update.dac_data_update_interval_time;            /* PRQA S 0662 */
}

/***********************************************************************************************************************
 * Config trigger
 **********************************************************************************************************************/
static void fcmp_config_trigger (fcmp_instance_ctrl_t * p_instance_ctrl)                                     /* PRQA S 3673 */
{
    /* Save pointer to extended configuration structure. */
    fcmp_extended_cfg_t const * p_extend = (fcmp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;   /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Get current value of FCMPC Trigger Control Register.*/
    reg_value = p_instance_ctrl->p_reg_common->FCMPCTRGCTL; /* PRQA S 0662 */

    /* Setting FCMPC Trigger Control Register. */
    if (p_extend->config_trigger.ext_start_trg)
    {
        reg_value |= (1UL << (p_instance_ctrl->p_cfg->channel));  /* Set bit for target channel */
    }
    else
    {
        reg_value &= ~(1UL << (p_instance_ctrl->p_cfg->channel)); /* Clear bit for target channel */
    }

    p_instance_ctrl->p_reg_common->FCMPCTRGCTL = reg_value;       /* PRQA S 0662 */

    /* Get current value of FCMPC Trigger Control Register.*/
    reg_value = p_instance_ctrl->p_reg_common->FCMPCSYSTCTL;      /* PRQA S 0662 */

    /* Setting FCMPC Trigger Control Register. */
    if (p_extend->config_trigger.sys_start_reg)
    {
        reg_value |= (1UL << (p_instance_ctrl->p_cfg->channel));  /* Set bit for target channel */
    }
    else
    {
        reg_value &= ~(1UL << (p_instance_ctrl->p_cfg->channel)); /* Clear bit for target channel */
    }

    p_instance_ctrl->p_reg_common->FCMPCSYSTCTL = reg_value;      /* PRQA S 0662 */
}

/***********************************************************************************************************************
 * Enable interrupts for FCMP module.
 **********************************************************************************************************************/
static void fcmp_init_irqs (fcmp_instance_ctrl_t * p_instance_ctrl)
{
    fcmp_cfg_t const * p_cfg = (fcmp_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Check validity of the parameters */
    if ((FSP_INVALID_VECTOR != p_cfg->fcmp_int_req_irq) && ((IRQn_Type) 0 <= p_cfg->fcmp_int_req_irq)) /* PRQA S 4332 */
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->fcmp_int_req_irq, p_cfg->fcmp_int_req_ipl, p_instance_ctrl);
    }
}

/***********************************************************************************************************************
 * Disable interrupts for FCMP module.
 **********************************************************************************************************************/
static void fcmp_disable_irqs (fcmp_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 */
{
    fcmp_cfg_t const * p_cfg = (fcmp_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Check validity of the parameters */
    if ((FSP_INVALID_VECTOR != p_cfg->fcmp_int_req_irq) && ((IRQn_Type) 0 <= p_cfg->fcmp_int_req_irq)) /* PRQA S 4332 */
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->fcmp_int_req_irq);
    }
}

/***********************************************************************************************************************
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to FCMP instance control block.
 * @param[in]     event      Event code.
 **********************************************************************************************************************/
static void fcmp_call_callback (fcmp_instance_ctrl_t * p_ctrl, fcmp_event_t event) /* PRQA S 3673 */
{
    fcmp_instance_ctrl_t const * p_instance_ctrl = (fcmp_instance_ctrl_t const *) p_ctrl;

    /* Setup parameters for the user-supplied callback function. */
    fcmp_callback_args_t callback_args;

    /* Store callback arguments in non-secure memory and can be accessed by a non-secure callback function. */
    fcmp_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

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

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fcmp_comparator_result_isr (void) /* PRQA S 1503 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    fcmp_instance_ctrl_t * p_instance_ctrl = (fcmp_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    fcmp_event_t event = FCMP_EVENT_COMPARATOR_RESULT;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        fcmp_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* PRQA S 1503 -- */
