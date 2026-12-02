/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_API_H
#define RM_PMIC_API_H

#include "bsp_api.h"
#include "r_external_irq_api.h"
#include "r_timer_api.h"

FSP_HEADER

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_API PMIC API / PMIC Interface
 * @ingroup RENESAS_PMIC_INTERFACES
 * @brief Interface definition for Power Management IC (PMIC) middleware drivers.
 *
 * This interface defines a common API for PMIC devices. Device-specific behavior, register definitions, voltage
 * configuration formats, fault handling, watchdog sequences, and diagnostic support are provided by each PMIC
 * implementation.
 *
 * @note The configuration structure passed to @ref pmic_api_t::open must remain valid while the module is open.
 * @note This API does not define PMIC register bit meanings. Refer to the selected PMIC device datasheet/manual.
 *
 * @{
 **********************************************************************************************************************/

/** PMIC callback event. */
typedef enum e_pmic_event
{
    PMIC_EVENT_SUCCESS = 0U,           ///< Requested operation completed successfully.
    PMIC_EVENT_ERROR,                  ///< PMIC driver or device-specific error event occurred.
    PMIC_EVENT_INTERRUPT,              ///< PMIC interrupt notification event occurred.
} pmic_event_t;

/** PMIC spread spectrum algorithm selection. */
typedef enum e_pmic_algorithm
{
    PMIC_ALGORITHM_SPREAD_SPECTRUM_DIS = 0, ///< Disable spread spectrum.
    PMIC_ALGORITHM_TWO_SLOPE_MODULATION,    ///< Two-slope modulation.
    PMIC_ALGORITHM_RANDOM_DWELL_1_8_CYC,    ///< Pseudo-random dwell from 1 to 8 cycles.
    PMIC_ALGORITHM_RANDOM_DWELL_4_32_CYC,   ///< Pseudo-random dwell between 4 and 32 cycles.
    PMIC_ALGORITHM_TRIANGULAR_MODULATION,   ///< Triangular modulation.
    PMIC_ALGORITHM_FIXED_DWELL_4_CYC,       ///< Fixed dwell for 4 cycles with pseudo-random frequency.
    PMIC_ALGORITHM_FIXED_DWELL_8_CYC,       ///< Fixed dwell for 8 cycles with pseudo-random frequency.
    PMIC_ALGORITHM_FIXED_DWELL_24_CYC       ///< Fixed dwell for 24 cycles with pseudo-random frequency.
} pmic_algorithm_t;

/** PMIC pin identifiers exposed by the generic PMIC API. */
typedef enum e_pmic_pin
{
    PMIC_PIN_GPIO = 0,                 ///< GPIO pin
    PMIC_PIN_RSTB,                     ///< RSTB pin (test-mode override)
    PMIC_PIN_AMUX,                     ///< AMUX pin (analog/digital signal output)
    PMIC_PIN_WDENB,                    ///< WDENB pin (watchdog enable / power-good output)
    PMIC_PIN_INTB,                     ///< INTB pin (test-mode override)
    PMIC_PIN_SSPB,                     ///< SSPB pin (test-mode override)
} pmic_pin_t;

/** PMIC watchdog timing mode. */
typedef enum e_pmic_wdt_timing_mode
{
    PMIC_WDT_TIMING_MODE_DISABLE = 0,  ///< Watchdog timing disabled.
    PMIC_WDT_TIMING_MODE_10US_TICK,    ///< Watchdog counter uses a 10 microsecond tick.
    PMIC_WDT_TIMING_MODE_100US_TICK,   ///< Watchdog counter uses a 100 microsecond tick.
    PMIC_WDT_TIMING_MODE_1MS_TICK,     ///< Watchdog counter uses a 1 millisecond tick.
    PMIC_WDT_TIMING_MODE_10MS_TICK,    ///< Watchdog counter uses a 10 millisecond tick.
    PMIC_WDT_TIMING_MODE_100MS_TICK,   ///< Watchdog counter uses a 100 millisecond tick.
    PMIC_WDT_TIMING_MODE_1S_TICK,      ///< Watchdog counter uses a 1 second tick.
} pmic_wdt_timing_mode_t;

/** PMIC control block. Allocate an instance of the device-specific control block and cast to this type. */
typedef void pmic_ctrl_t;

/** Forward declaration for a device-specific PMIC instance. */
typedef struct st_pmic_device_instance pmic_device_instance_t;

/** PMIC callback argument structure. */
typedef struct st_pmic_callback_args
{
    pmic_event_t event;                ///< Event that caused the callback.
    void       * p_context;            ///< User context provided in @ref pmic_cfg_t::p_context.
} pmic_callback_args_t;

/** Device-specific fault status register request. */
typedef struct st_pmic_fault_status_device
{
    uint16_t fault_status;             ///< Device-specific fault status register address or identifier.
    uint8_t  fault_status_mask;        ///< Fault bits selected by the caller.
    uint8_t  fault_current;            ///< Fault bits returned by the device after applying the selected mask.
} pmic_fault_status_device_t;

/** Fault status register list used for fault read or clear operations. */
typedef struct st_pmic_fault_status
{
    pmic_fault_status_device_t * p_fault_info; ///< Pointer to an array of fault status entries.
    uint8_t fault_count;                       ///< Number of entries in @ref p_fault_info.
} pmic_fault_status_t;

/** Power-good status request and snapshot for device-specific output rails. */
typedef struct st_pmic_power_good_status
{
    uint32_t rail_mask;                ///< Input mask formed by ORing the selected device's power-good rail macros.
    uint32_t good_mask;                ///< Output mask of selected rails that currently report power good.
} pmic_power_good_status_t;

/** PMIC output voltage rail configuration. */
typedef struct st_pmic_output_voltage
{
    uint8_t rail;                      ///< Rail index.
    uint8_t level;                     ///< Voltage level (device-specific enum value).
} pmic_output_voltage_t;

/** PMIC output voltage configuration for one or more rails. */
typedef struct st_pmic_output_voltage_cfg
{
    uint8_t                 rail_count; ///< Number of entries in @ref p_rails.
    pmic_output_voltage_t * p_rails;    ///< Pointer to an array of rail voltage configurations.
} pmic_output_voltage_cfg_t;

/** PMIC threshold configuration for one rail. */
typedef struct st_pmic_threshold_cfg
{
    uint8_t rail;                      ///< Rail index (device-specific enum value).
    uint8_t warn_uv;                   ///< Under-voltage warning threshold (device-specific enum value).
    uint8_t warn_ov;                   ///< Over-voltage warning threshold (device-specific enum value).
    uint8_t sev_uv;                    ///< Severe under-voltage threshold (device-specific enum value).
    uint8_t sev_ov;                    ///< Severe over-voltage threshold (device-specific enum value).
} pmic_threshold_cfg_t;

/** PMIC threshold configuration for multiple rails. */
typedef struct st_pmic_threshold
{
    uint8_t                rail_count;        ///< Number of entries in p_thresholds.
    pmic_threshold_cfg_t * p_thresholds;      ///< Pointer to array of threshold configs.
} pmic_threshold_t;

/** PMIC output pull-down configuration. */
typedef uint32_t pmic_output_pull_down_cfg_t; ///< Device-specific output pull-down configuration value.

/** PMIC pin configuration. */
typedef struct st_pmic_pin_config
{
    pmic_pin_t pin;                    ///< External pin number or device-specific internal pin/register identifier.
    uint32_t   value;                  ///< Device-specific pin value or action.
} pmic_pin_config_t;

/** PMIC state configuration. */
typedef struct st_pmic_state_cfg
{
    uint32_t pin;                      ///< External GPIO pin associated with the PMIC state transition.
    uint32_t state;                    ///< Device-specific target state.
} pmic_state_cfg_t;

/** PMIC pin status query. */
typedef struct st_pmic_pin_status
{
    pmic_pin_t pin;                    ///< [in]  Pin to query.
    uint32_t   status;                 ///< [out] Device-specific pin status.
} pmic_pin_status_t;

/** PMIC signed offset correction value. */
typedef struct st_pmic_offset
{
    uint32_t type;                     ///< [in]  Device-specific offset source selector.
    int32_t  offset_mv;                ///< [out] Signed offset correction value, in millivolts.
    uint32_t raw;                      ///< [out] Raw register field value (device-specific, for diagnostics).
} pmic_offset_t;

/** PMIC runtime watchdog window configuration. */
typedef struct st_pmic_wdt_mode
{
    uint8_t slow_count_tick;           ///< Upper watchdog window counter value.
    uint8_t fast_count_tick;           ///< Lower watchdog window counter value.
    bool    enable_wdt;                ///< true to configure/start the watchdog, false to stop it.
} pmic_wdt_mode_t;

/** PMIC driver configuration. */
typedef struct st_pmic_cfg
{
    void (* p_callback)(pmic_callback_args_t * p_args); ///< User callback called from PMIC driver context.
    void       * p_context;                             ///< User context passed to the callback.
    void const * p_extend;                              ///< Pointer to device-specific extended configuration.
    external_irq_instance_t const * p_irq;              ///< Optional external IRQ instance for PMIC interrupt input.
    timer_instance_t const        * p_timer;            ///< Optional timer instance for PMIC timing operations.
} pmic_cfg_t;

/** PMIC API table. */
typedef struct st_pmic_api
{
    /** Open and initialize the PMIC driver instance.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     p_cfg  Pointer to PMIC configuration.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* open)(pmic_ctrl_t * const p_ctrl, pmic_cfg_t const * const p_cfg);

    /** Close the PMIC driver instance.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* close)(pmic_ctrl_t * const p_ctrl);

    /** Set output voltage configuration for one or more PMIC rails.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     p_cfg  Pointer to output voltage configuration.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     * @retval FSP_ERR_UNSUPPORTED      Output voltage selection is unsupported for the requested rail.
     *
     * @note The caller must provide valid rail entries and device-specific voltage configuration buffers.
     */
    fsp_err_t (* outputVoltageSet)(pmic_ctrl_t * const p_ctrl, pmic_output_voltage_cfg_t const * const p_cfg);

    /** Get output voltage configuration for one or more PMIC rails.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in,out] p_cfg  Pointer to output voltage configuration and output buffers.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     *
     * @note The caller must provide valid rail entries and device-specific voltage configuration buffers.
     */
    fsp_err_t (* outputVoltageGet)(pmic_ctrl_t * const p_ctrl, pmic_output_voltage_cfg_t * const p_cfg);

    /** Set UV/OV warning and severe thresholds for one or more PMIC rails.
     *
     * @param[in,out] p_ctrl  Pointer to PMIC middleware control block.
     * @param[in]     p_list  Pointer to threshold list configuration.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     * @retval FSP_ERR_UNSUPPORTED      Threshold configuration is not supported
     *                                  by the selected PMIC device.
     *
     * @note Threshold percentage values and register layout are device-specific.
     *       Refer to the selected PMIC datasheet/manual for valid threshold ranges.
     */
    fsp_err_t (* thresholdSet)(pmic_ctrl_t * const p_ctrl, pmic_threshold_t const * const p_list);

    /** Read fault record bits from the selected PMIC device.
     *
     * @param[in,out] p_ctrl   Pointer to PMIC middleware control block.
     * @param[in,out] p_status Pointer to fault status request and result buffer.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     *
     * @note Fault register addresses, masks, and returned bit meanings are device-specific.
     */
    fsp_err_t (* faultStatusGet)(pmic_ctrl_t * const p_ctrl, pmic_fault_status_t * const p_status);

    /** Clear selected fault record bits on the selected PMIC device.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in,out] p_status Fault status entries that select which fault bits to clear and receive readback values.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     *
     * @warning Fault clear behavior is device-specific. The implementation must follow the PMIC Datasheet.
     */
    fsp_err_t (* faultClear)(pmic_ctrl_t * const p_ctrl, pmic_fault_status_t * const p_status);

    /** Configure, start, or stop the selected PMIC device WDT.
     *
     * @param[in,out] p_ctrl   Pointer to PMIC middleware control block.
     * @param[in,out] p_config Pointer to watchdog runtime configuration.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     *
     * @note Watchdog timing range, mode support, and refresh sequence are device-specific.
     */
    fsp_err_t (* wdtConfigure)(pmic_ctrl_t * const p_ctrl, pmic_wdt_mode_t * const p_config);

    /** Refresh the selected PMIC device watchdog.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     *
     * @note Watchdog refresh sequence is device-specific.
     */
    fsp_err_t (* wdtRefresh)(pmic_ctrl_t * const p_ctrl);

    /** Write one byte to a PMIC register.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     reg    Device-specific register address.
     * @param[in]     data   Data byte to write.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     *
     * @warning This API provides raw register access. The caller must not write reserved bits.
     */
    fsp_err_t (* write)(pmic_ctrl_t * const p_ctrl, uint16_t const reg, uint8_t const data);

    /** Read one byte from a PMIC register.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     reg    Device-specific register address.
     * @param[out]    p_data Pointer to store the read data byte.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* read)(pmic_ctrl_t * const p_ctrl, uint16_t const reg, uint8_t * const p_data);

    /** Configure the spread-spectrum modulation of the PMIC switching regulators.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     mode   Spread-spectrum algorithm / mode to apply
     *                       (e.g. disabled, triangular, pseudo-random).
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* spreadSpectrumSet)(pmic_ctrl_t * const p_ctrl, pmic_algorithm_t mode);

    /** Enable or disable the output pull-down resistors of the PMIC rails.
     *
     * @param[in,out] p_ctrl   Pointer to PMIC middleware control block.
     * @param[in]     config   Configuration structure describing
     *                         which output rails (e.g. LDO2/LDO3/LDO4) have
     *                         their pull-down enabled or disabled.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* outputPullDownSet)(pmic_ctrl_t * const p_ctrl, pmic_output_pull_down_cfg_t const config);

    /** Set the operating state of the PMIC device.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     p_cfg  Pointer to a state configuration structure that
     *                       describes the target state (e.g. ACTIVE, STANDBY,
     *                       DEEP-SLEEP, RESET, OFF) and any associated
     *                       transition options.
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* stateSet)(pmic_ctrl_t * const p_ctrl, pmic_state_cfg_t const * const p_cfg);

    /** Configure a PMIC GPIO / control pin.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in]     p_cfg  Pointer to a pin configuration structure
     *                       describing the target pin and its mode
     *                       (e.g. output low, output high, fault indicator,
     *                       clock output, watchdog kick input).
     *
     * @return FSP_SUCCESS on success, or an implementation-specific FSP error code.
     */
    fsp_err_t (* pinCfgSet)(pmic_ctrl_t * const p_ctrl, pmic_pin_config_t const * const p_cfg);

    /** Read one power-good snapshot for the selected PMIC rails.
     *
     * @param[in,out] p_ctrl   Pointer to PMIC middleware control block.
     * @param[in,out] p_status Rail mask request and power-good result.
     *
     * @retval FSP_SUCCESS          Status read successfully; selected rails may still be not good.
     * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN     PMIC middleware is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT The rail mask is zero or contains unsupported bits.
     * @retval FSP_ERR_UNSUPPORTED  The selected PMIC device does not provide this operation.
     * @return                     Device-specific register access error.
     *
     * @note A zero power-good bit does not distinguish a disabled rail from a rail that failed to become good.
     *       On success, good_mask contains only bits selected by rail_mask. On error, good_mask is unchanged.
     */
    fsp_err_t (* powerGoodStatusGet)(pmic_ctrl_t * const p_ctrl, pmic_power_good_status_t * const p_status);

    /** Read the current device operational state.
     *
     * @param[in,out] p_ctrl  Pointer to PMIC middleware control block.
     * @param[out]    p_state Device-specific STATE_* value; unchanged on error.
     *
     * @retval FSP_SUCCESS       State read successfully, including UNKNOWN.
     * @retval FSP_ERR_ASSERTION A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN  PMIC middleware is not open.
     * @retval FSP_ERR_UNSUPPORTED The selected device does not provide this operation.
     * @return                  Device-specific register access error.
     *
     * @note A communication failure does not imply PMIC_OFF.
     */
    fsp_err_t (* stateGet)(pmic_ctrl_t * const p_ctrl, uint32_t * const p_state);

    /** Get the status of a PMIC pin.
     *
     * @param[in,out] p_ctrl   Pointer to PMIC middleware control block.
     * @param[in,out] p_status p_status->pin is input; p_status->status is the device-specific pin status output.
     *
     * @retval FSP_SUCCESS          Pin status read successfully.
     * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN     PMIC middleware is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT The pin is invalid.
     * @retval FSP_ERR_UNSUPPORTED  The selected device or pin does not support pin status readback.
     * @return                     Device-specific register access error.
     */
    fsp_err_t (* pinStatusGet)(pmic_ctrl_t * const p_ctrl, pmic_pin_status_t * const p_status);

    /** Get a stored signed AMUX offset correction value, in millivolts.
     *
     * @param[in,out] p_ctrl Pointer to PMIC middleware control block.
     * @param[in,out] p_amux p_amux->type is input; offset_mv and raw are output.
     *
     * @retval FSP_SUCCESS          AMUX offset read successfully.
     * @retval FSP_ERR_ASSERTION    A required pointer is NULL.
     * @retval FSP_ERR_NOT_OPEN     PMIC middleware is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT The offset source type is invalid.
     * @retval FSP_ERR_UNSUPPORTED  The selected device or variant does not support the offset source.
     * @return                     Device-specific register access error.
     *
     * @note Read only. p_amux->type is a device-specific source selector (see device documentation).
     *       For an AMUX buffer offset source, use offset_mv to correct the voltage measured on the AMUX pin
     *       by the MCU ADC. Select the AMUX channel with pinCfgSet(PMIC_PIN_AMUX).
     */
    fsp_err_t (* amuxGet)(pmic_ctrl_t * const p_ctrl, pmic_offset_t * const p_amux);
} pmic_api_t;

/** PMIC driver instance. */
typedef struct st_pmic_instance
{
    pmic_ctrl_t      * p_ctrl;         ///< Pointer to PMIC middleware control block.
    pmic_cfg_t const * p_cfg;          ///< Pointer to PMIC configuration.
    pmic_api_t const * p_api;          ///< Pointer to PMIC API table.
} pmic_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_API)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_API_H */
