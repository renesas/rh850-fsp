/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_BMIC_API_H
#define RM_BMIC_API_H

/*******************************************************************************************************************//**
 * @defgroup BMIC_API Battery management Interface
 * @ingroup RENESAS_BATTERY_MANAGEMENT_INTERFACES
 * @brief Interface for battery management functions.
 *
 * @section BMIC_API_SUMMARY Summary
 * @brief The BMIC interface provides APIs and definitions for battery management communication.
 *
 * @section BMIC_API_INSTANCES Known Implementations
 * @ref BMIC
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 *
 **********************************************************************************************************************/

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 * @par Implemented as
 * - bmic_instance_ctrl_t
 */
typedef void bmic_ctrl_t;

#ifndef BSP_OVERRIDE_BMIC_SCAN_EVENT_T

/** Scan events for the Battery Management IC (BMIC). */
typedef enum e_bmic_scan_event
{
    BMIC_SCAN_EVENT_VOLTAGES,          ///< Scan voltages command
    BMIC_SCAN_EVENT_ALL,               ///< Scan all command
    BMIC_SCAN_EVENT_WIRE,              ///< Scan open-wire command
    BMIC_SCAN_EVENT_MIXED,             ///< Scan mixed voltages and open-wire command
    BMIC_SCAN_EVENT_TEMP,              ///< Scan temperature command
    BMIC_SCAN_EVENT_CELL_MUX,          ///< Scan cell measurement input MUX
    BMIC_SCAN_EVENT_CONTINUOUS,        ///< Continuous scan command
    BMIC_SCAN_EVENT_INHIBIT,           ///< Inhibit scan command
    BMIC_SCAN_EVENT_COUNT,             ///< Count scan command
    BMIC_SCAN_EVENT_READ_VOLTAGE,      ///< Read voltages command
    BMIC_SCAN_EVENT_READ_TEMP,         ///< Read temperature command
    BMIC_SCAN_EVENT_READ_ALL,          ///< Read all command
    BMIC_MEASURE_EVENT,                ///< Measure event command
    BMIC_SCAN_EVENT_TOTAL              ///< Total scan command
} bmic_scan_event_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_FAULT_EVENT_T

/** Measure events for the Battery Management IC (BMIC). */
typedef enum e_bmic_measure_event
{
    BMIC_MEASURE_EVENT_PACK           = 0x00, ///< Measure pack command
    BMIC_MEASURE_EVENT_CELL1          = 0x04, ///< Measure cell 1 command
    BMIC_MEASURE_EVENT_CELL2          = 0x08, ///< Measure cell 2 commands
    BMIC_MEASURE_EVENT_CELL3          = 0x0C, ///< Measure cell 3 command
    BMIC_MEASURE_EVENT_CELL4          = 0x10, ///< Measure cell 4 command
    BMIC_MEASURE_EVENT_CELL5          = 0x14, ///< Measure cell 5 command
    BMIC_MEASURE_EVENT_CELL6          = 0x18, ///< Measure cell 6 command
    BMIC_MEASURE_EVENT_CELL7          = 0x1C, ///< Measure cell 7 command
    BMIC_MEASURE_EVENT_CELL8          = 0x20, ///< Measure cell 8 command
    BMIC_MEASURE_EVENT_CELL9          = 0x24, ///< Measure cell 9 command
    BMIC_MEASURE_EVENT_CELL10         = 0x28, ///< Measure cell 10 command
    BMIC_MEASURE_EVENT_CELL11         = 0x2C, ///< Measure cell 11 command
    BMIC_MEASURE_EVENT_CELL12         = 0x30, ///< Measure cell 12 command
    BMIC_MEASURE_EVENT_CELL13         = 0x34, ///< Measure cell 13 command
    BMIC_MEASURE_EVENT_CELL14         = 0x38, ///< Measure cell 14 command
    BMIC_MEASURE_EVENT_INTERNAL_TEMP  = 0x40, ///< Measure temperature command
    BMIC_MEASURE_EVENT_EXTERNAL_TEMP1 = 0x44, ///< Measure external temperature command
    BMIC_MEASURE_EVENT_EXTERNAL_TEMP2 = 0x48, ///< Measure external temperature command
    BMIC_MEASURE_EVENT_EXTERNAL_TEMP3 = 0x4C, ///< Measure external temperature command
    BMIC_MEASURE_EVENT_EXTERNAL_TEMP4 = 0x50, ///< Measure external temperature command
    BMIC_MEASURE_EVENT_GPIO1          = 0x5C, ///< Measure GPIO1 command
    BMIC_MEASURE_EVENT_GPIO2          = 0x60, ///< Measure GPIO2 command
    BMIC_MEASURE_EVENT_REF_VOL        = 0x64, ///< Measure reference voltage command
    BMIC_MEASURE_EVENT_TOTAL                  ///< Total measure command
} bmic_measure_event_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_BALANCE_EVENT_T

