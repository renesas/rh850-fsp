/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_DEVICE_H
#define RM_PMIC_DEVICE_H

#include "rm_pmic_api.h"

FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_DEVICE PMIC Device Interface
 * @ingroup RENESAS_PMIC_INTERFACES
 * @brief Device-specific PMIC interface used by the generic PMIC middleware layer.
 *
 * This interface defines the device abstraction layer for PMIC drivers.
 *
 * @note This interface is intended to be used by PMIC middleware implementations. Application code should use
 *       @ref pmic_instance_t and @ref pmic_api_t instead of directly accessing this layer.
 * @note Register addresses, register bit definitions, fault clear behavior, watchdog sequence, and timing constraints
 *       are device-specific and must follow the selected PMIC datasheet/manual.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
/** PMIC device control block. Allocate an instance of the device-specific control block and cast to this type. */
typedef void pmic_device_ctrl_t;

/** PMIC device-specific configuration. */
typedef struct st_pmic_device_cfg      /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    void const * p_extend;             ///< Pointer to device-specific extended configuration.
} pmic_device_cfg_t;

/** PMIC device API table. */
typedef struct st_pmic_device_api      /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    /** Open and initialize the PMIC device instance.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC device control block.
     * @param[in]     p_cfg  Pointer to PMIC device configuration.
     *
     * @retval FSP_SUCCESS              PMIC device successfully opened.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_ALREADY_OPEN     PMIC device instance is already open.
     * @return                          Other implementation-specific FSP error code.
     *
     * @note The configuration structure passed to this function must remain valid while the device instance is open.
     */
    fsp_err_t (* open)(pmic_device_ctrl_t * const p_ctrl, pmic_device_cfg_t const * const p_cfg);

    /** Close the PMIC device instance.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC device control block.
     *
     * @retval FSP_SUCCESS              PMIC device successfully closed.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @return                          Other implementation-specific FSP error code.
     */
    fsp_err_t (* close)(pmic_device_ctrl_t * const p_ctrl);

    /** Read device-specific fault record registers.
     *
     * @param[in,out] p_ctrl   Pointer to a device-specific PMIC device control block.
     * @param[in,out] p_status Pointer to fault status request and result buffer.
     *
     * @retval FSP_SUCCESS              Fault status successfully read.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Fault status read is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code.
     *
     * @note Fault register identifiers, masks, and returned fault bit meanings are device-specific.
     */
    fsp_err_t (* faultStatusGet)(pmic_device_ctrl_t * const p_ctrl, pmic_fault_status_t * const p_status);

    /** Clear device-specific fault record bits.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC device control block.
     * @param[in,out] p_status Fault status entries that select which fault bits to clear and receive readback values.
     *
     * @retval FSP_SUCCESS              Fault clear command and readback completed successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Fault clear is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code.
     *
     * @warning Fault clear behavior is PMIC-specific. The implementation must follow the selected PMIC
     *          datasheet/manual and must not clear unrelated or reserved status bits.
     */
    fsp_err_t (* faultClear)(pmic_device_ctrl_t * const p_ctrl, pmic_fault_status_t * const p_status);

    /** Configure, start, or stop the PMIC device watchdog.
     *
     * @param[in,out] p_ctrl   Pointer to a device-specific PMIC device control block.
     * @param[in,out] p_config Pointer to watchdog runtime configuration.
     *
     * @retval FSP_SUCCESS              Watchdog operation completed successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Requested watchdog mode is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code.
     *
     * @note Watchdog timing range, enable/disable sequence, window mode support, and challenge-response sequence
     *       are PMIC-specific.
     */
    fsp_err_t (* wdtConfigure)(pmic_device_ctrl_t * const p_ctrl, pmic_wdt_mode_t * const p_config);

    /** Refresh the PMIC device watchdog.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC device control block.
     *
     * @retval FSP_SUCCESS              Watchdog successfully refreshed.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Watchdog refresh is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code.
     *
     * @note Watchdog refresh command, key value, timing restriction, and error behavior are PMIC-specific.
     */
    fsp_err_t (* wdtRefresh)(pmic_device_ctrl_t * const p_ctrl);

    /** Read one byte from a PMIC device register.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC device control block.
     * @param[in]     reg    Device-specific register address.
     * @param[out]    p_data Pointer to store the read data byte.
     *
     * @retval FSP_SUCCESS              Register successfully read.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Raw register read is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code.
     */
    fsp_err_t (* read)(pmic_device_ctrl_t * const p_ctrl, uint16_t const reg, uint8_t * const p_data);

    /** Write one byte to a PMIC device register.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC device control block.
     * @param[in]     reg    Device-specific register address.
     * @param[in]     data   Data byte to write.
     *
     * @retval FSP_SUCCESS              Register successfully written.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Raw register write is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code.
     *
     * @warning The caller or implementation must avoid writing reserved bits. Reserved-bit handling must follow
     *          the selected PMIC datasheet/manual.
     */
    fsp_err_t (* write)(pmic_device_ctrl_t * const p_ctrl, uint16_t const reg, uint8_t const data);

    /** Configure the spread-spectrum modulation of the PMIC switching regulators.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC control block.
     * @param[in]     mode   Spread-spectrum algorithm / mode to apply
     *                       (e.g. disabled, triangular, pseudo-random).
     *
     * @retval FSP_SUCCESS              Spread-spectrum mode configured successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Spread-spectrum configuration is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code
     */
    fsp_err_t (* spreadSpectrumSet)(pmic_device_ctrl_t * const p_ctrl, pmic_algorithm_t mode);

    /** Enable or disable the output pull-down resistors of the PMIC rails.
     *
     * @param[in,out] p_ctrl   Pointer to a device-specific PMIC control block.
     * @param[in]     config   Pointer to a configuration structure describing
     *                         which output rails (e.g. LDO2/LDO3/LDO4) have
     *                         their pull-down enabled or disabled.
     *
     * @retval FSP_SUCCESS              Output pull-down configuration applied successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Output pull-down configuration is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code
     */
    fsp_err_t (* outputPullDownSet)(pmic_device_ctrl_t * const p_ctrl, pmic_output_pull_down_cfg_t const config);

    /** Set the operating state of the PMIC device.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC control block.
     * @param[in]     p_cfg  Pointer to a state configuration structure that
     *                       describes the target state (e.g. ACTIVE, STANDBY,
     *                       DEEP-SLEEP, RESET, OFF) and any associated
     *                       transition options.
     *
     * @retval FSP_SUCCESS              PMIC state transition requested successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      State configuration is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code
     */
    fsp_err_t (* stateSet)(pmic_device_ctrl_t * const p_ctrl, pmic_state_cfg_t const * const p_cfg);

    /** Configure a PMIC GPIO / control pin.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC control block.
     * @param[in]     p_cfg  Pointer to a pin configuration structure
     *                       describing the target pin and its mode
     *                       (e.g. output low, output high, fault indicator,
     *                       clock output, WDT kick input).
     *
     * @retval FSP_SUCCESS              Pin configuration applied successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Pin configuration is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code
     */
    fsp_err_t (* pinCfgSet)(pmic_device_ctrl_t * const p_ctrl, pmic_pin_config_t const * const p_cfg);

    /** Set output voltage configuration for one or more PMIC rails.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC control block.
     * @param[in]     p_cfg  Pointer to output voltage configuration.
     *
     * @retval FSP_SUCCESS              Output voltage configuration applied successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Output voltage configuration is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code
     */
    fsp_err_t (* outputVoltageSet)(pmic_device_ctrl_t * const p_ctrl, pmic_output_voltage_cfg_t const * const p_cfg);

    /** Get output voltage configuration for one or more PMIC rails.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC control block.
     * @param[in,out] p_cfg  Pointer to output voltage configuration and output buffers.
     *
     * @retval FSP_SUCCESS              Output voltage configuration read successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         PMIC device instance is not open.
     * @retval FSP_ERR_UNSUPPORTED      Output voltage readback is not supported by the selected PMIC device.
     * @return                          Other implementation-specific FSP error code
     */
    fsp_err_t (* outputVoltageGet)(pmic_device_ctrl_t * const p_ctrl, pmic_output_voltage_cfg_t * const p_cfg);

    /** Set UV/OV warning and severe thresholds for one or more PMIC rails.
     *
     * @param[in,out] p_ctrl  Pointer to a device-specific PMIC control block.
     * @param[in]     p_list  Pointer to threshold list configuration.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     * @retval FSP_ERR_UNSUPPORTED      Threshold configuration is not supported
     *                                  by the selected PMIC device.
     *
     * @note Threshold percentage values and register layout are device-specific.
     *       Refer to the selected PMIC manual for valid threshold ranges.
     */
    fsp_err_t (* thresholdSet)(pmic_device_ctrl_t * const p_ctrl, pmic_threshold_t const * const p_list);

    /** Read the current power-good state of the selected output rails.
     *
     * @param[in,out] p_ctrl   Pointer to a device-specific PMIC control block.
     * @param[in,out] p_status Rail mask request and power-good result.
     *
     * @retval FSP_SUCCESS          Status read successfully; selected rails may still be not good.
     * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN     PMIC device is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT The rail mask is zero or contains unsupported bits.
     * @return                     Device-specific register access error.
     */
    fsp_err_t (* powerGoodStatusGet)(pmic_device_ctrl_t * const p_ctrl, pmic_power_good_status_t * const p_status);

    /** Read the current device operational state.
     *
     * @param[in,out] p_ctrl  Pointer to a device-specific PMIC control block.
     * @param[out]    p_state Device-specific STATE_* value; unchanged on error.
     *
     * @retval FSP_SUCCESS       State read successfully, including UNKNOWN.
     * @retval FSP_ERR_ASSERTION A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN  PMIC device is not open.
     * @return                  Device-specific register access error.
     */
    fsp_err_t (* stateGet)(pmic_device_ctrl_t * const p_ctrl, uint32_t * const p_state);

    /** Get the status of a PMIC pin.
     *
     * @param[in,out] p_ctrl   Pointer to a device-specific PMIC control block.
     * @param[in,out] p_status p_status->pin is input; p_status->status is the device-specific pin status output.
     *
     * @retval FSP_SUCCESS          Pin status read successfully.
     * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN     PMIC device is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT The pin is invalid.
     * @retval FSP_ERR_UNSUPPORTED  The device or pin does not support pin status readback.
     * @return                     Device-specific register access error.
     */
    fsp_err_t (* pinStatusGet)(pmic_device_ctrl_t * const p_ctrl, pmic_pin_status_t * const p_status);

    /** Get a stored signed AMUX offset correction value, in millivolts.
     *
     * @param[in,out] p_ctrl Pointer to a device-specific PMIC control block.
     * @param[in,out] p_amux p_amux->type is input; offset_mv and raw are output.
     *
     * @retval FSP_SUCCESS          AMUX offset read successfully.
     * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN     PMIC device is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT The offset source type is invalid.
     * @retval FSP_ERR_UNSUPPORTED  The device or variant does not support the offset source.
     * @return                     Device-specific register access error.
     */
    fsp_err_t (* amuxGet)(pmic_device_ctrl_t * const p_ctrl, pmic_offset_t * const p_amux);
} pmic_device_api_t;

/** PMIC device instance. */
struct st_pmic_device_instance         /* PRQA S 3630 # Advisory R-4.8 */
{
    pmic_device_ctrl_t      * p_ctrl;  ///< Pointer to a device-specific PMIC device control block.
    pmic_device_cfg_t const * p_cfg;   ///< Pointer to PMIC device configuration.
    pmic_device_api_t const * p_api;   ///< Pointer to PMIC device API table.
};

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_DEVICE)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_DEVICE_H */
