/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_raa27108x_private.h" /* PRQA S 0380 # Required R-1.1-C99 */
#include "rm_pmic_raa27108x_reg_map.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define RAA27108X_PROTOCOL_READ_BIT                            (0x80U)

/* Read key, write it back: permits one write */
#define RAA27108X_REG_SECURE_KEY                               (0x0211U)

/* Last register that needs the SECURE_KEY */
#define RAA27108X_SECURE_REG_LAST                              (0x02FFU)
#define RAA27108X_PROTOCOL_FRAME_LEN_NO_CRC                    (3U)
#define RAA27108X_PROTOCOL_FRAME_LEN_CRC                       (4U)
#define RAA27108X_PROTOCOL_CRC8_POLY                           (0x07U) /* CRC-8 polynomial x^8 + x^2 + x + 1 */
#define RAA27108X_PROTOCOL_CRC8_MSB                            (0x80U)
#define RAA27108X_WDT_16QA_INDEX_COUNT                         (4U)
#define RAA27108X_WDT_16QA_TOKEN_COUNT                         (16U)

/* Expected DEV_ID. RAA271081 and RAA271084 report the same ID, the device model only selects the feature set. */
#define RAA27108X_DEVICE_ID                                    (0x1084U)

/* Reserved bit 5 of OPT_STATE_CTRL must stay 1 on RAA271081 and RAA271084. */
#define RAA27108X_OPT_STATE_CTRL_BIT5_MSK                      (0x20U)
#define RAA27108X_WDT_MODE_BASIC                               (0U)
#define RAA27108X_WDT_MODE_4QA                                 (2U)
#define RAA27108X_WDT_MODE_16QA                                (3U)
#define RAA27108X_WDT_BASIC_KICK_VALUE                         (0x2AU)
#define RAA27108X_WDT_TICK_10_US                               (10U)
#define RAA27108X_WDT_TICK_100_US                              (100U)
#define RAA27108X_WDT_TICK_1_MS                                (1000U)
#define RAA27108X_WDT_TICK_10_MS                               (10000U)
#define RAA27108X_WDT_TICK_100_MS                              (100000U)
#define RAA27108X_WDT_TICK_1_SEC                               (1000000U)
#define RAA27108X_TIMER_ELAPSED                                (1U)
#define RAA27108X_DELAY_TIMEOUT_MARGIN_US                      (1000U)
#define RAA27108X_DELAY_TIMEOUT_MARGIN_DIV                     (10U)
#define RAA27108X_DELAY_POLL_US                                (1U)
#define RAA27108X_USEC_PER_MSEC                                (1000U)
#define RAA27108X_USEC_PER_SEC                                 (1000000ULL)
#define PMIC_RAA27108X_FAULT_STATUS_8_VALID_MSK                (0x7FU)
#define PMIC_RAA27108X_FAULT_STATUS_9_VALID_MSK                (0x0FU)

/* OPT_AMUX_BUF_OFFSET field [5:0]: signed 6-bit two's complement, 1 mV/bit, -32..+31 mV. */
#define PMIC_RAA27108X_AMUX_BUF_OFFSET_SIGN_MSK                (0x20U) /* Field bit 5 = sign */
#define PMIC_RAA27108X_AMUX_BUF_OFFSET_FIELD_RANGE             (64U)   /* 2^6, two's complement wrap */
#define PMIC_RAA27108X_AMUX_BUF_OFFSET_MV_PER_LSB              (1)     /* 1 mV per LSB */

/* ERRB Mode 1 enable sequence: first write of OPT_ERRB_CTRL1 before writing 0x40. */
#define PMIC_RAA27108X_ERRB_MODE1_SEQ_CLEAR                    (0x00U)

/* Step 2: OPT_ERRB_MODE = 1, bit 5 = 0, OPT_ERRB_PER1 = 0 */
#define PMIC_RAA27108X_ERRB_MODE1_SEQ_ENABLE                   (0x40U)

/* OPT_ERRB_CTRL1 bit 5 is Reserved, "Set to 0": included in the Mode 0 RMW mask so it is always
 * written 0. */
#define PMIC_RAA27108X_OPT_ERRB_CTRL1_RSV5_MSK                 (0x20U)

/* DeepSTOP exit LBIST: OPT_STATE_CTRL.OPT_DS_EXIT_BIST and BIST_DIAG_7 fields.
 * Defined here only if the register map header does not provide them. */
#ifndef PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK
 #define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK    (0x10U)
#endif
#ifndef PMIC_RAA27108X_BIST_DIAG_7
 #define PMIC_RAA27108X_BIST_DIAG_7                            (0x0226U)
#endif
#ifndef PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_MSK
 #define PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_MSK           (0x80U)
#endif
#ifndef PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_MSK
 #define PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_MSK             (0x40U)
#endif
#ifndef PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_MSK
 #define PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_MSK     (0x10U)
#endif
#ifndef PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_MSK
 #define PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_MSK           (0x08U)
#endif
#ifndef PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_MSK
 #define PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_MSK             (0x04U)
#endif

/* LBIST completion timeout after DeepSTOP exit, in microseconds. tBIST is about 3 ms, default 10 ms gives margin. */
/* Accept the device build-option names documented in the RAA271084 and RAA271081 module descriptions. */
#if !defined(PMIC_RAA27108X_LBIST_TIMEOUT_US) && defined(PMIC_RAA271084_LBIST_TIMEOUT_US)
 #define PMIC_RAA27108X_LBIST_TIMEOUT_US            (PMIC_RAA271084_LBIST_TIMEOUT_US)
#endif
#if !defined(PMIC_RAA27108X_LBIST_TIMEOUT_US) && defined(PMIC_RAA271081_LBIST_TIMEOUT_US)
 #define PMIC_RAA27108X_LBIST_TIMEOUT_US            (PMIC_RAA271081_LBIST_TIMEOUT_US)
#endif
#ifndef PMIC_RAA27108X_LBIST_TIMEOUT_US
 #define PMIC_RAA27108X_LBIST_TIMEOUT_US            (10000U) /* Can be overridden from the build options. */
#endif

/* PMIC startup monitor timeout, in microseconds. */
#define PMIC_RAA27108X_PER_476_MS                   (476000U)

/* Fast state transition timeout, in microseconds (e.g., DeepSTOP/PSTBY entry, ACTIVE after SST exit). */
#define PMIC_RAA27108X_STATE_FAST_TIMEOUT_US        (10000U)

/* Slow state transition timeout, in microseconds (e.g., DeepSTOP/PSTBY exit). */
#define PMIC_RAA27108X_STATE_SLOW_TIMEOUT_US        (250000U)

/* PWRCTRLB low pulse width, in microseconds. */
#define PMIC_RAA27108X_PWRCTRL_LOW_PER_US           (10U)

/* WAKE low pulse width, in microseconds. */
#define PMIC_RAA27108X_WAKE_LOW_PER_US              (150U)

/* SST exit trigger value. */
#define PMIC_RAA27108X_EXIT_SST_TRIGGER             (1U)

/* PWR pin control values. */
#define PMIC_RAA27108X_PWR_BOTH_TRANSPARENT         (0x00U)
#define PMIC_RAA27108X_PWR_BOTH_FORCE_HIGH          (0x66U)
#define PMIC_RAA27108X_PWR_PSTBY_H_PWRCTRL_L        (0x64U)
#define PMIC_RAA27108X_PWR_PSTBY_L_PWRCTRL_H        (0x46U) /* PRQA S 1534 # Advisory R-2.5 */

/* WAKE pin control values. */
#define PMIC_RAA27108X_WAKE_BOTH_TRANSPARENT        (0x00U)
#define PMIC_RAA27108X_WAKE_BOTH_FORCE_HIGH         (0x66U) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_BOTH_FORCE_LOW          (0x44U) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE1_FORCE_LOW              (0x04U)
#define PMIC_RAA27108X_WAKE1_FORCE_HIGH             (0x06U)

/* Sequencer-state map indexes. */
#define PMIC_RAA27108X_SEQ_STATE_MAP_COL_NUM        (1U)
#define PMIC_RAA27108X_SEQ_STATE_MAP_STATE_INDEX    (0U)
#define PMIC_RAA27108X_SEQUENCER_STATE_NUM          (((uint32_t) PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_DN) + \
                                                     1U)

/* VOUT field map indexes. */
#define PMIC_RAA27108X_VOUT_MAP_COL_NUM             (2U)
#define PMIC_RAA27108X_VOUT_MAP_MASK_INDEX          (0U)
#define PMIC_RAA27108X_VOUT_MAP_POS_INDEX           (1U)

/* Threshold register map indexes. */
#define PMIC_RAA27108X_THRESH_ADDR_MAP_COL_NUM      (1U)
#define PMIC_RAA27108X_THRESH_ADDR_MAP_REG_INDEX    (0U)

/* Warning threshold fields. */
#define PMIC_RAA27108X_THRESH_WARN_12_MSK           (0x2U) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_THRESH_WARN_OV_POS           (6U)
#define PMIC_RAA27108X_THRESH_WARN_OV_MSK           (0xC0U)
#define PMIC_RAA27108X_THRESH_WARN_UV_POS           (4U)
#define PMIC_RAA27108X_THRESH_WARN_UV_MSK           (0x30U)

/* Severe threshold fields. */
#define PMIC_RAA27108X_THRESH_SEV_OV_POS            (2U)
#define PMIC_RAA27108X_THRESH_SEV_OV_MSK            (0x04U)
#define PMIC_RAA27108X_THRESH_SEV_UV_POS            (0U)
#define PMIC_RAA27108X_THRESH_SEV_UV_MSK            (0x01U)

/* AMUX encoded value fields. */
#define PMIC_RAA27108X_AMUX_VALUE_SEL_POS           (0U)
#define PMIC_RAA27108X_AMUX_VALUE_SEL_MSK           (0x1FU)
#define PMIC_RAA27108X_AMUX_VALUE_DRIVE_POS         (8U)
#define PMIC_RAA27108X_AMUX_VALUE_DRIVE_MSK         (0x100U)

/* PRQA S 3472 ++ # Advisory R-4.9 */
#define PMIC_RAA27108X_AMUX_VALUE_GET_SEL(value)                                             \
    ((pmic_raa27108x_amux_sel_t) (uint8_t) (((value) & PMIC_RAA27108X_AMUX_VALUE_SEL_MSK) >> \
                                            PMIC_RAA27108X_AMUX_VALUE_SEL_POS))

#define PMIC_RAA27108X_AMUX_VALUE_GET_DRIVE(value)                                               \
    ((pmic_raa27108x_amux_drive_t) (uint8_t) (((value) & PMIC_RAA27108X_AMUX_VALUE_DRIVE_MSK) >> \
                                              PMIC_RAA27108X_AMUX_VALUE_DRIVE_POS))

/* PRQA S 3472 -- */

/* Test-mode pin encoded value fields. */
#define PMIC_RAA27108X_TEST_PIN_VALUE_EN_POS      (0U)
#define PMIC_RAA27108X_TEST_PIN_VALUE_EN_MSK      (0x01U)
#define PMIC_RAA27108X_TEST_PIN_VALUE_DATA_POS    (1U)
#define PMIC_RAA27108X_TEST_PIN_VALUE_DATA_MSK    (0x02U)

/* PRQA S 3472 ++ # Advisory R-4.9 */
#define PMIC_RAA27108X_TEST_PIN_VALUE_GET_EN(value)                        \
    ((bool) (uint8_t) (((value) & PMIC_RAA27108X_TEST_PIN_VALUE_EN_MSK) >> \
                       PMIC_RAA27108X_TEST_PIN_VALUE_EN_POS))

#define PMIC_RAA27108X_TEST_PIN_VALUE_GET_DATA(value)                        \
    ((bool) (uint8_t) (((value) & PMIC_RAA27108X_TEST_PIN_VALUE_DATA_MSK) >> \
                       PMIC_RAA27108X_TEST_PIN_VALUE_DATA_POS))

/* PRQA S 3472 -- */

/* WDENB encoded value fields. */
#define PMIC_RAA27108X_WDENB_VALUE_SOURCE_POS    (0U)
#define PMIC_RAA27108X_WDENB_VALUE_SOURCE_MSK    (0x01U)
#define PMIC_RAA27108X_WDENB_VALUE_DATA_POS      (1U)
#define PMIC_RAA27108X_WDENB_VALUE_DATA_MSK      (0x02U)
#define PMIC_RAA27108X_WDENB_VALUE_DRIVE_POS     (8U)
#define PMIC_RAA27108X_WDENB_VALUE_DRIVE_MSK     (0x100U)

/* PRQA S 3472 ++ # Advisory R-4.9 */
#define PMIC_RAA27108X_WDENB_VALUE_GET_SOURCE(value)                                                 \
    ((pmic_raa27108x_wdenb_source_t) (uint8_t) (((value) & PMIC_RAA27108X_WDENB_VALUE_SOURCE_MSK) >> \
                                                PMIC_RAA27108X_WDENB_VALUE_SOURCE_POS))

#define PMIC_RAA27108X_WDENB_VALUE_GET_DATA(value)                        \
    ((bool) (uint8_t) (((value) & PMIC_RAA27108X_WDENB_VALUE_DATA_MSK) >> \
                       PMIC_RAA27108X_WDENB_VALUE_DATA_POS))

#define PMIC_RAA27108X_WDENB_VALUE_GET_DRIVE(value)                                                \
    ((pmic_raa27108x_wdenb_drive_t) (uint8_t) (((value) & PMIC_RAA27108X_WDENB_VALUE_DRIVE_MSK) >> \
                                               PMIC_RAA27108X_WDENB_VALUE_DRIVE_POS))

/* PRQA S 3472 -- */

/* Maximum EOT wake-up alarm count (24-bit counter spread over EOT_WU0..EOT_WU2). */
#define PMIC_RAA27108X_EOT_WU_ALARM_MAX                     (0xFFFFFFUL) /* PRQA S 1534 # Advisory R-2.5 */

/* 4QA watchdog answer fields: the two MSBs select the rule, the low six bits carry the payload. */
#define PMIC_RAA27108X_WDT_4QA_TOKEN_POS                    (6U)
#define PMIC_RAA27108X_WDT_4QA_UPPER_MSK                    (0xC0U)
#define PMIC_RAA27108X_WDT_4QA_LOWER_MSK                    (0x3FU)

/* Pull-down enable flags. */
#define PMIC_RAA27108X_PULL_DOWN_EN_MASK_ALL /* PRQA S 1534 # Advisory R-2.5 */ \
    (((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN) |             \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN) |             \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN) |              \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN) |              \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN) |              \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN))

/* Pull-down disable flags. */
#define PMIC_RAA27108X_PULL_DOWN_DIS_MASK_ALL /* PRQA S 1534 # Advisory R-2.5 */ \
    (((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS) |             \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS) |             \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS) |              \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS) |              \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS) |              \
     ((uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS))

/* Number of pull-down configurable rails. */
#define PMIC_RAA27108X_PULL_DOWN_MAP_MAX                    (6U)

/* Number of fault status registers. */
#define PMIC_RAA27108X_FLT_COUNT_MAX                        (9U)

#define PMIC_RAA27108X_PORT                                 (0XFFFFFF00U)
#define PMIC_RAA27108X_FUSA_STATE_EN                        (1U)  /* PRQA S 1534 # Advisory R-2.5 */

/* Time from low-Iq mode exit to regulator slot 0 start-up */
#define PMIC_RAA27108X_LOW_IQ_STARTUP_DELAY_US              (50U) /* PRQA S 1534 # Advisory R-2.5 */

/* Disable response to INTB low assertion */
#define PMIC_RAA27108X_INTB_LOW_ASSERTION_DELAY_US          (1000U)

/* RSTB low assertion after INTB low assertion */
#define PMIC_RAA27108X_RSTB_LOW_ASSERTION_DELAY_US          (100U) /* PRQA S 1534 # Advisory R-2.5 */

/* PMIC OTP read, self test of internal logic and safety mechanisms (BIST) */
#define PMIC_RAA27108X_PMIC_SELF_TEST_DELAY_US              (3000U)

/* DCDC1 startup and stabilization */
#define PMIC_RAA27108X_DCDC1_STARTUP_DELAY_US               (1000U)

/* DCDC2 and LDO1-4 startup worst-case delay with zero slot timing (tREG1 + tREG2) */
#define PMIC_RAA27108X_REGULATOR_STARTUP_DELAY_US           (3500U)

/* Maximum total slot timing delay (3 slots * 5ms) */
#define PMIC_RAA27108X_SLOT_TIMING_MAX_DELAY_US             (15000U)

/* Regulators ON to INTB high (worst case = tracker mode) */
#define PMIC_RAA27108X_INTB_HIGH_DELAY_US                   (5000U)

/* Maximum regulator discharge wait time before restart */
#define PMIC_RAA27108X_DISCHARGE_BEFORE_RESTART_DELAY_US    (50000U)

/* Power-good wait after an output voltage change. It covers a possible Case 2 restart caused by the voltage step. */
#define PMIC_RAA27108X_VOUT_SETTLE_RESTART_US               (12000U)
#define PMIC_RAA27108X_VOUT_SETTLE_TIMEOUT_US               (PMIC_RAA27108X_DISCHARGE_BEFORE_RESTART_DELAY_US + \
                                                             PMIC_RAA27108X_VOUT_SETTLE_RESTART_US)
#define PMIC_RAA27108X_VOUT_SETTLE_POLL_US                  (1000U)

/* PRQA S 1534 ++ # Advisory R-2.5 */
/* Total delay: DeepSTOP/PSTBY exit -> VMONOUT DETECT (worst case) */
#define PMIC_RAA27108X_LOW_POWER_EXIT_DELAY_US   \
    (PMIC_RAA27108X_LOW_IQ_STARTUP_DELAY_US +    \
     PMIC_RAA27108X_DCDC1_STARTUP_DELAY_US +     \
     PMIC_RAA27108X_REGULATOR_STARTUP_DELAY_US + \
     PMIC_RAA27108X_SLOT_TIMING_MAX_DELAY_US +   \
     PMIC_RAA27108X_INTB_HIGH_DELAY_US)

/* PRQA S 1534 -- */

/* = 50 + 1000 + 3500 + 15000 + 5000 = 24550us about 25ms */

/* Total delay: EOT_ONLY/FAULTED exit -> VMONOUT DETECT (worst case) */
#define PMIC_RAA27108X_FULL_RESTART_DELAY_US      \
    (PMIC_RAA27108X_PMIC_SELF_TEST_DELAY_US +     \
     PMIC_RAA27108X_DCDC1_STARTUP_DELAY_US +      \
     PMIC_RAA27108X_REGULATOR_STARTUP_DELAY_US +  \
     PMIC_RAA27108X_INTB_LOW_ASSERTION_DELAY_US + \
     PMIC_RAA27108X_SLOT_TIMING_MAX_DELAY_US +    \
     PMIC_RAA27108X_INTB_HIGH_DELAY_US +          \
     PMIC_RAA27108X_DISCHARGE_BEFORE_RESTART_DELAY_US)

/* = 3000 + 1000 + 3500 + 1000 + 15000 + 5000 + 50000 = 78500us, about 79ms */

/* EOT entry timeout: worst-case power-down slot timing + regulator discharge + state-transition margin. */
#define PMIC_RAA27108X_EOT_ENTRY_TIMEOUT_US             \
    (PMIC_RAA27108X_SLOT_TIMING_MAX_DELAY_US +          \
     PMIC_RAA27108X_DISCHARGE_BEFORE_RESTART_DELAY_US + \
     PMIC_RAA27108X_STATE_FAST_TIMEOUT_US)

/* = 15000 + 50000 + 10000 = 75000us, about 75ms */

/* SST SPI safety check (PMIC_REQ_029): dummy SPI transactions on DATA_STORE. */
#ifndef PMIC_RAA27108X_DATA_STORE
 #define PMIC_RAA27108X_DATA_STORE                                     (0x020FU)
#endif
#ifndef PMIC_RAA27108X_HOST_MSGCNT
 #define PMIC_RAA27108X_HOST_MSGCNT                                    (0x0210U)
#endif
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_WRITE_FAULT_MSK              (0x01U) /* SPI_WRITE_FAULT_RECORD (RW0C) */
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_CRC_FAULT_MSK                (0x02U) /* SPI_CRC_FAULT_RECORD (RW0C) */
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_FAULT_MSK                    (0x03U)
#define PMIC_RAA27108X_SST_SPI_PATTERN_1                               (0xA5U)
#define PMIC_RAA27108X_SST_SPI_PATTERN_2                               (0x5AU)

/* DATA_STORE target writes in step 2, excluding SECURE_KEY unlocks */
#define PMIC_RAA27108X_SST_SPI_WRITE_COUNT                             (2U)

/* VMONB / ERRB / SSPB check when PMIC is already ACTIVE */
#define PMIC_RAA27108X_ACTIVE_VERIFY_TIMEOUT_US                        (10000U)
#ifndef PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_MSK

/* Trim / config shadow CRC recheck fault (RW0C) */
 #define PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_MSK    (0x04U)
#endif
#ifndef PMIC_RAA27108X_MON_TEST
 #define PMIC_RAA27108X_MON_TEST                                       (0x0240U)
#endif

/* MON_TEST.PARITY_REGS_FORCE_FAIL (PMIC_REQ_030) */
#define PMIC_RAA27108X_MON_TEST_PARITY_FORCE_FAIL_MSK                  (0x01U)
#define PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_MSK                 ( \
        PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_RECORD_MSK) /* FAULT_STATUS_7.RW_REG_FAULT_RECORD (RW0C), public in rm_pmic_raa27108x.h */
/* Max wait for RW_REG_FAULT_RECORD after force fail */
#define PMIC_RAA27108X_PARITY_TEST_TIMEOUT_US                          (1000U)

/* Poll period of the parity self-test */
#define PMIC_RAA27108X_PARITY_TEST_POLL_US                             (100U)

/* PMIC_REQ_033: max SST retries (total 3 attempts) */
#define PMIC_RAA27108X_SST_RETRY_MAX                                   (2U)

/* OPT_WDT_CONFIG1.OPT_SST_RESP: PMIC reaction when OPT_USE_SST_KICK = 1 and EXIT_SST is not
 * written before OPT_SST_TIMEOUT expires. */
#define PMIC_RAA27108X_SST_RESP_IGNORE                                 (0U) /* PRQA S 1534 # Advisory R-2.5 */ /* Case 0: stay in SST */
#define PMIC_RAA27108X_SST_RESP_CASE1                                  (1U) /* Case 1: RSTB cycled low, restart */
/* Case 2: RSTB and regulators cycled, restart */
#define PMIC_RAA27108X_SST_RESP_CASE2                                  (2U)
#define PMIC_RAA27108X_SST_RESP_CASE3                                  (3U) /* Case 3: FAULTED state */

/* Maximum time to wait for the PMIC to answer on SPI before the SST steps. */
/* Backward compatibility: accept the RAA271084 build-option name. */
#if !defined(PMIC_RAA27108X_SPI_READY_TIMEOUT_US) && defined(PMIC_RAA271084_SPI_READY_TIMEOUT_US)
 #define PMIC_RAA27108X_SPI_READY_TIMEOUT_US                           (PMIC_RAA271084_SPI_READY_TIMEOUT_US)
#endif
#ifndef PMIC_RAA27108X_SPI_READY_TIMEOUT_US

/* Can be overridden from the build options. */
 #define PMIC_RAA27108X_SPI_READY_TIMEOUT_US                           (10000U)
#endif

#define PMIC_RAA27108X_RESET_VALUE                                     (0x0U) /* PRQA S 1534 # Advisory R-2.5 */

/* Encoding tables for voltage thresholds */
#define PMIC_RAA27108X_THRESH_INVALID                                  (0xFFU)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef struct st_pmic_raa27108x_opt_shadow_reg_info /* PRQA S 3213, 1536 # Advisory R-2.4, Advisory R-2.4 */
{
    uint16_t reg;
    uint8_t  valid_mask;
} pmic_raa27108x_opt_shadow_reg_info_t;

