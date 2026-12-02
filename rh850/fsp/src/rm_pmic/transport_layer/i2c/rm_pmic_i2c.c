/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_i2c.h"               /* PRQA S 0380 # Required R-1.1-C99 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** Module open marker for PMIC I2C transport. */
#define RM_PMIC_I2C_OPEN    (0x504D4932U) /* PRQA S 1710 # Advisory R-4.5 */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static fsp_err_t rm_pmic_i2c_wait(pmic_i2c_instance_ctrl_t * const p_ctrl, i2c_master_event_t const event);
static fsp_err_t rm_pmic_i2c_transfer_claim(pmic_i2c_instance_ctrl_t * const p_ctrl);
static void      rm_pmic_i2c_transfer_release(pmic_i2c_instance_ctrl_t * const p_ctrl);
static void      rm_pmic_i2c_transfer_fault(pmic_i2c_instance_ctrl_t * const p_ctrl);
static void      rm_pmic_i2c_ctrl_clear(pmic_i2c_instance_ctrl_t * const p_ctrl);
void             rm_pmic_i2c_callback(i2c_master_callback_args_t * p_args);

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * PMIC I2C transport API instance.
 **********************************************************************************************************************/
pmic_transport_api_t const g_pmic_transport_on_pmic_i2c = /* PRQA S 1502 # Published middleware */
{
    .open     = RM_PMIC_I2C_Open,                         /* PRQA S 3635 # Advisory R-13.4 */
    .close    = RM_PMIC_I2C_Close,                        /* PRQA S 3635 # Advisory R-13.4 */
    .transfer = RM_PMIC_I2C_Transfer,                     /* PRQA S 3635 # Advisory R-13.4 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_I2C_TRANSPORT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Open the PMIC I2C transport instance.
 *
 * This function opens the configured I2C master instance, installs the PMIC I2C callback, and initializes runtime
 * transfer state.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC I2C transport control block.
 * @param[in]     p_cfg                Pointer to PMIC I2C transport configuration.
 *
 * @retval FSP_SUCCESS                 PMIC I2C transport was opened successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        PMIC I2C transport is already open.
 * @retval FSP_ERR_UNSUPPORTED         A required lower-layer I2C API is not available.
 * @return                            Other I2C driver-specific error code.
 *
 * @note The configuration and I2C instance referenced by @p p_cfg must remain valid while this transport is open.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_I2C_Open (pmic_transport_ctrl_t * const p_api_ctrl, pmic_transport_cfg_t const * const p_cfg) /* PRQA S 1505 # Published middleware */
{
#if RM_PMIC_TRANSPORT_ON_I2C_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
#endif

    pmic_i2c_instance_ctrl_t      * p_ctrl   = (pmic_i2c_instance_ctrl_t *) p_api_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */
    pmic_i2c_extended_cfg_t const * p_extend = (pmic_i2c_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_TRANSPORT_ON_I2C_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RM_PMIC_I2C_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api->open);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api->close);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api->write);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api->read);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api->abort);
    FSP_ASSERT(NULL != p_extend->p_i2c_instance->p_api->callbackSet);
    FSP_ERROR_RETURN(NULL != p_extend->p_i2c_instance->p_api->abort, FSP_ERR_UNSUPPORTED);