/** Balance events for the Battery Management IC (BMIC). */
typedef enum e_bmic_balance_event
{
    BMIC_BALANCE_EVENT_ENABLE,             ///< Enable balance command
    BMIC_BALANCE_EVENT_INHIBIT,            ///< Inhibit balance command
    BMIC_BALANCE_EVENT_SETUP,              ///< Setup balance command
    BMIC_BALANCE_EVENT_READ_SETUP,         ///< Read balance setup command
    BMIC_BALANCE_EVENT_TIME,               ///< Set balance time command
    BMIC_BALANCE_EVENT_VALUE,              ///< Set balance value command
    BMIC_BALANCE_EVENT_VALUE1,             ///< Set balance value 1 command
    BMIC_BALANCE_EVENT_STATUS,             ///< Get balance status command
    BMIC_BALANCE_EVENT_CBENABLED,          ///< Get cell balancing enabled status command
    BMIC_BALANCE_EVENT_MANUAL_ENABLE,      ///< Enable manual balancing command
    BMIC_BALANCE_EVENT_MANUAL_DISABLE,     ///< Disable manual balancing command
    BMIC_BALANCE_EVENT_AUTO_BALANCE_VALUE, ///< Set auto balance value command
    BMIC_BALANCE_EVENT_TOTAL               ///< Total balance command
} bmic_balance_event_t;
#endif
#ifndef BSP_OVERRIDE_BMIC_FAULT_EVENT_T

/** Fault events for the Battery Management IC (BMIC). */
typedef enum e_bmic_fault_event
{
    BMIC_FAULT_EVENT_READ,                ///< Read fault event command
    BMIC_FAULT_EVENT_STATUS,              ///< Get fault status command
    BMIC_FAULT_EVENT_OV,                  ///< Over-voltage fault event command
    BMIC_FAULT_EVENT_UV,                  ///< Under-voltage fault event command
    BMIC_FAULT_EVENT_OW,                  ///< Open-wire fault event command
    BMIC_FAULT_EVENT_GENERAL,             ///< General fault event command
    BMIC_FAULT_EVENT_OTP,                 ///< Over-temperature fault event command
    BMIC_FAULT_EVENT_CLEAR_SYS,           ///< Clear system fault event command
    BMIC_FAULT_EVENT_CLEAR_OW,            ///< Clear open-wire fault event command
    BMIC_FAULT_EVENT_READ_OV,             ///< Read over-voltage fault event command
    BMIC_FAULT_EVENT_READ_UV,             ///< Read under-voltage fault event command
    BMIC_FAULT_EVENT_READ_OW,             ///< Read open-wire fault event command
    BMIC_FAULT_EVENT_READ_GENERAL,        ///< Read general fault event command
    BMIC_FAULT_EVENT_READ_OTP,            ///< Read over-temperature fault event command
    BMIC_FAULT_EVENT_SETUP,               ///< Setup fault event command
    BMIC_FAULT_EVENT_OV_LIMIT,            ///< Set over-voltage limit command
    BMIC_FAULT_EVENT_UV_LIMIT,            ///< Set under-voltage limit command
    BMIC_FAULT_EVENT_TEMP_WARNING,        ///< Set temperature warning command
    BMIC_FAULT_EVENT_EXT_TEMP_LIMIT,      ///< Set external temperature limit command
    BMIC_FAULT_EVENT_FAULT_PIN_MASK,      ///< Set fault pin mask command
    BMIC_FAULT_EVENT_FAULT_PIN_MASK_READ, ///< Read fault pin mask command
    BMIC_FAULT_EVENT_GPIO_FAULT_PIN_MASK, ///< Set GPIO fault pin mask command
    BMIC_FAULT_EVENT_CELL_FAULT_MASK,     ///< Set Cell fault mask command
    BMIC_FAULT_EVENT_TOTAL                ///< Total fault event command
} bmic_fault_event_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_POWER_CONTROL_EVENT_T

