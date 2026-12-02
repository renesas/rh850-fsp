/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_RAA271084_H
#define RM_PMIC_RAA271084_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_RAA271084 RAA271084 PMIC Device
 * @ingroup RM_PMIC_SUPPORTED_DEVICES
 *
 * @brief PMIC device implementation for RAA271084.
 *
 * @note @ref PMIC_PIN_GPIO is advertised by the generic PMIC API (@ref pmic_pin_t) but is not supported by the
 *       RAA271084 device. Requesting it through @ref RM_PMIC_RAA271084_PinConfig returns FSP_ERR_INVALID_ARGUMENT.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_raa27108x.h"

FSP_HEADER

/***********************************************************************************************************************
 * Macro and type aliases (RAA271084 -> RAA27108X)
 **********************************************************************************************************************/

/** Power-good rail masks for pmic_power_good_status_t::rail_mask. */
#define PMIC_RAA271084_POWER_GOOD_DCDC1                      (0x01UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_DCDC2                      (0x02UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_LDO1                       (0x04UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_LDO2                       (0x08UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_LDO3                       (0x10UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_LDO4                       (0x20UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_LDO0                       (0x40UL) /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_POWER_GOOD_ALL                        (0x7FUL) /* PRQA S 1534 # Advisory R-2.5 */

/* PRQA S 1534 ++ # Advisory R-2.5 */
#define PMIC_RAA271084_AMUX_VALUE                            PMIC_RAA27108X_AMUX_VALUE
#define PMIC_RAA271084_TEST_PIN_VALUE                        PMIC_RAA27108X_TEST_PIN_VALUE
#define PMIC_RAA271084_WDENB_VALUE                           PMIC_RAA27108X_WDENB_VALUE
#define PMIC_RAA271084_OUTPUT_MAX                            PMIC_RAA27108X_OUTPUT_MAX
#define PMIC_RAA271084_PIN_VALUE_HIGH                        PMIC_RAA27108X_PIN_VALUE_HIGH
#define PMIC_RAA271084_PIN_VALUE_LOW                         PMIC_RAA27108X_PIN_VALUE_LOW
#define RAA271084_UINT32_MAX                                 RAA27108X_UINT32_MAX
#define RAA271084_UINT16_MAX                                 RAA27108X_UINT16_MAX
#define PMIC_RAA271084_OPT_SHADOW_RAW_MAX                    PMIC_RAA27108X_OPT_SHADOW_RAW_MAX
#define PMIC_RAA271084_GENERATED_BACKUP_MAX                  PMIC_RAA27108X_GENERATED_BACKUP_MAX
#define PMIC_RAA271084_OPT_SHADOW_BACKUP_MAX                 PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX

/** RAA271084 safety variant. */
typedef pmic_raa27108x_device_variant_t pmic_raa271084_device_variant_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VARIANT_ASIL_D                        PMIC_RAA27108X_VARIANT_ASIL_D
#define PMIC_RAA271084_VARIANT_ASIL_B                        PMIC_RAA27108X_VARIANT_ASIL_B

/** Watchdog refresh mode. */
typedef pmic_raa27108x_wdt_kick_mode_t pmic_raa271084_wdt_kick_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WDT_KICK_BASIC                        PMIC_RAA27108X_WDT_KICK_BASIC
#define PMIC_RAA271084_WDT_KICK_4QA                          PMIC_RAA27108X_WDT_KICK_4QA
#define PMIC_RAA271084_WDT_KICK_16QA                         PMIC_RAA27108X_WDT_KICK_16QA

/** Watchdog counter tick period. */
typedef pmic_raa27108x_wdt_tick_t pmic_raa271084_wdt_tick_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WDT_TICK_10_US                        PMIC_RAA27108X_WDT_TICK_10_US
#define PMIC_RAA271084_WDT_TICK_100_US                       PMIC_RAA27108X_WDT_TICK_100_US
#define PMIC_RAA271084_WDT_TICK_1_MS                         PMIC_RAA27108X_WDT_TICK_1_MS
#define PMIC_RAA271084_WDT_TICK_10_MS                        PMIC_RAA27108X_WDT_TICK_10_MS
#define PMIC_RAA271084_WDT_TICK_100_MS                       PMIC_RAA27108X_WDT_TICK_100_MS
#define PMIC_RAA271084_WDT_TICK_1_S                          PMIC_RAA27108X_WDT_TICK_1_S

/** Watchdog LFSR update mode. */
typedef pmic_raa27108x_wdt_lfsr_mode_cfg_t pmic_raa271084_wdt_lfsr_mode_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WDT_LFSR_RANDOM                       PMIC_RAA27108X_WDT_LFSR_RANDOM
#define PMIC_RAA271084_WDT_LFSR_INCREMENTING                 PMIC_RAA27108X_WDT_LFSR_INCREMENTING

/** Output pull-down state. */
typedef pmic_raa27108x_output_pulldown_t pmic_raa271084_output_pulldown_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_OUTPUT_PULLDOWN_DISABLE               PMIC_RAA27108X_OUTPUT_PULLDOWN_DISABLE
#define PMIC_RAA271084_OUTPUT_PULLDOWN_ENABLE                PMIC_RAA27108X_OUTPUT_PULLDOWN_ENABLE

/** Power-good output state. */
typedef pmic_raa27108x_pg_t pmic_raa271084_pg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_PG_DISABLE                            PMIC_RAA27108X_PG_DISABLE
#define PMIC_RAA271084_PG_ENABLE                             PMIC_RAA27108X_PG_ENABLE

/** VMONB monitor state. */
typedef pmic_raa27108x_vmonb_enable_t pmic_raa271084_vmonb_enable_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VMONB_DISABLE                         PMIC_RAA27108X_VMONB_DISABLE
#define PMIC_RAA271084_VMONB_ENABLE                          PMIC_RAA27108X_VMONB_ENABLE

/** VMONB monitoring period. */
typedef pmic_raa27108x_vmonb_timer_t pmic_raa271084_vmonb_timer_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VMONB_TIMER_IGNORED                   PMIC_RAA27108X_VMONB_TIMER_IGNORED
#define PMIC_RAA271084_VMONB_TIMER_227_NS                    PMIC_RAA27108X_VMONB_TIMER_227_NS
#define PMIC_RAA271084_VMONB_TIMER_455_NS                    PMIC_RAA27108X_VMONB_TIMER_455_NS
#define PMIC_RAA271084_VMONB_TIMER_909_NS                    PMIC_RAA27108X_VMONB_TIMER_909_NS
#define PMIC_RAA271084_VMONB_TIMER_1_818_US                  PMIC_RAA27108X_VMONB_TIMER_1_818_US
#define PMIC_RAA271084_VMONB_TIMER_3_636_US                  PMIC_RAA27108X_VMONB_TIMER_3_636_US
#define PMIC_RAA271084_VMONB_TIMER_7_273_US                  PMIC_RAA27108X_VMONB_TIMER_7_273_US
#define PMIC_RAA271084_VMONB_TIMER_14_454_US                 PMIC_RAA27108X_VMONB_TIMER_14_454_US
#define PMIC_RAA271084_VMONB_TIMER_29_091_US                 PMIC_RAA27108X_VMONB_TIMER_29_091_US
#define PMIC_RAA271084_VMONB_TIMER_58_182_US                 PMIC_RAA27108X_VMONB_TIMER_58_182_US
#define PMIC_RAA271084_VMONB_TIMER_116_364_US                PMIC_RAA27108X_VMONB_TIMER_116_364_US
#define PMIC_RAA271084_VMONB_TIMER_232_7_US                  PMIC_RAA27108X_VMONB_TIMER_232_7_US
#define PMIC_RAA271084_VMONB_TIMER_465_5_US                  PMIC_RAA27108X_VMONB_TIMER_465_5_US
#define PMIC_RAA271084_VMONB_TIMER_930_9_US                  PMIC_RAA27108X_VMONB_TIMER_930_9_US
#define PMIC_RAA271084_VMONB_TIMER_1_8629_MS                 PMIC_RAA27108X_VMONB_TIMER_1_8629_MS
#define PMIC_RAA271084_VMONB_TIMER_3_724_MS                  PMIC_RAA27108X_VMONB_TIMER_3_724_MS
#define PMIC_RAA271084_VMONB_TIMER_7_45_MS                   PMIC_RAA27108X_VMONB_TIMER_7_45_MS
#define PMIC_RAA271084_VMONB_TIMER_14_89_MS                  PMIC_RAA27108X_VMONB_TIMER_14_89_MS
#define PMIC_RAA271084_VMONB_TIMER_29_79_MS                  PMIC_RAA27108X_VMONB_TIMER_29_79_MS
#define PMIC_RAA271084_VMONB_TIMER_59_58_MS                  PMIC_RAA27108X_VMONB_TIMER_59_58_MS
#define PMIC_RAA271084_VMONB_TIMER_119_2_MS                  PMIC_RAA27108X_VMONB_TIMER_119_2_MS
#define PMIC_RAA271084_VMONB_TIMER_238_3_MS                  PMIC_RAA27108X_VMONB_TIMER_238_3_MS
#define PMIC_RAA271084_VMONB_TIMER_476_6_MS                  PMIC_RAA27108X_VMONB_TIMER_476_6_MS

