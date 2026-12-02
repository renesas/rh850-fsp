/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_bmic.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_pin_cfg.h"
#include "r_ioport.h"
#include "common_data.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* These limits are used only by parameter checking. */
#if BMIC_CFG_PARAM_CHECKING_ENABLE
 #define BMIC_TIMEOUT_MAX_SHORT_SEC         (63U)
 #define BMIC_TIMEOUT_2_MIN                 (2U)
 #define BMIC_TIMEOUT_4_MIN                 (4U)
 #define BMIC_TIMEOUT_STEP_MIN              (8U)
 #define BMIC_CELL_BALANCE_MASK_INVALID     (0xC000U)
 #define BMIC_BALANCE_MIN_TIME_S            (20U)
 #define BMIC_BALANCE_MAX_TIME_S            (2540U)
 #define BMIC_AUTO_BALANCE_MIN_PATTERN      (1U)
#endif

/* ASCII for 'BMIC', used to validate the open state. */
#define BMIC_OPEN                           (0x424D4943U)
#define BMIC_TIMEOUT                        (10000000U)
#define BMIC_REC_BUFFER_SIZE                (80U)
#define BMIC_DATAREADY                      (1U)
#define BMIC_ACK                            (0xD2U)
#define BMIC_MAX_DEVICE_COUNT               (31U)
#define BMIC_ALL_DEVICE                     (0x3FU)
#define BMIC_SINGLE_REGISTER                (2U)
#define BMIC_CELL_VOLTAGE_SCALE             (0.00015259f)
#define BMIC_PACK_VOLTAGE_SCALE             (0.0012f)
#define BMIC_MASTER_ADDRESS                 (0x01U)
#define BMIC_TRANSFER_COMPLETE              (0x01U)
#define BMIC_MAX_CELLS                      (14U)
#define BMIC_FAULT_TEMP_MASK                (0x1F9FU)
#define BMIC_FAULT_STATUS_MASK              (0xFFFDU)
#define BMIC_TIMER_CLK_HZ                   (80000000UL)
#define BMIC_TIMEOUT_120_SEC                (120U)
#define BMIC_TIMEOUT_240_SEC                (240U)
#define BMIC_TIMEOUT_STEP_SEC               (480U)
#define BMIC_TIMEOUT_MIN_MINUTES            (8U)
#define BMIC_TIMEOUT_MAX_MINUTES            (1520U)
#define BMIC_RESP_ACK_INDEX                 (1U)
#define BMIC_WATCHDOG_DISABLE_PASSWORD      (0x3AU)

/* Common byte mask for the low 8 bits of a 16-bit value. */
#define BMIC_LOW_BYTE_MASK                  (0xFFU)

/* Command data constants */
#define BMIC_BALANCE_DATA_CONT_SCAN         {0x00U, 0x40U}
#define BMIC_BALANCE_DATA_MANUAL_ENABLE     {0x00U, 0x01U}

/* Timed balance constraints */
#define BMIC_BALANCE_TIME_STEP_S            (20U)
#define BMIC_BALANCE_TIME_ADJUST            (19U)
#define BMIC_BALANCE_MAX_STEPS              (0x7FU)

/* Balance setup register values */
#define BMIC_BALANCE_SETUP_MSB_INIT         (0x00U)
#define BMIC_BALANCE_SETUP_LSB_INIT         (0x02U)
#define BMIC_BALANCE_SETUP_LSB_SCAN_BIT     (0x40U)

/* Auto balance constraints */
#define BMIC_AUTO_BALANCE_MAX_PATTERN       (14U)
#define BMIC_AUTO_BALANCE_MASK_VALID        (0x3FFFU)

/* Setup register values */
#define BMIC_AUTO_BALANCE_SETUP_LSB_INIT    (0x03U)
#define BMIC_BALANCE_SETUP_SHIFT_WAIT       (2U)

/* Fault clear constants */
#define BMIC_FAULT_CLEAR_ALL_MASK           (0xFFU)

/* Command index for measure mode */
#define BMIC_MEASURE_CMD_INDEX              (2U)

/* Buffer size and protocol constants */
#define BMIC_CMD_BUFFER_SIZE                (64U)
#define BMIC_CMD_HEADER_LEN                 (5U)
#define BMIC_CMD_ID_MASK                    (0x1FU)
#define BMIC_CMD_ID_SHIFT                   (2U)

/* CRC position indices in command buffer */
#define BMIC_CRC_HEADER_MSB_INDEX           (3U)
#define BMIC_CRC_HEADER_LSB_INDEX           (4U)
#define BMIC_CRC_DATA_MSB_INDEX             (7U)
#define BMIC_CRC_DATA_LSB_INDEX             (8U)

/* Operation buffer sizes */
#define BMIC_TX_BUFFER_SIZE                 (64U)
#define BMIC_DUMMY_BUFFER_SIZE              (BMIC_REC_BUFFER_SIZE)

/* Timeout constant */
#define BMIC_TIMEOUT_COUNT_INIT             (BMIC_TIMEOUT)

/* Conversion constants */
#define BMIC_VOLTAGE_RESPONSE_OFFSET        (7U)
#define BMIC_VOLTAGE_RESPONSE_LENGTH        (30U)
#define BMIC_VOLTAGE_CELL_COUNT             (14U)
#define BMIC_VOLTAGE_BYTES_PER_CELL         (2U)
#define BMIC_VOLTAGE_PACK_INDEX_MSB         (28U)
#define BMIC_VOLTAGE_PACK_INDEX_LSB         (29U)

/* Response buffer layout */
#define BMIC_TEMP_RESPONSE_OFFSET           (7U)
#define BMIC_TEMP_RESPONSE_LENGTH           (30U)

/* ADC scaling constants */
#define BMIC_TEMP_INTERNAL_SCALE_DIV        (128.0f)
#define BMIC_TEMP_INTERNAL_OFFSET_C         (273.0f)
#define BMIC_VOLTAGE_EXT_SCALE_V            (2.5f)
#define BMIC_VOLTAGE_EXT_DIV                (65536.0f)
#define BMIC_VOLTAGE_VREF_DIV               (32768.0f)

/* Byte indices for fields */
#define BMIC_TEMP_INTERNAL_INDEX            (0U)
#define BMIC_VOLT_EXT0_INDEX                (2U)
#define BMIC_VOLT_EXT1_INDEX                (4U)
#define BMIC_VOLT_EXT2_INDEX                (6U)
#define BMIC_VOLT_EXT3_INDEX                (8U)
#define BMIC_GPIO_VOLT0_INDEX               (14U)
#define BMIC_GPIO_VOLT1_INDEX               (16U)
#define BMIC_VREF_INDEX                     (18U)

/* Watchdog timer time ranges */
#define BMIC_WDT_SEC_MIN                    (1U)
#define BMIC_WDT_SEC_MAX                    (63U)
#define BMIC_WDT_MIN_2                      (2U)
#define BMIC_WDT_MIN_4                      (4U)
#define BMIC_WDT_MIN_HIGH_RANGE             (8U)
#define BMIC_WDT_MIN_MAX_RANGE              (1520U)

/* Watchdog timer codes */
#define BMIC_WDT_CODE_2MIN                  (0x40U)
#define BMIC_WDT_CODE_4MIN                  (0x41U)
#define BMIC_WDT_CODE_HIGH_BASE             (0x42U)

/* Response buffer indices for fault data */
#define BMIC_FAULT_RESP_INDEX_MSB           (5U)
#define BMIC_FAULT_RESP_INDEX_LSB           (6U)

/* Fault masks */
#define BMIC_FAULT_GENERAL_MASK             (0x000FU)
#define BMIC_FAULT_BIT_MASK                 (0x01U)

/* Combined summary fault mask: BMIC_FAULT_STATUS_OT_SUMMARY (bit 4) | BMIC_FAULT_STATUS_OV_SUMMARY (bit 5) |
 * BMIC_FAULT_STATUS_UV_SUMMARY (bit 6) | BMIC_FAULT_STATUS_OW_SUMMARY (bit 7) | BMIC_FAULT_STATUS_OVBAT (bit 8). */
#define BMIC_FAULT_STATUS_ANY               (0x01F0U)

/* Loop base index */
#define BMIC_DEVICE_INDEX_BASE              (1U)

/* Fault setup bit definitions */
#define BMIC_INT_TEMP_LIMIT_BIT             (7U)
#define BMIC_FAULT_TOTALIZER_MASK           (0x07U)
#define BMIC_SCAN_INTERVAL_MAX_CODE         (0x0CU)
#define BMIC_SCAN_INTERVAL_FALLBACK_CODE    (0x08U)

/* External temperature bits */
#define BMIC_EXT_TEMP_BITS_COUNT            (4U)
#define BMIC_GPIO_TEMP_BITS_COUNT           (2U)
#define BMIC_GPIO_TEMP_BASE_BIT             (6U)

/* Voltage and temperature scaling */
#define BMIC_OV_SCALE_FACTOR                (6553.6f)
#define BMIC_UV_SCALE_FACTOR                (6553.6f)
#define BMIC_EXT_TEMP_SCALE_FACTOR          (26214.4f)
#define BMIC_INT_TEMP_SCALE_FACTOR          (128.0f)
#define BMIC_INT_TEMP_OFFSET_CODE           (34944.0f)

/* Full-scale value of a 16-bit temperature-limit register.*/
#define BMIC_TEMP_REG_FULL_SCALE            (65535.0f)

/* Response buffer size */
#define BMIC_RESP_BUFFER_SIZE               (50U)

/* Supported dummy lengths */
#define BMIC_RESP_LEN_HEADER_ONLY           (5U)
#define BMIC_RESP_LEN_HEADER_PAYLOAD        (9U)
#define BMIC_RESP_LEN_PAYLOAD_32CRC         (41U)
#define BMIC_RESP_LEN_PAYLOAD_22CRC         (31U)
#define BMIC_RESP_LEN_PAYLOAD_32            (32U)
#define BMIC_RESP_LEN_PAYLOAD_22            (22U)

/* Cell count constraints */
#define BMIC_SCAN_CELL_MIN                  (1U)  /* PRQA S 1534 # Advisory R-2.5 */
#define BMIC_SCAN_CELL_MAX                  (14U) /* PRQA S 1534 # Advisory R-2.5 */

/* Scan timing constants (microseconds)*/
#define BMIC_SCAN_TIME_DEFAULT_US           (10000U)
#define BMIC_SCAN_VERIFY_POLL_US            (10000U)
#define BMIC_SCAN_VERIFY_RETRIES            (300U)
#define BMIC_SCAN_TIME_VOLTAGES_US          (5890U)
#define BMIC_SCAN_TIME_MIXED_US             (6690U)
#define BMIC_SCAN_TIME_ALL_US               (44960U)
#define BMIC_SCAN_TIME_TEMP_US              (33180U)
#define BMIC_SCAN_TIME_WIRE_US              (33670U)

/* Write command constants */
#define BMIC_WRITE_CMD_LEN                  (9U)
#define BMIC_WRITE_DUMMY_LEN                (5U)
#define BMIC_WRITE_OPCODE                   (0x82U)
#define BMIC_WRITE_MODE_CODE                (0x10U)

/* Read command constants */
#define BMIC_READ_CMD_LEN                   (5U)
#define BMIC_READ_DUMMY_LEN                 (9U)
#define BMIC_READ_OPCODE                    (0x80U)
#define BMIC_READ_MODE_CODE                 (0x10U)
#define BMIC_READ_FILLER                    (0x00U)

/* Response buffer indices */
#define BMIC_RESP_DATA_INDEX_MSB            (5U)
#define BMIC_RESP_DATA_INDEX_LSB            (6U)

/* Device Setup 2 register bit definitions */
#define BMIC_DEVSET2_CELL_AVG_FUNC_MASK     (0x07U)
#define BMIC_DEVSET2_CELL_AVG_FUNC_SHIFT    (0U)

#define BMIC_DEVSET2_TEMP_AVG_FUNC_MASK     (0x07U)
#define BMIC_DEVSET2_TEMP_AVG_FUNC_SHIFT    (3U)

#define BMIC_DEVSET2_GPIO1_VAL_MASK         (0x01U)
#define BMIC_DEVSET2_GPIO1_VAL_SHIFT        (6U)

#define BMIC_DEVSET2_GPIO2_VAL_MASK         (0x01U)
#define BMIC_DEVSET2_GPIO2_VAL_SHIFT        (7U)

#define BMIC_DEVSET2_GPIO2_MODE_MASK        (0x0FU)
#define BMIC_DEVSET2_GPIO2_MODE_SHIFT       (8U)

#define BMIC_DEVSET2_DP2_MASK               (0x01U)
#define BMIC_DEVSET2_DP2_SHIFT              (12U)

#define BMIC_DEVSET2_FFSP_MASK              (0x01U)
#define BMIC_DEVSET2_FFSP_SHIFT             (14U)

#define BMIC_DEVSET2_FFSN_MASK              (0x01U)
#define BMIC_DEVSET2_FFSN_SHIFT             (15U)

/* Device Setup 1 register bit definitions */
#define BMIC_DEVSET1_GPIO1_MODE_MASK        (0x01U)
#define BMIC_DEVSET1_GPIO1_MODE_SHIFT       (0U)

#define BMIC_DEVSET1_GPIO2_MODE_MASK        (0x01U)
#define BMIC_DEVSET1_GPIO2_MODE_SHIFT       (1U)

#define BMIC_DEVSET1_GPIO1_FUNC_MASK        (0x01U)
#define BMIC_DEVSET1_GPIO1_FUNC_SHIFT       (2U)

#define BMIC_DEVSET1_GPIO2_FUNC_MASK        (0x01U)
#define BMIC_DEVSET1_GPIO2_FUNC_SHIFT       (3U)

#define BMIC_DEVSET1_WIRE_SCAN_MASK         (0x01U)
#define BMIC_DEVSET1_WIRE_SCAN_SHIFT        (5U)

#define BMIC_DEVSET1_WATCHDOG_PWD_MASK      (0x3FU)
#define BMIC_DEVSET1_WATCHDOG_PWD_SHIFT     (6U)

#define BMIC_DEVSET1_NO_TREG_MASK           (0x01U)
#define BMIC_DEVSET1_NO_TREG_SHIFT          (12U)

#define BMIC_DEVSET1_SCAN_CELLMUX_MASK      (0x01U)
#define BMIC_DEVSET1_SCAN_CELLMUX_SHIFT     (13U)

/* CRC32 configuration */
#define BMIC_CRC32_INIT_VALUE               (0xFFFFFFFFU)
#define BMIC_CRC32_POLYNOMIAL               (0x04C11DB7U)
#define BMIC_CRC32_MSB_MASK                 (0x80000000U)
#define BMIC_CRC32_BITS_PER_BYTE            (8U)

/* Shift to align data byte into MSB position */
#define BMIC_CRC32_BYTE_SHIFT               (24U)

/* CRC utility shifts used when assembling multi-byte CRC values from the response buffer. */
#define BMIC_SHIFT_8                        (8U)
#define BMIC_SHIFT_16                       (16U)
#define BMIC_SHIFT_24                       (24U)

/* Response buffer offsets */
#define BMIC_RESP_OFFSET_HEADER_CRC         (3U)
#define BMIC_RESP_OFFSET_PAYLOAD_CRC16      (7U)
#define BMIC_RESP_OFFSET_PAYLOAD            (5U)

/* Payload CRC32 trailer offsets relative to payload start */
/* PRQA S 3472 ++ # Advisory D-4.9 */
#define BMIC_RESP_OFFSET_CRC32_BYTE0(len)    ((len))
#define BMIC_RESP_OFFSET_CRC32_BYTE1(len)    ((len) + 1U)
#define BMIC_RESP_OFFSET_CRC32_BYTE2(len)    ((len) + 2U)
#define BMIC_RESP_OFFSET_CRC32_BYTE3(len)    ((len) + 3U)

/* PRQA S 3472 -- */

/* Fault setup constants */
#define BMIC_FAULT_TOTALIZER_SHIFT      (4U)
#define BMIC_SCAN_INTERVAL_MASK         (0x0FU)

/* Shift used to extract the high byte of a 16-bit value. */
#define BMIC_HIGH_BYTE_SHIFT            (8U)

/* Voltage threshold mask (15-bit) */
#define BMIC_THRESHOLD_15BIT_MASK       (0x7FFFU)

/* Generic reset value */
#define BMIC_ZERO_BYTE                  (0x00U)

/* Dummy data byte used to clock out read transactions. */
#define BMIC_DUMMY_DATA                 (0x55U)

/* Roll-call is addressed to logical address 0. */
#define BMIC_ROLLCALL_ADDRESS           (0U)

/* Scan-counter value byte within the response. */
#define BMIC_SCAN_COUNTER_RESP_INDEX    (6U)

/* Roll-call response layout. */
#define BMIC_ROLLCALL_ECHO_INDEX        (1U)
#define BMIC_ROLLCALL_COUNT_INDEX       (0U)
#define BMIC_ROLLCALL_COUNT_SHIFT       (2U)
#define BMIC_ROLLCALL_COUNT_MASK        (0x1FU)

/* Open-wire is per VC pin: OW0 (VC0) .. OW14 (VC14) = 15 bits */
#define BMIC_MAX_OW_PINS                (15U)