/** Power control events for the Battery Management IC (BMIC). */
typedef enum e_bmic_power_control_event
{
    BMIC_POWER_CONTROL_EVENT_WAKEUP,          ///< Wakeup command
    BMIC_POWER_CONTROL_EVENT_SLEEP,           ///< Sleep command
    BMIC_POWER_CONTROL_EVENT_SOFT_RESET,      ///< Soft reset command
    BMIC_POWER_CONTROL_EVENT_HRESET_WAKE_PRE, ///< Hardware reset wake pre command
    BMIC_POWER_CONTROL_EVENT_HARD_RESET,      ///< Hard reset commands
    BMIC_POWER_CONTROL_EVENT_WATCHDOG,        ///< Watchdog command
    BMIC_POWER_CONTROL_EVENT_TOTAL            ///< Total power control event command
} bmic_power_control_event_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_SETUP_EVENT_T

/** Setup events for the Battery Management IC (BMIC). */
typedef enum e_bmic_setup_event
{
    BMIC_SETUP_EVENT_ROLLCALL,         ///< Roll-call setup event command
    BMIC_SETUP_EVENT_CELL_SETUP,       ///< Cell setup event command
    BMIC_SETUP_EVENT_DEVICE_SETUP_1,   ///< Device Setup 1 event command
    BMIC_SETUP_EVENT_DEVICE_SETUP_2,   ///< Device Setup 2 event command
    BMIC_SETUP_EVENT_TOTAL             ///< Total setup event command
} bmic_setup_event_t;
#endif

/** Watchdog time unit for the Battery Management IC (BMIC). */
typedef enum e_bmic_time_units
{
    BMIC_TIME_UNITS_SECONDS,           ///< Watchdog time unit seconds
    BMIC_TIME_UNITS_MINUTES            ///< Watchdog time unit minutes
} bmic_time_unit_t;

/** Fault event for the Battery Management IC (BMIC). */
typedef enum e_bmic_general_fault
{
    BMIC_GENERAL_FAULT_NONE            = 0x00,     ///< No general fault
    BMIC_GENERAL_FAULT_BUFFER_UNDERRUN = (1 << 0), ///< Buffer underrun fault
    BMIC_GENERAL_FAULT_BUFFER_OVERRUN  = (1 << 1), ///< Buffer overrun fault
    BMIC_GENERAL_FAULT_EEPROM_PARITY   = (1 << 2), ///< EEPROM parity fault
    BMIC_GENERAL_FAULT_REG_PARITY      = (1 << 3)  ///< Register parity fault
} bmic_general_fault_t;

#ifndef BSP_OVERRIDE_BMIC_OW_FAULT_T

