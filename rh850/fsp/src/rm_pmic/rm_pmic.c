/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic.h"                   /* PRQA S 0380 # Required R-1.1-C99 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** Module open marker for PMIC middleware. */
#define PMIC_OPEN    (0x504D4943U)     /* "PMIC" */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static void rm_pmic_ctrl_clear(pmic_instance_ctrl_t * const p_ctrl);
void        rm_pmic_irq_callback(external_irq_callback_args_t * p_args);

/***********************************************************************************************************************
 * Const data
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * PMIC middleware API instance.
 **********************************************************************************************************************/
pmic_api_t const g_pmic_api =                         /* PRQA S 1502 # Published middleware */
{
    .open               = RM_PMIC_Open,               /* PRQA S 3635 # Advisory R-13.4 */
    .close              = RM_PMIC_Close,              /* PRQA S 3635 # Advisory R-13.4 */
    .write              = RM_PMIC_Write,              /* PRQA S 3635 # Advisory R-13.4 */
    .read               = RM_PMIC_Read,               /* PRQA S 3635 # Advisory R-13.4 */
    .faultStatusGet     = RM_PMIC_FaultStatusGet,     /* PRQA S 3635 # Advisory R-13.4 */
    .faultClear         = RM_PMIC_FaultClear,         /* PRQA S 3635 # Advisory R-13.4 */
    .wdtConfigure       = RM_PMIC_WdtConfigure,       /* PRQA S 3635 # Advisory R-13.4 */
    .wdtRefresh         = RM_PMIC_WdtRefresh,         /* PRQA S 3635 # Advisory R-13.4 */
    .pinCfgSet          = RM_PMIC_PinConfig,          /* PRQA S 3635 # Advisory R-13.4 */
    .stateSet           = RM_PMIC_StateSet,           /* PRQA S 3635 # Advisory R-13.4 */
    .outputPullDownSet  = RM_PMIC_OutputPullDownSet,  /* PRQA S 3635 # Advisory R-13.4 */
    .spreadSpectrumSet  = RM_PMIC_SpreadSpectrumSet,  /* PRQA S 3635 # Advisory R-13.4 */
    .outputVoltageSet   = RM_PMIC_OutputVoltageSet,   /* PRQA S 3635 # Advisory R-13.4 */
    .outputVoltageGet   = RM_PMIC_OutputVoltageGet,   /* PRQA S 3635 # Advisory R-13.4 */
    .thresholdSet       = RM_PMIC_ThresholdSet,       /* PRQA S 3635 # Advisory R-13.4 */
    .powerGoodStatusGet = RM_PMIC_PowerGoodStatusGet, /* PRQA S 3635 # Advisory R-17.12 */
    .stateGet           = RM_PMIC_StateGet,           /* PRQA S 3635 # Advisory R-17.12 */
    .pinStatusGet       = RM_PMIC_PinStatusGet,       /* PRQA S 3635 # Advisory R-13.4 */
    .amuxGet            = RM_PMIC_AMUXGet,            /* PRQA S 3635 # Advisory R-13.4 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_COMMON_MIDDLEWARE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/*******************************************************************************************************************//**
 * Open the PMIC middleware instance.
 *
 * This function opens the selected device-specific PMIC instance. If a user callback is configured, the external IRQ
 * instance is also opened, the PMIC IRQ callback is registered, and the IRQ is enabled.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 * @param[in]     p_cfg                Pointer to PMIC middleware configuration.
 *
 * @retval FSP_SUCCESS                 Module opened successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        PMIC middleware is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT    An invalid callback or IRQ parameter is provided.
 * @retval FSP_ERR_UNSUPPORTED         A required device operation is not available.
 * @return                            Other device or external IRQ driver-specific error code.
 *
 * @note The configuration structure and referenced device/IRQ instances must remain valid while the module is open.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_Open (pmic_ctrl_t * const p_api_ctrl, pmic_cfg_t const * const p_cfg) /* PRQA S 1505 # Published middleware */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid configuration before accessing the extended settings. */
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                     /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t         * p_ctrl   = (pmic_instance_ctrl_t *) p_api_ctrl;           /* PRQA S 0316 # Advisory R-11.5: void* cast to concrete type; object is pmic_instance_ctrl_t. */
    pmic_extended_cfg_t const    * p_extend = (pmic_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_device_instance_t const * p_device = p_extend->p_device;

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* The middleware requires a complete device instance and timer configuration. */
    FSP_ASSERT(NULL != p_device);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_device->p_api);                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_device->p_ctrl);                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_device->p_cfg);                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_timer);                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_device->p_api->open, (FSP_ERR_UNSUPPORTED));  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_device->p_api->close, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* The same middleware instance cannot be opened twice. */
    FSP_ERROR_RETURN(PMIC_OPEN != p_ctrl->open, (FSP_ERR_ALREADY_OPEN)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    if (NULL != p_cfg->p_callback)
    {
        /* Interrupt notification requires a complete external IRQ instance. */
        FSP_ERROR_RETURN(NULL != p_cfg->p_irq, (FSP_ERR_INVALID_ARGUMENT));         /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_cfg->p_irq->p_api, (FSP_ERR_INVALID_ARGUMENT));  /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_cfg->p_irq->p_ctrl, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_cfg->p_irq->p_cfg, (FSP_ERR_INVALID_ARGUMENT));  /* PRQA S 3432 # Advisory R-20.7 */
    }
