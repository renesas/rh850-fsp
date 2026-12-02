/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "r_ipi.h"

/**********************************************************************************************************************
 * Macro definitions
 *********************************************************************************************************************/

/* "RIPI" in ASCII.  Used to determine if the control block is open. */
#define IPI_OPEN                 (0x52495049U)

/* Common macro to enable and clear bit */
#define IPI_CLEAR_ALL            (0xFFU)
#define IPI_DISABLE_ALL          (0x0U)

/* Number of IPI channels */
#define IPI_PRV_CHANNEL_COUNT    (0x4U)

/**********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Private function prototypes
 *********************************************************************************************************************/

#if (IPI_CFG_PARAM_CHECKING_ENABLE)
static fsp_err_t r_ipi_common_parameter_checking(ipi_instance_ctrl_t const * const p_ctrl);

#endif

static void r_ipi_call_callback(ipi_instance_ctrl_t const * p_ctrl, ipi_event_t event);

/**********************************************************************************************************************
 * ISR prototypes
 *********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void ipi_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */

/**********************************************************************************************************************
 * Private global variables
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Global variables
 *********************************************************************************************************************/

const ipi_api_t g_ipi_on_ipi =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open          = R_IPI_Open,          /* PRQA S 3635 # Advisory R-17.12 */
    .eventGenerate = R_IPI_EventGenerate, /* PRQA S 3635 # Advisory R-17.12 */
    .eventCancel   = R_IPI_EventCancel,   /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet   = R_IPI_CallbackSet,   /* PRQA S 3635 # Advisory R-17.12 */
    .close         = R_IPI_Close,         /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/******************************************************************************************************************//**
 * @addtogroup IPI
 * @{
 *********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Public Functions
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * Configures the IPI driver channel based on the input configuration.
 *
 * @note Call from the PE that owns this instance.
 *
 * Implements @ref ipi_api_t::open.
 *
 * @retval  FSP_SUCCESS                     Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION               Pointer to IPI control block or configuration structure is NULL.
 * @retval  FSP_ERR_INVALID_CHANNEL         The requested channel does not exist on this MCU.
 * @retval  FSP_ERR_ALREADY_OPEN            Control block has already been opened. Call close() then open() to
 *                                          reconfigure.
 * @return                                  See @ref RENESAS_ERROR_CODES or functions called by this function for
 *                                          other possible return codes.
 *********************************************************************************************************************/