/** Open-wire fault event for the Battery Management IC (BMIC). */
typedef enum e_bmic_ow_fault
{
    BMIC_OW_FAULT_NONE = 0x0000,       ///< No open-wire fault
    BMIC_OW_FAULT_C0   = (1 << 0),     ///< Open-wire fault on cell 1
    BMIC_OW_FAULT_C1   = (1 << 1),     ///< Open-wire fault on cell 1
    BMIC_OW_FAULT_C2   = (1 << 2),     ///< Open-wire fault on cell 2
    BMIC_OW_FAULT_C3   = (1 << 3),     ///< Open-wire fault on cell 3
    BMIC_OW_FAULT_C4   = (1 << 4),     ///< Open-wire fault on cell 4
    BMIC_OW_FAULT_C5   = (1 << 5),     ///< Open-wire fault on cell 5
    BMIC_OW_FAULT_C6   = (1 << 6),     ///< Open-wire fault on cell 6
    BMIC_OW_FAULT_C7   = (1 << 7),     ///< Open-wire fault on cell 7
    BMIC_OW_FAULT_C8   = (1 << 8),     ///< Open-wire fault on cell 8
    BMIC_OW_FAULT_C9   = (1 << 9),     ///< Open-wire fault on cell 9
    BMIC_OW_FAULT_C10  = (1 << 10),    ///< Open-wire fault on cell 10
    BMIC_OW_FAULT_C11  = (1 << 11),    ///< Open-wire fault on cell 11
    BMIC_OW_FAULT_C12  = (1 << 12),    ///< Open-wire fault on cell 12
    BMIC_OW_FAULT_C13  = (1 << 13),    ///< Open-wire fault on cell 13
    BMIC_OW_FAULT_C14  = (1 << 14)     ///< Open-wire fault on cell 14
} bmic_ow_fault_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_OV_FAULT_T

/** Over-voltage fault event for the Battery Management IC (BMIC). */
typedef enum e_bmic_ov_fault
{
    BMIC_OV_FAULT_NONE = 0x0000,       ///< No over-voltage fault
    BMIC_OV_FAULT_C1   = (1 << 0),     ///< Over-voltage fault on cell 1
    BMIC_OV_FAULT_C2   = (1 << 1),     ///< Over-voltage fault on cell 2
    BMIC_OV_FAULT_C3   = (1 << 2),     ///< Over-voltage fault on cell 3
    BMIC_OV_FAULT_C4   = (1 << 3),     ///< Over-voltage fault on cell 4
    BMIC_OV_FAULT_C5   = (1 << 4),     ///< Over-voltage fault on cell 5
    BMIC_OV_FAULT_C6   = (1 << 5),     ///< Over-voltage fault on cell 6
    BMIC_OV_FAULT_C7   = (1 << 6),     ///< Over-voltage fault on cell 7
    BMIC_OV_FAULT_C8   = (1 << 7),     ///< Over-voltage fault on cell 8
    BMIC_OV_FAULT_C9   = (1 << 8),     ///< Over-voltage fault on cell 9
    BMIC_OV_FAULT_C10  = (1 << 9),     ///< Over-voltage fault on cell 10
    BMIC_OV_FAULT_C11  = (1 << 10),    ///< Over-voltage fault on cell 11
    BMIC_OV_FAULT_C12  = (1 << 11),    ///< Over-voltage fault on cell 12
    BMIC_OV_FAULT_C13  = (1 << 12),    ///< Over-voltage fault on cell 13
    BMIC_OV_FAULT_C14  = (1 << 13)     ///< Over-voltage fault on cell 14
} bmic_ov_fault_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_OT_FAULT_T

/** Over-temperature fault event for the Battery Management IC (BMIC). */
typedef enum e_bmic_ot_fault
{
    BMIC_FAULT_OT_NONE  = 0x0000,      ///< No over-temperature fault
    BMIC_OT_FAULT_OTTIT = (1 << 0),    ///< Internal temperature fault
    BMIC_OT_FAULT_OTTF1 = (1 << 1),    ///< External temperature fault ExT1
    BMIC_OT_FAULT_OTTF2 = (1 << 2),    ///< External temperature fault ExT2
    BMIC_OT_FAULT_OTTF3 = (1 << 3),    ///< External temperature fault ExT3
    BMIC_OT_FAULT_OTTF4 = (1 << 4),    ///< External temperature fault ExT4
    BMIC_OT_FAULT_G1TF  = (1 << 7),    ///< GPIO1 temperature fault
    BMIC_OT_FAULT_G2TF  = (1 << 8),    ///< GPIO2 temperature fault
    BMIC_OT_FAULT_OWT1  = (1 << 9),    ///< Open input fault ExT1
    BMIC_OT_FAULT_OWT2  = (1 << 10),   ///< Open input fault ExT2
    BMIC_OT_FAULT_OWT3  = (1 << 11),   ///< Open input fault ExT3
    BMIC_OT_FAULT_OWT4  = (1 << 12)    ///< Open input fault ExT4
} bmic_ot_fault_t;
#endif