/** COREMON monitor state. */
typedef pmic_raa27108x_coremon_enable_t pmic_raa271084_coremon_enable_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_COREMON_DISABLE                       PMIC_RAA27108X_COREMON_DISABLE
#define PMIC_RAA271084_COREMON_ENABLE                        PMIC_RAA27108X_COREMON_ENABLE

/** COREMON over-voltage warning threshold. */
typedef pmic_raa27108x_coremon_ov_warn_t pmic_raa271084_coremon_ov_warn_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_OV_WARN_4                             PMIC_RAA27108X_OV_WARN_4
#define PMIC_RAA271084_OV_WARN_8                             PMIC_RAA27108X_OV_WARN_8
#define PMIC_RAA271084_OV_WARN_12                            PMIC_RAA27108X_OV_WARN_12

/** COREMON under-voltage warning threshold. */
typedef pmic_raa27108x_coremon_uv_warn_t pmic_raa271084_coremon_uv_warn_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_UV_WARN_M4                            PMIC_RAA27108X_UV_WARN_M4
#define PMIC_RAA271084_UV_WARN_M8                            PMIC_RAA27108X_UV_WARN_M8
#define PMIC_RAA271084_UV_WARN_M12                           PMIC_RAA27108X_UV_WARN_M12

/** COREMON severe over-voltage threshold. */
typedef pmic_raa27108x_coremon_ov_severe_t pmic_raa271084_coremon_ov_severe_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_OV_SEV_10                             PMIC_RAA27108X_OV_SEV_10
#define PMIC_RAA271084_OV_SEV_14                             PMIC_RAA27108X_OV_SEV_14

/** COREMON severe under-voltage threshold. */
typedef pmic_raa27108x_coremon_uv_severe_t pmic_raa271084_coremon_uv_severe_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_UV_SEV_M10                            PMIC_RAA27108X_UV_SEV_M10
#define PMIC_RAA271084_UV_SEV_M14                            PMIC_RAA27108X_UV_SEV_M14

/** DCDC switching frequency. */
typedef pmic_raa27108x_dcdc_freq_t pmic_raa271084_dcdc_freq_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_DCDC_FREQ_440KHZ                      PMIC_RAA27108X_DCDC_FREQ_440KHZ
#define PMIC_RAA271084_DCDC_FREQ_2_2MHZ                      PMIC_RAA27108X_DCDC_FREQ_2_2MHZ

/** DCDC spread spectrum mode. */
typedef pmic_raa27108x_spread_t pmic_raa271084_spread_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SPREAD_DISABLED                       PMIC_RAA27108X_SPREAD_DISABLED
#define PMIC_RAA271084_SPREAD_TWO_SLOPE                      PMIC_RAA27108X_SPREAD_TWO_SLOPE
#define PMIC_RAA271084_SPREAD_RANDOM_1_8                     PMIC_RAA27108X_SPREAD_RANDOM_1_8
#define PMIC_RAA271084_SPREAD_RANDOM_4_32                    PMIC_RAA27108X_SPREAD_RANDOM_4_32
#define PMIC_RAA271084_SPREAD_TRIANGULAR                     PMIC_RAA27108X_SPREAD_TRIANGULAR
#define PMIC_RAA271084_SPREAD_FIXED_4                        PMIC_RAA27108X_SPREAD_FIXED_4
#define PMIC_RAA271084_SPREAD_FIXED_8                        PMIC_RAA27108X_SPREAD_FIXED_8
#define PMIC_RAA271084_SPREAD_FIXED_24                       PMIC_RAA27108X_SPREAD_FIXED_24

/** Device reset mode. */
typedef pmic_raa27108x_reset_mode_t pmic_raa271084_reset_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_RESET_SOFT                            PMIC_RAA27108X_RESET_SOFT
#define PMIC_RAA271084_RESET_HARD                            PMIC_RAA27108X_RESET_HARD
#define PMIC_RAA271084_RESET_PMIC                            PMIC_RAA27108X_RESET_PMIC

/** EOT counter rate. */
typedef pmic_raa27108x_eot_rate_t pmic_raa271084_eot_rate_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_EOT_RATE_1HZ                          PMIC_RAA27108X_EOT_RATE_1HZ
#define PMIC_RAA271084_EOT_RATE_32KHZ                        PMIC_RAA27108X_EOT_RATE_32KHZ

/** EOT reset command. */
typedef pmic_raa27108x_eot_reset_t pmic_raa271084_eot_reset_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_EOT_RESET_NO_ACTION                   PMIC_RAA27108X_EOT_RESET_NO_ACTION
#define PMIC_RAA271084_EOT_RESET_SET                         PMIC_RAA27108X_EOT_RESET_SET

/** EOT counter state. */
typedef pmic_raa27108x_eot_enable_t pmic_raa271084_eot_enable_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_EOT_DISABLE                           PMIC_RAA27108X_EOT_DISABLE
#define PMIC_RAA271084_EOT_ENABLE                            PMIC_RAA27108X_EOT_ENABLE

/** Action taken when the count-down timer alarm occurs. */
typedef pmic_raa27108x_eot_cd_action_t pmic_raa271084_eot_cd_action_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_EOT_CD_ACTION_NONE                    PMIC_RAA27108X_EOT_CD_ACTION_NONE
#define PMIC_RAA271084_EOT_CD_ACTION_EXIT_DEEPSTOP           PMIC_RAA27108X_EOT_CD_ACTION_EXIT_DEEPSTOP
#define PMIC_RAA271084_EOT_CD_ACTION_EXIT_PSTBY              PMIC_RAA27108X_EOT_CD_ACTION_EXIT_PSTBY
#define PMIC_RAA271084_EOT_CD_ACTION_EXIT_EOT_ONLY           PMIC_RAA27108X_EOT_CD_ACTION_EXIT_EOT_ONLY

/** Action taken when the EOT power-down alarm occurs. */
typedef pmic_raa27108x_eot_pd_action_t pmic_raa271084_eot_pd_action_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_EOT_PD_ACTION_NONE                    PMIC_RAA27108X_EOT_PD_ACTION_NONE
#define PMIC_RAA271084_EOT_PD_ACTION_ENTER_DEEPSTOP          PMIC_RAA27108X_EOT_PD_ACTION_ENTER_DEEPSTOP
#define PMIC_RAA271084_EOT_PD_ACTION_ENTER_PSTBY             PMIC_RAA27108X_EOT_PD_ACTION_ENTER_PSTBY
#define PMIC_RAA271084_EOT_PD_ACTION_ENTER_EOT_ONLY          PMIC_RAA27108X_EOT_PD_ACTION_ENTER_EOT_ONLY