fsp_err_t R_IPI_Open (ipi_ctrl_t * const p_api_ctrl, ipi_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    ipi_instance_ctrl_t      * p_ctrl = (ipi_instance_ctrl_t *) p_api_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */
    ipi_extended_cfg_t const * p_extend;

#if IPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    p_extend = (ipi_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);
    FSP_ERROR_RETURN(p_ctrl->open != IPI_OPEN, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initialize control block */
    p_ctrl->p_reg = (R_IPIR_Type *) R_IPIR;                               /* PRQA S 0306 # Advisory R-11.4 */
    p_ctrl->p_cfg = p_cfg;
    p_extend      = (ipi_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if IPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(0U == ((uint8_t) p_extend->enable_pe & (uint8_t) ~BSP_FEATURE_IPI_VALID_PE),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_cfg->channel < IPI_PRV_CHANNEL_COUNT, FSP_ERR_INVALID_CHANNEL);
#endif

    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;
    uint32_t ch = p_cfg->channel;

    /* Clear all the interrupt requests and sources. */
    p_ctrl->p_reg->CH[ch].FCLRS = IPI_CLEAR_ALL;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Allow interrupts from enable_pe. */
    p_ctrl->p_reg->CH[ch].ENS = (uint8_t) p_extend->enable_pe; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable IRQ if it is set */
    if (BSP_IRQ_DISABLED != p_cfg->ipl)
    {
        R_BSP_IrqCfgEnable(p_cfg->irq, p_cfg->ipl, p_ctrl);
    }

    /* Mark the control block as open */
    p_ctrl->open = IPI_OPEN;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Triggers an interrupt with the specified event bit set over the configured IPI channel.
 *
 * @note Call from the PE that owns this instance.
 *
 * Implements @ref ipi_api_t::eventGenerate.
 *
 * @retval  FSP_SUCCESS                  Event request set successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     Event request is invalid.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_IN_USE               A previous request to one of the destination PEs is still pending.
 * @return                               See @ref RENESAS_ERROR_CODES or functions called by this function for
 *                                       other possible return codes.
 *********************************************************************************************************************/
fsp_err_t R_IPI_EventGenerate (ipi_ctrl_t * const p_api_ctrl, ipi_generate_event_t event) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    ipi_instance_ctrl_t const * p_ctrl = (ipi_instance_ctrl_t const *) p_api_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */
#if IPI_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = r_ipi_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Event must be support valid PE. */
    FSP_ERROR_RETURN(0U == ((uint32_t) event & ~BSP_FEATURE_IPI_VALID_REQ), FSP_ERR_INVALID_ARGUMENT);

    /* Event must not be empty at least one receive PE must be specified */
    FSP_ERROR_RETURN(0U != ((uint32_t) event & BSP_FEATURE_IPI_VALID_REQ), FSP_ERR_INVALID_ARGUMENT);
#endif

    ipi_cfg_t const * p_cfg = p_ctrl->p_cfg;
    uint32_t          ch    = p_cfg->channel;

    /* Extract request and cancel masks from event parameter */
    uint8_t interrupt_request = (uint8_t) ((uint32_t) event & BSP_FEATURE_IPI_VALID_REQ);

    /* Interrupt request operation */
    if (interrupt_request != 0U)
    {
        uint8_t current_req = p_ctrl->p_reg->CH[ch].REQS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        FSP_ERROR_RETURN(0U == (current_req & interrupt_request), FSP_ERR_IN_USE);

        p_ctrl->p_reg->CH[ch].REQS = interrupt_request;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Cancels pending IPI interrupt requests for the specified destination core on the configured IPI channel.
 *
 * @note Call from the PE that owns this instance.
 *
 * Implements @ref ipi_api_t::eventCancel.
 *
 * @retval  FSP_SUCCESS                  Event cancel set successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     Event cancel is invalid.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @return                               See @ref RENESAS_ERROR_CODES or functions called by this function for
 *                                       other possible return codes.
 *********************************************************************************************************************/
fsp_err_t R_IPI_EventCancel (ipi_ctrl_t * const p_api_ctrl, ipi_generate_event_t event) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    ipi_instance_ctrl_t const * p_ctrl = (ipi_instance_ctrl_t const *) p_api_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */
#if IPI_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = r_ipi_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Event must be support valid PE. */
    FSP_ERROR_RETURN(0U == ((uint32_t) event & ~BSP_FEATURE_IPI_VALID_REQ), FSP_ERR_INVALID_ARGUMENT);

    /* Event must not be empty at least one receive PE must be specified */
    FSP_ERROR_RETURN(0U != ((uint32_t) event & BSP_FEATURE_IPI_VALID_REQ), FSP_ERR_INVALID_ARGUMENT);
#endif

    ipi_cfg_t const * p_cfg = p_ctrl->p_cfg;
    uint32_t          ch    = p_cfg->channel;

    /* Extract cancel masks from event parameter */
    uint8_t cancel_interrupt_request =
        (uint8_t) (((uint32_t) event & BSP_FEATURE_IPI_VALID_REQ));

    /* Cancel interrupt request operation */
    p_ctrl->p_reg->CH[ch].RCLRS = cancel_interrupt_request; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 *
 * @note Call from the PE that owns this instance.
 *
 * Implements @ref ipi_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to IPI control block or callback is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @return                               See @ref RENESAS_ERROR_CODES or functions called by this function for
 *                                       other possible return codes.
 *********************************************************************************************************************/
fsp_err_t R_IPI_CallbackSet (ipi_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                             void (                    * p_callback)(ipi_callback_args_t * p_args),
                             void * const                p_context,
                             ipi_callback_args_t * const p_callback_memory)
{
    ipi_instance_ctrl_t * p_ctrl = (ipi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if IPI_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = r_ipi_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check for null parameters */
    FSP_ASSERT(NULL != p_callback);
#endif
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Closes the IPI driver.
 *
 * @note Call from the PE that owns this instance.
 *
 * Implements @ref ipi_api_t::close.
 *
 * @retval  FSP_SUCCESS              Channel successfully closed.
 * @retval  FSP_ERR_ASSERTION        Pointer to IPI control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes.
 *
 *********************************************************************************************************************/
fsp_err_t R_IPI_Close (ipi_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    ipi_instance_ctrl_t * p_ctrl = (ipi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if IPI_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = r_ipi_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif
    ipi_cfg_t const * p_cfg = p_ctrl->p_cfg;
    uint32_t          ch    = p_cfg->channel;

    /* Clear all pending requests */
    p_ctrl->p_reg->CH[ch].RCLRS = IPI_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable all PE interrupt enables */
    p_ctrl->p_reg->CH[ch].ENS = IPI_DISABLE_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear all pending flags and requests */
    p_ctrl->p_reg->CH[ch].FCLRS = IPI_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (BSP_IRQ_DISABLED != p_cfg->ipl)
    {
        R_BSP_IrqDisable(p_cfg->irq);
        R_FSP_IsrContextSet(p_cfg->irq, NULL);
    }

    /* Mark the channel not open so other APIs cannot use it. */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * @} (end addtogroup IPI)
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Private Functions
 *********************************************************************************************************************/

#if (IPI_CFG_PARAM_CHECKING_ENABLE)

/******************************************************************************************************************//**
 * Verifies the control structure is not NULL and the module is open. This reduces code size when parameter checking is
 * enabled.
 *
 * @param[in] p_ctrl                    Pointer to the control block for the channel
 *
 * @retval FSP_SUCCESS                  No error detected.
 * @retval FSP_ERR_ASSERTION            NULL input argument.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 *********************************************************************************************************************/
static fsp_err_t r_ipi_common_parameter_checking (ipi_instance_ctrl_t const * const p_ctrl)
{
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(IPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    return FSP_SUCCESS;
}

#endif

/******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to IPI instance control block
 * @param[in]     event      Event code
 *********************************************************************************************************************/
static void r_ipi_call_callback (ipi_instance_ctrl_t const * p_ctrl, ipi_event_t event)
{
    ipi_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    ipi_callback_args_t * p_args = p_ctrl->p_callback_memory;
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

    ipi_cfg_t const * p_cfg = p_ctrl->p_cfg;
    p_args->channel   = p_cfg->channel;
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

/**********************************************************************************************************************
 * Interrupt service routines
 *********************************************************************************************************************/

/******************************************************************************************************************//**
 * IPI general ISR.
 *
 * @retval    none
 *********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ipi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Recover ISR context saved in open. */
    ipi_instance_ctrl_t const * p_ctrl = (ipi_instance_ctrl_t const *) R_FSP_IsrContextGet(irq); /* PRQA S 0316, 3678 # Advisory R-11.5, R-8.13 */
    ipi_cfg_t const           * p_cfg  = p_ctrl->p_cfg;
    uint32_t ch = p_cfg->channel;

    uint32_t ipi_status_temp = p_ctrl->p_reg->CH[ch].FLGS;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check for other errors and generated events */
    ipi_event_t event = (ipi_event_t) (ipi_status_temp & BSP_FEATURE_IPI_VALID_REQ);             /* PRQA S 4342, 4394 # Advisory R-10.5, DP_MSR_R-10.8_UC1 */
    if (0U != (uint32_t) event)
    {
        /* Clear out set events */
        p_ctrl->p_reg->CH[ch].FCLRS = (uint8_t) event;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call callback */
        r_ipi_call_callback(p_ctrl, event);
    }

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