#ifndef BSP_OVERRIDE_BMIC_UV_FAULT_T

/** Under-voltage fault event for the Battery Management IC (BMIC). */
typedef enum e_bmic_uv_fault
{
    BMIC_UV_FAULT_NONE = 0x0000,       ///< No under-voltage fault
    BMIC_UV_FAULT_C1   = (1 << 0),     ///< Under-voltage fault on cell 1
    BMIC_UV_FAULT_C2   = (1 << 1),     ///< Under-voltage fault on cell 2
    BMIC_UV_FAULT_C3   = (1 << 2),     ///< Under-voltage fault on cell 3
    BMIC_UV_FAULT_C4   = (1 << 3),     ///< Under-voltage fault on cell 4
    BMIC_UV_FAULT_C5   = (1 << 4),     ///< Under-voltage fault on cell 5
    BMIC_UV_FAULT_C6   = (1 << 5),     ///< Under-voltage fault on cell 6
    BMIC_UV_FAULT_C7   = (1 << 6),     ///< Under-voltage fault on cell 7
    BMIC_UV_FAULT_C8   = (1 << 7),     ///< Under-voltage fault on cell 8
    BMIC_UV_FAULT_C9   = (1 << 8),     ///< Under-voltage fault on cell 9
    BMIC_UV_FAULT_C10  = (1 << 9),     ///< Under-voltage fault on cell 10
    BMIC_UV_FAULT_C11  = (1 << 10),    ///< Under-voltage fault on cell 11
    BMIC_UV_FAULT_C12  = (1 << 11),    ///< Under-voltage fault on cell 12
    BMIC_UV_FAULT_C13  = (1 << 12),    ///< Under-voltage fault on cell 13
    BMIC_UV_FAULT_C14  = (1 << 13)     ///< Under-voltage fault on cell 14
} bmic_uv_fault_t;
#endif

/** Fault flags for the Battery Management IC (BMIC). */
typedef enum e_bmic_fault_status
{
    BMIC_FAULT_STATUS_NONE       = 0x0000,    ///< No fault
    BMIC_FAULT_STATUS_BUFFER_ERR = (1 << 0),  ///< Buffer error
    BMIC_FAULT_STATUS_OSC        = (1 << 2),  ///< Oscillator fault
    BMIC_FAULT_FLAG_WATCHDOG     = (1 << 3),  ///< Watchdog fault
    BMIC_FAULT_STATUS_OT_SUMMARY = (1 << 4),  ///< Over-temperature summary fault
    BMIC_FAULT_STATUS_OV_SUMMARY = (1 << 5),  ///< Over-voltage summary fault
    BMIC_FAULT_STATUS_UV_SUMMARY = (1 << 6),  ///< Under-voltage summary fault
    BMIC_FAULT_STATUS_OW_SUMMARY = (1 << 7),  ///< Open-wire summary fault
    BMIC_FAULT_STATUS_OVBAT      = (1 << 8),  ///< Over-battery fault
    BMIC_FAULT_STATUS_OVSS       = (1 << 9),  ///< Over-sense fault
    BMIC_FAULT_STATUS_PARITY     = (1 << 10), ///< Parity fault
    BMIC_FAULT_STATUS_REF        = (1 << 11), ///< Reference fault
    BMIC_FAULT_STATUS_REGULATOR  = (1 << 12), ///< Regulator fault
    BMIC_FAULT_STATUS_TMUX       = (1 << 13), ///< Tmux fault
    BMIC_FAULT_STATUS_CMX        = (1 << 14), ///< CMX fault
    BMIC_FAULT_STATUS_ITWFG      = (1 << 15)  ///< ITWFG fault
} bmic_fault_status_t;