/** Action taken when the EOT wake-up alarm occurs. */
typedef pmic_raa27108x_eot_wu_action_t pmic_raa271084_eot_wu_action_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_EOT_WU_ACTION_NONE                    PMIC_RAA27108X_EOT_WU_ACTION_NONE
#define PMIC_RAA271084_EOT_WU_ACTION_EXIT_DEEPSTOP           PMIC_RAA27108X_EOT_WU_ACTION_EXIT_DEEPSTOP
#define PMIC_RAA271084_EOT_WU_ACTION_EXIT_PSTBY              PMIC_RAA27108X_EOT_WU_ACTION_EXIT_PSTBY
#define PMIC_RAA271084_EOT_WU_ACTION_EXIT_EOT_ONLY           PMIC_RAA27108X_EOT_WU_ACTION_EXIT_EOT_ONLY

/** PMIC pin override mode. */
typedef pmic_raa27108x_pin_mode_t pmic_raa271084_pin_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_PIN_MODE_TRANSPARENT                  PMIC_RAA27108X_PIN_MODE_TRANSPARENT
#define PMIC_RAA271084_PIN_MODE_HOLD                         PMIC_RAA27108X_PIN_MODE_HOLD
#define PMIC_RAA271084_PIN_MODE_INOUT_SET_TO_LOW             PMIC_RAA27108X_PIN_MODE_INOUT_SET_TO_LOW
#define PMIC_RAA271084_PIN_MODE_INOUT_SET_TO_HIGH            PMIC_RAA27108X_PIN_MODE_INOUT_SET_TO_HIGH

/** PMIC power sequencer state.*/
typedef pmic_raa27108x_sequencer_state_t pmic_raa271084_sequencer_state_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SEQUENCER_STATE_OFF                   PMIC_RAA27108X_SEQUENCER_STATE_OFF
#define PMIC_RAA271084_SEQUENCER_STATE_START_DCDC1           PMIC_RAA27108X_SEQUENCER_STATE_START_DCDC1
#define PMIC_RAA271084_SEQUENCER_STATE_EOT_ONLY              PMIC_RAA27108X_SEQUENCER_STATE_EOT_ONLY
#define PMIC_RAA271084_SEQUENCER_STATE_POWER_UP              PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP
#define PMIC_RAA271084_SEQUENCER_STATE_REGS_UP               PMIC_RAA27108X_SEQUENCER_STATE_REGS_UP
#define PMIC_RAA271084_SEQUENCER_STATE_POWER_DN              PMIC_RAA27108X_SEQUENCER_STATE_POWER_DN
#define PMIC_RAA271084_SEQUENCER_STATE_DEEP_STOP             PMIC_RAA27108X_SEQUENCER_STATE_DEEP_STOP
#define PMIC_RAA271084_SEQUENCER_STATE_PSTBY_DN              PMIC_RAA27108X_SEQUENCER_STATE_PSTBY_DN
#define PMIC_RAA271084_SEQUENCER_STATE_PSTBY                 PMIC_RAA27108X_SEQUENCER_STATE_PSTBY
#define PMIC_RAA271084_SEQUENCER_STATE_FAULT_REG             PMIC_RAA27108X_SEQUENCER_STATE_FAULT_REG
#define PMIC_RAA271084_SEQUENCER_STATE_FAULTED               PMIC_RAA27108X_SEQUENCER_STATE_FAULTED
#define PMIC_RAA271084_SEQUENCER_STATE_FAULTED_OFF           PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_OFF
#define PMIC_RAA271084_SEQUENCER_STATE_POWER_UP_FROM_DS_0    PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_0
#define PMIC_RAA271084_SEQUENCER_STATE_POWER_UP_FROM_DS_1    PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_1
#define PMIC_RAA271084_SEQUENCER_STATE_FAULTED_DN            PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_DN

/** FuSa monitor state. Values match FUSA_STATE.FUSA_STATE. */
typedef pmic_raa27108x_fusa_state_t pmic_raa271084_fusa_state_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_FUSA_STATE_OFF                        PMIC_RAA27108X_FUSA_STATE_OFF
#define PMIC_RAA271084_FUSA_STATE_STARTUP_MON                PMIC_RAA27108X_FUSA_STATE_STARTUP_MON
#define PMIC_RAA271084_FUSA_STATE_SYSTEM_SELF_TEST           PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST
#define PMIC_RAA271084_FUSA_STATE_VMON_DETECT                PMIC_RAA27108X_FUSA_STATE_VMON_DETECT
#define PMIC_RAA271084_FUSA_STATE_ACTIVE                     PMIC_RAA27108X_FUSA_STATE_ACTIVE
#define PMIC_RAA271084_FUSA_STATE_DEEPSTOP                   PMIC_RAA27108X_FUSA_STATE_DEEPSTOP

/** VMONB wait control for RSTB release. */
typedef pmic_raa27108x_vmonb_rstb_ctrl_t pmic_raa271084_vmonb_rstb_ctrl_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VMONB_RSTB_CTRL_NOT_WAIT              PMIC_RAA27108X_VMONB_RSTB_CTRL_NOT_WAIT
#define PMIC_RAA271084_VMONB_RSTB_CTRL_WAIT                  PMIC_RAA27108X_VMONB_RSTB_CTRL_WAIT

/** ERRB monitoring period source. */
typedef pmic_raa27108x_errb_used_per_t pmic_raa271084_errb_used_per_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_ERRB_USED_PER1                        PMIC_RAA27108X_ERRB_USED_PER1
#define PMIC_RAA271084_ERRB_USED_PER2                        PMIC_RAA27108X_ERRB_USED_PER2

/** VMONB monitoring period in use (VMONB_CTRL2.VMONB_PER_USED). VMONB has no mode bit, PER2 is selected by writing
 * VMONB_CTRL2. */
typedef pmic_raa27108x_vmonb_used_per_t pmic_raa271084_vmonb_used_per_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VMONB_USED_PER1                       PMIC_RAA27108X_VMONB_USED_PER1
#define PMIC_RAA271084_VMONB_USED_PER2                       PMIC_RAA27108X_VMONB_USED_PER2

/** ERRB detection mode. */
typedef pmic_raa27108x_errb_mode_t pmic_raa271084_errb_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_ERRB_MODE_LEVEL                       PMIC_RAA27108X_ERRB_MODE_LEVEL
#define PMIC_RAA271084_ERRB_MODE_EDGES                       PMIC_RAA27108X_ERRB_MODE_EDGES

/** DeepSTOP exit BIST selection. */
typedef pmic_raa27108x_ds_exit_bist_t pmic_raa271084_ds_exit_bist_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_DS_EXIT_BIST_KEEP                     PMIC_RAA27108X_DS_EXIT_BIST_KEEP
#define PMIC_RAA271084_DS_EXIT_BIST_ENABLE                   PMIC_RAA27108X_DS_EXIT_BIST_ENABLE
#define PMIC_RAA271084_DS_EXIT_BIST_DISABLE                  PMIC_RAA27108X_DS_EXIT_BIST_DISABLE

/** LDO3/LDO4 operating mode applied in R_PMIC_Open (OPT_DEV_MODE1.OPT_LDO3_MODE / OPT_LDO4_MODE, PMIC_REQ_027). */
typedef pmic_raa27108x_ldo_mode_cfg_t pmic_raa271084_ldo_mode_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_LDO_MODE_KEEP                         PMIC_RAA27108X_LDO_MODE_KEEP
#define PMIC_RAA271084_LDO_MODE_TRACKER                      PMIC_RAA27108X_LDO_MODE_TRACKER
#define PMIC_RAA271084_LDO_MODE_LDO                          PMIC_RAA27108X_LDO_MODE_LDO