/***********************************************************************************************************************
 * Const data
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Scan Command Table for BMIC Devices
 *
 * This table defines the command sequences for various scan operations supported by the BMIC (Battery Management IC).
 * Each entry corresponds to a specific scan event, providing the command bytes, the length of the command, and the
 * expected length of the dummy data (response) for readback operations.
 *
 * - BMIC_SCAN_EVENT_VOLTAGES:      Starts a cell voltage scan.
 * - BMIC_SCAN_EVENT_ALL:           Starts a scan of all supported measurements.
 * - BMIC_SCAN_EVENT_WIRE:          Starts an open-wire scan.
 * - BMIC_SCAN_EVENT_MIXED:         Starts a mixed scan.
 * - BMIC_SCAN_EVENT_TEMP:          Starts a temperature scan.
 * - BMIC_SCAN_EVENT_CELL_MUX:      Starts a cell multiplexer scan.
 * - BMIC_SCAN_EVENT_CONTINUOUS:    Starts continuous scan mode.
 * - BMIC_SCAN_EVENT_INHIBIT:       Inhibits (stops) scanning.
 * - BMIC_SCAN_EVENT_COUNT:         Reads the scan counter value (response expected).
 * - BMIC_SCAN_EVENT_READ_VOLTAGE:  Reads cell and pack voltages (response expected).
 * - BMIC_SCAN_EVENT_READ_TEMP:     Reads temperature and auxiliary voltages (response expected).
 * - BMIC_MEASURE_EVENT:            Triggers a measurement event (mode specified in payload).
 *
 * Each entry is of type bmic_command_data_t:
 *   - command[]:      Command bytes to send.
 *   - command_len:    Number of bytes in the command.
 *   - dummy_data_len: Number of bytes expected in the response (for read operations).
 **********************************************************************************************************************/