#endif

    /* Open the selected PMIC device before storing middleware runtime state. */
    fsp_err_t err = p_device->p_api->open(p_device->p_ctrl, p_device->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->p_device_instance = p_device;
    p_ctrl->p_irq_instance    = NULL;
    p_ctrl->p_callback        = p_cfg->p_callback;

    if (NULL != p_cfg->p_callback)
    {
        external_irq_instance_t const * p_irq = p_cfg->p_irq;

        /* Open the IRQ path only when the application requests interrupt notification. */
        err = p_irq->p_api->open(p_irq->p_ctrl, p_irq->p_cfg);
        if (FSP_SUCCESS != err)
        {
            (void) p_device->p_api->close(p_device->p_ctrl);
            rm_pmic_ctrl_clear(p_ctrl);

            return err;
        }

        p_ctrl->p_irq_instance = p_irq;

        /* Route PMIC interrupt notifications through this middleware instance. */
        err = p_irq->p_api->callbackSet(p_irq->p_ctrl, &rm_pmic_irq_callback, p_ctrl, NULL); /* PRQA S 3635 # Advisory R-13.4 */
        if (FSP_SUCCESS == err)
        {
            err = p_irq->p_api->enable(p_irq->p_ctrl);
        }

        if (FSP_SUCCESS != err)
        {
            (void) p_irq->p_api->disable(p_irq->p_ctrl);
            (void) p_irq->p_api->close(p_irq->p_ctrl);
            (void) p_device->p_api->close(p_device->p_ctrl);
            rm_pmic_ctrl_clear(p_ctrl);

            return err;
        }
    }

    /* Mark the middleware instance open after all required resources are initialized. */
    p_ctrl->open = PMIC_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Close the PMIC middleware instance.
 *
 * This function disables and closes the external IRQ instance when it was opened by this module, then closes the
 * selected device-specific PMIC instance. The control block is cleared only when all close operations complete.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 *
 * @retval FSP_SUCCESS                 Module closed successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Module is not open.
 * @return                            First external IRQ or device close error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_Close (pmic_ctrl_t * const p_api_ctrl) /* PRQA S 1505 # Published middleware */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid control block before accessing middleware state. */
    FSP_ASSERT(NULL != p_api_ctrl);                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Close is valid only for an opened middleware instance. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN)); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api->close);     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t first_err  = FSP_SUCCESS;
    bool      all_closed = true;

    if (NULL != p_ctrl->p_irq_instance)
    {
        /* Disable interrupt notification before closing the IRQ instance. */
        fsp_err_t err = p_ctrl->p_irq_instance->p_api->disable(p_ctrl->p_irq_instance->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            first_err = err;
        }

        err = p_ctrl->p_irq_instance->p_api->close(p_ctrl->p_irq_instance->p_ctrl);
        if ((FSP_SUCCESS == first_err) && (FSP_SUCCESS != err))
        {
            first_err = err;
        }

        if (FSP_SUCCESS != err)
        {
            all_closed = false;
        }
    }

    /* Close the device layer after middleware interrupt resources are released. */
    fsp_err_t err = p_ctrl->p_device_instance->p_api->close(p_ctrl->p_device_instance->p_ctrl);
    if ((FSP_SUCCESS == first_err) && (FSP_SUCCESS != err))
    {
        first_err = err;
    }

    if (FSP_SUCCESS != err)
    {
        all_closed = false;
    }

    /* Preserve state when any lower-layer resource fails to close. */
    if (all_closed)
    {
        rm_pmic_ctrl_clear(p_ctrl);
    }

    return first_err;
}

