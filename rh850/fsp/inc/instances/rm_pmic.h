/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_H
#define RM_PMIC_H

#include "bsp_api.h"
#include "rm_pmic_api.h"
#include "rm_pmic_device.h"
#include "rm_pmic_transport.h"
#include "rm_pmic_cfg.h"

FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_COMMON_MIDDLEWARE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/*******************************************************************************************************************//**
 * @brief PMIC middleware extended configuration.
 *
 * This structure connects the generic PMIC middleware layer to a device-specific PMIC implementation and an optional
 * transport implementation.
 *
 * @note The objects referenced by this structure must remain valid while the PMIC instance is open.
 **********************************************************************************************************************/
typedef struct st_pmic_extended_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_device_instance_t const    * p_device;         ///< Pointer to the device-specific PMIC instance.
    pmic_transport_instance_t const * p_transport;      ///< Pointer to the PMIC transport instance.
} pmic_extended_cfg_t;

/*******************************************************************************************************************//**
 * @brief PMIC middleware instance control block.
 *
 * This structure stores runtime state for the generic PMIC middleware layer. Application code must not modify members
 * of this structure directly.
 **********************************************************************************************************************/
typedef struct st_pmic_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                        open;               ///< Module open state marker.
    pmic_cfg_t const              * p_cfg;              ///< Pointer to PMIC configuration.
    pmic_device_instance_t const  * p_device_instance;  ///< Pointer to device-specific PMIC instance.
    external_irq_instance_t const * p_irq_instance;     ///< Pointer to external IRQ instance used for PMIC interrupt.
    void (* p_callback)(pmic_callback_args_t * p_args); ///< User callback function.
} pmic_instance_ctrl_t;

/** PMIC middleware API instance. */
extern pmic_api_t const g_pmic_api;

fsp_err_t RM_PMIC_Open(pmic_ctrl_t * const p_api_ctrl, pmic_cfg_t const * const p_cfg);

fsp_err_t RM_PMIC_Close(pmic_ctrl_t * const p_api_ctrl);

fsp_err_t RM_PMIC_FaultStatusGet(pmic_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);

fsp_err_t RM_PMIC_PowerGoodStatusGet(pmic_ctrl_t * const p_api_ctrl, pmic_power_good_status_t * const p_status);

fsp_err_t RM_PMIC_FaultClear(pmic_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);

fsp_err_t RM_PMIC_WdtConfigure(pmic_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_config);

fsp_err_t RM_PMIC_WdtRefresh(pmic_ctrl_t * const p_api_ctrl);

fsp_err_t RM_PMIC_Read(pmic_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data);

fsp_err_t RM_PMIC_Write(pmic_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data);

fsp_err_t RM_PMIC_SpreadSpectrumSet(pmic_ctrl_t * const p_api_ctrl, pmic_algorithm_t mode);

fsp_err_t RM_PMIC_OutputPullDownSet(pmic_ctrl_t * const p_api_ctrl, pmic_output_pull_down_cfg_t const config);

fsp_err_t RM_PMIC_StateSet(pmic_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config);
fsp_err_t RM_PMIC_StateGet(pmic_ctrl_t * const p_api_ctrl, uint32_t * const p_state);

fsp_err_t RM_PMIC_PinConfig(pmic_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg);

fsp_err_t RM_PMIC_OutputVoltageSet(pmic_ctrl_t * const p_api_ctrl, pmic_output_voltage_cfg_t const * const p_config);

fsp_err_t RM_PMIC_OutputVoltageGet(pmic_ctrl_t * const p_api_ctrl, pmic_output_voltage_cfg_t * const p_config);

fsp_err_t RM_PMIC_ThresholdSet(pmic_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_list);

fsp_err_t RM_PMIC_PinStatusGet(pmic_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status);

fsp_err_t RM_PMIC_AMUXGet(pmic_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux);

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_PMIC_COMMON_MIDDLEWARE)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_H */
