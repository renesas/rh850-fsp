/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup BMIC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_BMIC_H
#define RM_BMIC_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_bmic_api.h"
#include "rm_bmic_cfg.h"
#include "r_spi_api.h"
#include "r_crc_api.h"
#include "r_external_irq_api.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Size of the received-data buffer in the instance control block (bytes). */
#define BMIC_DATA_REC_MAX             (80)

/* Number of entries in the device-status array. */
#define BMIC_DEVICE_STATUS_COUNT      (31U)

/* Number of external temperature-limit channels (ExT1..ExT4). */
#define BMIC_EXT_TEMP_LIMIT_COUNT     (4U)

/* Number of GPIO temperature-limit channels (GPIO1, GPIO2). */
#define BMIC_GPIO_TEMP_LIMIT_COUNT    (2U)

/* Number of command header bytes in a BMIC command frame. */
#define BMIC_COMMAND_LENGTH           (5U)

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern const bmic_api_t g_bmic_on_bmic;

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* PRQA S 1536 ++ # Advisory R-2.4 */

/** Enumeration for BMIC fault totalizer sample counts.
 * Determines how many consecutive fault samples are required before a fault is registered.
 */
typedef enum e_bmic_fault_totalizer
{
    BMIC_FAULT_TOTALIZER_1_SAMPLE    = 0, ///< Totalizer counts the number of faults in 1 sample
    BMIC_FAULT_TOTALIZER_2_SAMPLES   = 1, ///< Totalizer counts the number of faults in 2 samples
    BMIC_FAULT_TOTALIZER_4_SAMPLES   = 2, ///< Totalizer counts the number of faults in 4 samples
    BMIC_FAULT_TOTALIZER_8_SAMPLES   = 3, ///< Totalizer counts the number of faults in 8 samples
    BMIC_FAULT_TOTALIZER_16_SAMPLES  = 4, ///< Totalizer counts the number of faults in 16 samples
    BMIC_FAULT_TOTALIZER_32_SAMPLES  = 5, ///< Totalizer counts the number of faults in 32 samples
    BMIC_FAULT_TOTALIZER_64_SAMPLES  = 6, ///< Totalizer counts the number of faults in 64 samples
    BMIC_FAULT_TOTALIZER_128_SAMPLES = 7  ///< Totalizer counts the number of faults in 128 samples
} bmic_fault_totalizer_t;

/** Enumeration for BMIC scan interval settings. Determines the interval in milliseconds between each scan operation. */
typedef enum e_bmic_scan_interval
{
    BMIC_SCAN_INTERVAL_16_MS    = 0,   ///< Scan interval of 16 ms
    BMIC_SCAN_INTERVAL_32_MS    = 1,   ///< Scan interval of 32 ms
    BMIC_SCAN_INTERVAL_64_MS    = 2,   ///< Scan interval of 64 ms
    BMIC_SCAN_INTERVAL_128_MS   = 3,   ///< Scan interval of 128 ms
    BMIC_SCAN_INTERVAL_256_MS   = 4,   ///< Scan interval of 256 ms
    BMIC_SCAN_INTERVAL_512_MS   = 5,   ///< Scan interval of 512 ms
    BMIC_SCAN_INTERVAL_1024_MS  = 6,   ///< Scan interval of 1024 ms
    BMIC_SCAN_INTERVAL_2048_MS  = 7,   ///< Scan interval of 2048 ms
    BMIC_SCAN_INTERVAL_4096_MS  = 8,   ///< Scan interval of 4096 ms
    BMIC_SCAN_INTERVAL_8192_MS  = 9,   ///< Scan interval of 8192 ms
    BMIC_SCAN_INTERVAL_16384_MS = 10,  ///< Scan interval of 16384 ms
    BMIC_SCAN_INTERVAL_32768_MS = 11,  ///< Scan interval of 32768 ms
    BMIC_SCAN_INTERVAL_65536_MS = 12   ///< Scan interval of 65536 ms
} bmic_scan_interval_t;

/** Enumeration for BMIC internal temperature limit settings. */
typedef enum e_bmic_internal_temp_limit
{
    BMIC_INTERNAL_TEMP_LIMIT_DISABLED = 0, ///< Internal temperature limit disabled
    BMIC_INTERNAL_TEMP_LIMIT_ENABLED  = 1  ///< Internal temperature limit enabled
} bmic_internal_temp_limit_t;