/** SST timer kick requirement applied in Open. */
typedef pmic_raa27108x_sst_kick_cfg_t pmic_raa271084_sst_kick_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_KICK_KEEP                         PMIC_RAA27108X_SST_KICK_KEEP
#define PMIC_RAA271084_SST_KICK_NOT_REQUIRED                 PMIC_RAA27108X_SST_KICK_NOT_REQUIRED
#define PMIC_RAA271084_SST_KICK_REQUIRED                     PMIC_RAA27108X_SST_KICK_REQUIRED

/** SST timeout applied in Open. */
typedef pmic_raa27108x_sst_timeout_cfg_t pmic_raa271084_sst_timeout_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_TIMEOUT_KEEP                      PMIC_RAA27108X_SST_TIMEOUT_KEEP
#define PMIC_RAA271084_SST_TIMEOUT_64MS                      PMIC_RAA27108X_SST_TIMEOUT_64MS
#define PMIC_RAA271084_SST_TIMEOUT_128MS                     PMIC_RAA27108X_SST_TIMEOUT_128MS
#define PMIC_RAA271084_SST_TIMEOUT_256MS                     PMIC_RAA27108X_SST_TIMEOUT_256MS
#define PMIC_RAA271084_SST_TIMEOUT_512MS                     PMIC_RAA27108X_SST_TIMEOUT_512MS
#define PMIC_RAA271084_SST_TIMEOUT_1024MS                    PMIC_RAA27108X_SST_TIMEOUT_1024MS
#define PMIC_RAA271084_SST_TIMEOUT_4096MS                    PMIC_RAA27108X_SST_TIMEOUT_4096MS
#define PMIC_RAA271084_SST_TIMEOUT_32768MS                   PMIC_RAA27108X_SST_TIMEOUT_32768MS
#define PMIC_RAA271084_SST_TIMEOUT_65535MS                   PMIC_RAA27108X_SST_TIMEOUT_65535MS

/** SST fault response applied in Open. */
typedef pmic_raa27108x_sst_resp_cfg_t pmic_raa271084_sst_resp_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_RESP_CFG_KEEP                     PMIC_RAA27108X_SST_RESP_CFG_KEEP
#define PMIC_RAA271084_SST_RESP_CFG_IGNORE                   PMIC_RAA27108X_SST_RESP_CFG_IGNORE
#define PMIC_RAA271084_SST_RESP_CFG_CASE1                    PMIC_RAA27108X_SST_RESP_CFG_CASE1
#define PMIC_RAA271084_SST_RESP_CFG_CASE2                    PMIC_RAA27108X_SST_RESP_CFG_CASE2
#define PMIC_RAA271084_SST_RESP_CFG_CASE3                    PMIC_RAA27108X_SST_RESP_CFG_CASE3

/** WDENB pin control of the SST timer applied in Open. */
typedef pmic_raa27108x_sst_wdenb_cfg_t pmic_raa271084_sst_wdenb_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_WDENB_KEEP                        PMIC_RAA27108X_SST_WDENB_KEEP
#define PMIC_RAA271084_SST_WDENB_CAN_DISABLE                 PMIC_RAA27108X_SST_WDENB_CAN_DISABLE
#define PMIC_RAA271084_SST_WDENB_CANNOT_DISABLE              PMIC_RAA27108X_SST_WDENB_CANNOT_DISABLE

/** SST SPI safety check: dummy SPI transactions run by raa271084_sst_check before EXIT_SST (PMIC_REQ_029). */
typedef pmic_raa27108x_sst_spi_check_t pmic_raa271084_sst_spi_check_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_SPI_CHECK_DISABLE                 PMIC_RAA27108X_SST_SPI_CHECK_DISABLE
#define PMIC_RAA271084_SST_SPI_CHECK_ENABLE                  PMIC_RAA27108X_SST_SPI_CHECK_ENABLE
#define PMIC_RAA271084_SST_SPI_CHECK_SKIP_DS_EXIT            PMIC_RAA27108X_SST_SPI_CHECK_SKIP_DS_EXIT

/** SST BIST / register CRC check run by raa271084_sst_check before EXIT_SST (PMIC_REQ_089, PMIC_REQ_030). */
typedef pmic_raa27108x_sst_bist_check_t pmic_raa271084_sst_bist_check_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_BIST_CHECK_DISABLE                PMIC_RAA27108X_SST_BIST_CHECK_DISABLE
#define PMIC_RAA271084_SST_BIST_CHECK_ENABLE                 PMIC_RAA27108X_SST_BIST_CHECK_ENABLE

/** SST R/W register parity check run by raa271084_sst_check before EXIT_SST (PMIC_REQ_030). */
typedef pmic_raa27108x_sst_parity_check_t pmic_raa271084_sst_parity_check_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_PARITY_CHECK_DISABLE              PMIC_RAA27108X_SST_PARITY_CHECK_DISABLE
#define PMIC_RAA271084_SST_PARITY_CHECK_ENABLE               PMIC_RAA27108X_SST_PARITY_CHECK_ENABLE
#define PMIC_RAA271084_SST_PARITY_CHECK_SELF_TEST            PMIC_RAA27108X_SST_PARITY_CHECK_SELF_TEST

/** RSTB startup counter check in Open. */
typedef pmic_raa27108x_rstb_cnt_check_t pmic_raa271084_rstb_cnt_check_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_RSTB_CNT_CHECK_DISABLE                PMIC_RAA27108X_RSTB_CNT_CHECK_DISABLE
#define PMIC_RAA271084_RSTB_CNT_CHECK_ENABLE                 PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE
#define PMIC_RAA271084_RSTB_CNT_CHECK_ENABLE_CLEAR           PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE_CLEAR

/** Rail power-good check in SST (PG_STATUS 0x05, PMIC_REQ_077). */
typedef pmic_raa27108x_sst_rail_pg_check_t pmic_raa271084_sst_rail_pg_check_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_RAIL_PG_CHECK_DISABLE             PMIC_RAA27108X_SST_RAIL_PG_CHECK_DISABLE
#define PMIC_RAA271084_SST_RAIL_PG_CHECK_ENABLE              PMIC_RAA27108X_SST_RAIL_PG_CHECK_ENABLE

/** Host message counter check in RM_PMIC_RAA271084_Write (PMIC_REQ_081). */
typedef pmic_raa27108x_host_msgcnt_check_t pmic_raa271084_host_msgcnt_check_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_HOST_MSGCNT_CHECK_DISABLE             PMIC_RAA27108X_HOST_MSGCNT_CHECK_DISABLE
#define PMIC_RAA271084_HOST_MSGCNT_CHECK_ENABLE              PMIC_RAA27108X_HOST_MSGCNT_CHECK_ENABLE

/** Fault response selection for one OPT_FLT_RESPx field (Case 0-3). KEEP = field not written in R_PMIC_Open. */
typedef pmic_raa27108x_flt_resp_t pmic_raa271084_flt_resp_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_FLT_RESP_KEEP                         PMIC_RAA27108X_FLT_RESP_KEEP
#define PMIC_RAA271084_FLT_RESP_CASE0                        PMIC_RAA27108X_FLT_RESP_CASE0
#define PMIC_RAA271084_FLT_RESP_CASE1                        PMIC_RAA27108X_FLT_RESP_CASE1
#define PMIC_RAA271084_FLT_RESP_CASE2                        PMIC_RAA27108X_FLT_RESP_CASE2
#define PMIC_RAA271084_FLT_RESP_CASE3                        PMIC_RAA27108X_FLT_RESP_CASE3

/** Shutdown-on-fault bit selection (OPT_FLT_SHDN1 / OPT_FLT_SHDN2). KEEP = bit not written in R_PMIC_Open. */
typedef pmic_raa27108x_tsd_shdn_t pmic_raa271084_tsd_shdn_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_TSD_SHDN_KEEP                         PMIC_RAA27108X_TSD_SHDN_KEEP
#define PMIC_RAA271084_TSD_SHDN_IGNORE                       PMIC_RAA27108X_TSD_SHDN_IGNORE
#define PMIC_RAA271084_TSD_SHDN_SHUTDOWN                     PMIC_RAA27108X_TSD_SHDN_SHUTDOWN