#endif

    p_ctrl->p_cfg                = p_cfg;
    p_ctrl->p_i2c_instance       = p_extend->p_i2c_instance;
    p_ctrl->transfer_done        = false;
    p_ctrl->transfer_in_progress = false;
    p_ctrl->faulted              = false;
    p_ctrl->closing              = false;
    p_ctrl->i2c_event            = (i2c_master_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
    p_ctrl->timeout_ms           = (0U == p_extend->timeout_ms) ? RM_PMIC_I2C_DEFAULT_TIMEOUT_MS : p_extend->timeout_ms;

    fsp_err_t err = p_ctrl->p_i2c_instance->p_api->open(p_ctrl->p_i2c_instance->p_ctrl, p_ctrl->p_i2c_instance->p_cfg);
    if (FSP_SUCCESS != err)
    {
        rm_pmic_i2c_ctrl_clear(p_ctrl);

        return err;
    }

    err =
        p_ctrl->p_i2c_instance->p_api->callbackSet(p_ctrl->p_i2c_instance->p_ctrl, rm_pmic_i2c_callback, p_ctrl, NULL); /* PRQA S 3635 # Advisory R-13.4 */
    if (FSP_SUCCESS != err)
    {
        (void) p_ctrl->p_i2c_instance->p_api->close(p_ctrl->p_i2c_instance->p_ctrl);
        rm_pmic_i2c_ctrl_clear(p_ctrl);

        return err;
    }

    p_ctrl->open = RM_PMIC_I2C_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Close the PMIC I2C transport instance.
 *
 * This function closes the configured I2C master instance and clears the PMIC I2C transport control block.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC I2C transport control block.
 *
 * @retval FSP_SUCCESS                 PMIC I2C transport was closed successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC I2C transport is not open.
 * @retval FSP_ERR_IN_USE              A transfer is in progress or close is already in progress.
 * @return                            Other I2C driver-specific close error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_I2C_Close (pmic_transport_ctrl_t * const p_api_ctrl) /* PRQA S 1505 # Published middleware */
{
#if RM_PMIC_TRANSPORT_ON_I2C_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
#endif

    pmic_i2c_instance_ctrl_t * p_ctrl = (pmic_i2c_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_TRANSPORT_ON_I2C_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RM_PMIC_I2C_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    bool const transport_in_use = (p_ctrl->transfer_in_progress) || (p_ctrl->closing);
    if (false == transport_in_use)
    {
        p_ctrl->closing = true;
    }

    FSP_CRITICAL_SECTION_EXIT;
    FSP_ERROR_RETURN(false == transport_in_use, FSP_ERR_IN_USE);

    fsp_err_t err = p_ctrl->p_i2c_instance->p_api->close(p_ctrl->p_i2c_instance->p_ctrl);
    if (FSP_SUCCESS != err)
    {
        FSP_CRITICAL_SECTION_ENTER;
        p_ctrl->closing = false;
        FSP_CRITICAL_SECTION_EXIT;

        return err;
    }

    rm_pmic_i2c_ctrl_clear(p_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Transfer data through the PMIC I2C transport.
 *
 * Performs an optional write followed by an optional read with restart.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC I2C transport control block.
 * @param[in]     p_tx                 Pointer to transmit buffer, or NULL when @p tx_length is zero.
 * @param[in]     tx_length            Number of bytes to transmit.
 * @param[out]    p_rx                 Pointer to receive buffer, or NULL when @p rx_length is zero.
 * @param[in]     rx_length            Number of bytes to receive.
 *
 * @retval FSP_SUCCESS                 Transfer completed successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT    Transfer parameters are invalid.
 * @retval FSP_ERR_NOT_OPEN            PMIC I2C transport is not open.
 * @retval FSP_ERR_IN_USE              A transfer or close operation is already in progress.
 * @retval FSP_ERR_ABORTED             The transfer was aborted or the received I2C event was unexpected.
 * @retval FSP_ERR_TIMEOUT             Transfer did not complete before the configured timeout.
 * @return                            Other I2C driver-specific transfer error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_I2C_Transfer (pmic_transport_ctrl_t * const p_api_ctrl, /* PRQA S 1505 # Published middleware */
                                uint8_t const * const         p_tx,
                                uint32_t const                tx_length,
                                uint8_t * const               p_rx,
                                uint32_t const                rx_length)
{
#if RM_PMIC_TRANSPORT_ON_I2C_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(NULL != p_api_ctrl, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U != tx_length) || (0U != rx_length), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == tx_length) || (NULL != p_tx), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == rx_length) || (NULL != p_rx), FSP_ERR_INVALID_ARGUMENT);
#endif

    pmic_i2c_instance_ctrl_t * p_ctrl = (pmic_i2c_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_TRANSPORT_ON_I2C_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RM_PMIC_I2C_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    fsp_err_t err = rm_pmic_i2c_transfer_claim(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    if (0U != tx_length)
    {
        p_ctrl->transfer_done = false;
        p_ctrl->i2c_event     = (i2c_master_event_t) 0;              /* PRQA S 4332 # Advisory R-10.5 */

        err = p_ctrl->p_i2c_instance->p_api->write(p_ctrl->p_i2c_instance->p_ctrl,
                                                   (uint8_t *) p_tx, /* PRQA S 0311 # Advisory R-11.8 */
                                                   tx_length,
                                                   0U != rx_length);
        if (FSP_SUCCESS != err)
        {
            rm_pmic_i2c_transfer_release(p_ctrl);

            return err;
        }

        err = rm_pmic_i2c_wait(p_ctrl, I2C_MASTER_EVENT_TX_COMPLETE);
        if (FSP_SUCCESS != err)
        {
            if (FSP_ERR_TIMEOUT != err)
            {
                rm_pmic_i2c_transfer_release(p_ctrl);
            }

            return err;
        }
    }

    if (0U != rx_length)
    {
        p_ctrl->transfer_done = false;
        p_ctrl->i2c_event     = (i2c_master_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */

        err = p_ctrl->p_i2c_instance->p_api->read(p_ctrl->p_i2c_instance->p_ctrl, p_rx, rx_length, false);
        if (FSP_SUCCESS != err)
        {
            rm_pmic_i2c_transfer_release(p_ctrl);

            return err;
        }

        err = rm_pmic_i2c_wait(p_ctrl, I2C_MASTER_EVENT_RX_COMPLETE);
        if (FSP_SUCCESS != err)
        {
            if (FSP_ERR_TIMEOUT != err)
            {
                rm_pmic_i2c_transfer_release(p_ctrl);
            }

            return err;
        }
    }

    rm_pmic_i2c_transfer_release(p_ctrl);

    return FSP_SUCCESS;
}

/** @} (end addtogroup RM_PMIC_I2C) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * I2C master callback used by the PMIC I2C transport.
 *
 * This callback records transfer completion, receive completion, or abort events while a PMIC I2C transfer is active.
 *
 * @param[in] p_args                   Pointer to I2C master callback arguments.
 **********************************************************************************************************************/
void rm_pmic_i2c_callback (i2c_master_callback_args_t * p_args)                             /* PRQA S 3673, 1505 # Advisory R-8.13: non-const due to shared struct definition with call sites., Published middleware */
{
    if ((NULL != p_args) && (NULL != p_args->p_context))
    {
        pmic_i2c_instance_ctrl_t * p_ctrl = (pmic_i2c_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
        if ((p_ctrl->transfer_in_progress) &&
            ((I2C_MASTER_EVENT_TX_COMPLETE == p_args->event) ||
             (I2C_MASTER_EVENT_RX_COMPLETE == p_args->event) ||
             (I2C_MASTER_EVENT_ABORTED == p_args->event)))
        {
            p_ctrl->i2c_event     = p_args->event;
            p_ctrl->transfer_done = true;
        }
    }
}

/*******************************************************************************************************************//**
 * Wait for an expected I2C master event.
 *
 * This function waits until the I2C callback marks the transfer complete or the configured timeout expires.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC I2C transport control block.
 * @param[in]     event                Expected I2C master event.
 *
 * @retval FSP_SUCCESS                 Expected event was received.
 * @retval FSP_ERR_TIMEOUT             Expected event was not received before timeout.
 * @retval FSP_ERR_ABORTED             Transfer completed with an unexpected event.
 *
 * @note On timeout, the transfer is marked faulted and the lower-layer I2C transfer is aborted.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_i2c_wait (pmic_i2c_instance_ctrl_t * const p_ctrl, i2c_master_event_t const event)
{
    uint32_t timeout = p_ctrl->timeout_ms;
    while ((!p_ctrl->transfer_done) && (0U != timeout))
    {
        timeout--;
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
    }

    if (false == p_ctrl->transfer_done)
    {
        rm_pmic_i2c_transfer_fault(p_ctrl);
        (void) p_ctrl->p_i2c_instance->p_api->abort(p_ctrl->p_i2c_instance->p_ctrl);

        return FSP_ERR_TIMEOUT;
    }

    FSP_ERROR_RETURN(event == p_ctrl->i2c_event, FSP_ERR_ABORTED);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Claim exclusive use of the PMIC I2C transport.
 *
 * This function prevents concurrent transfer and close operations.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC I2C transport control block.
 *
 * @retval FSP_SUCCESS                 Transport was claimed successfully.
 * @retval FSP_ERR_IN_USE              A transfer or close operation is already in progress.
 * @retval FSP_ERR_ABORTED             Transport is in a faulted state.
 **********************************************************************************************************************/
static fsp_err_t rm_pmic_i2c_transfer_claim (pmic_i2c_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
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
        p_ctrl->transfer_done        = false;
        p_ctrl->transfer_in_progress = true;
        p_ctrl->i2c_event            = (i2c_master_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
    }

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * Release exclusive use of the PMIC I2C transport.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC I2C transport control block.
 **********************************************************************************************************************/
static void rm_pmic_i2c_transfer_release (pmic_i2c_instance_ctrl_t * const p_ctrl)
{
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    p_ctrl->transfer_in_progress = false;
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Mark the PMIC I2C transport as faulted.
 *
 * After this function is called, subsequent transfer claims fail until the transport is closed and opened again.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC I2C transport control block.
 **********************************************************************************************************************/
static void rm_pmic_i2c_transfer_fault (pmic_i2c_instance_ctrl_t * const p_ctrl)
{
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    p_ctrl->faulted              = true;
    p_ctrl->transfer_in_progress = false;
    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Clear the PMIC I2C transport control block.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC I2C transport control block.
 **********************************************************************************************************************/
static void rm_pmic_i2c_ctrl_clear (pmic_i2c_instance_ctrl_t * const p_ctrl)
{
    p_ctrl->open                 = 0U;
    p_ctrl->p_cfg                = NULL;
    p_ctrl->p_i2c_instance       = NULL;
    p_ctrl->transfer_done        = false;
    p_ctrl->transfer_in_progress = false;
    p_ctrl->faulted              = false;
    p_ctrl->closing              = false;
    p_ctrl->i2c_event            = (i2c_master_event_t) 0; /* PRQA S 4332 # Advisory R-10.5 */
    p_ctrl->timeout_ms           = 0U;
}