/* Layout of one fault response field (OPT_FLT_RESP1-8, OPT_FLT_SHDN1/2, FAULT_RESP9). */
typedef struct st_pmic_raa27108x_flt_resp_field_info /* PRQA S 3213, 1536 # Advisory R-2.4, Advisory R-2.4 */
{
    uint16_t reg;                                    /* Register address */
    uint8_t  pos;                                    /* Field bit position */
    uint8_t  width;                                  /* Field mask before shift (0x01 or 0x03) */
    uint8_t  max_sel;                                /* Highest valid selection (enum value, KEEP = 0) */
    uint8_t  sel_offset;                             /* Field value = selection - 1 + sel_offset */
    bool     asil_d_only;                            /* Field exists on the ASIL-D variant only */
} pmic_raa27108x_flt_resp_field_info_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static fsp_err_t raa27108x_coremon_eot_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static void      raa27108x_ctrl_clear(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_dcdc_freq_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_ds_exit_bist_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_fault_resp_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_opt_field_add(uint32_t const  sel,
                                         uint32_t const  max_sel,
                                         uint8_t const   shift,
                                         uint8_t const   width,
                                         uint8_t * const p_mask,
                                         uint8_t * const p_value);
static fsp_err_t raa27108x_flt_resp_field_check(
    pmic_raa27108x_instance_ctrl_t const * const p_ctrl,
    pmic_raa27108x_flt_resp_field_t const        field,
    uint32_t const                               sel);
static fsp_err_t raa27108x_flt_resp_field_write(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    uint16_t const                         reg,
    uint8_t const                          mask,
    uint8_t const                          value);
static fsp_err_t raa27108x_opt_field_apply(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    uint16_t const                         reg,
    uint8_t const                          mask,
    uint8_t const                          value);
static fsp_err_t raa27108x_seq_slot_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_errb_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_ldo_mode_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_sst_timer_config(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_errb_per_select(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_delay_ms(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                    uint32_t                               msec);
static fsp_err_t raa27108x_delay_us(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                    uint32_t                               usec);
static fsp_err_t raa27108x_device_validate(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_ds_snapshot_restore(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_ds_snapshot_save(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_enter_active_state(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    bsp_io_port_pin_t const                external_pin,
    bool const                             restart);
static fsp_err_t raa27108x_pmic_off_restart(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    bsp_io_port_pin_t const                external_pin);
static fsp_err_t raa27108x_fault_map_validate(
    pmic_raa27108x_instance_ctrl_t const * const p_ctrl,
    pmic_fault_status_device_t const * const     p_fault);
static fsp_err_t raa27108x_get_configured_vout(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    pmic_raa27108x_vout_t                * p_vout,
    uint8_t                                output_count,
    pmic_raa27108x_output_t const * const  p_outputs);
static fsp_err_t raa27108x_get_state(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                     pmic_raa27108x_state_t * const         p_cur_state);
static fsp_err_t raa27108x_get_state_sync(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    pmic_raa27108x_state_t * const         p_cur_state);
static fsp_err_t raa27108x_kick_exit_sst(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_sst_restart_wait(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    uint32_t const                         timeout_us);
static uint32_t  raa27108x_sst_timeout_us(uint8_t const opt_wdt_config1);
static fsp_err_t raa27108x_lbist_wait_done(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static void raa27108x_open_rollback(
    pmic_raa27108x_instance_ctrl_t * const      p_ctrl,
    pmic_raa27108x_extended_cfg_t const * const p_extend);
static fsp_err_t raa27108x_opt_shadow_apply(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_opt_shadow_backup(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    uint16_t const                         reg);
static pmic_raa27108x_opt_shadow_reg_info_t const * raa27108x_opt_shadow_reg_info_get(uint16_t const reg);
static fsp_err_t                                    raa27108x_opt_shadow_readback_verify(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    uint16_t const                         reg,
    uint8_t const                          valid_mask,
    uint8_t const                          expected_value);
static fsp_err_t raa27108x_opt_shadow_restore(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_runtime_readback_verify(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    uint16_t const                         reg,
    uint8_t const                          valid_mask,
    uint8_t const                          expected_value);
static bool raa27108x_opt_shadow_target_crc_enable(
    pmic_raa27108x_extended_cfg_t const * const p_extend);
static fsp_err_t raa27108x_opt_shadow_validate(
    pmic_raa27108x_opt_shadow_cfg_t const * const p_opt_shadow);
static fsp_err_t raa27108x_pin_config_amux(
    pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
    pmic_raa27108x_amux_pin_config_t const * const p_config);
static fsp_err_t raa27108x_pin_config_intb(
    pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
    pmic_raa27108x_test_pin_config_t const * const p_config);
static fsp_err_t raa27108x_pin_config_rstb(
    pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
    pmic_raa27108x_test_pin_config_t const * const p_config);
static fsp_err_t raa27108x_pin_config_sspb(
    pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
    pmic_raa27108x_test_pin_config_t const * const p_config);
static fsp_err_t raa27108x_pin_config_test_mode(
    pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
    pmic_raa27108x_test_pin_layout_t const * const p_layout,
    pmic_raa27108x_test_pin_config_t const * const p_config);
static fsp_err_t raa27108x_pin_config_wdenb(
    pmic_raa27108x_instance_ctrl_t * const          p_ctrl,
    pmic_raa27108x_wdenb_pin_config_t const * const p_config);
static fsp_err_t raa27108x_amux_buf_offset_get(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    pmic_offset_t * const                  p_amux);
static fsp_err_t raa27108x_pmic_turnoff(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    pmic_raa27108x_off_mode_t              target_mode,
    bsp_io_port_pin_t const                external_pin);
static uint8_t raa27108x_protocol_crc8_sw(uint8_t const * const p_data,
                                          uint32_t const        length);
static fsp_err_t raa27108x_protocol_detect(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_protocol_mode_set(
    pmic_raa27108x_instance_ctrl_t * const p_ctrl,
    bool const                             target_crc);
static fsp_err_t raa27108x_protocol_crc_calculate( /* PRQA S 3673 # Advisory R-8.13 */
    pmic_raa27108x_protocol_t * const p_protocol,
    uint8_t const * const             p_data,
    uint32_t const                    length,
    uint8_t * const                   p_crc);
static fsp_err_t raa27108x_protocol_read(          /* PRQA S 3673 # Advisory R-8.13 */
    pmic_raa27108x_protocol_t * const p_protocol,
    uint16_t const                    reg,
    uint8_t * const                   p_data);
static fsp_err_t raa27108x_protocol_write_raw(     /* PRQA S 3673 # Advisory R-8.13 */
    pmic_raa27108x_protocol_t * const p_protocol,
    uint16_t const                    reg,
    uint8_t const                     data);
static fsp_err_t raa27108x_protocol_write_bad_crc( /* PRQA S 3673 # Advisory R-8.13 */
    pmic_raa27108x_protocol_t * const p_protocol,
    uint16_t const                    reg,
    uint8_t const                     data);
static fsp_err_t raa27108x_read_fusa_state(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                           pmic_raa27108x_fusa_state_t * const    p_state);
static fsp_err_t raa27108x_read_sequencer_state(pmic_raa27108x_instance_ctrl_t * const   p_ctrl,
                                                pmic_raa27108x_sequencer_state_t * const p_seq_state);
static fsp_err_t raa27108x_register_read(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                         uint16_t const                         reg,
                                         uint8_t * const                        p_data);
static fsp_err_t raa27108x_register_rmw(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                        uint16_t const                         reg,
                                        uint8_t const                          mask,
                                        uint8_t const                          value);
static bool raa27108x_secure_unlock_required(pmic_raa27108x_instance_ctrl_t const * const p_ctrl,
                                             uint16_t const                               reg);
static uint8_t raa27108x_register_write_count(pmic_raa27108x_instance_ctrl_t const * const p_ctrl,
                                              uint16_t const                               reg);
static fsp_err_t raa27108x_register_write(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                          uint16_t const                         reg,
                                          uint8_t const                          data);
static fsp_err_t raa27108x_restore_transparent_mode(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_state_transition_cleanup(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                    fsp_err_t const                        transition_err);
static fsp_err_t raa27108x_set_configured_vout(pmic_raa27108x_instance_ctrl_t * const  p_ctrl,
                                               pmic_output_voltage_cfg_t const * const p_cfg,
                                               uint8_t * const                         p_changed_mask);
static fsp_err_t raa27108x_vout_settle_wait(pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint8_t changed_mask);
static fsp_err_t raa27108x_set_output_pull_down(pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint32_t pd_value);
static fsp_err_t raa27108x_set_spread_spectrum_algorithm(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                         pmic_raa27108x_algorithm_t             spread_spectrum_mode);
static fsp_err_t raa27108x_set_state(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                     pmic_raa27108x_state_t const           target_state,
                                     bsp_io_port_pin_t const                external_pin);
static fsp_err_t raa27108x_set_threshold_vout(pmic_raa27108x_instance_ctrl_t * const    p_ctrl,
                                              pmic_raa27108x_vout_thresh_info_t const * threshold,
                                              pmic_raa27108x_output_t                   output);
static fsp_err_t raa27108x_sst_check(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_sst_spi_check(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_sst_bist_check(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_sst_parity_check(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_sst_rail_pg_check(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_rstb_cnt_check(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_secure_key_unlock(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_spi_ready_wait(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                          uint32_t const                         timeout_us,
                                          bool const                             resync);
static fsp_err_t raa27108x_active_verify(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static void      raa27108x_timer_callback(timer_callback_args_t * p_args);
static fsp_err_t raa27108x_vmonb_config(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_vmonb_per_select(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_wait_errb_high(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                          uint32_t * const                       p_remaining_us);
static fsp_err_t raa27108x_wait_pin(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                    uint32_t * const                       p_remaining_us,
                                    pmic_raa27108x_check_pin_t             pin_check);
static fsp_err_t raa27108x_wait_state(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                      uint32_t                               timeout_us,
                                      pmic_raa27108x_state_t const           target_state);
static fsp_err_t raa27108x_wait_vmonb_high(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                           uint32_t * const                       p_remaining_us);
static uint8_t   raa27108x_wdt_16qa_answer_calculate(uint8_t lfsr, uint8_t answer_index);
static uint8_t   raa27108x_wdt_4qa_answer_calculate(uint8_t lfsr);
static fsp_err_t raa27108x_wdt_config_validate(pmic_raa27108x_wdt_generated_cfg_t const * const p_cfg,
                                               pmic_wdt_mode_t const * const                    p_runtime);
static fsp_err_t raa27108x_wdt_configure_registers(pmic_raa27108x_instance_ctrl_t * const           p_ctrl,
                                                   pmic_raa27108x_wdt_generated_cfg_t const * const p_cfg,
                                                   pmic_wdt_mode_t const * const                    p_runtime);
static fsp_err_t raa27108x_wdt_kick(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_wdt_running_verify(pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                              bool const                             expected_running);
static fsp_err_t raa27108x_wdt_start(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t raa27108x_wdt_stop(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static void      rm_pmic_raa27108x_external_pincfg(bsp_io_port_pin_t pin, uint32_t cfg);
static fsp_err_t raa27108x_clear_all_fault(pmic_raa27108x_instance_ctrl_t * const p_ctrl);
static fsp_err_t pmic_raa27108x_encode_threshold(const uint8_t (*table)[2],
                                                 uint8_t   table_size,
                                                 uint8_t   user_value,
                                                 bool      is_dcdc1,
                                                 uint8_t * p_reg_value);
static fsp_err_t raa27108x_test_pin_write(pmic_raa27108x_instance_ctrl_t * const   p_ctrl,
                                          pmic_raa27108x_test_pin_layout_t const * p_layout,
                                          pmic_raa27108x_pin_cfg_mode_t            mode,
                                          uint8_t                                  test_data);
static fsp_err_t raa27108x_pin_dir_config(pmic_raa27108x_instance_ctrl_t * const p_ctrl);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

static uint32_t const g_raa27108x_wdt_tick_us[] = /* PRQA S 3218 # Advisory R-8.9 */
{
    RAA27108X_WDT_TICK_10_US,
    RAA27108X_WDT_TICK_100_US,
    RAA27108X_WDT_TICK_1_MS,
    RAA27108X_WDT_TICK_10_MS,
    RAA27108X_WDT_TICK_100_MS,
    RAA27108X_WDT_TICK_1_SEC
};

static uint8_t const g_raa27108x_wdt_16qa_answer[RAA27108X_WDT_16QA_TOKEN_COUNT][RAA27108X_WDT_16QA_INDEX_COUNT] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {0x00U, 0xF0U, 0x0FU, 0xFFU}, {0x4FU, 0xBFU, 0x40U, 0xB0U},
    {0x16U, 0xE6U, 0x19U, 0xE9U}, {0x59U, 0xA9U, 0x56U, 0xA6U},
    {0x8AU, 0x7AU, 0x85U, 0x75U}, {0xC5U, 0x35U, 0xCAU, 0x3AU},
    {0x9CU, 0x6CU, 0x93U, 0x63U}, {0xD3U, 0x23U, 0xDCU, 0x2CU},
    {0x2DU, 0xDDU, 0x22U, 0xD2U}, {0x62U, 0x92U, 0x6DU, 0x9DU},
    {0x3BU, 0xCBU, 0x34U, 0xC4U}, {0x74U, 0x84U, 0x7BU, 0x8BU},
    {0xA7U, 0x57U, 0xA8U, 0x58U}, {0xE8U, 0x18U, 0xE7U, 0x17U},
    {0xB1U, 0x41U, 0xBEU, 0x4EU}, {0xFEU, 0x0EU, 0xF1U, 0x01U},
};

/* Warning threshold encoding: [enum value][0 = DCDC1, 1 = regular rail] */
static const uint8_t g_warn_thresh_encoding[][2] =                                    /* PRQA S 3218 # Advisory R-8.9 */
{
    /* { DCDC1, REGULAR } */
    {0U,
     0U},                                                                             /* WARN_THRESH_4  */
    {1U,
     PMIC_RAA27108X_THRESH_INVALID},                                                  /* WARN_THRESH_6  */
    {2U,
     1U},                                                                             /* WARN_THRESH_8  */
    {PMIC_RAA27108X_THRESH_INVALID,
     2U},                                                                             /* WARN_THRESH_12 */
};

/* Severe threshold encoding: [enum value][0 = DCDC1, 1 = regular rail] */
static const uint8_t g_sev_thresh_encoding[][2] =                                     /* PRQA S 3218 # Advisory R-8.9 */
{
    /* { DCDC1, REGULAR } */
    {0U,
     PMIC_RAA27108X_THRESH_INVALID},                                                  /* SEV_THRESH_8  */
    {1U,
     0U},                                                                             /* SEV_THRESH_10 */
    {PMIC_RAA27108X_THRESH_INVALID,
     1U},                                                                             /* SEV_THRESH_14 */
};
static pmic_raa27108x_opt_shadow_reg_info_t const g_raa27108x_opt_shadow_reg_info[] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {PMIC_RAA27108X_OPT_SEQ_CTRL,
     0x10U},
    {PMIC_RAA27108X_OPT_SLOT_TIME,
     0x3FU},
    {PMIC_RAA27108X_OPT_SLOT_DCDC,
     0x03U},
    {PMIC_RAA27108X_OPT_SLOT_LDO,
     0xFFU},
    {PMIC_RAA27108X_OPT_HP,
     0x3EU},
    {PMIC_RAA27108X_OPT_DS,
     0x3EU},
    {PMIC_RAA27108X_OPT_TOFF_TIME,
     0x3EU},
    {PMIC_RAA27108X_OPT_ERRB_CTRL1,
     0xDFU},
    {PMIC_RAA27108X_OPT_VMONB_CTRL1,
     0x9FU},
    {PMIC_RAA27108X_OPT_WDT_CONFIG1,
     0xFFU},
    {PMIC_RAA27108X_OPT_FLT_RESP1,
     0xFFU},
    {PMIC_RAA27108X_OPT_FLT_RESP2,
     0xFDU},
    {PMIC_RAA27108X_OPT_FLT_RESP3,
     0x0FU},
    {PMIC_RAA27108X_OPT_FLT_RESP4,
     0xDDU},
    {PMIC_RAA27108X_OPT_FLT_RESP5,
     0xDDU},
    {PMIC_RAA27108X_OPT_FLT_RESP6,
     0x3FU},
    {PMIC_RAA27108X_OPT_FLT_RESP7,
     0xFFU},
    {PMIC_RAA27108X_OPT_FLT_RESP8,
     0xDFU},
    {PMIC_RAA27108X_OPT_FLT_SHDN1,
     0x33U},
    {PMIC_RAA27108X_OPT_FLT_SHDN2,
     0xFFU},
    {PMIC_RAA27108X_OPT_INTB_MASK1,
     0xFFU},
    {PMIC_RAA27108X_OPT_INTB_MASK2,
     0xFFU},
    {PMIC_RAA27108X_OPT_INTB_MASK3,
     0xFFU},
    {PMIC_RAA27108X_OPT_INTB_MASK4,
     0xFFU},
    {PMIC_RAA27108X_OPT_SSPB_MASK1,
     0xFFU},
    {PMIC_RAA27108X_OPT_SSPB_MASK2,
     0xFFU},
    {PMIC_RAA27108X_OPT_SSPB_MASK3,
     0xFFU},
    {PMIC_RAA27108X_OPT_SSPB_MASK5,
     0x03U},
    {PMIC_RAA27108X_OPT_VOUT,
     0x3CU},
    {PMIC_RAA27108X_OPT_FB1_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_FB2_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_LDO1_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_LDO2_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_LDO3_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_LDO4_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_COREMON_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_LDO0_THRESH,
     0xF5U},
    {PMIC_RAA27108X_OPT_FAULT_DLY1,
     0xFFU},
    {PMIC_RAA27108X_OPT_FAULT_DLY2,
     0xFFU},
    {PMIC_RAA27108X_OPT_FAULT_DLY3,
     0xFFU},
    {PMIC_RAA27108X_OPT_FAULT_DLY4,
     0xFFU},
    {PMIC_RAA27108X_OPT_FAULT_DLY5,
     0xFFU},
    {PMIC_RAA27108X_OPT_DEV_MODE1,
     0xF7U},
    {PMIC_RAA27108X_OPT_DEV_MODE2,
     0xFFU},
    {PMIC_RAA27108X_OPT_DEV_MODE3,
     0xF5U},
    {PMIC_RAA27108X_OPT_WAIT_DISCHG1,
     0x0FU},
    {PMIC_RAA27108X_OPT_WAIT_DISCHG2,
     0xFFU},
    {PMIC_RAA27108X_OPT_PD_CTRL,
     0x3FU},

    /* Bit 5 is reserved but must stay 1. The shadow apply forces it, so a value with bit 5 set is accepted. */
    {PMIC_RAA27108X_OPT_STATE_CTRL,
     0xFCU},
    {PMIC_RAA27108X_OPT_SS,
     0x07U},
    {PMIC_RAA27108X_OPT_WDENB_CTRL,
     0x01U},
    {PMIC_RAA27108X_OPT_PG_CTRL,
     0x7FU},

    /* OPT_AMUX_BUF_OFFSET is read-only, so it has no shadow entry. */
    {PMIC_RAA27108X_OPT_CALIB_OSC32K,
     0x07U},
    {PMIC_RAA27108X_OPT_VDDIO,
     0x3FU},
};

/* Test-mode capable output pins, shared by Open and PinConfig */
#define RAA27108X_TEST_PIN_INTB    (0U)
#define RAA27108X_TEST_PIN_RSTB    (1U)
#define RAA27108X_TEST_PIN_SSPB    (2U)
#define RAA27108X_TEST_PIN_NUM     (3U)
static const pmic_raa27108x_test_pin_layout_t g_raa27108x_test_pin_layouts[RAA27108X_TEST_PIN_NUM] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {
        .reg       = PMIC_RAA27108X_INTB_PIN_CTRL,
        .en_pos    = PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_EN_POS,
        .en_mask   = PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_EN_MSK,
        .data_pos  = PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_DATA_POS,
        .data_mask = PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_DATA_MSK,
    },
    {
        .reg       = PMIC_RAA27108X_RSTB_PIN_CTRL,
        .en_pos    = PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_EN_POS,
        .en_mask   = PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_EN_MSK,
        .data_pos  = PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_DATA_POS,
        .data_mask = PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_DATA_MSK,
    },
    {
        .reg       = PMIC_RAA27108X_SSPB_PIN_CTRL,
        .en_pos    = PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_EN_POS,
        .en_mask   = PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_EN_MSK,
        .data_pos  = PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_DATA_POS,
        .data_mask = PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_DATA_MSK,
    },
};

/* Fault response field layout, indexed by pmic_raa27108x_flt_resp_field_t (PMIC_REQ_023). */
static pmic_raa27108x_flt_resp_field_info_t const g_raa27108x_flt_resp_field_info[PMIC_RAA27108X_FLT_RESP_FIELD_MAX] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {PMIC_RAA27108X_OPT_FLT_RESP1, PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VBAT_BELOW_2P5V_FLT_RESP_POS, 0x01U,
     2U, 0U, false},                                                                                                   /* vbat_uvlo_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP1, PMIC_RAA27108X_OPT_FLT_RESP1_OPT_REG_CHK_FLT_RESP_POS,         0x03U,
     4U, 0U, false},                                                                                                   /* reg_chk_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP1, PMIC_RAA27108X_OPT_FLT_RESP1_OPT_SYSCLK_RESP_POS,              0x01U,
     2U, 0U, false},                                                                                                   /* sysclk_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP1, PMIC_RAA27108X_OPT_FLT_RESP1_OPT_ERRB_RESP_POS,                0x03U,
     4U, 0U, false},                                                                                                   /* errb_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP1, PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VMONB_RESP_POS,               0x03U,
     4U, 0U, false},                                                                                                   /* vmonb_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP2, PMIC_RAA27108X_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_POS,           0x03U,
     4U, 0U, false},                                                                                                   /* vddio_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP2, PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_POS,           0x03U,
     4U, 0U,
     true},                                                                                                            /* dcdc1_oc2_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP2, PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_POS,      0x03U,
     4U, 0U,
     false},                                                                                                           /* dcdc1_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP2, PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_POS,     0x01U,
     2U, 0U,
     false},                                                                                                           /* dcdc1_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP3, PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_POS,      0x03U,
     4U, 0U,
     false},                                                                                                           /* dcdc2_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP3, PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_POS,     0x03U,
     4U, 0U,
     false},                                                                                                           /* dcdc2_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP4, PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_POS,       0x03U,
     4U, 0U,
     false},                                                                                                           /* ldo2_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP4, PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo2_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP4, PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_POS,       0x03U,
     4U, 0U,
     false},                                                                                                           /* ldo1_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP4, PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo1_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP5, PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_POS,       0x03U,
     4U, 0U,
     false},                                                                                                           /* ldo4_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP5, PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo4_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP5, PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_POS,       0x03U,
     4U, 0U,
     false},                                                                                                           /* ldo3_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP5, PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo3_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP6, PMIC_RAA27108X_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_POS,            0x03U,
     4U, 0U,
     false},                                                                                                           /* tsd_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP6, PMIC_RAA27108X_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_POS,           0x03U,
     2U, 2U,
     false},                                                                                                           /* dcdc2_oc2_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP6, PMIC_RAA27108X_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_POS,        0x03U,
     4U, 0U,
     false},                                                                                                           /* arch_mon_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP7, PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_POS,      0x03U,
     4U, 0U,
     true},                                                                                                            /* coremon_sev_uv_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP7, PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_POS,      0x03U,
     4U, 0U,
     true},                                                                                                            /* coremon_sev_ov_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP7, PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_POS,          0x03U,
     4U, 0U,
     true},                                                                                                            /* coremon_warn_uv_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP7, PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_POS,          0x03U,
     4U, 0U,
     true},                                                                                                            /* coremon_warn_ov_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP8, PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_POS,       0x03U,
     4U, 0U,
     false},                                                                                                           /* ldo0_sev_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP8, PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo0_warn_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP8, PMIC_RAA27108X_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_POS,            0x03U,
     4U, 0U,
     false},                                                                                                           /* sspb_resp */
    {PMIC_RAA27108X_OPT_FLT_RESP8, PMIC_RAA27108X_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_POS,            0x03U,
     4U, 0U,
     false},                                                                                                           /* rstb_resp */
    {PMIC_RAA27108X_OPT_FLT_SHDN1, PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_POS,            0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo4_tsd_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN1, PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_POS,            0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo3_tsd_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN1, PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* dcdc2_sev_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN1, PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_POS,     0x01U,
     2U, 0U,
     false},                                                                                                           /* dcdc2_warn_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_POS,       0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo4_sev_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo4_warn_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_POS,       0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo3_sev_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo3_warn_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_POS,       0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo2_sev_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo2_warn_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_POS,       0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo1_sev_shdn */
    {PMIC_RAA27108X_OPT_FLT_SHDN2, PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_POS,      0x01U,
     2U, 0U,
     false},                                                                                                           /* ldo1_warn_shdn */
    {PMIC_RAA27108X_FAULT_RESP9,   PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_POS,              0x03U,
     4U, 0U,
     false},                                                                                                           /* manual_fault_resp */
};

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* Device API tables (g_pmic_device_on_<device>) are owned by the device implementations. */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_PMIC_RAA27108X
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open the RAA27108X device driver.
 *
 * Opens the lower layers, detects the current SPI frame format and validates the device ID before any register write.
 * The configured protocol CRC mode and DCDC switching frequency are then applied.
 *
 * @note FAULT_RESP9 is not restored by Close because a full-byte restore could trigger MANUAL_FAULT.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA27108X control block.
 * @param[in]  p_cfg                   Pointer to the RAA27108X device configuration.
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
fsp_err_t rm_pmic_raa27108x_open (pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t      * p_ctrl   = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_extended_cfg_t const * p_extend = (pmic_raa27108x_extended_cfg_t const *) p_cfg->p_extend;   /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN != p_ctrl->open, (FSP_ERR_ALREADY_OPEN));                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_transport_instance);                                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_transport_instance->p_api);                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_transport_instance->p_ctrl);                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_transport_instance->p_cfg);                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_timer_instance);                                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_timer_instance->p_api);                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_timer_instance->p_ctrl);                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_timer_instance->p_cfg);                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_extend->p_wdt_extended_cfg);                                                           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_transport_instance->p_api->open, (FSP_ERR_UNSUPPORTED));               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_transport_instance->p_api->close, (FSP_ERR_UNSUPPORTED));              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_transport_instance->p_api->transfer, (FSP_ERR_UNSUPPORTED));           /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->open, (FSP_ERR_UNSUPPORTED));                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->close, (FSP_ERR_UNSUPPORTED));                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->start, (FSP_ERR_UNSUPPORTED));                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->stop, (FSP_ERR_UNSUPPORTED));                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->periodSet, (FSP_ERR_UNSUPPORTED));              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->infoGet, (FSP_ERR_UNSUPPORTED));                /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->statusGet, (FSP_ERR_UNSUPPORTED));              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(NULL != p_extend->p_timer_instance->p_api->callbackSet, (FSP_ERR_UNSUPPORTED));            /* PRQA S 3432 # Advisory R-20.7 */
#endif

    bool const opt_shadow_target_crc_enable = raa27108x_opt_shadow_target_crc_enable(p_extend);
    bool const crc_required                 = p_extend->crc_enable || opt_shadow_target_crc_enable;

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    if (crc_required)
    {
        /* Protocol CRC requires a hardware CRC instance. */
        FSP_ERROR_RETURN(NULL != p_extend->p_crc_instance, (FSP_ERR_INVALID_ARGUMENT));              /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_extend->p_crc_instance->p_api, (FSP_ERR_INVALID_ARGUMENT));       /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ASSERT(NULL != p_extend->p_crc_instance->p_ctrl);                                        /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ASSERT(NULL != p_extend->p_crc_instance->p_cfg);                                         /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_extend->p_crc_instance->p_api->open, (FSP_ERR_UNSUPPORTED));      /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_extend->p_crc_instance->p_api->close, (FSP_ERR_UNSUPPORTED));     /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(NULL != p_extend->p_crc_instance->p_api->calculate, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */
    }