/** Fault response selection for a 1-bit OPT_FLT_RESPx field coded Case 0 / Case 1 (xxx_WARN_UVOV_RESP). */
typedef pmic_raa27108x_flt_resp_1bit_t  pmic_raa271084_flt_resp_1bit_t;  /* PRQA S 1535 # Advisory R-2.3 */
typedef pmic_raa27108x_flt_resp_c23_t   pmic_raa271084_flt_resp_c23_t;   /* PRQA S 1535 # Advisory R-2.3 */
typedef pmic_raa27108x_flt_resp_field_t pmic_raa271084_flt_resp_field_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_FLT_RESP_1BIT_KEEP                      PMIC_RAA27108X_FLT_RESP_1BIT_KEEP
#define PMIC_RAA271084_FLT_RESP_1BIT_CASE0                     PMIC_RAA27108X_FLT_RESP_1BIT_CASE0
#define PMIC_RAA271084_FLT_RESP_1BIT_CASE1                     PMIC_RAA27108X_FLT_RESP_1BIT_CASE1
#define PMIC_RAA271084_FLT_RESP_C23_KEEP                       PMIC_RAA27108X_FLT_RESP_C23_KEEP
#define PMIC_RAA271084_FLT_RESP_C23_CASE2                      PMIC_RAA27108X_FLT_RESP_C23_CASE2
#define PMIC_RAA271084_FLT_RESP_C23_CASE3                      PMIC_RAA27108X_FLT_RESP_C23_CASE3
#define PMIC_RAA271084_FLT_RESP_FIELD_VBAT_UVLO                PMIC_RAA27108X_FLT_RESP_FIELD_VBAT_UVLO
#define PMIC_RAA271084_FLT_RESP_FIELD_REG_CHK                  PMIC_RAA27108X_FLT_RESP_FIELD_REG_CHK
#define PMIC_RAA271084_FLT_RESP_FIELD_SYSCLK                   PMIC_RAA27108X_FLT_RESP_FIELD_SYSCLK
#define PMIC_RAA271084_FLT_RESP_FIELD_ERRB                     PMIC_RAA27108X_FLT_RESP_FIELD_ERRB
#define PMIC_RAA271084_FLT_RESP_FIELD_VMONB                    PMIC_RAA27108X_FLT_RESP_FIELD_VMONB
#define PMIC_RAA271084_FLT_RESP_FIELD_VDDIO                    PMIC_RAA27108X_FLT_RESP_FIELD_VDDIO
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC1_OC2                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_OC2
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC1_SEV                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC1_WARN               PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC2_SEV                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC2_WARN               PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO2_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO2_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO1_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO1_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO4_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO4_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO3_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO3_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_TSD                      PMIC_RAA27108X_FLT_RESP_FIELD_TSD
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC2_OC2                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_OC2
#define PMIC_RAA271084_FLT_RESP_FIELD_ARCH_MON                 PMIC_RAA27108X_FLT_RESP_FIELD_ARCH_MON
#define PMIC_RAA271084_FLT_RESP_FIELD_COREMON_SEV_UV           PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_SEV_UV
#define PMIC_RAA271084_FLT_RESP_FIELD_COREMON_SEV_OV           PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_SEV_OV
#define PMIC_RAA271084_FLT_RESP_FIELD_COREMON_WARN_UV          PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_WARN_UV
#define PMIC_RAA271084_FLT_RESP_FIELD_COREMON_WARN_OV          PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_WARN_OV
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO0_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO0_SEV
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO0_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO0_WARN
#define PMIC_RAA271084_FLT_RESP_FIELD_SSPB                     PMIC_RAA27108X_FLT_RESP_FIELD_SSPB
#define PMIC_RAA271084_FLT_RESP_FIELD_RSTB                     PMIC_RAA27108X_FLT_RESP_FIELD_RSTB
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO4_TSD_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_TSD_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO3_TSD_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_TSD_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC2_SEV_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_SEV_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_DCDC2_WARN_SHDN          PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_WARN_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO4_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_SEV_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO4_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_WARN_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO3_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_SEV_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO3_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_WARN_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO2_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_SEV_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO2_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_WARN_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO1_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_SEV_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_LDO1_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_WARN_SHDN
#define PMIC_RAA271084_FLT_RESP_FIELD_MANUAL_FAULT             PMIC_RAA27108X_FLT_RESP_FIELD_MANUAL_FAULT
#define PMIC_RAA271084_FLT_RESP_FIELD_MAX                      PMIC_RAA27108X_FLT_RESP_FIELD_MAX

/** Power sequencer startup slot (OPT_SLOT_DCDC / OPT_SLOT_LDO). KEEP = field not written in R_PMIC_Open. */
typedef pmic_raa27108x_seq_slot_t pmic_raa271084_seq_slot_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SEQ_SLOT_KEEP                           PMIC_RAA27108X_SEQ_SLOT_KEEP
#define PMIC_RAA271084_SEQ_SLOT_0                              PMIC_RAA27108X_SEQ_SLOT_0
#define PMIC_RAA271084_SEQ_SLOT_1                              PMIC_RAA27108X_SEQ_SLOT_1
#define PMIC_RAA271084_SEQ_SLOT_2                              PMIC_RAA27108X_SEQ_SLOT_2
#define PMIC_RAA271084_SEQ_SLOT_3                              PMIC_RAA27108X_SEQ_SLOT_3

/** Delay between two power sequencer slots (OPT_SLOT_TIME). KEEP = field not written in R_PMIC_Open. */
typedef pmic_raa27108x_slot_time_t pmic_raa271084_slot_time_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SLOT_TIME_KEEP                          PMIC_RAA27108X_SLOT_TIME_KEEP
#define PMIC_RAA271084_SLOT_TIME_0MS                           PMIC_RAA27108X_SLOT_TIME_0MS
#define PMIC_RAA271084_SLOT_TIME_1MS                           PMIC_RAA27108X_SLOT_TIME_1MS
#define PMIC_RAA271084_SLOT_TIME_2MS                           PMIC_RAA27108X_SLOT_TIME_2MS
#define PMIC_RAA271084_SLOT_TIME_5MS                           PMIC_RAA27108X_SLOT_TIME_5MS

