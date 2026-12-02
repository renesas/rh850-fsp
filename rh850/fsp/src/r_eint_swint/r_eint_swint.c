/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_eint_swint.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "r_eint_swint_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SINT" in ASCII, used to determine if channel is open. */
#define EINT_SWINT_OPEN                   (0x4FDBD1CU)

/* Offset of address between each channel */
#define EINT_SWINT_EINT_ADDRESS_OFFSET    (0x04U)

/* Number of valid channel */
#define EINT_SWINT_VALID_CHANNEL          (0x0FU)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* Interrupt handlers */
BSP_INTERRUPT_ATTRIBUTE void eint_swint_func_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* Internal helper functions */
static void eint_swint_call_callback(eint_swint_instance_ctrl_t * p_ctrl, eint_swint_event_t event);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup EINT_SWINT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* Software interrupt interface */
eint_swint_api_t const g_eint_swint_api = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = &R_EINT_SwInt_Open,
    .swTrigger   = &R_EINT_SwInt_Trigger,
    .callbackSet = &R_EINT_SwInt_CallbackSet,
    .statusGet   = &R_EINT_SwInt_StatusGet,
    .close       = &R_EINT_SwInt_Close
};

/*******************************************************************************************************************//**
 * Opens the Software Interrupt Instance.
 *
 * @retval  FSP_SUCCESS                       The software interrupt intitialize successfull.
 * @retval  FSP_ERR_ALREADY_OPEN              Module is already open.
 * @retval  FSP_ERR_IP_CHANNEL_NOT_PRESENT    Channel is not available on this MCU.
 * @retval  FSP_ERR_ASSERTION                 Parameter check failure due to one or more reasons below:
 *                                            1. p_api_ctrl or p_cfg is NULL.
 *                                            2. Callback parameter is NULL.
 *                                            3. Invalid IRQ number assigned
 **********************************************************************************************************************/
fsp_err_t R_EINT_SwInt_Open (eint_swint_ctrl_t * const p_api_ctrl, eint_swint_cfg_t const * const p_cfg)         /* PRQA S 1505 # Advisory R-8.7 */
{
    eint_swint_instance_ctrl_t * p_ctrl = (eint_swint_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0316 # Advisory R-11.5 */

#if EINT_SWINT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl != NULL);                                                                              /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(p_cfg != NULL);                                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT((p_cfg->irq ==                                                                                    /* PRQA S 3344, 3432, 4332, 4502, 4532 # DP_MSR_R-14.4_UC1, DP_MSR_R-20.7_UC1, Advisory R-10.5, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */
                INTEINTSW0_IRQn) ||
               (p_cfg->irq == INTEINTSW1_IRQn) || (p_cfg->irq == INTEINTSW2_IRQn) || (p_cfg->irq == INTEINTSW3_IRQn));
    FSP_ERROR_RETURN(EINT_SWINT_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);                                     /* PRQA S 1843, 3432 # DP_MSR_R-10.4_UC1, DP_MSR_R-20.7_UC1 */

    FSP_ERROR_RETURN(0U != (EINT_SWINT_VALID_CHANNEL & (1U << p_cfg->channel)), FSP_ERR_IP_CHANNEL_NOT_PRESENT); /* PRQA S 1821, 3344, 3432, 4532, 4543 # DP_MSR_R-10.4_UC1, DP_MSR_R-14.4_UC1, DP_MSR_R-20.7_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */
#endif

    p_ctrl->p_reg =                                                                                              /* PRQA S 0306, 1891 # Advisory R-11.4, DP_MSR_R-10.7_UC1 */
                    (uint8_t *) ((uint32_t) R_EINT_BASE +                                                        /* PRQA S 0306 # Advisory R-11.4 */
                                 ((uint32_t) p_cfg->channel * (uint32_t) EINT_SWINT_EINT_ADDRESS_OFFSET));       /* PRQA S 0306 # Advisory R-11.4 */

    /* Record the pointer to the configuration structure for later use */
    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Clear all SW trigger interrupt before Open */
    while (0U != *((volatile uint8_t *) (p_ctrl->p_reg)))
    {
        /* Clear all SW trigger interrupts */
        *((volatile uint8_t *) (p_ctrl->p_reg)) = 0x00U;

        /* Dummy read and sync */
        BSP_INT_IOREG_DUMMY_READ_SYNCP(*((volatile uint8_t *) (p_ctrl->p_reg))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    /* Enable configured Irq */
    R_BSP_IrqCfgEnable(p_cfg->irq, p_cfg->ipl, p_ctrl);

    p_ctrl->open = EINT_SWINT_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Trigger an software interrupt
 *
 *
 * @retval  FSP_SUCCESS             Channel was reset successfully.
 * @retval  FSP_ERR_ASSERTION       p_api_ctrl is NULL.
 * @retval  FSP_ERR_NOT_OPEN        Handle is not initialized.  Call R_EINT_SwInt_Open to initialize the control block.
 *
 * @note A callback will not be invoked in case an in-progress transfer gets aborted by calling this API.
 **********************************************************************************************************************/
fsp_err_t R_EINT_SwInt_Trigger (eint_swint_ctrl_t * const p_api_ctrl)                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    eint_swint_instance_ctrl_t const * p_ctrl = (eint_swint_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (EINT_SWINT_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(EINT_SWINT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                         /* PRQA S 1843 # DP_MSR_R-10.4_UC1 */
#endif

    /* Trigger SW interrupt */
    *((volatile uint8_t *) (p_ctrl->p_reg)) = (uint8_t) 0x01U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 * Implements st_eint_swint_api::callbackSet
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EINT_SwInt_CallbackSet (eint_swint_ctrl_t * const          p_api_ctrl,                                /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                           * p_callback)(eint_swint_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                    void const * const                 p_context,
                                    eint_swint_callback_args_t * const p_callback_memory)
{
    eint_swint_instance_ctrl_t * p_ctrl = (eint_swint_instance_ctrl_t *) p_api_ctrl;                              /* PRQA S 0316 # Advisory R-11.5 */

#if (EINT_SWINT_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_callback != NULL);
    FSP_ERROR_RETURN(EINT_SWINT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 1843 # DP_MSR_R-10.4_UC1 */
#endif

    /* Store callback and context */
    p_ctrl->p_callback = p_callback;

    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides driver status.
 *
 * @retval     FSP_SUCCESS                   Status stored in p_status.
 * @retval     FSP_ERR_ASSERTION             NULL pointer.
 **********************************************************************************************************************/
fsp_err_t R_EINT_SwInt_StatusGet (eint_swint_ctrl_t * const p_api_ctrl, eint_swintr_status_t * p_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    eint_swint_instance_ctrl_t const * p_ctrl = (eint_swint_instance_ctrl_t const *) p_api_ctrl;         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if EINT_SWINT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_status != NULL);
#endif

    p_status->open = (EINT_SWINT_OPEN == p_ctrl->open);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the software interrupt
 *
 * @retval  FSP_SUCCESS         Device closed without issue.
 * @retval  FSP_ERR_ASSERTION   p_api_ctrl is NULL.
 * @retval  FSP_ERR_NOT_OPEN    Handle is not initialized.  Call R_EINT_SwInt_Open to initialize the control block.
 *
 * @note A callback will not be invoked in case an in-progress transfer gets aborted by calling this API.
 **********************************************************************************************************************/
fsp_err_t R_EINT_SwInt_Close (eint_swint_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    eint_swint_instance_ctrl_t * p_ctrl = (eint_swint_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (EINT_SWINT_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ERROR_RETURN(EINT_SWINT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Clear all SW trigger interrupts */
    while (0U != *((volatile uint8_t *) (p_ctrl->p_reg)))
    {
        *((volatile uint8_t *) (p_ctrl->p_reg)) = 0x00U;

        /* Dummy read and sync */
        BSP_INT_IOREG_DUMMY_READ_SYNCP(*((volatile uint8_t *) (p_ctrl->p_reg))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */
    }

    /* Disable interrupt */
    R_BSP_IrqDisable(p_ctrl->p_cfg->irq);

    p_ctrl->open = 0x00U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup EINT_SWINT)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]       p_ctrl      Pointer to Software interrupt instance control block
 * @param[in]       event       The event code to pass to the callback.
 **********************************************************************************************************************/
static void eint_swint_call_callback (eint_swint_instance_ctrl_t * p_ctrl, eint_swint_event_t event) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Initialization */
    eint_swint_callback_args_t args;

    eint_swint_callback_args_t * p_args = p_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->event     = event;
    p_args->p_context = p_ctrl->p_context;

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Error and event interrupt routine.
 *
 * This function implements the Software Interrupt (EINT0 interrupt).
 *
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void eint_swint_func_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    eint_swint_instance_ctrl_t * p_ctrl = (eint_swint_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear SW trigger interrupt */
    *((volatile uint8_t *) (p_ctrl->p_reg)) = (uint8_t) 0x00U;

    /* Dummy read and sync */
    BSP_INT_IOREG_DUMMY_READ_SYNCP(*((volatile uint8_t *) (p_ctrl->p_reg))); /* PRQA S 0662, 3469 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.9 */

    /* Call user callback if configured */
    eint_swint_call_callback(p_ctrl, EINT_SWINT_ISR_COMPLETED);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