#endif

    /* the CRC instance is dereferenced below (open/close/calculate). Keep this check also when parameter
     * checking is disabled to avoid a NULL pointer access. */
    if (crc_required)
    {
        FSP_ERROR_RETURN((NULL != p_extend->p_crc_instance) && (NULL != p_extend->p_crc_instance->p_api), /* PRQA S 3432 # Advisory R-20.7 */
                         (FSP_ERR_INVALID_ARGUMENT));
    }

    p_ctrl->p_cfg = p_cfg;
    p_ctrl->protocol.p_transport_instance = p_extend->p_transport_instance;
    p_ctrl->protocol.p_crc_instance       = crc_required ? p_extend->p_crc_instance : NULL;

    bool const opt_shadow_enabled = (NULL != p_extend->p_opt_shadow_cfg) &&
                                    p_extend->p_opt_shadow_cfg->opt_shadow_config_enable;

    /* Start in a known-safe non-CRC frame mode until OPT_DEV_MODE1 is synchronized. */
    p_ctrl->protocol.crc_enable = false;

    fsp_err_t err = p_extend->p_transport_instance->p_api->open(p_extend->p_transport_instance->p_ctrl,
                                                                p_extend->p_transport_instance->p_cfg);
    if (FSP_SUCCESS != err)
    {
        raa27108x_ctrl_clear(p_ctrl);

        return err;
    }

    if (crc_required)
    {
        err = p_extend->p_crc_instance->p_api->open(p_extend->p_crc_instance->p_ctrl, p_extend->p_crc_instance->p_cfg);
        if (FSP_SUCCESS != err)
        {
            (void) p_extend->p_transport_instance->p_api->close(p_extend->p_transport_instance->p_ctrl);
            raa27108x_ctrl_clear(p_ctrl);

            return err;
        }

        p_ctrl->crc_open = true;
    }

    err =
        p_extend->p_timer_instance->p_api->open(p_extend->p_timer_instance->p_ctrl, p_extend->p_timer_instance->p_cfg);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    p_ctrl->timer_open = true;

    err = p_extend->p_timer_instance->p_api->callbackSet(p_extend->p_timer_instance->p_ctrl,
                                                         &raa27108x_timer_callback,
                                                         p_ctrl,
                                                         NULL);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Synchronize the SPI frame format with the PMIC before any other access: the PMIC may still be in CRC mode
     * (OPT_SPI_CRC = 1) from a previous session, e.g. after an MCU-only reset. */
    err = raa27108x_protocol_detect(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* validate the device (DEV_ID) before anything is written to it (OPT shadow, OPT_DEV_MODE1...). */
    err = raa27108x_device_validate(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    if (opt_shadow_enabled)
    {
        err = raa27108x_opt_shadow_apply(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            raa27108x_open_rollback(p_ctrl, p_extend);

            return err;
        }
    }

    /* Switch the PMIC to the configured protocol CRC mode. Both directions are supported. */
    err = raa27108x_protocol_mode_set(p_ctrl, opt_shadow_target_crc_enable);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* RSTB startup counter check (PMIC_REQ_049). */
    err = raa27108x_rstb_cnt_check(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Step 1: ERRB configuration / period -> OPT_ERRB_CTRL1. Fault response is handled by the fault response
     * block. */
    err = raa27108x_errb_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Step 2: VMONB configuration / period -> OPT_VMONB_CTRL1. Fault response is handled by the fault response
     * block. */
    err = raa27108x_vmonb_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Step 3: select the ERRB and VMONB monitoring periods.
     * This is done after the OPT writes because those writes switch the monitors back to PER1. Pin checks are left
     * to the state transition. */
    err = raa27108x_errb_per_select(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    err = raa27108x_vmonb_per_select(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Step 4: DeepSTOP exit BIST -> OPT_STATE_CTRL.OPT_DS_EXIT_BIST. KEEP = not written.
     * Mutually exclusive with the OPT Shadow OPT_STATE_CTRL raw entry (MDF constraint). */
    err = raa27108x_ds_exit_bist_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Step 5: apply the fault response and power sequencer slot settings. KEEP fields are not written. */
    err = raa27108x_fault_resp_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    err = raa27108x_seq_slot_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Apply the LDO3/LDO4 operating mode. KEEP is not written. */
    err = raa27108x_ldo_mode_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Apply the SST timer settings. KEEP fields are not written. */
    err = raa27108x_sst_timer_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Apply runtime settings only to a validated device. */
    err = raa27108x_coremon_eot_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    /* Apply DCDC1/DCDC2 switching frequency selection (SEL_DEV_MODE1). */
    err = raa27108x_dcdc_freq_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    err = raa27108x_pin_dir_config(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    err = raa27108x_clear_all_fault(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        raa27108x_open_rollback(p_ctrl, p_extend);

        return err;
    }

    p_ctrl->open = RAA27108X_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Close the RAA27108X device driver.
 *
 * Restores the OPT shadow values applied in Open and closes the lower layers. If any step fails, the first error is
 * returned and the driver stays open.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Device was closed.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                            First OPT shadow restore, timer, CRC, or transport lower-layer close error.
 **********************************************************************************************************************/
fsp_err_t rm_pmic_raa27108x_close (pmic_device_ctrl_t * const p_api_ctrl)                    /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                    /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t first_err = FSP_SUCCESS;
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (p_ctrl->opt_shadow_applied)
    {
        first_err = raa27108x_opt_shadow_restore(p_ctrl);
    }

    if (p_ctrl->timer_open && (NULL != p_extend->p_timer_instance) && (NULL != p_extend->p_timer_instance->p_api))
    {
        fsp_err_t const timer_err = p_extend->p_timer_instance->p_api->close(p_extend->p_timer_instance->p_ctrl);
        if ((FSP_SUCCESS == first_err) && (FSP_SUCCESS != timer_err))
        {
            first_err = timer_err;
        }
    }

    if (p_ctrl->crc_open && (NULL != p_ctrl->protocol.p_crc_instance) &&
        (NULL != p_ctrl->protocol.p_crc_instance->p_api))
    {
        fsp_err_t const crc_err =
            p_ctrl->protocol.p_crc_instance->p_api->close(p_ctrl->protocol.p_crc_instance->p_ctrl);

        if ((FSP_SUCCESS == first_err) && (FSP_SUCCESS != crc_err))
        {
            first_err = crc_err;
        }
    }

    /* Keep transport available until dependent resources are closed. */
    fsp_err_t const transport_err =
        p_ctrl->protocol.p_transport_instance->p_api->close(p_ctrl->protocol.p_transport_instance->p_ctrl);

    if ((FSP_SUCCESS == first_err) && (FSP_SUCCESS != transport_err))
    {
        first_err = transport_err;
    }

    /* A failed Close keeps the driver open: the control block is cleared only when every restore and close
     * operation succeeded. */
    if (FSP_SUCCESS == first_err)
    {
        raa27108x_ctrl_clear(p_ctrl);
    }

    return first_err;
}

/*******************************************************************************************************************//**
 * @brief Read selected RAA27108X fault record registers.
 *
 * @param[in]      p_api_ctrl          Pointer to the RAA27108X control block.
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
fsp_err_t rm_pmic_raa27108x_fault_status_get (pmic_device_ctrl_t * const  p_api_ctrl,
                                              pmic_fault_status_t * const p_status)          /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status);                                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status->p_fault_info);                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U != p_status->fault_count, (FSP_ERR_INVALID_ARGUMENT));               /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                    /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = FSP_SUCCESS;
    uint8_t   raw = 0U;
    pmic_fault_status_device_t * p_fault = NULL;

    for (uint32_t i = 0U; i < p_status->fault_count; i++)
    {
        err = raa27108x_fault_map_validate(p_ctrl, &p_status->p_fault_info[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    for (uint32_t i = 0U; i < p_status->fault_count; i++)
    {
        p_fault = &p_status->p_fault_info[i];
        raw     = 0U;
        err     = raa27108x_register_read(p_ctrl, p_fault->fault_status, &raw);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        p_fault->fault_current = (uint8_t) (raw & (uint8_t) p_fault->fault_status_mask);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Clear selected RAA27108X fault record bits.
 *
 * RAA27108X fault records use RW0C behavior. The driver writes 0 only to the caller-selected bits, then reads the
 * selected fault records back into the caller buffer for self-check. If the underlying fault condition is still
 * present,
 * the fault record can remain set after this command succeeds.
 *
 * @param[in]     p_api_ctrl           Pointer to the RAA27108X control block.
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
fsp_err_t rm_pmic_raa27108x_clear_faults (pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status->p_fault_info);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U != p_status->fault_count, (FSP_ERR_INVALID_ARGUMENT));                                         /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                           /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                              /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = FSP_SUCCESS;
    uint8_t   raw = 0U;

    for (uint32_t i = 0U; i < p_status->fault_count; i++)
    {
        err = raa27108x_fault_map_validate(p_ctrl, &p_status->p_fault_info[i]);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* Fault records use RW0C semantics. */
    for (uint32_t i = 0U; i < p_status->fault_count; i++)
    {
        pmic_fault_status_device_t const * const p_fault = &p_status->p_fault_info[i];
        uint8_t const clear_data = (uint8_t) ~(uint8_t) p_fault->fault_status_mask;

        err = raa27108x_register_write(p_ctrl, p_fault->fault_status, clear_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    for (uint32_t i = 0U; i < p_status->fault_count; i++)
    {
        pmic_fault_status_device_t * const p_fault = &p_status->p_fault_info[i];
        raw = 0U;
        err = raa27108x_register_read(p_ctrl, p_fault->fault_status, &raw);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        p_fault->fault_current = (uint8_t) (raw & (uint8_t) p_fault->fault_status_mask);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Configure or stop the RAA27108X watchdog.
 *
 * Generated settings select the watchdog mode and fault responses. The runtime setting selects the lower and upper
 * window counts and whether the watchdog is enabled.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA27108X control block.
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
fsp_err_t rm_pmic_raa27108x_configure_wdt (pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;                                         /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_wdt_generated_cfg_t const * p_wdt_cfg = p_extend->p_wdt_extended_cfg;

    if (false == p_cfg->enable_wdt)
    {
        return raa27108x_wdt_stop(p_ctrl);
    }

    fsp_err_t err = raa27108x_wdt_config_validate(p_wdt_cfg, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_wdt_stop(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_wdt_configure_registers(p_ctrl, p_wdt_cfg, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_wdt_start(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        (void) raa27108x_wdt_stop(p_ctrl);

        return err;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Refresh the active RAA27108X watchdog.
 *
 * Basic mode writes the fixed kick value. Q&A modes read the WDT LFSR and write the answer expected by the PMIC.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA27108X control block.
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
fsp_err_t rm_pmic_raa27108x_trigger_wwdt (pmic_device_ctrl_t * const p_api_ctrl)             /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                    /* PRQA S 3432 # Advisory R-20.7 */
#endif

    return raa27108x_wdt_kick(p_ctrl);
}

/*******************************************************************************************************************//**
 * @brief Read one byte from an RAA27108X register.
 *
 * @warning Raw register access. The caller must interpret the register contents.
 *
 * @warning The driver APIs are not reentrant. Calls for one instance must be serialized by the application.
 *
 * @param[in]   p_api_ctrl             Pointer to the RAA27108X control block.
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
fsp_err_t rm_pmic_raa27108x_read (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_data);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                            /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* the SPI frame carries a 10-bit address, a larger address would wrap silently. Always checked. */
    FSP_ERROR_RETURN(reg <= RAA27108X_PROTOCOL_ADDR_MAX, (FSP_ERR_INVALID_ARGUMENT));                                /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_register_read(p_ctrl, reg, p_data);
}

/*******************************************************************************************************************//**
 * @brief Read one RAA27108x power-good snapshot for the selected rails.
 *
 * @param[in,out] p_api_ctrl Pointer to the RAA27108x control block.
 * @param[in,out] p_status   Selected rail mask and resulting power-good mask.
 *
 * @retval FSP_SUCCESS       Register read succeeded, selected rails may still be not good.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN  Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The register address is outside the protocol range.
 * @retval FSP_ERR_INVALID_DATA Invalid protocol response or register data.
 * @retval FSP_ERR_ABORTED   A lower-layer transfer was aborted.
 * @return                  Register access error from the transport layer.
 *
 * @note The result is updated only after a successful read. A disabled rail with its PG bit clear is reported as
 *       not good, this operation does not read the sequencer state.
 **********************************************************************************************************************/
fsp_err_t rm_pmic_raa27108x_power_good_status_get (pmic_device_ctrl_t * const       p_api_ctrl,
                                                   pmic_power_good_status_t * const p_status)
{
    uint8_t         pg_status;
    fsp_err_t const err = rm_pmic_raa27108x_read(p_api_ctrl, PMIC_RAA27108X_PG_STATUS, &pg_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    p_status->good_mask = ((uint32_t) pg_status) & p_status->rail_mask;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write one byte to an RAA27108X register.
 *
 * This function writes one device register through the configured PMIC transport and active protocol settings.
 *
 * @param[in]  p_api_ctrl              Pointer to the RAA27108X control block.
 * @param[in]  reg                     Register address to write.
 * @param[in]  data                    Register value to write.
 *
 * @retval FSP_SUCCESS                 Register was written successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            Device is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Register address is outside the 10-bit address range, or an OPT_STATE_CTRL
 *                                     write clears reserved bit 5.
 * @retval FSP_ERR_UNSUPPORTED         The register is read-only (OPT_AMUX_BUF_OFFSET).
 * @retval FSP_ERR_INVALID_HW_CONDITION host_msgcnt_check is enabled and HOST_MSGCNT did not increase by the expected
 * write count.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                            Other transport-specific FSP error code.
 *
 * @warning This API provides raw register access. The caller must not write reserved bits unless the selected
 *          register definition explicitly allows it.
 **********************************************************************************************************************/
fsp_err_t rm_pmic_raa27108x_write (pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                               /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                      /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                         /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* the SPI frame carries a 10-bit address, a larger address would wrap silently. Always checked. */
    FSP_ERROR_RETURN(reg <= RAA27108X_PROTOCOL_ADDR_MAX, (FSP_ERR_INVALID_ARGUMENT));                             /* PRQA S 3432 # Advisory R-20.7 */

    /* OPT_AMUX_BUF_OFFSET is read-only. Always checked. */
    FSP_ERROR_RETURN(PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET != reg, (FSP_ERR_UNSUPPORTED));                           /* PRQA S 3432 # Advisory R-20.7 */

    /* Reserved bit 5 of OPT_STATE_CTRL must stay 1. Always checked. */
    FSP_ERROR_RETURN((PMIC_RAA27108X_OPT_STATE_CTRL != reg) || (0U != (data & RAA27108X_OPT_STATE_CTRL_BIT5_MSK)),
                     (FSP_ERR_INVALID_ARGUMENT));                                                                 /* PRQA S 3432 # Advisory R-20.7 */

    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;                                          /* PRQA S 0316 # Advisory R-11.5 */

    if (PMIC_RAA27108X_HOST_MSGCNT_CHECK_ENABLE != p_extend->host_msgcnt_check)
    {
        return raa27108x_register_write(p_ctrl, reg, data);
    }

    /* Capture the expected message count before writing because OPT_DEV_MODE1 can change secure access.
     * The 8-bit difference also handles counter wrap-around. */
    uint8_t const expected_writes = raa27108x_register_write_count(p_ctrl, reg);
    uint8_t       cnt_before      = 0U;
    uint8_t       cnt_after       = 0U;
    fsp_err_t     err             = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_HOST_MSGCNT, &cnt_before);

    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_write(p_ctrl, reg, data);
    }

    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_HOST_MSGCNT, &cnt_after);
    }

    if ((FSP_SUCCESS == err) && (expected_writes != (uint8_t) (cnt_after - cnt_before)))
    {
        err = FSP_ERR_INVALID_HW_CONDITION;
    }

    return err;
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
fsp_err_t rm_pmic_raa27108x_state_set (pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_config);                                                                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                           /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                              /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_state_t raa27108x_target_state = (pmic_raa27108x_state_t) (p_config->state);                        /* PRQA S 4342 # Advisory R-10.5 */
    bsp_io_port_pin_t      raa27108x_external_pin = (bsp_io_port_pin_t) (p_config->pin);                               /* PRQA S 4342 # Advisory R-10.5 */

    fsp_err_t err = raa27108x_set_state(p_ctrl, raa27108x_target_state, raa27108x_external_pin);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                                       /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read and decode the current RAA27108X operational state.
 *
 * @param[in,out] p_api_ctrl Pointer to the device control block validated by its device wrapper.
 * @param[out]    p_state    Decoded state, unchanged if a register read fails.
 *
 * @retval FSP_SUCCESS State decoded successfully, including UNKNOWN.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA Invalid register data or device configuration.
 * @retval FSP_ERR_ABORTED Register access was aborted.
 * @return             Register access error returned by the transport.
 **********************************************************************************************************************/
fsp_err_t rm_pmic_raa27108x_state_get (pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state)
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_state_t           state  = PMIC_RAA27108X_STATE_UNKNOWN;

    fsp_err_t const err = raa27108x_get_state(p_ctrl, &state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    *p_state = (uint32_t) state;

    return FSP_SUCCESS;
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
fsp_err_t rm_pmic_raa27108x_output_voltage_get (pmic_device_ctrl_t * const        p_api_ctrl,                    /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                                pmic_output_voltage_cfg_t * const p_cfg)                         /* PRQA S 3673 # Advisory R-8.13 */
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_rails);                                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_cfg->rail_count <= PMIC_RAA27108X_OUTPUT_MAX, (FSP_ERR_INVALID_ARGUMENT));                /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t cur_rail = PMIC_RAA27108X_RESET_VALUE; cur_rail < p_cfg->rail_count; cur_rail++)
    {
        FSP_ERROR_RETURN(PMIC_RAA27108X_OUTPUT_MAX > p_cfg->p_rails[cur_rail].rail, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
    }
#endif

    fsp_err_t               err        = FSP_SUCCESS;
    uint8_t                 rail_count = p_cfg->rail_count;
    pmic_raa27108x_output_t list_output[PMIC_RAA27108X_OUTPUT_MAX];
    pmic_raa27108x_vout_t   list_vout[PMIC_RAA27108X_OUTPUT_MAX];

    for (uint8_t i = 0U; i < rail_count; i++)
    {
        list_output[i] = (pmic_raa27108x_output_t) p_cfg->p_rails[i].rail; /* PRQA S 4342 # Advisory R-10.5 */
    }

    err = raa27108x_get_configured_vout(p_ctrl, list_vout, rail_count, list_output);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                           /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t i = 0U; i < rail_count; i++)
    {
        p_cfg->p_rails[i].level = (uint8_t) list_vout[i];
    }

    return FSP_SUCCESS;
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
fsp_err_t rm_pmic_raa27108x_output_voltage_set (pmic_device_ctrl_t * const              p_api_ctrl,              /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                                pmic_output_voltage_cfg_t const * const p_cfg)
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_rails);                                                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_cfg->rail_count <= PMIC_RAA27108X_OUTPUT_MAX, (FSP_ERR_INVALID_ARGUMENT));                /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t cur_rail = PMIC_RAA27108X_RESET_VALUE; cur_rail < p_cfg->rail_count; cur_rail++)
    {
        FSP_ERROR_RETURN(PMIC_RAA27108X_OUTPUT_MAX > p_cfg->p_rails[cur_rail].rail, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN((uint8_t) PMIC_RAA27108X_VOUT_NONE > p_cfg->p_rails[cur_rail].level,                    /* PRQA S 3432 # Advisory R-20.7 */
                         (FSP_ERR_INVALID_ARGUMENT));
    }
#endif

    fsp_err_t              err          = FSP_SUCCESS;
    pmic_raa27108x_state_t cur_state    = PMIC_RAA27108X_STATE_UNKNOWN;
    uint8_t                changed_mask = 0U;

    err = raa27108x_set_configured_vout(p_ctrl, p_cfg, &changed_mask);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* OPT_VOUT already holds the requested levels: nothing was written, so there is no transition to wait for and
     * no transition fault to clear. Faults that are already latched are left for the application. */
    if (0U == changed_mask)
    {
        return FSP_SUCCESS;
    }

    err = raa27108x_get_state(p_ctrl, &cur_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));

    if (PMIC_RAA27108X_STATE_FAULTED == cur_state)
    {
        /* Hold for discharge time. */
        err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_DISCHARGE_BEFORE_RESTART_DELAY_US);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }
    else if (PMIC_RAA27108X_STATE_ACTIVE == cur_state)
    {
        /* Wait until the rails whose OPT_VOUT bit changed report power good, so UV/OV faults latched during the
         * transition are cleared below. */
        err = raa27108x_vout_settle_wait(p_ctrl, changed_mask);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }
    else
    {
        /* No settle wait required in other states. */
    }

    err = raa27108x_clear_all_fault(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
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
fsp_err_t rm_pmic_raa27108x_threshold_set (pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_thresholds);                                                                            /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                               /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = FSP_SUCCESS;

    /* the encoded values are kept for all rails, nothing is written unless every entry is valid. The rail count
     * is also checked when parameter checking is disabled, because it bounds the local array. */
    FSP_ERROR_RETURN(p_cfg->rail_count <= PMIC_RAA27108X_OUTPUT_MAX, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    pmic_raa27108x_vout_thresh_info_t thresh_list[PMIC_RAA27108X_OUTPUT_MAX];

    /* Phase 1: validate and encode every entry. */
    for (uint8_t i = 0U; i < p_cfg->rail_count; i++)
    {
        pmic_threshold_cfg_t const * const p_entry = &p_cfg->p_thresholds[i];

        FSP_ERROR_RETURN(p_entry->rail < PMIC_RAA27108X_OUTPUT_MAX, (FSP_ERR_INVALID_ARGUMENT));  /* PRQA S 3432 # Advisory R-20.7 */

        bool is_dcdc1 = (PMIC_RAA27108X_OUTPUT_DCDC1 == (pmic_raa27108x_output_t) p_entry->rail); /* PRQA S 4342 # Advisory R-10.5 */

        pmic_raa27108x_vout_thresh_info_t thresh_info =
        {
            .warn_uv = 0U,
            .warn_ov = 0U,
            .sev_uv  = 0U,
            .sev_ov  = 0U,
        };

        /* Encode warning thresholds. */
        err =
            pmic_raa27108x_encode_threshold(g_warn_thresh_encoding,
                                            (uint8_t) (sizeof(g_warn_thresh_encoding) /
                                                       sizeof(g_warn_thresh_encoding[0])),
                                            p_entry->warn_uv,
                                            is_dcdc1,
                                            &thresh_info.warn_uv);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        err =
            pmic_raa27108x_encode_threshold(g_warn_thresh_encoding,
                                            (uint8_t) (sizeof(g_warn_thresh_encoding) /
                                                       sizeof(g_warn_thresh_encoding[0])),
                                            p_entry->warn_ov,
                                            is_dcdc1,
                                            &thresh_info.warn_ov);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        /* Encode severe thresholds. */
        err =
            pmic_raa27108x_encode_threshold(g_sev_thresh_encoding,
                                            (uint8_t) (sizeof(g_sev_thresh_encoding) / sizeof(g_sev_thresh_encoding[0])),
                                            p_entry->sev_uv,
                                            is_dcdc1,
                                            &thresh_info.sev_uv);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        err =
            pmic_raa27108x_encode_threshold(g_sev_thresh_encoding,
                                            (uint8_t) (sizeof(g_sev_thresh_encoding) / sizeof(g_sev_thresh_encoding[0])),
                                            p_entry->sev_ov,
                                            is_dcdc1,
                                            &thresh_info.sev_ov);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        thresh_list[i] = thresh_info;
    }

    /* Phase 2: apply to hardware. */
    for (uint8_t i = 0U; i < p_cfg->rail_count; i++)
    {
        err = raa27108x_set_threshold_vout(p_ctrl,
                                           &thresh_list[i],
                                           (pmic_raa27108x_output_t) p_cfg->p_thresholds[i].rail); /* PRQA S 4342 # Advisory R-10.5 */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                               /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure the spread-spectrum modulation of the PMIC switching regulators.
 *
 * Programs the spread spectrum algorithm of the DCDC switching regulators.
 *
 * @note This is supported only on ASIL-D variants of RAA27108X.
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
fsp_err_t rm_pmic_raa27108x_spread_spectrum_set (pmic_device_ctrl_t * const p_api_ctrl,      /* PRQA S 1505, 3673, 1503 # Advisory R-8.13, Required R-2.1 */
                                                 pmic_algorithm_t const     spread_spectrum_mode)
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                                       /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                                             /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Spread spectrum is ASIL-D only. Always checked. */
    pmic_raa27108x_extended_cfg_t const * const p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;                                                           /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_device_variant_t device_variant = p_extend->p_wdt_extended_cfg->device_variant;
    FSP_ERROR_RETURN(PMIC_RAA27108X_VARIANT_ASIL_D == device_variant, (FSP_ERR_UNSUPPORTED));                                      /* PRQA S 3432 # Advisory R-20.7 */
    pmic_raa27108x_state_t cur_state = PMIC_RAA27108X_STATE_UNKNOWN;
    fsp_err_t              err       = raa27108x_set_spread_spectrum_algorithm(p_ctrl,
                                                                               (pmic_raa27108x_algorithm_t) spread_spectrum_mode); /* PRQA S 4322 # Advisory R-10.6 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                                                   /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_get_state(p_ctrl, &cur_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));

    if (PMIC_RAA27108X_STATE_FAULTED == cur_state)
    {
        /* Hold for discharge time. */
        err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_DISCHARGE_BEFORE_RESTART_DELAY_US);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    err = raa27108x_clear_all_fault(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));     /* PRQA S 3432 # Advisory R-20.7 */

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
fsp_err_t rm_pmic_raa27108x_pin_config (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg) /* PRQA S 1505, 3673 # Advisory R-8.13 */
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                             /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                                                                /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                                                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* AMUX is ASIL-D only. Always checked. */
    pmic_raa27108x_extended_cfg_t const * const p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;                          /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_device_variant_t device_variant = p_extend->p_wdt_extended_cfg->device_variant;
    if (PMIC_PIN_AMUX == p_cfg->pin)
    {
        FSP_ERROR_RETURN(PMIC_RAA27108X_VARIANT_ASIL_D == device_variant, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    fsp_err_t err        = FSP_SUCCESS;
    uint8_t   wdenb_ctrl = 0U;

    pmic_raa27108x_pin_cfg_dir_t wdenb_dir;

    switch (p_cfg->pin)
    {
        case PMIC_PIN_AMUX:
        {
            pmic_raa27108x_amux_pin_config_t amux_pin_config =
            {
                .selection = PMIC_RAA27108X_AMUX_VALUE_GET_SEL(p_cfg->value),   /* PRQA S 3469, 4342 # Advisory R-4.9, Advisory R-10.5 */
                .drive     = PMIC_RAA27108X_AMUX_VALUE_GET_DRIVE(p_cfg->value), /* PRQA S 3469, 4342 # Advisory R-4.9, Advisory R-10.5 */
            };
            err = raa27108x_pin_config_amux(p_ctrl, &amux_pin_config);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                        /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        case PMIC_PIN_INTB:
        case PMIC_PIN_RSTB:
        case PMIC_PIN_SSPB:
        {
            pmic_raa27108x_test_pin_config_t test_pin_config =
            {
                .test_enable = PMIC_RAA27108X_TEST_PIN_VALUE_GET_EN(p_cfg->value),   /* PRQA S 3469, 4340 # Advisory R-4.9, Advisory R-10.5 */
                .test_data   = PMIC_RAA27108X_TEST_PIN_VALUE_GET_DATA(p_cfg->value), /* PRQA S 3469, 4340 # Advisory R-4.9, Advisory R-10.5 */
            };

            if (PMIC_PIN_INTB == p_cfg->pin)
            {
                err = raa27108x_pin_config_intb(p_ctrl, &test_pin_config);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            }
            else if (PMIC_PIN_RSTB == p_cfg->pin)
            {
                err = raa27108x_pin_config_rstb(p_ctrl, &test_pin_config);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            }
            else
            {
                err = raa27108x_pin_config_sspb(p_ctrl, &test_pin_config);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            }

            break;
        }

        case PMIC_PIN_WDENB:
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_WDENB_CTRL, &wdenb_ctrl);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                /* PRQA S 3432 # Advisory R-20.7 */

            wdenb_dir =
                (pmic_raa27108x_pin_cfg_dir_t) (uint8_t) ((wdenb_ctrl & /* PRQA S 4342 # Advisory R-10.5 */
                                                           PMIC_RAA27108X_OPT_WDENB_CTRL_OPT_WDENB_OE_MSK) >>
                                                          PMIC_RAA27108X_OPT_WDENB_CTRL_OPT_WDENB_OE_POS);

            if (PMIC_RAA27108X_PIN_CFG_DIR_OUTPUT == wdenb_dir)
            {
                pmic_raa27108x_wdenb_pin_config_t wdenb_pin_config =
                {
                    .source = PMIC_RAA27108X_WDENB_VALUE_GET_SOURCE(p_cfg->value), /* PRQA S 3469, 4342 # Advisory R-4.9, Advisory R-10.5 */
                    .data   = PMIC_RAA27108X_WDENB_VALUE_GET_DATA(p_cfg->value),   /* PRQA S 3469, 4340 # Advisory R-4.9, Advisory R-10.5 */
                    .drive  = PMIC_RAA27108X_WDENB_VALUE_GET_DRIVE(p_cfg->value),  /* PRQA S 3469, 4342 # Advisory R-4.9, Advisory R-10.5 */
                };
                err = raa27108x_pin_config_wdenb(p_ctrl, &wdenb_pin_config);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                       /* PRQA S 3432 # Advisory R-20.7 */
            }
            else
            {
                /* Only effective when WDENB is configured as output. */
                err = FSP_ERR_UNSUPPORTED;
            }

            break;
        }

        case PMIC_PIN_GPIO:
        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get the level of a PMIC pin.
 *
 * The level is read from the read-only pin input / sensed bit of the pin control register. The register is only read.
 *
 * @param[in]     p_api_ctrl  Pointer to the device control block.
 * @param[in,out] p_status    p_status->pin is input. p_status->status is set to PMIC_RAA27108X_PIN_VALUE_LOW or
 *                            PMIC_RAA27108X_PIN_VALUE_HIGH, it is not written on error.
 *
 * @retval FSP_SUCCESS              Pin level read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The pin identifier is invalid for this device (PMIC_PIN_GPIO or out of range).
 * @retval FSP_ERR_UNSUPPORTED      The pin has no level readback (PMIC_PIN_AMUX is an analog/digital mux output).
 * @retval FSP_ERR_INVALID_DATA     Protocol CRC check failed.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                          Other register access error returned by the transport layer.
 **********************************************************************************************************************/
fsp_err_t rm_pmic_raa27108x_pin_status_get (pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status)
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_status);                                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                    /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err  = FSP_SUCCESS;
    uint16_t  reg  = 0U;
    uint8_t   mask = 0U;

    switch (p_status->pin)
    {
        case PMIC_PIN_INTB:
        {
            reg  = PMIC_RAA27108X_INTB_PIN_CTRL;
            mask = PMIC_RAA27108X_INTB_PIN_CTRL_INTB_SENSED_MSK;
            break;
        }

        case PMIC_PIN_RSTB:
        {
            reg  = PMIC_RAA27108X_RSTB_PIN_CTRL;
            mask = PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_SENSED_MSK;
            break;
        }

        case PMIC_PIN_SSPB:
        {
            reg  = PMIC_RAA27108X_SSPB_PIN_CTRL;
            mask = PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_SENSED_MSK;
            break;
        }

        case PMIC_PIN_WDENB:
        {
            reg  = PMIC_RAA27108X_WDENB_PIN_CTRL;
            mask = PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_MSK;
            break;
        }

        case PMIC_PIN_AMUX:
        {
            /* AMUX is a mux output without a sensed bit: its level is measured by the MCU ADC. */
            err = FSP_ERR_UNSUPPORTED;
            break;
        }

        case PMIC_PIN_GPIO:
        default:
        {
            /* Same contract as pinCfgSet: PMIC_PIN_GPIO is not available on RAA27108X devices. */
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t reg_data = 0U;
    err = raa27108x_register_read(p_ctrl, reg, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_status->status = (0U != (reg_data & mask)) ? PMIC_RAA27108X_PIN_VALUE_HIGH : PMIC_RAA27108X_PIN_VALUE_LOW;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get a stored signed offset correction value in millivolts.
 *
 * Read only. The AMUX buffer offset is measured at ATE test and is available on ASIL-D devices only.
 *
 * @param[in]     p_api_ctrl  Pointer to the device control block.
 * @param[in,out] p_amux        p_amux->type is input. offset_mv and raw are written only on success.
 *
 * @retval FSP_SUCCESS              Offset read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         The driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT The offset type is not a pmic_raa27108x_offset_type_t value.
 * @retval FSP_ERR_UNSUPPORTED      The offset source is not available on the selected variant (ASIL-B).
 * @retval FSP_ERR_INVALID_DATA     Protocol CRC check failed.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                          Other register access error returned by the transport layer.
 **********************************************************************************************************************/
fsp_err_t rm_pmic_raa27108x_amux_get (pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux)
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_amux);                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                                       /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                                             /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = FSP_SUCCESS;

    switch (p_amux->type)
    {
        case (uint32_t) PMIC_RAA27108X_OFFSET_TYPE_AMUX_BUFFER:
        {
            err = raa27108x_amux_buf_offset_get(p_ctrl, p_amux);
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return err;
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
fsp_err_t rm_pmic_raa27108x_output_pull_down_set (pmic_device_ctrl_t * const        p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.13 */
                                                  pmic_output_pull_down_cfg_t const p_config)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                             /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_api_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RAA27108X_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                       /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = raa27108x_set_output_pull_down(p_ctrl, p_config);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/** @} (end addtogroup RM_PMIC_RAA27108X) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Write one RAA27108X register using the active SPI frame format.
 *
 * When protocol CRC is enabled, byte 4 is the CRC-8 value for address and data bytes.
 *
 * @param[in,out] p_protocol           Pointer to the active protocol context.
 * @param[in]     reg                  Register address to write.
 * @param[in]     data                 Register value to write.
 *
 * @retval FSP_SUCCESS                 Register write frame was transferred successfully.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            CRC or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_protocol_write_raw (pmic_raa27108x_protocol_t * const p_protocol, /* PRQA S 3673 # Advisory R-8.13 */
                                               uint16_t const                    reg,
                                               uint8_t const                     data)
{
    /* PRQA S 0686 ++ # DP_MSR_R-9.3_UC1 */
    uint8_t tx[RAA27108X_PROTOCOL_FRAME_LEN_CRC] = {0U};
    uint8_t rx[RAA27108X_PROTOCOL_FRAME_LEN_CRC] = {0U};

    /* PRQA S 0686 -- */
    uint32_t length = RAA27108X_PROTOCOL_FRAME_LEN_NO_CRC;

    if (p_protocol->crc_enable)
    {
        length = RAA27108X_PROTOCOL_FRAME_LEN_CRC;
    }

    tx[0] = (uint8_t) ((reg >> 8U) & 0x03U);
    tx[1] = (uint8_t) reg;

    tx[2] = data;

    if (p_protocol->crc_enable)
    {
        /* CRC is appended to the three-byte write frame. */
        fsp_err_t err = raa27108x_protocol_crc_calculate(p_protocol, tx, RAA27108X_PROTOCOL_FRAME_LEN_NO_CRC, &tx[3]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return p_protocol->p_transport_instance->p_api->transfer(p_protocol->p_transport_instance->p_ctrl,
                                                             tx,
                                                             length,
                                                             rx,
                                                             length);
}

/*******************************************************************************************************************//**
 * Send one RAA27108X write frame with an intentionally corrupted protocol CRC (SST dummy transaction).
 *
 * Used only by raa27108x_sst_spi_check to verify that the PMIC rejects the write and sets SPI_CRC_FAULT_RECORD.
 *
 * @param[in,out] p_protocol           Pointer to the active protocol context.
 * @param[in]     reg                  Register address to write.
 * @param[in]     data                 Register value to write.
 *
 * @retval FSP_SUCCESS                 Frame was transferred.
 * @retval FSP_ERR_INVALID_MODE        Protocol CRC is not enabled.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            CRC or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_protocol_write_bad_crc (pmic_raa27108x_protocol_t * const p_protocol, /* PRQA S 3673 # Advisory R-8.13 */
                                                   uint16_t const                    reg,
                                                   uint8_t const                     data)
{
    /* PRQA S 0686 ++ # DP_MSR_R-9.3_UC1 */
    uint8_t tx[RAA27108X_PROTOCOL_FRAME_LEN_CRC] = {0U};
    uint8_t rx[RAA27108X_PROTOCOL_FRAME_LEN_CRC] = {0U};

    /* PRQA S 0686 -- */
    FSP_ERROR_RETURN(p_protocol->crc_enable, (FSP_ERR_INVALID_MODE)); /* PRQA S 3432 # Advisory R-20.7 */

    tx[0] = (uint8_t) ((reg >> 8U) & 0x03U);
    tx[1] = (uint8_t) reg;
    tx[2] = data;

    fsp_err_t err = raa27108x_protocol_crc_calculate(p_protocol, tx, RAA27108X_PROTOCOL_FRAME_LEN_NO_CRC, &tx[3]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Invert the CRC byte: the frame CRC is then always wrong. */
    tx[3] = (uint8_t) ~tx[3];

    return p_protocol->p_transport_instance->p_api->transfer(p_protocol->p_transport_instance->p_ctrl,
                                                             tx,
                                                             RAA27108X_PROTOCOL_FRAME_LEN_CRC,
                                                             rx,
                                                             RAA27108X_PROTOCOL_FRAME_LEN_CRC);
}

/*******************************************************************************************************************//**
 * Read one RAA27108X register using the active SPI frame format.
 *
 * With protocol CRC enabled, the PMIC returns data in byte 3 and CRC in byte 4. The CRC is checked before the data is
 * returned to the caller.
 *
 * @param[in,out] p_protocol           Pointer to the active protocol context.
 * @param[in]     reg                  Register address to read.
 * @param[out]    p_data               Pointer to store the received register value.
 *
 * @retval FSP_SUCCESS                 Register was read successfully.
 * @retval FSP_ERR_INVALID_DATA        Received CRC does not match the calculated CRC.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            CRC or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_protocol_read (pmic_raa27108x_protocol_t * const p_protocol, /* PRQA S 3673 # Advisory R-8.13 */
                                          uint16_t const                    reg,
                                          uint8_t * const                   p_data)
{
    /* PRQA S 0686 ++ # DP_MSR_R-9.3_UC1 */
    uint8_t tx[RAA27108X_PROTOCOL_FRAME_LEN_CRC] = {0U};
    uint8_t rx[RAA27108X_PROTOCOL_FRAME_LEN_CRC] = {0U};

    /* PRQA S 0686 -- */
    uint32_t length = RAA27108X_PROTOCOL_FRAME_LEN_NO_CRC;

    if (p_protocol->crc_enable)
    {
        length = RAA27108X_PROTOCOL_FRAME_LEN_CRC;
    }

    tx[0] = (uint8_t) (RAA27108X_PROTOCOL_READ_BIT | ((reg >> 8U) & 0x03U));
    tx[1] = (uint8_t) reg;

    fsp_err_t err = p_protocol->p_transport_instance->p_api->transfer(p_protocol->p_transport_instance->p_ctrl,
                                                                      tx,
                                                                      length,
                                                                      rx,
                                                                      length);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if (p_protocol->crc_enable)
    {
        /* Read CRC covers the request address and returned data. */
        uint8_t crc_input[RAA27108X_PROTOCOL_FRAME_LEN_NO_CRC] = {tx[0], tx[1], rx[2]}; /* PRQA S 3678 # Advisory R-8.13 */
        uint8_t crc = 0U;

        err = raa27108x_protocol_crc_calculate(p_protocol, crc_input, sizeof(crc_input), &crc);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                    /* PRQA S 3432 # Advisory R-20.7 */

        if (crc != rx[3])
        {
            /* Mark the error as an SPI CRC error so it can be told apart from a readback mismatch. */
            p_protocol->crc_error = true;

            return FSP_ERR_INVALID_DATA;
        }
    }

    *p_data = rx[2];

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Calculate the RAA27108X protocol CRC-8 in software (polynomial 0x07 = x^8 + x^2 + x + 1, seed 0x00, MSB first,
 * no final XOR). Same algorithm as the CRC driver configured by the MDF, used when no CRC instance is opened.
 *
 * @param[in] p_data                   Pointer to input bytes used for CRC calculation.
 * @param[in] length                   Number of input bytes.
 *
 * @return                             Calculated CRC byte.
 **********************************************************************************************************************/
static uint8_t raa27108x_protocol_crc8_sw (uint8_t const * const p_data, uint32_t const length)
{
    uint8_t crc = 0U;

    for (uint32_t i = 0U; i < length; i++)
    {
        crc = (uint8_t) (crc ^ p_data[i]);

        for (uint8_t bit = 0U; bit < 8U; bit++)
        {
            if (0U != (crc & RAA27108X_PROTOCOL_CRC8_MSB))
            {
                crc = (uint8_t) ((uint8_t) (crc << 1U) ^ RAA27108X_PROTOCOL_CRC8_POLY);
            }
            else
            {
                crc = (uint8_t) (crc << 1U);
            }
        }
    }

    return crc;
}

/*******************************************************************************************************************//**
 * Detect the SPI frame format used by the PMIC and update the protocol CRC state.
 *
 * CRC mode is confirmed by a CRC-protected read before it is used.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Frame format detected, p_ctrl->protocol.crc_enable follows OPT_SPI_CRC.
 * @retval FSP_ERR_INVALID_DATA        CRC-protected confirmation read failed the CRC check or reports OPT_SPI_CRC = 0.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                             CRC or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_protocol_detect (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    uint8_t reg_data = 0U;

    p_ctrl->protocol.crc_enable  = false;
    p_ctrl->secure_access_active = false;

    fsp_err_t err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if (0U != (reg_data & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK))
    {
        /* The non-CRC read has no integrity check: confirm the CRC mode with a CRC-protected read. */
        p_ctrl->protocol.crc_enable = true;

        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                               /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(0U != (reg_data & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK), (FSP_ERR_INVALID_DATA)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* OPT_EN_SEC_ACC may already be set (OTP default or previous session): register writes then need the SECURE_KEY. */
    p_ctrl->secure_access_active = (0U != (reg_data & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK));

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Switch the PMIC SPI frame format to the requested protocol CRC mode (OPT_DEV_MODE1.OPT_SPI_CRC).
 *
 * The OPT_DEV_MODE1 write is sent in the current frame format, the new format is used from the next frame. Other
 * OPT_DEV_MODE1 bits are kept. OPT_SPI_CRC is verified by a readback in the new format.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     target_crc           true: CRC frames, false: non-CRC frames.
 *
 * @retval FSP_SUCCESS                 PMIC uses the requested frame format.
 * @retval FSP_ERR_INVALID_DATA        OPT_SPI_CRC readback mismatch or read CRC check failure.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                             CRC or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_protocol_mode_set (pmic_raa27108x_instance_ctrl_t * const p_ctrl, bool const target_crc)
{
    uint8_t reg_data = 0U;

    fsp_err_t err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    bool const device_crc = (0U != (reg_data & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK));
    bool const crc_before = p_ctrl->protocol.crc_enable;
    bool const sec_before = p_ctrl->secure_access_active;

    if (device_crc != target_crc)
    {
        if (target_crc)
        {
            reg_data = (uint8_t) (reg_data | PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK);
        }
        else
        {
            reg_data = (uint8_t) (reg_data & (uint8_t) ~PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK);
        }

        /* Sent in the current frame format (a CRC frame uses the software CRC if no CRC instance is opened). */
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        p_ctrl->protocol.crc_enable = target_crc;
    }

    err = raa27108x_opt_shadow_readback_verify(p_ctrl,
                                               PMIC_RAA27108X_OPT_DEV_MODE1,
                                               PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK,
                                               reg_data);
    if (FSP_SUCCESS != err)
    {
        /* The PMIC may have rejected the write. Detect the frame format again so later accesses use the right
         * format. */
        if (FSP_SUCCESS != raa27108x_protocol_detect(p_ctrl))
        {
            /* Detection failed too, so keep the frame format that was valid before the write. */
            p_ctrl->protocol.crc_enable  = crc_before;
            p_ctrl->secure_access_active = sec_before;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Calculate the CRC byte used by the RAA27108X SPI protocol.
 *
 * @param[in,out] p_protocol           Pointer to the active protocol context.
 * @param[in]     p_data               Pointer to input bytes used for CRC calculation.
 * @param[in]     length               Number of input bytes.
 * @param[out]    p_crc                Pointer to store the calculated CRC byte.
 *
 * @retval FSP_SUCCESS                 CRC was calculated successfully.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            CRC driver-specific FSP error code.
 *
 * @note When no CRC instance is opened, the CRC is calculated in software. This allows a CRC frame to be sent to a PMIC
 *       still in CRC mode, e.g. to switch it back to non-CRC frames in Open.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_protocol_crc_calculate (pmic_raa27108x_protocol_t * const p_protocol, /* PRQA S 3673 # Advisory R-8.13 */
                                                   uint8_t const * const             p_data,
                                                   uint32_t const                    length,
                                                   uint8_t * const                   p_crc)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_protocol);    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_data);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_crc);         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    fsp_err_t err = FSP_ERR_ABORTED;

    /* PMIC protocol CRC starts with a zero seed. */
    crc_input_t input =
    {
        .num_bytes      = length,
        .crc_seed       = 0U,
        .p_input_buffer = p_data,
    };

    crc_result_t result = 0U;

    if ((NULL != p_protocol) && (NULL != p_protocol->p_crc_instance))
    {
        err = p_protocol->p_crc_instance->p_api->calculate(p_protocol->p_crc_instance->p_ctrl, &input, &result);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
        *p_crc = (uint8_t) result;
    }
    else
    {
        /* No CRC instance opened (Protocol CRC Enable off): software CRC-8 with the same polynomial/seed/bit order. */
        *p_crc = raa27108x_protocol_crc8_sw(p_data, length);
        err    = FSP_SUCCESS;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Read one RAA27108X register through the active protocol context.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     reg                  Register address to read.
 * @param[out]    p_data               Pointer to store the register value.
 *
 * @retval FSP_SUCCESS                 Register was read successfully.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Protocol or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_register_read (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                          uint16_t const                         reg,
                                          uint8_t * const                        p_data)
{
    return raa27108x_protocol_read(&p_ctrl->protocol, reg, p_data);
}

/*******************************************************************************************************************//**
 * Return whether this write needs a SECURE_KEY unlock first.
 *
 * @param[in]  p_ctrl   Pointer to the RAA27108X control block.
 * @param[in]  reg      Register address to be written.
 *
 * @retval true         A SECURE_KEY write-back precedes the write (OPT_EN_SEC_ACC active, reg in 0x000-0x2FF,
 *                      reg is not SECURE_KEY).
 * @retval false        No unlock is needed.
 **********************************************************************************************************************/
static bool raa27108x_secure_unlock_required (pmic_raa27108x_instance_ctrl_t const * const p_ctrl, uint16_t const reg)
{
    return p_ctrl->secure_access_active && (reg <= RAA27108X_SECURE_REG_LAST) &&
           (RAA27108X_REG_SECURE_KEY != reg);
}

/*******************************************************************************************************************//**
 * Return the expected HOST_MSGCNT increment for one register write.
 *
 * Counting the SECURE_KEY write is an assumption that still needs hardware confirmation.
 *
 * @param[in]  p_ctrl   Pointer to the RAA27108X control block.
 * @param[in]  reg      Register address to be written.
 *
 * @return Expected HOST_MSGCNT increment for one raa27108x_register_write call: 2 with SECURE_KEY unlock,
 *         otherwise 1.
 **********************************************************************************************************************/
static uint8_t raa27108x_register_write_count (pmic_raa27108x_instance_ctrl_t const * const p_ctrl, uint16_t const reg)
{
    return raa27108x_secure_unlock_required(p_ctrl, reg) ? (uint8_t) 2U : (uint8_t) 1U;
}

/*******************************************************************************************************************//**
 * Write one RAA27108X register through the active protocol context.
 *
 * When OPT_DEV_MODE1.OPT_EN_SEC_ACC is active, the SECURE_KEY is written back first (raa27108x_secure_key_unlock).
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     reg                  Register address to write.
 * @param[in]     data                 Register value to write.
 *
 * @retval FSP_SUCCESS                 Register was written successfully.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                            Protocol or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_register_write (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                           uint16_t const                         reg,
                                           uint8_t const                          data)
{
    /* With secure access enabled, each write needs the SECURE_KEY written back first. One key allows one write. */
    if (raa27108x_secure_unlock_required(p_ctrl, reg))
    {
        fsp_err_t const key_err = raa27108x_secure_key_unlock(p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == key_err, (key_err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    fsp_err_t const err = raa27108x_protocol_write_raw(&p_ctrl->protocol, reg, data);

    /* Track OPT_EN_SEC_ACC from the written value. No readback here: an OPT_DEV_MODE1 write can switch the SPI frame
     * format (OPT_SPI_CRC). */
    if ((FSP_SUCCESS == err) && (PMIC_RAA27108X_OPT_DEV_MODE1 == reg))
    {
        p_ctrl->secure_access_active = (0U != (data & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK));
    }

    return err;
}

/*******************************************************************************************************************//**
 * Unlock one write to a secured register by writing the current SECURE_KEY back.
 *
 * Register reads do not need the key.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Key was written back.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                            Protocol or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_secure_key_unlock (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    uint8_t   key = 0U;
    fsp_err_t err = raa27108x_register_read(p_ctrl, RAA27108X_REG_SECURE_KEY, &key);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_protocol_write_raw(&p_ctrl->protocol, RAA27108X_REG_SECURE_KEY, key);
}

/*******************************************************************************************************************//**
 * Read-modify-write the bits selected by mask in one register.
 *
 * @warning Do not use on registers with read side effects or write-to-clear bits.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     reg                  Register address to modify.
 * @param[in]     mask                 Bit mask selecting fields to update.
 * @param[in]     value                New field value. Bits outside @p mask are ignored.
 *
 * @retval FSP_SUCCESS                 Register was modified successfully.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Protocol or transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_register_rmw (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                         uint16_t const                         reg,
                                         uint8_t const                          mask,
                                         uint8_t const                          value)
{
    uint8_t   raw = 0U;
    fsp_err_t err = raa27108x_register_read(p_ctrl, reg, &raw);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_register_write(p_ctrl, reg, (uint8_t) ((raw & (uint8_t) ~mask) | (value & mask)));
}

/*******************************************************************************************************************//**
 * Validate the connected PMIC device ID and read the device revision.
 *
 * This function reads the device ID and revision registers, stores the values in the control block, and verifies that
 * the connected device matches the DEV_ID expected for the configured device model.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Device ID matches the expected device model.
 * @retval FSP_ERR_UNSUPPORTED         Connected device ID is not supported.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register read error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_device_validate (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    uint8_t id_lo  = 0U;
    uint8_t id_hi  = 0U;
    uint8_t rev_lo = 0U;
    uint8_t rev_hi = 0U;

    fsp_err_t err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_ID_LO_BYTE, &id_lo);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_ID_HI_BYTE, &id_hi);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_REV_LO_BYTE, &rev_lo);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_REV_HI_BYTE, &rev_hi);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->device_id  = (uint16_t) (((uint16_t) id_hi << 8U) | id_lo);
    p_ctrl->device_rev = (uint16_t) (((uint16_t) rev_hi << 8U) | rev_lo);

    if (RAA27108X_DEVICE_ID != p_ctrl->device_id)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Validate a requested RAA27108X fault status register and mask.
 *
 * This function checks that the requested fault status register is in the supported fault-status range and that the
 * requested mask does not include reserved or unsupported bits for the configured device variant.
 *
 * @param[in]  p_ctrl                  Pointer to the RAA27108X control block.
 * @param[in]  p_fault                 Pointer to the requested fault status entry.
 *
 * @retval FSP_SUCCESS                 Fault register and mask are valid.
 * @retval FSP_ERR_INVALID_ARGUMENT    Fault register or mask is invalid for this device or variant.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_fault_map_validate (pmic_raa27108x_instance_ctrl_t const * const p_ctrl,
                                               pmic_fault_status_device_t const * const     p_fault)
{
    uint8_t valid_mask = UINT8_MAX;

    FSP_ERROR_RETURN((p_fault->fault_status >= PMIC_RAA27108X_FAULT_STATUS_1) && /* PRQA S 3432 # Advisory R-20.7 */
                     (p_fault->fault_status <= PMIC_RAA27108X_FAULT_STATUS_9),
                     (FSP_ERR_INVALID_ARGUMENT));

    /* Restrict masks to implemented fault bits. */
    if (PMIC_RAA27108X_FAULT_STATUS_8 == p_fault->fault_status)
    {
        valid_mask = PMIC_RAA27108X_FAULT_STATUS_8_VALID_MSK;
    }
    else if (PMIC_RAA27108X_FAULT_STATUS_9 == p_fault->fault_status)
    {
        valid_mask = PMIC_RAA27108X_FAULT_STATUS_9_VALID_MSK;
    }
    else
    {
        ;                                                                /* do nothing */
    }

    pmic_raa27108x_extended_cfg_t const * const p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* ASIL-B implements fewer fault bits. */
    if (PMIC_RAA27108X_VARIANT_ASIL_B == p_extend->p_wdt_extended_cfg->device_variant)
    {
        if (PMIC_RAA27108X_FAULT_STATUS_4 == p_fault->fault_status)
        {
            valid_mask &= (uint8_t) ~(PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_MSK |
                                      PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_MSK |
                                      PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_MSK |
                                      PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_MSK);
        }
        else if (PMIC_RAA27108X_FAULT_STATUS_9 == p_fault->fault_status)
        {
            valid_mask &= (uint8_t) ~PMIC_RAA27108X_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_MSK;
        }
        else
        {
            ;                                                                                  /* do nothing */
        }
    }

    FSP_ERROR_RETURN(0U != p_fault->fault_status_mask, (FSP_ERR_INVALID_ARGUMENT));            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U == (p_fault->fault_status_mask & (uint16_t) ~((uint16_t) valid_mask)), /* PRQA S 3432 # Advisory R-20.7 */
                     (FSP_ERR_INVALID_ARGUMENT));

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Apply the generated COREMON and Engine Off Timer settings.
 *
 * Registers are backed up before the first write and every written field is read back.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Generated settings were applied or no generated settings were provided.
 * @retval FSP_ERR_INVALID_ARGUMENT    A generated EOT value is out of range (parameter checking enabled).
 * @retval FSP_ERR_UNSUPPORTED         A COREMON monitor is enabled on the RAA27108X-B ASIL-B variant.
 * @retval FSP_ERR_INVALID_DATA        Register readback does not match the written value.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                             Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_coremon_eot_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_coremon_generated_cfg_t const * p_coremon = p_extend->p_coremon_cfg;
    pmic_raa27108x_eot_generated_cfg_t const     * p_eot     = p_extend->p_eot_cfg;

    if (NULL != p_coremon)
    {
        uint8_t const coremon_value =
            (uint8_t) (((uint8_t) p_coremon->severe_ov_enable <<  /* PRQA S 4304 # Advisory R-10.6 */
                        PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_OV_EN_POS) |
                       ((uint8_t) p_coremon->severe_uv_enable <<  /* PRQA S 4304 # Advisory R-10.6 */
                        PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_UV_EN_POS) |
                       ((uint8_t) p_coremon->warning_ov_enable << /* PRQA S 4304 # Advisory R-10.6 */
                        PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_OV_EN_POS) |
                       ((uint8_t) p_coremon->warning_uv_enable << /* PRQA S 4304 # Advisory R-10.6 */
                        PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_UV_EN_POS));

        uint8_t const coremon_mask =
            (uint8_t) (PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_OV_EN_MSK |
                       PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_UV_EN_MSK |
                       PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_OV_EN_MSK |
                       PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_UV_EN_MSK);

        if (PMIC_RAA27108X_VARIANT_ASIL_B == p_extend->p_wdt_extended_cfg->device_variant)
        {
            /* COREMON is an ASIL-D only feature: report it the same way as the COREMON fault responses. */
            FSP_ERROR_RETURN(0U == coremon_value, (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */
        }
        else
        {
            /* Back up before the first write so Open rollback and Close restore the original value. */
            fsp_err_t err = raa27108x_opt_shadow_backup(p_ctrl, PMIC_RAA27108X_COREMON_CTRL);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            p_ctrl->opt_shadow_applied = true;

            err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_COREMON_CTRL, coremon_mask, coremon_value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            err =
                raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_COREMON_CTRL, coremon_mask, coremon_value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
        }
    }

    if (NULL == p_eot)
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_eot->cd_rate <= PMIC_RAA27108X_EOT_RATE_32KHZ, (FSP_ERR_INVALID_ARGUMENT));                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_eot->eot_rate <= PMIC_RAA27108X_EOT_RATE_32KHZ, (FSP_ERR_INVALID_ARGUMENT));                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_eot->cd_action <= PMIC_RAA27108X_EOT_CD_ACTION_EXIT_EOT_ONLY, (FSP_ERR_INVALID_ARGUMENT));      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_eot->power_down_action <= PMIC_RAA27108X_EOT_PD_ACTION_ENTER_EOT_ONLY,                          /* PRQA S 3432 # Advisory R-20.7 */
                     (FSP_ERR_INVALID_ARGUMENT));
    FSP_ERROR_RETURN(p_eot->wake_up_action <= PMIC_RAA27108X_EOT_WU_ACTION_EXIT_EOT_ONLY, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_eot->wake_up_alarm <= PMIC_RAA27108X_EOT_WU_ALARM_MAX, (FSP_ERR_INVALID_ARGUMENT));             /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Back up the EOT registers before the first write. The order makes Close restore the alarm bytes before the
     * alarm enables and timer control. */
    static uint16_t const eot_backup_regs[] =
    {
        PMIC_RAA27108X_EOT_CTRL1, PMIC_RAA27108X_EOT_CTRL2, PMIC_RAA27108X_EOT_CTRL3,
        PMIC_RAA27108X_EOT_WU2,   PMIC_RAA27108X_EOT_WU1,   PMIC_RAA27108X_EOT_WU0,
        PMIC_RAA27108X_EOT_PD1,   PMIC_RAA27108X_EOT_PD0
    };

    fsp_err_t err = FSP_SUCCESS;
    for (uint32_t i = 0U; i < (sizeof(eot_backup_regs) / sizeof(eot_backup_regs[0])); i++)
    {
        err = raa27108x_opt_shadow_backup(p_ctrl, eot_backup_regs[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
        p_ctrl->opt_shadow_applied = true;
    }

    /* Full writes avoid replaying EOT_CTRL1 W1S commands. */
    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_EOT_CTRL1, 0U);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const eot_alarm_value[] =
    {
        (uint8_t) p_eot->power_down_alarm, (uint8_t) (p_eot->power_down_alarm >> 8U),
        (uint8_t) p_eot->wake_up_alarm,    (uint8_t) (p_eot->wake_up_alarm >> 8U),
        (uint8_t) (p_eot->wake_up_alarm >> 16U)
    };
    static uint16_t const eot_alarm_reg[] =
    {
        PMIC_RAA27108X_EOT_PD0, PMIC_RAA27108X_EOT_PD1,
        PMIC_RAA27108X_EOT_WU0, PMIC_RAA27108X_EOT_WU1, PMIC_RAA27108X_EOT_WU2
    };

    /* Lower alarm bytes take effect only when the MSByte is written, so write LSByte to MSByte and then read back. */
    for (uint32_t i = 0U; i < (sizeof(eot_alarm_reg) / sizeof(eot_alarm_reg[0])); i++)
    {
        err = raa27108x_register_write(p_ctrl, eot_alarm_reg[i], eot_alarm_value[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    for (uint32_t i = 0U; i < (sizeof(eot_alarm_reg) / sizeof(eot_alarm_reg[0])); i++)
    {
        /* Read back so a lost write is reported instead of returning FSP_SUCCESS. */
        err = raa27108x_opt_shadow_readback_verify(p_ctrl, eot_alarm_reg[i], 0xFFU, eot_alarm_value[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    uint8_t const ctrl3_mask =
        (uint8_t) (PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_MSK |
                   PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_MSK |
                   PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_MSK);

    /* Mask each field so an out-of-range value cannot spill into a neighbour field. */
    uint8_t const ctrl3_value =
        (uint8_t) ((((uint32_t) p_eot->cd_action << PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_POS) &
                    PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_MSK) |
                   (((uint32_t) p_eot->power_down_action << PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_POS) &
                    PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_MSK) |
                   (((uint32_t) p_eot->wake_up_action << PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_POS) &
                    PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_MSK));
    err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_EOT_CTRL3, ctrl3_mask, ctrl3_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_EOT_CTRL3, ctrl3_mask, ctrl3_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const ctrl2_mask =
        (uint8_t) (PMIC_RAA27108X_EOT_CTRL2_CD_ALARM_EN_MSK |
                   PMIC_RAA27108X_EOT_CTRL2_OVF_ALARM_EN_MSK |
                   PMIC_RAA27108X_EOT_CTRL2_PD_ALARM_EN_MSK |
                   PMIC_RAA27108X_EOT_CTRL2_WU_ALARM_EN_MSK);
    uint8_t const ctrl2_value =
        (uint8_t) (((uint8_t) p_eot->cd_alarm_enable << PMIC_RAA27108X_EOT_CTRL2_CD_ALARM_EN_POS) |         /* PRQA S 4304 # Advisory R-10.6 */
                   ((uint8_t) p_eot->overflow_alarm_enable << PMIC_RAA27108X_EOT_CTRL2_OVF_ALARM_EN_POS) |  /* PRQA S 4304 # Advisory R-10.6 */
                   ((uint8_t) p_eot->power_down_alarm_enable << PMIC_RAA27108X_EOT_CTRL2_PD_ALARM_EN_POS) | /* PRQA S 4304 # Advisory R-10.6 */
                   ((uint8_t) p_eot->wake_up_alarm_enable << PMIC_RAA27108X_EOT_CTRL2_WU_ALARM_EN_POS));    /* PRQA S 4304 # Advisory R-10.6 */
    err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_EOT_CTRL2, ctrl2_mask, ctrl2_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                            /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_EOT_CTRL2, ctrl2_mask, ctrl2_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                            /* PRQA S 3432 # Advisory R-20.7 */

    /* The rate fields are masked so an out-of-range value (parameter checking disabled) cannot set CD_ENABLE etc. */
    uint8_t const ctrl1_value =
        (uint8_t) ((((uint32_t) p_eot->cd_rate << PMIC_RAA27108X_EOT_CTRL1_CD_SPEEDUP_POS) &
                    PMIC_RAA27108X_EOT_CTRL1_CD_SPEEDUP_MSK) |
                   ((uint32_t) p_eot->cd_stop << PMIC_RAA27108X_EOT_CTRL1_CD_STOP_POS) |       /* PRQA S 4304 # Advisory R-10.5 */
                   ((uint32_t) p_eot->cd_enable << PMIC_RAA27108X_EOT_CTRL1_CD_ENABLE_POS) |   /* PRQA S 4304 # Advisory R-10.6 */
                   (((uint32_t) p_eot->eot_rate << PMIC_RAA27108X_EOT_CTRL1_EOT_SPEEDUP_POS) &
                    PMIC_RAA27108X_EOT_CTRL1_EOT_SPEEDUP_MSK) |
                   ((uint32_t) p_eot->eot_stop << PMIC_RAA27108X_EOT_CTRL1_EOT_STOP_POS) |     /* PRQA S 4304 # Advisory R-10.5 */
                   ((uint32_t) p_eot->eot_enable << PMIC_RAA27108X_EOT_CTRL1_EOT_ENABLE_POS)); /* PRQA S 4304 # Advisory R-10.6 */
    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_EOT_CTRL1, ctrl1_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                               /* PRQA S 3432 # Advisory R-20.7 */

    /* Verify configuration bits only: CD_SET/EOT_RST are W1S commands and always read back as 0. */
    uint8_t const ctrl1_verify_mask =
        (uint8_t) ~((uint8_t) (PMIC_RAA27108X_EOT_CTRL1_CD_SET_MSK | PMIC_RAA27108X_EOT_CTRL1_EOT_RST_MSK));
    err =
        raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_EOT_CTRL1, ctrl1_verify_mask,
                                             (uint8_t) (ctrl1_value & ctrl1_verify_mask));
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t command_mask = 0U;
    if (p_eot->cd_set)
    {
        command_mask = (uint8_t) (command_mask | PMIC_RAA27108X_EOT_CTRL1_CD_SET_MSK);
    }

    if (p_eot->eot_reset)
    {
        command_mask = (uint8_t) (command_mask | PMIC_RAA27108X_EOT_CTRL1_EOT_RST_MSK);
    }

    if (0U != command_mask)
    {
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_EOT_CTRL1, (uint8_t) (ctrl1_value | command_mask));
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Apply generated DCDC1/DCDC2 switching frequency settings.
 *
 * SEL_DEV_MODE1.SEL_FREQ_REG1 selects the DCDC1 frequency and SEL_DEV_MODE1.SEL_FREQ_REG2 selects the DCDC2 frequency:
 * 0 = 440 kHz (ASIL-D only), 1 = 2.2 MHz. Reserved bits are preserved by a read-modify-write, and the written fields
 * are read back for verification.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Settings were applied, or frequency configuration is not enabled.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT    A generated frequency value is out of range (parameter checking enabled).
 * @retval FSP_ERR_UNSUPPORTED         440 kHz is requested on the RAA27108X-B ASIL-B variant.
 * @retval FSP_ERR_INVALID_DATA        SEL_DEV_MODE1 readback does not match the requested value.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                             Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_dcdc_freq_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_dcdc_freq_generated_cfg_t const * p_freq = p_extend->p_dcdc_freq_cfg;

    if ((NULL == p_freq) || (false == p_freq->dcdc_freq_config_enable))
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extend->p_wdt_extended_cfg);                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_freq->dcdc1_freq <= PMIC_RAA27108X_DCDC_FREQ_2_2MHZ, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_freq->dcdc2_freq <= PMIC_RAA27108X_DCDC_FREQ_2_2MHZ, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* 440 kHz operation is supported by the ASIL-D variant only. */
    if (PMIC_RAA27108X_VARIANT_ASIL_B == p_extend->p_wdt_extended_cfg->device_variant)
    {
        FSP_ERROR_RETURN((PMIC_RAA27108X_DCDC_FREQ_2_2MHZ == p_freq->dcdc1_freq) && /* PRQA S 3432 # Advisory R-20.7 */
                         (PMIC_RAA27108X_DCDC_FREQ_2_2MHZ == p_freq->dcdc2_freq),
                         (FSP_ERR_UNSUPPORTED));
    }

    uint8_t const freq_mask =
        (uint8_t) (PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_MSK |
                   PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_MSK);
    uint8_t const freq_value =
        (uint8_t) ((((uint32_t) p_freq->dcdc1_freq << PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_POS) &
                    PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_MSK) |
                   (((uint32_t) p_freq->dcdc2_freq << PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_POS) &
                    PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_MSK));

    /* Back up before the write so Open rollback and Close restore the original SEL_DEV_MODE1 value. */
    fsp_err_t err = raa27108x_opt_shadow_backup(p_ctrl, PMIC_RAA27108X_SEL_DEV_MODE1);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    p_ctrl->opt_shadow_applied = true;

    err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_SEL_DEV_MODE1, freq_mask, freq_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_SEL_DEV_MODE1, freq_mask, freq_value);
}

/*******************************************************************************************************************//**
 * @brief Apply the generated ERRB monitoring settings during Open.
 *
 * Mode 1 uses PER2 only and requires PER1 to be ignored. PER2 is written later because this write switches ERRB back to
 * PER1.
 *
 * Configuration only. Pin checks are left to the state transition.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS Settings were written, or ERRB configuration is not enabled.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT A generated value is out of range, or PER1 is not "input ignored" in Mode 1.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_errb_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_errb_generated_cfg_t const * p_errb = p_extend->p_errb_cfg;

    if ((NULL == p_errb) || (false == p_errb->errb_config_enable))
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_errb->errb_mode <= PMIC_RAA27108X_ERRB_MODE_EDGES, (FSP_ERR_INVALID_ARGUMENT));  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_errb->errb_per1 <= PMIC_RAA27108X_MON_PER_476_6_MS, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Mode 1 uses PER2 only, so PER1 must be ignored. This hardware rule is always checked. */
    FSP_ERROR_RETURN((PMIC_RAA27108X_ERRB_MODE_EDGES != p_errb->errb_mode) ||
                     (PMIC_RAA27108X_MON_PER_INPUT_IGNORED == p_errb->errb_per1),
                     (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const mask =
        (uint8_t) (PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_MSK | PMIC_RAA27108X_OPT_ERRB_CTRL1_RSV5_MSK |
                   PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_MSK);
    uint8_t const value =
        (uint8_t) ((((uint32_t) p_errb->errb_mode << PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_POS) &
                    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_MSK) |
                   (((uint32_t) p_errb->errb_per1 << PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_POS) &
                    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_MSK));

    /* ERRB configuration / period -> OPT_ERRB_CTRL1: OPT_ERRB_MODE + OPT_ERRB_PER1. */
    fsp_err_t err = raa27108x_opt_shadow_backup(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    p_ctrl->opt_shadow_applied = true;

    if (PMIC_RAA27108X_ERRB_MODE_EDGES == p_errb->errb_mode)
    {
        /* Mode 1 enable sequence step 1: OPT_ERRB_CTRL1 = 0x00. */
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, PMIC_RAA27108X_ERRB_MODE1_SEQ_CLEAR);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        /* Mode 1 enable sequence step 2: OPT_ERRB_CTRL1 = 0x40 (OPT_ERRB_MODE = 1, OPT_ERRB_PER1 = 0).
         * Step 3 (ERRB_PER2 -> ERRB_CTRL2, 0x34) is done by raa27108x_errb_per_select. */
        return raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, value);
    }

    /* Mode 0: read-modify-write of OPT_ERRB_MODE / reserved bit 5 / OPT_ERRB_PER1. Bit 5 is always written 0. */
    return raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Apply the generated VMONB monitoring settings during Open.
 *
 * A period of input ignored disables VMONB monitoring. PER2 is written later because this write switches VMONB back to
 * PER1.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS Settings were written, or VMONB configuration is not enabled.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT A generated value is out of range.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_vmonb_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_vmonb_generated_cfg_t const * p_vmonb = p_extend->p_vmonb_cfg;

    if ((NULL == p_vmonb) || (false == p_vmonb->vmonb_config_enable))
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_vmonb->vmonb_per1 <= PMIC_RAA27108X_VMONB_TIMER_476_6_MS, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t const mask  = PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_MSK;
    uint8_t const value =
        (uint8_t) (((uint8_t) p_vmonb->vmonb_per1 << PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_POS) & mask);

    /* VMONB configuration / period -> OPT_VMONB_CTRL1. Period = ignored disables VMONB. */
    fsp_err_t err = raa27108x_opt_shadow_backup(p_ctrl, PMIC_RAA27108X_OPT_VMONB_CTRL1);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    p_ctrl->opt_shadow_applied = true;

    return raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_OPT_VMONB_CTRL1, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Configure BIST on DeepSTOP exit during Open.
 *
 * Only the DeepSTOP exit BIST bit is changed and KEEP leaves the register untouched. Close restores the original value.
 *
 * @param[in]  p_ctrl  Pointer to control structure.
 *
 * @retval FSP_SUCCESS Bit 4 was written and verified, or KEEP is selected.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT The generated value is out of range (parameter checking enabled).
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_ds_exit_bist_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (PMIC_RAA27108X_DS_EXIT_BIST_KEEP == p_extend->ds_exit_bist)
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_extend->ds_exit_bist <= PMIC_RAA27108X_DS_EXIT_BIST_DISABLE, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t const mask  = PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK;
    uint8_t const value = (PMIC_RAA27108X_DS_EXIT_BIST_ENABLE == p_extend->ds_exit_bist) ? mask : 0U;

    fsp_err_t err = raa27108x_opt_shadow_backup(p_ctrl, PMIC_RAA27108X_OPT_STATE_CTRL);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    p_ctrl->opt_shadow_applied = true;

    err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_OPT_STATE_CTRL, mask, value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Read back OPT_STATE_CTRL and confirm OPT_DS_EXIT_BIST. */
    return raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_OPT_STATE_CTRL, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Add one OPT field selection to a register mask/value pair.
 *
 * Every selection enum uses 0 = KEEP (field not written) and 1..N = field value 0..N-1.
 *
 * @param[in]     sel      Selected enum value (0 = KEEP).
 * @param[in]     max_sel  Largest valid enum value.
 * @param[in]     shift    Bit position of the field.
 * @param[in]     width    Field mask before shifting (0x01, 0x03 or 0x07).
 * @param[in,out] p_mask   Register mask to update.
 * @param[in,out] p_value  Register value to update.
 *
 * @retval FSP_SUCCESS              The field was added, or KEEP is selected.
 * @retval FSP_ERR_INVALID_ARGUMENT The selection is out of range.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_field_add (uint32_t const  sel,
                                          uint32_t const  max_sel,
                                          uint8_t const   shift,
                                          uint8_t const   width,
                                          uint8_t * const p_mask,
                                          uint8_t * const p_value)
{
    FSP_ERROR_RETURN(sel <= max_sel, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    if (0U != sel)
    {
        *p_mask  = (uint8_t) (*p_mask | (uint8_t) (width << shift));
        *p_value = (uint8_t) (*p_value | (uint8_t) ((uint8_t) ((sel - 1U) & width) << shift));
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write the selected bits of one OPT register (backup, read-modify-write, readback verify).
 *
 * Nothing is written when mask = 0 (all fields KEEP). The register is backed up first, so Open rollback and Close
 * restore the original value. Other bits of the register are kept.
 *
 * @param[in,out] p_ctrl  Pointer to the RAA27108X control block.
 * @param[in]     reg     OPT register address.
 * @param[in]     mask    Bits to write.
 * @param[in]     value   New value of the bits in mask.
 *
 * @retval FSP_SUCCESS The bits were written and verified, or nothing to write.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / backup / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_field_apply (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                            uint16_t const                         reg,
                                            uint8_t const                          mask,
                                            uint8_t const                          value)
{
    if (0U == mask)
    {
        return FSP_SUCCESS;
    }

    fsp_err_t err = raa27108x_opt_shadow_backup(p_ctrl, reg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    p_ctrl->opt_shadow_applied = true;

    err = raa27108x_register_rmw(p_ctrl, reg, mask, value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_opt_shadow_readback_verify(p_ctrl, reg, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Apply the dedicated fault response settings during Open.
 *
 * All selections are validated before the first write so an invalid configuration leaves no partial changes. KEEP
 * fields are not written.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS              Selected fields were written and verified, or nothing to do.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT A selection is out of range.
 * @retval FSP_ERR_UNSUPPORTED      An ASIL-D only fault response is selected on the ASIL-B variant.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_fault_resp_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_fault_resp_generated_cfg_t const * p_resp = p_extend->p_fault_resp_cfg;

    if (NULL == p_resp)
    {
        return FSP_SUCCESS;
    }

    /* Selections in pmic_raa27108x_flt_resp_field_t order (same order as g_raa27108x_flt_resp_field_info). */
    uint32_t const sel[PMIC_RAA27108X_FLT_RESP_FIELD_MAX] =
    {
        (uint32_t) p_resp->vbat_uvlo_resp,
        (uint32_t) p_resp->reg_chk_resp,
        (uint32_t) p_resp->sysclk_resp,
        (uint32_t) p_resp->errb_resp,
        (uint32_t) p_resp->vmonb_resp,
        (uint32_t) p_resp->vddio_resp,
        (uint32_t) p_resp->dcdc1_oc2_resp,
        (uint32_t) p_resp->dcdc1_sev_resp,
        (uint32_t) p_resp->dcdc1_warn_resp,
        (uint32_t) p_resp->dcdc2_sev_resp,
        (uint32_t) p_resp->dcdc2_warn_resp,
        (uint32_t) p_resp->ldo2_sev_resp,
        (uint32_t) p_resp->ldo2_warn_resp,
        (uint32_t) p_resp->ldo1_sev_resp,
        (uint32_t) p_resp->ldo1_warn_resp,
        (uint32_t) p_resp->ldo4_sev_resp,
        (uint32_t) p_resp->ldo4_warn_resp,
        (uint32_t) p_resp->ldo3_sev_resp,
        (uint32_t) p_resp->ldo3_warn_resp,
        (uint32_t) p_resp->tsd_resp,
        (uint32_t) p_resp->dcdc2_oc2_resp,
        (uint32_t) p_resp->arch_mon_resp,
        (uint32_t) p_resp->coremon_sev_uv_resp,
        (uint32_t) p_resp->coremon_sev_ov_resp,
        (uint32_t) p_resp->coremon_warn_uv_resp,
        (uint32_t) p_resp->coremon_warn_ov_resp,
        (uint32_t) p_resp->ldo0_sev_resp,
        (uint32_t) p_resp->ldo0_warn_resp,
        (uint32_t) p_resp->sspb_resp,
        (uint32_t) p_resp->rstb_resp,
        (uint32_t) p_resp->ldo4_tsd_shdn,
        (uint32_t) p_resp->ldo3_tsd_shdn,
        (uint32_t) p_resp->dcdc2_sev_shdn,
        (uint32_t) p_resp->dcdc2_warn_shdn,
        (uint32_t) p_resp->ldo4_sev_shdn,
        (uint32_t) p_resp->ldo4_warn_shdn,
        (uint32_t) p_resp->ldo3_sev_shdn,
        (uint32_t) p_resp->ldo3_warn_shdn,
        (uint32_t) p_resp->ldo2_sev_shdn,
        (uint32_t) p_resp->ldo2_warn_shdn,
        (uint32_t) p_resp->ldo1_sev_shdn,
        (uint32_t) p_resp->ldo1_warn_shdn,
        (uint32_t) p_resp->manual_fault_resp
    };

    /* Pass 1: check every selection and the device variant before any register is written. */
    fsp_err_t err = FSP_SUCCESS;
    for (uint32_t i = 0U; i < (uint32_t) PMIC_RAA27108X_FLT_RESP_FIELD_MAX; i++)
    {
        err = raa27108x_flt_resp_field_check(p_ctrl, (pmic_raa27108x_flt_resp_field_t) i, sel[i]); /* PRQA S 4342 # Advisory R-10.5 */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                               /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* Pass 2: build the mask and value of each register and write it once with readback verification. */
    uint8_t mask  = 0U;
    uint8_t value = 0U;
    for (uint32_t i = 0U; i < (uint32_t) PMIC_RAA27108X_FLT_RESP_FIELD_MAX; i++)
    {
        pmic_raa27108x_flt_resp_field_info_t const * const p_info = &g_raa27108x_flt_resp_field_info[i];

        err = raa27108x_opt_field_add(sel[i] + ((0U != sel[i]) ? (uint32_t) p_info->sel_offset : 0U),
                                      (uint32_t) p_info->max_sel + (uint32_t) p_info->sel_offset,
                                      p_info->pos,
                                      p_info->width,
                                      &mask,
                                      &value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        bool const last_of_reg = ((i + 1U) >= (uint32_t) PMIC_RAA27108X_FLT_RESP_FIELD_MAX) ||
                                 (g_raa27108x_flt_resp_field_info[i + 1U].reg != p_info->reg);
        if (last_of_reg)
        {
            err = raa27108x_flt_resp_field_write(p_ctrl, p_info->reg, mask, value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            mask  = 0U;
            value = 0U;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Check one fault response selection (ASIL-D only fields first, then range).
 *
 * @param[in] p_ctrl Pointer to the RAA27108X control block.
 * @param[in] field  Fault response field.
 * @param[in] sel    Selection (enum value of the field type, 0 = KEEP).
 *
 * @retval FSP_SUCCESS              The selection is valid (KEEP is always valid).
 * @retval FSP_ERR_INVALID_ARGUMENT The field or the selection is out of range.
 * @retval FSP_ERR_UNSUPPORTED      The field exists on the ASIL-D variant only.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_flt_resp_field_check (pmic_raa27108x_instance_ctrl_t const * const p_ctrl,
                                                 pmic_raa27108x_flt_resp_field_t const        field,
                                                 uint32_t const                               sel)
{
    FSP_ERROR_RETURN(field < PMIC_RAA27108X_FLT_RESP_FIELD_MAX, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    pmic_raa27108x_flt_resp_field_info_t const * const p_info = &g_raa27108x_flt_resp_field_info[field];

    /* The device variant is checked first: an ASIL-D only field selected on the ASIL-B variant is reported as
     * FSP_ERR_UNSUPPORTED even when the selection is also out of range. */
    if ((0U != sel) && p_info->asil_d_only)
    {
        pmic_raa27108x_extended_cfg_t const * p_extend =
            (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;         /* PRQA S 0316 # Advisory R-11.5 */
        FSP_ERROR_RETURN(PMIC_RAA27108X_VARIANT_ASIL_D == p_extend->p_wdt_extended_cfg->device_variant,
                         (FSP_ERR_UNSUPPORTED));                                     /* PRQA S 3432 # Advisory R-20.7 */
    }

    FSP_ERROR_RETURN(sel <= (uint32_t) p_info->max_sel, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write the selected bits of one fault response register.
 *
 * MANUAL_FAULT is never set here.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 * @param[in]     reg    Register address.
 * @param[in]     mask   Bits to write (0 = nothing to write).
 * @param[in]     value  New value of the bits in mask.
 *
 * @retval FSP_SUCCESS The bits were written and verified, or nothing to write.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / backup / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_flt_resp_field_write (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                 uint16_t const                         reg,
                                                 uint8_t const                          mask,
                                                 uint8_t const                          value)
{
    if (PMIC_RAA27108X_FAULT_RESP9 != reg)
    {
        return raa27108x_opt_field_apply(p_ctrl, reg, mask, value);
    }

    uint8_t const resp_mask = (uint8_t) (mask & PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_MSK);
    if (0U == resp_mask)
    {
        return FSP_SUCCESS;
    }

    fsp_err_t err = raa27108x_register_rmw(p_ctrl,
                                           PMIC_RAA27108X_FAULT_RESP9,
                                           (uint8_t) (PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_MSK |
                                                      PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_MSK),
                                           (uint8_t) (value & resp_mask));
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_FAULT_RESP9, resp_mask, value);
}

/*******************************************************************************************************************//**
 * @brief Apply the power sequencer slot settings during Open.
 *
 * DCDC1 always starts first and LDO0 is always on, so they have no slot. KEEP fields are not written.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS              Selected fields were written and verified, or nothing to do.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT A selection is out of range.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_seq_slot_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_seq_slot_generated_cfg_t const * p_slot = p_extend->p_seq_slot_cfg;

    if (NULL == p_slot)
    {
        return FSP_SUCCESS;
    }

    uint32_t const time_max = (uint32_t) PMIC_RAA27108X_SLOT_TIME_5MS;
    uint32_t const slot_max = (uint32_t) PMIC_RAA27108X_SEQ_SLOT_3;
    uint8_t        mask     = 0U;
    uint8_t        value    = 0U;

    /* OPT_SLOT_TIME: SLOT3 [5:4], SLOT2 [3:2], SLOT1 [1:0]. */
    fsp_err_t err = raa27108x_opt_field_add((uint32_t) p_slot->slot3_time, time_max, 4U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->slot2_time, time_max, 2U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->slot1_time, time_max, 0U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_apply(p_ctrl, PMIC_RAA27108X_OPT_SLOT_TIME, mask, value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* OPT_SLOT_DCDC: DCDC2 [1:0]. */
    mask  = 0U;
    value = 0U;
    err   = raa27108x_opt_field_add((uint32_t) p_slot->dcdc2_slot, slot_max, 0U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_apply(p_ctrl, PMIC_RAA27108X_OPT_SLOT_DCDC, mask, value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* OPT_SLOT_LDO: LDO4 [7:6], LDO3 [5:4], LDO2 [3:2], LDO1 [1:0]. */
    mask  = 0U;
    value = 0U;
    err   = raa27108x_opt_field_add((uint32_t) p_slot->ldo4_slot, slot_max, 6U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo3_slot, slot_max, 4U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo2_slot, slot_max, 2U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo1_slot, slot_max, 0U, 0x03U, &mask, &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_opt_field_apply(p_ctrl, PMIC_RAA27108X_OPT_SLOT_LDO, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Apply the LDO3/LDO4 operating mode during Open.
 *
 * Only the mode bits are changed, so the SPI frame format and secure access stay the same. KEEP fields are not written.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS              Selected mode bits were written and verified, or both fields are KEEP.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT A generated mode selection is out of range.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / backup / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_ldo_mode_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t const mode_max = (uint32_t) PMIC_RAA27108X_LDO_MODE_LDO;
    uint8_t        mask     = 0U;
    uint8_t        value    = 0U;

    /* OPT_DEV_MODE1: OPT_LDO3_MODE / OPT_LDO4_MODE (0 = Tracker, 1 = LDO). Other bits are not touched. */
    fsp_err_t err = raa27108x_opt_field_add((uint32_t) p_extend->ldo3_mode,
                                            mode_max,
                                            (uint8_t) PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_POS,
                                            (uint8_t) (PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_MSK >>
                                                       PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_POS),
                                            &mask,
                                            &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_extend->ldo4_mode,
                                  mode_max,
                                  (uint8_t) PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_POS,
                                  (uint8_t) (PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_MSK >>
                                             PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_POS),
                                  &mask,
                                  &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_opt_field_apply(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Apply the SST timer settings during Open.
 *
 * Only the selected bits are written and read back. KEEP fields are not written.
 *
 * @note The PMIC starts the SST timer before Open can run, so the OTP value applies to the first SST window after
 *       power-up. The applied value is lost after a PMIC restart.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS              Selected bits were written and verified, or all fields are KEEP.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT A generated selection is out of range.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / backup / readback verify error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_timer_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t mask  = 0U;
    uint8_t value = 0U;

    fsp_err_t err = raa27108x_opt_field_add((uint32_t) p_extend->sst_kick,
                                            (uint32_t) PMIC_RAA27108X_SST_KICK_REQUIRED,
                                            (uint8_t) PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_POS,
                                            (uint8_t) (PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_MSK >>
                                                       PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_POS),
                                            &mask,
                                            &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_extend->sst_timeout,
                                  (uint32_t) PMIC_RAA27108X_SST_TIMEOUT_65535MS,
                                  (uint8_t) PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_POS,
                                  (uint8_t) (PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_MSK >>
                                             PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_POS),
                                  &mask,
                                  &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_extend->sst_resp,
                                  (uint32_t) PMIC_RAA27108X_SST_RESP_CFG_CASE3,
                                  (uint8_t) PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_POS,
                                  (uint8_t) (PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_MSK >>
                                             PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_POS),
                                  &mask,
                                  &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_extend->sst_wdenb,
                                  (uint32_t) PMIC_RAA27108X_SST_WDENB_CANNOT_DISABLE,
                                  (uint8_t) PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_POS,
                                  (uint8_t) (PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_MSK >>
                                             PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_POS),
                                  &mask,
                                  &value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_opt_field_apply(p_ctrl, PMIC_RAA27108X_OPT_WDT_CONFIG1, mask, value);
}

/*******************************************************************************************************************//**
 * @brief Select the ERRB monitoring period from the configured mode during Open.
 *
 * Must be called after the ERRB configuration because that write switches ERRB back to PER1.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS ERRB_CTRL2 was written (Mode 1), or nothing to do (Mode 0 / ERRB configuration not enabled).
 * @retval FSP_ERR_ASSERTION A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT The generated PER2 value is out of range.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_errb_per_select (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_errb_generated_cfg_t const * p_errb = p_extend->p_errb_cfg;

    /* OPT_ERRB_MODE = 0 -> PER1: ERRB_CTRL2 is not written. */
    if ((NULL == p_errb) || (false == p_errb->errb_config_enable) ||
        (PMIC_RAA27108X_ERRB_MODE_EDGES != p_errb->errb_mode))
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_errb->errb_per2 <= PMIC_RAA27108X_MON_PER_476_6_MS, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* OPT_ERRB_MODE = 1 -> PER2: ERRB runtime control -> ERRB_CTRL2. */
    uint8_t const value = (uint8_t) (((uint32_t) p_errb->errb_per2 << PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_POS) &
                                     PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_MSK);

    return raa27108x_register_write(p_ctrl, PMIC_RAA27108X_ERRB_CTRL2, value);
}

/*******************************************************************************************************************//**
 * @brief Select the VMONB monitoring period during Open.
 *
 * Must be called after the VMONB configuration because that write switches VMONB back to PER1.
 *
 * @param[in,out] p_ctrl Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS VMONB_CTRL2 was written (PER2), or nothing to do (PER1 / VMONB configuration not enabled).
 * @retval FSP_ERR_ASSERTION A required pointer is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_ARGUMENT The generated PER2 value is out of range.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_vmonb_per_select (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg);                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_ctrl->p_cfg->p_extend);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_vmonb_generated_cfg_t const * p_vmonb = p_extend->p_vmonb_cfg;

    /* vmonb_used_per = PER1: VMONB_CTRL2 is not written. */
    if ((NULL == p_vmonb) || (false == p_vmonb->vmonb_config_enable) ||
        (PMIC_RAA27108X_VMONB_USED_PER2 != p_vmonb->vmonb_used_per))
    {
        return FSP_SUCCESS;
    }

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(p_vmonb->vmonb_per2 <= PMIC_RAA27108X_VMONB_TIMER_476_6_MS, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* vmonb_used_per = PER2: VMONB runtime control -> VMONB_CTRL2. */
    uint8_t const value = (uint8_t) (((uint32_t) p_vmonb->vmonb_per2 << PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_POS) &
                                     PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_MSK);

    return raa27108x_register_write(p_ctrl, PMIC_RAA27108X_VMONB_CTRL2, value);
}

/*******************************************************************************************************************//**
 * @brief Apply the generated pin direction and mode configuration.
 *
 * Configures the WDENB pin direction, then configures INTB, RSTB, and SSPB pins
 * in either mission or test mode according to the generated configuration.
 *
 * @param[in,out] p_ctrl  Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS  Generated settings were applied successfully.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return              Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_dir_config (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    pmic_raa27108x_pin_dir_cfg_t const * p_pin_dir_cfg = p_extend->p_pin_dir_cfg;

    /* Per-pin runtime values, indexed identically to g_raa27108x_test_pin_layouts[]. */
    const pmic_raa27108x_pin_cfg_mode_t modes[] =
    {
        p_pin_dir_cfg->intb_mode,
        p_pin_dir_cfg->rstb_mode,
        p_pin_dir_cfg->sspb_mode,
    };

    const uint8_t test_data[] =
    {
        p_pin_dir_cfg->intb_test_data,
        p_pin_dir_cfg->rstb_test_data,
        p_pin_dir_cfg->sspb_test_data,
    };

    /* Configure WDENB direction first. */
    fsp_err_t err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_WDENB_CTRL, (uint8_t) p_pin_dir_cfg->wdenb_dir);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Configure INTB, RSTB, SSPB using the shared helper. */
    for (uint32_t i = 0U; i < (sizeof(g_raa27108x_test_pin_layouts) / sizeof(g_raa27108x_test_pin_layouts[0])); i++)
    {
        err = raa27108x_test_pin_write(p_ctrl, &g_raa27108x_test_pin_layouts[i], modes[i], test_data[i]);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* Configure VDDIO externally connected. */
    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_VDDIO, p_pin_dir_cfg->vddio_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Apply optional OPT shadow settings.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 OPT shadow configuration was applied or no configuration was provided.
 * @retval FSP_ERR_INVALID_ARGUMENT    Invalid register, duplicate register, or reserved bit configuration.
 * @retval FSP_ERR_INVALID_DATA        Readback verification failed.
 * @retval FSP_ERR_UNSUPPORTED         OPT_EN_SEC_ACC was requested while secure_access_enable is false.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_shadow_apply (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_opt_shadow_cfg_t const * p_opt_shadow = p_extend->p_opt_shadow_cfg;
    uint8_t current_value = 0U;
    uint8_t write_value   = 0U;
    if ((NULL == p_opt_shadow) || (!p_opt_shadow->opt_shadow_config_enable) || (0U == p_opt_shadow->reg_cfg_count))
    {
        return FSP_SUCCESS;
    }

    fsp_err_t err = raa27108x_opt_shadow_validate(p_opt_shadow);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* OPT_DEV_MODE1 is written last so SPI CRC and secure access change only after all other entries.
     * The backup buffer must cover the raw entries plus every dedicated backup. */
    for (uint8_t pass = 0U; pass < 2U; pass++)
    {
        for (uint16_t i = 0U; i < p_opt_shadow->reg_cfg_count; i++)
        {
            pmic_raa27108x_opt_shadow_reg_cfg_t const * p_reg_cfg = &p_opt_shadow->p_reg_cfg[i];
            bool const is_dev_mode1 = (PMIC_RAA27108X_OPT_DEV_MODE1 == p_reg_cfg->reg);

            if ((0U == p_reg_cfg->reg) || (is_dev_mode1 != (1U == pass)))
            {
                continue;
            }

            pmic_raa27108x_opt_shadow_reg_info_t const * p_reg_info =
                raa27108x_opt_shadow_reg_info_get(p_reg_cfg->reg);
            current_value = 0U;
            write_value   = 0U;

            err = raa27108x_opt_shadow_backup(p_ctrl, p_reg_cfg->reg);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            p_ctrl->opt_shadow_applied = true;

            err = raa27108x_register_read(p_ctrl, p_reg_cfg->reg, &current_value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            /* Device-specific mask override (RAA271081). Zero selects the register table mask (RAA271084). */
            uint8_t const valid_mask = (0U != p_ctrl->opt_shadow_mask_override[i]) ?
                                       p_ctrl->opt_shadow_mask_override[i] : p_reg_info->valid_mask;

            write_value = (uint8_t) ((current_value & (uint8_t) ~valid_mask) |
                                     (p_reg_cfg->value & valid_mask));
            if (PMIC_RAA27108X_OPT_STATE_CTRL == p_reg_cfg->reg)
            {
                /* Reserved bit 5 of OPT_STATE_CTRL must always be written as 1. */
                write_value |= RAA27108X_OPT_STATE_CTRL_BIT5_MSK;
            }

            err = raa27108x_register_write(p_ctrl, p_reg_cfg->reg, write_value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            if (is_dev_mode1)
            {
                p_ctrl->protocol.crc_enable =
                    (0U != (write_value & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK));
            }

            err = raa27108x_opt_shadow_readback_verify(p_ctrl, p_reg_cfg->reg, valid_mask, write_value);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Validate an OPT shadow configuration before any register is modified.
 *
 * @param[in] p_opt_shadow              Pointer to OPT shadow configuration.
 *
 * @retval FSP_SUCCESS                  Configuration is valid.
 * @retval FSP_ERR_INVALID_ARGUMENT     Configuration pointer or register-entry count is invalid.
 * @retval FSP_ERR_UNSUPPORTED          OPT_EN_SEC_ACC is requested while secure_access_enable is false.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_shadow_validate (pmic_raa27108x_opt_shadow_cfg_t const * const p_opt_shadow)
{
    FSP_ERROR_RETURN(NULL != p_opt_shadow->p_reg_cfg, (FSP_ERR_INVALID_ARGUMENT));                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_opt_shadow->reg_cfg_count <= PMIC_RAA27108X_OPT_SHADOW_RAW_MAX, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    for (uint16_t i = 0U; i < p_opt_shadow->reg_cfg_count; i++)
    {
        pmic_raa27108x_opt_shadow_reg_cfg_t const * p_reg_cfg = &p_opt_shadow->p_reg_cfg[i];

        if (0U == p_reg_cfg->reg)
        {
            continue;
        }

        pmic_raa27108x_opt_shadow_reg_info_t const * p_reg_info =
            raa27108x_opt_shadow_reg_info_get(p_reg_cfg->reg);

        FSP_ERROR_RETURN(NULL != p_reg_info, (FSP_ERR_INVALID_ARGUMENT));                                           /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN(0U == (p_reg_cfg->value & (uint8_t) ~p_reg_info->valid_mask), (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

        if ((PMIC_RAA27108X_OPT_DEV_MODE1 == p_reg_cfg->reg) && (!p_opt_shadow->secure_access_enable))
        {
            /* OPT_EN_SEC_ACC is accepted only when secure_access_enable is set in the configuration. */
            uint8_t const unsupported_mask = PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK;
            FSP_ERROR_RETURN(0U == (p_reg_cfg->value & unsupported_mask), (FSP_ERR_UNSUPPORTED)); /* PRQA S 3432 # Advisory R-20.7 */
        }

        for (uint16_t j = (uint16_t) (i + 1U); j < p_opt_shadow->reg_cfg_count; j++)
        {
            if (0U == p_opt_shadow->p_reg_cfg[j].reg)
            {
                continue;
            }

            FSP_ERROR_RETURN(p_reg_cfg->reg != p_opt_shadow->p_reg_cfg[j].reg, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Return the valid writable mask for an exposed OPT shadow register.
 **********************************************************************************************************************/
static pmic_raa27108x_opt_shadow_reg_info_t const * raa27108x_opt_shadow_reg_info_get (uint16_t const reg)
{
    for (uint16_t i = 0U; i < (sizeof(g_raa27108x_opt_shadow_reg_info) / sizeof(g_raa27108x_opt_shadow_reg_info[0]));
         i++)
    {
        if (reg == g_raa27108x_opt_shadow_reg_info[i].reg)
        {
            return &g_raa27108x_opt_shadow_reg_info[i];
        }
    }

    return NULL;
}

/*******************************************************************************************************************//**
 * Save an OPT shadow register's original value once before it is modified.
 *
 * @param[in,out] p_ctrl                Pointer to the instance control block.
 * @param[in]     reg                   OPT shadow register address to back up.
 *
 * @retval FSP_SUCCESS                  Register was already backed up or was backed up successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT     Backup storage is full.
 * @retval FSP_ERR_INVALID_DATA         Register readback failed.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                              Other register-read error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_shadow_backup (pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint16_t const reg)
{
    for (uint16_t i = 0U; i < p_ctrl->opt_shadow_backup_count; i++)
    {
        if (reg == p_ctrl->opt_shadow_backup_reg[i])
        {
            return FSP_SUCCESS;
        }
    }

    FSP_ERROR_RETURN(p_ctrl->opt_shadow_backup_count < PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX, /* PRQA S 3432 # Advisory R-20.7 */
                     (FSP_ERR_INVALID_ARGUMENT));

    uint8_t   read_value = 0U;
    fsp_err_t err        = raa27108x_register_read(p_ctrl, reg, &read_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->opt_shadow_backup_reg[p_ctrl->opt_shadow_backup_count]   = reg;
    p_ctrl->opt_shadow_backup_value[p_ctrl->opt_shadow_backup_count] = read_value;
    p_ctrl->opt_shadow_backup_count++;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Restore backed-up OPT shadow values before close or open rollback.
 *
 * @param[in,out] p_ctrl                Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                  All backed-up registers were restored successfully or no backup existed.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                              First register-write error encountered during restore.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_shadow_restore (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t first_err = FSP_SUCCESS;

    for (uint16_t i = p_ctrl->opt_shadow_backup_count; i > 0U; i--)
    {
        uint16_t const  index = (uint16_t) (i - 1U);
        fsp_err_t const err   =
            raa27108x_register_write(p_ctrl,
                                     p_ctrl->opt_shadow_backup_reg[index],
                                     p_ctrl->opt_shadow_backup_value[index]);

        if ((PMIC_RAA27108X_OPT_DEV_MODE1 == p_ctrl->opt_shadow_backup_reg[index]) && (FSP_SUCCESS == err))
        {
            p_ctrl->protocol.crc_enable =
                (0U != (p_ctrl->opt_shadow_backup_value[index] & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK));
        }

        if ((FSP_SUCCESS == first_err) && (FSP_SUCCESS != err))
        {
            first_err = err;
        }
    }

    if (FSP_SUCCESS == first_err)
    {
        p_ctrl->opt_shadow_backup_count = 0U;
        p_ctrl->opt_shadow_applied      = false;
    }

    return first_err;
}

/*******************************************************************************************************************//**
 * Return the configured target protocol CRC mode after OPT shadow settings are applied.
 **********************************************************************************************************************/
static bool raa27108x_opt_shadow_target_crc_enable (pmic_raa27108x_extended_cfg_t const * const p_extend)
{
    pmic_raa27108x_opt_shadow_cfg_t const * p_opt_shadow = p_extend->p_opt_shadow_cfg;

    if ((NULL == p_opt_shadow) || (!p_opt_shadow->opt_shadow_config_enable) || (NULL == p_opt_shadow->p_reg_cfg))
    {
        return p_extend->crc_enable;
    }

    for (uint16_t i = 0U; i < p_opt_shadow->reg_cfg_count; i++)
    {
        pmic_raa27108x_opt_shadow_reg_cfg_t const * p_reg_cfg = &p_opt_shadow->p_reg_cfg[i];

        if (PMIC_RAA27108X_OPT_DEV_MODE1 == p_reg_cfg->reg)
        {
            return 0U != (p_reg_cfg->value & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK);
        }
    }

    return p_extend->crc_enable;
}

/*******************************************************************************************************************//**
 * Read back a register written by a runtime API and verify the bits in valid_mask.
 *
 * Runtime APIs report a mismatch as FSP_ERR_WRITE_FAILED.
 *
 * @param[in,out] p_ctrl          Pointer to the instance control block.
 * @param[in]     reg             Register address.
 * @param[in]     valid_mask      Bits to compare.
 * @param[in]     expected_value  Value written.
 *
 * @retval FSP_SUCCESS            The register holds the written bits.
 * @retval FSP_ERR_WRITE_FAILED   Readback mismatch.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_runtime_readback_verify (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                    uint16_t const                         reg,
                                                    uint8_t const                          valid_mask,
                                                    uint8_t const                          expected_value)
{
    uint8_t   read_value = 0U;
    fsp_err_t err        = raa27108x_register_read(p_ctrl, reg, &read_value);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN((read_value & valid_mask) == (expected_value & valid_mask), (FSP_ERR_WRITE_FAILED)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read back a register and verify configured OPT shadow bits by valid mask.
 *
 * @param[in,out] p_ctrl                Pointer to the instance control block.
 * @param[in]     reg                   OPT shadow register address to verify.
 * @param[in]     valid_mask            Bit mask of writable and verifiable fields.
 * @param[in]     expected_value        Expected raw OPT shadow register value before masking.
 *
 * @retval FSP_SUCCESS                  Readback matched the expected masked value.
 * @retval FSP_ERR_ASSERTION            p_ctrl is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_DATA         Readback data does not match the expected masked value.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @return                              Register-read error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_opt_shadow_readback_verify (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                       uint16_t const                         reg,
                                                       uint8_t const                          valid_mask,
                                                       uint8_t const                          expected_value)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif
    uint8_t   read_value = 0U;
    fsp_err_t err        = raa27108x_register_read(p_ctrl, reg, &read_value);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN((read_value & valid_mask) == (expected_value & valid_mask), (FSP_ERR_INVALID_DATA)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Delay for the requested number of microseconds using the configured timer instance.
 *
 * The timer period is calculated from the timer clock frequency. The function starts the timer and waits until the
 * timer callback reports a cycle-end event.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     usec                 Delay time in microseconds.
 *
 * @retval FSP_SUCCESS                 Delay completed successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer clock frequency is zero or the requested period cannot fit in uint32_t.
 * @retval FSP_ERR_TIMEOUT             Timer stopped or stalled before the callback reported completion.
 * @return                            Timer driver-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_delay_us (pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint32_t usec)
{
    pmic_raa27108x_extended_cfg_t const * p_extend = (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    timer_instance_t const              * p_timer  = p_extend->p_timer_instance;

    timer_info_t info;
    fsp_err_t    err = p_timer->p_api->infoGet(p_timer->p_ctrl, &info);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U != info.clock_frequency, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Round up to avoid a shorter delay. */
    uint64_t ticks64 =
        (((uint64_t) usec * (uint64_t) info.clock_frequency) + (RAA27108X_USEC_PER_SEC - 1ULL)) /
        RAA27108X_USEC_PER_SEC;

    if (0U == ticks64)
    {
        ticks64 = 1U;
    }

    FSP_ERROR_RETURN(ticks64 <= RAA27108X_UINT32_MAX, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    err = p_timer->p_api->stop(p_timer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                   /* PRQA S 3432 # Advisory R-20.7 */

    err = p_timer->p_api->periodSet(p_timer->p_ctrl, (uint32_t) ticks64);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                   /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->timer_elapsed = 0U;

    err = p_timer->p_api->start(p_timer->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint64_t const timeout_us = (uint64_t) usec +
                                ((uint64_t) usec / RAA27108X_DELAY_TIMEOUT_MARGIN_DIV) +
                                RAA27108X_DELAY_TIMEOUT_MARGIN_US;
    uint64_t elapsed_us = 0U;

    while ((RAA27108X_TIMER_ELAPSED != p_ctrl->timer_elapsed) && (elapsed_us < timeout_us))
    {
        timer_status_t status;

        err = p_timer->p_api->statusGet(p_timer->p_ctrl, &status);
        if (FSP_SUCCESS != err)
        {
            (void) p_timer->p_api->stop(p_timer->p_ctrl);

            return err;
        }

        if (TIMER_STATE_COUNTING != status.state)
        {
            (void) p_timer->p_api->stop(p_timer->p_ctrl);

            /* with a one-shot timer the cycle-end callback may have fired between the flag check and
             * statusGet (timer already STOPPED): the delay has elapsed, this is not a timeout. */
            return (RAA27108X_TIMER_ELAPSED == p_ctrl->timer_elapsed) ? FSP_SUCCESS : FSP_ERR_TIMEOUT;
        }

        R_BSP_SoftwareDelay(RAA27108X_DELAY_POLL_US, BSP_DELAY_UNITS_MICROSECONDS);
        elapsed_us += RAA27108X_DELAY_POLL_US;
    }

    if (RAA27108X_TIMER_ELAPSED != p_ctrl->timer_elapsed)
    {
        (void) p_timer->p_api->stop(p_timer->p_ctrl);

        return FSP_ERR_TIMEOUT;
    }

    return p_timer->p_api->stop(p_timer->p_ctrl);
}

/*******************************************************************************************************************//**
 * Delay for the requested number of milliseconds using the configured timer instance.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     msec                 Delay time in milliseconds.
 *
 * @retval FSP_SUCCESS                 Delay completed successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT    Millisecond value overflows when converted to microseconds.
 * @retval FSP_ERR_TIMEOUT             Timer stopped or stalled before the callback reported completion.
 * @return                            Timer driver-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_delay_ms (pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint32_t msec)
{
    FSP_ERROR_RETURN(msec <= (RAA27108X_UINT32_MAX / RAA27108X_USEC_PER_MSEC), (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_delay_us(p_ctrl, (msec * RAA27108X_USEC_PER_MSEC));
}

/*******************************************************************************************************************//**
 * Timer callback used by RAA27108X delay helper functions.
 *
 * @param[in] p_args                   Pointer to timer callback arguments.
 **********************************************************************************************************************/
static void raa27108x_timer_callback (timer_callback_args_t * p_args)                               /* PRQA S 3673 # Advisory R-8.13 */
{
    pmic_raa27108x_instance_ctrl_t * p_ctrl = (pmic_raa27108x_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316, 0311 # Advisory R-11.5, Required R-11.8 */
    if (TIMER_EVENT_CYCLE_END == p_args->event)
    {
        p_ctrl->timer_elapsed = RAA27108X_TIMER_ELAPSED;
    }
}

/*******************************************************************************************************************//**
 * Validate generated and runtime watchdog settings.
 *
 * This function checks runtime counter ranges and timing relationships before programming watchdog registers.
 *
 * @param[in] p_cfg                    Pointer to generated watchdog configuration.
 * @param[in] p_runtime                Pointer to runtime watchdog configuration.
 *
 * @retval FSP_SUCCESS                 Watchdog configuration is valid.
 * @retval FSP_ERR_INVALID_ARGUMENT    A watchdog parameter is outside the valid range.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wdt_config_validate (pmic_raa27108x_wdt_generated_cfg_t const * const p_cfg,
                                                pmic_wdt_mode_t const * const                    p_runtime)
{
    FSP_ERROR_RETURN(p_runtime->fast_count_tick <= PMIC_RAA27108X_WDT_LLCNT_WDT_LLCNT_MSK, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_runtime->slow_count_tick <= PMIC_RAA27108X_WDT_ULCNT_WDT_ULCNT_MSK, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    /* The tick selectors index g_raa27108x_wdt_tick_us[]: reject out-of-range values before the lookup. */
    FSP_ERROR_RETURN(p_cfg->fast_tick <= PMIC_RAA27108X_WDT_TICK_1_S, (FSP_ERR_INVALID_ARGUMENT));                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_cfg->slow_tick <= PMIC_RAA27108X_WDT_TICK_1_S, (FSP_ERR_INVALID_ARGUMENT));                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(p_cfg->timeout_tick <= PMIC_RAA27108X_WDT_TICK_1_S, (FSP_ERR_INVALID_ARGUMENT));                   /* PRQA S 3432 # Advisory R-20.7 */

    uint32_t const lower_period   = (uint32_t) p_runtime->fast_count_tick * g_raa27108x_wdt_tick_us[p_cfg->fast_tick];
    uint32_t const upper_period   = (uint32_t) p_runtime->slow_count_tick * g_raa27108x_wdt_tick_us[p_cfg->slow_tick];
    uint32_t const timeout_period = (uint32_t) p_cfg->timeout_count * g_raa27108x_wdt_tick_us[p_cfg->timeout_tick];
    FSP_ERROR_RETURN(lower_period < upper_period, (FSP_ERR_INVALID_ARGUMENT));   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(upper_period < timeout_period, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Program the RAA27108X watchdog registers from generated and runtime settings.
 *
 * This function writes watchdog mode, window counts, tick configuration, timeout configuration, accumulator thresholds,
 * and optional accumulator clear commands.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     p_cfg                Pointer to generated watchdog configuration.
 * @param[in]     p_runtime            Pointer to runtime watchdog configuration.
 *
 * @retval FSP_SUCCESS                 Watchdog registers were programmed successfully.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register access error returned by the lower layer.
 *
 * @note This function assumes parameters were validated by raa27108x_wdt_config_validate before being called.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wdt_configure_registers (pmic_raa27108x_instance_ctrl_t * const           p_ctrl,
                                                    pmic_raa27108x_wdt_generated_cfg_t const * const p_cfg,
                                                    pmic_wdt_mode_t const * const                    p_runtime)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Question-answer modes are ASIL-D only. */
    if (PMIC_RAA27108X_VARIANT_ASIL_D == p_cfg->device_variant)
    {
        uint8_t mode = RAA27108X_WDT_MODE_16QA;

        if (PMIC_RAA27108X_WDT_KICK_BASIC == p_cfg->kick_mode)
        {
            mode = RAA27108X_WDT_MODE_BASIC;
        }
        else if (PMIC_RAA27108X_WDT_KICK_4QA == p_cfg->kick_mode)
        {
            mode = RAA27108X_WDT_MODE_4QA;
        }
        else
        {
            ;                          /* do nothing */
        }

        uint8_t lfsr_mode = 0U;

        if (PMIC_RAA27108X_WDT_LFSR_INCREMENTING == p_cfg->lfsr_mode)
        {
            lfsr_mode = PMIC_RAA27108X_WDT_CONFIG3_WDT_DIS_LFSR_MSK;
        }

        /* Preserve unrelated CONFIG3 fields. */
        uint8_t const config3 = (uint8_t) (mode | lfsr_mode);

        err = raa27108x_register_rmw(p_ctrl,
                                     PMIC_RAA27108X_WDT_CONFIG3,
                                     PMIC_RAA27108X_WDT_CONFIG3_WDT_MODE_MSK |
                                     PMIC_RAA27108X_WDT_CONFIG3_WDT_DIS_LFSR_MSK,
                                     config3);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_LLCNT, p_runtime->fast_count_tick);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));     /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_ULCNT, p_runtime->slow_count_tick);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));     /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const ticks = (uint8_t) (((uint32_t) p_cfg->fast_tick << PMIC_RAA27108X_WDT_TICK_WDT_LLTICK_POS) |
                                     ((uint32_t) p_cfg->slow_tick << PMIC_RAA27108X_WDT_TICK_WDT_ULTICK_POS));

    err = raa27108x_register_rmw(p_ctrl,
                                 PMIC_RAA27108X_WDT_TICK,
                                 PMIC_RAA27108X_WDT_TICK_WDT_LLTICK_MSK |
                                 PMIC_RAA27108X_WDT_TICK_WDT_ULTICK_MSK,
                                 ticks);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_rmw(p_ctrl,
                                 PMIC_RAA27108X_WDT_TOTICK,
                                 PMIC_RAA27108X_WDT_TOTICK_WDT_TOTICK_MSK,
                                 (uint8_t) p_cfg->timeout_tick);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_TOCNT, p_cfg->timeout_count);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t pin_kick = 0U;

    if (p_cfg->pin_kick_enable)
    {
        pin_kick = PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_CTRL_MSK;
    }

    uint8_t const config2 =
        (uint8_t) (((uint32_t) p_cfg->accumulator_response << PMIC_RAA27108X_WDT_CONFIG2_WDT_ACC_FAULT_RESP_POS) |
                   ((uint32_t) p_cfg->timeout_accumulator_response <<
                    PMIC_RAA27108X_WDT_CONFIG2_WDT_TOACC_FAULT_RESP_POS) |
                   pin_kick |
                   ((uint32_t) p_cfg->pin_kick_edge << PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_EDGE_POS));

    err = raa27108x_register_rmw(p_ctrl,
                                 PMIC_RAA27108X_WDT_CONFIG2,
                                 PMIC_RAA27108X_WDT_CONFIG2_WDT_ACC_FAULT_RESP_MSK |
                                 PMIC_RAA27108X_WDT_CONFIG2_WDT_TOACC_FAULT_RESP_MSK |
                                 PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_CTRL_MSK |
                                 PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_EDGE_MSK,
                                 config2);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_ACC_THRESH, p_cfg->accumulator_threshold);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_rmw(p_ctrl,
                                 PMIC_RAA27108X_WDT_TOACC_THRESH,
                                 PMIC_RAA27108X_WDT_TOACC_THRESH_WDT_TOACC_THRESH_MSK,
                                 p_cfg->timeout_accumulator_threshold);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if (p_cfg->accumulator_clear_on_configure)
    {
        err = raa27108x_register_write(p_ctrl,
                                       PMIC_RAA27108X_WDT_ACC_CLEAR,
                                       PMIC_RAA27108X_WDT_ACC_CLEAR_WDT_ACC_CLEAR_MSK);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    if (p_cfg->timeout_accumulator_clear_on_configure)
    {
        err = raa27108x_register_write(p_ctrl,
                                       PMIC_RAA27108X_WDT_TOACC_CLEAR,
                                       PMIC_RAA27108X_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_MSK);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Write the watchdog kick register for the active watchdog mode.
 *
 * For the configured device variant and active watchdog mode, this function writes the basic kick value or calculates
 * the Q&A answer from the current watchdog LFSR before writing the kick register.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Watchdog kick was written successfully.
 * @retval FSP_ERR_INVALID_MODE        Active watchdog mode is invalid.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Watchdog was not running after the refresh write.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wdt_kick (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_device_variant_t const device_variant = p_extend->p_wdt_extended_cfg->device_variant;
    uint8_t kick = RAA27108X_WDT_BASIC_KICK_VALUE;

    /* Question-answer modes are ASIL-D only: read the active mode and derive the answer from the LFSR.
     * ASIL-B supports Basic mode only and always writes the basic kick value. */
    if (PMIC_RAA27108X_VARIANT_ASIL_D == device_variant)
    {
        uint8_t   config3 = 0U;
        fsp_err_t err     = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_WDT_CONFIG3, &config3);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        uint8_t const mode = config3 & PMIC_RAA27108X_WDT_CONFIG3_WDT_MODE_MSK;

        if ((RAA27108X_WDT_MODE_4QA == mode) || (RAA27108X_WDT_MODE_16QA == mode))
        {
            uint8_t lfsr = 0U;

            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_WDT_LFSR, &lfsr);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            if (RAA27108X_WDT_MODE_4QA == mode)
            {
                kick = raa27108x_wdt_4qa_answer_calculate(lfsr);
            }
            else
            {
                uint8_t const answer_index =
                    (uint8_t) ((config3 & PMIC_RAA27108X_WDT_CONFIG3_WDT_ANS_IDX_MSK) >>
                               PMIC_RAA27108X_WDT_CONFIG3_WDT_ANS_IDX_POS);

                kick = raa27108x_wdt_16qa_answer_calculate(lfsr, answer_index);
            }
        }
        else
        {
            FSP_ERROR_RETURN(RAA27108X_WDT_MODE_BASIC == mode, (FSP_ERR_INVALID_MODE)); /* PRQA S 3432 # Advisory R-20.7 */
        }
    }

    fsp_err_t err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_KICK_REG, kick);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_wdt_running_verify(p_ctrl, true);
}

/*******************************************************************************************************************//**
 * Calculate the 4QA watchdog answer from the current LFSR value.
 *
 * @param[in] lfsr                     Current watchdog LFSR value.
 *
 * @return                            Calculated 4QA watchdog answer.
 **********************************************************************************************************************/
static uint8_t raa27108x_wdt_4qa_answer_calculate (uint8_t lfsr)
{
    /* The two MSBs select the 4QA rule. */
    uint8_t const token = (uint8_t) (lfsr >> PMIC_RAA27108X_WDT_4QA_TOKEN_POS);

    uint8_t const upper = lfsr & PMIC_RAA27108X_WDT_4QA_UPPER_MSK;
    uint8_t const lower = lfsr & PMIC_RAA27108X_WDT_4QA_LOWER_MSK;
    uint8_t       result;

    switch (token)
    {
        case 0U:
        {
            result = lfsr;
            break;
        }

        case 1U:
        {
            result = (uint8_t) ((uint32_t) upper | (((uint32_t) lower << 1U) & PMIC_RAA27108X_WDT_4QA_LOWER_MSK));
            break;
        }

        case 2U:
        {
            result = (uint8_t) (upper | (lower >> 1U));
            break;
        }

        default:
        {
            result = (uint8_t) (upper | ((uint8_t) ~lower & PMIC_RAA27108X_WDT_4QA_LOWER_MSK));
            break;
        }
    }

    return result;
}

/*******************************************************************************************************************//**
 * Look up the 16QA watchdog answer from the current LFSR value and answer index.
 *
 * @param[in] lfsr                     Current watchdog LFSR value.
 * @param[in] answer_index             Watchdog answer index.
 *
 * @return                            16QA watchdog answer value.
 **********************************************************************************************************************/
static uint8_t raa27108x_wdt_16qa_answer_calculate (uint8_t lfsr, uint8_t answer_index)
{
    return g_raa27108x_wdt_16qa_answer[(lfsr >> 4U) & 0x0FU][answer_index & 0x03U];
}

/*******************************************************************************************************************//**
 * Verify the RAA27108X watchdog running state.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     expected_running     Expected WDT_RUNNING state.
 *
 * @retval FSP_SUCCESS                 Watchdog running state matches the expected state.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Watchdog running state does not match the expected state.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wdt_running_verify (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                               bool const                             expected_running)
{
    uint8_t   ctrl1 = 0U;
    fsp_err_t err   = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_WDT_CTRL1, &ctrl1);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                   /* PRQA S 3432 # Advisory R-20.7 */

    bool const running = (0U != (ctrl1 & PMIC_RAA27108X_WDT_CTRL1_WDT_RUNNING_MSK));
    FSP_ERROR_RETURN(expected_running == running, (FSP_ERR_INVALID_HW_CONDITION)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop the RAA27108X watchdog.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Watchdog stop command was written successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION Hardware condition is invalid for this operation.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wdt_stop (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_CTRL2, PMIC_RAA27108X_WDT_CTRL2_WDT_STOP_MSK);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_wdt_running_verify(p_ctrl, false);
}

/*******************************************************************************************************************//**
 * Start the RAA27108X watchdog.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 *
 * @retval FSP_SUCCESS                 Watchdog start command was written successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION Hardware condition is invalid for this operation.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                            Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wdt_start (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_CTRL1, PMIC_RAA27108X_WDT_CTRL1_WDT_START_MSK);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return raa27108x_wdt_running_verify(p_ctrl, true);
}

/*******************************************************************************************************************//**
 * Roll back resources opened during a failed open sequence.
 *
 * This function closes timer, CRC, and transport resources that may have been opened before an error occurred, then
 * clears the control block.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 * @param[in]     p_extend             Pointer to RAA27108X extended configuration.
 **********************************************************************************************************************/
static void raa27108x_open_rollback (pmic_raa27108x_instance_ctrl_t * const      p_ctrl,
                                     pmic_raa27108x_extended_cfg_t const * const p_extend)
{
    if (p_ctrl->opt_shadow_applied)
    {
        (void) raa27108x_opt_shadow_restore(p_ctrl);
    }

    if (p_ctrl->timer_open)
    {
        (void) p_extend->p_timer_instance->p_api->close(p_extend->p_timer_instance->p_ctrl);
    }

    if (p_ctrl->crc_open)
    {
        (void) p_extend->p_crc_instance->p_api->close(p_extend->p_crc_instance->p_ctrl);
    }

    (void) p_extend->p_transport_instance->p_api->close(p_extend->p_transport_instance->p_ctrl);
    raa27108x_ctrl_clear(p_ctrl);
}

/*******************************************************************************************************************//**
 * Clear the RAA27108X control block runtime state.
 *
 * @param[in,out] p_ctrl               Pointer to the RAA27108X control block.
 **********************************************************************************************************************/
static void raa27108x_ctrl_clear (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    p_ctrl->open  = 0U;
    p_ctrl->p_cfg = NULL;
    p_ctrl->protocol.p_transport_instance = NULL;
    p_ctrl->protocol.p_crc_instance       = NULL;
    p_ctrl->protocol.crc_enable           = false;
    p_ctrl->device_id     = 0U;
    p_ctrl->device_rev    = 0U;
    p_ctrl->timer_elapsed = 0U;
    p_ctrl->timer_open    = false;
    p_ctrl->crc_open      = false;
    for (uint16_t i = 0U; i < PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX; i++)
    {
        p_ctrl->opt_shadow_backup_reg[i]    = 0U;
        p_ctrl->opt_shadow_backup_value[i]  = 0U;
        p_ctrl->opt_shadow_mask_override[i] = 0U;
    }

    p_ctrl->opt_shadow_backup_count  = 0U;
    p_ctrl->opt_shadow_applied       = false;
    p_ctrl->ds_snapshot.valid        = false;
    p_ctrl->ds_snapshot.ds_exit_bist = false;
    p_ctrl->ds_snapshot.errb_ctrl1   = 0U;
    p_ctrl->ds_snapshot.errb_ctrl2   = 0U;
    p_ctrl->ds_snapshot.vmonb_ctrl2  = 0U;
    p_ctrl->sst_fail_pin             = PMIC_RAA27108X_SST_FAIL_NONE;
    p_ctrl->sst_from_ds_exit         = false;
    p_ctrl->sst_attempt_count        = 0U;
    p_ctrl->rstb_cnt                 = 0U;
    p_ctrl->secure_access_active     = false;
    p_ctrl->pmic_restarted           = false;
    p_ctrl->protocol.crc_error       = false;
    p_ctrl->device_model             = PMIC_RAA27108X_DEVICE_RAA271084;
    p_ctrl->configure_coremon        = false;
    p_ctrl->configure_qa_wdt         = false;
}

/*******************************************************************************************************************//**
 * @brief Reads the current sequencer state of the PMIC.
 *
 * Reads the CONTROLLER_STATE register and extracts the sequencer state.
 *
 * @param[in]  p_ctrl       Pointer to the instance control block.
 * @param[out] p_seq_state  Pointer to store the decoded sequencer state.
 *
 * @retval FSP_SUCCESS      Sequencer state read successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_read_sequencer_state (pmic_raa27108x_instance_ctrl_t * const   p_ctrl,
                                                 pmic_raa27108x_sequencer_state_t * const p_seq_state)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_seq_state);   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t   reg_data = 0U;
    fsp_err_t err      = FSP_SUCCESS;

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_CONTROLLER_STATE, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                  /* PRQA S 3432 # Advisory R-20.7 */

    /* Map the field to the driver state type. */
    *p_seq_state =
        (pmic_raa27108x_sequencer_state_t) (uint8_t) ((reg_data & /* PRQA S 4342 # Advisory R-10.5 */
                                                       PMIC_RAA27108X_CONTROLLER_STATE_SEQUENCER_STATE_MSK) >>
                                                      PMIC_RAA27108X_CONTROLLER_STATE_SEQUENCER_STATE_POS);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reads the current Functional Safety (FuSa) state of the PMIC.
 *
 * Reads the FUSA_STATE register and extracts the safety monitor state.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 * @param[out] p_state  Pointer to store the decoded FuSa state.
 *
 * @retval FSP_SUCCESS                  FuSa state read successfully.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_read_fusa_state (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                            pmic_raa27108x_fusa_state_t * const    p_state)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_state);       /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t   reg_data = 0U;
    fsp_err_t err      = FSP_SUCCESS;

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FUSA_STATE, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                          /* PRQA S 3432 # Advisory R-20.7 */

    /* Map the field to the driver state type. */
    *p_state =
        (pmic_raa27108x_fusa_state_t) (uint8_t) ((reg_data & PMIC_RAA27108X_FUSA_STATE_FUSA_STATE_MSK) >> /* PRQA S 4342 # Advisory R-10.5 */
                                                 PMIC_RAA27108X_FUSA_STATE_FUSA_STATE_POS);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Wait for a status pin to go HIGH within the shared SST time budget.
 *
 * Stops early if the PMIC leaves the self-test states for anything other than ACTIVE.
 *
 * @param[in]     p_ctrl          Pointer to the instance control block.
 * @param[in,out] p_remaining_us  Remaining SST wait budget in microseconds (updated on return).
 * @param[in]     pin_check       Identifier of the pin to monitor.
 *
 * @retval FSP_SUCCESS                Target pin asserted HIGH before the budget ran out.
 * @retval FSP_ERR_TIMEOUT            Pin did not assert HIGH within the remaining budget.
 * @retval FSP_ERR_INVALID_STATE      The PMIC left SST to a state other than ACTIVE while waiting.
 * @retval FSP_ERR_INVALID_DATA       Invalid configuration or data.
 * @retval FSP_ERR_INVALID_ARGUMENT   Invalid argument provided.
 * @retval FSP_ERR_ASSERTION          A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wait_pin (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                     uint32_t * const                       p_remaining_us,
                                     pmic_raa27108x_check_pin_t             pin_check)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_remaining_us); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   reg_data = 0U;
    pmic_raa27108x_fusa_state_t fusa_state = PMIC_RAA27108X_FUSA_STATE_OFF;
    uint32_t step_us = 0U;

    uint16_t reg_addr;
    uint8_t  pin_mask;

    if (PMIC_RAA27108X_CHECK_PIN_VMONB == pin_check)
    {
        reg_addr = PMIC_RAA27108X_VMONOUT_PIN_CTRL;
        pin_mask = PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_MSK;
    }
    else
    {
        reg_addr = PMIC_RAA27108X_ERRB_PIN_CTRL;
        pin_mask = PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_MSK;
    }

    /* 1. Pin first: no delay when the pin is already HIGH (fast path). */
    err = raa27108x_register_read(p_ctrl, reg_addr, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    while (0U == (reg_data & pin_mask))
    {
        /* 2. FUSA state: stop at once if the PMIC left SST to a state other than ACTIVE. */
        err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if ((PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST != fusa_state) &&
            (PMIC_RAA27108X_FUSA_STATE_VMON_DETECT != fusa_state) &&
            (PMIC_RAA27108X_FUSA_STATE_ACTIVE != fusa_state))
        {
            return FSP_ERR_INVALID_STATE;
        }

        /* 3. Shared budget used up: the pin did not go HIGH in time. */
        if (0U == *p_remaining_us)
        {
            return FSP_ERR_TIMEOUT;
        }

        /* 4. Wait 1 ms (or the remaining fraction), then read the pin again. */
        step_us = (*p_remaining_us >= RAA27108X_USEC_PER_MSEC) ? RAA27108X_USEC_PER_MSEC : *p_remaining_us;

        err = raa27108x_delay_us(p_ctrl, step_us);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        *p_remaining_us -= step_us;

        err = raa27108x_register_read(p_ctrl, reg_addr, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief Wait for the VMONB pin to go HIGH when VMONB monitoring is active.
 *
 * The wait is skipped when the period in use is input ignored.
 *
 * @param[in]     p_ctrl          Pointer to the instance control block.
 * @param[in,out] p_remaining_us  Remaining shared SST wait budget in microseconds.
 *
 * @retval FSP_SUCCESS      VMONB asserted HIGH, or the wait was skipped (period in use = Ignore).
 * @retval FSP_ERR_TIMEOUT  VMONB did not assert HIGH within the remaining SST budget.
 * @retval FSP_ERR_INVALID_STATE  The PMIC left SST to a state other than ACTIVE while waiting.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wait_vmonb_high (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                            uint32_t * const                       p_remaining_us)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_remaining_us); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t   reg_data   = 0U;
    uint8_t   per_in_use = 0U;
    fsp_err_t err        = FSP_SUCCESS;

    /* Step 1: read VMONB_CTRL2 to know whether PER1 or PER2 is in use. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_VMONB_CTRL2, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Step 2: get the period in use. */
    if (0U != (reg_data & PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER_USED_MSK))
    {
        /* VMONB_PER_USED = 1: PER2 (VMONB_CTRL2.VMONB_PER2) is in use. */
        per_in_use = (uint8_t) ((reg_data & PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_MSK) >>
                                PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_POS);
    }
    else
    {
        /* VMONB_PER_USED = 0: PER1 (OPT_VMONB_CTRL1.OPT_VMONB_PER1) is in use. */
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_VMONB_CTRL1, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        per_in_use = (uint8_t) ((reg_data & PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_MSK) >>
                                PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_POS);
    }

    /* Step 3: period in use = Ignore -> VMONB input is not monitored, no wait. */
    if ((uint8_t) PMIC_RAA27108X_VMONB_TIMER_IGNORED == per_in_use)
    {
        return FSP_SUCCESS;
    }

    /* Step 4: wait for VMONB HIGH. */
    err = raa27108x_wait_pin(p_ctrl, p_remaining_us, PMIC_RAA27108X_CHECK_PIN_VMONB);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return err;
}

/*********************************************************************************************************************/

/**
 * @brief Wait for the ERRB pin to go HIGH when ERRB monitoring is active.
 *
 * The wait is skipped when the period in use is input ignored.
 *
 * @param[in]     p_ctrl          Pointer to the instance control block.
 * @param[in,out] p_remaining_us  Remaining shared SST wait budget in microseconds.
 *
 * @retval FSP_SUCCESS      ERRB asserted HIGH, or the wait was skipped (period in use = Ignore).
 * @retval FSP_ERR_TIMEOUT  ERRB did not assert HIGH within the remaining SST budget.
 * @retval FSP_ERR_INVALID_STATE  The PMIC left SST to a state other than ACTIVE while waiting.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wait_errb_high (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                           uint32_t * const                       p_remaining_us)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_remaining_us); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t   reg_data   = 0U;
    uint8_t   per_in_use = 0U;
    fsp_err_t err        = FSP_SUCCESS;

    /* Step 1: read ERRB_CTRL2: ERRB_PER_USED and PER2. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_ERRB_CTRL2, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Step 2: get the period in use from ERRB_PER_USED only (OPT_ERRB_MODE is not used). */
    if (0U != (reg_data & PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER_USED_MSK))
    {
        /* ERRB_PER_USED = 1: PER2 (ERRB_CTRL2.ERRB_PER2) is in use. */
        per_in_use = (uint8_t) ((reg_data & PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_MSK) >>
                                PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_POS);
    }
    else
    {
        /* PER1 is in use. After an MCU reset or DeepSTOP exit in Mode 1, PER1 is ignored so the wait is skipped
         * until Mode 1 is re-armed. */
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        per_in_use = (uint8_t) ((reg_data & PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_MSK) >>
                                PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_POS);
    }

    /* Step 3: period in use = Ignore -> ERRB input is not monitored, no wait. */
    if ((uint8_t) PMIC_RAA27108X_MON_PER_INPUT_IGNORED == per_in_use)
    {
        return FSP_SUCCESS;
    }

    /* Step 4: wait for ERRB HIGH. */
    err = raa27108x_wait_pin(p_ctrl, p_remaining_us, PMIC_RAA27108X_CHECK_PIN_ERRB);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return err;
}

/*********************************************************************************************************************/

/**
 * @brief Wait until the PMIC answers on SPI with the expected device ID.
 *
 * With resync, the frame format is detected again and the configured format is restored after a PMIC restart.
 *
 * @param[in]  p_ctrl      Pointer to the instance control block.
 * @param[in]  timeout_us  Maximum wait time in microseconds.
 * @param[in]  resync      true: re-synchronize the SPI frame format (PMIC restart expected).
 *
 * @retval FSP_SUCCESS      The PMIC answered with the expected device ID (and the frame format is synchronized).
 * @retval FSP_ERR_TIMEOUT  The PMIC answered, but not with the expected device ID, within the timeout.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Last SPI / CRC error if the last attempt failed, or delay / protocol_mode_set error.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_spi_ready_wait (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                           uint32_t const                         timeout_us,
                                           bool const                             resync)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t      err     = FSP_SUCCESS;
    uint8_t        id_lo   = 0U;
    uint8_t        id_hi   = 0U;
    uint32_t const wait_ms = timeout_us / RAA27108X_USEC_PER_MSEC;

    for (uint32_t i = 0U; i <= wait_ms; i++)
    {
        err = FSP_SUCCESS;

        if (resync)
        {
            /* The PMIC may have restarted with the OTP frame format: follow the device before the ID read. */
            err = raa27108x_protocol_detect(p_ctrl);
        }

        if (FSP_SUCCESS == err)
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_ID_LO_BYTE, &id_lo);
        }

        if (FSP_SUCCESS == err)
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_ID_HI_BYTE, &id_hi);
        }

        if ((FSP_SUCCESS == err) &&
            (RAA27108X_DEVICE_ID == (uint16_t) (((uint16_t) id_hi << 8U) | id_lo)))
        {
            if (resync)
            {
                pmic_raa27108x_extended_cfg_t const * p_extend =
                    (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

                /* Apply the configured frame format again (same target as in Open). */
                return raa27108x_protocol_mode_set(p_ctrl, raa27108x_opt_shadow_target_crc_enable(p_extend));
            }

            return FSP_SUCCESS;
        }

        if (i < wait_ms)
        {
            fsp_err_t const delay_err = raa27108x_delay_ms(p_ctrl, 1U);
            FSP_ERROR_RETURN(FSP_SUCCESS == delay_err, (delay_err)); /* PRQA S 3432 # Advisory R-20.7 */
        }
    }

    /* keep the root cause (no answer / CRC error / transport error) instead of always reporting a timeout. */
    return (FSP_SUCCESS != err) ? err : FSP_ERR_TIMEOUT;
}

/*********************************************************************************************************************/

/**
 * @brief SST check of the SPI safety mechanisms using dummy transactions on DATA_STORE.
 *
 * DATA_STORE is restored at the end.
 *
 * @note The forced CRC error asserts INTB until the SPI fault record is cleared unless the SPI fault is masked for
 *       INTB.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                   All SPI safety checks passed.
 * @retval FSP_ERR_INVALID_HW_CONDITION  A safety mechanism did not behave as expected.
 * @retval FSP_ERR_INVALID_MODE         The operation is not valid in the current PMIC or watchdog mode.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_spi_check (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err        = FSP_SUCCESS;
    uint8_t   data_store = 0U;
    uint8_t   readback   = 0U;
    uint8_t   cnt_before = 0U;
    uint8_t   cnt_after  = 0U;
    uint8_t   flt6       = 0U;

    /* Step 1: clear stale SPI fault records (RW0C: 0 clears the SPI bits, 1 keeps the other records). */
    err = raa27108x_register_write(p_ctrl,
                                   PMIC_RAA27108X_FAULT_STATUS_6,
                                   (uint8_t) ~PMIC_RAA27108X_FAULT_STATUS_6_SPI_FAULT_MSK);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DATA_STORE, &data_store);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Step 2: write check with message counter. Every failure must restore DATA_STORE before returning. */
    uint8_t const expected_writes =
        (uint8_t) (PMIC_RAA27108X_SST_SPI_WRITE_COUNT *
                   raa27108x_register_write_count(p_ctrl, PMIC_RAA27108X_DATA_STORE));

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_HOST_MSGCNT, &cnt_before);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_DATA_STORE, PMIC_RAA27108X_SST_SPI_PATTERN_1);
    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DATA_STORE, &readback);
    }

    if ((FSP_SUCCESS == err) && (PMIC_RAA27108X_SST_SPI_PATTERN_1 != readback))
    {
        err = FSP_ERR_INVALID_HW_CONDITION;
    }

    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_DATA_STORE, PMIC_RAA27108X_SST_SPI_PATTERN_2);
    }

    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DATA_STORE, &readback);
    }

    if ((FSP_SUCCESS == err) && (PMIC_RAA27108X_SST_SPI_PATTERN_2 != readback))
    {
        err = FSP_ERR_INVALID_HW_CONDITION;
    }

    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_HOST_MSGCNT, &cnt_after);
    }

    /* MSG_CNT wraps 255 -> 0: the 8-bit difference is the number of accepted writes. */
    if ((FSP_SUCCESS == err) && (expected_writes != (uint8_t) (cnt_after - cnt_before)))
    {
        err = FSP_ERR_INVALID_HW_CONDITION;
    }

    if (FSP_SUCCESS == err)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FAULT_STATUS_6, &flt6);
    }

    if ((FSP_SUCCESS == err) && (0U != (flt6 & PMIC_RAA27108X_FAULT_STATUS_6_SPI_WRITE_FAULT_MSK)))
    {
        err = FSP_ERR_INVALID_HW_CONDITION;
    }

    if (FSP_SUCCESS != err)
    {
        /* Best-effort restore of the application value of DATA_STORE before reporting the failure. */
        (void) raa27108x_register_write(p_ctrl, PMIC_RAA27108X_DATA_STORE, data_store);

        return err;
    }

    /* Step 3: protocol CRC fault injection (only possible when the CRC frame format is active). */
    if (p_ctrl->protocol.crc_enable)
    {
        fsp_err_t clr_err = FSP_SUCCESS;

        err = raa27108x_protocol_write_bad_crc(&p_ctrl->protocol,
                                               PMIC_RAA27108X_DATA_STORE,
                                               PMIC_RAA27108X_SST_SPI_PATTERN_1);

        /* Observe the result: the write must be rejected (DATA_STORE unchanged) and the CRC fault must be recorded. */
        if (FSP_SUCCESS == err)
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DATA_STORE, &readback);
        }

        if (FSP_SUCCESS == err)
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FAULT_STATUS_6, &flt6);
        }

        if ((FSP_SUCCESS == err) &&
            ((PMIC_RAA27108X_SST_SPI_PATTERN_2 != readback) ||
             (0U == (flt6 & PMIC_RAA27108X_FAULT_STATUS_6_SPI_CRC_FAULT_MSK))))
        {
            err = FSP_ERR_INVALID_HW_CONDITION;
        }

        /* Clear the injected fault right after the injection, unconditionally (also when a check above failed),
         * so no fake SPI_CRC_FAULT_RECORD and no INTB assertion is left behind (RW0C: 0 clears SPI bits only). */
        clr_err = raa27108x_register_write(p_ctrl,
                                           PMIC_RAA27108X_FAULT_STATUS_6,
                                           (uint8_t) ~PMIC_RAA27108X_FAULT_STATUS_6_SPI_FAULT_MSK);
        if (FSP_SUCCESS == clr_err)
        {
            clr_err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FAULT_STATUS_6, &flt6);
        }

        if ((FSP_SUCCESS == clr_err) && (0U != (flt6 & PMIC_RAA27108X_FAULT_STATUS_6_SPI_FAULT_MSK)))
        {
            clr_err = FSP_ERR_INVALID_HW_CONDITION;
        }

        /* Report the first error. */
        if (FSP_SUCCESS == err)
        {
            err = clr_err;
        }

        if (FSP_SUCCESS != err)
        {
            /* Best-effort restore of the application value of DATA_STORE before reporting the failure. */
            (void) raa27108x_register_write(p_ctrl, PMIC_RAA27108X_DATA_STORE, data_store);

            return err;
        }
    }

    /* Step 4: restore the application value of DATA_STORE. */
    return raa27108x_register_write(p_ctrl, PMIC_RAA27108X_DATA_STORE, data_store);
}

/*********************************************************************************************************************/

/**
 * @brief SST check of the BIST results and the register CRC recheck.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                   All checks passed.
 * @retval FSP_ERR_INVALID_HW_CONDITION  ABIST/LBIST not done or not passed, or CRC_RECHECK_FAULT_RECORD is set.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                               Other transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_bist_check (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   reg_data = 0U;

    if (!p_ctrl->sst_from_ds_exit)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_BIST_DIAG_7, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        uint8_t const abist_ok = (uint8_t) (PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_MSK |
                                            PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_MSK);
        bool const abist_fail = (abist_ok != (uint8_t) (reg_data & abist_ok));
        bool const lbist_fail = (0U != (reg_data & PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_MSK)) &&
                                (0U == (reg_data & PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_MSK));

        if (abist_fail || lbist_fail)
        {
            p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_BIST;

            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FAULT_STATUS_6, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if (0U != (reg_data & PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_MSK))
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_REG_CRC;

        return FSP_ERR_INVALID_HW_CONDITION;
    }

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief SST check of the register parity checker.
 *
 * The parity fault response is set to Case 0 during the forced fault and the original value is always restored.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                   All checks passed.
 * @retval FSP_ERR_INVALID_HW_CONDITION  RW_REG_FAULT_RECORD is set, the self-test did not detect the forced fault, or
 *                                       the OPT_REG_CHK_FLT_RESP readback did not match (Case 0 set or restore).
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_TIMEOUT              The operation did not complete within the timeout.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return                               Other transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_parity_check (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   reg_data = 0U;

    if (PMIC_RAA27108X_SST_PARITY_CHECK_SELF_TEST == p_extend->sst_parity_check)
    {
        uint8_t const resp_msk         = (uint8_t) (0x03U << PMIC_RAA27108X_OPT_FLT_RESP1_OPT_REG_CHK_FLT_RESP_POS);
        uint8_t       resp_orig        = 0U;
        bool          detected         = false;
        bool const    crc_error_before = p_ctrl->protocol.crc_error;

        /* track read CRC errors of this check only (restored below). */
        p_ctrl->protocol.crc_error = false;

        /* Step 1a: the forced parity fault must not trigger a PMIC reaction: use Case 0 during the test. */
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_FLT_RESP1, &resp_orig);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        bool const restore = (0U != (resp_orig & resp_msk));
        if (restore)
        {
            err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_OPT_FLT_RESP1, resp_msk, 0x00U);
            if (FSP_SUCCESS == err)
            {
                err = raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_OPT_FLT_RESP1, resp_msk, 0x00U);
            }
        }

        if (FSP_SUCCESS == err)
        {
            /* Step 1b: force a parity fail and poll RW_REG_FAULT_RECORD. */
            err = raa27108x_register_write(p_ctrl,
                                           PMIC_RAA27108X_MON_TEST,
                                           PMIC_RAA27108X_MON_TEST_PARITY_FORCE_FAIL_MSK);

            uint32_t waited_us = 0U;
            while (FSP_SUCCESS == err)
            {
                err      = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FAULT_STATUS_7, &reg_data);
                detected = (FSP_SUCCESS == err) && (0U != (reg_data & PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_MSK));
                if (detected || (FSP_SUCCESS != err) || (waited_us >= PMIC_RAA27108X_PARITY_TEST_TIMEOUT_US))
                {
                    break;
                }

                err        = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_PARITY_TEST_POLL_US);
                waited_us += PMIC_RAA27108X_PARITY_TEST_POLL_US;
            }

            /* Step 1c: always release the forced fail, then clear the record (RW0C: 0 clears bit 7, 1 keeps the
             * others). */
            fsp_err_t const rel_err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_MON_TEST, 0x00U);
            fsp_err_t const clr_err = raa27108x_register_write(p_ctrl,
                                                               PMIC_RAA27108X_FAULT_STATUS_7,
                                                               (uint8_t) ~PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_MSK);
            if (FSP_SUCCESS == err)
            {
                err = (FSP_SUCCESS != rel_err) ? rel_err : clr_err;
            }
        }

        /* Step 1d: always write back and verify the original OPT_REG_CHK_FLT_RESP value. */
        if (restore)
        {
            fsp_err_t rst_err = raa27108x_register_rmw(p_ctrl, PMIC_RAA27108X_OPT_FLT_RESP1, resp_msk, resp_orig);
            if (FSP_SUCCESS == rst_err)
            {
                rst_err =
                    raa27108x_opt_shadow_readback_verify(p_ctrl, PMIC_RAA27108X_OPT_FLT_RESP1, resp_msk, resp_orig);
            }

            if (FSP_SUCCESS == err)
            {
                err = rst_err;
            }
        }

        bool const crc_error_in_check = p_ctrl->protocol.crc_error;
        p_ctrl->protocol.crc_error = crc_error_before || crc_error_in_check;

        if ((FSP_ERR_INVALID_DATA == err) && crc_error_in_check)
        {
            /* SPI read CRC error, not a parity / readback failure: report it as SPI communication error. */
            p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_SPI_COMM;

            return err;
        }

        if (FSP_ERR_INVALID_DATA == err)
        {
            /* OPT_REG_CHK_FLT_RESP readback mismatch (Case 0 not set or original value not restored). */
            p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_REG_PARITY;

            return FSP_ERR_INVALID_HW_CONDITION;
        }

        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if (!detected)
        {
            p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_REG_PARITY;

            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    /* Step 2: no R/W register parity fault may be recorded before EXIT_SST. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_FAULT_STATUS_7, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if (0U != (reg_data & PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_MSK))
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_REG_PARITY;

        return FSP_ERR_INVALID_HW_CONDITION;
    }

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief SST check that all enabled rails report power good.
 *
 * The configured slot fields are also read back. The real power-up timing is not measured.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                   All required rails are power good.
 * @retval FSP_ERR_INVALID_HW_CONDITION  A required rail is not power good, or a configured slot field does not match.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                               Other transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_rail_pg_check (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    uint8_t seq_status = 0U;
    uint8_t pg_status  = 0U;

    fsp_err_t err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_SEQ_STATUS, &seq_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_PG_STATUS, &pg_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const enabled_mask = (uint8_t) (seq_status & (uint8_t) (PMIC_RAA27108X_SEQ_STATUS_LDO4_ENABLED_MSK |
                                                                    PMIC_RAA27108X_SEQ_STATUS_LDO3_ENABLED_MSK |
                                                                    PMIC_RAA27108X_SEQ_STATUS_LDO2_ENABLED_MSK |
                                                                    PMIC_RAA27108X_SEQ_STATUS_LDO1_ENABLED_MSK |
                                                                    PMIC_RAA27108X_SEQ_STATUS_DCDC2_ENABLED_MSK));
    uint8_t const required_mask = (uint8_t) (enabled_mask | PMIC_RAA27108X_PG_STATUS_DCDC1_PG_MSK |
                                             PMIC_RAA27108X_PG_STATUS_LDO0_PG_MSK);

    if (required_mask != (uint8_t) (pg_status & required_mask))
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_RAIL_PG;

        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Rail order (PMIC_REQ_077): every configured slot field must still hold the value written at Open. */
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_seq_slot_generated_cfg_t const * p_slot = p_extend->p_seq_slot_cfg;

    if (NULL == p_slot)
    {
        return FSP_SUCCESS;
    }

    uint32_t const time_max    = (uint32_t) PMIC_RAA27108X_SLOT_TIME_5MS;
    uint32_t const slot_max    = (uint32_t) PMIC_RAA27108X_SEQ_SLOT_3;
    uint16_t const slot_reg[3] =
    {
        PMIC_RAA27108X_OPT_SLOT_TIME, PMIC_RAA27108X_OPT_SLOT_DCDC, PMIC_RAA27108X_OPT_SLOT_LDO
    };
    uint8_t slot_mask[3]  = {0U, 0U, 0U};
    uint8_t slot_value[3] = {0U, 0U, 0U};

    /* Expected fields, built the same way as raa27108x_seq_slot_config. KEEP fields are not checked. */
    err = raa27108x_opt_field_add((uint32_t) p_slot->slot3_time, time_max, 4U, 0x03U, &slot_mask[0], &slot_value[0]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->slot2_time, time_max, 2U, 0x03U, &slot_mask[0], &slot_value[0]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->slot1_time, time_max, 0U, 0x03U, &slot_mask[0], &slot_value[0]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->dcdc2_slot, slot_max, 0U, 0x03U, &slot_mask[1], &slot_value[1]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo4_slot, slot_max, 6U, 0x03U, &slot_mask[2], &slot_value[2]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo3_slot, slot_max, 4U, 0x03U, &slot_mask[2], &slot_value[2]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo2_slot, slot_max, 2U, 0x03U, &slot_mask[2], &slot_value[2]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    err = raa27108x_opt_field_add((uint32_t) p_slot->ldo1_slot, slot_max, 0U, 0x03U, &slot_mask[2], &slot_value[2]);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t i = 0U; i < 3U; i++)
    {
        if (0U == slot_mask[i])
        {
            continue;
        }

        uint8_t slot_reg_value = 0U;
        err = raa27108x_register_read(p_ctrl, slot_reg[i], &slot_reg_value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if (slot_value[i] != (uint8_t) (slot_reg_value & slot_mask[i]))
        {
            p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_RAIL_PG;

            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief Check the RSTB startup counter during Open.
 *
 * The PMIC accepts the counter clear only once per power cycle.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                   Check disabled, or RSTB_CNT is not higher than rstb_cnt_max.
 * @retval FSP_ERR_INVALID_HW_CONDITION  RSTB_CNT is higher than rstb_cnt_max.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                               Other transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_rstb_cnt_check (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t reg_data = 0U;

    p_ctrl->rstb_cnt = 0U;

    if (PMIC_RAA27108X_RSTB_CNT_CHECK_DISABLE == p_extend->rstb_cnt_check)
    {
        return FSP_SUCCESS;
    }

    fsp_err_t err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_RSTB_CNT, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->rstb_cnt = (uint8_t) (reg_data & PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_MSK);

    if (p_ctrl->rstb_cnt > p_extend->rstb_cnt_max)
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    if (PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE_CLEAR == p_extend->rstb_cnt_check)
    {
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_RSTB_CNT, PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_CLR_MSK);
    }

    return err;
}

/*********************************************************************************************************************/

/**
 * @brief Run the System Self-Test checks that must pass before EXIT_SST.
 *
 * Checks the VMONB and ERRB pins, SPI safety, BIST, register parity and rail power good. The first failing check stops
 * the sequence and is stored in sst_fail_pin.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS      All SST checks passed (or were skipped because the monitor is Ignore).
 * @retval FSP_ERR_TIMEOUT  VMONB or ERRB did not assert HIGH within the timeout window.
 * @retval FSP_ERR_INVALID_HW_CONDITION  An SPI safety mechanism (write data store check, message counter, protocol
 * CRC), ABIST/LBIST, register CRC recheck or register parity check failed.
 * @retval FSP_ERR_INVALID_STATE  The PMIC left SST to a state other than ACTIVE while waiting.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_MODE         The operation is not valid in the current PMIC or watchdog mode.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_check (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                         /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err          = FSP_SUCCESS;
    uint32_t  remaining_us = PMIC_RAA27108X_PER_476_MS; /* Shared budget for all SST pin checks. */

    p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_NONE;

    /* SST check 1: VMONB pin. On failure ERRB is not checked. */
    err = raa27108x_wait_vmonb_high(p_ctrl, &remaining_us);
    if (FSP_SUCCESS != err)
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_VMONB;

        return err;
    }

    /* SST check 2: ERRB pin (uses the budget left by check 1). */
    err = raa27108x_wait_errb_high(p_ctrl, &remaining_us);
    if (FSP_SUCCESS != err)
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_ERRB;

        return err;
    }

    /* SST check 3: SPI safety mechanisms (dummy SPI transactions), right before EXIT_SST.
     * Skipped on DeepSTOP exit when sst_spi_check = PMIC_RAA27108X_SST_SPI_CHECK_SKIP_DS_EXIT. */
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    bool const spi_check = (PMIC_RAA27108X_SST_SPI_CHECK_ENABLE == p_extend->sst_spi_check) ||
                           ((PMIC_RAA27108X_SST_SPI_CHECK_SKIP_DS_EXIT == p_extend->sst_spi_check) &&
                            (!p_ctrl->sst_from_ds_exit));

    if (spi_check)
    {
        err = raa27108x_sst_spi_check(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            p_ctrl->sst_fail_pin = (FSP_ERR_INVALID_HW_CONDITION == err) ?
                                   PMIC_RAA27108X_SST_FAIL_SPI_SAFETY : PMIC_RAA27108X_SST_FAIL_SPI_COMM;

            return err;
        }
    }

    /* SST check 4: ABIST/LBIST result (INIT) and register CRC recheck (PMIC_REQ_089, PMIC_REQ_030). */
    if (PMIC_RAA27108X_SST_BIST_CHECK_ENABLE == p_extend->sst_bist_check)
    {
        err = raa27108x_sst_bist_check(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            /* BIST and CRC failures are set by raa27108x_sst_bist_check, other errors are SPI access errors. */
            if (FSP_ERR_INVALID_HW_CONDITION != err)
            {
                p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_SPI_COMM;
            }

            return err;
        }
    }

    /* SST check 5: R/W register parity check (PMIC_REQ_030). */
    if (PMIC_RAA27108X_SST_PARITY_CHECK_DISABLE != p_extend->sst_parity_check)
    {
        err = raa27108x_sst_parity_check(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            /* raa27108x_sst_parity_check sets SST_FAIL_REG_PARITY, any other error is an SPI access error. */
            if (FSP_ERR_INVALID_HW_CONDITION != err)
            {
                p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_SPI_COMM;
            }

            return err;
        }
    }

    /* SST check 6: rail power-good status (PMIC_REQ_077). */
    if (PMIC_RAA27108X_SST_RAIL_PG_CHECK_ENABLE == p_extend->sst_rail_pg_check)
    {
        err = raa27108x_sst_rail_pg_check(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            /* raa27108x_sst_rail_pg_check sets SST_FAIL_RAIL_PG, any other error is an SPI access error. */
            if (FSP_ERR_INVALID_HW_CONDITION != err)
            {
                p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_SPI_COMM;
            }

            return err;
        }
    }

    return err;
}

/*********************************************************************************************************************/

/**
 * @brief Convert OPT_WDT_CONFIG1.OPT_SST_TIMEOUT to microseconds.
 *
 * 0 = 64 ms, 1 = 128 ms, 2 = 256 ms, 3 = 512 ms, 4 = 1024 ms, 5 = 4096 ms, 6 = 32.768 s, 7 = 65.535 s.
 *
 * @param[in]  opt_wdt_config1  OPT_WDT_CONFIG1 register value.
 *
 * @return SST timeout in microseconds.
 **********************************************************************************************************************/
static uint32_t raa27108x_sst_timeout_us (uint8_t const opt_wdt_config1)
{
    static const uint32_t sst_timeout_us[8] =
    {
        64000U, 128000U, 256000U, 512000U, 1024000U, 4096000U, 32768000U, 65535000U
    };

    uint8_t const code = (uint8_t) ((opt_wdt_config1 & PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_MSK) >>
                                    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_POS);

    return sst_timeout_us[code & 0x07U];
}

/*********************************************************************************************************************/

/**
 * @brief Wait for the PMIC to restart the System Self-Test after an attempt without EXIT_SST.
 *
 * If the SST timer is not running, no restart will come and the function returns at once.
 *
 * @note On boards where RSTB resets the MCU, this function does not return.
 *
 * @note RSTB low drops ERRB_PER2 and VMONB_PER2, so pmic_restarted is set.
 *
 * @param[in]  p_ctrl      Pointer to the instance control block.
 * @param[in]  timeout_us  Wait budget in microseconds.
 *
 * @retval FSP_SUCCESS            The PMIC is back in SST: a new SST attempt can start.
 * @retval FSP_ERR_ASSERTION      A required pointer is NULL.
 * @retval FSP_ERR_TIMEOUT        The PMIC did not restart SST within the timeout.
 * @retval FSP_ERR_INVALID_STATE  The PMIC entered ACTIVE without EXIT_SST.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Delay / SPI ready error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_sst_restart_wait (pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint32_t const timeout_us)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = FSP_SUCCESS;
    pmic_raa27108x_fusa_state_t fusa_state = PMIC_RAA27108X_FUSA_STATE_OFF;
    bool           left_sst                = false;
    bool           first_poll              = true;
    uint32_t const wait_ms                 = timeout_us / RAA27108X_USEC_PER_MSEC;

    for (uint32_t i = 0U; i < wait_ms; i++)
    {
        err = raa27108x_delay_ms(p_ctrl, 1U);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        fsp_err_t const read_err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
        if (FSP_SUCCESS != read_err)
        {
            /* A communication failure is not proof of leaving SST, so retry within the shared timeout.
             * After a restart with the OTP frame format, detect the format again. */
            (void) raa27108x_protocol_detect(p_ctrl);
            continue;
        }

        bool const in_sst = (PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST == fusa_state) ||
                            (PMIC_RAA27108X_FUSA_STATE_VMON_DETECT == fusa_state);

        if (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state)
        {

            /* The PMIC left SST to ACTIVE by itself: no SST restart. */
            return FSP_ERR_INVALID_STATE;
        }

        uint8_t         rstb_ctrl = 0U;
        fsp_err_t const rstb_err  = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_RSTB_PIN_CTRL, &rstb_ctrl);
        if (FSP_SUCCESS != rstb_err)
        {
            /* Same handling as a FUSA_STATE read error: no phase change, poll again. */
            continue;
        }

        bool const rstb_high = (0U != (rstb_ctrl & PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_SENSED_MSK));

        if ((!in_sst) || (!rstb_high))
        {
            /* Phase 1 done: a successful read confirms the restart (left SST, or RSTB cycled low). */
            left_sst = true;
        }
        else if (first_poll)
        {
            /* In SST with RSTB HIGH: check once that the SST timer runs, otherwise no restart will ever come. */
            uint8_t wdt_sst = 0U;
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_WDT_SST, &wdt_sst);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            first_poll = false;

            if (0U == (wdt_sst & PMIC_RAA27108X_WDT_SST_SST_RUNNING_MSK))
            {

                /* SST timer not running: stay in this SST window, retry at once. */
                return FSP_SUCCESS;
            }
        }
        else if (left_sst)
        {
            /* Phase 2 done: the PMIC is back in SST. The new SST entry is a full restart, not a DeepSTOP exit.
             * RSTB was cycled low: ERRB/VMONB PER2 are dropped, report the restart. */
            p_ctrl->sst_from_ds_exit = false;
            p_ctrl->pmic_restarted   = true;

            /* the frame format may follow OTP again after the restart: re-synchronize. */
            return raa27108x_spi_ready_wait(p_ctrl, PMIC_RAA27108X_SPI_READY_TIMEOUT_US, true);
        }
        else
        {
            /* Still in the expiring SST window (in SST, RSTB HIGH, no restart seen yet). */
        }
    }

    return FSP_ERR_TIMEOUT;
}

/*********************************************************************************************************************/

/**
 * @brief Run the SST checks and write EXIT_SST to move from INIT to ACTIVE.
 *
 * A failed attempt is retried only when the OTP SST settings make the PMIC restart SST. Up to 1 + sst_retry_count
 * attempts are made.
 *
 * If the PMIC is already ACTIVE, the hardware state is verified instead and EXIT_SST is not written.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS         SST exit trigger written successfully, or the PMIC is in ACTIVE and VMONB / ERRB / SSPB
 *                             are HIGH (raa27108x_active_verify).
 * @retval FSP_ERR_ASSERTION   A required pointer is NULL.
 * @retval FSP_ERR_NOT_ENABLED The PMIC is neither in the self-test state nor in ACTIVE (OFF / STARTUP_MON / DEEPSTOP).
 * @retval FSP_ERR_TIMEOUT     VMONB or ERRB wait timed out in the last attempt, or the PMIC did not restart SST,
 *                             or VMONB / ERRB stayed LOW in ACTIVE (raa27108x_active_verify).
 * @retval FSP_ERR_INVALID_HW_CONDITION  An SST check failed in the last attempt, or SSPB stayed LOW in ACTIVE
 *                                       (see p_ctrl->sst_fail_pin).
 * @retval FSP_ERR_INVALID_STATE     The PMIC left SST to a state other than ACTIVE during the SST checks, or left
 *                                   ACTIVE during raa27108x_active_verify.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_MODE         The operation is not valid in the current PMIC or watchdog mode.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_kick_exit_sst (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err = FSP_SUCCESS;
    pmic_raa27108x_fusa_state_t           fusa_state = PMIC_RAA27108X_FUSA_STATE_OFF;
    pmic_raa27108x_extended_cfg_t const * p_extend   =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t const retry_count = (p_extend->sst_retry_count > PMIC_RAA27108X_SST_RETRY_MAX) ?
                                 PMIC_RAA27108X_SST_RETRY_MAX : (uint32_t) p_extend->sst_retry_count;
    uint32_t const max_attempts = 1U + retry_count;
    uint8_t        wdt_config1  = 0U;

    p_ctrl->sst_attempt_count = 0U;

    /* EXIT_SST is valid only during system self-test. */
    err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if ((PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST == fusa_state) ||
        (PMIC_RAA27108X_FUSA_STATE_VMON_DETECT == fusa_state))
    {
        /* SST timeout reaction from OTP, needed only when a retry is configured. */
        if (0U != retry_count)
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_WDT_CONFIG1, &wdt_config1);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
        }

        bool const    use_sst_kick = (0U != (wdt_config1 & PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_MSK));
        uint8_t const sst_resp     = (uint8_t) ((wdt_config1 & PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_MSK) >>
                                                PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_POS);

        /* SST attempt loop (PMIC_REQ_032 / PMIC_REQ_033): 1 + sst_retry_count attempts. */
        for (uint32_t attempt = 1U; attempt <= max_attempts; attempt++)
        {
            p_ctrl->sst_attempt_count = (uint8_t) attempt;

            /* Track SPI CRC errors of this attempt only. */
            p_ctrl->protocol.crc_error = false;

            err = raa27108x_sst_check(p_ctrl);
            if (FSP_SUCCESS == err)
            {
                break;
            }

            /* Configuration errors are not retried. A read CRC error is treated as transient and retried. */
            bool const spi_crc_error = (FSP_ERR_INVALID_DATA == err) && p_ctrl->protocol.crc_error;
            bool const retryable     = (FSP_ERR_ASSERTION != err) && (FSP_ERR_INVALID_ARGUMENT != err) &&
                                       ((FSP_ERR_INVALID_DATA != err) || spi_crc_error) &&
                                       (FSP_ERR_INVALID_MODE != err);
            if ((!retryable) || (attempt >= max_attempts))
            {
                return err;
            }

            /* The PMIC entered ACTIVE during the failed checks. SST cannot restart from ACTIVE, so the check error
             * is returned. */
            fsp_err_t const state_err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
            if ((FSP_SUCCESS == state_err) && (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state))
            {
                return err;
            }

            /* EXIT_SST is not written. Reaction to the SST timeout from OTP: */
            if (use_sst_kick && (PMIC_RAA27108X_SST_RESP_CASE3 == sst_resp))
            {

                /* OPT_SST_RESP = fault reaction Case 3: the PMIC goes to FAULTED when the SST timer expires, SST is not
                 * restarted: no retry. */
                return err;
            }

            if (use_sst_kick &&
                ((PMIC_RAA27108X_SST_RESP_CASE1 == sst_resp) || (PMIC_RAA27108X_SST_RESP_CASE2 == sst_resp)))
            {
                /* OPT_SST_RESP = fault reaction Case 1 / Case 2: wait until the SST timer expires and the PMIC
                 * restarts SST. */
                fsp_err_t const wait_err =
                    raa27108x_sst_restart_wait(p_ctrl,
                                               raa27108x_sst_timeout_us(wdt_config1) +
                                               PMIC_RAA27108X_FULL_RESTART_DELAY_US);
                FSP_ERROR_RETURN(FSP_SUCCESS == wait_err, (wait_err)); /* PRQA S 3432 # Advisory R-20.7 */
            }

            /* OPT_SST_RESP = Case 0 (Ignore) or OPT_USE_SST_KICK = 0: no SST restart, the next attempt starts right
             * away. */
        }

        /* Read FUSA_STATE again: the PMIC may have entered ACTIVE by itself during the SST checks. */
        err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if ((PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST == fusa_state) ||
            (PMIC_RAA27108X_FUSA_STATE_VMON_DETECT == fusa_state))
        {
            err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDT_SST, PMIC_RAA27108X_EXIT_SST_TRIGGER);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
        }
        else if (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state)
        {
            /* Case 2: the PMIC entered ACTIVE by itself after the SST checks passed. EXIT_SST is not written, the
             * hardware must confirm a healthy ACTIVE state (VMONB / ERRB HIGH, SSPB_SENSED HIGH). */
            err = raa27108x_active_verify(p_ctrl);
        }
        else
        {

            /* PMIC left SST to a state other than ACTIVE after the last pin check. */
            return FSP_ERR_INVALID_STATE;
        }
    }
    else if (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state)
    {
        /* The PMIC entered ACTIVE before the checks. The SST window is closed, so only the hardware state is
         * verified. */
        err = raa27108x_active_verify(p_ctrl);
    }
    else
    {
        /* OFF / STARTUP_MON / DEEPSTOP: the PMIC is neither in SST nor in ACTIVE. EXIT_SST is not written. */
        err = FSP_ERR_NOT_ENABLED;
    }

    return err;
}

/*********************************************************************************************************************/

/**
 * @brief Verify that an ACTIVE state reported by the PMIC is healthy.
 *
 * Checks the VMONB and ERRB pins and SSPB within a shared time budget. If SSPB stays LOW, the fault records are cleared
 * once and SSPB is checked again.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS      VMONB, ERRB and SSPB are HIGH (or the pin is not monitored).
 * @retval FSP_ERR_TIMEOUT  VMONB or ERRB stayed LOW (sst_fail_pin = VMONB / ERRB).
 * @retval FSP_ERR_INVALID_HW_CONDITION  SSPB stayed LOW even after the fault records were cleared (sst_fail_pin =
 * SSPB).
 * @retval FSP_ERR_INVALID_STATE  The PMIC left ACTIVE during the check.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_active_verify (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err          = FSP_SUCCESS;
    uint8_t   reg_data     = 0U;
    uint32_t  step_us      = 0U;
    uint32_t  remaining_us = PMIC_RAA27108X_ACTIVE_VERIFY_TIMEOUT_US;

    p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_NONE;

    /* Check 1: VMONB pin (FUSA ACTIVE is accepted by raa27108x_wait_pin). */
    err = raa27108x_wait_vmonb_high(p_ctrl, &remaining_us);
    if (FSP_SUCCESS != err)
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_VMONB;

        return err;
    }

    /* Check 2: ERRB pin. */
    err = raa27108x_wait_errb_high(p_ctrl, &remaining_us);
    if (FSP_SUCCESS != err)
    {
        p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_ERRB;

        return err;
    }

    /* Check 3: SSPB pin sensed HIGH (System Self-Test passed). */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_SSPB_PIN_CTRL, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Transient faults during rail ramp-up keep SSPB LOW. Clear the records once and check again. */
    bool fault_cleared = false;

    while (0U == (reg_data & PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_SENSED_MSK))
    {
        if (0U == remaining_us)
        {
            if (!fault_cleared)
            {
                /* One-shot recovery attempt: the fault records are cleared only once. */
                fault_cleared = true;

                err = raa27108x_clear_all_fault(p_ctrl);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                /* Give the PMIC a second budget to release the safe state. */
                remaining_us = PMIC_RAA27108X_ACTIVE_VERIFY_TIMEOUT_US;

                err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_SSPB_PIN_CTRL, &reg_data);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                continue;
            }

            /* SSPB is still LOW after the fault records were cleared: a real fault is still active. */
            p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_SSPB;

            return FSP_ERR_INVALID_HW_CONDITION;
        }

        step_us = (remaining_us >= RAA27108X_USEC_PER_MSEC) ? RAA27108X_USEC_PER_MSEC : remaining_us;

        err = raa27108x_delay_us(p_ctrl, step_us);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        remaining_us -= step_us;

        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_SSPB_PIN_CTRL, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief Wait for the LBIST run on DeepSTOP exit to finish and check the result.
 *
 * Polls BIST_DIAG_7 every 1 ms until LBIST_DONE = 1, then checks LBIST_PASSED.
 * Only called when OPT_STATE_CTRL.OPT_DS_EXIT_BIST = 1 (saved in the DeepSTOP snapshot).
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                  LBIST_DONE = 1 and LBIST_PASSED = 1.
 * @retval FSP_ERR_INVALID_HW_CONDITION LBIST_DONE = 1 but LBIST_PASSED = 0 (LBIST failed).
 * @retval FSP_ERR_TIMEOUT              LBIST_DONE did not set within PMIC_RAA27108X_LBIST_TIMEOUT_US.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / delay error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_lbist_wait_done (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint8_t        reg_data = 0U;
    fsp_err_t      err      = FSP_SUCCESS;
    uint32_t const wait_ms  = PMIC_RAA27108X_LBIST_TIMEOUT_US / RAA27108X_USEC_PER_MSEC;

    for (uint32_t i = 0U; i <= wait_ms; i++)
    {
        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_BIST_DIAG_7, &reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if (0U != (reg_data & PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_MSK))
        {
            /* LBIST finished: the result must be PASSED. */
            if (0U == (reg_data & PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_MSK))
            {
                /* report the reason to the application (otherwise it reads SST_FAIL_NONE). */
                p_ctrl->sst_fail_pin = PMIC_RAA27108X_SST_FAIL_BIST;

                return FSP_ERR_INVALID_HW_CONDITION;
            }

            return FSP_SUCCESS;
        }

        err = raa27108x_delay_ms(p_ctrl, 1U);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_ERR_TIMEOUT;
}

/*********************************************************************************************************************/

/**
 * @brief Save the ERRB/VMONB state before DeepSTOP entry and clear the LBIST status.
 *
 * Must be called while the PMIC is ACTIVE.
 *
 * @param[in,out] p_ctrl  Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS       Snapshot saved.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_ds_snapshot_save (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_ds_snapshot_t * p_snap = &p_ctrl->ds_snapshot;
    uint8_t   reg_data = 0U;
    fsp_err_t err      = FSP_SUCCESS;

    p_snap->valid = false;

    /* Step 1: read the registers to restore after DeepSTOP exit. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, &p_snap->errb_ctrl1);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_ERRB_CTRL2, &p_snap->errb_ctrl2);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_VMONB_CTRL2, &p_snap->vmonb_ctrl2);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_STATE_CTRL, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_snap->ds_exit_bist = (0U != (reg_data & PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK));

    /* Step 2: LBIST runs on DeepSTOP exit -> clear the previous LBIST status (W1S, other bits are read-only). */
    if (p_snap->ds_exit_bist)
    {
        err = raa27108x_register_write(p_ctrl,
                                       PMIC_RAA27108X_BIST_DIAG_7,
                                       PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_MSK);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* Step 3: snapshot is ready for raa27108x_ds_snapshot_restore. */
    p_snap->valid = true;

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief Restore the ERRB/VMONB state after DeepSTOP exit.
 *
 * Waits for LBIST when enabled and restores PER2. The snapshot stays valid until ACTIVE is reached, so a failed exit
 * can be retried.
 *
 * @param[in,out] p_ctrl  Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                  State restored.
 * @retval FSP_ERR_INVALID_HW_CONDITION LBIST failed.
 * @retval FSP_ERR_TIMEOUT              LBIST_DONE did not set in time.
 * @retval FSP_ERR_INVALID_DATA         PER2 read-back does not match the snapshot.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @return Register access / delay error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_ds_snapshot_restore (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_ds_snapshot_t * p_snap = &p_ctrl->ds_snapshot; /* PRQA S 3678 # Advisory R-8.13 */
    fsp_err_t err = FSP_SUCCESS;

    bool const errb_mode1 =
        ((uint8_t) PMIC_RAA27108X_ERRB_MODE_EDGES ==
         (uint8_t) ((p_snap->errb_ctrl1 & PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_MSK) >>
                    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_POS));
    bool const errb_per2 = errb_mode1 ||
                           (0U != (p_snap->errb_ctrl2 & PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER_USED_MSK));
    bool const    vmonb_per2       = (0U != (p_snap->vmonb_ctrl2 & PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER_USED_MSK));
    uint8_t const errb_per2_value  = (uint8_t) (p_snap->errb_ctrl2 & PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_MSK);
    uint8_t const vmonb_per2_value = (uint8_t) (p_snap->vmonb_ctrl2 & PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_MSK);

    /* Step 1: LBIST on DeepSTOP exit must be finished and passed before the monitors are re-armed. */
    if (p_snap->ds_exit_bist)
    {
        err = raa27108x_lbist_wait_done(p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* Step 2: restart ERRB Mode 1 with the full enable sequence. */
    if (errb_mode1)
    {
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, PMIC_RAA27108X_ERRB_MODE1_SEQ_CLEAR);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_ERRB_CTRL1, PMIC_RAA27108X_ERRB_MODE1_SEQ_ENABLE);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    if (errb_per2)
    {
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_ERRB_CTRL2, errb_per2_value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        /* Step 4: read back ERRB_PER2 only. */
        err = raa27108x_opt_shadow_readback_verify(p_ctrl,
                                                   PMIC_RAA27108X_ERRB_CTRL2,
                                                   PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_MSK,
                                                   errb_per2_value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* Step 3: VMONB. */
    if (vmonb_per2)
    {
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_VMONB_CTRL2, vmonb_per2_value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        /* Step 4: read back VMONB_PER2 only. */
        err = raa27108x_opt_shadow_readback_verify(p_ctrl,
                                                   PMIC_RAA27108X_VMONB_CTRL2,
                                                   PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_MSK,
                                                   vmonb_per2_value);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*********************************************************************************************************************/

/**
 * @brief Restores the PWR and WAKE pin-control registers to transparent mode.
 *
 * Configures the WAKE and PWR pins to follow physical logic levels.
 *
 * @param[in]  p_ctrl   Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS  Pin-control registers written successfully.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return              Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_restore_transparent_mode (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t pwr_err =
        raa27108x_register_write(p_ctrl, PMIC_RAA27108X_PWR_PIN_CTRL, PMIC_RAA27108X_PWR_BOTH_TRANSPARENT);

    /* Release WAKE even if restoring PWR fails. */
    fsp_err_t wake_err =
        raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WAKE_PIN_CTRL, PMIC_RAA27108X_WAKE_BOTH_TRANSPARENT);

    FSP_ERROR_RETURN(FSP_SUCCESS == pwr_err, (pwr_err)); /* PRQA S 3432 # Advisory R-20.7 */

    return wake_err;
}

/*******************************************************************************************************************//**
 * Restore transparent pin control after a failed state transition.
 *
 * A restore failure takes precedence because the PMIC pins may still be overridden and require external recovery.
 *
 * @param[in] p_ctrl          Pointer to the instance control block.
 * @param[in] transition_err  Error that stopped the state transition.
 *
 * @retval FSP_SUCCESS               Operation performed successfully.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Restore error when transparent mode could not be restored, otherwise, the original transition error.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_state_transition_cleanup (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                     fsp_err_t const                        transition_err)
{
    fsp_err_t restore_err = raa27108x_restore_transparent_mode(p_ctrl);
    if (FSP_SUCCESS != restore_err)
    {
        return restore_err;
    }

    return transition_err;
}

/*********************************************************************************************************************/

/**
 * @brief Reads the current high-level operational state of the PMIC.
 *
 * Reads and combines the regulator sequencer state and Functional Safety monitor state.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[out] p_cur_state   Pointer to store the decoded operational state.
 *
 * @retval FSP_SUCCESS       Operational state decoded successfully.
 * @retval FSP_ERR_ASSERTION  A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_get_state (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                      pmic_raa27108x_state_t * const         p_cur_state)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cur_state);   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* REGS_UP is resolved with FuSa state below, unmapped states remain UNKNOWN. */
    static const pmic_raa27108x_state_t seq_to_state_map[PMIC_RAA27108X_SEQUENCER_STATE_NUM][
        PMIC_RAA27108X_SEQ_STATE_MAP_COL_NUM] =
    {
        [PMIC_RAA27108X_SEQUENCER_STATE_OFF]                = {PMIC_RAA27108X_STATE_PMIC_OFF},
        [PMIC_RAA27108X_SEQUENCER_STATE_START_DCDC1]        = {PMIC_RAA27108X_STATE_INIT    },
        [PMIC_RAA27108X_SEQUENCER_STATE_EOT_ONLY]           = {PMIC_RAA27108X_STATE_EOT     },
        [PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP]           = {PMIC_RAA27108X_STATE_INIT    },
        [PMIC_RAA27108X_SEQUENCER_STATE_POWER_DN]           = {PMIC_RAA27108X_STATE_INIT    },
        [PMIC_RAA27108X_SEQUENCER_STATE_DEEP_STOP]          = {PMIC_RAA27108X_STATE_DEEPSTOP},
        [PMIC_RAA27108X_SEQUENCER_STATE_PSTBY_DN]           = {PMIC_RAA27108X_STATE_INIT    },
        [PMIC_RAA27108X_SEQUENCER_STATE_PSTBY]              = {PMIC_RAA27108X_STATE_PSTBY   },
        [PMIC_RAA27108X_SEQUENCER_STATE_FAULT_REG]          = {PMIC_RAA27108X_STATE_FAULTED },
        [PMIC_RAA27108X_SEQUENCER_STATE_FAULTED]            = {PMIC_RAA27108X_STATE_FAULTED },
        [PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_OFF]        = {PMIC_RAA27108X_STATE_FAULTED },
        [PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_0] = {PMIC_RAA27108X_STATE_INIT    },
        [PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_1] = {PMIC_RAA27108X_STATE_INIT    },
        [PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_DN]         = {PMIC_RAA27108X_STATE_FAULTED },
    };

    fsp_err_t err = FSP_SUCCESS;
    pmic_raa27108x_sequencer_state_t seq_state  = PMIC_RAA27108X_SEQUENCER_STATE_OFF;
    pmic_raa27108x_fusa_state_t      fusa_state = PMIC_RAA27108X_FUSA_STATE_OFF;
    uint8_t reg_data = 0x0U;

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_ID_LO_BYTE, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    if (0U == reg_data)
    {
        *p_cur_state = PMIC_RAA27108X_STATE_EOT;

        return FSP_SUCCESS;
    }

    err = raa27108x_read_sequencer_state(p_ctrl, &seq_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* REGS_UP becomes ACTIVE only after FuSa self-test completes. */
    if (PMIC_RAA27108X_SEQUENCER_STATE_REGS_UP == seq_state)
    {
        err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state)
        {
            *p_cur_state = PMIC_RAA27108X_STATE_ACTIVE;
        }
        else
        {
            *p_cur_state = PMIC_RAA27108X_STATE_INIT;
        }

        return FSP_SUCCESS;
    }

    if ((uint8_t) seq_state < (sizeof(seq_to_state_map) / sizeof(seq_to_state_map[0])))
    {
        *p_cur_state = seq_to_state_map[seq_state][PMIC_RAA27108X_SEQ_STATE_MAP_STATE_INDEX];
    }
    else
    {
        *p_cur_state = PMIC_RAA27108X_STATE_UNKNOWN;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read the PMIC state with protocol CRC kept enabled when the PMIC uses CRC frames.
 *
 * A non-CRC read is used only to find the reason for a CRC failure.
 *
 * @note The response to a read stopped before the CRC byte in CRC mode is not documented and must be confirmed on the
 *       board.
 *
 * @param[in]  p_ctrl       Pointer to the instance control block.
 * @param[out] p_cur_state  Pointer to store the current PMIC state.
 *
 * @retval FSP_SUCCESS          State read successfully.
 * @retval FSP_ERR_INVALID_DATA CRC error that is not explained by EOT / PMIC_OFF or a PMIC restart.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @return Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_get_state_sync (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                           pmic_raa27108x_state_t * const         p_cur_state)
{
    fsp_err_t const err = raa27108x_get_state(p_ctrl, p_cur_state);

    if ((FSP_ERR_INVALID_DATA != err) || (!p_ctrl->protocol.crc_enable))
    {
        return err;
    }

    uint8_t dev_id_lo = 0U;
    uint8_t dev_mode1 = 0U;

    p_ctrl->protocol.crc_enable = false;

    fsp_err_t probe_err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_DEV_ID_LO_BYTE, &dev_id_lo);
    if ((FSP_SUCCESS == probe_err) && (0U == dev_id_lo))
    {
        /* No answer: EOT / PMIC_OFF. Keep the CRC frame format of the driver unchanged. */
        p_ctrl->protocol.crc_enable = true;
        *p_cur_state                = PMIC_RAA27108X_STATE_EOT;

        return FSP_SUCCESS;
    }

    if (FSP_SUCCESS == probe_err)
    {
        probe_err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, &dev_mode1);
    }

    if ((FSP_SUCCESS == probe_err) && (0U == (dev_mode1 & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK)))
    {
        /* The PMIC restarted with non-CRC frames (OTP): follow the device. */
        p_ctrl->secure_access_active = (0U != (dev_mode1 & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK));

        return raa27108x_get_state(p_ctrl, p_cur_state);
    }

    /* The PMIC uses CRC frames: the CRC error is real. */
    p_ctrl->protocol.crc_enable = true;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Waits for the PMIC to transition to the target state.
 *
 * Polls the PMIC state until the target state is reached or the timeout expires. The state is read with
 * raa27108x_get_state_sync: CRC frames stay enabled while the PMIC uses them, EOT / PMIC_OFF and a restart
 * with the OTP frame format are still identified.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  timeout_us    Maximum wait time in microseconds.
 * @param[in]  target_state  Target PMIC state to wait for.
 *
 * @retval FSP_SUCCESS       Target state reached successfully.
 * @retval FSP_ERR_ABORTED   The PMIC entered faulted state while waiting for a non-fault state.
 * @retval FSP_ERR_TIMEOUT   Target state not reached within the timeout.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_DATA      SPI CRC error still present at the last poll (CRC errors before are retried).
 **********************************************************************************************************************/
static fsp_err_t raa27108x_wait_state (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                       uint32_t                               timeout_us,
                                       pmic_raa27108x_state_t const           target_state)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t              err       = FSP_SUCCESS;
    pmic_raa27108x_state_t cur_state = PMIC_RAA27108X_STATE_UNKNOWN;

    /* Poll in milliseconds, then handle the remaining fraction. */
    uint32_t const whole_ms     = timeout_us / RAA27108X_USEC_PER_MSEC;
    uint32_t const remainder_us = timeout_us % RAA27108X_USEC_PER_MSEC;
    uint32_t const poll_count   = whole_ms + ((0U != remainder_us) ? 1U : 0U);

    for (uint32_t i = 0U; i < poll_count; i++)
    {
        uint32_t const step_us = (i < whole_ms) ? RAA27108X_USEC_PER_MSEC : remainder_us;

        err = raa27108x_delay_us(p_ctrl, step_us);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        err = raa27108x_get_state_sync(p_ctrl, &cur_state);
        if (FSP_ERR_INVALID_DATA == err)
        {
            /* CRC error (e.g. while the PMIC restarts): no decision on unchecked data, poll again. The error is
             * reported if it is still present at the end of the timeout. */
            continue;
        }

        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

        if (target_state == cur_state)
        {
            return FSP_SUCCESS;
        }

        /* A fault aborts any other pending transition. */
        if ((PMIC_RAA27108X_STATE_FAULTED == cur_state) &&
            (PMIC_RAA27108X_STATE_FAULTED != target_state))
        {
            return FSP_ERR_ABORTED;
        }
    }

    /* Last poll failed the CRC check: report the CRC error instead of a timeout. */
    return (FSP_ERR_INVALID_DATA == err) ? FSP_ERR_INVALID_DATA : FSP_ERR_TIMEOUT;
}

/*******************************************************************************************************************//**
 * @brief Drive the PMIC into the ACTIVE state.
 *
 * Drives WAKE HIGH, waits for SPI and for the self-test state, then runs the SST checks and writes EXIT_SST. The SSPB
 * level alone is never taken as success.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  external_pin  External port pin controlling PMIC state change.
 * @param[in]  restart       true: the PMIC restarts from EOT / PMIC_OFF.
 *
 * @retval FSP_SUCCESS       Successfully transitioned to the ACTIVE state.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL, or the SST sequence did not finish.
 * @retval FSP_ERR_NOT_ENABLED PMIC was neither in the System Self-Test state nor in ACTIVE (OFF / STARTUP_MON /
 * DEEPSTOP).
 * @retval FSP_ERR_TIMEOUT   SPI did not answer, FUSA did not reach SST / ACTIVE, or a status pin did not assert HIGH.
 * @retval FSP_ERR_INVALID_HW_CONDITION PMIC already ACTIVE but SSPB stayed LOW (System Self-Test not passed).
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_INVALID_MODE         The operation is not valid in the current PMIC or watchdog mode.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_INVALID_STATE        The current PMIC state does not allow the requested transition.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_enter_active_state (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                               bsp_io_port_pin_t const                external_pin,
                                               bool const                             restart)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # Advisory R-20.7 */
#endif
    pmic_raa27108x_extended_cfg_t const * p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_pin_dir_cfg_t const * p_pin_dir_cfg = p_extend->p_pin_dir_cfg;
    pmic_raa27108x_wake_pin_use_t const  wake_control  = p_pin_dir_cfg->wake_use;
    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   reg_data = 0U;

    /* hold WAKE high before waiting for SPI. From EOT / PMIC_OFF the WAKE pin was driven LOW by
     * raa27108x_pmic_turnoff and the PMIC does not answer on SPI until a WAKE input is HIGH. */
    if (PMIC_RAA27108X_WAKE_PIN_USE_WAKE1 != wake_control)
    {
        rm_pmic_raa27108x_external_pincfg(external_pin, (uint32_t) IOPORT_CFG_PORT_OUTPUT_HIGH);
    }

    if (restart)
    {
        /* WAKE1 was forced LOW by SPI to enter EOT. Release it if the PMIC still answers (best effort: the result is
         * checked by the SPI ready wait below). */
        (void) raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WAKE_PIN_CTRL, PMIC_RAA27108X_WAKE1_FORCE_HIGH);
    }

    /* SPI must answer before any SST step. On timeout nothing is written and the PMIC SST timer reaction applies. */
    err = raa27108x_spi_ready_wait(p_ctrl,
                                   restart ? PMIC_RAA27108X_FULL_RESTART_DELAY_US : PMIC_RAA27108X_SPI_READY_TIMEOUT_US,
                                   restart);
    if (FSP_SUCCESS != err)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WAKE_PIN_CTRL, PMIC_RAA27108X_WAKE1_FORCE_HIGH);
    if (FSP_SUCCESS != err)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    /* Block external low-power requests during SST exit. */
    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_PWR_PIN_CTRL, PMIC_RAA27108X_PWR_BOTH_FORCE_HIGH);
    if (FSP_SUCCESS != err)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    /* Low-power exit should reach self-test before EXIT_SST. */
    pmic_raa27108x_fusa_state_t fusa_state = PMIC_RAA27108X_FUSA_STATE_OFF;
    uint32_t const              wait_ms    = PMIC_RAA27108X_STATE_SLOW_TIMEOUT_US / RAA27108X_USEC_PER_MSEC;
    bool reached = false;

    for (uint32_t i = 0U; i < wait_ms; i++)
    {
        err = raa27108x_read_fusa_state(p_ctrl, &fusa_state);
        if (FSP_SUCCESS != err)
        {
            return raa27108x_state_transition_cleanup(p_ctrl, err);
        }

        /* Reached the self-test path, or the PMIC is already in ACTIVE state. */
        if ((PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST == fusa_state) ||
            (PMIC_RAA27108X_FUSA_STATE_VMON_DETECT == fusa_state) ||
            (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state))
        {
            reached = true;
            break;
        }

        err = raa27108x_delay_ms(p_ctrl, 1U);
        if (FSP_SUCCESS != err)
        {
            return raa27108x_state_transition_cleanup(p_ctrl, err);
        }
    }

    /* FUSA still OFF / STARTUP_MON / DEEPSTOP after the timeout: report it, nothing has been checked. */
    if (!reached)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, FSP_ERR_TIMEOUT);
    }

    /* Remember whether this SST entry is a DeepSTOP exit (the snapshot stays valid until ACTIVE is reached). */
    p_ctrl->sst_from_ds_exit = p_ctrl->ds_snapshot.valid;

    /* DeepSTOP exit: wait for LBIST and restore PER2 before the SST checks. */
    if (p_ctrl->ds_snapshot.valid)
    {
        err = raa27108x_ds_snapshot_restore(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            return raa27108x_state_transition_cleanup(p_ctrl, err);
        }
    }

    if (PMIC_RAA27108X_FUSA_STATE_ACTIVE == fusa_state)
    {
        /* The PMIC left SST without EXIT_SST from the driver. Success requires VMONB, ERRB and SSPB to be HIGH. */
        err = raa27108x_active_verify(p_ctrl);

        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    /* SYSTEM_SELF_TEST / VMON_DETECT: run the SST checks and trigger EXIT_SST. The SSPB level is not used to skip
     * them: SSPB is asserted high only in ACTIVE, so it proves nothing while FUSA is SST. */
    err = raa27108x_kick_exit_sst(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    /* Read back WDT_SST to confirm that the SST sequence has actually finished. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_WDT_SST, &reg_data);
    if (FSP_SUCCESS != err)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    pmic_raa27108x_sst_run_state_t sst_run_state =
        (pmic_raa27108x_sst_run_state_t) (uint8_t) ((reg_data & PMIC_RAA27108X_WDT_SST_SST_RUNNING_MSK) >> /* PRQA S 4342 # Advisory R-10.5 */
                                                    PMIC_RAA27108X_WDT_SST_SST_RUNNING_POS);

    /* SST_RUNNING must be cleared after a successful exit, if it is still set, the device did not
     * acknowledge the EXIT_SST trigger. */
    if (PMIC_RAA27108X_SST_RUN_STATE_RUNNING == sst_run_state)
    {
        return raa27108x_state_transition_cleanup(p_ctrl, FSP_ERR_ASSERTION);
    }

    err = raa27108x_clear_all_fault(p_ctrl);
    if (FSP_SUCCESS != err)
    {

        /* release the WAKE / PWR overrides also on this error path. */
        return raa27108x_state_transition_cleanup(p_ctrl, err);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Drives the PMIC into a low-power off state.
 *
 * Programs the off-mode select and forces the WAKE pins LOW internally to trigger the transition.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  target_mode   Target off-mode selector (LDO0 remains on or LDO0 off).
 * @param[in]  external_pin  External port pin controlling PMIC state change.
 *
 * @retval FSP_SUCCESS       Off-mode requested successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_TIMEOUT   Required WAKE low pulse delay timed out.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid argument provided.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pmic_turnoff (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                         pmic_raa27108x_off_mode_t              target_mode,
                                         bsp_io_port_pin_t const                external_pin)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                       /* PRQA S 3432 # Advisory R-20.7 */
#endif

    pmic_raa27108x_extended_cfg_t const * p_extend = (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    pmic_raa27108x_pin_dir_cfg_t const * p_pin_dir_cfg = p_extend->p_pin_dir_cfg;

    pmic_raa27108x_wake_pin_use_t const wake_control = p_pin_dir_cfg->wake_use;

    fsp_err_t                 err      = FSP_SUCCESS;
    uint8_t                   reg_data = 0U;
    pmic_raa27108x_off_mode_t off_mode;

    /* PWR_MODE_CTRL: only PMIC_OFF is RW, bits 7:1 are reserved. Read-modify-write
     * keeps the other bits as read. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_PWR_MODE_CTRL, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                                /* PRQA S 3432 # Advisory R-20.7 */

    off_mode = (pmic_raa27108x_off_mode_t) (uint8_t) ((reg_data & PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_MSK) >> /* PRQA S 4342 # Advisory R-10.5 */
                                                      PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_POS);

    if (target_mode != off_mode)
    {
        reg_data = (uint8_t) ((reg_data & (uint8_t) ~PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_MSK) |
                              ((uint8_t) ((uint8_t) target_mode << PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_POS) &
                               PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_MSK));
        err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_PWR_MODE_CTRL, reg_data);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    /* WAKE must stay low for more than 100 us. */
    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WAKE_PIN_CTRL, PMIC_RAA27108X_WAKE1_FORCE_LOW);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Hold WAKE Low for off mode. */
    if (PMIC_RAA27108X_WAKE_PIN_USE_WAKE1 != wake_control)
    {
        rm_pmic_raa27108x_external_pincfg(external_pin, (uint32_t) IOPORT_CFG_PORT_OUTPUT_LOW);
    }

    err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_WAKE_LOW_PER_US);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    return err;
}