/** ERRB input monitoring period. */
typedef pmic_raa27108x_mon_per_t pmic_raa271084_mon_per_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_MON_PER_INPUT_IGNORED                   PMIC_RAA27108X_MON_PER_INPUT_IGNORED
#define PMIC_RAA271084_MON_PER_227_NS                          PMIC_RAA27108X_MON_PER_227_NS
#define PMIC_RAA271084_MON_PER_455_NS                          PMIC_RAA27108X_MON_PER_455_NS
#define PMIC_RAA271084_MON_PER_909_NS                          PMIC_RAA27108X_MON_PER_909_NS
#define PMIC_RAA271084_MON_PER_1_818_US                        PMIC_RAA27108X_MON_PER_1_818_US
#define PMIC_RAA271084_MON_PER_3_636_US                        PMIC_RAA27108X_MON_PER_3_636_US
#define PMIC_RAA271084_MON_PER_7_273_US                        PMIC_RAA27108X_MON_PER_7_273_US
#define PMIC_RAA271084_MON_PER_14_454_US                       PMIC_RAA27108X_MON_PER_14_454_US
#define PMIC_RAA271084_MON_PER_29_091_US                       PMIC_RAA27108X_MON_PER_29_091_US
#define PMIC_RAA271084_MON_PER_58_182_US                       PMIC_RAA27108X_MON_PER_58_182_US
#define PMIC_RAA271084_MON_PER_116_364_US                      PMIC_RAA27108X_MON_PER_116_364_US
#define PMIC_RAA271084_MON_PER_232_7_US                        PMIC_RAA27108X_MON_PER_232_7_US
#define PMIC_RAA271084_MON_PER_465_5_US                        PMIC_RAA27108X_MON_PER_465_5_US
#define PMIC_RAA271084_MON_PER_930_9_US                        PMIC_RAA27108X_MON_PER_930_9_US
#define PMIC_RAA271084_MON_PER_1_8629_MS                       PMIC_RAA27108X_MON_PER_1_8629_MS
#define PMIC_RAA271084_MON_PER_3_724_MS                        PMIC_RAA27108X_MON_PER_3_724_MS
#define PMIC_RAA271084_MON_PER_7_45_MS                         PMIC_RAA27108X_MON_PER_7_45_MS
#define PMIC_RAA271084_MON_PER_14_89_MS                        PMIC_RAA27108X_MON_PER_14_89_MS
#define PMIC_RAA271084_MON_PER_29_79_MS                        PMIC_RAA27108X_MON_PER_29_79_MS
#define PMIC_RAA271084_MON_PER_59_58_MS                        PMIC_RAA27108X_MON_PER_59_58_MS
#define PMIC_RAA271084_MON_PER_119_2_MS                        PMIC_RAA27108X_MON_PER_119_2_MS
#define PMIC_RAA271084_MON_PER_238_3_MS                        PMIC_RAA27108X_MON_PER_238_3_MS
#define PMIC_RAA271084_MON_PER_476_6_MS                        PMIC_RAA27108X_MON_PER_476_6_MS

/** Status pin used during state polling. */
typedef pmic_raa27108x_check_pin_t pmic_raa271084_check_pin_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_CHECK_PIN_VMONB                         PMIC_RAA27108X_CHECK_PIN_VMONB
#define PMIC_RAA271084_CHECK_PIN_ERRB                          PMIC_RAA27108X_CHECK_PIN_ERRB

/** SST check that failed in the last raa271084_sst_check run (debug / test information). */
typedef pmic_raa27108x_sst_fail_t pmic_raa271084_sst_fail_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_FAIL_NONE                           PMIC_RAA27108X_SST_FAIL_NONE
#define PMIC_RAA271084_SST_FAIL_VMONB                          PMIC_RAA27108X_SST_FAIL_VMONB
#define PMIC_RAA271084_SST_FAIL_ERRB                           PMIC_RAA27108X_SST_FAIL_ERRB
#define PMIC_RAA271084_SST_FAIL_SPI_COMM                       PMIC_RAA27108X_SST_FAIL_SPI_COMM
#define PMIC_RAA271084_SST_FAIL_SPI_SAFETY                     PMIC_RAA27108X_SST_FAIL_SPI_SAFETY
#define PMIC_RAA271084_SST_FAIL_SSPB                           PMIC_RAA27108X_SST_FAIL_SSPB
#define PMIC_RAA271084_SST_FAIL_BIST                           PMIC_RAA27108X_SST_FAIL_BIST
#define PMIC_RAA271084_SST_FAIL_REG_CRC                        PMIC_RAA27108X_SST_FAIL_REG_CRC
#define PMIC_RAA271084_SST_FAIL_REG_PARITY                     PMIC_RAA27108X_SST_FAIL_REG_PARITY
#define PMIC_RAA271084_SST_FAIL_RAIL_PG                        PMIC_RAA27108X_SST_FAIL_RAIL_PG

/** Driver state derived from the sequencer and FuSa states. */
typedef pmic_raa27108x_state_t pmic_raa271084_state_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_STATE_UNKNOWN                           PMIC_RAA27108X_STATE_UNKNOWN
#define PMIC_RAA271084_STATE_PMIC_OFF                          PMIC_RAA27108X_STATE_PMIC_OFF
#define PMIC_RAA271084_STATE_INIT                              PMIC_RAA27108X_STATE_INIT
#define PMIC_RAA271084_STATE_ACTIVE                            PMIC_RAA27108X_STATE_ACTIVE
#define PMIC_RAA271084_STATE_DEEPSTOP                          PMIC_RAA27108X_STATE_DEEPSTOP
#define PMIC_RAA271084_STATE_PSTBY                             PMIC_RAA27108X_STATE_PSTBY
#define PMIC_RAA271084_STATE_EOT                               PMIC_RAA27108X_STATE_EOT
#define PMIC_RAA271084_STATE_FAULTED                           PMIC_RAA27108X_STATE_FAULTED

/** SST run state. */
typedef pmic_raa27108x_sst_run_state_t pmic_raa271084_sst_run_state_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SST_RUN_STATE_STOPPED                   PMIC_RAA27108X_SST_RUN_STATE_STOPPED
#define PMIC_RAA271084_SST_RUN_STATE_RUNNING                   PMIC_RAA27108X_SST_RUN_STATE_RUNNING

/** LDO0 state during PMIC shutdown. */
typedef pmic_raa27108x_off_mode_t pmic_raa271084_off_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_OFF_MODE_LDO0_REMAINS_ON                PMIC_RAA27108X_OFF_MODE_LDO0_REMAINS_ON
#define PMIC_RAA271084_OFF_MODE_LDO0_OFF                       PMIC_RAA27108X_OFF_MODE_LDO0_OFF

/** Output rail identifiers supported by the RAA271084 PMIC. */
typedef pmic_raa27108x_output_t pmic_raa271084_output_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_OUTPUT_LDO0                             PMIC_RAA27108X_OUTPUT_LDO0
#define PMIC_RAA271084_OUTPUT_LDO1                             PMIC_RAA27108X_OUTPUT_LDO1
#define PMIC_RAA271084_OUTPUT_LDO2                             PMIC_RAA27108X_OUTPUT_LDO2
#define PMIC_RAA271084_OUTPUT_LDO3                             PMIC_RAA27108X_OUTPUT_LDO3
#define PMIC_RAA271084_OUTPUT_LDO4                             PMIC_RAA27108X_OUTPUT_LDO4
#define PMIC_RAA271084_OUTPUT_DCDC1                            PMIC_RAA27108X_OUTPUT_DCDC1
#define PMIC_RAA271084_OUTPUT_DCDC2                            PMIC_RAA27108X_OUTPUT_DCDC2

/** Configured output voltage for LDO1-4 when operating in LDO mode. */
typedef pmic_raa27108x_vout_t pmic_raa271084_vout_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VOUT_3V3                                PMIC_RAA27108X_VOUT_3V3
#define PMIC_RAA271084_VOUT_5V0                                PMIC_RAA27108X_VOUT_5V0
#define PMIC_RAA271084_VOUT_NONE                               PMIC_RAA27108X_VOUT_NONE

/** Operating mode for LDO3 and LDO4. */
typedef pmic_raa27108x_vout_mode_t pmic_raa271084_vout_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VOUT_MODE_TRACKER                       PMIC_RAA27108X_VOUT_MODE_TRACKER
#define PMIC_RAA271084_VOUT_MODE_LDO                           PMIC_RAA27108X_VOUT_MODE_LDO

/** Voltage warning threshold. */
typedef pmic_raa27108x_warn_thresh_t pmic_raa271084_warn_thresh_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WARN_THRESH_4                           PMIC_RAA27108X_WARN_THRESH_4
#define PMIC_RAA271084_WARN_THRESH_6                           PMIC_RAA27108X_WARN_THRESH_6
#define PMIC_RAA271084_WARN_THRESH_8                           PMIC_RAA27108X_WARN_THRESH_8
#define PMIC_RAA271084_WARN_THRESH_12                          PMIC_RAA27108X_WARN_THRESH_12