/*******************************************************************************************************************//**
 * Refresh the watchdog on the selected PMIC device.
 *
 * This function forwards the request to the device layer. The device layer chooses the correct kick value for the
 * active watchdog mode.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 *
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Module is not open.
 * @retval FSP_ERR_UNSUPPORTED         The selected device does not provide watchdog refresh.
 * @return                            Device-specific watchdog refresh error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_WdtRefresh (pmic_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid control block before accessing middleware state. */
    FSP_ASSERT(NULL != p_api_ctrl);                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Watchdog refresh is valid only after the middleware instance is open. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                         /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->wdtRefresh, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    /* The device layer selects the correct refresh sequence for the active watchdog mode. */
    return p_ctrl->p_device_instance->p_api->wdtRefresh(p_ctrl->p_device_instance->p_ctrl);
}

/*******************************************************************************************************************//**
 * @brief Configure PMIC pins.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_cfg        Pointer to pin configuration.
 *
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      Module is not open.
 * @retval FSP_ERR_UNSUPPORTED   The selected device does not support pin configuration.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_PinConfig (pmic_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg);                                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->pinCfgSet, (FSP_ERR_UNSUPPORTED));   /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->pinCfgSet(p_ctrl->p_device_instance->p_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Set the PMIC state.
 * Implements @ref pmic_api_t::stateSet.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_config     Pointer to state configuration.
 *
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      Module is not open.
 * @retval FSP_ERR_UNSUPPORTED   The selected device does not support state configuration.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_StateSet (pmic_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                 /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->stateSet, (FSP_ERR_UNSUPPORTED));     /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->stateSet(p_ctrl->p_device_instance->p_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * @brief Read the current PMIC operational state.
 *
 * @param[in,out] p_api_ctrl Pointer to the PMIC middleware control block.
 * @param[out]    p_state    Device-specific operational state, unchanged on error.
 *
 * @retval FSP_ERR_ASSERTION   A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN    PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED The selected device does not support state readback.
 * @return                    Device-specific state or register access result, FSP_SUCCESS includes UNKNOWN.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_StateGet (pmic_ctrl_t * const p_api_ctrl, uint32_t * const p_state) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_state);
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->stateGet, FSP_ERR_UNSUPPORTED);

    return p_ctrl->p_device_instance->p_api->stateGet(p_ctrl->p_device_instance->p_ctrl, p_state);
}

/*******************************************************************************************************************//**
 * @brief Get the level of a PMIC pin.
 * Implements @ref pmic_api_t::pinStatusGet.
 *
 * @param[in]     p_api_ctrl  Pointer to the PMIC middleware control block.
 * @param[in,out] p_status    p_status->pin is input, p_status->status is the device-specific pin status output.
 *
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED  The selected device or pin does not support pin status readback.
 * @return                      Device-specific result (FSP_ERR_INVALID_ARGUMENT for an invalid pin, register access
 *                              error).
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_PinStatusGet (pmic_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status);                                                                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->pinStatusGet, FSP_ERR_UNSUPPORTED);  /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->pinStatusGet(p_ctrl->p_device_instance->p_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Get a stored signed AMUX offset correction value, in millivolts.
 * Implements @ref pmic_api_t::amuxGet.
 *
 * Read only. p_amux->type is a device-specific source selector. For an AMUX buffer offset source, use offset_mv to
 * correct the voltage measured on the AMUX pin by the MCU ADC, select the AMUX channel with pinCfgSet(PMIC_PIN_AMUX).
 *
 * @param[in]     p_api_ctrl  Pointer to the PMIC middleware control block.
 * @param[in,out] p_amux        p_amux->type is input, offset_mv and raw are output.
 *
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED  The selected device or variant does not support the offset source.
 * @return                      Device-specific result (FSP_ERR_INVALID_ARGUMENT for an invalid type, register access
 *                              error).
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_AMUXGet (pmic_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux)      /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_amux);                                                               /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                      /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                    /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->amuxGet, FSP_ERR_UNSUPPORTED); /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->amuxGet(p_ctrl->p_device_instance->p_ctrl, p_amux);
}

/*******************************************************************************************************************//**
 * @brief Configure output pull-down settings.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] config       Pull-down configuration structure.
 *
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      Module is not open.
 * @retval FSP_ERR_UNSUPPORTED   The selected device does not support pull-down configuration.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_OutputPullDownSet (pmic_ctrl_t * const p_api_ctrl, pmic_output_pull_down_cfg_t const config) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                                       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->outputPullDownSet, (FSP_ERR_UNSUPPORTED));      /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->outputPullDownSet(p_ctrl->p_device_instance->p_ctrl, config);
}

/*******************************************************************************************************************//**
 * @brief Set spread spectrum mode.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] mode         Spread spectrum algorithm mode.
 *
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      Module is not open.
 * @retval FSP_ERR_UNSUPPORTED   The selected device does not support spread spectrum.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_SpreadSpectrumSet (pmic_ctrl_t * const p_api_ctrl, pmic_algorithm_t mode)               /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->spreadSpectrumSet, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->spreadSpectrumSet(p_ctrl->p_device_instance->p_ctrl, mode);
}

/*******************************************************************************************************************//**
 * @brief Set the output voltage of the PMIC.
 * Implements @ref pmic_api_t::outputVoltageSet.
 *
 * @param[in] p_api_ctrl   Pointer to PMIC control block.
 * @param[in] p_config     Pointer to output voltage configuration structure.
 *
 * @retval FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN        Module is not open.
 * @retval FSP_ERR_UNSUPPORTED     The selected device does not support output voltage configuration.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_OutputVoltageSet (pmic_ctrl_t * const p_api_ctrl, pmic_output_voltage_cfg_t const * const p_config) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                                              /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                                  /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->outputVoltageSet, (FSP_ERR_UNSUPPORTED));              /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->outputVoltageSet(p_ctrl->p_device_instance->p_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * @brief Get the output voltage configuration of the PMIC.
 * Implements @ref pmic_api_t::outputVoltageGet.
 *
 * @param[in]  p_api_ctrl   Pointer to PMIC control block.
 * @param[out] p_config     Pointer to store output voltage configuration.
 *
 * @retval FSP_ERR_ASSERTION     Null pointer or invalid control block.
 * @retval FSP_ERR_NOT_OPEN      Module is not opened.
 * @retval FSP_ERR_UNSUPPORTED   The selected device does not support output voltage readback.
 * @return                       Device-specific error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_OutputVoltageGet (pmic_ctrl_t * const p_api_ctrl, pmic_output_voltage_cfg_t * const p_config) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);                                                                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_config);                                                                                       /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                            /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->outputVoltageGet, (FSP_ERR_UNSUPPORTED));        /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->outputVoltageGet(p_ctrl->p_device_instance->p_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * Configure or stop the watchdog on the selected PMIC device.
 *
 * Device-specific settings come from the generated device configuration. The runtime configuration supplies the enable
 * state and window counter values.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 * @param[in,out] p_config             Pointer to runtime watchdog configuration.
 *
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED         The selected device does not provide watchdog configuration.
 * @return                            Device-specific watchdog configuration error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_WdtConfigure (pmic_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_config) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid watchdog request before accessing middleware state. */
    FSP_ASSERT(NULL != p_api_ctrl);                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_config);                                        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Watchdog configuration is valid only after the middleware instance is open. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->wdtConfigure, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Device-specific watchdog settings are applied by the selected device layer. */
    return p_ctrl->p_device_instance->p_api->wdtConfigure(p_ctrl->p_device_instance->p_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * Read fault records from the selected PMIC device.
 *
 * The caller provides device-specific fault register addresses and masks. The device layer validates the map and writes
 * the current masked fault value into each entry.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 * @param[in,out] p_status             Pointer to fault register list and result buffer.
 *
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED         The selected device does not provide fault status reads.
 * @retval FSP_ERR_INVALID_ARGUMENT    A requested fault register or mask is not valid for the device.
 * @return                            Device-specific fault status read error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_FaultStatusGet (pmic_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid fault request before accessing the fault list. */
    FSP_ASSERT(NULL != p_api_ctrl);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status);                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status->p_fault_info);                                /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U != p_status->fault_count, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Fault status access is valid only after the middleware instance is open. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                             /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->faultStatusGet, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    /* The selected device layer validates and reads the requested fault records. */
    return p_ctrl->p_device_instance->p_api->faultStatusGet(p_ctrl->p_device_instance->p_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * Read a power-good snapshot for one or more selected PMIC rails.
 *
 * @param[in,out] p_api_ctrl Pointer to PMIC middleware control block.
 * @param[in,out] p_status   Requested rail mask and resulting power-good mask.
 *
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED  The selected device does not support power-good status reads.
 * @return                     Device-specific status or register access error. FSP_SUCCESS means the read completed,
 *                             it does not mean that every selected rail is power good.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_PowerGoodStatusGet (pmic_ctrl_t * const p_api_ctrl, pmic_power_good_status_t * const p_status) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_status);
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->powerGoodStatusGet, FSP_ERR_UNSUPPORTED);

    return p_ctrl->p_device_instance->p_api->powerGoodStatusGet(p_ctrl->p_device_instance->p_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * Clear selected fault records on the PMIC device.
 *
 * @warning The device implementation must not clear unrelated or reserved status bits.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 * @param[in,out] p_status             Fault register list and mask to clear. Updated with device readback values.
 *
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED         The selected device does not provide fault clear.
 * @retval FSP_ERR_INVALID_ARGUMENT    A requested fault register or mask is not valid for the device.
 * @return                            Device-specific fault clear error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_FaultClear (pmic_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid fault clear request before accessing the fault list. */
    FSP_ASSERT(NULL != p_api_ctrl);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status);                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status->p_fault_info);                                /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U != p_status->fault_count, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Fault clear access is valid only after the middleware instance is open. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                         /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->faultClear, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    /* The selected device layer applies the device-specific fault clear behavior. */
    return p_ctrl->p_device_instance->p_api->faultClear(p_ctrl->p_device_instance->p_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Set UV/OV warning thresholds - middleware wrapper.
 *        Implements @ref pmic_api_t::thresholdSet.
 *
 * @param[in] p_api_ctrl  Pointer to PMIC middleware control block.
 * @param[in] p_list      Pointer to threshold list configuration.
 *
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED   The selected device does not support threshold configuration.
 * @note This wrapper checks the middleware open state and selected device operation availability, then forwards to the
 *       selected device threshold implementation.
 * @return                       Device-specific threshold configuration error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_ThresholdSet (pmic_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_list) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl;                               /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_list);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_list->p_thresholds);                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(0U != p_list->rail_count);                                                              /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->thresholdSet, (FSP_ERR_UNSUPPORTED));   /* PRQA S 3432 # Advisory R-20.7 */

    return p_ctrl->p_device_instance->p_api->thresholdSet(p_ctrl->p_device_instance->p_ctrl, p_list);
}