/*******************************************************************************************************************//**
 * @brief Enter PMIC_OFF and wait for the PMIC restart.
 *
 * Settings applied in Open are lost and pmic_restarted is set. Close and Open again to apply them.
 *
 * @note A WAKE input must be held HIGH at the pin. Otherwise the PMIC stays off and FSP_ERR_TIMEOUT is returned.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  external_pin  External port pin controlling PMIC state change.
 *
 * @retval FSP_SUCCESS       PMIC restarted after PMIC_OFF.
 * @retval FSP_ERR_TIMEOUT   The PMIC did not restart within the full restart time.
 * @retval FSP_ERR_ABORTED   The PMIC entered faulted state.
 * @retval FSP_ERR_INVALID_ARGUMENT     An input parameter or configuration value is invalid.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return Register access / delay error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pmic_off_restart (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                             bsp_io_port_pin_t const                external_pin)
{
    pmic_raa27108x_extended_cfg_t const * p_extend   = (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    pmic_raa27108x_state_t                cur_state  = PMIC_RAA27108X_STATE_UNKNOWN;
    pmic_raa27108x_fusa_state_t           fusa_state = PMIC_RAA27108X_FUSA_STATE_OFF;

    /* PMIC_OFF clears registers and disables SPI until the restart. */
    fsp_err_t err = raa27108x_pmic_turnoff(p_ctrl, PMIC_RAA27108X_OFF_MODE_LDO0_OFF, external_pin);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->pmic_restarted = true;

    /* PMIC_OFF clears all register settings, so nothing written in Open is left on the device:
     * the OPT backups must not be "restored" by Close onto the restarted PMIC. */
    p_ctrl->opt_shadow_applied      = false;
    p_ctrl->opt_shadow_backup_count = 0U;

    /* Wait for the restart: ACTIVE, or INIT waiting for EXIT_SST when OPT_USE_SST_KICK = 1. */
    err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_FULL_RESTART_DELAY_US, PMIC_RAA27108X_STATE_ACTIVE);
    if (FSP_ERR_TIMEOUT == err)
    {
        fsp_err_t const state_err = raa27108x_get_state_sync(p_ctrl, &cur_state);
        if ((FSP_SUCCESS == state_err) && (PMIC_RAA27108X_STATE_INIT == cur_state) &&
            (FSP_SUCCESS == raa27108x_read_fusa_state(p_ctrl, &fusa_state)) && /* PRQA S 3415 # Required R-13.5 */
            ((PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST == fusa_state) ||
             (PMIC_RAA27108X_FUSA_STATE_VMON_DETECT == fusa_state)))
        {
            /* Restarted, the PMIC waits for EXIT_SST. */
            err = FSP_SUCCESS;
        }
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* The SPI frame format follows OTP after the restart: synchronize, then apply the configured format. */
    err = raa27108x_spi_ready_wait(p_ctrl, PMIC_RAA27108X_SPI_READY_TIMEOUT_US, true);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_clear_all_fault(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Configure VDDIO externally connected. */
    return raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_VDDIO, p_extend->p_pin_dir_cfg->vddio_value);
}