/** Enumeration for BMIC external temperature limit settings. */
typedef enum e_bmic_ext_temp_limit
{
    BMIC_EXT_TEMP_LIMIT_DISABLED = 0,  ///< External temperature limit disabled
    BMIC_EXT_TEMP_LIMIT_ENABLED  = 1   ///< External temperature limit enabled
} bmic_ext_temp_limit_t;

/** Enumeration for BMIC GPIO temperature limit settings. */
typedef enum e_bmic_gpio_temp_limit
{
    BMIC_GPIO_TEMP_LIMIT_DISABLED = 0, ///< GPIO temperature limit disabled
    BMIC_GPIO_TEMP_LIMIT_ENABLED  = 1  ///< GPIO temperature limit enabled
} bmic_gpio_temp_limit_t;

/** Device Setup 1 Register configuration structure. */
typedef struct st_bmic_device_setup_1
{
    uint8_t gpio_mode;                 ///< GPIO Port Mode Select (G1MOD, G2MOD)
    uint8_t gpio1_func;                ///< GPIO1 Port Output Function (G1FUNC)
    uint8_t gpio2_func;                ///< GPIO2 Port Output Function (G2FUNC)
    uint8_t watchdog_disable_password; ///< Watchdog disable password (WP5:0)
    uint8_t wire_scan_current_on_time; ///< Wire Scan Current On Time
    uint8_t no_temp_reg_output;        ///< No Temp Reg Output (NO_TREG)
    uint8_t scan_cell_mux_timing;      ///< Scan Cell MUX timing (CMX1P2M)
} bmic_device_setup_1_t;

/** Device Setup 2 Register configuration structure. */
typedef struct st_bmic_device_setup_2
{
    uint8_t cell_avg_func;             ///< Cell averaging function setup (CAV2, CAV1, CAV0)
    uint8_t temp_avg_func;             ///< Temperature averaging function setup (TAV2, TAV1, TAV0)
    uint8_t gpio1_output_value;        ///< GPIO1 Output Value (G1VAL)
    uint8_t gpio2_output_value;        ///< GPIO2 Output Value (G2VAL)
    uint8_t gpio2_mode_select;         ///< GPIO2 Mode Select (G2F4, G2F3, G2F2, G2F1)
    uint8_t dp2;                       ///< Daisy Chain Upper Port function (DP2)
    uint8_t ffsp;                      ///< Force ADC input to Full Scale Positive (FFSP)
    uint8_t ffsn;                      ///< Force ADC input to Full Scale Negative (FFSN)
} bmic_device_setup_2_t;

/** BMIC fault setup configuration structure. */
typedef struct st_bmic_fault_setup
{
    bmic_internal_temp_limit_t internal_temp_limit;                         ///< Internal temperature limit setting
    bmic_ext_temp_limit_t      ext_temp_limit[BMIC_EXT_TEMP_LIMIT_COUNT];   ///< External temp limit settings (ExT1..ExT4)
    bmic_gpio_temp_limit_t     gpio_temp_limit[BMIC_GPIO_TEMP_LIMIT_COUNT]; ///< GPIO temp limit settings (GPIO1, GPIO2)
    bmic_fault_totalizer_t     fault_totalizer_count;                       ///< Fault totalizer count (0 to 7)
    bmic_scan_interval_t       scan_interval_ms;                            ///< Scan interval in milliseconds
    uint16_t fault_pin_mask;                                                ///< Fault pin mask
    uint16_t gpio_fault_pin_mask;                                           ///< GPIO fault pin mask
    uint16_t cell_fault_mask;                                               ///< Cell fault mask
} bmic_fault_setup_t;

/** Extended configurations for BMIC driver. */
typedef struct st_bmic_extended_cfg
{
    spi_instance_t const          * spi_instance_control;   ///< Pointer to SPI instance control structure
    crc_instance_t const          * crc16_instance_control; ///< Pointer to CRC16 instance control structure
    external_irq_instance_t const * icu_instance_control;   ///< Pointer to external IRQ instance control structure
    timer_instance_t const        * timer_instance_control; ///< Pointer to timer control structure

    /* PRQA S 5209 ++ # Advisory R-4.6 */
    float ov_threshold_v;                                   ///< Overvoltage threshold in volts
    float uv_threshold_v;                                   ///< Undervoltage threshold in volts
    float ext_temp_limit_c;                                 ///< External temperature limit in Celsius
    float int_temp_warning_limit_c;                         ///< Internal temperature warning limit in Celsius

    /* PRQA S 5209 -- */
    bmic_fault_setup_t    fault_setup;                      ///< Fault setup configuration
    uint8_t               total_devices;                    ///< Total number of devices
    uint32_t              bmic_chip_select;                 ///< Chip select used for the BMIC
    bmic_device_setup_1_t device_setup_1;                   ///< Device Setup 1 Register configuration
    bmic_device_setup_2_t device_setup_2;                   ///< Device Setup 2 Register configuration
} bmic_extended_cfg_t;