/** Wait times for the Battery Management IC (BMIC). */
typedef enum e_bmic_wait_time
{
    BMIC_WAIT_TIME_0S  = 0x00,         ///< 0 second wait time
    BMIC_WAIT_TIME_1S  = 0x01,         ///< 1 second wait time
    BMIC_WAIT_TIME_2S  = 0x02,         ///< 2 second wait time
    BMIC_WAIT_TIME_4S  = 0x03,         ///< 4 second wait time
    BMIC_WAIT_TIME_8S  = 0x04,         ///< 8 second wait time
    BMIC_WAIT_TIME_16S = 0x05,         ///< 16 second wait time
    BMIC_WAIT_TIME_32S = 0x06,         ///< 32 second wait time
    BMIC_WAIT_TIME_64S = 0x07          ///< 64 second wait time
} bmic_wait_time_t;

/** Fault status for the Battery Management IC (BMIC).*/
typedef struct st_bmic_fault
{
    bmic_fault_status_t  fault_status;            ///< Fault status flags
    bool                 under_voltage_fault[14]; ///< Under-voltage fault status for each cell
    bool                 over_voltage_fault[14];  ///< Over-voltage fault status for each cell
    bool                 open_wire_fault[14];     ///< Open-wire fault status for each cell
    bmic_uv_fault_t      uv_fault_code;           ///< Under-voltage fault code
    bmic_ov_fault_t      ov_fault_code;           ///< Over-voltage fault code
    bmic_ow_fault_t      ow_fault_code;           ///< Open-wire fault code
    bmic_ot_fault_t      ot_fault_code;           ///< Over-temperature fault code
    bmic_general_fault_t general_fault_code;      ///< General fault code
} bmic_fault_t;

/** Voltage data for the Battery Monitoring IC (BMIC). */
typedef struct st_bmic_voltages_data
{
    float cell_voltages[14];           ///< Array of cell voltages (14 cells)
    float pack_voltage;                ///< Pack voltage
} bmic_voltages_data_t;

/** Temperature and voltage data for the Battery Monitoring IC (BMIC). */
typedef struct st_bmic_temp_voltage_data_t
{
    float internal_temp_c;             ///< Internal temperature in degrees Celsius
    float ext_voltages_mv[4];          ///< Array of external voltages in millivolts (4 external voltages)
    float gpio_voltages_mv[2];         ///< Array of GPIO voltages in millivolts (2 GPIO voltages)
    float vref_mv;                     ///< Reference voltage in millivolts
} bmic_temp_voltage_data_t;

/** Auto balance setup structure for the Battery Management IC (BMIC). */
typedef struct st_bmic_auto_balance_setup
{
    uint16_t       * balance_values;    ///< Pointer to array of balance values
    uint16_t       * patterns;          ///< Pointer to array of balance patterns
    uint8_t          pattern_count;     ///< Number of patterns
    uint16_t         balance_time;      ///< Balance time in seconds
    bmic_wait_time_t balance_wait_time; ///< Balance wait time
} bmic_auto_balance_setup_t;