/*******************************************************************************************************************//**
 * @brief Move the PMIC to the requested state.
 *
 * @warning DEEPSTOP and PSTBY must be entered from ACTIVE.
 *
 * @warning PMIC_OFF clears all PMIC registers. A WAKE input must be HIGH for the PMIC to restart.
 *
 * @warning After PMIC_OFF or EOT exit, settings applied in Open may be lost. Call Close and Open again.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  target_state  Target state to transition to.
 * @param[in]  external_pin  External port pin controlling PMIC state change.
 *
 * @retval FSP_SUCCESS              PMIC transitioned to the target state successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL, or the SST sequence did not finish.
 * @retval FSP_ERR_INVALID_ARGUMENT Target state is invalid.
 * @retval FSP_ERR_TIMEOUT          The PMIC did not transition within the timeout.
 * @retval FSP_ERR_INVALID_HW_CONDITION SSPB stayed LOW in ACTIVE (System Self-Test not passed).
 * @retval FSP_ERR_ABORTED          The PMIC entered faulted state.
 * @retval FSP_ERR_NOT_ENABLED      PMIC was neither in System Self-Test nor in ACTIVE state during SST exit.
 * @retval FSP_ERR_INVALID_STATE    The current state does not support an SPI state transition.
 * @retval FSP_ERR_INVALID_DATA     Invalid configuration.
 * @retval FSP_ERR_INVALID_MODE         The operation is not valid in the current PMIC or watchdog mode.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_set_state (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                      pmic_raa27108x_state_t const           target_state,
                                      bsp_io_port_pin_t const                external_pin)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t              err       = FSP_SUCCESS;
    pmic_raa27108x_state_t cur_state = PMIC_RAA27108X_STATE_UNKNOWN;
    bool early_exit = false;

    bool const target_valid = (PMIC_RAA27108X_STATE_ACTIVE == target_state) ||
                              (PMIC_RAA27108X_STATE_DEEPSTOP == target_state) ||
                              (PMIC_RAA27108X_STATE_PSTBY == target_state) ||
                              (PMIC_RAA27108X_STATE_EOT == target_state) ||
                              (PMIC_RAA27108X_STATE_PMIC_OFF == target_state);
    FSP_ERROR_RETURN(target_valid, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    /* CRC-protected read, EOT (no answer) is still identified when SPI CRC is enabled. */
    err = raa27108x_get_state_sync(p_ctrl, &cur_state);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                /* PRQA S 3432 # Advisory R-20.7 */

    /* state rule, checked also when parameter checking is disabled. */
    if (PMIC_RAA27108X_STATE_PMIC_OFF == target_state)
    {
        FSP_ERROR_RETURN(PMIC_RAA27108X_STATE_EOT != cur_state, (FSP_ERR_INVALID_STATE)); /* PRQA S 3432 # Advisory R-20.7 */
    }

    if (target_state == cur_state)
    {
        /* ACTIVE alone does not prove that the self-test passed, so the hardware state is checked. */
        if (PMIC_RAA27108X_STATE_ACTIVE == target_state)
        {
            /* a DeepSTOP exit that failed after the PMIC reached ACTIVE still needs the PER2 restore. */
            if (p_ctrl->ds_snapshot.valid)
            {
                err = raa27108x_ds_snapshot_restore(p_ctrl);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            }

            err = raa27108x_active_verify(p_ctrl);
            if (FSP_SUCCESS == err)
            {
                p_ctrl->ds_snapshot.valid = false;
            }

            return err;
        }

        return FSP_SUCCESS;
    }

    if ((PMIC_RAA27108X_STATE_FAULTED == cur_state) ||
        (PMIC_RAA27108X_STATE_UNKNOWN == cur_state))
    {

        /* These states require external recovery. */
        return FSP_ERR_INVALID_STATE;
    }

    /* EOT and PMIC_OFF restart the PMIC from OTP: a DeepSTOP snapshot taken earlier must not be restored. */
    if ((PMIC_RAA27108X_STATE_EOT == target_state) || (PMIC_RAA27108X_STATE_PMIC_OFF == target_state))
    {
        p_ctrl->ds_snapshot.valid = false;
    }

    /* Normalize transitions through ACTIVE when required. */
    switch (cur_state)
    {
        case PMIC_RAA27108X_STATE_INIT:
        {
            if (PMIC_RAA27108X_STATE_EOT == target_state)
            {
                /* EOT is entered directly from INIT, so no self-test or EXIT_SST is needed to power down. */
                err = raa27108x_pmic_turnoff(p_ctrl, PMIC_RAA27108X_OFF_MODE_LDO0_REMAINS_ON, external_pin);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                /* Wait until power-down (slot timing + discharge) has finished and the PMIC reports EOT. */
                err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_EOT_ENTRY_TIMEOUT_US, PMIC_RAA27108X_STATE_EOT);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
                early_exit = true;
            }
            else
            {
                err = raa27108x_enter_active_state(p_ctrl, external_pin, false);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_STATE_FAST_TIMEOUT_US, PMIC_RAA27108X_STATE_ACTIVE);
                if (FSP_SUCCESS != err)
                {
                    err = raa27108x_state_transition_cleanup(p_ctrl, err);
                }
            }

            break;
        }

        case PMIC_RAA27108X_STATE_DEEPSTOP:
        case PMIC_RAA27108X_STATE_PSTBY:
        {
            /* EOT and PMIC_OFF can be entered directly from low-power states. */
            if (PMIC_RAA27108X_STATE_PMIC_OFF == target_state)
            {
                /* same PMIC_OFF flow as from ACTIVE (restart wait instead of a fixed delay). */
                err = raa27108x_pmic_off_restart(p_ctrl, external_pin);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
                early_exit = true;
            }
            else if (PMIC_RAA27108X_STATE_EOT == target_state)
            {
                err = raa27108x_pmic_turnoff(p_ctrl, PMIC_RAA27108X_OFF_MODE_LDO0_REMAINS_ON, external_pin);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                /* Wait until power-down (slot timing + discharge) has finished and the PMIC reports EOT. */
                err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_EOT_ENTRY_TIMEOUT_US, PMIC_RAA27108X_STATE_EOT);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
                early_exit = true;
            }
            else
            {
                err = raa27108x_enter_active_state(p_ctrl, external_pin, false);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                /* Include OTP-programmed restart delays. */
                err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_STATE_SLOW_TIMEOUT_US, PMIC_RAA27108X_STATE_ACTIVE);
                if (FSP_SUCCESS != err)
                {
                    err = raa27108x_state_transition_cleanup(p_ctrl, err);
                }
                else
                {
                    /* The low-power exit reached ACTIVE, so the DeepSTOP snapshot is no longer needed. */
                    p_ctrl->ds_snapshot.valid = false;
                }
            }

            break;
        }

        case PMIC_RAA27108X_STATE_PMIC_OFF:
        case PMIC_RAA27108X_STATE_EOT:
        {
            /* EOT can be exit by set WAKE High. */
            if ((PMIC_RAA27108X_STATE_PMIC_OFF != target_state) && (PMIC_RAA27108X_STATE_EOT != target_state))
            {
                /* the PMIC restarts from INIT, settings applied in Open may be lost. */
                p_ctrl->pmic_restarted = true;

                err = raa27108x_enter_active_state(p_ctrl, external_pin, true);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                err = raa27108x_restore_transparent_mode(p_ctrl);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

                /* init delay */
                err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_FULL_RESTART_DELAY_US, PMIC_RAA27108X_STATE_ACTIVE);
                if (FSP_SUCCESS != err)
                {
                    err = raa27108x_state_transition_cleanup(p_ctrl, err);
                }
                else
                {
                    err = raa27108x_clear_all_fault(p_ctrl);
                }
            }

            break;
        }

        case PMIC_RAA27108X_STATE_ACTIVE:
        {
            break;
        }

        default:
        {
            /* All valid cases are handled above. No action required for other values. */
            break;
        }
    }

    /* Early exit for EOT from INIT, and for PMIC_OFF and EOT from low-power states */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    if (early_exit)
    {
        return err;
    }

    /* cur_state is active state now */

    /* Apply the target transition. */
    switch (target_state)
    {
        case PMIC_RAA27108X_STATE_ACTIVE:
        {
            err = raa27108x_clear_all_fault(p_ctrl);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        case PMIC_RAA27108X_STATE_DEEPSTOP:
        {
            /* Save ERRB/VMONB runtime state (0x30/0x34/0x35, OPT_DS_EXIT_BIST) and clear the LBIST status before
             * DeepSTOP entry. PER2 is dropped on DeepSTOP exit and restored in raa27108x_enter_active_state. */
            err = raa27108x_ds_snapshot_save(p_ctrl);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_PWR_PIN_CTRL, PMIC_RAA27108X_PWR_PSTBY_H_PWRCTRL_L);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            /* Hold PWRCTRLB low for tDS. */
            err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_PWRCTRL_LOW_PER_US);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_STATE_FAST_TIMEOUT_US, PMIC_RAA27108X_STATE_DEEPSTOP);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        case PMIC_RAA27108X_STATE_PSTBY:
        {
            err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_PWR_PIN_CTRL, PMIC_RAA27108X_PWR_PSTBY_L_PWRCTRL_H);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            /* Hold PSTBYB low for tPS. */
            err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_PWRCTRL_LOW_PER_US);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_STATE_FAST_TIMEOUT_US, PMIC_RAA27108X_STATE_PSTBY);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        case PMIC_RAA27108X_STATE_EOT:
        {
            err = raa27108x_pmic_turnoff(p_ctrl, PMIC_RAA27108X_OFF_MODE_LDO0_REMAINS_ON, external_pin);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            /* Wait until power-down (slot timing + discharge) has finished and the PMIC reports EOT. */
            err = raa27108x_wait_state(p_ctrl, PMIC_RAA27108X_EOT_ENTRY_TIMEOUT_US, PMIC_RAA27108X_STATE_EOT);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        case PMIC_RAA27108X_STATE_PMIC_OFF:
        {
            /* common PMIC_OFF flow (also accepts INIT waiting for EXIT_SST when OPT_USE_SST_KICK = 1). */
            err = raa27108x_pmic_off_restart(p_ctrl, external_pin);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Low-power states keep pin overrides to prevent an immediate wake-up. */
    if (PMIC_RAA27108X_STATE_ACTIVE == target_state)
    {
        fsp_err_t restore_err = raa27108x_restore_transparent_mode(p_ctrl);
        FSP_ERROR_RETURN(FSP_SUCCESS == restore_err, (restore_err)); /* PRQA S 3432 # Advisory R-20.7 */

        /* ACTIVE reached, the DeepSTOP snapshot (if any) has been restored and is no longer needed. */
        p_ctrl->ds_snapshot.valid = false;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reads the configured voltage setting for specified output rails.
 *
 * Gets the output voltage settings (3.3 V / 5.0 V) for the requested rails from the OPT_VOUT register.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[out] p_vout        Pointer to store the output voltage codes.
 * @param[in]  output_count  Number of outputs to query.
 * @param[in]  p_outputs     Pointer to the array of outputs to query.
 *
 * @retval FSP_SUCCESS              Voltage codes read successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid output count or output rail.
 * @retval FSP_ERR_UNSUPPORTED      Output voltage readback is unsupported for the requested rail mode, including
 *                                  tracker mode.
 * @retval FSP_ERR_INVALID_DATA     Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_get_configured_vout (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                pmic_raa27108x_vout_t                * p_vout,
                                                uint8_t                                output_count,
                                                pmic_raa27108x_output_t const * const  p_outputs)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_vout);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_outputs);     /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Rails without an OPT_VOUT field remain zero-initialized. */
    static const uint8_t vout_output_map[PMIC_RAA27108X_OUTPUT_MAX][PMIC_RAA27108X_VOUT_MAP_COL_NUM] =
    {
        [PMIC_RAA27108X_OUTPUT_LDO1] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_POS,
        },
        [PMIC_RAA27108X_OUTPUT_LDO2] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_POS,
        },
        [PMIC_RAA27108X_OUTPUT_LDO3] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_POS,
        },
        [PMIC_RAA27108X_OUTPUT_LDO4] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_POS,
        },
    };

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(output_count <= PMIC_RAA27108X_OUTPUT_MAX, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   vout_reg = 0U;
    uint8_t   mode_reg = 0U;

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_VOUT, &vout_reg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    for (uint8_t i = 0U; i < output_count; i++)
    {
        pmic_raa27108x_output_t output = p_outputs[i];

        if ((uint8_t) output >= PMIC_RAA27108X_OUTPUT_MAX)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        if ((PMIC_RAA27108X_OUTPUT_LDO0 == output) ||
            (PMIC_RAA27108X_OUTPUT_DCDC1 == output) ||
            (PMIC_RAA27108X_OUTPUT_DCDC2 == output))
        {
            p_vout[i] = PMIC_RAA27108X_VOUT_NONE;
            continue;
        }

        /* Tracker mode does not use OPT_VOUT. */
        if ((PMIC_RAA27108X_OUTPUT_LDO3 == output) ||
            (PMIC_RAA27108X_OUTPUT_LDO4 == output))
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, &mode_reg);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            pmic_raa27108x_vout_mode_t vout_mode;
            if (PMIC_RAA27108X_OUTPUT_LDO3 == output)
            {
                vout_mode = (pmic_raa27108x_vout_mode_t) (uint8_t) /* PRQA S 4342 # Advisory R-10.5 */
                            ((mode_reg & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_MSK) >>
                             PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_POS);
            }
            else
            {
                vout_mode = (pmic_raa27108x_vout_mode_t) (uint8_t) /* PRQA S 4342 # Advisory R-10.5 */
                            ((mode_reg & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_MSK) >>
                             PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_POS);
            }

            if (PMIC_RAA27108X_VOUT_MODE_TRACKER == vout_mode)
            {
                return FSP_ERR_UNSUPPORTED;
            }
        }

        uint8_t output_idx = (uint8_t) output;
        uint8_t mask       = vout_output_map[output_idx][PMIC_RAA27108X_VOUT_MAP_MASK_INDEX];
        uint8_t pos        = vout_output_map[output_idx][PMIC_RAA27108X_VOUT_MAP_POS_INDEX];

        p_vout[i] = (pmic_raa27108x_vout_t) ((vout_reg & mask) >> pos); /* PRQA S 4394, 4342 # Advisory R-10.6 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set the output voltage of the requested rails.
 *
 * OPT_VOUT is written only when an LDO1-4 setting changes.
 *
 * @param[in]  p_ctrl          Pointer to the instance control block.
 * @param[in]  p_cfg           Pointer to output voltage configuration.
 * @param[out] p_changed_mask  OPT_VOUT bits changed by this call (0 when OPT_VOUT already holds the requested levels).
 *
 * @retval FSP_SUCCESS              Voltages configured successfully, or no change was required.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid output count or output rail.
 * @retval FSP_ERR_UNSUPPORTED      Output voltage selection is unsupported for the requested rail or rail mode,
 *                                  including tracker mode.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_set_configured_vout (pmic_raa27108x_instance_ctrl_t * const  p_ctrl,
                                                pmic_output_voltage_cfg_t const * const p_cfg,
                                                uint8_t * const                         p_changed_mask)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg);          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_rails); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_changed_mask); /* PRQA S 3432 # Advisory R-20.7 */
