/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_RAA27108X_PRIVATE_H
#define RM_PMIC_RAA27108X_PRIVATE_H

/* Internal interface between the RAA27108X device wrappers and the family core. */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_raa27108x.h"

FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Shared entry-point validation constants. */
#define RAA27108X_OPEN                 (0x52413138U) /* "RA18" module open marker */
#define RAA27108X_PROTOCOL_ADDR_MAX    (0x03FFU)

/***********************************************************************************************************************
 * Internal function prototypes (family core entry points)
 **********************************************************************************************************************/

fsp_err_t rm_pmic_raa27108x_open(pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg);
fsp_err_t rm_pmic_raa27108x_close(pmic_device_ctrl_t * const p_api_ctrl);
fsp_err_t rm_pmic_raa27108x_fault_status_get(pmic_device_ctrl_t * const  p_api_ctrl,
                                             pmic_fault_status_t * const p_status);
fsp_err_t rm_pmic_raa27108x_clear_faults(pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);
fsp_err_t rm_pmic_raa27108x_configure_wdt(pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_cfg);
fsp_err_t rm_pmic_raa27108x_trigger_wwdt(pmic_device_ctrl_t * const p_api_ctrl);
fsp_err_t rm_pmic_raa27108x_read(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data);
fsp_err_t rm_pmic_raa27108x_power_good_status_get(pmic_device_ctrl_t * const       p_api_ctrl,
                                                  pmic_power_good_status_t * const p_status);
fsp_err_t rm_pmic_raa27108x_write(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data);
fsp_err_t rm_pmic_raa27108x_spread_spectrum_set(pmic_device_ctrl_t * const p_api_ctrl,
                                                pmic_algorithm_t const     spread_spectrum_mode);
fsp_err_t rm_pmic_raa27108x_output_pull_down_set(pmic_device_ctrl_t * const        p_api_ctrl,
                                                 pmic_output_pull_down_cfg_t const p_config);
fsp_err_t rm_pmic_raa27108x_state_set(pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config);
fsp_err_t rm_pmic_raa27108x_state_get(pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state);
fsp_err_t rm_pmic_raa27108x_pin_config(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg);
fsp_err_t rm_pmic_raa27108x_pin_status_get(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status);
fsp_err_t rm_pmic_raa27108x_amux_get(pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux);

/* PRQA S 1712 ++ # Required R-5.1 */
fsp_err_t rm_pmic_raa27108x_output_voltage_set(pmic_device_ctrl_t * const              p_api_ctrl,
                                               pmic_output_voltage_cfg_t const * const p_cfg);
fsp_err_t rm_pmic_raa27108x_output_voltage_get(pmic_device_ctrl_t * const        p_api_ctrl,
                                               pmic_output_voltage_cfg_t * const p_cfg);

/* PRQA S 1712 -- */
fsp_err_t rm_pmic_raa27108x_threshold_set(pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_cfg);

FSP_FOOTER

#endif                                 /* RM_PMIC_RAA27108X_PRIVATE_H */
