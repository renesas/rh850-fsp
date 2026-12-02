/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_raa271084.h"         /* PRQA S 0380 # Required R-1.1-C99 */
#include "rm_pmic_raa271084_reg_map.h"
#include "rm_pmic_raa27108x_private.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* RAA271084 uses the family open marker (RAA27108X_OPEN) and register address width (RAA27108X_PROTOCOL_ADDR_MAX). */
#define RAA271084_OPEN    (RAA27108X_OPEN) /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* No RAA271084-specific types: see rm_pmic_raa271084.h (aliases of the RAA27108X types). */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* None: every RAA271084 API forwards 1:1 to the RAA27108X family core. */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* None. */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * RAA271084 PMIC device API instance.
 **********************************************************************************************************************/
pmic_device_api_t const g_pmic_device_on_raa271084 =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open               = RM_PMIC_RAA271084_Open,               /* PRQA S 3635 # Advisory R-17.12 */
    .close              = RM_PMIC_RAA271084_Close,              /* PRQA S 3635 # Advisory R-17.12 */
    .faultStatusGet     = RM_PMIC_RAA271084_FaultStatusGet,     /* PRQA S 3635 # Advisory R-17.12 */
    .faultClear         = RM_PMIC_RAA271084_ClearFaults,        /* PRQA S 3635 # Advisory R-17.12 */
    .wdtConfigure       = RM_PMIC_RAA271084_ConfigureWDT,       /* PRQA S 3635 # Advisory R-17.12 */
    .wdtRefresh         = RM_PMIC_RAA271084_TriggerWWDT,        /* PRQA S 3635 # Advisory R-17.12 */
    .spreadSpectrumSet  = RM_PMIC_RAA271084_SpreadSpectrumSet,  /* PRQA S 3635 # Advisory R-17.12 */
    .outputPullDownSet  = RM_PMIC_RAA271084_OutputPullDownSet,  /* PRQA S 3635 # Advisory R-17.12 */
    .stateSet           = RM_PMIC_RAA271084_StateSet,           /* PRQA S 3635 # Advisory R-17.12 */
    .pinCfgSet          = RM_PMIC_RAA271084_PinConfig,          /* PRQA S 3635 # Advisory R-17.12 */
    .outputVoltageSet   = RM_PMIC_RAA271084_OutputVoltageSet,   /* PRQA S 3635 # Advisory R-17.12 */
    .outputVoltageGet   = RM_PMIC_RAA271084_OutputVoltageGet,   /* PRQA S 3635 # Advisory R-17.12 */
    .thresholdSet       = RM_PMIC_RAA271084_ThresholdSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .write              = RM_PMIC_RAA271084_Write,              /* PRQA S 3635 # Advisory R-17.12 */
    .read               = RM_PMIC_RAA271084_Read,               /* PRQA S 3635 # Advisory R-17.12 */
    .powerGoodStatusGet = RM_PMIC_RAA271084_PowerGoodStatusGet, /* PRQA S 3635 # Advisory R-17.12 */
    .stateGet           = RM_PMIC_RAA271084_StateGet,           /* PRQA S 3635 # Advisory R-17.12 */
    .pinStatusGet       = RM_PMIC_RAA271084_PinStatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .amuxGet            = RM_PMIC_RAA271084_AMUXGet             /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_RAA271084
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open the RAA271084 device driver.
 *
 * Opens the lower layers, detects the current SPI frame format and validates the device ID before any register write.
 * The configured protocol CRC mode and DCDC switching frequency are then applied.
 *
 * @note FAULT_RESP9 is not restored by Close because a full-byte restore could trigger MANUAL_FAULT.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA271084 control block.
 * @param[in]  p_cfg                   Pointer to the RAA271084 device configuration.
 *
 * @retval FSP_SUCCESS                 Device was opened and the device ID is supported.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        Device is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Configuration is not valid.
 * @retval FSP_ERR_UNSUPPORTED         A required lower-layer API is missing, the device ID is not supported, or
 *                                     440 kHz DCDC switching frequency is requested on the ASIL-B variant.
 * @retval FSP_ERR_INVALID_DATA        Invalid configuration or data, SEL_DEV_MODE1 readback mismatch, or the protocol
 *                                     CRC mode could not be confirmed or switched (OPT_DEV_MODE1 readback mismatch).
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_HW_CONDITION The PMIC hardware is not in the required condition.
 * @return                             Other transport, CRC, timer, or register access error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_Open (pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA271084_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                    /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA271084_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN != p_ctrl->open, (FSP_ERR_ALREADY_OPEN));                                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Select the RAA271084 runtime identity. The configuration is not modified. No OPT shadow mask override:
     * the family core uses the register table masks, as the RAA271084 driver does. */
    p_ctrl->device_model = PMIC_RAA27108X_DEVICE_RAA271084;
    for (uint16_t i = 0U; i < PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX; i++)
    {
        p_ctrl->opt_shadow_mask_override[i] = 0U;
    }

    /* Not used by the family core for RAA271084: COREMON / Q&A WDT handling follows the configured variant. */
    p_ctrl->configure_coremon = false;
    p_ctrl->configure_qa_wdt  = false;

    return rm_pmic_raa27108x_open(p_api_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Close the RAA271084 device driver.
 *
 * Restores the OPT shadow values applied in Open and closes the lower layers. If any step fails, the first error is
 * returned and the driver stays open.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA271084 control block.
 *
 * @retval FSP_SUCCESS                 Device was closed.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                            First OPT shadow restore, timer, CRC, or transport lower-layer close error.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_Close (pmic_device_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_close(p_api_ctrl);
}

/*******************************************************************************************************************//**
 * @brief Read selected RAA271084 fault record registers.
 *
 * @param[in]      p_api_ctrl          Pointer to the RAA271084 control block.
 * @param[in,out]  p_status            Fault register list. The driver writes each current fault value here.
 *
 * @retval FSP_SUCCESS                 Fault records were read.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    A requested fault register or mask is not valid for this device.
 * @retval FSP_ERR_INVALID_DATA        Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                             Register access error returned by the lower layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_FaultStatusGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_fault_status_get(p_api_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Read the power-good state of selected RAA271084 output rails.
 *
 * @param[in,out] p_api_ctrl Pointer to the RAA271084 control block.
 * @param[in,out] p_status   Selected rail mask and power-good result.
 *
 * @retval FSP_SUCCESS          Register read succeeded, selected rails may still be not good.
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The rail mask is invalid.
 * @retval FSP_ERR_INVALID_DATA Invalid protocol response or register data.
 * @retval FSP_ERR_ABORTED      A lower-layer transfer was aborted.
 * @return                     Register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_PowerGoodStatusGet (pmic_device_ctrl_t * const       p_api_ctrl, /* PRQA S 1505 # Published middleware */
                                                pmic_power_good_status_t * const p_status)
{
#if PMIC_RAA271084_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_status);

    pmic_raa271084_instance_ctrl_t const * p_ctrl = (pmic_raa271084_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(RAA271084_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((0UL != p_status->rail_mask) &&
                     (0UL == (p_status->rail_mask & ~PMIC_RAA271084_POWER_GOOD_ALL)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    return rm_pmic_raa27108x_power_good_status_get(p_api_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Clear selected RAA271084 fault record bits.
 *
 * RAA271084 fault records use RW0C behavior. The driver writes 0 only to the caller-selected bits, then reads the
 * selected fault records back into the caller buffer for self-check. If the underlying fault condition is still
 * present,
 * the fault record can remain set after this command succeeds.
 *
 * @param[in]     p_api_ctrl           Pointer to the RAA271084 control block.
 * @param[in,out] p_status             Fault register list and mask to clear. Updated with masked readback values.
 *
 * @retval FSP_SUCCESS                 Fault clear command and readback completed successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    A requested fault register or mask is not valid for this device.
 * @retval FSP_ERR_INVALID_DATA        Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                             Register access error returned by the lower layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_ClearFaults (pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_clear_faults(p_api_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Configure or stop the RAA271084 watchdog.
 *
 * Generated settings select the watchdog mode and fault responses. The runtime setting selects the lower and upper
 * window counts and whether the watchdog is enabled.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA271084 control block.
 * @param[in]  p_cfg                   Runtime watchdog setting.
 *
 * @retval FSP_SUCCESS                 Watchdog was configured, started, or stopped.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    A watchdog setting is outside the valid device range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Watchdog running state did not match the requested start or stop state.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_ConfigureWDT (pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_configure_wdt(p_api_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Refresh the active RAA271084 watchdog.
 *
 * Basic mode writes the fixed kick value. Q&A modes read the WDT LFSR and write the answer expected by the PMIC.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA271084 control block.
 *
 * @retval FSP_SUCCESS                 Watchdog was refreshed.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_MODE        The active watchdog mode is not valid.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Watchdog was not running after the refresh write.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_TriggerWWDT (pmic_device_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_trigger_wwdt(p_api_ctrl);
}

/*******************************************************************************************************************//**
 * @brief Read one byte from an RAA271084 register.
 *
 * @warning Raw register access. The caller must interpret the register contents.
 *
 * @warning The driver APIs are not reentrant. Calls for one instance must be serialized by the application.
 *
 * @param[in]   p_api_ctrl             Pointer to the RAA271084 control block.
 * @param[in]   reg                    Register address to read.
 * @param[out]  p_data                 Pointer to store the register value.
 *
 * @retval FSP_SUCCESS                 Register was read successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Register address is outside the 10-bit address range.
 * @retval FSP_ERR_INVALID_DATA        CRC check failed when protocol CRC is enabled.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                            Other transport-specific FSP error code.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_Read (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_read(p_api_ctrl, reg, p_data);
}

/*******************************************************************************************************************//**
 * @brief Write one byte to an RAA271084 register.
 *
 * This function writes one device register through the configured PMIC transport and active protocol settings.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA271084 control block.
 * @param[in]  reg                     Register address to write.
 * @param[in]  data                    Register value to write.
 *
 * @retval FSP_SUCCESS                 Register was written successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Register address is outside the 10-bit address range.
 * @retval FSP_ERR_INVALID_HW_CONDITION host_msgcnt_check is enabled and HOST_MSGCNT did not increase by the expected
 * write count.
 * @retval FSP_ERR_UNSUPPORTED          The requested feature, register, or device option is unsupported.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                            Other transport-specific FSP error code.
 *
 * @warning This API provides raw register access. The caller must not write reserved bits unless the selected
 *          register definition explicitly allows it.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_Write (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_write(p_api_ctrl, reg, data);
}

/*******************************************************************************************************************//**
 * @brief Configure the spread-spectrum modulation of the PMIC switching regulators.
 *
 * Programs the spread spectrum algorithm of the DCDC switching regulators.
 *
 * @note This is supported only on ASIL-D variants of RAA271084.
 *
 * @param[in]  p_api_ctrl             Pointer to the device control block.
 * @param[in]  spread_spectrum_mode    Spread spectrum algorithm to program.
 *
 * @retval FSP_SUCCESS                Spread spectrum configured and verified.
 * @retval FSP_ERR_ASSERTION          A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN           The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT   The requested mode is not valid for this device.
 * @retval FSP_ERR_UNSUPPORTED        The selected device variant does not support spread spectrum.
 * @retval FSP_ERR_WRITE_FAILED       Readback verification failed.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_TIMEOUT              The operation did not complete within the timeout.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_SpreadSpectrumSet (pmic_device_ctrl_t * const p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                               pmic_algorithm_t const     spread_spectrum_mode)
{
    return rm_pmic_raa27108x_spread_spectrum_set(p_api_ctrl, spread_spectrum_mode);
}

/*******************************************************************************************************************//**
 * @brief Configure output pull-down settings.
 *
 * Configures the output pull-down resistors for the switching regulators and LDOs.
 *
 * @param[in]  p_api_ctrl             Pointer to the device control block.
 * @param[in]  p_config               Pull-down configuration structure.
 *
 * @retval FSP_SUCCESS                Pull-down configuration updated successfully.
 * @retval FSP_ERR_ASSERTION          A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN           The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT   Ambiguous or invalid configuration value.
 * @retval FSP_ERR_WRITE_FAILED       OPT_PD_CTRL readback mismatch.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_OutputPullDownSet (pmic_device_ctrl_t * const        p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                               pmic_output_pull_down_cfg_t const p_config)
{
    return rm_pmic_raa27108x_output_pull_down_set(p_api_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * @brief Set the operating state of the PMIC.
 *
 * Transition the PMIC to a new operating state (ACTIVE, DeepSTOP, PSTBY, EOT_ONLY, or PMIC_OFF) by writing
 * control registers and sequencing WAKE and PWR pins.
 *
 * @warning Transitioning to PMIC_OFF shuts down the device and disables communication.
 *
 * @param[in]  p_api_ctrl  Pointer to the device control block.
 * @param[in]  p_config    Pointer to the state configuration structure.
 *
 * @retval FSP_SUCCESS              Operating state transition completed successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver is not open.
 * @retval FSP_ERR_TIMEOUT          The PMIC did not reach the target state within the timeout.
 * @retval FSP_ERR_INVALID_ARGUMENT The requested target state is not supported.
 * @retval FSP_ERR_INVALID_STATE    The current PMIC state does not support an SPI state transition.
 * @retval FSP_ERR_NOT_ENABLED       Feature is not enabled.
 * @retval FSP_ERR_ABORTED           Operation was aborted.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_MODE         The operation is not valid in the current PMIC or watchdog mode.
 * @retval FSP_ERR_INVALID_HW_CONDITION The PMIC hardware is not in the required condition.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_StateSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_state_set(p_api_ctrl, p_config);
}

/*******************************************************************************************************************//**
 * @brief Read the current RAA271084 operational state.
 *
 * @param[in,out] p_api_ctrl Pointer to the RAA271084 control block.
 * @param[out]    p_state    One of PMIC_RAA271084_STATE_*, unchanged on error.
 *
 * @retval FSP_SUCCESS          State read successfully, including UNKNOWN.
 * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN     The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The device model is invalid.
 * @retval FSP_ERR_INVALID_DATA Invalid register data or device configuration.
 * @retval FSP_ERR_ABORTED Register access was aborted.
 * @return                     Register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_StateGet (pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state) /* PRQA S 1505 # Published middleware */
{
#if PMIC_RAA271084_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_state);
    pmic_raa271084_instance_ctrl_t const * p_ctrl = (pmic_raa271084_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(RAA271084_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(PMIC_RAA27108X_DEVICE_RAA271084 == p_ctrl->device_model, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t const err = rm_pmic_raa27108x_state_get(p_api_ctrl, p_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure a PMIC GPIO / control pin.
 *
 * Configures multiplexed pins (AMUX, INTB, RSTB, SSPB, or WDENB) with the specified mode and routing options.
 *
 * @note AMUX pin configuration is only available on ASIL-D variants.
 *
 * @param[in]  p_api_ctrl  Pointer to the device control block.
 * @param[in]  p_cfg       Pointer to the pin configuration structure.
 *
 * @retval FSP_SUCCESS              Pin configured successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The pin identifier or the configuration value is invalid.
 * @retval FSP_ERR_UNSUPPORTED      AMUX is requested on a non-ASIL-D variant, or WDENB pin is not configured as an
 *                                  output.
 * @retval FSP_ERR_WRITE_FAILED     Readback verification failed.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_PinConfig (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_pin_config(p_api_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Get the level of a RAA271084 pin (INTB, RSTB, SSPB or WDENB).
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271084 control block.
 * @param[in,out] p_status    p_status->pin is input. p_status->status is PMIC_RAA271084_PIN_VALUE_LOW or
 *                            PMIC_RAA271084_PIN_VALUE_HIGH, it is not written on error.
 *
 * @retval FSP_SUCCESS              Pin level read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The pin identifier is invalid for this device.
 * @retval FSP_ERR_UNSUPPORTED      The pin has no level readback (PMIC_PIN_AMUX).
 * @retval FSP_ERR_INVALID_DATA     Protocol CRC check failed.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                          Other register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_PinStatusGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status) /* PRQA S 1505 # Published middleware */
{
    return rm_pmic_raa27108x_pin_status_get(p_api_ctrl, p_status);
}

/*******************************************************************************************************************//**
 * @brief Get a stored signed offset correction value of the RAA271084, in millivolts.
 *
 * Read only. p_amux->type is a pmic_raa27108x_offset_type_t value (PMIC_RAA271084_OFFSET_TYPE_AMUX_BUFFER).
 *
 * @param[in]     p_api_ctrl  Pointer to the RAA271084 control block.
 * @param[in,out] p_amux        p_amux->type is input. offset_mv and raw are written only on success.
 *
 * @retval FSP_SUCCESS              Offset read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The offset type is invalid.
 * @retval FSP_ERR_UNSUPPORTED      The offset source is not available on the selected variant.
 * @retval FSP_ERR_INVALID_DATA     Protocol CRC check failed.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                          Other register access error returned by the family layer.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_AMUXGet (pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux) /* PRQA S 1505 # Published middleware */
{
    return rm_pmic_raa27108x_amux_get(p_api_ctrl, p_amux);
}

/*******************************************************************************************************************//**
 * @brief Set the output voltage of one or more PMIC rails.
 *
 * When the PMIC is ACTIVE, waits for the changed rails to report power good.
 *
 * @warning Incorrect voltage settings may damage the system or connected components.
 *
 * @note Power good confirms that the rail is inside its PG window, not that the new level is reached.
 *
 * @note If OPT_VOUT is also an OPT shadow entry, Close restores the value read before Open.
 *
 * @param[in]  p_api_ctrl  Pointer to the device control block.
 * @param[in]  p_cfg       Pointer to the output voltage configuration structure.
 *
 * @retval FSP_SUCCESS              Output voltages programmed successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT A rail identifier is invalid, rail count is out of range, or level is invalid.
 * @retval FSP_ERR_UNSUPPORTED      Output voltage selection is unsupported for the requested rail.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_HW_CONDITION A rail whose OPT_VOUT bit changed did not report power good within the settle
 *                                      timeout (faults are not cleared).
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_TIMEOUT              The operation did not complete within the timeout.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_OutputVoltageSet (pmic_device_ctrl_t * const              p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                              pmic_output_voltage_cfg_t const * const p_cfg)
{
    return rm_pmic_raa27108x_output_voltage_set(p_api_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Get output voltage configuration for one or more PMIC rails.
 *
 * Retrieves the configured output voltage codes for the specified rails.
 *
 * @param[in]      p_api_ctrl  Pointer to the device control block.
 * @param[in,out]  p_cfg       Pointer to the output voltage configuration structure.
 *
 * @retval FSP_SUCCESS              Output voltages read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT A rail identifier is invalid or rail count is out of range.
 * @retval FSP_ERR_UNSUPPORTED      Output voltage readback is unsupported for the requested rail mode.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_OutputVoltageGet (pmic_device_ctrl_t * const        p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                              pmic_output_voltage_cfg_t * const p_cfg)      /* PRQA S 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_output_voltage_get(p_api_ctrl, p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Configure warning and severe voltage thresholds for one or more rails.
 *
 * @note If a threshold register is also an OPT shadow entry, Close restores the value read before Open.
 *
 * @param[in] p_api_ctrl Pointer to the PMIC device control block.
 * @param[in] p_cfg      Pointer to threshold configuration for the rails to configure.
 *
 * @retval FSP_SUCCESS              All requested rails were configured successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver instance is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid rail or threshold combination. Nothing is written in this case.
 * @retval FSP_ERR_WRITE_FAILED     Threshold readback mismatch.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
fsp_err_t RM_PMIC_RAA271084_ThresholdSet (pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    return rm_pmic_raa27108x_threshold_set(p_api_ctrl, p_cfg);
}

/** @} (end addtogroup RM_PMIC_RAA271084) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/* None. */

/*******************************************************************************************************************//**
 * End of RAA271084 PMIC device driver.
 **********************************************************************************************************************/