/** BMIC command data structure. */
typedef struct st_bmic_command_data
{
    uint8_t  command[BMIC_COMMAND_LENGTH]; ///< Command data array
    uint32_t command_len;                  ///< Length of command
    uint32_t dummy_data_len;               ///< Length of dummy data
} bmic_command_data_t;

/** BMIC device status structure. */
typedef struct st_bmic_device_status
{
    bool bmic_sleep;                   ///< BMIC sleep status
    bool scan_continuous_active;       ///< Scan continuous active status
    bool manual_balance_active;        ///< Manual balance active status
} bmic_device_status_t;

/** BMIC instance control structure. */
typedef struct st_bmic_instance_ctrl
{
    uint32_t             open;                                    ///< Used to determine if the channel is configured
    bmic_cfg_t const   * p_cfg;                                   ///< Pointer to configuration structure
    volatile uint8_t     data_ready_status;                       ///< Data ready status (set from ISR)
    volatile uint32_t    data_transfer_count;                     ///< Data transfer count (set from ISR)
    volatile uint8_t     timer_elapsed;                           ///< Timer elapsed flag (set from ISR)
    uint8_t              rec_data[BMIC_DATA_REC_MAX];             ///< Received data buffer
    uint8_t              devices_connected;                       ///< Number of devices connected
    bmic_device_status_t device_status[BMIC_DEVICE_STATUS_COUNT]; ///< Per-device status (1-based, index 0 unused)
} bmic_instance_ctrl_t;

/* PRQA S 1536 -- */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_Open(bmic_ctrl_t * const p_ctrl, bmic_cfg_t const * const p_cfg);
fsp_err_t RM_BMIC_Close(bmic_ctrl_t * const p_ctrl);
fsp_err_t RM_BMIC_SetWatchDogTimeout(bmic_ctrl_t * const p_ctrl,
                                     uint8_t             device_id,
                                     uint32_t            timeout_value,
                                     bmic_time_unit_t    unit);
fsp_err_t RM_BMIC_ClearAllFaults(bmic_ctrl_t * const p_ctrl);
fsp_err_t RM_BMIC_ReadFaultStatus(bmic_ctrl_t      * p_ctrl,
                                  uint8_t            device_id,
                                  bmic_fault_event_t mode,
                                  bmic_fault_t     * p_status);
fsp_err_t RM_BMIC_ReadVoltages(bmic_ctrl_t * const p_ctrl, uint8_t device_id, bmic_voltages_data_t * p_data);
fsp_err_t RM_BMIC_ExecuteScan(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_scan_event_t mode);
fsp_err_t RM_BMIC_PowerModeControl(bmic_ctrl_t * const p_ctrl, uint8_t device_id, bmic_power_control_event_t mode);
fsp_err_t RM_BMIC_GetDeviceCount(bmic_ctrl_t * p_ctrl, uint8_t * p_device_count);
fsp_err_t RM_BMIC_ReadTempAndAuxVol(bmic_ctrl_t * const        p_ctrl,
                                    uint8_t                    device_id,
                                    bmic_temp_voltage_data_t * p_temp_data);
fsp_err_t RM_BMIC_ManualBalanceSetup(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint16_t cell_balance_mask);
fsp_err_t RM_BMIC_TimedBalanceSetup(bmic_ctrl_t * const p_ctrl,
                                    uint8_t             device_id,
                                    uint16_t            cell_balance_mask,
                                    uint16_t            balance_time);
fsp_err_t RM_BMIC_AutoBalanceSetup(bmic_ctrl_t * const               p_ctrl,
                                   uint8_t                           device_id,
                                   const bmic_auto_balance_setup_t * p_balance_cfg);
fsp_err_t RM_BMIC_Measure(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_measure_event_t mode);
fsp_err_t RM_BMIC_BalanceControlSet(bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_balance_event_t mode);
fsp_err_t RM_BMIC_WriteRegister(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint8_t reg_address, uint8_t * p_data);
fsp_err_t RM_BMIC_ReadRegister(bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint8_t reg_address, uint8_t * p_data);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_BMIC_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup BMIC)
 **********************************************************************************************************************/