#endif

    *p_changed_mask = 0U;

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    for (uint8_t cur_rail = PMIC_RAA27108X_RESET_VALUE; cur_rail < p_cfg->rail_count; cur_rail++)
    {
        FSP_ERROR_RETURN(PMIC_RAA27108X_OUTPUT_MAX > p_cfg->p_rails[cur_rail].rail, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
        FSP_ERROR_RETURN((uint8_t) PMIC_RAA27108X_VOUT_NONE > p_cfg->p_rails[cur_rail].level,                    /* PRQA S 3432 # Advisory R-20.7 */
                         (FSP_ERR_INVALID_ARGUMENT));
    }
#endif

    /* Keep this map aligned with the VOUT read path. */
    static const uint8_t vout_output_map[PMIC_RAA27108X_OUTPUT_MAX][PMIC_RAA27108X_VOUT_MAP_COL_NUM] =
    {
        [PMIC_RAA27108X_OUTPUT_LDO1] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_POS,
        },
        [PMIC_RAA27108X_OUTPUT_LDO2] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_POS,
        },
        [PMIC_RAA27108X_OUTPUT_LDO3] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_POS,
        },
        [PMIC_RAA27108X_OUTPUT_LDO4] =
        {
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_MSK,
        PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_POS,
        },
    };

    fsp_err_t err       = FSP_SUCCESS;
    uint8_t   vout_reg  = 0U;
    uint8_t   mode_reg  = 0U;
    uint8_t   set_value = 0U;

    /* Merge rail updates into one OPT_VOUT write. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_VOUT, &vout_reg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    set_value = vout_reg;

    for (uint8_t i = 0U; i < p_cfg->rail_count; i++)
    {
        /* bound check kept outside parameter checking - output_idx indexes vout_output_map below. */
        FSP_ERROR_RETURN(PMIC_RAA27108X_OUTPUT_MAX > p_cfg->p_rails[i].rail, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

        pmic_raa27108x_output_t output = (pmic_raa27108x_output_t) p_cfg->p_rails[i].rail;                /* PRQA S 4342 # Advisory R-10.5 */
        pmic_raa27108x_vout_t   vout   = (pmic_raa27108x_vout_t) p_cfg->p_rails[i].level;                 /* PRQA S 4394, 4342 # Advisory R-10.6 */

        if ((PMIC_RAA27108X_OUTPUT_LDO0 == output) ||
            (PMIC_RAA27108X_OUTPUT_DCDC1 == output) ||
            (PMIC_RAA27108X_OUTPUT_DCDC2 == output))
        {
            return FSP_ERR_UNSUPPORTED;
        }

        /* Reject VOUT updates in tracker mode. */
        if ((PMIC_RAA27108X_OUTPUT_LDO3 == output) || (PMIC_RAA27108X_OUTPUT_LDO4 == output))
        {
            err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_DEV_MODE1, &mode_reg);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

            pmic_raa27108x_vout_mode_t vout_mode;
            if (PMIC_RAA27108X_OUTPUT_LDO3 == output)
            {
                vout_mode = (pmic_raa27108x_vout_mode_t) (uint8_t) /* PRQA S 4342 # Advisory R-10.5 */
                            ((mode_reg & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_MSK) >>
                             PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_POS);
            }
            else
            {
                vout_mode = (pmic_raa27108x_vout_mode_t) (uint8_t) /* PRQA S 4342 # Advisory R-10.5 */
                            ((mode_reg & PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_MSK) >>
                             PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_POS);
            }

            if (PMIC_RAA27108X_VOUT_MODE_TRACKER == vout_mode)
            {
                return FSP_ERR_UNSUPPORTED;
            }
        }

        uint8_t output_idx = (uint8_t) output;
        uint8_t mask       = vout_output_map[output_idx][PMIC_RAA27108X_VOUT_MAP_MASK_INDEX];

        if (PMIC_RAA27108X_VOUT_3V3 == vout)
        {
            set_value &= (uint8_t) ~mask;
        }
        else if (PMIC_RAA27108X_VOUT_5V0 == vout)
        {
            set_value |= mask;
        }
        else
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    /* Only the LDO1-4 bits that differ from the current OPT_VOUT value are a real change. */
    *p_changed_mask = (uint8_t) (vout_reg ^ set_value);

    /* OPT_VOUT already holds the requested levels: skip the write so the FRW fuse shadow register is not rewritten. */
    if (0U == *p_changed_mask)
    {
        return FSP_SUCCESS;
    }

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_VOUT, set_value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* read back the LDO1-4 VOUT bits. Without this, a rejected write would be reported as success by
     * raa27108x_vout_settle_wait because the rail is still power good at the old level. */
    uint8_t const vout_valid_msk = (uint8_t) (PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_MSK |
                                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_MSK |
                                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_MSK |
                                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_MSK);

    return raa27108x_runtime_readback_verify(p_ctrl, PMIC_RAA27108X_OPT_VOUT, vout_valid_msk, set_value);
}

