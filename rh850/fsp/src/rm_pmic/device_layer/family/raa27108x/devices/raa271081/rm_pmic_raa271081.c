/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_RAA271081
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_raa271081.h"         /* PRQA S 0380 # Required R-1.1-C99 */
#include "rm_pmic_raa271081_reg_map.h"
#include "rm_pmic_raa27108x_private.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Device guards use the shared open marker and register address width. */
#define RAA271081_OPEN                 (RAA27108X_OPEN)              /* PRQA S 1534 # Advisory R-2.5 */
#define RAA271081_PROTOCOL_ADDR_MAX    (RAA27108X_PROTOCOL_ADDR_MAX) /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static fsp_err_t raa271081_register_access_validate(uint16_t reg, bool write, uint8_t data);
static fsp_err_t raa271081_opt_shadow_validate(pmic_raa271081_opt_shadow_cfg_t const * p_cfg);

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* Public FSP interface dispatches to the RAA271081 implementation. */
pmic_device_api_t const g_pmic_device_on_raa271081 =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open               = RM_PMIC_RAA271081_Open,               /* PRQA S 3635 # Advisory R-17.12 */
    .close              = RM_PMIC_RAA271081_Close,              /* PRQA S 3635 # Advisory R-17.12 */
    .faultStatusGet     = RM_PMIC_RAA271081_FaultStatusGet,     /* PRQA S 3635 # Advisory R-17.12 */
    .faultClear         = RM_PMIC_RAA271081_ClearFaults,        /* PRQA S 3635 # Advisory R-17.12 */
    .wdtConfigure       = RM_PMIC_RAA271081_ConfigureWDT,       /* PRQA S 3635 # Advisory R-17.12 */
    .wdtRefresh         = RM_PMIC_RAA271081_TriggerWWDT,        /* PRQA S 3635 # Advisory R-17.12 */
    .spreadSpectrumSet  = RM_PMIC_RAA271081_SpreadSpectrumSet,  /* PRQA S 3635 # Advisory R-17.12 */
    .outputPullDownSet  = RM_PMIC_RAA271081_OutputPullDownSet,  /* PRQA S 3635 # Advisory R-17.12 */
    .stateSet           = RM_PMIC_RAA271081_StateSet,           /* PRQA S 3635 # Advisory R-17.12 */
    .pinCfgSet          = RM_PMIC_RAA271081_PinConfig,          /* PRQA S 3635 # Advisory R-17.12 */
    .outputVoltageSet   = RM_PMIC_RAA271081_OutputVoltageSet,   /* PRQA S 3635 # Advisory R-17.12 */
    .outputVoltageGet   = RM_PMIC_RAA271081_OutputVoltageGet,   /* PRQA S 3635 # Advisory R-17.12 */
    .thresholdSet       = RM_PMIC_RAA271081_ThresholdSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .write              = RM_PMIC_RAA271081_Write,              /* PRQA S 3635 # Advisory R-17.12 */
    .read               = RM_PMIC_RAA271081_Read,               /* PRQA S 3635 # Advisory R-17.12 */
    .powerGoodStatusGet = RM_PMIC_RAA271081_PowerGoodStatusGet, /* PRQA S 3635 # Advisory R-17.12 */
    .stateGet           = RM_PMIC_RAA271081_StateGet,           /* PRQA S 3635 # Advisory R-17.12 */
    .pinStatusGet       = RM_PMIC_RAA271081_PinStatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .amuxGet            = RM_PMIC_RAA271081_AMUXGet             /* PRQA S 3635 # Advisory R-17.12 */
};

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open the RAA271081 device driver.
 *
 * Validate RAA271081-only settings, select the device model, then open the family core. The generated configuration
 * remains unchanged. The family core opens the transport, timer, and optional CRC driver.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_cfg       Pointer to the device configuration.
 *
 * @retval FSP_SUCCESS           Device opened successfully.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN  The device is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT  A device-specific configuration value is invalid.
 * @retval FSP_ERR_UNSUPPORTED   The selected variant or a required lower-layer operation is unsupported, or
 *                               p_dcdc_freq_cfg is enabled (no SEL_DEV_MODE1 on RAA271081).
 * @retval FSP_ERR_INVALID_DATA  Invalid configuration or data.
 * @retval FSP_ERR_ABORTED       The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_HW_CONDITION   The PMIC hardware is not in the required condition.
 * @return                       Transport, timer, CRC, or register access error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_Open (pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    pmic_raa271081_instance_ctrl_t * p_ctrl = (pmic_raa271081_instance_ctrl_t *) p_api_ctrl;                    /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);

    FSP_ERROR_RETURN(RAA271081_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    pmic_raa271081_extended_cfg_t const * p_extend =
        (pmic_raa271081_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(NULL != p_extend->p_wdt_extended_cfg, FSP_ERR_INVALID_ARGUMENT);
#endif
    FSP_ERROR_RETURN(PMIC_RAA271081_VARIANT_ASIL_D == p_extend->p_wdt_extended_cfg->device_variant,
                     FSP_ERR_UNSUPPORTED);

    /* RAA271081 has a fixed 2.2 MHz switching frequency and no DCDC frequency select register, so an enabled DCDC
     * frequency configuration is rejected. */
    FSP_ERROR_RETURN((NULL == p_extend->p_dcdc_freq_cfg) || (!p_extend->p_dcdc_freq_cfg->dcdc_freq_config_enable),
                     FSP_ERR_UNSUPPORTED);
    if (NULL != p_extend->p_pin_dir_cfg)
    {
        FSP_ERROR_RETURN(p_extend->p_pin_dir_cfg->vddio_value <= 5U, FSP_ERR_INVALID_ARGUMENT);
    }

    fsp_err_t const err = raa271081_opt_shadow_validate(p_extend->p_opt_shadow_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_ctrl->device_model = PMIC_RAA27108X_DEVICE_RAA271081;
    for (uint16_t i = 0U; i < PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX; i++)
    {
        p_ctrl->opt_shadow_mask_override[i] = 0U;
    }

    /* RAA271081 field widths: OPT_CALIB_OSC32K [2:0], OPT_VDDIO_SEL [5:0]. */
    pmic_raa271081_opt_shadow_cfg_t const * p_opt_shadow = p_extend->p_opt_shadow_cfg;
    if ((NULL != p_opt_shadow) && p_opt_shadow->opt_shadow_config_enable)
    {
        for (uint16_t i = 0U; i < p_opt_shadow->reg_cfg_count; i++)
        {
            uint16_t const reg = p_opt_shadow->p_reg_cfg[i].reg;
            if (0U == reg)
            {
                continue;
            }

            if (PMIC_RAA271081_OPT_CALIB_OSC32K == reg)
            {
                p_ctrl->opt_shadow_mask_override[i] = PMIC_RAA271081_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_MSK;
            }
            else if (PMIC_RAA271081_OPT_VDDIO == reg)
            {
                p_ctrl->opt_shadow_mask_override[i] = PMIC_RAA271081_OPT_VDDIO_OPT_VDDIO_SEL_MSK;
            }
            else
            {
                ;                      /* Use the family mask for other registers. */
            }
        }
    }

    /* NOTE: configure_coremon / configure_qa_wdt are not read by the family core, original values kept. */
    p_ctrl->configure_coremon = true;
    p_ctrl->configure_qa_wdt  = true;

    fsp_err_t const core_err = rm_pmic_raa27108x_open(p_api_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Close the RAA271081 device driver.
 *
 * The family core restores configured OPT shadow values and closes the device's lower-layer instances.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 *
 * @retval FSP_SUCCESS           Device closed successfully.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  The control block belongs to another device model.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA           A register, protocol response, or called operation reported invalid data.
 * @return                       OPT shadow restore, timer, CRC, or transport error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_Close (pmic_device_ctrl_t * const p_api_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_close(p_api_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read selected RAA271081 fault status registers.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in,out] p_status    Fault register requests and result buffer.
 *
 * @retval FSP_SUCCESS           Fault status was read.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Fault count, register, or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                       Register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_FaultStatusGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_status->p_fault_info);
    FSP_ERROR_RETURN(0U != p_status->fault_count, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_fault_status_get(p_api_ctrl, p_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read the power-good state of selected RAA271081 output rails.
 *
 * @param[in,out] p_api_ctrl Pointer to the RAA271081 control block.
 * @param[in,out] p_status   Selected rail mask and power-good result.
 *
 * @retval FSP_SUCCESS          Register read succeeded, selected rails may still be not good.
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Device model or rail mask is invalid.
 * @retval FSP_ERR_INVALID_DATA Invalid protocol response or register data.
 * @retval FSP_ERR_ABORTED      A lower-layer transfer was aborted.
 * @return                     Register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_PowerGoodStatusGet (pmic_device_ctrl_t * const       p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                                pmic_power_good_status_t * const p_status)
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_status);

    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0UL != p_status->rail_mask) &&
                     (0UL == (p_status->rail_mask & ~PMIC_RAA271081_POWER_GOOD_ALL)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    return rm_pmic_raa27108x_power_good_status_get(p_api_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Clear selected RAA271081 fault status bits.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in,out] p_status    Fault registers and bits to clear, receives readback status.
 *
 * @retval FSP_SUCCESS           Fault bits were cleared.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Fault count, register, or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                       Register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_ClearFaults (pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;              /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_status->p_fault_info);
    FSP_ERROR_RETURN(0U != p_status->fault_count, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_clear_faults(p_api_ctrl, p_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure or stop the RAA271081 watchdog.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_cfg       Watchdog mode and timing configuration.
 *
 * @retval FSP_SUCCESS           Watchdog operation completed.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  A watchdog value or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_HW_CONDITION The hardware is not in the expected condition.
 * @return                       Watchdog or register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_ConfigureWDT (pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_configure_wdt(p_api_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Refresh the active RAA271081 watchdog.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 *
 * @retval FSP_SUCCESS           Watchdog refreshed successfully.
 * @retval FSP_ERR_ASSERTION     The control pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  The control block belongs to another device model.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_MODE      The operation is not allowed in the current mode.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_HW_CONDITION The hardware is not in the expected condition.
 * @return                       Watchdog or register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_TriggerWWDT (pmic_device_ctrl_t * const p_api_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_trigger_wwdt(p_api_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read one byte from an RAA271081 register.
 *
 * The device layer rejects addresses that are unavailable on RAA271081 before using the family protocol.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     reg         Ten-bit register address.
 * @param[out]    p_data      Destination for the register value.
 *
 * @retval FSP_SUCCESS           Register read successfully.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Address or device model is invalid.
 * @retval FSP_ERR_UNSUPPORTED   Register is unavailable on RAA271081.
 * @retval FSP_ERR_INVALID_DATA  Invalid configuration or data.
 * @retval FSP_ERR_ABORTED       The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                       Transport or protocol error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_Read (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_data);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const err = raa271081_register_access_validate(reg, false, 0U);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    fsp_err_t const core_err = rm_pmic_raa27108x_read(p_api_ctrl, reg, p_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write one byte to an RAA271081 register.
 *
 * The device layer validates RAA271081 register access and field restrictions before using the family protocol.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     reg         Ten-bit register address.
 * @param[in]     data        Value to write.
 *
 * @retval FSP_SUCCESS           Register written successfully.
 * @retval FSP_ERR_ASSERTION     The control pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Address, field value, or device model is invalid.
 * @retval FSP_ERR_UNSUPPORTED   Register is unavailable or read-only on RAA271081.
 * @retval FSP_ERR_ABORTED       The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_HW_CONDITION   The PMIC hardware is not in the required condition.
 * @retval FSP_ERR_INVALID_DATA           A register, protocol response, or called operation reported invalid data.
 * @return                       Transport or protocol error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_Write (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;          /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const err = raa271081_register_access_validate(reg, true, data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    fsp_err_t const core_err = rm_pmic_raa27108x_write(p_api_ctrl, reg, data);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Report that runtime spread-spectrum selection is unsupported on RAA271081.
 *
 * RAA271081 uses a fixed spread-spectrum algorithm.
 *
 * @param[in,out] p_api_ctrl           Pointer to the RAA271081 control block.
 * @param[in]     spread_spectrum_mode Requested algorithm, unused for this device.
 *
 * @retval FSP_ERR_UNSUPPORTED   Runtime selection is unavailable on RAA271081.
 * @retval FSP_ERR_ASSERTION     The control pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  The control block belongs to another device model.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_SpreadSpectrumSet (pmic_device_ctrl_t * const p_api_ctrl,                    /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                               pmic_algorithm_t const     spread_spectrum_mode)
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#else
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
#endif

    FSP_PARAMETER_NOT_USED(spread_spectrum_mode);

    /* RAA271081 has a fixed spread-spectrum algorithm. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Configure RAA271081 output pull-down settings.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_config    Pull-down configuration.
 *
 * @retval FSP_SUCCESS           Pull-down setting updated.
 * @retval FSP_ERR_ASSERTION     The control pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Pull-down setting or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED      OPT_PD_CTRL readback verification failed.
 * @return                       Register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_OutputPullDownSet (pmic_device_ctrl_t * const        p_api_ctrl,             /* PRQA S 1505 # Advisory R-8.7 */
                                               pmic_output_pull_down_cfg_t const p_config)
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_output_pull_down_set(p_api_ctrl, p_config);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Request an RAA271081 operating-state transition.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_config    Target state and transition configuration.
 *
 * @retval FSP_SUCCESS           State transition completed.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Target state or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_STATE     The requested state transition is not valid.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_TIMEOUT           The operation did not complete within the timeout.
 * @retval FSP_ERR_INVALID_HW_CONDITION   The PMIC hardware is not in the required condition.
 * @retval FSP_ERR_NOT_ENABLED            A required PMIC feature or state is not enabled.
 * @retval FSP_ERR_INVALID_MODE           The operation is not allowed in the current PMIC mode.
 * @return                       State, timeout, or register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_StateSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;              /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_config);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_state_set(p_api_ctrl, p_config);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read the current RAA271081 operational state.
 *
 * @param[in,out] p_api_ctrl Pointer to the RAA271081 control block.
 * @param[out]    p_state    One of PMIC_RAA271081_STATE_*, unchanged on error.
 *
 * @retval FSP_SUCCESS          State read successfully, including UNKNOWN.
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The device model is invalid.
 * @retval FSP_ERR_INVALID_DATA Invalid register data or device configuration.
 * @retval FSP_ERR_ABORTED Register access was aborted.
 * @return                     Register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_StateGet (pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_state);
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const err = rm_pmic_raa27108x_state_get(p_api_ctrl, p_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure an RAA271081 GPIO or control pin.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_cfg       Pin identifier and configuration value.
 *
 * @retval FSP_SUCCESS           Pin configured successfully.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Pin setting or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_UNSUPPORTED       The requested feature is not supported.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED      Register write verification failed.
 * @return                       Pin or register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_PinConfig (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_pin_config(p_api_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get the level of a RAA271081 pin (INTB, RSTB, SSPB or WDENB).
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in,out] p_status    p_status->pin is input. p_status->status is PMIC_RAA271081_PIN_VALUE_LOW or
 *                            PMIC_RAA271081_PIN_VALUE_HIGH, it is not written on error.
 *
 * @retval FSP_SUCCESS              Pin level read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The pin identifier is invalid for this device or the device model is not RAA271081.
 * @retval FSP_ERR_UNSUPPORTED      The pin has no level readback (PMIC_PIN_AMUX).
 * @retval FSP_ERR_INVALID_DATA     Protocol CRC check failed.
 * @retval FSP_ERR_ABORTED          A lower-layer transfer was aborted.
 * @return                          Other register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_PinStatusGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_status);
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    return rm_pmic_raa27108x_pin_status_get(p_api_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Get a stored signed offset correction value of the RAA271081, in millivolts.
 *
 * Read only. p_amux->type is a pmic_raa27108x_offset_type_t value (PMIC_RAA271081_OFFSET_TYPE_AMUX_BUFFER).
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in,out] p_amux        p_amux->type is input. offset_mv and raw are written only on success.
 *
 * @retval FSP_SUCCESS              Offset read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The offset type is invalid or the device model is not RAA271081.
 * @retval FSP_ERR_UNSUPPORTED      The offset source is not available on the selected variant.
 * @retval FSP_ERR_INVALID_DATA     Protocol CRC check failed.
 * @retval FSP_ERR_ABORTED          A lower-layer transfer was aborted.
 * @return                          Other register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_AMUXGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_amux);
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    return rm_pmic_raa27108x_amux_get(p_api_ctrl, p_amux);
}

/*******************************************************************************************************************//**
 * @brief Set output voltage for one or more RAA271081 rails.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_cfg       Rail selection and voltage settings.
 *
 * @retval FSP_SUCCESS           Output voltages programmed.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Rail count, setting, or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_UNSUPPORTED       The requested feature is not supported.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_TIMEOUT           The operation did not complete within the timeout.
 * @retval FSP_ERR_INVALID_HW_CONDITION   The PMIC hardware is not in the required condition.
 * @retval FSP_ERR_WRITE_FAILED      OPT_VOUT readback verification failed.
 * @return                       Register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_OutputVoltageSet (pmic_device_ctrl_t * const              p_api_ctrl,        /* PRQA S 1505 # Advisory R-8.7 */
                                              pmic_output_voltage_cfg_t const * const p_cfg)
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
    FSP_ASSERT(NULL != p_cfg->p_rails);
    FSP_ERROR_RETURN(p_cfg->rail_count <= PMIC_RAA271081_OUTPUT_MAX, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_output_voltage_set(p_api_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read output voltage settings for one or more RAA271081 rails.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in,out] p_cfg       Rail selection and output buffer for voltage settings.
 *
 * @retval FSP_SUCCESS           Output voltage settings read.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Rail count, setting, or device model is invalid.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_UNSUPPORTED       The requested feature is not supported.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                       Register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_OutputVoltageGet (pmic_device_ctrl_t * const        p_api_ctrl,              /* PRQA S 1505 # Advisory R-8.7 */
                                              pmic_output_voltage_cfg_t * const p_cfg)
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
    FSP_ASSERT(NULL != p_cfg->p_rails);
    FSP_ERROR_RETURN(p_cfg->rail_count <= PMIC_RAA271081_OUTPUT_MAX, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_output_voltage_get(p_api_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure RAA271081 voltage warning and severe fault thresholds.
 *
 * @param[in,out] p_api_ctrl  Pointer to the RAA271081 control block.
 * @param[in]     p_cfg       Rail and threshold configuration.
 *
 * @retval FSP_SUCCESS           Requested thresholds configured.
 * @retval FSP_ERR_ASSERTION     A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN      The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT  Rail count, threshold, or device model is invalid.
 * @retval FSP_ERR_ABORTED           The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA           A register, protocol response, or called operation reported invalid data.
 * @retval FSP_ERR_WRITE_FAILED           Threshold readback verification failed.
 * @return                       Register access error returned by the family core.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271081_ThresholdSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    pmic_raa271081_instance_ctrl_t const * p_ctrl = (pmic_raa271081_instance_ctrl_t const *) p_api_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_api_ctrl);

    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_thresholds);
    FSP_ERROR_RETURN(RAA271081_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271081 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_cfg->rail_count <= PMIC_RAA271081_OUTPUT_MAX, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const core_err = rm_pmic_raa27108x_threshold_set(p_api_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == core_err, core_err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_PMIC_RAA271081)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function definitions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Validate raw register access against RAA271081-only restrictions.
 *
 * @param[in] reg    Ten-bit register address.
 * @param[in] write  True for a write, false for a read.
 * @param[in] data   Value to write, ignored for reads.
 *
 * @retval FSP_SUCCESS           Access is permitted.
 * @retval FSP_ERR_INVALID_ARGUMENT  Address or field value is invalid.
 * @retval FSP_ERR_UNSUPPORTED   Register is unavailable or read-only.
 **********************************************************************************************************************/
static fsp_err_t raa271081_register_access_validate (uint16_t const reg, bool const write, uint8_t const data) /* PRQA S 3675 # Required R-8.3 */
{
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(reg <= RAA271081_PROTOCOL_ADDR_MAX, FSP_ERR_INVALID_ARGUMENT);
#endif
    FSP_ERROR_RETURN((PMIC_RAA27108X_SEL_DEV_MODE1 != reg) && (PMIC_RAA27108X_OPT_SS != reg), FSP_ERR_UNSUPPORTED);

    if (write)
    {
        /* RAA271081 AMUX trim and fuse diagnostic/ID registers are read-only. */
        FSP_ERROR_RETURN((PMIC_RAA271081_OPT_AMUX_BUF_OFFSET != reg) &&
                         (PMIC_RAA271081_FUSE_STATUS != reg) &&
                         (PMIC_RAA271081_FUSE_ID1 != reg) &&
                         (PMIC_RAA271081_FUSE_ID2 != reg),
                         FSP_ERR_UNSUPPORTED);
        if (PMIC_RAA271081_OPT_CALIB_OSC32K == reg)
        {
            FSP_ERROR_RETURN(data <= PMIC_RAA271081_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_MSK, FSP_ERR_INVALID_ARGUMENT);
        }
        else if (PMIC_RAA271081_OPT_VDDIO == reg)
        {
            /* OPT_VDDIO_SEL is a 6-bit field [5:0], only codes 0..5 are defined. */
            FSP_ERROR_RETURN(data <= 5U, FSP_ERR_INVALID_ARGUMENT);
        }
        else if (PMIC_RAA271081_OPT_STATE_CTRL == reg)
        {
            /* Bit 5 must stay set because it enables the Case 2 and Case 3 fault response hiccup. */
            FSP_ERROR_RETURN(0U != (data & 0x20U), FSP_ERR_INVALID_ARGUMENT);
        }
        else
        {
            /* Other raw writes retain the caller-managed register contract. */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Validate generated OPT shadow writes against RAA271081 register restrictions.
 *
 * @param[in] p_cfg  Optional OPT shadow configuration.
 *
 * @retval FSP_SUCCESS           OPT shadow settings are valid or disabled.
 * @retval FSP_ERR_INVALID_ARGUMENT  Entry count, pointer, address, or field value is invalid.
 * @retval FSP_ERR_UNSUPPORTED   A selected register or bit is unavailable on RAA271081.
 **********************************************************************************************************************/
static fsp_err_t raa271081_opt_shadow_validate (pmic_raa271081_opt_shadow_cfg_t const * const p_cfg) /* PRQA S 3675 # Required R-8.3 */
{
    if ((NULL == p_cfg) || (!p_cfg->opt_shadow_config_enable) || (0U == p_cfg->reg_cfg_count))
    {
        return FSP_SUCCESS;
    }

    FSP_ERROR_RETURN(p_cfg->reg_cfg_count <= PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX, FSP_ERR_INVALID_ARGUMENT);
#if PMIC_RAA271081_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(NULL != p_cfg->p_reg_cfg, FSP_ERR_INVALID_ARGUMENT);
#endif
    for (uint16_t i = 0U; i < p_cfg->reg_cfg_count; i++)
    {
        pmic_raa27108x_opt_shadow_reg_cfg_t const * p_entry = &p_cfg->p_reg_cfg[i];
        if (0U == p_entry->reg)
        {
            continue;
        }

        /* OPT shadow entries follow the raw Write rules: validate the configured value as-is so an OPT_STATE_CTRL
         * entry with reserved bit 5 cleared is rejected here, consistent with the raw Write check. */
        fsp_err_t const err = raa271081_register_access_validate(p_entry->reg, true, p_entry->value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    return FSP_SUCCESS;
}