/*******************************************************************************************************************//**
 * Write one byte to a PMIC device register.
 *
 * This function forwards the raw register write request to the selected device layer.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 * @param[in]     reg                  Device-specific register address.
 * @param[in]     data                 Data byte to write.
 *
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED         The selected device does not provide raw register write.
 * @return                            Device-specific register write error.
 *
 * @warning This API provides raw register access. The caller must not write reserved bits unless the selected register
 *          definition explicitly allows it.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_Write (pmic_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid control block before accessing middleware state. */
    FSP_ASSERT(NULL != p_api_ctrl);                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Raw register access is valid only after the middleware instance is open. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                    /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->write, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Forward the raw register write to the selected device layer. */
    return p_ctrl->p_device_instance->p_api->write(p_ctrl->p_device_instance->p_ctrl, reg, data);
}

/*******************************************************************************************************************//**
 * Read one byte from a PMIC device register.
 *
 * This function forwards the raw register read request to the selected device layer.
 *
 * @param[in,out] p_api_ctrl           Pointer to PMIC middleware control block.
 * @param[in]     reg                  Device-specific register address.
 * @param[out]    p_data               Pointer to store the register value.
 *
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            PMIC middleware is not open.
 * @retval FSP_ERR_UNSUPPORTED         The selected device does not provide raw register read.
 * @return                            Device-specific register read error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_Read (pmic_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data) /* PRQA S 1505, 3673 # Published middleware, Advisory R-8.13 */
{
#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Reject invalid read request before accessing middleware state. */
    FSP_ASSERT(NULL != p_api_ctrl);                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_data);                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if RM_PMIC_CFG_PARAM_CHECKING_ENABLE

    /* Raw register access is valid only after the middleware instance is open. */
    FSP_ERROR_RETURN(PMIC_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance);                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_api);                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_device_instance->p_ctrl);                                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    FSP_ERROR_RETURN(NULL != p_ctrl->p_device_instance->p_api->read, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Forward the raw register read to the selected device layer. */
    return p_ctrl->p_device_instance->p_api->read(p_ctrl->p_device_instance->p_ctrl, reg, p_data);
}