/*******************************************************************************************************************//**
 * Wait for the changed and enabled LDO rails to report power good.
 *
 * The timeout covers a possible Case 2 restart. On timeout faults are not cleared, so the application can find the rail
 * that failed.
 *
 * @param[in]  p_ctrl        Pointer to the device control block.
 * @param[in]  changed_mask  OPT_VOUT bits changed by raa27108x_set_configured_vout.
 *
 * @retval FSP_SUCCESS                  All changed and enabled rails report power good.
 * @retval FSP_ERR_INVALID_HW_CONDITION A changed rail did not report power good within the settle timeout.
 * @retval FSP_ERR_INVALID_ARGUMENT     Invalid delay argument.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_TIMEOUT              The operation did not complete within the timeout.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                             Other transport-specific FSP error code.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_vout_settle_wait (pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint8_t changed_mask)
{
    uint8_t  seq_status    = 0U;
    uint8_t  pg_status     = 0U;
    uint8_t  required_mask = 0U;
    uint32_t waited_us     = 0U;

    fsp_err_t err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_SEQ_STATUS, &seq_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Map each changed OPT_VOUT bit to its PG_STATUS bit when the rail is enabled in SEQ_STATUS. */
    if ((0U != (changed_mask & (uint8_t) PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_MSK)) &&
        (0U != (seq_status & (uint8_t) PMIC_RAA27108X_SEQ_STATUS_LDO1_ENABLED_MSK)))
    {
        required_mask |= (uint8_t) PMIC_RAA27108X_PG_STATUS_LDO1_PG_MSK;
    }

    if ((0U != (changed_mask & (uint8_t) PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_MSK)) &&
        (0U != (seq_status & (uint8_t) PMIC_RAA27108X_SEQ_STATUS_LDO2_ENABLED_MSK)))
    {
        required_mask |= (uint8_t) PMIC_RAA27108X_PG_STATUS_LDO2_PG_MSK;
    }

    if ((0U != (changed_mask & (uint8_t) PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_MSK)) &&
        (0U != (seq_status & (uint8_t) PMIC_RAA27108X_SEQ_STATUS_LDO3_ENABLED_MSK)))
    {
        required_mask |= (uint8_t) PMIC_RAA27108X_PG_STATUS_LDO3_PG_MSK;
    }

    if ((0U != (changed_mask & (uint8_t) PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_MSK)) &&
        (0U != (seq_status & (uint8_t) PMIC_RAA27108X_SEQ_STATUS_LDO4_ENABLED_MSK)))
    {
        required_mask |= (uint8_t) PMIC_RAA27108X_PG_STATUS_LDO4_PG_MSK;
    }

    /* No changed rail is enabled: there is no output transition to wait for. */
    if (0U == required_mask)
    {
        return FSP_SUCCESS;
    }

    /* Regulators ON to INTB high (tINTBH) is 3 ms typ with LDO3/LDO4 as LDO: wait before the first power good check. */
    err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_REGULATOR_STARTUP_DELAY_US);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */
    waited_us = PMIC_RAA27108X_REGULATOR_STARTUP_DELAY_US;

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_PG_STATUS, &pg_status);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    while (required_mask != (uint8_t) (pg_status & required_mask))
    {
        /* Timeout is reported, not hidden: faults are left uncleared for diagnosis. */
        FSP_ERROR_RETURN(waited_us < PMIC_RAA27108X_VOUT_SETTLE_TIMEOUT_US, (FSP_ERR_INVALID_HW_CONDITION)); /* PRQA S 3432 # Advisory R-20.7 */

        err = raa27108x_delay_us(p_ctrl, PMIC_RAA27108X_VOUT_SETTLE_POLL_US);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                         /* PRQA S 3432 # Advisory R-20.7 */
        waited_us += PMIC_RAA27108X_VOUT_SETTLE_POLL_US;

        err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_PG_STATUS, &pg_status);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                         /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configures the voltage warning and severe fault thresholds for an output rail.
 *
 * Configures the overvoltage and undervoltage threshold settings for the specified rail.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  threshold     Pointer to the threshold settings structure.
 * @param[in]  output        Output rail to configure.
 *
 * @retval FSP_SUCCESS              Thresholds configured successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid output rail.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_set_threshold_vout (pmic_raa27108x_instance_ctrl_t * const    p_ctrl,
                                               pmic_raa27108x_vout_thresh_info_t const * threshold,
                                               pmic_raa27108x_output_t                   output)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != threshold);     /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Register address per rail (OPT_xxx_THRESH). */
    static const uint16_t thresh_add_output_map[PMIC_RAA27108X_OUTPUT_MAX][PMIC_RAA27108X_THRESH_ADDR_MAP_COL_NUM] =
    {
        [PMIC_RAA27108X_OUTPUT_LDO0]  = {PMIC_RAA27108X_OPT_LDO0_THRESH},
        [PMIC_RAA27108X_OUTPUT_LDO1]  = {PMIC_RAA27108X_OPT_LDO1_THRESH},
        [PMIC_RAA27108X_OUTPUT_LDO2]  = {PMIC_RAA27108X_OPT_LDO2_THRESH},
        [PMIC_RAA27108X_OUTPUT_LDO3]  = {PMIC_RAA27108X_OPT_LDO3_THRESH},
        [PMIC_RAA27108X_OUTPUT_LDO4]  = {PMIC_RAA27108X_OPT_LDO4_THRESH},
        [PMIC_RAA27108X_OUTPUT_DCDC1] = {PMIC_RAA27108X_OPT_FB1_THRESH },
        [PMIC_RAA27108X_OUTPUT_DCDC2] = {PMIC_RAA27108X_OPT_FB2_THRESH },
    };

    if ((uint8_t) output >= PMIC_RAA27108X_OUTPUT_MAX)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    uint16_t reg_add  = thresh_add_output_map[output][PMIC_RAA27108X_THRESH_ADDR_MAP_REG_INDEX];
    uint8_t  reg_data = 0U;

    /* Mask threshold codes before packing the register. */
    reg_data = (uint8_t) ((((uint32_t) threshold->warn_ov << PMIC_RAA27108X_THRESH_WARN_OV_POS) &
                           PMIC_RAA27108X_THRESH_WARN_OV_MSK) |
                          (((uint32_t) threshold->warn_uv << PMIC_RAA27108X_THRESH_WARN_UV_POS) &
                           PMIC_RAA27108X_THRESH_WARN_UV_MSK) |
                          (((uint32_t) threshold->sev_ov << PMIC_RAA27108X_THRESH_SEV_OV_POS) &
                           PMIC_RAA27108X_THRESH_SEV_OV_MSK) |
                          (((uint32_t) threshold->sev_uv << PMIC_RAA27108X_THRESH_SEV_UV_POS) &
                           PMIC_RAA27108X_THRESH_SEV_UV_MSK));

    fsp_err_t err = raa27108x_register_write(p_ctrl, reg_add, reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* OV/UV thresholds are safety settings: read back the four threshold fields (reserved bits excluded). */
    uint8_t const thresh_valid_msk = (uint8_t) (PMIC_RAA27108X_THRESH_WARN_OV_MSK | PMIC_RAA27108X_THRESH_WARN_UV_MSK |
                                                PMIC_RAA27108X_THRESH_SEV_OV_MSK | PMIC_RAA27108X_THRESH_SEV_UV_MSK);

    return raa27108x_runtime_readback_verify(p_ctrl, reg_add, thresh_valid_msk, reg_data);
}