static const bmic_command_data_t bmic_scan_cmds[BMIC_SCAN_EVENT_TOTAL] =
{
    [BMIC_SCAN_EVENT_VOLTAGES] =
        {
        {0x80U, 0xC1U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_ALL] =
        {
        {0x80U, 0xC5U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_WIRE] =
        {
        {0x80U, 0xC4U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_MIXED] =
        {
        {0x80U, 0xC3U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_TEMP] =
        {
        {0x80U, 0xC2U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_CELL_MUX] =
        {
        {0x80U, 0xC9U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_CONTINUOUS] =
        {
        {0x80U, 0xC6U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_INHIBIT] =
        {
        {0x80U, 0xC7U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_SCAN_EVENT_COUNT] =
        {
        {0x80U, 0x71U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_SCAN_EVENT_READ_VOLTAGE] =
        {
        {0x80U, 0x41U, 0x90U, 0x00U, 0x00U},
        5U, 41U
        },
    [BMIC_SCAN_EVENT_READ_TEMP] =
        {
        {0x80U, 0x60U, 0x68U, 0x00U, 0x00U},
        5U, 31U
        },
    [BMIC_MEASURE_EVENT] =
        {
        {0x84U, 0xC8U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
};

/***********************************************************************************************************************
 * Balance Command Table for BMIC Devices
 *
 * This table defines the command sequences for various cell balancing operations supported by the BMIC
 * (Battery Management IC).
 * Each entry corresponds to a specific balance event, providing the command bytes, the length of the command, and the
 * expected length of the dummy data (response) for readback operations.
 *
 * - BMIC_BALANCE_EVENT_ENABLE:             Enables cell balancing.
 * - BMIC_BALANCE_EVENT_INHIBIT:            Inhibits (disables) cell balancing.
 * - BMIC_BALANCE_EVENT_SETUP:              Sets up the balance configuration.
 * - BMIC_BALANCE_EVENT_TIME:               Sets the balance time.
 * - BMIC_BALANCE_EVENT_STATUS:             Sets the balance status mask.
 * - BMIC_BALANCE_EVENT_MANUAL_ENABLE:      Sets manual cell balancing.
 * - BMIC_BALANCE_EVENT_AUTO_BALANCE_VALUE: Sets the auto-balance value for a pattern.
 *
 * Each entry is of type bmic_command_data_t:
 *   - command[]:      Command bytes to send.
 *   - command_len:    Number of bytes in the command.
 *   - dummy_data_len: Number of bytes expected in the response (for read operations).
 **********************************************************************************************************************/
static const bmic_command_data_t bmic_balance_cmds[BMIC_BALANCE_EVENT_TOTAL] =
{
    [BMIC_BALANCE_EVENT_ENABLE] =
        {
        {0x80U, 0xCAU, 0x10U, 0x00U, 0x00U},
        5U, 5U
        },
    [BMIC_BALANCE_EVENT_INHIBIT] =
        {
        {0xFCU, 0xCBU, 0x00U, 0x00U, 0x00U},
        5U, 5U
        },
    [BMIC_BALANCE_EVENT_SETUP] =
        {
        {0x82U, 0x90U, 0x11U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_BALANCE_EVENT_TIME] =
        {
        {0x82U, 0x91U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_BALANCE_EVENT_STATUS] =
        {
        {0x82U, 0xB0U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_BALANCE_EVENT_MANUAL_ENABLE] =
        {
        {0x82U, 0x90U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_BALANCE_EVENT_AUTO_BALANCE_VALUE] =
        {
        {0x82U, 0xA0U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
};

/***********************************************************************************************************************
 * Setup Command Table for BMIC Devices
 *
 * This table defines the command sequences for various setup operations supported by the BMIC (Battery Management IC).
 * Each entry corresponds to a specific setup event, providing the command bytes, the length of the command, and the
 * expected length of the dummy data (response) for readback operations.
 *
 * - BMIC_SETUP_EVENT_ROLLCALL:        Initiates a roll-call to detect connected devices.
 * - BMIC_SETUP_EVENT_CELL_SETUP:      Configures cell setup parameters.
 * - BMIC_SETUP_EVENT_DEVICE_SETUP_1:  Configures device setup register 1.
 * - BMIC_SETUP_EVENT_DEVICE_SETUP_2:  Configures device setup register 2.
 *
 * Each entry is of type bmic_command_data_t:
 *   - command[]:      Command bytes to send.
 *   - command_len:    Number of bytes in the command.
 *   - dummy_data_len: Number of bytes expected in the response (for read operations).
 **********************************************************************************************************************/
static const bmic_command_data_t bmic_setup_cmds[BMIC_SETUP_EVENT_TOTAL] =
{
    [BMIC_SETUP_EVENT_ROLLCALL] =
        {
        {0x80U, 0xD0U, 0x00U, 0x00U, 0x00U},
        5U, 5U
        },
    [BMIC_SETUP_EVENT_CELL_SETUP] =
        {
        {0x82U, 0x40U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_SETUP_EVENT_DEVICE_SETUP_1] =
        {
        {0x82U, 0x92U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_SETUP_EVENT_DEVICE_SETUP_2] =
        {
        {0x82U, 0x93U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
};

/***********************************************************************************************************************
 * Power Control Command Table for BMIC Devices
 *
 * This table defines the command sequences for various power control operations supported by the BMIC (Battery Management IC).
 * Each entry corresponds to a specific power control event, providing the command bytes, the length of the command, and the
 * expected length of the dummy data (response) for readback operations.
 *
 * - BMIC_POWER_CONTROL_EVENT_WAKEUP:          Wakes up all BMIC devices from sleep mode.
 * - BMIC_POWER_CONTROL_EVENT_SLEEP:           Puts all BMIC devices into sleep mode.
 * - BMIC_POWER_CONTROL_EVENT_SOFT_RESET:      Performs a soft reset on the specified device.
 * - BMIC_POWER_CONTROL_EVENT_HRESET_WAKE_PRE: Performs a hard reset and wakeup pre-sequence.
 * - BMIC_POWER_CONTROL_EVENT_HARD_RESET:      Performs a hard reset on all devices.
 * - BMIC_POWER_CONTROL_EVENT_WATCHDOG:        Configures the watchdog timer.
 *
 * Each entry is of type bmic_command_data_t:
 *   - command[]:      Command bytes to send.
 *   - command_len:    Number of bytes in the command.
 *   - dummy_data_len: Number of bytes expected in the response (for read operations).
 **********************************************************************************************************************/
static const bmic_command_data_t bmic_power_control_cmds[BMIC_POWER_CONTROL_EVENT_TOTAL] =
{
    [BMIC_POWER_CONTROL_EVENT_WAKEUP] =
        {
        {0x80U, 0xD5U, 0x00U, 0x00U, 0x00U},
        5U, 5U
        },
    [BMIC_POWER_CONTROL_EVENT_SLEEP] =
        {
        {0x80U, 0xD4U, 0x00U, 0x00U, 0x00U},
        5U, 5U
        },
    [BMIC_POWER_CONTROL_EVENT_SOFT_RESET] =
        {
        {0x80U, 0xD6U, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_POWER_CONTROL_EVENT_HRESET_WAKE_PRE] =
        {
        {0x80U, 0xDEU, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_POWER_CONTROL_EVENT_HARD_RESET] =
        {
        {0x80U, 0xDFU, 0x00U, 0x00U, 0x00U},
        5U, 0U
        },
    [BMIC_POWER_CONTROL_EVENT_WATCHDOG] =
        {
        {0x82U, 0x91U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
};

/***********************************************************************************************************************
 * Fault Command Table for BMIC Devices
 *
 * This table defines the command sequences for various fault operations supported by the BMIC (Battery Management IC).
 * Each entry corresponds to a specific fault event, providing the command bytes, the length of the command, and the
 * expected length of the dummy data (response) for readback operations.
 *
 * - BMIC_FAULT_EVENT_READ:                Reads the general fault status.
 * - BMIC_FAULT_EVENT_STATUS:              Writes the fault status flags.
 * - BMIC_FAULT_EVENT_OV:                  Writes the overvoltage (OV) fault flags.
 * - BMIC_FAULT_EVENT_UV:                  Writes the undervoltage (UV) fault flags.
 * - BMIC_FAULT_EVENT_OW:                  Writes the open-wire (OW) fault flags.
 * - BMIC_FAULT_EVENT_GENERAL:             Writes the general fault flags.
 * - BMIC_FAULT_EVENT_OTP:                 Writes the over-temperature protection (OTP) fault flags.
 * - BMIC_FAULT_EVENT_READ_OV:             Reads the overvoltage (OV) fault status.
 * - BMIC_FAULT_EVENT_READ_UV:             Reads the undervoltage (UV) fault status.
 * - BMIC_FAULT_EVENT_READ_OW:             Reads the open-wire (OW) fault status.
 * - BMIC_FAULT_EVENT_READ_GENERAL:        Reads the general fault status.
 * - BMIC_FAULT_EVENT_READ_OTP:            Reads the over-temperature protection (OTP) fault status.
 * - BMIC_FAULT_EVENT_SETUP:               Sets up the fault event configuration.
 * - BMIC_FAULT_EVENT_OV_LIMIT:            Sets the over-voltage limit.
 * - BMIC_FAULT_EVENT_UV_LIMIT:            Sets the under-voltage limit.
 * - BMIC_FAULT_EVENT_EXT_TEMP_LIMIT:      Sets the external temperature limit.
 * - BMIC_FAULT_EVENT_TEMP_WARNING:        Sets the temperature warning threshold.
 * - BMIC_FAULT_EVENT_FAULT_PIN_MASK:      Sets the fault pin mask.
 * - BMIC_FAULT_EVENT_GPIO_FAULT_PIN_MASK: Sets the GPIO fault pin mask.
 * - BMIC_FAULT_EVENT_CELL_FAULT_MASK:     Sets the cell fault mask.
 *
 * Each entry is of type bmic_command_data_t:
 *   - command[]:      Command bytes to send.
 *   - command_len:    Number of bytes in the command.
 *   - dummy_data_len: Number of bytes expected in the response (for read operations).
 **********************************************************************************************************************/
static const bmic_command_data_t bmic_fault_cmds[BMIC_FAULT_EVENT_TOTAL] =
{
    [BMIC_FAULT_EVENT_READ] =
        {
        {0x84U, 0x80U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_FAULT_EVENT_STATUS] =
        {
        {0x82U, 0x80U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_OV] =
        {
        {0x82U, 0x81U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_UV] =
        {
        {0x82U, 0x82U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_OW] =
        {
        {0x82U, 0x83U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_GENERAL] =
        {
        {0x82U, 0x85U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_OTP] =
        {
        {0x82U, 0x84U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_READ_OV] =
        {
        {0x80U, 0x81U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_FAULT_EVENT_READ_UV] =
        {
        {0x80U, 0x82U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_FAULT_EVENT_READ_OW] =
        {
        {0x80U, 0x83U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_FAULT_EVENT_READ_GENERAL] =
        {
        {0x80U, 0x85U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_FAULT_EVENT_READ_OTP] =
        {
        {0x80U, 0x84U, 0x10U, 0x00U, 0x00U},
        5U, 9U
        },
    [BMIC_FAULT_EVENT_SETUP] =
        {
        {0x82U, 0x86U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_OV_LIMIT] =
        {
        {0x82U, 0x87U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_UV_LIMIT] =
        {
        {0x82U, 0x88U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_EXT_TEMP_LIMIT] =
        {
        {0x82U, 0x89U, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_TEMP_WARNING] =
        {
        {0x82U, 0x8CU, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_FAULT_PIN_MASK] =
        {
        {0x82U, 0x8AU, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_GPIO_FAULT_PIN_MASK] =
        {
        {0x82U, 0x8BU, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
    [BMIC_FAULT_EVENT_CELL_FAULT_MASK] =
        {
        {0x82U, 0x9BU, 0x10U, 0x00U, 0x00U},
        9U, 5U
        },
};

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_perform_operation(bmic_instance_ctrl_t * const p_instance_ctrl,
                                           uint8_t                    * p_data,
                                           uint32_t                     chip_select,
                                           const bmic_command_data_t  * command_data);
static fsp_err_t rm_bmic_handle_command(bmic_instance_ctrl_t * const p_instance_ctrl,
                                        uint8_t                      device_id,
                                        uint32_t                     chip_select,
                                        const uint8_t              * p_data,
                                        uint8_t                      data_len,
                                        const bmic_command_data_t  * command);

/* Return type is uint16_t to match the definition; the CRC peripheral produces a 16-bit result. */
static uint16_t rm_bmic_crc16_calculate(bmic_instance_ctrl_t * const p_instance_ctrl,
                                        uint8_t                    * crc_data_input,
                                        uint32_t                     length);
static fsp_err_t rm_bmic_wait_transfer(bmic_instance_ctrl_t * const p_instance_ctrl,
                                       uint32_t                     expected_count,
                                       uint32_t                     timeout);
static void rm_bmic_convert_voltages(bmic_instance_ctrl_t * const p_instance_ctrl,
                                     bmic_voltages_data_t       * p_voltage_data);
static fsp_err_t rm_bmic_read_scan_counter(bmic_instance_ctrl_t * p_instance_ctrl,
                                           uint8_t                device_id,
                                           uint8_t              * scan_value);
static fsp_err_t rm_bmic_convert_secmin_to_wdt(uint32_t value, bmic_time_unit_t unit, uint8_t * p_wdt_code_out);
static fsp_err_t rm_bmic_start_com(bmic_instance_ctrl_t * p_instance_ctrl);
static void      rm_bmic_convert_temp(bmic_instance_ctrl_t * const p_instance_ctrl,
                                      bmic_temp_voltage_data_t   * p_temp_data);
static fsp_err_t rm_bmic_send_watchdog_command(bmic_instance_ctrl_t * p_instance_ctrl,
                                               uint8_t                device_id,
                                               uint8_t                wdg_code);
static void rm_bmic_parse_fault_response(bmic_instance_ctrl_t * p_instance_ctrl,
                                         bmic_fault_event_t     mode,
                                         bmic_fault_t         * p_status);
static bool      bmic_fault_detected(bmic_instance_ctrl_t * p_instance_ctrl, uint8_t device_id);
static fsp_err_t rm_bmic_setup_device(bmic_instance_ctrl_t * p_instance_ctrl, uint8_t total_devices);
static fsp_err_t rm_bmic_wait_scan(bmic_instance_ctrl_t * p_instance_ctrl, bmic_scan_event_t scan_event);
static fsp_err_t rm_bmic_delay_us(bmic_instance_ctrl_t * p_instance_ctrl, uint32_t usec);
static fsp_err_t rm_bmic_verify_response(bmic_instance_ctrl_t * p_instance_ctrl, const bmic_command_data_t * p_cmd);
static uint32_t  rm_bmic_crc32_calculate(const uint8_t * data, uint32_t len);
static fsp_err_t rm_bmic_send_and_verify(bmic_instance_ctrl_t      * p_instance_ctrl,
                                         uint8_t                     device_id,
                                         const uint8_t             * p_payload,
                                         const bmic_command_data_t * p_cmd);
static uint16_t rm_bmic_make_device_setup2(bmic_instance_ctrl_t * p_instance_ctrl);
static uint16_t rm_bmic_make_device_setup1(bmic_instance_ctrl_t * p_instance_ctrl);
static void     rm_bmic_close_all(bmic_extended_cfg_t const * p_extend);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
void rm_bmic_spi_callback(spi_callback_args_t * p_args);
void rm_bmic_icu_callback(external_irq_callback_args_t * p_args);
void rm_bmic_timer_callback(timer_callback_args_t * p_args);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* PRQA S 1502, 3635 ++ # Advisory R-2.8 & Advisory R-17.12 */
const bmic_api_t g_bmic_on_bmic =
{
    .open               = RM_BMIC_Open,
    .close              = RM_BMIC_Close,
    .scan               = RM_BMIC_ExecuteScan,
    .setWatchDogTimeOut = RM_BMIC_SetWatchDogTimeout,
    .clearAllFaults     = RM_BMIC_ClearAllFaults,
    .readFaultStatus    = RM_BMIC_ReadFaultStatus,
    .readVoltages       = RM_BMIC_ReadVoltages,
    .readTemperatures   = RM_BMIC_ReadTempAndAuxVol,
    .powerModeControl   = RM_BMIC_PowerModeControl,
    .getDeviceCount     = RM_BMIC_GetDeviceCount,
    .manualBalanceSetup = RM_BMIC_ManualBalanceSetup,
    .timedBalanceSetup  = RM_BMIC_TimedBalanceSetup,
    .autoBalanceSetup   = RM_BMIC_AutoBalanceSetup,
    .measure            = RM_BMIC_Measure,
    .balanceControlSet  = RM_BMIC_BalanceControlSet,
    .readRegister       = RM_BMIC_ReadRegister,
    .writeRegister      = RM_BMIC_WriteRegister
};

/* PRQA S 1502, 3635 -- */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup BMIC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 *********************************************************************************************************************/

/* PRQA S 1505 ++ # Advisory R-8.7 */

/*******************************************************************************************************************//**
 * Initialize and open the BMIC module.
 * Implements @ref bmic_api_t::open.
 *
 * @param[in]  p_ctrl  Pointer to control block.
 * @param[in]  p_cfg   Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS          Module opened successfully.
 * @retval FSP_ERR_ABORTED      Roll call failed or response invalid.
 * @retval FSP_ERR_ASSERTION    Invalid input parameter.
 * @retval FSP_ERR_ALREADY_OPEN Module already open.
 * @retval FSP_ERR_NOT_FOUND    Device not found.
 * @retval FSP_ERR_TIMEOUT      Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_Open (bmic_ctrl_t * const p_ctrl, bmic_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;

#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_cfg));
    FSP_ASSERT((NULL != p_cfg->p_extend));
#endif

    /* Pointers are only dereferenced after the parameter checks above have passed. */
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN((BMIC_OPEN != p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);
#endif

    /* Store pointer to configuration structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Open the SPI driver instance. */
    err = p_extend->spi_instance_control->p_api->open(p_extend->spi_instance_control->p_ctrl,
                                                      p_extend->spi_instance_control->p_cfg);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Open the CRC16 driver instance for communication integrity checking. It stays open for the lifetime of the
     * driver and is closed in RM_BMIC_Close. */
    err = p_extend->crc16_instance_control->p_api->open(p_extend->crc16_instance_control->p_ctrl,
                                                        p_extend->crc16_instance_control->p_cfg);
    if (FSP_SUCCESS != err)
    {
        p_extend->spi_instance_control->p_api->close(p_extend->spi_instance_control->p_ctrl);

        return err;
    }

    /* Open the ICU driver instance for handling external interrupts (e.g. FAULT / data-ready pin). */
    err = p_extend->icu_instance_control->p_api->open(p_extend->icu_instance_control->p_ctrl,
                                                      p_extend->icu_instance_control->p_cfg);
    if (FSP_SUCCESS != err)
    {
        p_extend->crc16_instance_control->p_api->close(p_extend->crc16_instance_control->p_ctrl);
        p_extend->spi_instance_control->p_api->close(p_extend->spi_instance_control->p_ctrl);

        return err;
    }

    /* Open the Timer driver instance (used for microsecond delays). */
    err = p_extend->timer_instance_control->p_api->open(p_extend->timer_instance_control->p_ctrl,
                                                        p_extend->timer_instance_control->p_cfg);
    if (FSP_SUCCESS != err)
    {
        p_extend->icu_instance_control->p_api->close(p_extend->icu_instance_control->p_ctrl);
        p_extend->crc16_instance_control->p_api->close(p_extend->crc16_instance_control->p_ctrl);
        p_extend->spi_instance_control->p_api->close(p_extend->spi_instance_control->p_ctrl);

        return err;
    }

    /* Register the timer callback used for microsecond delay handling. */
    err = p_extend->timer_instance_control->p_api->callbackSet(p_extend->timer_instance_control->p_ctrl,
                                                               rm_bmic_timer_callback, /* PRQA S 3635 # Advisory R-17.12 */
                                                               p_ctrl,
                                                               NULL);
    if (FSP_SUCCESS != err)
    {
        rm_bmic_close_all(p_extend);

        return err;
    }

    /* Register the SPI transfer-complete callback. */
    err = p_extend->spi_instance_control->p_api->callbackSet(p_extend->spi_instance_control->p_ctrl,
                                                             rm_bmic_spi_callback, /* PRQA S 3635 # Advisory R-17.12 */
                                                             p_ctrl,
                                                             NULL);
    if (FSP_SUCCESS != err)
    {
        rm_bmic_close_all(p_extend);

        return err;
    }

    /* Register the ICU callback for external interrupt (FAULT / data-ready) falling edges. */
    err = p_extend->icu_instance_control->p_api->callbackSet(p_extend->icu_instance_control->p_ctrl,
                                                             rm_bmic_icu_callback, /* PRQA S 3635 # Advisory R-17.12 */
                                                             p_ctrl,
                                                             NULL);
    if (FSP_SUCCESS != err)
    {
        rm_bmic_close_all(p_extend);

        return err;
    }

    /* Detect the connected devices and apply the initial configuration. */
    err = rm_bmic_setup_device(p_instance_ctrl, p_extend->total_devices);
    if (FSP_SUCCESS != err)
    {
        rm_bmic_close_all(p_extend);

        return err;
    }

    /* Mark the driver instance as opened. */
    p_instance_ctrl->open = BMIC_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the BMIC module and releases all peripheral instances (SPI, CRC16, ICU, Timer).
 * Implements @ref bmic_api_t::close.
 *
 * This function disables all hardware drivers (SPI, KCRC, ICU), clears the control structure,
 * and marks the instance as closed. It should be called before re-opening or when the BMIC is no longer needed.
 *
 * @param[in]  p_ctrl  Pointer to control block.
 *
 * @retval FSP_SUCCESS         Module closed successfully.
 * @retval FSP_ERR_ASSERTION   Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_Close (bmic_ctrl_t * const p_ctrl)
{
    bmic_instance_ctrl_t * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((BMIC_OPEN == p_instance_ctrl->open));
#endif

    /* Cast the control pointer to the extended configuration structure */
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

    /* Close the SPI driver. */
    if ((NULL != p_extend->spi_instance_control) && (NULL != p_extend->spi_instance_control->p_api))
    {
        p_extend->spi_instance_control->p_api->close(p_extend->spi_instance_control->p_ctrl);
    }

    /* Close the CRC16 driver (opened once in RM_BMIC_Open). */
    if ((NULL != p_extend->crc16_instance_control) && (NULL != p_extend->crc16_instance_control->p_api))
    {
        p_extend->crc16_instance_control->p_api->close(p_extend->crc16_instance_control->p_ctrl);
    }

    /* Disable and close the ICU (external interrupt) driver. */
    if ((NULL != p_extend->icu_instance_control) && (NULL != p_extend->icu_instance_control->p_api))
    {
        p_extend->icu_instance_control->p_api->disable(p_extend->icu_instance_control->p_ctrl);
        p_extend->icu_instance_control->p_api->close(p_extend->icu_instance_control->p_ctrl);
    }

    /* Stop and close the Timer driver. */
    if ((NULL != p_extend->timer_instance_control) && (NULL != p_extend->timer_instance_control->p_api))
    {
        p_extend->timer_instance_control->p_api->stop(p_extend->timer_instance_control->p_ctrl);
        p_extend->timer_instance_control->p_api->close(p_extend->timer_instance_control->p_ctrl);
    }

    /* Clear all runtime state and mark the instance as closed. */
    (void) memset(p_instance_ctrl, 0, sizeof(bmic_instance_ctrl_t));
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Get the number of BMIC devices (daisy-chained) currently connected.
 * Implements @ref bmic_api_t::getDeviceCount.
 *
 * @param[in]  p_ctrl          Pointer to control block.
 * @param[out] p_device_count  Pointer to store the number of connected devices.
 *
 * @retval FSP_SUCCESS         Device count retrieved successfully.
 * @retval FSP_ERR_ASSERTION   Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_ABORTED     Communication failed or device count mismatch.
 * @retval FSP_ERR_TIMEOUT     Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_GetDeviceCount (bmic_ctrl_t * p_ctrl, uint8_t * p_device_count)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_device_count));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Initialize return value */
    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Start communication with the BMIC chain (roll-call). */
    err = rm_bmic_start_com(p_instance_ctrl);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Only report the count when it matches the configured expectation. */
    if (p_extend->total_devices != p_instance_ctrl->devices_connected)
    {
        return FSP_ERR_ABORTED;
    }

    *p_device_count = p_instance_ctrl->devices_connected;

    return err;
}

/*******************************************************************************************************************//**
 * Initiates a scan operation on the specified BMIC device.
 * Implements @ref bmic_api_t::scan.
 *
 * @param[in]  p_ctrl     Pointer to the BMIC control block.
 * @param[in]  device_id  Target device ID, or BMIC_ALL_DEVICE for a broadcast scan.
 * @param[in]  mode       Scan event type (e.g., all, voltages, open-wire, continuous).
 *
 * @retval FSP_SUCCESS       Scan command executed successfully.
 * @retval FSP_ERR_ABORTED   Scan did not complete (scan counter unchanged).
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ExecuteScan (bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_scan_event_t mode)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((BMIC_SCAN_EVENT_INHIBIT >= mode));
    FSP_ASSERT((0U != device_id));

    /* Allow device_id == BMIC_ALL_DEVICE (0x3FU) for broadcast commands. */
    FSP_ASSERT(((BMIC_MAX_DEVICE_COUNT > device_id) || (BMIC_ALL_DEVICE == device_id)));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Initialize return value */
    fsp_err_t err = FSP_SUCCESS;

    /* Cast the generic control pointer to the internal instance structure */
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Guard against an out-of-range device count before indexing the counter arrays. */
    if (BMIC_MAX_DEVICE_COUNT <= p_instance_ctrl->devices_connected)
    {
        return FSP_ERR_ABORTED;
    }

    /* Get pointer to the appropriate scan command based on the mode */
    const bmic_command_data_t * p_cmd = &bmic_scan_cmds[mode];

    /* Define variables to store scan counter values before and after scan */
    uint8_t scan_counter_before[BMIC_MAX_DEVICE_COUNT] = {0};
    uint8_t scan_counter_after[BMIC_MAX_DEVICE_COUNT]  = {0};

    /* Switch to handle different scan modes */
    switch (mode)
    {
        /* These modes verify scan completion by comparing the scan counter before and after the scan. */
        case BMIC_SCAN_EVENT_ALL:
        case BMIC_SCAN_EVENT_WIRE:
        case BMIC_SCAN_EVENT_VOLTAGES:
        case BMIC_SCAN_EVENT_MIXED:
        case BMIC_SCAN_EVENT_TEMP:
        {
            /* Read the scan counter(s) before executing the scan. */
            if (BMIC_ALL_DEVICE == device_id)
            {
                for (uint8_t i = BMIC_DEVICE_INDEX_BASE; i <= p_instance_ctrl->devices_connected; i++) /* PRQA S 1710 # Advisory D-4.5 */
                {
                    err = rm_bmic_read_scan_counter(p_instance_ctrl, i, &scan_counter_before[i]);
                    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
                }
            }
            else
            {
                err = rm_bmic_read_scan_counter(p_instance_ctrl, device_id, &scan_counter_before[device_id]);
                FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
            }

            /* Trigger the scan. */
            err = rm_bmic_handle_command(p_instance_ctrl,
                                         device_id,
                                         p_extend->bmic_chip_select,
                                         NULL,
                                         BMIC_SINGLE_REGISTER,
                                         p_cmd);
            FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

            /* Wait for the typical scan time; propagate any timer error. */
            err = rm_bmic_wait_scan(p_instance_ctrl, mode);
            FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

            /* Read the scan counter(s) again and confirm the scan advanced on at least one target device. */
            bool     scan_changed = false;
            uint32_t retries      = BMIC_SCAN_VERIFY_RETRIES;

            do
            {
                if (BMIC_ALL_DEVICE == device_id)
                {
                    for (uint8_t i = BMIC_DEVICE_INDEX_BASE; i <= p_instance_ctrl->devices_connected; i++)
                    {
                        err = rm_bmic_read_scan_counter(p_instance_ctrl, i, &scan_counter_after[i]);
                        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

                        if (scan_counter_after[i] != scan_counter_before[i])
                        {
                            scan_changed = true;
                        }
                    }
                }
                else
                {
                    err = rm_bmic_read_scan_counter(p_instance_ctrl, device_id, &scan_counter_after[device_id]);
                    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

                    scan_changed = (scan_counter_after[device_id] != scan_counter_before[device_id]);
                }

                if ((!scan_changed) && (0U < retries))
                {
                    retries--;
                    err = rm_bmic_delay_us(p_instance_ctrl, BMIC_SCAN_VERIFY_POLL_US);
                    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
                }
            } while ((!scan_changed) && (0U < retries));

            /* If no scan counter changed within the poll ceiling, the scan did not run. */
            if (!scan_changed)
            {
                return FSP_ERR_ABORTED;
            }

            break;
        }

        /* These modes do not require scan-counter verification. */
        case BMIC_SCAN_EVENT_INHIBIT:
        case BMIC_SCAN_EVENT_CELL_MUX:
        case BMIC_SCAN_EVENT_CONTINUOUS:
        {
            /* Send the scan command. */
            err = rm_bmic_handle_command(p_instance_ctrl,
                                         device_id,
                                         p_extend->bmic_chip_select,
                                         NULL,
                                         BMIC_SINGLE_REGISTER,
                                         p_cmd);
            FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

            /* Update the continuous-scan flag: set for CONTINUOUS mode, clear otherwise. */
            bool continuous_active = (BMIC_SCAN_EVENT_CONTINUOUS == mode);

            if (BMIC_ALL_DEVICE == device_id)
            {
                for (uint8_t i = BMIC_DEVICE_INDEX_BASE; i <= p_instance_ctrl->devices_connected; i++)
                {
                    p_instance_ctrl->device_status[i].scan_continuous_active = continuous_active;
                }
            }
            else
            {
                p_instance_ctrl->device_status[device_id].scan_continuous_active = continuous_active;
            }

            break;
        }

        default:
        {
            /* Should not be reached (mode validated above). */
            break;
        }
    }

    /* Return operation result */
    return err;
}

/*******************************************************************************************************************//**
 * Set watchdog timeout for a specific BMIC device.
 * Implements @ref bmic_api_t::setWatchDogTimeOut.
 *
 * @param[in]  p_ctrl         Pointer to control block.
 * @param[in]  device_id      Device ID.
 * @param[in]  timeout_value  Watchdog timeout duration (interpreted per 'unit').
 * @param[in]  unit           Time unit: seconds or minutes.
 *
 * @retval FSP_SUCCESS              Timeout set successfully.
 * @retval FSP_ERR_ABORTED          Command failed or NACK received.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid argument.
 * @retval FSP_ERR_ASSERTION        Assertion failed.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT          Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_SetWatchDogTimeout (bmic_ctrl_t * const p_ctrl,
                                      uint8_t             device_id,
                                      uint32_t            timeout_value,
                                      bmic_time_unit_t    unit)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT(((BMIC_TIME_UNITS_SECONDS == unit) || (BMIC_TIME_UNITS_MINUTES == unit)));
    FSP_ASSERT((0U != device_id));
    if (BMIC_TIME_UNITS_SECONDS == unit)
    {
        /* Allowed: 1..63 s, 120 s, 240 s, or multiples of 480 s up to 91200 s (1520 min). */
        FSP_ASSERT(((timeout_value <= BMIC_TIMEOUT_MAX_SHORT_SEC) ||
                    (BMIC_TIMEOUT_120_SEC == timeout_value) ||
                    (BMIC_TIMEOUT_240_SEC == timeout_value) ||
                    (((timeout_value % BMIC_TIMEOUT_STEP_SEC) == 0U) &&
                     ((timeout_value / 60U) >= BMIC_TIMEOUT_MIN_MINUTES) &&
                     ((timeout_value / 60U) <= BMIC_TIMEOUT_MAX_MINUTES))));
    }
    else
    {
        /* MINUTES. Allowed: 2, 4, or multiples of 8 in [8..1520]. */
        FSP_ASSERT(((BMIC_TIMEOUT_2_MIN == timeout_value) ||
                    (BMIC_TIMEOUT_4_MIN == timeout_value) ||
                    (((timeout_value % BMIC_TIMEOUT_STEP_MIN) == 0U) &&
                     (timeout_value >= BMIC_TIMEOUT_MIN_MINUTES) &&
                     (timeout_value <= BMIC_TIMEOUT_MAX_MINUTES))));
    }
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t err = FSP_SUCCESS;

    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (0U == timeout_value)
    {
        /* A timeout of 0 may only disable the watchdog when the configured disable password matches. */
        if (BMIC_WATCHDOG_DISABLE_PASSWORD != p_extend->device_setup_1.watchdog_disable_password)
        {
            return FSP_ERR_ABORTED;
        }
    }

    /* Convert to the watchdog code per the datasheet table. */
    uint8_t wdg_code = 0U;
    err = rm_bmic_convert_secmin_to_wdt(timeout_value, unit, &wdg_code);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Send the command to program the watchdog. */
    err = rm_bmic_send_watchdog_command(p_instance_ctrl, device_id, wdg_code);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Manually control cell balancing for a specific BMIC device.
 * Implements @ref bmic_api_t::manualBalanceSetup.
 *
 * Enables manual balancing for the specified cells on the given device: it checks sleep state and faults,
 * configures the balance mask, and issues the manual-balance-enable and balance commands.
 *
 * @param[in]  p_ctrl             Pointer to control block.
 * @param[in]  device_id          Device ID.
 * @param[in]  cell_balance_mask  Bitmask of cell numbers to balance (1-based).
 *
 * @retval FSP_SUCCESS       Manual balancing started successfully.
 * @retval FSP_ERR_ABORTED   Command failed, NACK received, or fault detected.
 * @retval FSP_ERR_ASSERTION Assertion failed.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ManualBalanceSetup (bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint16_t cell_balance_mask)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT((0U != cell_balance_mask));
    FSP_ASSERT(((cell_balance_mask & BMIC_CELL_BALANCE_MASK_INVALID) == 0U));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t balance_data[2] = {0};

    /* Abort if the device is in sleep mode. */
    if (true == p_instance_ctrl->device_status[device_id].bmic_sleep)
    {
        return FSP_ERR_ABORTED;
    }

    /* When continuous scan is active, re-issue the manual-enable register first. */
    if (p_instance_ctrl->device_status[device_id].scan_continuous_active)
    {
        const uint8_t bdds_data[2] = BMIC_BALANCE_DATA_CONT_SCAN;
        err = rm_bmic_handle_command(p_instance_ctrl,
                                     device_id,
                                     p_extend->bmic_chip_select,
                                     bdds_data,
                                     BMIC_SINGLE_REGISTER,
                                     &bmic_balance_cmds[BMIC_BALANCE_EVENT_MANUAL_ENABLE]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Validate the response CRC before trusting the acknowledgment byte. */
        err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_MANUAL_ENABLE]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
        {
            return FSP_ERR_ABORTED;
        }
    }

    /* Abort if a fault is detected. */
    if (bmic_fault_detected(p_instance_ctrl, device_id))
    {
        return FSP_ERR_ABORTED;
    }

    /* Inhibit balancing. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_INHIBIT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_INHIBIT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    balance_data[0] = (uint8_t) ((cell_balance_mask >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
    balance_data[1] = (uint8_t) (cell_balance_mask & BMIC_LOW_BYTE_MASK);

    /* Write the balance status register (cells to balance). */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 balance_data,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_STATUS]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_STATUS]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    /* Enable manual balancing. */
    uint8_t manual_balance_data[2] = BMIC_BALANCE_DATA_MANUAL_ENABLE;
    if (p_instance_ctrl->device_status[device_id].scan_continuous_active)
    {
        manual_balance_data[1] |= BMIC_BALANCE_SETUP_LSB_SCAN_BIT;
    }

    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 manual_balance_data,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_MANUAL_ENABLE]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_MANUAL_ENABLE]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Configure timed cell balancing for a specific BMIC device.
 * Implements @ref bmic_api_t::timedBalanceSetup.
 *
 * Enables timed balancing for the specified cells on the given device: it checks sleep state and faults,
 * configures the balance mask, programs the balance time, and enables timed balancing.
 *
 * @param[in]  p_ctrl             Pointer to control block.
 * @param[in]  device_id          Device ID.
 * @param[in]  cell_balance_mask  Bitmask of cell numbers to balance (1-based).
 * @param[in]  balance_time       Balance duration in ms (BMIC_BALANCE_MIN_TIME_S..BMIC_BALANCE_MAX_TIME_S).
 *
 * @retval FSP_SUCCESS       Timed balancing started successfully.
 * @retval FSP_ERR_ABORTED   Command failed, NACK received, or fault detected.
 * @retval FSP_ERR_ASSERTION Assertion failed.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_TimedBalanceSetup (bmic_ctrl_t * const p_ctrl,
                                     uint8_t             device_id,
                                     uint16_t            cell_balance_mask,
                                     uint16_t            balance_time)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((0U != cell_balance_mask));
    FSP_ASSERT(((cell_balance_mask & BMIC_CELL_BALANCE_MASK_INVALID) == 0U));
    FSP_ASSERT(((BMIC_BALANCE_MIN_TIME_S <= balance_time) && (balance_time <= BMIC_BALANCE_MAX_TIME_S)));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Abort if the device is in sleep mode. */
    if (p_instance_ctrl->device_status[device_id].bmic_sleep)
    {
        return FSP_ERR_ABORTED;
    }

    /* Stop any prior balancing. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_INHIBIT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_INHIBIT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    /* Abort if a fault is detected. */
    if (bmic_fault_detected(p_instance_ctrl, device_id))
    {
        return FSP_ERR_ABORTED;
    }

    /* Write the balance status register (cells to balance). */
    uint8_t balance_data[2] = {0};
    balance_data[0] = (uint8_t) ((cell_balance_mask >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
    balance_data[1] = (uint8_t) (cell_balance_mask & BMIC_LOW_BYTE_MASK);

    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 balance_data,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_STATUS]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_STATUS]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    /* Calculate balance time steps (each step = 20 ms). */
    uint16_t steps = (uint16_t) ((balance_time + BMIC_BALANCE_TIME_ADJUST) / BMIC_BALANCE_TIME_STEP_S);

    if (0U == steps)
    {
        steps = 1U;
    }

    if (BMIC_BALANCE_MAX_STEPS < steps)
    {
        steps = BMIC_BALANCE_MAX_STEPS;
    }

    uint8_t btm_code = (uint8_t) steps;

    /* Program the balance time. */
    const uint8_t timed_setup_time[2] = {btm_code, 0U};

    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 timed_setup_time,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_TIME]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_TIME]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    /* Write the balance setup register (enable timed mode, optionally keep continuous scan). */
    bool    scan_active   = p_instance_ctrl->device_status[device_id].scan_continuous_active;
    uint8_t bal_setup_msb = BMIC_BALANCE_SETUP_MSB_INIT;
    uint8_t bal_setup_lsb = BMIC_BALANCE_SETUP_LSB_INIT;
    if (scan_active)
    {
        bal_setup_lsb |= BMIC_BALANCE_SETUP_LSB_SCAN_BIT;
    }

    const uint8_t balance_timed_setup[2] = {bal_setup_msb, bal_setup_lsb};

    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 balance_timed_setup,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_SETUP]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_SETUP]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Configures the auto-balancing feature for the specified BMIC device.
 * Implements @ref bmic_api_t::autoBalanceSetup.
 *
 * @param[in] p_ctrl         Pointer to control block.
 * @param[in] device_id      Device ID.
 * @param[in] p_balance_cfg  Pointer to auto-balance configuration structure.
 *
 * @retval FSP_SUCCESS       Auto-balance configured successfully.
 * @retval FSP_ERR_ABORTED   Command failed or NACK received.
 * @retval FSP_ERR_ASSERTION Assertion failed.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_AutoBalanceSetup (bmic_ctrl_t * const               p_ctrl,
                                    uint8_t                           device_id,
                                    const bmic_auto_balance_setup_t * p_balance_cfg)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_balance_cfg));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT(((BMIC_AUTO_BALANCE_MIN_PATTERN <= p_balance_cfg->pattern_count) &&
                (p_balance_cfg->pattern_count <= BMIC_AUTO_BALANCE_MAX_PATTERN)));
    FSP_ASSERT(((BMIC_BALANCE_TIME_STEP_S <= p_balance_cfg->balance_time) &&
                (p_balance_cfg->balance_time <= BMIC_BALANCE_MAX_TIME_S)));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Abort if the device is in sleep mode. */
    if (p_instance_ctrl->device_status[device_id].bmic_sleep)
    {
        return FSP_ERR_ABORTED;
    }

    /* Abort if a fault is detected. */
    if (bmic_fault_detected(p_instance_ctrl, device_id))
    {
        return FSP_ERR_ABORTED;
    }

    /* Inhibit any previous balancing. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_INHIBIT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response from the device */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_INHIBIT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    /* Write the auto-balance value for each cell. */
    for (uint8_t cell = 0U; cell < BMIC_AUTO_BALANCE_MAX_PATTERN; cell++)
    {
        uint16_t      values  = p_balance_cfg->balance_values[cell];
        const uint8_t data[2] =
        {
            (uint8_t) (values >> BMIC_HIGH_BYTE_SHIFT),
            (uint8_t) (values & BMIC_LOW_BYTE_MASK)
        };

        /* Select the command and offset by the cell index (0-based). */
        bmic_command_data_t cmd = bmic_balance_cmds[BMIC_BALANCE_EVENT_AUTO_BALANCE_VALUE];
        cmd.command[1] = (uint8_t) (cmd.command[1] + cell);

        /* Send command */
        err = rm_bmic_handle_command(p_instance_ctrl,
                                     device_id,
                                     p_extend->bmic_chip_select,
                                     data,
                                     BMIC_SINGLE_REGISTER,
                                     &cmd);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        err = rm_bmic_verify_response(p_instance_ctrl, &cmd);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
        {
            return FSP_ERR_ABORTED;
        }
    }

    /* Write the balance status pattern registers. */
    for (uint8_t i = 0U; i < p_balance_cfg->pattern_count; i++)
    {
        uint16_t      cell_mask = (uint16_t) (p_balance_cfg->patterns[i] & BMIC_AUTO_BALANCE_MASK_VALID);
        const uint8_t data[2]   =
        {
            (uint8_t) (cell_mask >> BMIC_HIGH_BYTE_SHIFT),
            (uint8_t) (cell_mask & BMIC_LOW_BYTE_MASK)
        };

        /* Select the command and offset by the pattern index (0-based). */
        bmic_command_data_t cmd = bmic_balance_cmds[BMIC_BALANCE_EVENT_STATUS];
        cmd.command[1] = (uint8_t) (cmd.command[1] + i);

        /* Send command */
        err = rm_bmic_handle_command(p_instance_ctrl,
                                     device_id,
                                     p_extend->bmic_chip_select,
                                     data,
                                     BMIC_SINGLE_REGISTER,
                                     &cmd);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        err = rm_bmic_verify_response(p_instance_ctrl, &cmd);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
        {
            return FSP_ERR_ABORTED;
        }
    }

    /* Calculate balance time steps (each step = 20 ms). */
    uint16_t steps = (uint16_t) ((p_balance_cfg->balance_time + BMIC_BALANCE_TIME_ADJUST) / BMIC_BALANCE_TIME_STEP_S);
    if (0U == steps)
    {
        steps = 1U;
    }

    if (BMIC_BALANCE_MAX_STEPS < steps)
    {
        steps = BMIC_BALANCE_MAX_STEPS;
    }

    uint8_t btm_code = (uint8_t) steps;

    /* Program the balance time. */
    const uint8_t time_wr[2] = {btm_code, BMIC_ZERO_BYTE};
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 time_wr,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_TIME]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_TIME]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    /* Write the balance setup register (enable auto mode, set wait time, optionally keep continuous scan). */
    uint8_t bwt_code  = (uint8_t) p_balance_cfg->balance_wait_time;
    uint8_t setup_msb = BMIC_BALANCE_SETUP_MSB_INIT;
    uint8_t setup_lsb = BMIC_AUTO_BALANCE_SETUP_LSB_INIT;

    setup_lsb |= (uint8_t) (bwt_code << BMIC_BALANCE_SETUP_SHIFT_WAIT);
    if (p_instance_ctrl->device_status[device_id].scan_continuous_active)
    {
        setup_lsb |= BMIC_BALANCE_SETUP_LSB_SCAN_BIT;
    }

    const uint8_t setup_wr[2] = {setup_msb, setup_lsb};

    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 setup_wr,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[BMIC_BALANCE_EVENT_SETUP]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[BMIC_BALANCE_EVENT_SETUP]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sends a balance control command (enable/inhibit) to the specified device and verifies the response.
 * Implements @ref bmic_api_t::balanceControlSet.
 *
 * @param[in]  p_ctrl     Pointer to the BMIC control block.
 * @param[in]  device_id  Target device ID.
 * @param[in]  mode       Balance event mode (enable or inhibit).
 *
 * @retval FSP_SUCCESS       Balance control command executed successfully.
 * @retval FSP_ERR_ABORTED   Command failed or NACK received.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_BalanceControlSet (bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_balance_event_t mode)
{
    fsp_err_t err;

#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT(((BMIC_BALANCE_EVENT_ENABLE == mode) || (BMIC_BALANCE_EVENT_INHIBIT == mode)));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Pointers are only dereferenced after the parameter checks above have passed. */
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Send the balance control command. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_balance_cmds[mode]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Validate the response CRC before trusting the acknowledgment byte. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_balance_cmds[mode]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read fault status from the BMIC device.
 * Implements @ref bmic_api_t::readFaultStatus.
 *
 * @param[in]  p_ctrl     Pointer to control block.
 * @param[in]  device_id  Device ID.
 * @param[in]  mode       Fault check mode (e.g. general, UV, OV, open-wire).
 * @param[out] p_status   Pointer to store fault status.
 *
 * @retval FSP_SUCCESS        Fault status read successfully.
 * @retval FSP_ERR_ASSERTION  Assertion failed.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT    Operation timed out.
 * @retval FSP_ERR_ABORTED    Operation was aborted.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ReadFaultStatus (bmic_ctrl_t      * p_ctrl,
                                   uint8_t            device_id,
                                   bmic_fault_event_t mode,
                                   bmic_fault_t     * p_status)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_status));
    FSP_ASSERT((BMIC_MAX_DEVICE_COUNT > device_id));
    FSP_ASSERT((BMIC_FAULT_EVENT_TOTAL > mode));

    /* Device 0 is reserved for roll-call */
    FSP_ASSERT((0U != device_id));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN); /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Read fault status from BMIC device and parse response */
    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Select the fault command based on the requested mode. */
    const bmic_command_data_t * p_cmd = &bmic_fault_cmds[mode];

    /* Send the fault-status read command. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 p_cmd);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response CRC before parsing. */
    err = rm_bmic_verify_response(p_instance_ctrl, p_cmd);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Parse the fault response and populate the status structure. */
    rm_bmic_parse_fault_response(p_instance_ctrl, mode, p_status);

    return err;
}

/*******************************************************************************************************************//**
 * Clears all fault flags on every connected BMIC device.
 * Implements @ref bmic_api_t::clearAllFaults.
 *
 * @param[in]  p_ctrl   Pointer to control block.
 *
 * @retval FSP_SUCCESS       All faults cleared successfully.
 * @retval FSP_ERR_ABORTED   Command failed or NACK received.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ClearAllFaults (bmic_ctrl_t * const p_ctrl)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Payload {0xFF, 0xFF}: write all-ones to clear every fault bit in the target register. */
    const uint8_t payload[2] = {BMIC_FAULT_CLEAR_ALL_MASK, BMIC_FAULT_CLEAR_ALL_MASK};

    /* Loop over all connected BMIC devices. */
    for (uint8_t device_id = BMIC_DEVICE_INDEX_BASE; device_id <= p_instance_ctrl->devices_connected; device_id++)
    {
        /* Fault event registers cleared in sequence. */
        const bmic_fault_event_t fault_events[] =
        {
            BMIC_FAULT_EVENT_STATUS,
            BMIC_FAULT_EVENT_OV,
            BMIC_FAULT_EVENT_UV,
            BMIC_FAULT_EVENT_OW,
            BMIC_FAULT_EVENT_OTP,
            BMIC_FAULT_EVENT_GENERAL
        };

        for (uint8_t i = 0U; i < (sizeof(fault_events) / sizeof(fault_events[0])); i++)
        {
            err = rm_bmic_handle_command(p_instance_ctrl,
                                         device_id,
                                         p_extend->bmic_chip_select,
                                         payload,
                                         BMIC_SINGLE_REGISTER,
                                         &bmic_fault_cmds[fault_events[i]]);
            if (FSP_SUCCESS != err)
            {
                return FSP_ERR_ABORTED;
            }

            /* Validate the response CRC before trusting the acknowledgment byte. */
            err = rm_bmic_verify_response(p_instance_ctrl, &bmic_fault_cmds[fault_events[i]]);
            FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

            if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
            {
                return FSP_ERR_ABORTED;
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Initiates a measurement command for the specified parameter.
 * Implements @ref bmic_api_t::measure.
 *
 * @param[in] p_ctrl    Pointer to the BMIC control block.
 * @param[in] device_id Target device ID.
 * @param[in] mode      Measurement event mode.
 *
 * @retval FSP_SUCCESS       Operation completed successfully.
 * @retval FSP_ERR_ABORTED   Command failed or NACK received.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_Measure (bmic_ctrl_t * p_ctrl, uint8_t device_id, bmic_measure_event_t mode)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((BMIC_MAX_DEVICE_COUNT > device_id));
    FSP_ASSERT((BMIC_MEASURE_EVENT_TOTAL > mode));

    /* Device 0 is reserved for roll-call */
    FSP_ASSERT((0U != device_id));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    bmic_command_data_t         measure_command = bmic_scan_cmds[BMIC_MEASURE_EVENT];
    measure_command.command[BMIC_MEASURE_CMD_INDEX] = (uint8_t) mode;
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &measure_command);

    return err;
}

/*******************************************************************************************************************//**
 * Controls the power mode of the BMIC device(s) (wakeup, sleep, reset, etc.).
 * Implements @ref bmic_api_t::powerModeControl.
 *
 * @param[in] p_ctrl    Pointer to the BMIC control block.
 * @param[in] device_id Target device ID (or all devices, depending on mode).
 * @param[in] mode      Power control event (wakeup, sleep, hard/soft reset, etc.).
 *
 * @retval FSP_SUCCESS              Operation completed successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid mode argument.
 * @retval FSP_ERR_ABORTED          Command failed or NACK received.
 * @retval FSP_ERR_ASSERTION        Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT          Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_PowerModeControl (bmic_ctrl_t * const p_ctrl, uint8_t device_id, bmic_power_control_event_t mode)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT(((device_id < BMIC_MAX_DEVICE_COUNT) || (BMIC_ALL_DEVICE == device_id)));
    FSP_ASSERT((mode < BMIC_POWER_CONTROL_EVENT_TOTAL));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Look up the command template for this power control mode. */
    const bmic_command_data_t * p_cmd = &bmic_power_control_cmds[mode];

    uint8_t address    = 0U;
    bool    expect_ack = false;

    /* Select the target address and whether an acknowledgment is expected. */
    switch (mode)
    {
        case BMIC_POWER_CONTROL_EVENT_WAKEUP:
        case BMIC_POWER_CONTROL_EVENT_SLEEP:
        {
            /* Broadcast to all devices; acknowledgment required. */
            address    = BMIC_ALL_DEVICE;
            expect_ack = true;
            break;
        }

        case BMIC_POWER_CONTROL_EVENT_HARD_RESET:
        {
            /* HReset resets the devices and returns no ACK frame (dummy_data_len == 0). */
            address    = BMIC_ALL_DEVICE;
            expect_ack = false;
            break;
        }

        case BMIC_POWER_CONTROL_EVENT_HRESET_WAKE_PRE:
        {
            /* Send to the master address only; no acknowledgment. */
            address    = BMIC_MASTER_ADDRESS;
            expect_ack = false;
            break;
        }

        case BMIC_POWER_CONTROL_EVENT_SOFT_RESET:
        {
            /* Target a single device; no acknowledgment expected. */
            address    = device_id;
            expect_ack = false;
            break;
        }

        default:
        {
            /* Invalid mode argument. */
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    /* Reject invalid modes before any command is sent. */
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Send the power control command. */
    err =
        rm_bmic_handle_command(p_instance_ctrl, address, p_extend->bmic_chip_select, NULL, BMIC_SINGLE_REGISTER, p_cmd);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response CRC. */
    err = rm_bmic_verify_response(p_instance_ctrl, p_cmd);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* If an acknowledgment is required, check the response frame. */
    if (expect_ack && (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX]))
    {
        return FSP_ERR_ABORTED;
    }

    /* After a soft reset, perform a roll-call to update the device count. */
    if (BMIC_POWER_CONTROL_EVENT_SOFT_RESET == mode)
    {
        /* Best-effort settle delay; the roll-call below verifies the device state. */
        (void) rm_bmic_delay_us(p_instance_ctrl, BMIC_SCAN_TIME_DEFAULT_US);

        err = rm_bmic_start_com(p_instance_ctrl);
        if ((FSP_SUCCESS != err) || (p_extend->total_devices != p_instance_ctrl->devices_connected))
        {
            return FSP_ERR_ABORTED;
        }
    }

    /* Update the internal sleep flag. */
    bool set_sleep = (BMIC_POWER_CONTROL_EVENT_SLEEP == mode);

    if (BMIC_ALL_DEVICE == address)
    {
        for (uint8_t i = BMIC_DEVICE_INDEX_BASE; i <= p_instance_ctrl->devices_connected; i++)
        {
            p_instance_ctrl->device_status[i].bmic_sleep = set_sleep;
        }
    }
    else if (BMIC_MAX_DEVICE_COUNT > device_id)
    {
        p_instance_ctrl->device_status[device_id].bmic_sleep = set_sleep;
    }
    else
    {
        /* device_id out of range for a non-broadcast event: nothing to update. */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads cell and pack voltages from the specified BMIC device.
 * Implements @ref bmic_api_t::readVoltages.
 *
 * @param[in]  p_ctrl    Pointer to the BMIC control block.
 * @param[in]  device_id Device ID to read voltages from.
 * @param[out] p_data    Pointer to structure to store voltage data.
 *
 * @retval FSP_SUCCESS       Voltages read successfully.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 * @retval FSP_ERR_ABORTED   Operation was aborted (no valid data frame returned).
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ReadVoltages (bmic_ctrl_t * const p_ctrl, uint8_t device_id, bmic_voltages_data_t * p_data)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_data));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Send the read-voltages command. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_scan_cmds[BMIC_SCAN_EVENT_READ_VOLTAGE]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response CRC before parsing. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_scan_cmds[BMIC_SCAN_EVENT_READ_VOLTAGE]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* A voltage read returns a data frame, not an ACK frame. An ACK byte here means no data was returned. */
    if (BMIC_ACK == p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    rm_bmic_convert_voltages(p_instance_ctrl, p_data);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads temperature and auxiliary voltages from the specified BMIC device.
 * Implements @ref bmic_api_t::readTemperatures.
 *
 * @param[in]  p_ctrl       Pointer to the BMIC control block.
 * @param[in]  device_id    Device ID to read temperatures from.
 * @param[out] p_temp_data  Pointer to structure to store temperature and voltage data.
 *
 * @retval FSP_SUCCESS       Temperatures read successfully.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 * @retval FSP_ERR_ABORTED   Operation was aborted (no valid data frame returned).
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ReadTempAndAuxVol (bmic_ctrl_t * const        p_ctrl,
                                     uint8_t                    device_id,
                                     bmic_temp_voltage_data_t * p_temp_data)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((BMIC_MAX_DEVICE_COUNT > device_id));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((NULL != p_temp_data));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Send the read temperature/auxiliary-voltage command. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_scan_cmds[BMIC_SCAN_EVENT_READ_TEMP]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response CRC before parsing. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_scan_cmds[BMIC_SCAN_EVENT_READ_TEMP]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* A temperature read returns a data frame, not an ACK frame. An ACK byte here means no data was returned. */
    if (BMIC_ACK == p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    rm_bmic_convert_temp(p_instance_ctrl, p_temp_data);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Writes a single BMIC register.
 * Implements @ref bmic_api_t::writeRegister.
 *
 * @param[in]  p_ctrl       Pointer to BMIC control block.
 * @param[in]  device_id    Target device ID.
 * @param[in]  reg_address  Target register address.
 * @param[in]  p_data       Pointer to the 2-byte data to write.
 *
 * @retval FSP_SUCCESS       Register write successful.
 * @retval FSP_ERR_ABORTED   Command failed or ACK not received.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_WriteRegister (bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint8_t reg_address, uint8_t * p_data) /* PRQA S 3673 # Advisory R-8.13 */
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((NULL != p_data));
    FSP_ASSERT((0U != reg_address));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Build the write command. */
    bmic_command_data_t write_command = {0};
    write_command.command_len    = BMIC_WRITE_CMD_LEN;
    write_command.dummy_data_len = BMIC_WRITE_DUMMY_LEN;
    write_command.command[0]     = BMIC_WRITE_OPCODE;
    write_command.command[1]     = reg_address;
    write_command.command[2]     = BMIC_WRITE_MODE_CODE;
    write_command.command[3]     = 0x00U;
    write_command.command[4]     = 0x00U;

    /* Send the command with the 2-byte payload. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 p_data,
                                 BMIC_SINGLE_REGISTER,
                                 &write_command);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Validate the response CRC before trusting the acknowledgment byte. */
    err = rm_bmic_verify_response(p_instance_ctrl, &write_command);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Reads a BMIC register (2 bytes).
 * Implements @ref bmic_api_t::readRegister.
 *
 * @param[in]  p_ctrl       Pointer to BMIC control block.
 * @param[in]  device_id    Target device ID.
 * @param[in]  reg_address  Register address to read.
 * @param[out] p_data       Pointer to a 2-byte buffer for the received data.
 *
 * @retval FSP_SUCCESS       Register read successful.
 * @retval FSP_ERR_ABORTED   Command failed or response invalid.
 * @retval FSP_ERR_ASSERTION Invalid input parameter.
 * @retval FSP_ERR_NOT_OPEN  Module is not open.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 **********************************************************************************************************************/
fsp_err_t RM_BMIC_ReadRegister (bmic_ctrl_t * const p_ctrl, uint8_t device_id, uint8_t reg_address, uint8_t * p_data)
{
#if BMIC_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_ctrl));
    FSP_ASSERT((device_id < BMIC_MAX_DEVICE_COUNT));
    FSP_ASSERT((NULL != p_data));
    FSP_ASSERT((0U != device_id));
    FSP_ASSERT((0U != reg_address));
    FSP_ERROR_RETURN((BMIC_OPEN == ((bmic_instance_ctrl_t *) p_ctrl)->open), FSP_ERR_NOT_OPEN);                   /* PRQA S 0316 # Advisory R-11.5 */
#endif

    fsp_err_t                   err             = FSP_SUCCESS;
    bmic_instance_ctrl_t      * p_instance_ctrl = (bmic_instance_ctrl_t *) p_ctrl;                                /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend        = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Build the read command. */
    bmic_command_data_t read_command = {0};
    read_command.command_len    = BMIC_READ_CMD_LEN;
    read_command.dummy_data_len = BMIC_READ_DUMMY_LEN;
    read_command.command[0]     = BMIC_READ_OPCODE;
    read_command.command[1]     = reg_address;
    read_command.command[2]     = BMIC_READ_MODE_CODE;
    read_command.command[3]     = BMIC_READ_FILLER;
    read_command.command[4]     = BMIC_READ_FILLER;

    /* Send the read command. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &read_command);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response CRC before extracting data. */
    err = rm_bmic_verify_response(p_instance_ctrl, &read_command);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Extract the 2-byte register value. */
    p_data[0] = (uint8_t) p_instance_ctrl->rec_data[BMIC_RESP_DATA_INDEX_MSB];
    p_data[1] = (uint8_t) p_instance_ctrl->rec_data[BMIC_RESP_DATA_INDEX_LSB];

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup BMIC)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * SPI transfer-complete callback. Marks the transfer as complete in the control block.
 *
 * @param[in]  p_args   Pointer to the SPI callback arguments (control block via p_context).
 **********************************************************************************************************************/
void rm_bmic_spi_callback (spi_callback_args_t * p_args)                        /* PRQA S 3673 # Advisory R-8.13 */
{
    bmic_instance_ctrl_t * p_ctrl = (bmic_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */

    if (SPI_EVENT_TRANSFER_COMPLETE == p_args->event)
    {
        p_ctrl->data_transfer_count = BMIC_TRANSFER_COMPLETE;
    }
}

/*******************************************************************************************************************//**
 * External interrupt (ICU) callback. Sets the data-ready status when the configured channel fires.
 *
 * @param[in]  p_args   Pointer to the external IRQ callback arguments (control block via p_context).
 **********************************************************************************************************************/
void rm_bmic_icu_callback (external_irq_callback_args_t * p_args)                                 /* PRQA S 3673 # Advisory R-8.13 */
{
    bmic_instance_ctrl_t      * p_ctrl   = (bmic_instance_ctrl_t *) p_args->p_context;            /* PRQA S 0316 # Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (p_args->channel == p_extend->icu_instance_control->p_cfg->channel)
    {
        p_ctrl->data_ready_status = BMIC_DATAREADY;
    }
}

/*******************************************************************************************************************//**
 * Timer callback. Marks the delay as elapsed and stops the timer on a cycle-end event.
 *
 * @param[in]  p_args   Pointer to the timer callback arguments (control block via p_context).
 **********************************************************************************************************************/
void rm_bmic_timer_callback (timer_callback_args_t * p_args)                                      /* PRQA S 3673 # Advisory R-8.13 */
{
    bmic_instance_ctrl_t      * p_ctrl   = (bmic_instance_ctrl_t *) p_args->p_context;            /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (TIMER_EVENT_CYCLE_END == p_args->event)
    {
        p_ctrl->timer_elapsed = BMIC_DATAREADY;
        p_extend->timer_instance_control->p_api->stop(p_extend->timer_instance_control->p_ctrl);
    }
}

/* PRQA S 1505 -- */

/*******************************************************************************************************************//**
 * Closes every peripheral instance opened by RM_BMIC_Open.
 *
 * @param[in]  p_extend  Pointer to the BMIC extended configuration.
 **********************************************************************************************************************/
static void rm_bmic_close_all (bmic_extended_cfg_t const * p_extend)
{
    p_extend->timer_instance_control->p_api->close(p_extend->timer_instance_control->p_ctrl);
    p_extend->icu_instance_control->p_api->close(p_extend->icu_instance_control->p_ctrl);
    p_extend->crc16_instance_control->p_api->close(p_extend->crc16_instance_control->p_ctrl);
    p_extend->spi_instance_control->p_api->close(p_extend->spi_instance_control->p_ctrl);
}

/*******************************************************************************************************************//**
 * Builds a command packet, computes the CRC16 checksums, and performs the SPI operation.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  device_id        Target device ID (inserted into the command header).
 * @param[in]  chip_select      Chip-select identifier passed to the SPI operation.
 * @param[in]  p_data           Optional payload pointer (may be NULL for header-only commands).
 * @param[in]  data_len         Payload length (only BMIC_SINGLE_REGISTER is supported).
 * @param[in]  command          Command descriptor (header bytes and lengths).
 *
 * @retval FSP_SUCCESS     Communication successful.
 * @retval FSP_ERR_ABORTED Unsupported data length or command too large.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_handle_command (bmic_instance_ctrl_t * const p_instance_ctrl,
                                         uint8_t                      device_id,
                                         uint32_t                     chip_select,
                                         const uint8_t              * p_data,
                                         uint8_t                      data_len,
                                         const bmic_command_data_t  * command)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Initialize local send buffer */
    uint8_t send_buffer[BMIC_CMD_BUFFER_SIZE] = {0};
    uint8_t header_len = BMIC_CMD_HEADER_LEN;

    const bmic_command_data_t * cmd_data = command;
    uint32_t command_len                 = cmd_data->command_len;

    /* Guard against a command length that would overflow the send buffer. */
    if (BMIC_CMD_BUFFER_SIZE < command_len)
    {
        return FSP_ERR_ABORTED;
    }

    /* Copy the command header. */
    (void) memcpy(send_buffer, cmd_data->command, header_len);

    /* Insert the device ID (bits 2-6 of the first byte). */
    send_buffer[0] |= (uint8_t) ((device_id & BMIC_CMD_ID_MASK) << BMIC_CMD_ID_SHIFT);

    /* Copy the payload only when the command carries one and a valid pointer was supplied. */
    if ((command_len > BMIC_CMD_HEADER_LEN) && (NULL != p_data))
    {
        (void) memcpy(&send_buffer[header_len], p_data, data_len);
    }

    /* Only single-register commands are supported. */
    if (BMIC_SINGLE_REGISTER == data_len)
    {
        if (BMIC_CMD_HEADER_LEN < command_len)
        {
            /* CRC16 over the header. */
            uint16_t crc16_header = rm_bmic_crc16_calculate(p_instance_ctrl, send_buffer, (command_len - 6U));
            send_buffer[BMIC_CRC_HEADER_MSB_INDEX] =
                (uint8_t) ((crc16_header >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
            send_buffer[BMIC_CRC_HEADER_LSB_INDEX] = (uint8_t) (crc16_header & BMIC_LOW_BYTE_MASK);

            /* CRC16 over the payload. */
            uint16_t crc16_data =
                rm_bmic_crc16_calculate(p_instance_ctrl, &send_buffer[BMIC_CMD_HEADER_LEN], data_len);
            send_buffer[BMIC_CRC_DATA_MSB_INDEX] =
                (uint8_t) ((crc16_data >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
            send_buffer[BMIC_CRC_DATA_LSB_INDEX] = (uint8_t) (crc16_data & BMIC_LOW_BYTE_MASK);
        }
        else
        {
            /* CRC16 over the header only. */
            uint16_t crc16_header = rm_bmic_crc16_calculate(p_instance_ctrl, send_buffer, (command_len - 2U));
            send_buffer[BMIC_CRC_HEADER_MSB_INDEX] =
                (uint8_t) ((crc16_header >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
            send_buffer[BMIC_CRC_HEADER_LSB_INDEX] = (uint8_t) (crc16_header & BMIC_LOW_BYTE_MASK);
        }
    }
    else
    {

        /* Unsupported data length. */
        return FSP_ERR_ABORTED;
    }

    /* Perform the SPI transfer. */
    err = rm_bmic_perform_operation(p_instance_ctrl, send_buffer, chip_select, cmd_data);

    return err;
}

/*******************************************************************************************************************//**
 * Performs the SPI operation for a BMIC command, including the optional dummy (read) transfer.
 *
 * Sends the command, waits for completion, and (when a response is expected) waits for the data-ready interrupt
 * before clocking out the dummy bytes to read the response into rec_data.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  p_data           Command bytes to transmit.
 * @param[in]  chip_select      Chip-select identifier (currently unused by the SPI driver call).
 * @param[in]  command_data     Command descriptor (command and dummy lengths).
 *
 * @retval FSP_SUCCESS     Operation completed successfully.
 * @retval FSP_ERR_ABORTED Command too large for the transmit buffer.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_perform_operation (bmic_instance_ctrl_t * const p_instance_ctrl,
                                            uint8_t                    * p_data, /* PRQA S 3673 # Advisory R-8.13 */
                                            uint32_t                     chip_select,
                                            const bmic_command_data_t  * command_data)
{
    fsp_err_t err = FSP_SUCCESS;

    FSP_PARAMETER_NOT_USED(chip_select);

    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t transmit_buff[BMIC_TX_BUFFER_SIZE] = {0};
    uint8_t dummy_send[BMIC_DUMMY_BUFFER_SIZE] = {0};

    /* The device only requires dummy clocks; the first command-length bytes carry the dummy pattern. */
    for (uint32_t i = 0U; i < BMIC_COMMAND_LENGTH; i++)
    {
        dummy_send[i] = BMIC_DUMMY_DATA;
    }

    /* Extract command and dummy lengths */
    uint32_t command_len = command_data->command_len;
    uint32_t dummy_len   = command_data->dummy_data_len;

    /* Guard against overrunning the local transmit buffer. */
    if (BMIC_TX_BUFFER_SIZE < command_len)
    {
        return FSP_ERR_ABORTED;
    }

    /* Reset the completion flags before starting. */
    p_instance_ctrl->data_ready_status   = 0U;
    p_instance_ctrl->data_transfer_count = 0U;

    /* Copy the command into the transmit buffer. */
    for (uint32_t i = 0U; i < command_len; i++)
    {
        transmit_buff[i] = p_data[i];
    }

    /* Enable the data-ready interrupt. */
    err = p_extend->icu_instance_control->p_api->enable(p_extend->icu_instance_control->p_ctrl);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Transmit the command. */
    err = p_extend->spi_instance_control->p_api->write(p_extend->spi_instance_control->p_ctrl,
                                                       transmit_buff,
                                                       command_len,
                                                       SPI_BIT_WIDTH_8_BITS);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Wait for the command transfer to complete. */
    err = rm_bmic_wait_transfer(p_instance_ctrl, BMIC_TRANSFER_COMPLETE, BMIC_TIMEOUT);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    p_instance_ctrl->data_transfer_count = 0U;

    /* Handle the dummy (read) transfer when a response is expected. */
    if (0U < dummy_len)
    {
        volatile uint32_t timeout = BMIC_TIMEOUT_COUNT_INIT;

        /* Poll until the device signals data ready, or time out. */
        while (timeout > 0U)
        {
            if (BMIC_DATAREADY == p_instance_ctrl->data_ready_status)
            {
                break;
            }

            NOP();                     /* PRQA S 3469 # Advisory D-4.9 */
            timeout--;                 /* PRQA S 3387 # Advisory R-13.3 */
        }

        if (0U == timeout)
        {
            volatile uint32_t grace = BMIC_TIMEOUT_COUNT_INIT;
            while ((grace > 0U) && (BMIC_DATAREADY != p_instance_ctrl->data_ready_status))
            {
                NOP();                 /* PRQA S 3469 # Advisory D-4.9 */
                grace--;               /* PRQA S 3387 # Advisory R-13.3 */
            }

            if (BMIC_DATAREADY == p_instance_ctrl->data_ready_status)
            {
                /* Clock out and discard the late frame rec_data is not consumed on the timeout path. */
                fsp_err_t drain_err = p_extend->spi_instance_control->p_api->writeRead(
                    p_extend->spi_instance_control->p_ctrl,
                    dummy_send,
                    p_instance_ctrl->rec_data,
                    dummy_len,
                    SPI_BIT_WIDTH_8_BITS);
                if (FSP_SUCCESS == drain_err)
                {
                    (void) rm_bmic_wait_transfer(p_instance_ctrl, BMIC_TRANSFER_COMPLETE, BMIC_TIMEOUT);
                }

                p_instance_ctrl->data_ready_status = 0U;
            }

            /* Disable the interrupt before returning on timeout. */
            (void) p_extend->icu_instance_control->p_api->disable(p_extend->icu_instance_control->p_ctrl);

            return FSP_ERR_TIMEOUT;
        }

        /* Clock out the dummy bytes to read the response. */
        err = p_extend->spi_instance_control->p_api->writeRead(p_extend->spi_instance_control->p_ctrl,
                                                               dummy_send,
                                                               p_instance_ctrl->rec_data,
                                                               dummy_len,
                                                               SPI_BIT_WIDTH_8_BITS);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Wait for the read transfer to complete. */
        err = rm_bmic_wait_transfer(p_instance_ctrl, BMIC_TRANSFER_COMPLETE, BMIC_TIMEOUT);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        p_instance_ctrl->data_ready_status   = 0U;
        p_instance_ctrl->data_transfer_count = 0U;
    }

    /* Ensure the data-ready interrupt is disabled after the operation. */
    err = p_extend->icu_instance_control->p_api->disable(p_extend->icu_instance_control->p_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * Waits for the SPI transfer count to reach the expected value, or times out.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  expected_count   Transfer count value that indicates completion.
 * @param[in]  timeout          Loop iteration budget before returning a timeout.
 *
 * @retval FSP_SUCCESS     Transfer completed successfully.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_wait_transfer (bmic_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                        uint32_t                     expected_count,
                                        uint32_t                     timeout)
{
    volatile uint32_t timeout_count = timeout;

    /* Poll the transfer count until it matches the expected value or the timeout expires. */
    while (timeout_count > 0U)
    {
        if (expected_count == p_instance_ctrl->data_transfer_count)
        {
            break;
        }

        /* No operation (NOP) to prevent compiler optimization and allow polling */
        NOP();                         /* PRQA S 3469 # Advisory D-4.9 */

        /* Decrement the timeout counter */
        timeout_count--;               /* PRQA S 3387 # Advisory R-13.3 */
    }

    /* If timeout reached zero, return timeout error */
    if (0U == timeout_count)
    {
        return FSP_ERR_TIMEOUT;
    }

    /* Transfer completed successfully */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Calculates the CRC16 checksum for the given data using the configured CRC peripheral instance.
 *
 * The CRC peripheral is opened once in RM_BMIC_Open and closed once in RM_BMIC_Close; this helper must NOT close it,
 * because it is invoked repeatedly for every command header, payload, and response verification.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  crc_data_input   Pointer to the input data buffer.
 * @param[in]  length           Number of bytes to process.
 *
 * @return     The 16-bit CRC result (0 if the underlying calculate call fails).
 **********************************************************************************************************************/
static uint16_t rm_bmic_crc16_calculate (bmic_instance_ctrl_t * const p_instance_ctrl,                     /* PRQA S 3673 # Advisory R-8.13 */
                                         uint8_t                    * crc_data_input,                      /* PRQA S 3673 # Advisory R-8.13 */
                                         uint32_t                     length)
{
    /* Get extended configuration pointer */
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* CRC input structure */
    crc_input_t crc_input_init;

    /* Variable to store CRC result */
    uint64_t crc_result = 0U;

    /* Set up CRC input buffer and length */
    crc_input_init.p_input_buffer = crc_data_input;
    crc_input_init.num_bytes      = length;

    /* Calculate the CRC16 using the configured CRC instance. */
    fsp_err_t err = p_extend->crc16_instance_control->p_api->calculate(p_extend->crc16_instance_control->p_ctrl,
                                                                       &crc_input_init,
                                                                       &crc_result);
    if (FSP_SUCCESS != err)
    {
        return 0U;
    }

    return (uint16_t) (crc_result & 0xFFFFU);
}

/*******************************************************************************************************************//**
 * Converts the raw voltage response from the BMIC into cell and pack voltages.
 *
 * The response contains 14 cell voltages (2 bytes each) followed by the pack voltage (2 bytes). For every 16-bit
 * field the first response byte is the high byte and the second is the low byte. Each raw value is scaled by the
 * appropriate constant to produce the final voltage.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[out] p_voltage_data   Pointer to the structure that receives the converted voltages.
 **********************************************************************************************************************/
static void rm_bmic_convert_voltages (bmic_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                      bmic_voltages_data_t       * p_voltage_data)
{
    uint8_t recbuff[BMIC_VOLTAGE_RESPONSE_LENGTH];

    /* Copy only the temperature/aux payload region. */
    for (uint8_t i = 0U; i < BMIC_VOLTAGE_RESPONSE_LENGTH; i++)
    {
        recbuff[i] = (uint8_t) p_instance_ctrl->rec_data[BMIC_VOLTAGE_RESPONSE_OFFSET + i];
    }

    /* Convert each cell voltage (high byte first, then low byte). */
    for (uint8_t i = 0U; i < BMIC_VOLTAGE_CELL_COUNT; i++)
    {
        uint8_t byte_hi = recbuff[(BMIC_VOLTAGE_BYTES_PER_CELL * i)];
        uint8_t byte_lo = recbuff[(BMIC_VOLTAGE_BYTES_PER_CELL * i) + 1U];

        /* Cell voltage register is 16-bit 2's complement; interpret as signed before scaling. */
        uint16_t raw_u16 = (uint16_t) (((uint16_t) byte_hi << BMIC_HIGH_BYTE_SHIFT) | (uint16_t) byte_lo);
        int16_t  raw     = (int16_t) raw_u16;

        p_voltage_data->cell_voltages[i] = (float) raw * BMIC_CELL_VOLTAGE_SCALE; /* PRQA S 5209 # Advisory D-4.6 */
    }

    /* The pack voltage occupies the final two bytes of the response. */
    uint8_t  pack_hi  = recbuff[BMIC_VOLTAGE_PACK_INDEX_MSB];
    uint8_t  pack_lo  = recbuff[BMIC_VOLTAGE_PACK_INDEX_LSB];
    uint16_t raw_pack = (uint16_t) (((uint16_t) pack_hi << BMIC_HIGH_BYTE_SHIFT) | (uint16_t) pack_lo);

    /* Scale to get pack voltage */
    p_voltage_data->pack_voltage = (float) raw_pack * BMIC_PACK_VOLTAGE_SCALE;                                          /* PRQA S 5209 # Advisory D-4.6 */
}

/*******************************************************************************************************************//**
 * Converts the raw temperature/voltage response from the BMIC into meaningful values.
 *
 * Extracts the internal temperature, four external voltages, two GPIO voltages, and the reference voltage, then
 * scales each value using the ADC scaling constants.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[out] p_temp_data      Pointer to the structure that receives the converted values.
 **********************************************************************************************************************/
static void rm_bmic_convert_temp (bmic_instance_ctrl_t * const p_instance_ctrl, bmic_temp_voltage_data_t * p_temp_data) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint8_t  rec[BMIC_TEMP_RESPONSE_LENGTH];
    uint16_t raw;

    /* Copy only the temperature/aux payload region (indices actually consumed below). */
    for (uint8_t i = 0U; i < BMIC_TEMP_RESPONSE_LENGTH; i++)
    {
        rec[i] = (uint8_t) p_instance_ctrl->rec_data[BMIC_TEMP_RESPONSE_OFFSET + i];
    }

    /* Internal temperature. */
    raw =
        (uint16_t) (((uint16_t) rec[BMIC_TEMP_INTERNAL_INDEX] << BMIC_HIGH_BYTE_SHIFT) |
                    rec[BMIC_TEMP_INTERNAL_INDEX + 1U]);
    p_temp_data->internal_temp_c = ((float) raw / BMIC_TEMP_INTERNAL_SCALE_DIV) - BMIC_TEMP_INTERNAL_OFFSET_C; /* PRQA S 5209 # Advisory D-4.6 */

    /* External voltage 0. */
    raw = (uint16_t) (((uint16_t) rec[BMIC_VOLT_EXT0_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_VOLT_EXT0_INDEX + 1U]);
    p_temp_data->ext_voltages_mv[0] = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_EXT_DIV;         /* PRQA S 5209 # Advisory D-4.6 */

    /* External voltage 1. */
    raw = (uint16_t) (((uint16_t) rec[BMIC_VOLT_EXT1_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_VOLT_EXT1_INDEX + 1U]);
    p_temp_data->ext_voltages_mv[1] = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_EXT_DIV;         /* PRQA S 5209 # Advisory D-4.6 */

    /* External voltage 2. */
    raw = (uint16_t) (((uint16_t) rec[BMIC_VOLT_EXT2_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_VOLT_EXT2_INDEX + 1U]);
    p_temp_data->ext_voltages_mv[2] = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_EXT_DIV;         /* PRQA S 5209 # Advisory D-4.6 */

    /* External voltage 3. */
    raw = (uint16_t) (((uint16_t) rec[BMIC_VOLT_EXT3_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_VOLT_EXT3_INDEX + 1U]);
    p_temp_data->ext_voltages_mv[3] = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_EXT_DIV;         /* PRQA S 5209 # Advisory D-4.6 */

    /* GPIO voltage 0. */
    raw =
        (uint16_t) (((uint16_t) rec[BMIC_GPIO_VOLT0_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_GPIO_VOLT0_INDEX + 1U]);
    p_temp_data->gpio_voltages_mv[0] = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_EXT_DIV; /* PRQA S 5209 # Advisory D-4.6 */

    /* GPIO voltage 1. */
    raw =
        (uint16_t) (((uint16_t) rec[BMIC_GPIO_VOLT1_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_GPIO_VOLT1_INDEX + 1U]);
    p_temp_data->gpio_voltages_mv[1] = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_EXT_DIV; /* PRQA S 5209 # Advisory D-4.6 */

    /* Reference voltage. */
    raw = (uint16_t) (((uint16_t) rec[BMIC_VREF_INDEX] << BMIC_HIGH_BYTE_SHIFT) | rec[BMIC_VREF_INDEX + 1U]);
    p_temp_data->vref_mv = ((float) raw * BMIC_VOLTAGE_EXT_SCALE_V) / BMIC_VOLTAGE_VREF_DIV;            /* PRQA S 5209 # Advisory D-4.6 */
}

/*******************************************************************************************************************//**
 * Reads the scan counter value from the specified BMIC device.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  device_id        Target device ID.
 * @param[out] scan_value       Pointer that receives the scan counter value.
 *
 * @retval FSP_SUCCESS     Scan counter read successfully.
 * @retval FSP_ERR_ABORTED Command failed or response invalid.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_read_scan_counter (bmic_instance_ctrl_t * p_instance_ctrl,
                                            uint8_t                device_id,
                                            uint8_t              * scan_value)
{
    fsp_err_t err = FSP_SUCCESS;
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Send the scan-counter read command. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_scan_cmds[BMIC_SCAN_EVENT_COUNT]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the response and extract the scan counter value. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_scan_cmds[BMIC_SCAN_EVENT_COUNT]);
    if (FSP_SUCCESS == err)
    {
        /* If command succeeded, extract scan counter value from response buffer */
        *scan_value = (uint8_t) p_instance_ctrl->rec_data[BMIC_SCAN_COUNTER_RESP_INDEX];
    }

    /* Return the result of the operation */
    return err;
}

/*******************************************************************************************************************//**
 * Converts a timeout value and unit into the corresponding watchdog code.
 *
 * Handles the low range (1..63 s), the mid range (2 or 4 min), and the high range (multiples of 8 min up to 1520).
 *
 * @param[in]  value           Timeout duration in the given unit.
 * @param[in]  unit            Time unit (seconds or minutes).
 * @param[out] p_wdt_code_out  Pointer that receives the watchdog code.
 *
 * @retval FSP_SUCCESS              Conversion successful.
 * @retval FSP_ERR_INVALID_ARGUMENT Value outside the allowed range for the unit.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_convert_secmin_to_wdt (uint32_t value, bmic_time_unit_t unit, uint8_t * p_wdt_code_out)
{
    if (BMIC_TIME_UNITS_SECONDS == unit)
    {
        /* Disable watchdog: code 0 (the disable password is checked by the API layer). */
        if (0U == value)
        {
            *p_wdt_code_out = 0U;

            return FSP_SUCCESS;
        }

        /* Low range: direct mapping 1..63 seconds. */
        if ((BMIC_WDT_SEC_MIN <= value) && (BMIC_WDT_SEC_MAX >= value))
        {
            *p_wdt_code_out = (uint8_t) value;

            return FSP_SUCCESS;
        }

        /* Mid range expressed in seconds: 120 s (2 min) and 240 s (4 min). */
        if (BMIC_TIMEOUT_120_SEC == value)
        {
            *p_wdt_code_out = BMIC_WDT_CODE_2MIN;

            return FSP_SUCCESS;
        }

        if (BMIC_TIMEOUT_240_SEC == value)
        {
            *p_wdt_code_out = BMIC_WDT_CODE_4MIN;

            return FSP_SUCCESS;
        }

        /* High range in seconds: multiples of 480 s (8 min) up to 91200 s (1520 min). */
        if ((0U == (value % BMIC_TIMEOUT_STEP_SEC)) &&
            (BMIC_TIMEOUT_MIN_MINUTES <= (value / 60U)) &&
            (BMIC_TIMEOUT_MAX_MINUTES >= (value / 60U)))
        {
            uint32_t minutes = value / 60U;
            *p_wdt_code_out = (uint8_t) (BMIC_WDT_CODE_HIGH_BASE +
                                         ((minutes / BMIC_WDT_MIN_HIGH_RANGE) - 1U));

            return FSP_SUCCESS;
        }
    }
    else                               /* BMIC_TIME_UNITS_MINUTES */
    {
        /* Mid range: 2 or 4 minutes. */
        if (BMIC_WDT_MIN_2 == value)
        {
            *p_wdt_code_out = BMIC_WDT_CODE_2MIN;

            return FSP_SUCCESS;
        }

        if (BMIC_WDT_MIN_4 == value)
        {
            *p_wdt_code_out = BMIC_WDT_CODE_4MIN;

            return FSP_SUCCESS;
        }

        /* High range: multiples of 8, up to 1520 minutes. */
        if ((BMIC_WDT_MIN_HIGH_RANGE <= value) &&
            (BMIC_WDT_MIN_MAX_RANGE >= value) &&
            (0U == (value % BMIC_WDT_MIN_HIGH_RANGE)))
        {
            *p_wdt_code_out = (uint8_t) (BMIC_WDT_CODE_HIGH_BASE + ((value / BMIC_WDT_MIN_HIGH_RANGE) - 1U));

            return FSP_SUCCESS;
        }
    }

    /* Value outside the allowed range. */
    return FSP_ERR_INVALID_ARGUMENT;
}

/*******************************************************************************************************************//**
 * Starts communication with the BMIC chain by issuing a roll-call and recording the connected device count.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 *
 * @retval FSP_SUCCESS     Roll-call completed and device count stored.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 * @retval FSP_ERR_ABORTED Command failed or response did not match the expected echo.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_start_com (bmic_instance_ctrl_t * p_instance_ctrl)
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Issue the roll-call command to detect connected devices. */
    fsp_err_t err = rm_bmic_handle_command(p_instance_ctrl,
                                           BMIC_ROLLCALL_ADDRESS,
                                           p_extend->bmic_chip_select,
                                           NULL,
                                           BMIC_SINGLE_REGISTER,
                                           &bmic_setup_cmds[BMIC_SETUP_EVENT_ROLLCALL]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Verify the roll-call response. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_setup_cmds[BMIC_SETUP_EVENT_ROLLCALL]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Check the response against the expected roll-call echo. */
    if (bmic_setup_cmds[BMIC_SETUP_EVENT_ROLLCALL].command[1] ==
        p_instance_ctrl->rec_data[BMIC_ROLLCALL_ECHO_INDEX])
    {
        /* Extract the number of connected devices (bits [7:2] of the count byte). */
        p_instance_ctrl->devices_connected =
            (uint8_t) (((uint8_t) p_instance_ctrl->rec_data[BMIC_ROLLCALL_COUNT_INDEX] >> BMIC_ROLLCALL_COUNT_SHIFT) &
                       BMIC_ROLLCALL_COUNT_MASK);

        /* Reject an implausible device count to keep all per-device array accesses in range. */
        if (p_instance_ctrl->devices_connected >= BMIC_MAX_DEVICE_COUNT)
        {
            return FSP_ERR_ABORTED;
        }

        return FSP_SUCCESS;
    }

    /* Response did not match the expected echo. */
    return FSP_ERR_ABORTED;
}

/*******************************************************************************************************************//**
 * Sends a watchdog configuration command to the specified BMIC device and verifies the response.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  device_id        Target device ID.
 * @param[in]  wdg_code         Watchdog code to program.
 *
 * @retval FSP_SUCCESS     Watchdog configured successfully.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 * @retval FSP_ERR_ABORTED Command failed or NACK received.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_send_watchdog_command (bmic_instance_ctrl_t * p_instance_ctrl,
                                                uint8_t                device_id,
                                                uint8_t                wdg_code)
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Payload: first byte reserved, second byte is the watchdog code. */
    const uint8_t payload[2] = {0x00U, wdg_code};

    /* Send the watchdog configuration command. */
    fsp_err_t err = rm_bmic_handle_command(p_instance_ctrl,
                                           device_id,
                                           p_extend->bmic_chip_select,
                                           payload,
                                           BMIC_SINGLE_REGISTER,
                                           &bmic_power_control_cmds[BMIC_POWER_CONTROL_EVENT_WATCHDOG]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Validate the response CRC before trusting the acknowledgment byte. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_power_control_cmds[BMIC_POWER_CONTROL_EVENT_WATCHDOG]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Parses a fault-status response into the provided fault structure.
 *
 * Interprets the 16-bit response according to the fault event mode: summary flags, general code, per-cell UV/OV/OW
 * bitmaps, or the over-temperature protection code.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  mode             Fault event mode that selects how the response is interpreted.
 * @param[out] p_status         Pointer to the fault structure to populate.
 **********************************************************************************************************************/
static void rm_bmic_parse_fault_response (bmic_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                          bmic_fault_event_t     mode,
                                          bmic_fault_t         * p_status)
{
    /* Assemble the 16-bit result from the receive buffer (high byte first). */
    uint16_t result =
        (uint16_t) (((uint16_t) p_instance_ctrl->rec_data[BMIC_FAULT_RESP_INDEX_MSB] << BMIC_HIGH_BYTE_SHIFT) |
                    (uint16_t) p_instance_ctrl->rec_data[BMIC_FAULT_RESP_INDEX_LSB]);

    switch (mode)
    {
        case BMIC_FAULT_EVENT_READ:
        {
            /* Summary fault flags. */
            uint16_t masked = result & BMIC_FAULT_STATUS_MASK;
            p_status->fault_status = (bmic_fault_status_t) masked; /* PRQA S 4342 # Advisory R-10.5 */
            break;
        }

        case BMIC_FAULT_EVENT_READ_GENERAL:
        {
            /* General fault code. */
            uint16_t masked = result & BMIC_FAULT_GENERAL_MASK;
            p_status->general_fault_code = (bmic_general_fault_t) masked; /* PRQA S 4342 # Advisory R-10.5 */
            break;
        }

        case BMIC_FAULT_EVENT_READ_UV:
        {
            /* Undervoltage faults per cell. */
            uint16_t code = 0U;
            for (uint8_t i = 0U; i < BMIC_MAX_CELLS; i++)
            {
                bool is_fault = ((result >> i) & BMIC_FAULT_BIT_MASK) != 0U;
                p_status->under_voltage_fault[i] = is_fault;
                if (is_fault)
                {
                    code |= (uint16_t) ((uint16_t) BMIC_FAULT_BIT_MASK << i);
                }
            }

            p_status->uv_fault_code = (bmic_uv_fault_t) code; /* PRQA S 4342 # Advisory R-10.5 */

            break;
        }

        case BMIC_FAULT_EVENT_READ_OV:
        {
            /* Overvoltage faults per cell. */
            uint16_t code = 0U;
            for (uint8_t i = 0U; i < BMIC_MAX_CELLS; i++)
            {
                bool is_fault = ((result >> i) & BMIC_FAULT_BIT_MASK) != 0U;
                p_status->over_voltage_fault[i] = is_fault;
                if (is_fault)
                {
                    code |= (uint16_t) ((uint16_t) BMIC_FAULT_BIT_MASK << i);
                }
            }

            p_status->ov_fault_code = (bmic_ov_fault_t) code; /* PRQA S 4342 # Advisory R-10.5 */

            break;
        }

        case BMIC_FAULT_EVENT_READ_OW:
        {
            uint16_t code = 0U;
            for (uint8_t i = 0U; i < BMIC_MAX_OW_PINS; i++) /* OW0..OW14 */
            {
                bool is_fault = ((result >> i) & BMIC_FAULT_BIT_MASK) != 0U;
                p_status->open_wire_fault[i] = is_fault;
                if (is_fault)
                {
                    code |= (uint16_t) ((uint16_t) BMIC_FAULT_BIT_MASK << i);
                }
            }

            p_status->ow_fault_code = (bmic_ow_fault_t) code; /* PRQA S 4342 # Advisory R-10.5 */

            break;
        }

        case BMIC_FAULT_EVENT_READ_OTP:
        {
            /* Over-temperature protection fault. */
            uint16_t masked = result & BMIC_FAULT_TEMP_MASK;
            p_status->ot_fault_code = (bmic_ot_fault_t) masked; /* PRQA S 4342 # Advisory R-10.5 */
            break;
        }

        default:
        {
            /* Unexpected fault event mode. */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Reads the summary fault status of a device and reports whether any major fault is present.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  device_id        Target device ID.
 *
 * @return     true if any summary fault (OV/UV/OW/OT/OVBAT) is set; false otherwise or on communication failure.
 **********************************************************************************************************************/
static bool bmic_fault_detected (bmic_instance_ctrl_t * p_instance_ctrl, uint8_t device_id)
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    bmic_fault_t                status_faults;
    fsp_err_t err;

    /* Read the fault status from the device. */
    err = rm_bmic_handle_command(p_instance_ctrl,
                                 device_id,
                                 p_extend->bmic_chip_select,
                                 NULL,
                                 BMIC_SINGLE_REGISTER,
                                 &bmic_fault_cmds[BMIC_FAULT_EVENT_READ]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), false);

    /* Verify the response. */
    err = rm_bmic_verify_response(p_instance_ctrl, &bmic_fault_cmds[BMIC_FAULT_EVENT_READ]);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), false);

    /* Parse the response and check the summary flags. */
    rm_bmic_parse_fault_response(p_instance_ctrl, BMIC_FAULT_EVENT_READ, &status_faults);

    if (0U != ((uint16_t) status_faults.fault_status & BMIC_FAULT_STATUS_ANY))
    {
        return true;
    }

    return false;
}

/*******************************************************************************************************************//**
 * Detects the connected devices and applies the fault-monitoring and threshold configuration to each.
 *
 * Phase 1 programs the fault setup, pin masks, and device setup registers; phase 2 programs the OV/UV/temperature
 * thresholds. A roll-call is performed first, and the connected count must match the expected total.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  total_devices    Expected number of connected devices.
 *
 * @retval FSP_SUCCESS       Configuration successful.
 * @retval FSP_ERR_NOT_FOUND Connected device count did not match the expectation.
 * @retval FSP_ERR_TIMEOUT   Operation timed out.
 * @retval FSP_ERR_ABORTED   Command failed or response invalid.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_setup_device (bmic_instance_ctrl_t * p_instance_ctrl, uint8_t total_devices)
{
    fsp_err_t err = FSP_SUCCESS;
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Perform the roll-call. */
    err = rm_bmic_start_com(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* The connected device count must match the configured expectation. */
    if (total_devices != p_instance_ctrl->devices_connected)
    {
        return FSP_ERR_NOT_FOUND;
    }

    /* Phase 1: fault setup, pin masks, and device setup registers. */
    for (uint8_t device = BMIC_DEVICE_INDEX_BASE; device <= p_instance_ctrl->devices_connected; device++)
    {
        uint8_t fault_setup[2] = {0};

        /* Internal temperature limit. */
        if (BMIC_INTERNAL_TEMP_LIMIT_ENABLED == p_extend->fault_setup.internal_temp_limit)
        {
            fault_setup[1] |= (uint8_t) (1U << BMIC_INT_TEMP_LIMIT_BIT);
        }

        /* Fault totalizer count. */
        fault_setup[1] |= (uint8_t) (((uint8_t) p_extend->fault_setup.fault_totalizer_count &
                                      BMIC_FAULT_TOTALIZER_MASK) << BMIC_FAULT_TOTALIZER_SHIFT);

        /* Scan interval code (fall back if out of range). */
        uint8_t scan_interval_code = (uint8_t) p_extend->fault_setup.scan_interval_ms;
        if (scan_interval_code > BMIC_SCAN_INTERVAL_MAX_CODE)
        {
            scan_interval_code = BMIC_SCAN_INTERVAL_FALLBACK_CODE;
        }

        fault_setup[1] |= (uint8_t) (scan_interval_code & BMIC_SCAN_INTERVAL_MASK);

        /* External temperature limits. */
        for (uint8_t i = 0U; i < BMIC_EXT_TEMP_BITS_COUNT; i++)
        {
            if (BMIC_EXT_TEMP_LIMIT_ENABLED == p_extend->fault_setup.ext_temp_limit[i])
            {
                fault_setup[0] |= (uint8_t) (1U << i);
            }
        }

        /* GPIO temperature limits. */
        for (uint8_t i = 0U; i < BMIC_GPIO_TEMP_BITS_COUNT; i++)
        {
            if (BMIC_GPIO_TEMP_LIMIT_ENABLED == p_extend->fault_setup.gpio_temp_limit[i])
            {
                fault_setup[0] |= (uint8_t) (1U << (BMIC_GPIO_TEMP_BASE_BIT + i));
            }
        }

        /* Fault setup command. */
        err = rm_bmic_send_and_verify(p_instance_ctrl, device, fault_setup, &bmic_fault_cmds[BMIC_FAULT_EVENT_SETUP]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Fault pin mask. */
        const uint8_t fault_pin[2] =
        {
            (uint8_t) ((p_extend->fault_setup.fault_pin_mask >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK),
            (uint8_t) (p_extend->fault_setup.fault_pin_mask & BMIC_LOW_BYTE_MASK)
        };
        err =
            rm_bmic_send_and_verify(p_instance_ctrl,
                                    device,
                                    fault_pin,
                                    &bmic_fault_cmds[BMIC_FAULT_EVENT_FAULT_PIN_MASK]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* GPIO fault pin mask. */
        const uint8_t gpio_fault_pin[2] =
        {
            (uint8_t) ((p_extend->fault_setup.gpio_fault_pin_mask >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK),
            (uint8_t) (p_extend->fault_setup.gpio_fault_pin_mask & BMIC_LOW_BYTE_MASK)
        };
        err =
            rm_bmic_send_and_verify(p_instance_ctrl, device, gpio_fault_pin,
                                    &bmic_fault_cmds[BMIC_FAULT_EVENT_GPIO_FAULT_PIN_MASK]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Cell fault mask. */
        const uint8_t cell_fault_mask[2] =
        {
            (uint8_t) ((p_extend->fault_setup.cell_fault_mask >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK),
            (uint8_t) (p_extend->fault_setup.cell_fault_mask & BMIC_LOW_BYTE_MASK)
        };

        /* Send cell fault mask command */
        err =
            rm_bmic_send_and_verify(p_instance_ctrl, device, cell_fault_mask,
                                    &bmic_fault_cmds[BMIC_FAULT_EVENT_CELL_FAULT_MASK]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Device setup register 1. */
        uint16_t device_1 = rm_bmic_make_device_setup1(p_instance_ctrl);
        uint8_t  setup[2] =
        {
            (uint8_t) ((device_1 >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK),
            (uint8_t) (device_1 & BMIC_LOW_BYTE_MASK)
        };
        err =
            rm_bmic_send_and_verify(p_instance_ctrl, device, setup, &bmic_setup_cmds[BMIC_SETUP_EVENT_DEVICE_SETUP_1]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Device setup register 2. */
        uint16_t device_2 = rm_bmic_make_device_setup2(p_instance_ctrl);
        setup[0] = (uint8_t) ((device_2 >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
        setup[1] = (uint8_t) (device_2 & BMIC_LOW_BYTE_MASK);
        err      =
            rm_bmic_send_and_verify(p_instance_ctrl, device, setup, &bmic_setup_cmds[BMIC_SETUP_EVENT_DEVICE_SETUP_2]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
    }

    /* Phase 2: threshold limits (OV, UV, EXT temp, INT temp warning). */
    for (uint8_t device = BMIC_DEVICE_INDEX_BASE; device <= p_instance_ctrl->devices_connected; device++)
    {
        uint8_t data_buf[2] = {0};

        /* Overvoltage limit. */
        float    ov_scaled = p_extend->ov_threshold_v * BMIC_OV_SCALE_FACTOR; /* PRQA S 5209 # Advisory D-4.6 */
        uint16_t ov_val    = (uint16_t) ov_scaled & BMIC_THRESHOLD_15BIT_MASK;
        data_buf[0] = (uint8_t) ((ov_val >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
        data_buf[1] = (uint8_t) (ov_val & BMIC_LOW_BYTE_MASK);
        err         =
            rm_bmic_send_and_verify(p_instance_ctrl, device, data_buf, &bmic_fault_cmds[BMIC_FAULT_EVENT_OV_LIMIT]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Undervoltage limit. */
        float    uv_scaled = p_extend->uv_threshold_v * BMIC_UV_SCALE_FACTOR; /* PRQA S 5209 # Advisory D-4.6 */
        uint16_t uv_val    = (uint16_t) uv_scaled & BMIC_THRESHOLD_15BIT_MASK;
        data_buf[0] = (uint8_t) ((uv_val >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
        data_buf[1] = (uint8_t) (uv_val & BMIC_LOW_BYTE_MASK);
        err         =
            rm_bmic_send_and_verify(p_instance_ctrl, device, data_buf, &bmic_fault_cmds[BMIC_FAULT_EVENT_UV_LIMIT]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* External temperature limit. Saturate at the 16-bit register maximum instead of wrapping the uint16 cast. */
        float    ex_scaled = p_extend->ext_temp_limit_c * BMIC_EXT_TEMP_SCALE_FACTOR; /* PRQA S 5209 # Advisory D-4.6 */
        uint16_t ex_val    = (ex_scaled >= BMIC_TEMP_REG_FULL_SCALE) ? 0xFFFFU : (uint16_t) ex_scaled;
        data_buf[0] = (uint8_t) ((ex_val >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
        data_buf[1] = (uint8_t) (ex_val & BMIC_LOW_BYTE_MASK);
        err         =
            rm_bmic_send_and_verify(p_instance_ctrl, device, data_buf,
                                    &bmic_fault_cmds[BMIC_FAULT_EVENT_EXT_TEMP_LIMIT]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

        /* Internal temperature warning threshold. Saturate at the 16-bit register maximum instead of wrapping. */
        float iotw_scaled = (p_extend->int_temp_warning_limit_c * BMIC_INT_TEMP_SCALE_FACTOR) + /* PRQA S 5209 # Advisory D-4.6 */
                            BMIC_INT_TEMP_OFFSET_CODE;
        uint16_t iotw_val = (iotw_scaled >= BMIC_TEMP_REG_FULL_SCALE) ? 0xFFFFU : (uint16_t) iotw_scaled;
        data_buf[0] = (uint8_t) ((iotw_val >> BMIC_HIGH_BYTE_SHIFT) & BMIC_LOW_BYTE_MASK);
        data_buf[1] = (uint8_t) (iotw_val & BMIC_LOW_BYTE_MASK);
        err         =
            rm_bmic_send_and_verify(p_instance_ctrl, device, data_buf, &bmic_fault_cmds[BMIC_FAULT_EVENT_TEMP_WARNING]);
        FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Delays for the typical scan duration of the specified scan event.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  scan_event       Scan event whose typical duration determines the delay.
 *
 * @retval FSP_SUCCESS     Delay completed successfully.
 * @retval FSP_ERR_TIMEOUT The timer did not signal completion within the wait budget.
 * @return                 Any other error propagated from the timer delay.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_wait_scan (bmic_instance_ctrl_t * p_instance_ctrl, bmic_scan_event_t scan_event)
{
    fsp_err_t err          = FSP_SUCCESS;
    uint32_t  microseconds = BMIC_SCAN_TIME_DEFAULT_US;

    /* Select the delay based on the scan event type. */
    switch (scan_event)
    {
        case BMIC_SCAN_EVENT_VOLTAGES:
        {
            microseconds = BMIC_SCAN_TIME_VOLTAGES_US;
            break;
        }

        case BMIC_SCAN_EVENT_MIXED:
        {
            microseconds = BMIC_SCAN_TIME_MIXED_US;
            break;
        }

        case BMIC_SCAN_EVENT_ALL:
        {
            microseconds = BMIC_SCAN_TIME_ALL_US;
            break;
        }

        case BMIC_SCAN_EVENT_TEMP:
        {
            microseconds = BMIC_SCAN_TIME_TEMP_US;
            break;
        }

        case BMIC_SCAN_EVENT_WIRE:
        {
            microseconds = BMIC_SCAN_TIME_WIRE_US;
            break;
        }

        case BMIC_SCAN_EVENT_READ_VOLTAGE:
        case BMIC_SCAN_EVENT_READ_TEMP:
        default:
        {
            /* Use the conservative default delay. */
            microseconds = BMIC_SCAN_TIME_DEFAULT_US;
            break;
        }
    }

    err = rm_bmic_delay_us(p_instance_ctrl, microseconds);

    return err;
}

/*******************************************************************************************************************//**
 * Delays for the requested number of microseconds using the hardware timer.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  usec             Delay duration in microseconds.
 *
 * @retval FSP_SUCCESS     Delay completed successfully.
 * @retval FSP_ERR_TIMEOUT The timer did not signal elapse within the wait budget.
 * @return                 Any other error propagated from the timer driver.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_delay_us (bmic_instance_ctrl_t * p_instance_ctrl, uint32_t usec)
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_SUCCESS;

    /* Convert the requested microsecond delay into timer ticks. */
    uint64_t ticks64 = ((uint64_t) usec * (uint64_t) BMIC_TIMER_CLK_HZ) / 1000000ULL;

    /* Stop the timer, set the period, then restart it. */
    err = p_extend->timer_instance_control->p_api->stop(p_extend->timer_instance_control->p_ctrl);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    err = p_extend->timer_instance_control->p_api->periodSet(p_extend->timer_instance_control->p_ctrl,
                                                             (uint32_t) ticks64);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    p_instance_ctrl->timer_elapsed = 0;

    /* Start the timer */
    err = p_extend->timer_instance_control->p_api->start(p_extend->timer_instance_control->p_ctrl);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Bounded wait: fall back to a timeout instead of spinning forever. */
    volatile uint32_t guard = BMIC_TIMEOUT;
    while (guard > 0U)
    {
        if (BMIC_DATAREADY == p_instance_ctrl->timer_elapsed)
        {
            break;
        }

        NOP();                         /* PRQA S 3469 # Advisory D-4.9 */
        guard--;                       /* PRQA S 3387 # Advisory R-13.3 */
    }

    if (0U == guard)
    {
        (void) p_extend->timer_instance_control->p_api->stop(p_extend->timer_instance_control->p_ctrl);

        return FSP_ERR_TIMEOUT;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Verifies the integrity of a received BMIC response frame.
 *
 * The header is always protected by a CRC16 (bytes 3-4). Depending on the response length, the payload is then
 * verified either by a CRC16 (9-byte responses) or a CRC32 (31/41-byte responses). Header-only responses have no
 * payload CRC.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  p_cmd            Command descriptor whose dummy_data_len selects the CRC scheme.
 *
 * @retval FSP_SUCCESS     All applicable CRC checks passed.
 * @retval FSP_ERR_ABORTED A CRC mismatch was detected.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_verify_response (bmic_instance_ctrl_t * p_instance_ctrl, const bmic_command_data_t * p_cmd)
{
    uint8_t         buf[BMIC_RESP_BUFFER_SIZE] = {0};
    uint16_t        crc16_calc;
    uint16_t        crc16_recv = 0U;
    uint32_t        crc_calc;
    uint32_t        crc_recv    = 0U;
    const uint8_t * payload     = NULL;
    uint32_t        payload_len = 0U;

    if (p_cmd->dummy_data_len != 0U)
    {
        /* Copy the received data into a local buffer for processing. */
        for (uint16_t i = 0U; i < p_cmd->dummy_data_len; i++)
        {
            buf[i] = (uint8_t) p_instance_ctrl->rec_data[i];
        }

        /* CRC16 over the header (bytes 0-2); CRC located at bytes 3-4. */
        crc16_calc = rm_bmic_crc16_calculate(p_instance_ctrl, buf, 3U);
        crc16_recv = (uint16_t) (((uint16_t) buf[BMIC_RESP_OFFSET_HEADER_CRC] << BMIC_SHIFT_8) |
                                 ((uint16_t) buf[BMIC_RESP_OFFSET_HEADER_CRC + 1U]));

        if (crc16_calc != crc16_recv)
        {
            return FSP_ERR_ABORTED;
        }

        switch (p_cmd->dummy_data_len)
        {
            case BMIC_RESP_LEN_HEADER_ONLY:
            {
                /* Header CRC16 only. */
                break;
            }

            case BMIC_RESP_LEN_HEADER_PAYLOAD:
            {
                /* CRC16 over the payload (bytes 5-6); CRC located at bytes 7-8. */
                crc16_calc = rm_bmic_crc16_calculate(p_instance_ctrl, &buf[BMIC_RESP_OFFSET_PAYLOAD], 2U);
                crc16_recv = (uint16_t) (((uint16_t) buf[BMIC_RESP_OFFSET_PAYLOAD_CRC16] << BMIC_SHIFT_8) |
                                         ((uint16_t) buf[BMIC_RESP_OFFSET_PAYLOAD_CRC16 + 1U]));

                if (crc16_calc != crc16_recv)
                {
                    return FSP_ERR_ABORTED;
                }

                break;
            }

            case BMIC_RESP_LEN_PAYLOAD_32CRC:
            {
                /* CRC32 over a 32-byte payload; CRC located in the following 4 bytes. */
                payload     = &buf[BMIC_RESP_OFFSET_PAYLOAD];
                payload_len = BMIC_RESP_LEN_PAYLOAD_32;

                crc_calc = rm_bmic_crc32_calculate(payload, payload_len);
                crc_recv = ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE0(payload_len)] << BMIC_SHIFT_24) | /* PRQA S 3469 # Advisory D-4.9 */
                           ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE1(payload_len)] << BMIC_SHIFT_16) | /* PRQA S 3469 # Advisory D-4.9 */
                           ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE2(payload_len)] << BMIC_SHIFT_8) |  /* PRQA S 3469 # Advisory D-4.9 */
                           ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE3(payload_len)]);                   /* PRQA S 3469 # Advisory D-4.9 */

                if (crc_calc != crc_recv)
                {
                    return FSP_ERR_ABORTED;
                }

                break;
            }

            case BMIC_RESP_LEN_PAYLOAD_22CRC:
            {
                /* CRC32 over a 22-byte payload; CRC located in the following 4 bytes. */
                payload     = &buf[BMIC_RESP_OFFSET_PAYLOAD];
                payload_len = BMIC_RESP_LEN_PAYLOAD_22;

                crc_calc = rm_bmic_crc32_calculate(payload, payload_len);
                crc_recv = ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE0(payload_len)] << BMIC_SHIFT_24) | /* PRQA S 3469 # Advisory D-4.9 */
                           ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE1(payload_len)] << BMIC_SHIFT_16) | /* PRQA S 3469 # Advisory D-4.9 */
                           ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE2(payload_len)] << BMIC_SHIFT_8) |  /* PRQA S 3469 # Advisory D-4.9 */
                           ((uint32_t) payload[BMIC_RESP_OFFSET_CRC32_BYTE3(payload_len)]);                   /* PRQA S 3469 # Advisory D-4.9 */

                if (crc_calc != crc_recv)
                {
                    return FSP_ERR_ABORTED;
                }

                break;
            }

            default:
            {
                /* For other lengths, only the header CRC16 is checked. */
                break;
            }
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sends a command and verifies the response: checks the transport result, validates the response CRC, then reads
 * the acknowledgment byte. The acknowledgment is only trusted after the CRC check passes.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 * @param[in]  device_id        Target device ID.
 * @param[in]  p_payload        Payload to send.
 * @param[in]  p_cmd            Command descriptor.
 *
 * @retval FSP_SUCCESS     Command sent and verified successfully.
 * @retval FSP_ERR_ABORTED Command failed, CRC mismatch, or NACK received.
 * @retval FSP_ERR_TIMEOUT Operation timed out.
 **********************************************************************************************************************/
static fsp_err_t rm_bmic_send_and_verify (bmic_instance_ctrl_t      * p_instance_ctrl,
                                          uint8_t                     device_id,
                                          const uint8_t             * p_payload,
                                          const bmic_command_data_t * p_cmd)
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Send the command */
    fsp_err_t err = rm_bmic_handle_command(p_instance_ctrl,
                                           device_id,
                                           p_extend->bmic_chip_select,
                                           p_payload,
                                           BMIC_SINGLE_REGISTER,
                                           p_cmd);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* Validate the response CRC before trusting any response byte. */
    err = rm_bmic_verify_response(p_instance_ctrl, p_cmd);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);

    /* The acknowledgment byte is only reliable after the CRC check passes. */
    if (BMIC_ACK != p_instance_ctrl->rec_data[BMIC_RESP_ACK_INDEX])
    {
        return FSP_ERR_ABORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Calculates the CRC32 checksum for the given data buffer using polynomial BMIC_CRC32_POLYNOMIAL (0x04C11DB7).
 *
 * @param[in]  data  Pointer to the input data buffer.
 * @param[in]  len   Number of bytes to process.
 *
 * @return     The 32-bit CRC result.
 **********************************************************************************************************************/
static uint32_t rm_bmic_crc32_calculate (const uint8_t * data, uint32_t len) /* PRQA S 1710 # Advisory D-4.5 */
{
    uint32_t crc = BMIC_CRC32_INIT_VALUE;

    /* Process each byte. */
    for (uint32_t i = 0U; i < len; i++)
    {
        crc ^= ((uint32_t) data[i] << BMIC_CRC32_BYTE_SHIFT);

        /* Process each bit of the byte. */
        for (uint8_t j = 0U; j < BMIC_CRC32_BITS_PER_BYTE; j++)
        {
            if (0U != (crc & BMIC_CRC32_MSB_MASK))
            {
                crc = (crc << 1) ^ BMIC_CRC32_POLYNOMIAL;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    return crc;
}

/*******************************************************************************************************************//**
 * Constructs the DEVICE_SETUP_1 register value from the configuration settings.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 *
 * @return     The 16-bit DEVICE_SETUP_1 register value.
 **********************************************************************************************************************/
static uint16_t rm_bmic_make_device_setup1 (bmic_instance_ctrl_t * p_instance_ctrl)                        /* PRQA S 3673 # Advisory R-8.13 */
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint16_t reg = 0U;                                                                                     /* PRQA S 1710 # Advisory D-4.5 */

    /* G1MOD, G2MOD (bits 0-1). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.gpio_mode & BMIC_DEVSET1_GPIO1_MODE_MASK) <<
                       BMIC_DEVSET1_GPIO1_MODE_SHIFT);
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.gpio_mode & BMIC_DEVSET1_GPIO2_MODE_MASK) <<
                       BMIC_DEVSET1_GPIO2_MODE_SHIFT);

    /* G1FUNC, G2FUNC (bits 2-3). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.gpio1_func & BMIC_DEVSET1_GPIO1_FUNC_MASK) <<
                       BMIC_DEVSET1_GPIO1_FUNC_SHIFT);
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.gpio2_func & BMIC_DEVSET1_GPIO2_FUNC_MASK) <<
                       BMIC_DEVSET1_GPIO2_FUNC_SHIFT);

    /* WSCN (bit 5). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.wire_scan_current_on_time & BMIC_DEVSET1_WIRE_SCAN_MASK) <<
                       BMIC_DEVSET1_WIRE_SCAN_SHIFT);

    /* WP[5:0] (bits 6-11). */
    reg |=
        (uint16_t) (((uint16_t) p_extend->device_setup_1.watchdog_disable_password & BMIC_DEVSET1_WATCHDOG_PWD_MASK) <<
                    BMIC_DEVSET1_WATCHDOG_PWD_SHIFT);

    /* NO_TREG (bit 12). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.no_temp_reg_output & BMIC_DEVSET1_NO_TREG_MASK) <<
                       BMIC_DEVSET1_NO_TREG_SHIFT);

    /* CMX1P2M (bit 13). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_1.scan_cell_mux_timing & BMIC_DEVSET1_SCAN_CELLMUX_MASK) <<
                       BMIC_DEVSET1_SCAN_CELLMUX_SHIFT);

    return reg;
}

/*******************************************************************************************************************//**
 * Constructs the DEVICE_SETUP_2 register value from the configuration settings.
 *
 * @param[in]  p_instance_ctrl  Pointer to the BMIC control block.
 *
 * @return     The 16-bit DEVICE_SETUP_2 register value.
 **********************************************************************************************************************/
static uint16_t rm_bmic_make_device_setup2 (bmic_instance_ctrl_t * p_instance_ctrl)                        /* PRQA S 3673 # Advisory R-8.13 */
{
    bmic_extended_cfg_t const * p_extend = (bmic_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint16_t reg = 0U;

    /* CAV[2:0] (bits 0-2). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.cell_avg_func & BMIC_DEVSET2_CELL_AVG_FUNC_MASK) <<
                       BMIC_DEVSET2_CELL_AVG_FUNC_SHIFT);

    /* TAV[2:0] (bits 3-5). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.temp_avg_func & BMIC_DEVSET2_TEMP_AVG_FUNC_MASK) <<
                       BMIC_DEVSET2_TEMP_AVG_FUNC_SHIFT);

    /* G1VAL (bit 6). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.gpio1_output_value & BMIC_DEVSET2_GPIO1_VAL_MASK) <<
                       BMIC_DEVSET2_GPIO1_VAL_SHIFT);

    /* G2VAL (bit 7). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.gpio2_output_value & BMIC_DEVSET2_GPIO2_VAL_MASK) <<
                       BMIC_DEVSET2_GPIO2_VAL_SHIFT);

    /* G2F[4:1] (bits 8-11). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.gpio2_mode_select & BMIC_DEVSET2_GPIO2_MODE_MASK) <<
                       BMIC_DEVSET2_GPIO2_MODE_SHIFT);

    /* DP2 (bit 12). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.dp2 & BMIC_DEVSET2_DP2_MASK) << BMIC_DEVSET2_DP2_SHIFT);

    /* FFSP (bit 14). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.ffsp & BMIC_DEVSET2_FFSP_MASK) << BMIC_DEVSET2_FFSP_SHIFT);

    /* FFSN (bit 15). */
    reg |= (uint16_t) (((uint16_t) p_extend->device_setup_2.ffsn & BMIC_DEVSET2_FFSN_MASK) << BMIC_DEVSET2_FFSN_SHIFT);

    return reg;
}