/*******************************************************************************************************************//**
 * External IRQ callback that forwards the event to the PMIC middleware callback.
 *
 * @note The interrupt source is not read or cleared here.
 *
 * @param[in] p_args                   Pointer to external IRQ callback arguments.
 **********************************************************************************************************************/
void rm_pmic_irq_callback (external_irq_callback_args_t * p_args) /* PRQA S 1505, 3673 # Published IRQ, Advisory R-8.13 */
{
    /* Ignore callbacks that are not associated with an open PMIC instance. */
    if ((NULL != p_args) && (NULL != p_args->p_context))
    {
        pmic_instance_ctrl_t * p_ctrl = (pmic_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        if ((PMIC_OPEN == p_ctrl->open) && (NULL != p_ctrl->p_cfg) && (NULL != p_ctrl->p_callback))
        {
            /* Report a PMIC interrupt event through the user callback. */
            pmic_callback_args_t callback_args =
            {
                .event     = PMIC_EVENT_INTERRUPT,
                .p_context = p_ctrl->p_cfg->p_context,
            };

            p_ctrl->p_callback(&callback_args);
        }
    }
}

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Clear the PMIC middleware control block.
 *
 * @param[in,out] p_ctrl               Pointer to PMIC middleware control block.
 **********************************************************************************************************************/
static void rm_pmic_ctrl_clear (pmic_instance_ctrl_t * const p_ctrl)
{
    /* Reset the middleware instance to the same state as static initialization. */
    p_ctrl->open              = 0U;
    p_ctrl->p_cfg             = NULL;
    p_ctrl->p_device_instance = NULL;
    p_ctrl->p_irq_instance    = NULL;
    p_ctrl->p_callback        = NULL;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_PMIC_COMMON_MIDDLEWARE)
 **********************************************************************************************************************/