/** Configuration parameters. */
typedef struct st_bmic_cfg_t
{
    void const * p_extend;             ///< Placeholder for user extension.
} bmic_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_bmic_api
{
    /** Open the BMIC driver.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] p_cfg Pointer to the configuration structure for this instance
     */
    fsp_err_t (* open)(bmic_ctrl_t * const p_ctrl, bmic_cfg_t const * const p_cfg);

    /** Close the BMIC driver.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     */
    fsp_err_t (* close)(bmic_ctrl_t * const p_ctrl);

    /** Execute a scan on the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to scan
     * @param[in] mode Scan event to execute
     */
    fsp_err_t (* scan)(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_scan_event_t mode);

    /** Set the watchdog timeout for the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to set the watchdog timeout for
     * @param[in] timeout_value Timeout value to set
     * @param[in] unit Time unit for the timeout value
     */
    fsp_err_t (* setWatchDogTimeOut)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint32_t timeout_value,
                                     bmic_time_unit_t unit);

    /** Clear all faults in the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     */
    fsp_err_t (* clearAllFaults)(bmic_ctrl_t * const p_ctrl);

    /** Read the fault status of the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to read the fault status for
     * @param[in] mode Fault event mode to read
     * @param[out] p_status Pointer to the structure to store the fault status
     */
    fsp_err_t (* readFaultStatus)(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_fault_event_t mode,
                                  bmic_fault_t * p_status);

    /** Read the voltages from the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to read voltages from
     * @param[out] p_data Pointer to the structure to store the voltage data
     */
    fsp_err_t (* readVoltages)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, bmic_voltages_data_t * p_data);

    /** Read the temperatures from the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to read temperatures from
     * @param[out] p_temp_data Pointer to the structure to store the temperature data
     */
    fsp_err_t (* readTemperatures)(bmic_ctrl_t * const p_ctrl, uint8_t device_id,
                                   bmic_temp_voltage_data_t * p_temp_data);

    /** Control the power mode of the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to control power mode for
     * @param[in] mode Power control event to execute
     */
    fsp_err_t (* powerModeControl)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, bmic_power_control_event_t mode);

    /** Get the count of devices connected to the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[out] p_device_count Pointer to store the device count
     */
    fsp_err_t (* getDeviceCount)(bmic_ctrl_t * p_ctrl, uint8_t * p_device_count);

    /** Manual balance setup for the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to control balance for
     * @param[in] cell_balance Bitmask of cells to balance
     */
    fsp_err_t (* manualBalanceSetup)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint16_t cell_balance);

    /** Timed balance setup for the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to control balance for
     * @param[in] cell_balance Bitmask of cells to balance
     * @param[in] time Time to balance in seconds
     */
    fsp_err_t (* timedBalanceSetup)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint16_t cell_balance,
                                    uint16_t time);

    /** Auto balance setup for the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to control balance for
     * @param[in] p_cfg Pointer to the auto balance setup structure
     */
    fsp_err_t (* autoBalanceSetup)(bmic_ctrl_t * const p_ctrl, uint8_t device_id,
                                   const bmic_auto_balance_setup_t * p_cfg);

    /** Measure a specific parameter from the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to measure from
     * @param[in] mode Measure event to execute
     */
    fsp_err_t (* measure)(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_measure_event_t mode);

    /** Set balance control mode for the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to set balance control mode for
     * @param[in] mode Balance mode to set
     */
    fsp_err_t (* balanceControlSet)(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_balance_event_t mode);

    /** Read a register from the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to read the register from
     * @param[in] reg_address Register address to read
     * @param[out] data Pointer to store the read data
     */
    fsp_err_t (* readRegister)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint8_t reg_address, uint8_t * p_data);

    /** Write a register to the BMIC.
     * @param[in] p_ctrl Pointer to the control structure for this instance
     * @param[in] device_id Device ID to write the register to
     * @param[in] reg_address Register address to write
     * @param[in] data Pointer Data to write
     */
    fsp_err_t (* writeRegister)(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint8_t reg_address, uint8_t * p_data);
} bmic_api_t;

/** Instance control structure for the Battery Management IC (BMIC). */
typedef struct st_bmic_instance_t
{
    bmic_ctrl_t      * p_ctrl;         ///< Pointer to the control structure for this instance
    bmic_cfg_t const * p_cfg;          ///< Pointer to the configuration structure for this instance
    bmic_api_t const * p_api;          ///< Pointer to the API structure for this instance
} bmic_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_BMIC_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup BMIC_API)
 **********************************************************************************************************************/
