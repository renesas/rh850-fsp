/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_spi.h"               /* PRQA S 0380 # Required R-1.1-C99 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** Module open marker for PMIC SPI transport. */
#define RM_PMIC_SPI_OPEN    (0x504D5350U) /* PRQA S 1710 # Advisory R-4.5 */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static fsp_err_t rm_pmic_spi_wait(pmic_spi_instance_ctrl_t * const p_ctrl);
static fsp_err_t rm_pmic_spi_transfer_claim(pmic_spi_instance_ctrl_t * const p_ctrl);
static void      rm_pmic_spi_transfer_release(pmic_spi_instance_ctrl_t * const p_ctrl);
static void      rm_pmic_spi_transfer_fault(pmic_spi_instance_ctrl_t * const p_ctrl);
static bool      rm_pmic_spi_terminal_event(spi_event_t const event);

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * PMIC SPI transport API instance.
 **********************************************************************************************************************/
pmic_transport_api_t const g_pmic_transport_on_pmic_spi = /* PRQA S 1502 # Published object */
{
    .open     = RM_PMIC_SPI_Open,                         /* PRQA S 3635 # Advisory R-17.12 */
    .close    = RM_PMIC_SPI_Close,                        /* PRQA S 3635 # Advisory R-17.12 */
    .transfer = RM_PMIC_SPI_Transfer,                     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_SPI_TRANSPORT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Open the PMIC SPI transport instance.
 *
 * This function opens the configured SPI instance, installs the PMIC SPI callback, and initializes runtime transfer
 * state.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC SPI transport control block.
 * @param[in]     p_cfg                Pointer to PMIC SPI transport configuration.
 *
 * @retval FSP_SUCCESS                 PMIC SPI transport was opened successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        PMIC SPI transport is already open.
 * @return                            Other SPI driver-specific error code.
 *
 * @note The configuration and SPI instance referenced by @p p_cfg must remain valid while this transport is open.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_SPI_Open (pmic_transport_ctrl_t * const p_api_ctrl, pmic_transport_cfg_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if RM_PMIC_TRANSPORT_ON_SPI_CFG_PARAM_CHECKING_ENABLE

    /* Reject incomplete configuration before accessing the extended settings. */
    FSP_ASSERT(NULL != p_api_ctrl);                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_spi_instance_ctrl_t      * p_ctrl   = (pmic_spi_instance_ctrl_t *) p_api_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */
    pmic_spi_extended_cfg_t const * p_extend = (pmic_spi_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_TRANSPORT_ON_SPI_CFG_PARAM_CHECKING_ENABLE

    /* The SPI transport requires a complete SPI instance and callback support. */
    FSP_ERROR_RETURN(RM_PMIC_SPI_OPEN != p_ctrl->open, (FSP_ERR_ALREADY_OPEN)); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend);                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_spi_instance);                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_spi_instance->p_api);                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_spi_instance->p_api->open);                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_spi_instance->p_api->close);                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_spi_instance->p_api->writeRead);             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_spi_instance->p_api->callbackSet);           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Initialize runtime transfer state before opening the lower SPI driver. */
    p_ctrl->p_cfg                = p_cfg;
    p_ctrl->p_spi_instance       = p_extend->p_spi_instance;
    p_ctrl->transfer_done        = false;
    p_ctrl->transfer_in_progress = false;
    p_ctrl->faulted              = false;
    p_ctrl->closing              = false;
    p_ctrl->spi_event            = (spi_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */

    p_ctrl->timeout_ms = RM_PMIC_SPI_DEFAULT_TIMEOUT_MS;

    if (0U != p_extend->timeout_ms)
    {
        p_ctrl->timeout_ms = p_extend->timeout_ms;
    }

    /* Open the configured SPI driver before registering the PMIC transport callback. */
    fsp_err_t err = p_extend->p_spi_instance->p_api->open(p_extend->p_spi_instance->p_ctrl,
                                                          p_extend->p_spi_instance->p_cfg);
    if (FSP_SUCCESS != err)
    {
        p_ctrl->p_cfg          = NULL;
        p_ctrl->p_spi_instance = NULL;
        p_ctrl->timeout_ms     = 0U;

        return err;
    }

    /* Route SPI terminal events back to this transport instance. */
    err = p_extend->p_spi_instance->p_api->callbackSet(p_extend->p_spi_instance->p_ctrl,
                                                       rm_pmic_spi_callback, /* PRQA S 3635 # Advisory R-17.12 */
                                                       p_ctrl,
                                                       NULL);

    if (FSP_SUCCESS != err)
    {
        (void) p_extend->p_spi_instance->p_api->close(p_extend->p_spi_instance->p_ctrl);
        p_ctrl->p_cfg          = NULL;
        p_ctrl->p_spi_instance = NULL;

        return err;
    }

    /* Mark the transport open only after the SPI driver and callback are ready. */
    p_ctrl->open = RM_PMIC_SPI_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Close the PMIC SPI transport instance.
 *
 * This function closes the configured SPI instance and clears the PMIC SPI transport runtime state.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC SPI transport control block.
 *
 * @retval FSP_SUCCESS                 PMIC SPI transport was closed successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC SPI transport is not open.
 * @retval FSP_ERR_IN_USE              A transfer is in progress or close is already in progress.
 * @return                            Other SPI driver-specific close error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_SPI_Close (pmic_transport_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if RM_PMIC_TRANSPORT_ON_SPI_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid control block before accessing transport state. */
    FSP_ASSERT(NULL != p_api_ctrl);                                              /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_spi_instance_ctrl_t * p_ctrl = (pmic_spi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_TRANSPORT_ON_SPI_CFG_PARAM_CHECKING_ENABLE

    /* Close is valid only for an opened transport instance. */
    FSP_ERROR_RETURN(RM_PMIC_SPI_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Prevent close from racing with an active transfer. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    bool const transport_in_use = (p_ctrl->transfer_in_progress) || (p_ctrl->closing);
    if (false == transport_in_use)
    {
        p_ctrl->closing = true;
    }

    FSP_CRITICAL_SECTION_EXIT;
    FSP_ERROR_RETURN(false == transport_in_use, (FSP_ERR_IN_USE)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Close the lower SPI driver before clearing transport state. */
    fsp_err_t err = p_ctrl->p_spi_instance->p_api->close(p_ctrl->p_spi_instance->p_ctrl);
    if (FSP_SUCCESS != err)
    {
        FSP_CRITICAL_SECTION_ENTER;
        p_ctrl->closing = false;
        FSP_CRITICAL_SECTION_EXIT;

        return err;
    }

    /* Reset the transport instance to the same state as static initialization. */
    p_ctrl->open                 = 0U;
    p_ctrl->p_cfg                = NULL;
    p_ctrl->p_spi_instance       = NULL;
    p_ctrl->transfer_done        = false;
    p_ctrl->transfer_in_progress = false;
    p_ctrl->faulted              = false;
    p_ctrl->closing              = false;
    p_ctrl->spi_event            = (spi_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
    p_ctrl->timeout_ms           = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Transfer one full-duplex SPI frame and wait for completion.
 *
 * @note After a timeout the transport is faulted. Close and reopen it to recover.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC SPI transport control block.
 * @param[in]     p_tx                 Pointer to transmit buffer.
 * @param[in]     tx_length            Number of bytes to transmit.
 * @param[out]    p_rx                 Pointer to receive buffer.
 * @param[in]     rx_length            Number of bytes to receive. Must match @p tx_length.
 *
 * @retval FSP_SUCCESS                 Transfer completed successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT    Transfer parameters are invalid.
 * @retval FSP_ERR_NOT_OPEN            PMIC SPI transport is not open.
 * @retval FSP_ERR_IN_USE              A transfer or close operation is already in progress.
 * @retval FSP_ERR_ABORTED             Transfer completed with an error event or transport is faulted.
 * @retval FSP_ERR_TIMEOUT             Transfer did not complete before the configured timeout.
 * @return                            Other SPI driver-specific transfer error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_SPI_Transfer (pmic_transport_ctrl_t * const p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                uint8_t const * const         p_tx,
                                uint32_t const                tx_length,
                                uint8_t * const               p_rx,
                                uint32_t const                rx_length)
{
#if RM_PMIC_TRANSPORT_ON_SPI_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid full-duplex transfer parameters before using the SPI driver. */
    FSP_ERROR_RETURN(NULL != p_api_ctrl, (FSP_ERR_INVALID_ARGUMENT));                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_tx, (FSP_ERR_INVALID_ARGUMENT));                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_rx, (FSP_ERR_INVALID_ARGUMENT));                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN((0U != tx_length) && (tx_length == rx_length), (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#else
    FSP_PARAMETER_NOT_USED(rx_length);                                                           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_spi_instance_ctrl_t * p_ctrl = (pmic_spi_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_TRANSPORT_ON_SPI_CFG_PARAM_CHECKING_ENABLE

    /* Transfers are valid only after the transport instance is open. */
    FSP_ERROR_RETURN(RM_PMIC_SPI_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Claim exclusive access before starting the SPI transaction. */
    fsp_err_t err = rm_pmic_spi_transfer_claim(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* The PMIC device layer prepares the protocol frame, this layer transfers bytes only. */
    err = p_ctrl->p_spi_instance->p_api->writeRead(p_ctrl->p_spi_instance->p_ctrl,
                                                   p_tx,
                                                   p_rx,
                                                   tx_length,
                                                   SPI_BIT_WIDTH_8_BITS);
    if (FSP_SUCCESS != err)
    {
        rm_pmic_spi_transfer_release(p_ctrl);

        return err;
    }

    /* Wait for the SPI callback to report completion, error, or timeout. */
    err = rm_pmic_spi_wait(p_ctrl);

    /* On timeout, the driver remains locked in a faulted state and must be closed and reopened to recover. */
    if (FSP_ERR_TIMEOUT != err)
    {
        rm_pmic_spi_transfer_release(p_ctrl);
    }

    return err;
}

/** @} (end addtogroup RM_PMIC_SPI) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * SPI callback used by the PMIC SPI transport.
 *
 * This callback records terminal SPI events while a PMIC SPI transfer is active.
 *
 * @param[in] p_args                   Pointer to SPI callback arguments.
 **********************************************************************************************************************/
void rm_pmic_spi_callback (spi_callback_args_t * p_args) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    /* Ignore callbacks that are not associated with this transport instance. */
    if ((NULL != p_args) && (NULL != p_args->p_context))
    {
        pmic_spi_instance_ctrl_t * p_ctrl = (pmic_spi_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */

        /* Record only terminal events for the active transfer. */
        if ((p_ctrl->transfer_in_progress) && (rm_pmic_spi_terminal_event(p_args->event)))
        {
            p_ctrl->spi_event     = p_args->event;
            p_ctrl->transfer_done = true;
        }
    }
}

/*******************************************************************************************************************//**
 * Wait for a terminal SPI event.
 *
 * This function waits until the SPI callback reports a terminal event or the configured timeout expires.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC SPI transport control block.
 *
 * @retval FSP_SUCCESS                 SPI transfer completed successfully.
 * @retval FSP_ERR_TIMEOUT             No terminal event was received before timeout.
 * @retval FSP_ERR_ABORTED             A terminal SPI error event was received.
 *
 * @note On timeout, the transport is marked faulted.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_spi_wait (pmic_spi_instance_ctrl_t * const p_ctrl)
{
    /* Timeout is counted in milliseconds using the configured transport timeout. */
    uint32_t timeout = p_ctrl->timeout_ms;
    while ((!p_ctrl->transfer_done) && (0U != timeout))
    {
        timeout--;
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
    }

    /* A timed-out transfer leaves the transport in a faulted state. */
    if (false == p_ctrl->transfer_done)
    {
        rm_pmic_spi_transfer_fault(p_ctrl);

        return FSP_ERR_TIMEOUT;
    }

    /* Any terminal event other than transfer complete is reported as aborted. */
    if (SPI_EVENT_TRANSFER_COMPLETE != p_ctrl->spi_event)
    {
        return FSP_ERR_ABORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Claim exclusive use of the PMIC SPI transport.
 *
 * This function prevents concurrent transfer and close operations.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC SPI transport control block.
 *
 * @retval FSP_SUCCESS                 Transport was claimed successfully.
 * @retval FSP_ERR_IN_USE              A transfer or close operation is already in progress.
 * @retval FSP_ERR_ABORTED             Transport is in a faulted state.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_spi_transfer_claim (pmic_spi_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Transfer ownership is protected from callback and close state changes. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    if ((p_ctrl->transfer_in_progress) || (p_ctrl->closing))
    {
        err = FSP_ERR_IN_USE;
    }
    else if (p_ctrl->faulted)
    {
        err = FSP_ERR_ABORTED;
    }
    else
    {
        /* Start a new transfer with a clean completion state. */
        p_ctrl->transfer_done        = false;
        p_ctrl->transfer_in_progress = true;
        p_ctrl->spi_event            = (spi_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * Release exclusive use of the PMIC SPI transport.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC SPI transport control block.
 **********************************************************************************************************************/
static void rm_pmic_spi_transfer_release (pmic_spi_instance_ctrl_t * const p_ctrl)
{
    /* Release the active transfer claim. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    p_ctrl->transfer_in_progress = false;
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Mark the PMIC SPI transport as faulted.
 *
 * After this function is called, subsequent transfer claims fail until the transport is closed and opened again.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC SPI transport control block.
 **********************************************************************************************************************/
static void rm_pmic_spi_transfer_fault (pmic_spi_instance_ctrl_t * const p_ctrl)
{
    /* Block further transfers until the transport is closed and reopened. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    p_ctrl->faulted              = true;
    p_ctrl->transfer_in_progress = false;
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Check whether an SPI event terminates the active transfer.
 *
 * @param[in] event                    SPI event to check.
 *
 * @retval true                        Event is a terminal transfer event.
 * @retval false                       Event is not a terminal transfer event.
 **********************************************************************************************************************/
static bool rm_pmic_spi_terminal_event (spi_event_t const event)
{
    bool result;

    switch (event)
    {
        /* Completion, abort, and SPI error events terminate the active PMIC transfer. */
        case SPI_EVENT_TRANSFER_COMPLETE:
        case SPI_EVENT_TRANSFER_ABORTED:
        case SPI_EVENT_ERR_MODE_FAULT:
        case SPI_EVENT_ERR_READ_OVERFLOW:
        case SPI_EVENT_ERR_PARITY:
        case SPI_EVENT_ERR_OVERRUN:
        case SPI_EVENT_ERR_FRAMING:
        case SPI_EVENT_ERR_MODE_UNDERRUN:
        case SPI_EVENT_DATA_CONSISTENCY:
        case SPI_EVENT_FIFO_TIMEOUT:
        case SPI_EVENT_FIFO_OVERFLOW:
        case SPI_EVENT_JOB_ABORT:
        case SPI_EVENT_CRC_ERROR:
        {
            result = true;
            break;
        }

        default:
        {
            result = false;
            break;
        }
    }

    return result;
}