/** Severe voltage threshold. */
typedef pmic_raa27108x_sev_thresh_t pmic_raa271084_sev_thresh_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_SEV_THRESH_8                            PMIC_RAA27108X_SEV_THRESH_8
#define PMIC_RAA271084_SEV_THRESH_10                           PMIC_RAA27108X_SEV_THRESH_10
#define PMIC_RAA271084_SEV_THRESH_14                           PMIC_RAA27108X_SEV_THRESH_14

/** DCDC spread spectrum algorithm. */
typedef pmic_raa27108x_algorithm_t pmic_raa271084_algorithm_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_ALGORITHM_SPREAD_SPECTRUM_DIS           PMIC_RAA27108X_ALGORITHM_SPREAD_SPECTRUM_DIS
#define PMIC_RAA271084_ALGORITHM_TWO_SLOPE_MODULATION          PMIC_RAA27108X_ALGORITHM_TWO_SLOPE_MODULATION
#define PMIC_RAA271084_ALGORITHM_RANDOM_DWELL_1_8_CYC          PMIC_RAA27108X_ALGORITHM_RANDOM_DWELL_1_8_CYC
#define PMIC_RAA271084_ALGORITHM_RANDOM_DWELL_4_32_CYC         PMIC_RAA27108X_ALGORITHM_RANDOM_DWELL_4_32_CYC
#define PMIC_RAA271084_ALGORITHM_TRIANGULAR_MODULATION         PMIC_RAA27108X_ALGORITHM_TRIANGULAR_MODULATION
#define PMIC_RAA271084_ALGORITHM_FIXED_DWELL_4_CYC             PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_4_CYC
#define PMIC_RAA271084_ALGORITHM_FIXED_DWELL_8_CYC             PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_8_CYC
#define PMIC_RAA271084_ALGORITHM_FIXED_DWELL_24_CYC            PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_24_CYC

/** AMUX signal selection. Values match AMUX_SEL.AMUX_SEL. */
typedef pmic_raa27108x_amux_sel_t pmic_raa271084_amux_sel_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_AMUX_SEL_DISABLED                       PMIC_RAA27108X_AMUX_SEL_DISABLED
#define PMIC_RAA271084_AMUX_SEL_VCC_REG_DIV4                   PMIC_RAA27108X_AMUX_SEL_VCC_REG_DIV4
#define PMIC_RAA271084_AMUX_SEL_VCC_SAFE_DIV4                  PMIC_RAA27108X_AMUX_SEL_VCC_SAFE_DIV4
#define PMIC_RAA271084_AMUX_SEL_VREF_REG                       PMIC_RAA27108X_AMUX_SEL_VREF_REG
#define PMIC_RAA271084_AMUX_SEL_VREF_SAFE                      PMIC_RAA27108X_AMUX_SEL_VREF_SAFE
#define PMIC_RAA271084_AMUX_SEL_GND                            PMIC_RAA27108X_AMUX_SEL_GND
#define PMIC_RAA271084_AMUX_SEL_VDDIO_DIV4                     PMIC_RAA27108X_AMUX_SEL_VDDIO_DIV4
#define PMIC_RAA271084_AMUX_SEL_TEMP_SENSOR                    PMIC_RAA27108X_AMUX_SEL_TEMP_SENSOR
#define PMIC_RAA271084_AMUX_SEL_VBAT_DIV40                     PMIC_RAA27108X_AMUX_SEL_VBAT_DIV40
#define PMIC_RAA271084_AMUX_SEL_DCDC1_FB_DIV5                  PMIC_RAA27108X_AMUX_SEL_DCDC1_FB_DIV5
#define PMIC_RAA271084_AMUX_SEL_DCDC2_FB                       PMIC_RAA27108X_AMUX_SEL_DCDC2_FB
#define PMIC_RAA271084_AMUX_SEL_LDO1_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO1_VOUT_DIV4
#define PMIC_RAA271084_AMUX_SEL_LDO2_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO2_VOUT_DIV4
#define PMIC_RAA271084_AMUX_SEL_LDO3_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO3_VOUT_DIV4
#define PMIC_RAA271084_AMUX_SEL_LDO4_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO4_VOUT_DIV4
#define PMIC_RAA271084_AMUX_SEL_VTR34_DIV4                     PMIC_RAA27108X_AMUX_SEL_VTR34_DIV4
#define PMIC_RAA271084_AMUX_SEL_EOT_CLOCK_32768HZ              PMIC_RAA27108X_AMUX_SEL_EOT_CLOCK_32768HZ
#define PMIC_RAA271084_AMUX_SEL_SYSTEM_CLOCK_DIV64             PMIC_RAA27108X_AMUX_SEL_SYSTEM_CLOCK_DIV64

/** AMUX output drive. Open-drain applies to digital outputs only. */
typedef pmic_raa27108x_amux_drive_t pmic_raa271084_amux_drive_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_AMUX_DRIVE_PUSH_PULL                    PMIC_RAA27108X_AMUX_DRIVE_PUSH_PULL
#define PMIC_RAA271084_AMUX_DRIVE_OPEN_DRAIN                   PMIC_RAA27108X_AMUX_DRIVE_OPEN_DRAIN

/** Offset correction source for pmic_offset_t::type (amuxGet). */
typedef pmic_raa27108x_offset_type_t pmic_raa271084_offset_type_t;   /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_OFFSET_TYPE_AMUX_BUFFER                 PMIC_RAA27108X_OFFSET_TYPE_AMUX_BUFFER

/** WDENB output source. */
typedef pmic_raa27108x_wdenb_source_t pmic_raa271084_wdenb_source_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WDENB_SOURCE_POWER_GOOD                 PMIC_RAA27108X_WDENB_SOURCE_POWER_GOOD
#define PMIC_RAA271084_WDENB_SOURCE_DATA                       PMIC_RAA27108X_WDENB_SOURCE_DATA

/** WDENB output drive. */
typedef pmic_raa27108x_wdenb_drive_t pmic_raa271084_wdenb_drive_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WDENB_DRIVE_PUSH_PULL                   PMIC_RAA27108X_WDENB_DRIVE_PUSH_PULL
#define PMIC_RAA271084_WDENB_DRIVE_OPEN_DRAIN                  PMIC_RAA27108X_WDENB_DRIVE_OPEN_DRAIN

/** Pin direction. */
typedef pmic_raa27108x_pin_cfg_dir_t pmic_raa271084_pin_cfg_dir_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_PIN_CFG_DIR_INPUT                       PMIC_RAA27108X_PIN_CFG_DIR_INPUT
#define PMIC_RAA271084_PIN_CFG_DIR_OUTPUT                      PMIC_RAA27108X_PIN_CFG_DIR_OUTPUT

/** Pin mode config. */
typedef pmic_raa27108x_pin_cfg_mode_t pmic_raa271084_pin_cfg_mode_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_PIN_CFG_MODE_MISSION                    PMIC_RAA27108X_PIN_CFG_MODE_MISSION
#define PMIC_RAA271084_PIN_CFG_MODE_TEST                       PMIC_RAA27108X_PIN_CFG_MODE_TEST

/** WAKE pin control. */
typedef pmic_raa27108x_wake_pin_use_t pmic_raa271084_wake_pin_use_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_WAKE_PIN_USE_WAKE1                      PMIC_RAA27108X_WAKE_PIN_USE_WAKE1
#define PMIC_RAA271084_WAKE_PIN_USE_BOTH                       PMIC_RAA27108X_WAKE_PIN_USE_BOTH

/** VDDIO external supply source selection. */
typedef pmic_raa27108x_vddio_external_source_t pmic_raa271084_vddio_external_source_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_VDDIO_EXTERNAL_SOURCE_ALWAYS_POWERED    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_ALWAYS_POWERED
#define PMIC_RAA271084_VDDIO_EXTERNAL_SOURCE_LDO1              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO1
#define PMIC_RAA271084_VDDIO_EXTERNAL_SOURCE_LDO2              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO2
#define PMIC_RAA271084_VDDIO_EXTERNAL_SOURCE_LDO3              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO3
#define PMIC_RAA271084_VDDIO_EXTERNAL_SOURCE_LDO4              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO4
#define PMIC_RAA271084_VDDIO_EXTERNAL_SOURCE_DCDC2             PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_DCDC2