/*******************************************************************************************************************//**
 * @brief Configures the spread spectrum algorithm for the DCDC regulators.
 *
 * Programs the spread spectrum mode in the OPT_SS register and verifies the write.
 *
 * @param[in]  p_ctrl                Pointer to the instance control block.
 * @param[in]  spread_spectrum_mode  Target spread spectrum algorithm.
 *
 * @retval FSP_SUCCESS                Algorithm configured and verified successfully.
 * @retval FSP_ERR_ASSERTION          A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT   Selected algorithm mode is invalid.
 * @retval FSP_ERR_WRITE_FAILED       Register write verification failed.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_set_spread_spectrum_algorithm (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                          pmic_raa27108x_algorithm_t             spread_spectrum_mode)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                               /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN((uint8_t) spread_spectrum_mode <= (uint8_t) PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_24_CYC, /* PRQA S 3432 # Advisory R-20.7 */
                     (FSP_ERR_INVALID_ARGUMENT));
#endif

    fsp_err_t err    = FSP_SUCCESS;
    uint8_t   verify = 0U;

    /* Keep reserved OPT_SS bits clear. */
    uint8_t value = (uint8_t) ((uint8_t) spread_spectrum_mode & PMIC_RAA27108X_OPT_SS_OPT_SPREAD_SPECTRUM_MSK);

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_SS, value);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                                 /* PRQA S 3432 # Advisory R-20.7 */

    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_SS, &verify);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                                 /* PRQA S 3432 # Advisory R-20.7 */

    FSP_ERROR_RETURN((verify & PMIC_RAA27108X_OPT_SS_OPT_SPREAD_SPECTRUM_MSK) == value, (FSP_ERR_WRITE_FAILED)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Read the AMUX buffer offset and convert it to millivolts. The value is a 6-bit two's complement number with 1 mV per
 * bit.
 *
 * @param[in]     p_ctrl    Pointer to the instance control block.
 * @param[in,out] p_amux    offset_mv and raw are written only on success.
 *
 * @retval FSP_SUCCESS          Offset read successfully.
 * @retval FSP_ERR_UNSUPPORTED  The register is not available on the ASIL-B variant.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                      Register access error returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_amux_buf_offset_get (pmic_raa27108x_instance_ctrl_t * const p_ctrl,
                                                pmic_offset_t * const                  p_amux)
{
    pmic_raa27108x_extended_cfg_t const * const p_extend =
        (pmic_raa27108x_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* OPT_AMUX_BUF_OFFSET is an ASIL-D only register (same restriction as pinCfgSet(PMIC_PIN_AMUX)). */
    FSP_ERROR_RETURN(PMIC_RAA27108X_VARIANT_ASIL_D == p_extend->p_wdt_extended_cfg->device_variant,
                     (FSP_ERR_UNSUPPORTED));                             /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t         reg_data = 0U;
    fsp_err_t const err      = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                         /* PRQA S 3432 # Advisory R-20.7 */

    /* Bits 7:6 are reserved and ignored. Sign handling is done on the unsigned field before the cast to int32_t. */
    uint8_t const field = (uint8_t) ((reg_data & PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_MSK) >>
                                     PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_POS);
    int32_t offset = 0;

    if (0U != (field & PMIC_RAA27108X_AMUX_BUF_OFFSET_SIGN_MSK))
    {
        offset = (int32_t) field - (int32_t) PMIC_RAA27108X_AMUX_BUF_OFFSET_FIELD_RANGE;
    }
    else
    {
        offset = (int32_t) field;
    }

    p_amux->offset_mv = offset * PMIC_RAA27108X_AMUX_BUF_OFFSET_MV_PER_LSB;
    p_amux->raw       = (uint32_t) field;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configures the AMUX pin multiplexer.
 *
 * Routes the selected analog or digital signal to the AMUX pin and configures its output drive mode.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  p_config      Pointer to the AMUX pin configuration.
 *
 * @retval FSP_SUCCESS              AMUX pin configured and verified successfully.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT Selection code is reserved, or drive mode is incompatible.
 * @retval FSP_ERR_WRITE_FAILED     Register write verification failed.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_config_amux (pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
                                            pmic_raa27108x_amux_pin_config_t const * const p_config)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_config);      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    fsp_err_t err        = FSP_SUCCESS;
    uint8_t   write_data = 0U;
    uint8_t   verify     = 0U;
    uint8_t   amux_sel   = (uint8_t) p_config->selection;
    uint8_t   amux_drive = (uint8_t) p_config->drive;
    bool      is_digital_output;

    if ((3U == amux_sel) ||
        (amux_sel > (uint8_t) PMIC_RAA27108X_AMUX_SEL_SYSTEM_CLOCK_DIV64))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    is_digital_output = (amux_sel > (uint8_t) PMIC_RAA27108X_AMUX_SEL_VTR34_DIV4);

    /* Open-drain drive is valid only for digital outputs. */
    if ((!is_digital_output) && ((uint8_t) PMIC_RAA27108X_AMUX_DRIVE_OPEN_DRAIN == amux_drive))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    write_data = (uint8_t) (amux_sel & PMIC_RAA27108X_AMUX_SEL_AMUX_SEL_MSK);

    if (is_digital_output && ((uint8_t) PMIC_RAA27108X_AMUX_DRIVE_OPEN_DRAIN == amux_drive))
    {
        write_data = (uint8_t) (write_data | PMIC_RAA27108X_AMUX_SEL_AMUX_OD_SEL_MSK);
    }

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_AMUX_SEL, write_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* Ignore reserved bits during readback verification. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_AMUX_SEL, &verify);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t verify_mask = (uint8_t) (PMIC_RAA27108X_AMUX_SEL_AMUX_SEL_MSK |
                                     PMIC_RAA27108X_AMUX_SEL_AMUX_OD_SEL_MSK);

    FSP_ERROR_RETURN((verify & verify_mask) == (write_data & verify_mask), (FSP_ERR_WRITE_FAILED)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Programs test-mode settings for a pin control register.
 *
 * Writes test enable and test data fields to the specified pin control register.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  p_layout      Register / bit layout of the pin (g_raa27108x_test_pin_layouts).
 * @param[in]  p_config      Pointer to the test-mode configuration.
 *
 * @retval FSP_SUCCESS       Pin configured successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_config_test_mode (pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
                                                 pmic_raa27108x_test_pin_layout_t const * const p_layout,
                                                 pmic_raa27108x_test_pin_config_t const * const p_config)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_config);      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Use the shared pin layout. TEST_DATA is written as requested even when test mode is off. */
    uint8_t write_data = 0U;

    if (p_config->test_enable)
    {
        write_data = (uint8_t) (write_data | p_layout->en_mask);
    }

    if (p_config->test_data)
    {
        write_data = (uint8_t) (write_data | p_layout->data_mask);
    }

    fsp_err_t err = raa27108x_register_write(p_ctrl, p_layout->reg, write_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* verify the test control bits (a wrong RSTB / SSPB drive can reset the MCU or signal a safe state). */
    uint8_t verify = 0U;
    err = raa27108x_register_read(p_ctrl, p_layout->reg, &verify);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                                    /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const verify_mask = (uint8_t) (p_layout->en_mask | p_layout->data_mask);
    FSP_ERROR_RETURN((verify & verify_mask) == (write_data & verify_mask), (FSP_ERR_WRITE_FAILED)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configures test-mode settings for the INTB pin.
 *
 * Sets test enable and test data settings for the INTB pin.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  p_config      Pointer to the test-mode configuration.
 *
 * @retval FSP_SUCCESS       INTB pin test-mode configured successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_config_intb (pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
                                            pmic_raa27108x_test_pin_config_t const * const p_config)
{
    return raa27108x_pin_config_test_mode(p_ctrl, &g_raa27108x_test_pin_layouts[RAA27108X_TEST_PIN_INTB], p_config);
}

/*******************************************************************************************************************//**
 * @brief Configures test-mode settings for the RSTB pin.
 *
 * Sets test enable and test data settings for the RSTB pin.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  p_config      Pointer to the test-mode configuration.
 *
 * @retval FSP_SUCCESS       RSTB pin test-mode configured successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 *
 * @warning Driving RSTB LOW resets the application MCU.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_config_rstb (pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
                                            pmic_raa27108x_test_pin_config_t const * const p_config)
{
    return raa27108x_pin_config_test_mode(p_ctrl, &g_raa27108x_test_pin_layouts[RAA27108X_TEST_PIN_RSTB], p_config);
}

/*******************************************************************************************************************//**
 * @brief Configures test-mode settings for the SSPB pin.
 *
 * Sets test enable and test data settings for the SSPB pin.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  p_config      Pointer to the test-mode configuration.
 *
 * @retval FSP_SUCCESS       SSPB pin test-mode configured successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_config_sspb (pmic_raa27108x_instance_ctrl_t * const         p_ctrl,
                                            pmic_raa27108x_test_pin_config_t const * const p_config)
{
    return raa27108x_pin_config_test_mode(p_ctrl, &g_raa27108x_test_pin_layouts[RAA27108X_TEST_PIN_SSPB], p_config);
}

/*******************************************************************************************************************//**
 * @brief Configures settings for the WDENB pin.
 *
 * Configures the source drive, data level, and drive mode (push-pull / open-drain) for the WDENB pin.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  p_config      Pointer to the WDENB pin configuration.
 *
 * @retval FSP_SUCCESS       WDENB pin configured successfully.
 * @retval FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_pin_config_wdenb (pmic_raa27108x_instance_ctrl_t * const          p_ctrl,
                                             pmic_raa27108x_wdenb_pin_config_t const * const p_config)
{
#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(NULL != p_config);      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    /* Keep reserved and read-only fields clear. */
    uint8_t write_data = 0U;

    if (p_config->data)
    {
        write_data = (uint8_t) (write_data | PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_DATA_MSK);
    }

    if (PMIC_RAA27108X_WDENB_SOURCE_DATA == p_config->source)
    {
        write_data = (uint8_t) (write_data | PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_SEL_MSK);
    }

    if (PMIC_RAA27108X_WDENB_DRIVE_OPEN_DRAIN == p_config->drive)
    {
        write_data = (uint8_t) (write_data | PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_OD_MSK);
    }

    fsp_err_t err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_WDENB_PIN_CTRL, write_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    /* WDENB is related to the watchdog: verify the written control bits. */
    uint8_t verify = 0U;
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_WDENB_PIN_CTRL, &verify);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const verify_mask = (uint8_t) (PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_DATA_MSK |
                                           PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_SEL_MSK |
                                           PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_OD_MSK);
    FSP_ERROR_RETURN((verify & verify_mask) == (write_data & verify_mask), (FSP_ERR_WRITE_FAILED)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configures output pull-down behavior for DCDC and LDO rails.
 *
 * Updates the pull-down configuration register for the specified rails.
 *
 * @param[in]  p_ctrl        Pointer to the instance control block.
 * @param[in]  pd_value      Pull-down configuration settings.
 *
 * @retval FSP_SUCCESS               Pull-down configuration updated successfully.
 * @retval FSP_ERR_ASSERTION         A required pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT  Configured pull-down value settings conflict.
 * @retval FSP_ERR_INVALID_DATA      Invalid configuration or data.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_WRITE_FAILED         Register write readback verification failed.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_set_output_pull_down (pmic_raa27108x_instance_ctrl_t * const p_ctrl, uint32_t pd_value)
{
    /* Map request flags to OPT_PD_CTRL fields. */
    static const pmic_raa27108x_pull_down_map_entry_t pull_down_map[PMIC_RAA27108X_PULL_DOWN_MAP_MAX] =
    {
        {(uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN,
         (uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS,
         PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_MSK},
        {(uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN,
         (uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS,
         PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_MSK},
        {(uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN,
         (uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS,
         PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO1_MSK},
        {(uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN,
         (uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS,
         PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO2_MSK},
        {(uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN,
         (uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS,
         PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO3_MSK},
        {(uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN,
         (uint32_t) PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS,
         PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO4_MSK},
    };

#if PMIC_RAA27108X_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);        /* PRQA S 3432 # Advisory R-20.7 */

    uint32_t mask = PMIC_RAA27108X_PULL_DOWN_EN_MASK_ALL | PMIC_RAA27108X_PULL_DOWN_DIS_MASK_ALL;

    if (0U != (pd_value & (~mask)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }
#endif

    /* EN and DIS for the same rail is a conflict, rejected also when parameter checking is disabled
     * (otherwise EN would silently win). */
    for (uint8_t i = 0U; i < PMIC_RAA27108X_PULL_DOWN_MAP_MAX; i++)
    {
        if (((pd_value & pull_down_map[i].enable_flag) != 0U) &&
            ((pd_value & pull_down_map[i].disable_flag) != 0U))
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    fsp_err_t err      = FSP_SUCCESS;
    uint8_t   reg_data = 0U;

    /* Preserve rails not selected by the request. */
    err = raa27108x_register_read(p_ctrl, PMIC_RAA27108X_OPT_PD_CTRL, &reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t const reg_orig = reg_data;

    for (uint8_t i = 0U; i < PMIC_RAA27108X_PULL_DOWN_MAP_MAX; i++)
    {
        if (0U != (pd_value & pull_down_map[i].enable_flag))
        {
            reg_data = (uint8_t) (reg_data & (uint8_t) ~pull_down_map[i].reg_mask);
        }
        else if (0U != (pd_value & pull_down_map[i].disable_flag))
        {
            reg_data = (uint8_t) (reg_data | pull_down_map[i].reg_mask);
        }
        else
        {
            /* Keep current setting. */
        }
    }

    /* no change -> no write of the FRW shadow register (same policy as OPT_VOUT). */
    if (reg_orig == reg_data)
    {
        return FSP_SUCCESS;
    }

    err = raa27108x_register_write(p_ctrl, PMIC_RAA27108X_OPT_PD_CTRL, reg_data);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err)); /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t pd_valid_msk = 0U;
    for (uint8_t i = 0U; i < PMIC_RAA27108X_PULL_DOWN_MAP_MAX; i++)
    {
        pd_valid_msk = (uint8_t) (pd_valid_msk | pull_down_map[i].reg_mask);
    }

    return raa27108x_runtime_readback_verify(p_ctrl, PMIC_RAA27108X_OPT_PD_CTRL, pd_valid_msk, reg_data);
}

/*******************************************************************************************************************//**
 * Configure the PMIC related MCU pin.
 *
 * @note Pin access protection is enabled before and disabled after the change.
 *
 * @param[in]  pin   I/O port pin to be configured.
 * @param[in]  cfg   Pin configuration value
 **********************************************************************************************************************/
static void rm_pmic_raa27108x_external_pincfg (bsp_io_port_pin_t pin, uint32_t cfg)
{
    uint32_t port = PMIC_RAA27108X_PORT & (uint32_t) pin;

    /* Enable the protected port*/
    R_BSP_PinAccessEnable();
    R_BSP_PortWriteEnable((bsp_io_port_t) port); /* PRQA S 4342 # Advisory R-10.5 */

    /* Set the configuration pin.*/
    R_BSP_PinCfg(pin, cfg);

    /* Disable the protected port*/
    R_BSP_PortWriteDisable((bsp_io_port_t) port); /* PRQA S 4342 # Advisory R-10.5 */
    R_BSP_PinAccessDisable();
}

/*******************************************************************************************************************//**
 * Clear all fault records.
 *
 * @param[in]  p_ctrl                  Pointer to the instance control block.
 *
 * @retval FSP_SUCCESS                 Fault records cleared successfully.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return                             Register write error code on failure.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_clear_all_fault (pmic_raa27108x_instance_ctrl_t * const p_ctrl)
{
    uint16_t fault_status[PMIC_RAA27108X_FLT_COUNT_MAX] = /* PRQA S 3678 # Advisory R-8.13 */
    {
        PMIC_RAA27108X_FAULT_STATUS_1,
        PMIC_RAA27108X_FAULT_STATUS_2,
        PMIC_RAA27108X_FAULT_STATUS_3,
        PMIC_RAA27108X_FAULT_STATUS_4,
        PMIC_RAA27108X_FAULT_STATUS_5,
        PMIC_RAA27108X_FAULT_STATUS_6,
        PMIC_RAA27108X_FAULT_STATUS_7,
        PMIC_RAA27108X_FAULT_STATUS_8,
        PMIC_RAA27108X_FAULT_STATUS_9
    };

    /* clear all Fault records: the records are RW0C, writing 0x00 clears every record. */
    for (uint32_t i = 0U; i < PMIC_RAA27108X_FLT_COUNT_MAX; i++)
    {
        uint8_t const clear_data = 0x00U;

        fsp_err_t err = raa27108x_register_write(p_ctrl, fault_status[i], clear_data); /* PRQA S 3678 # Advisory R-8.13 */
        FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                   /* PRQA S 3432 # Advisory R-20.7 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Convert a user-facing threshold enum to its register encoding for the target rail.
 *
 * @param[in]  table        Pointer to the encoding table (warn or sev).
 * @param[in]  table_size   Number of rows in the encoding table.
 * @param[in]  user_value   User-facing threshold enum value.
 * @param[in]  is_dcdc1     True if the target rail is DCDC1.
 * @param[out] p_reg_value  Encoded register value.
 *
 * @retval FSP_SUCCESS              Encoding found.
 * @retval FSP_ERR_INVALID_ARGUMENT Combination is invalid for the rail.
 **********************************************************************************************************************/
static fsp_err_t pmic_raa27108x_encode_threshold (const uint8_t (*table)[2],
                                                  uint8_t   table_size,
                                                  uint8_t   user_value,
                                                  bool      is_dcdc1,
                                                  uint8_t * p_reg_value)
{
    FSP_ERROR_RETURN(user_value < table_size, (FSP_ERR_INVALID_ARGUMENT));                  /* PRQA S 3432 # Advisory R-20.7 */

    uint8_t encoded = table[user_value][is_dcdc1 ? 0U : 1U];
    FSP_ERROR_RETURN(PMIC_RAA27108X_THRESH_INVALID != encoded, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    *p_reg_value = encoded;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Build the register value for a "test-mode capable" pin and write it.
 *
 * @param[in,out] p_ctrl     RAA27108X control block.
 * @param[in]     p_layout   Register layout descriptor for the pin.
 * @param[in]     mode       Pin mode (mission or test).
 * @param[in]     test_data  Test data bit, used only when mode is TEST.
 *
 * @retval FSP_SUCCESS  Register written successfully.
 * @retval FSP_ERR_ABORTED              The PMIC entered a faulted state or a lower-layer transfer was aborted.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_INVALID_DATA         Invalid configuration, CRC, or readback data.
 * @return              Error code returned by the lower layer.
 **********************************************************************************************************************/
static fsp_err_t raa27108x_test_pin_write (pmic_raa27108x_instance_ctrl_t * const   p_ctrl,
                                           pmic_raa27108x_test_pin_layout_t const * p_layout,
                                           pmic_raa27108x_pin_cfg_mode_t            mode,
                                           uint8_t                                  test_data)
{
    uint8_t value = (uint8_t) (((uint8_t) mode << p_layout->en_pos) & p_layout->en_mask);

    if (PMIC_RAA27108X_PIN_CFG_MODE_TEST == mode)
    {
        value |= (uint8_t) ((test_data << p_layout->data_pos) & p_layout->data_mask);
    }

    return raa27108x_register_write(p_ctrl, p_layout->reg, value);
}

/*******************************************************************************************************************//**
 * End of RAA27108X PMIC device driver.
 **********************************************************************************************************************/