/** Output pull-down request flags. */
typedef pmic_raa27108x_pull_down_flag_t pmic_raa271084_pull_down_flag_t; /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271084_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN        PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN
#define PMIC_RAA271084_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS       PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS
#define PMIC_RAA271084_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN        PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN
#define PMIC_RAA271084_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS       PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN
#define PMIC_RAA271084_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS

/** Protocol resources used by the RAA271084 driver. */
typedef pmic_raa27108x_protocol_t pmic_raa271084_protocol_t;                                 /* PRQA S 1535 # Advisory R-2.3 */

/** AMUX pin configuration. */
typedef pmic_raa27108x_amux_pin_config_t pmic_raa271084_amux_pin_config_t;                   /* PRQA S 1535 # Advisory R-2.3 */

/** Test-mode configuration for INTB, RSTB, and SSPB. */
typedef pmic_raa27108x_test_pin_config_t pmic_raa271084_test_pin_config_t;                   /* PRQA S 1535 # Advisory R-2.3 */

/** Pull-down request mapping for one regulator output. */
typedef pmic_raa27108x_pull_down_map_entry_t pmic_raa271084_pull_down_map_entry_t;           /* PRQA S 1535 # Advisory R-2.3 */

/** WDENB pin configuration. */
typedef pmic_raa27108x_wdenb_pin_config_t pmic_raa271084_wdenb_pin_config_t;                 /* PRQA S 1535 # Advisory R-2.3 */

/** Voltage monitor thresholds for one output. */
typedef pmic_raa27108x_vout_thresh_info_t pmic_raa271084_vout_thresh_info_t;                 /* PRQA S 1535 # Advisory R-2.3 */

/** Voltage and monitor thresholds for one output. */
typedef pmic_raa27108x_output_config_voltage_t pmic_raa271084_output_config_voltage_t;       /* PRQA S 1535 # Advisory R-2.3 */

/** Power monitor configuration. */
typedef pmic_raa27108x_power_cfg_t pmic_raa271084_power_cfg_t;                               /* PRQA S 1535 # Advisory R-2.3 */

/** Watchdog settings generated by the configurator. */
typedef pmic_raa27108x_wdt_generated_cfg_t pmic_raa271084_wdt_generated_cfg_t;               /* PRQA S 1535 # Advisory R-2.3 */

/** COREMON settings generated by the configurator. */
typedef pmic_raa27108x_coremon_generated_cfg_t pmic_raa271084_coremon_generated_cfg_t;       /* PRQA S 1535 # Advisory R-2.3 */

/** EOT settings generated by the configurator. */
typedef pmic_raa27108x_eot_generated_cfg_t pmic_raa271084_eot_generated_cfg_t;               /* PRQA S 1535 # Advisory R-2.3 */

/** DCDC switching frequency settings generated by the configurator (SEL_DEV_MODE1). */
typedef pmic_raa27108x_dcdc_freq_generated_cfg_t pmic_raa271084_dcdc_freq_generated_cfg_t;   /* PRQA S 1535 # Advisory R-2.3 */

typedef pmic_raa27108x_errb_generated_cfg_t pmic_raa271084_errb_generated_cfg_t;             /* PRQA S 1535 # Advisory R-2.3 */

typedef pmic_raa27108x_vmonb_generated_cfg_t pmic_raa271084_vmonb_generated_cfg_t;           /* PRQA S 1535 # Advisory R-2.3 */

typedef pmic_raa27108x_fault_resp_generated_cfg_t pmic_raa271084_fault_resp_generated_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */

typedef pmic_raa27108x_seq_slot_generated_cfg_t pmic_raa271084_seq_slot_generated_cfg_t;     /* PRQA S 1535 # Advisory R-2.3 */

/** Pin direction / mode configuration generated by the configurator. */
typedef pmic_raa27108x_pin_dir_cfg_t pmic_raa271084_pin_dir_cfg_t;                           /* PRQA S 1535 # Advisory R-2.3 */

typedef pmic_raa27108x_test_pin_layout_t pmic_raa271084_test_pin_layout_t;                   /* PRQA S 1535 # Advisory R-2.3 */

/** One raw OPT shadow register update generated by the configurator. */
typedef pmic_raa27108x_opt_shadow_reg_cfg_t pmic_raa271084_opt_shadow_reg_cfg_t;             /* PRQA S 1535 # Advisory R-2.3 */

/** OPT shadow-register configuration. */
typedef pmic_raa27108x_opt_shadow_cfg_t pmic_raa271084_opt_shadow_cfg_t;                     /* PRQA S 1535 # Advisory R-2.3 */

/** RAA271084 extended configuration. */
typedef pmic_raa27108x_extended_cfg_t pmic_raa271084_extended_cfg_t;                         /* PRQA S 1535 # Advisory R-2.3 */

/** ERRB/VMONB runtime state saved before DeepSTOP entry and restored on DeepSTOP exit (PER2 is dropped by DeepSTOP). */
typedef pmic_raa27108x_ds_snapshot_t pmic_raa271084_ds_snapshot_t;                           /* PRQA S 1535 # Advisory R-2.3 */

/** RAA271084 instance control block. */
typedef pmic_raa27108x_instance_ctrl_t pmic_raa271084_instance_ctrl_t;                       /* PRQA S 1535 # Advisory R-2.3 */

/* PRQA S 1534 -- */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/** RAA271084 PMIC device API. */
extern pmic_device_api_t const g_pmic_device_on_raa271084;

/***********************************************************************************************************************
 * Public API definitions
 **********************************************************************************************************************/

/* PRQA S 1712 ++ # Advisory R-5.1 */
fsp_err_t RM_PMIC_RAA271084_Open(pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg);
fsp_err_t RM_PMIC_RAA271084_Close(pmic_device_ctrl_t * const p_api_ctrl);
fsp_err_t RM_PMIC_RAA271084_FaultStatusGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271084_PowerGoodStatusGet(pmic_device_ctrl_t * const       p_api_ctrl,
                                               pmic_power_good_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271084_ClearFaults(pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271084_ConfigureWDT(pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_cfg);
fsp_err_t RM_PMIC_RAA271084_TriggerWWDT(pmic_device_ctrl_t * const p_api_ctrl);
fsp_err_t RM_PMIC_RAA271084_Read(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data);
fsp_err_t RM_PMIC_RAA271084_Write(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data);
fsp_err_t RM_PMIC_RAA271084_SpreadSpectrumSet(pmic_device_ctrl_t * const p_api_ctrl,
                                              pmic_algorithm_t const     spread_spectrum_mode);
fsp_err_t RM_PMIC_RAA271084_OutputPullDownSet(pmic_device_ctrl_t * const        p_api_ctrl,
                                              pmic_output_pull_down_cfg_t const p_config);
fsp_err_t RM_PMIC_RAA271084_StateSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config);
fsp_err_t RM_PMIC_RAA271084_StateGet(pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state);
fsp_err_t RM_PMIC_RAA271084_PinConfig(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg);
fsp_err_t RM_PMIC_RAA271084_PinStatusGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271084_AMUXGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux);
fsp_err_t RM_PMIC_RAA271084_OutputVoltageSet(pmic_device_ctrl_t * const              p_api_ctrl,
                                             pmic_output_voltage_cfg_t const * const p_cfg);
fsp_err_t RM_PMIC_RAA271084_OutputVoltageGet(pmic_device_ctrl_t * const        p_api_ctrl,
                                             pmic_output_voltage_cfg_t * const p_cfg);
fsp_err_t RM_PMIC_RAA271084_ThresholdSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_cfg);

/* PRQA S 1712 -- */

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_RAA271084)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_RAA271084_H */
