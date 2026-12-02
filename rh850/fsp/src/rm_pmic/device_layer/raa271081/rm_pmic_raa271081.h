/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_RAA271081_H
#define RM_PMIC_RAA271081_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_RAA271081 RAA271081 PMIC Device
 * @ingroup RM_PMIC_SUPPORTED_DEVICES
 *
 * @brief PMIC device implementation for RAA271081.
 *
 * @note RAA271081 shares the RAA27108x configuration layout. Open selects its runtime identity without modifying
 *       generated configuration.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_pmic_raa27108x.h"

FSP_HEADER

/** Encode an AMUX selection and output drive into pmic_pin_config_t::value. */
#define PMIC_RAA271081_AMUX_VALUE               PMIC_RAA27108X_AMUX_VALUE            /* PRQA S 1534 # Advisory R-2.5 */

/** Encode test enable and test data into pmic_pin_config_t::value. */
#define PMIC_RAA271081_TEST_PIN_VALUE           PMIC_RAA27108X_TEST_PIN_VALUE        /* PRQA S 1534 # Advisory R-2.5 */

/** Encode WDENB source, data, and output drive into pmic_pin_config_t::value. */
#define PMIC_RAA271081_WDENB_VALUE              PMIC_RAA27108X_WDENB_VALUE           /* PRQA S 1534 # Advisory R-2.5 */

/** Number of supported output rails */
#define PMIC_RAA271081_OUTPUT_MAX               PMIC_RAA27108X_OUTPUT_MAX            /* PRQA S 1534 # Advisory R-2.5 */

/** Power-good rail masks for pmic_power_good_status_t::rail_mask. */
#define PMIC_RAA271081_POWER_GOOD_DCDC1         (0x01UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_DCDC2         (0x02UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_LDO1          (0x04UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_LDO2          (0x08UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_LDO3          (0x10UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_LDO4          (0x20UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_LDO0          (0x40UL)                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_POWER_GOOD_ALL           (0x7FUL)                             /* PRQA S 1534 # Advisory R-2.5 */

#define PMIC_RAA271081_PIN_VALUE_HIGH           PMIC_RAA27108X_PIN_VALUE_HIGH        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_PIN_VALUE_LOW            PMIC_RAA27108X_PIN_VALUE_LOW         /* PRQA S 1534 # Advisory R-2.5 */

/** Number of OPT_* shadow register entries backed up by the driver. */
#define PMIC_RAA271081_OPT_SHADOW_BACKUP_MAX    PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** RAA271081 safety variant. */
typedef pmic_raa27108x_device_variant_t pmic_raa271081_device_variant_t;                                                                              /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VARIANT_ASIL_D                          PMIC_RAA27108X_VARIANT_ASIL_D                                                          ///< ASIL-D device.

/** Watchdog refresh mode. */
typedef pmic_raa27108x_wdt_kick_mode_t pmic_raa271081_wdt_kick_mode_t;                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WDT_KICK_BASIC                          PMIC_RAA27108X_WDT_KICK_BASIC /* PRQA S 1534 # Advisory R-2.5 */                       ///< Basic windowed refresh.
#define PMIC_RAA271081_WDT_KICK_4QA                            PMIC_RAA27108X_WDT_KICK_4QA /* PRQA S 1534 # Advisory R-2.5 */                         ///< Four-question challenge-response.
#define PMIC_RAA271081_WDT_KICK_16QA                           PMIC_RAA27108X_WDT_KICK_16QA /* PRQA S 1534 # Advisory R-2.5 */                        ///< Sixteen-question challenge-response.

/** Watchdog counter tick period. */
typedef pmic_raa27108x_wdt_tick_t pmic_raa271081_wdt_tick_t;                                                                                          /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WDT_TICK_10_US                          PMIC_RAA27108X_WDT_TICK_10_US /* PRQA S 1534 # Advisory R-2.5 */                       ///< 10 us tick.
#define PMIC_RAA271081_WDT_TICK_100_US                         PMIC_RAA27108X_WDT_TICK_100_US /* PRQA S 1534 # Advisory R-2.5 */                      ///< 100 us tick.
#define PMIC_RAA271081_WDT_TICK_1_MS                           PMIC_RAA27108X_WDT_TICK_1_MS /* PRQA S 1534 # Advisory R-2.5 */                        ///< 1 ms tick.
#define PMIC_RAA271081_WDT_TICK_10_MS                          PMIC_RAA27108X_WDT_TICK_10_MS /* PRQA S 1534 # Advisory R-2.5 */                       ///< 10 ms tick.
#define PMIC_RAA271081_WDT_TICK_100_MS                         PMIC_RAA27108X_WDT_TICK_100_MS /* PRQA S 1534 # Advisory R-2.5 */                      ///< 100 ms tick.
#define PMIC_RAA271081_WDT_TICK_1_S                            PMIC_RAA27108X_WDT_TICK_1_S /* PRQA S 1534 # Advisory R-2.5 */                         ///< 1 s tick.

/** Watchdog LFSR update mode. */
typedef pmic_raa27108x_wdt_lfsr_mode_cfg_t pmic_raa271081_wdt_lfsr_mode_cfg_t;                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WDT_LFSR_RANDOM                         PMIC_RAA27108X_WDT_LFSR_RANDOM /* PRQA S 1534 # Advisory R-2.5 */                      ///< Pseudo-random questions.
#define PMIC_RAA271081_WDT_LFSR_INCREMENTING                   PMIC_RAA27108X_WDT_LFSR_INCREMENTING /* PRQA S 1534 # Advisory R-2.5 */                ///< Sequential questions.

/** Output pull-down state. */
typedef pmic_raa27108x_output_pulldown_t pmic_raa271081_output_pulldown_t;                                                                            /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_OUTPUT_PULLDOWN_DISABLE                 PMIC_RAA27108X_OUTPUT_PULLDOWN_DISABLE /* PRQA S 1534 # Advisory R-2.5 */              ///< Pull-down disabled.
#define PMIC_RAA271081_OUTPUT_PULLDOWN_ENABLE                  PMIC_RAA27108X_OUTPUT_PULLDOWN_ENABLE /* PRQA S 1534 # Advisory R-2.5 */               ///< Pull-down enabled.

/** Power-good output state. */
typedef pmic_raa27108x_pg_t pmic_raa271081_pg_t;                                                                                                      /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_PG_DISABLE                              PMIC_RAA27108X_PG_DISABLE /* PRQA S 1534 # Advisory R-2.5 */                           ///< Power-good output disabled.
#define PMIC_RAA271081_PG_ENABLE                               PMIC_RAA27108X_PG_ENABLE /* PRQA S 1534 # Advisory R-2.5 */                            ///< Power-good output enabled.

/** VMONB monitor state. */
typedef pmic_raa27108x_vmonb_enable_t pmic_raa271081_vmonb_enable_t;                                                                                  /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VMONB_DISABLE                           PMIC_RAA27108X_VMONB_DISABLE /* PRQA S 1534 # Advisory R-2.5 */                        ///< VMONB monitoring disabled.
#define PMIC_RAA271081_VMONB_ENABLE                            PMIC_RAA27108X_VMONB_ENABLE /* PRQA S 1534 # Advisory R-2.5 */                         ///< VMONB monitoring enabled.

/** VMONB monitoring period. */
typedef pmic_raa27108x_vmonb_timer_t pmic_raa271081_vmonb_timer_t;                                                                                    /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VMONB_TIMER_IGNORED                     PMIC_RAA27108X_VMONB_TIMER_IGNORED /* PRQA S 1534 # Advisory R-2.5 */                  ///< VMONB input ignored.
#define PMIC_RAA271081_VMONB_TIMER_227_NS                      PMIC_RAA27108X_VMONB_TIMER_227_NS /* PRQA S 1534 # Advisory R-2.5 */                   ///< 227 ns.
#define PMIC_RAA271081_VMONB_TIMER_455_NS                      PMIC_RAA27108X_VMONB_TIMER_455_NS /* PRQA S 1534 # Advisory R-2.5 */                   ///< 455 ns.
#define PMIC_RAA271081_VMONB_TIMER_909_NS                      PMIC_RAA27108X_VMONB_TIMER_909_NS /* PRQA S 1534 # Advisory R-2.5 */                   ///< 909 ns.
#define PMIC_RAA271081_VMONB_TIMER_1_818_US                    PMIC_RAA27108X_VMONB_TIMER_1_818_US /* PRQA S 1534 # Advisory R-2.5 */                 ///< 1.818 us.
#define PMIC_RAA271081_VMONB_TIMER_3_636_US                    PMIC_RAA27108X_VMONB_TIMER_3_636_US /* PRQA S 1534 # Advisory R-2.5 */                 ///< 3.636 us.
#define PMIC_RAA271081_VMONB_TIMER_7_273_US                    PMIC_RAA27108X_VMONB_TIMER_7_273_US /* PRQA S 1534 # Advisory R-2.5 */                 ///< 7.273 us.
#define PMIC_RAA271081_VMONB_TIMER_14_454_US                   PMIC_RAA27108X_VMONB_TIMER_14_454_US /* PRQA S 1534 # Advisory R-2.5 */                ///< 14.454 us.
#define PMIC_RAA271081_VMONB_TIMER_29_091_US                   PMIC_RAA27108X_VMONB_TIMER_29_091_US /* PRQA S 1534 # Advisory R-2.5 */                ///< 29.091 us.
#define PMIC_RAA271081_VMONB_TIMER_58_182_US                   PMIC_RAA27108X_VMONB_TIMER_58_182_US /* PRQA S 1534 # Advisory R-2.5 */                ///< 58.182 us.
#define PMIC_RAA271081_VMONB_TIMER_116_364_US                  PMIC_RAA27108X_VMONB_TIMER_116_364_US /* PRQA S 1534 # Advisory R-2.5 */               ///< 116.364 us.
#define PMIC_RAA271081_VMONB_TIMER_232_7_US                    PMIC_RAA27108X_VMONB_TIMER_232_7_US /* PRQA S 1534 # Advisory R-2.5 */                 ///< 232.7 us.
#define PMIC_RAA271081_VMONB_TIMER_465_5_US                    PMIC_RAA27108X_VMONB_TIMER_465_5_US /* PRQA S 1534 # Advisory R-2.5 */                 ///< 465.5 us.
#define PMIC_RAA271081_VMONB_TIMER_930_9_US                    PMIC_RAA27108X_VMONB_TIMER_930_9_US /* PRQA S 1534 # Advisory R-2.5 */                 ///< 930.9 us.
#define PMIC_RAA271081_VMONB_TIMER_1_8629_MS                   PMIC_RAA27108X_VMONB_TIMER_1_8629_MS /* PRQA S 1534 # Advisory R-2.5 */                ///< 1.8629 ms.
#define PMIC_RAA271081_VMONB_TIMER_3_724_MS                    PMIC_RAA27108X_VMONB_TIMER_3_724_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 3.724 ms.
#define PMIC_RAA271081_VMONB_TIMER_7_45_MS                     PMIC_RAA27108X_VMONB_TIMER_7_45_MS /* PRQA S 1534 # Advisory R-2.5 */                  ///< 7.45 ms.
#define PMIC_RAA271081_VMONB_TIMER_14_89_MS                    PMIC_RAA27108X_VMONB_TIMER_14_89_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 14.89 ms.
#define PMIC_RAA271081_VMONB_TIMER_29_79_MS                    PMIC_RAA27108X_VMONB_TIMER_29_79_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 29.79 ms.
#define PMIC_RAA271081_VMONB_TIMER_59_58_MS                    PMIC_RAA27108X_VMONB_TIMER_59_58_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 59.58 ms.
#define PMIC_RAA271081_VMONB_TIMER_119_2_MS                    PMIC_RAA27108X_VMONB_TIMER_119_2_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 119.2 ms.
#define PMIC_RAA271081_VMONB_TIMER_238_3_MS                    PMIC_RAA27108X_VMONB_TIMER_238_3_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 238.3 ms.
#define PMIC_RAA271081_VMONB_TIMER_476_6_MS                    PMIC_RAA27108X_VMONB_TIMER_476_6_MS /* PRQA S 1534 # Advisory R-2.5 */                 ///< 476.6 ms.

/** COREMON monitor state. */
typedef pmic_raa27108x_coremon_enable_t pmic_raa271081_coremon_enable_t;                                                                              /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_COREMON_DISABLE                         PMIC_RAA27108X_COREMON_DISABLE /* PRQA S 1534 # Advisory R-2.5 */                      ///< COREMON disabled.
#define PMIC_RAA271081_COREMON_ENABLE                          PMIC_RAA27108X_COREMON_ENABLE /* PRQA S 1534 # Advisory R-2.5 */                       ///< COREMON enabled.

/** COREMON over-voltage warning threshold. */
typedef pmic_raa27108x_coremon_ov_warn_t pmic_raa271081_coremon_ov_warn_t;                                                                            /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_OV_WARN_4                               PMIC_RAA27108X_OV_WARN_4 /* PRQA S 1534 # Advisory R-2.5 */                            ///< 4 percent.
#define PMIC_RAA271081_OV_WARN_8                               PMIC_RAA27108X_OV_WARN_8 /* PRQA S 1534 # Advisory R-2.5 */                            ///< 8 percent.
#define PMIC_RAA271081_OV_WARN_12                              PMIC_RAA27108X_OV_WARN_12 /* PRQA S 1534 # Advisory R-2.5 */                           ///< 12 percent.

/** COREMON under-voltage warning threshold. */
typedef pmic_raa27108x_coremon_uv_warn_t pmic_raa271081_coremon_uv_warn_t;                                                                            /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_UV_WARN_M4                              PMIC_RAA27108X_UV_WARN_M4 /* PRQA S 1534 # Advisory R-2.5 */                           ///< -4 percent.
#define PMIC_RAA271081_UV_WARN_M8                              PMIC_RAA27108X_UV_WARN_M8 /* PRQA S 1534 # Advisory R-2.5 */                           ///< -8 percent.
#define PMIC_RAA271081_UV_WARN_M12                             PMIC_RAA27108X_UV_WARN_M12 /* PRQA S 1534 # Advisory R-2.5 */                          ///< -12 percent.

/** COREMON severe over-voltage threshold. */
typedef pmic_raa27108x_coremon_ov_severe_t pmic_raa271081_coremon_ov_severe_t;                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_OV_SEV_10                               PMIC_RAA27108X_OV_SEV_10 /* PRQA S 1534 # Advisory R-2.5 */                            ///< 10 percent.
#define PMIC_RAA271081_OV_SEV_14                               PMIC_RAA27108X_OV_SEV_14 /* PRQA S 1534 # Advisory R-2.5 */                            ///< 14 percent.

/** COREMON severe under-voltage threshold. */
typedef pmic_raa27108x_coremon_uv_severe_t pmic_raa271081_coremon_uv_severe_t;                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_UV_SEV_M10                              PMIC_RAA27108X_UV_SEV_M10 /* PRQA S 1534 # Advisory R-2.5 */                           ///< -10 percent.
#define PMIC_RAA271081_UV_SEV_M14                              PMIC_RAA27108X_UV_SEV_M14 /* PRQA S 1534 # Advisory R-2.5 */                           ///< -14 percent.

/** DCDC switching frequency encodings.
 * RAA271081 runs at a fixed frequency, so Open rejects an enabled DCDC frequency configuration. */
typedef pmic_raa27108x_dcdc_freq_t pmic_raa271081_dcdc_freq_t;                                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_DCDC_FREQ_440KHZ                        PMIC_RAA27108X_DCDC_FREQ_440KHZ /* PRQA S 1534 # Advisory R-2.5 */                     ///< 440 kHz.
#define PMIC_RAA271081_DCDC_FREQ_2_2MHZ                        PMIC_RAA27108X_DCDC_FREQ_2_2MHZ /* PRQA S 1534 # Advisory R-2.5 */                     ///< 2.2 MHz.

/** Spread spectrum encodings. RAA271081 does not support runtime spread spectrum selection. */
typedef pmic_raa27108x_spread_t pmic_raa271081_spread_t;                                                                                              /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SPREAD_DISABLED                         PMIC_RAA27108X_SPREAD_DISABLED /* PRQA S 1534 # Advisory R-2.5 */                      ///< Spread spectrum disabled.
#define PMIC_RAA271081_SPREAD_TWO_SLOPE                        PMIC_RAA27108X_SPREAD_TWO_SLOPE /* PRQA S 1534 # Advisory R-2.5 */                     ///< Two-slope modulation.
#define PMIC_RAA271081_SPREAD_RANDOM_1_8                       PMIC_RAA27108X_SPREAD_RANDOM_1_8 /* PRQA S 1534 # Advisory R-2.5 */                    ///< Random dwell from 1 to 8 cycles.
#define PMIC_RAA271081_SPREAD_RANDOM_4_32                      PMIC_RAA27108X_SPREAD_RANDOM_4_32 /* PRQA S 1534 # Advisory R-2.5 */                   ///< Random dwell from 4 to 32 cycles.
#define PMIC_RAA271081_SPREAD_TRIANGULAR                       PMIC_RAA27108X_SPREAD_TRIANGULAR /* PRQA S 1534 # Advisory R-2.5 */                    ///< Triangular modulation.
#define PMIC_RAA271081_SPREAD_FIXED_4                          PMIC_RAA27108X_SPREAD_FIXED_4 /* PRQA S 1534 # Advisory R-2.5 */                       ///< Fixed dwell of 4 cycles.
#define PMIC_RAA271081_SPREAD_FIXED_8                          PMIC_RAA27108X_SPREAD_FIXED_8 /* PRQA S 1534 # Advisory R-2.5 */                       ///< Fixed dwell of 8 cycles.
#define PMIC_RAA271081_SPREAD_FIXED_24                         PMIC_RAA27108X_SPREAD_FIXED_24 /* PRQA S 1534 # Advisory R-2.5 */                      ///< Fixed dwell of 24 cycles.

/** Device reset mode. */
typedef pmic_raa27108x_reset_mode_t pmic_raa271081_reset_mode_t;                                                                                      /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_RESET_SOFT                              PMIC_RAA27108X_RESET_SOFT /* PRQA S 1534 # Advisory R-2.5 */                           ///< Software reset.
#define PMIC_RAA271081_RESET_HARD                              PMIC_RAA27108X_RESET_HARD /* PRQA S 1534 # Advisory R-2.5 */                           ///< Hardware reset.
#define PMIC_RAA271081_RESET_PMIC                              PMIC_RAA27108X_RESET_PMIC /* PRQA S 1534 # Advisory R-2.5 */                           ///< PMIC reset.

/** EOT counter rate. */
typedef pmic_raa27108x_eot_rate_t pmic_raa271081_eot_rate_t;                                                                                          /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_EOT_RATE_1HZ                            PMIC_RAA27108X_EOT_RATE_1HZ /* PRQA S 1534 # Advisory R-2.5 */                         ///< 1 Hz.
#define PMIC_RAA271081_EOT_RATE_32KHZ                          PMIC_RAA27108X_EOT_RATE_32KHZ /* PRQA S 1534 # Advisory R-2.5 */                       ///< 32.768 kHz.

/** EOT reset command. */
typedef pmic_raa27108x_eot_reset_t pmic_raa271081_eot_reset_t;                                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_EOT_RESET_NO_ACTION                     PMIC_RAA27108X_EOT_RESET_NO_ACTION /* PRQA S 1534 # Advisory R-2.5 */                  ///< No reset request.
#define PMIC_RAA271081_EOT_RESET_SET                           PMIC_RAA27108X_EOT_RESET_SET /* PRQA S 1534 # Advisory R-2.5 */                        ///< Reset EOT counter.

/** EOT counter state. */
typedef pmic_raa27108x_eot_enable_t pmic_raa271081_eot_enable_t;                                                                                      /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_EOT_DISABLE                             PMIC_RAA27108X_EOT_DISABLE /* PRQA S 1534 # Advisory R-2.5 */                          ///< EOT disabled.
#define PMIC_RAA271081_EOT_ENABLE                              PMIC_RAA27108X_EOT_ENABLE /* PRQA S 1534 # Advisory R-2.5 */                           ///< EOT enabled.

/** Action taken when the count-down timer alarm occurs. */
typedef pmic_raa27108x_eot_cd_action_t pmic_raa271081_eot_cd_action_t;                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_EOT_CD_ACTION_NONE                      PMIC_RAA27108X_EOT_CD_ACTION_NONE /* PRQA S 1534 # Advisory R-2.5 */                   ///< No state change.
#define PMIC_RAA271081_EOT_CD_ACTION_EXIT_DEEPSTOP             PMIC_RAA27108X_EOT_CD_ACTION_EXIT_DEEPSTOP /* PRQA S 1534 # Advisory R-2.5 */          ///< Exit DeepSTOP.
#define PMIC_RAA271081_EOT_CD_ACTION_EXIT_PSTBY                PMIC_RAA27108X_EOT_CD_ACTION_EXIT_PSTBY /* PRQA S 1534 # Advisory R-2.5 */             ///< Exit PSTBY.
#define PMIC_RAA271081_EOT_CD_ACTION_EXIT_EOT_ONLY             PMIC_RAA27108X_EOT_CD_ACTION_EXIT_EOT_ONLY /* PRQA S 1534 # Advisory R-2.5 */          ///< Exit EOT_ONLY.

/** Action taken when the EOT power-down alarm occurs. */
typedef pmic_raa27108x_eot_pd_action_t pmic_raa271081_eot_pd_action_t;                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_EOT_PD_ACTION_NONE                      PMIC_RAA27108X_EOT_PD_ACTION_NONE /* PRQA S 1534 # Advisory R-2.5 */                   ///< No state change.
#define PMIC_RAA271081_EOT_PD_ACTION_ENTER_DEEPSTOP            PMIC_RAA27108X_EOT_PD_ACTION_ENTER_DEEPSTOP /* PRQA S 1534 # Advisory R-2.5 */         ///< Enter DeepSTOP.
#define PMIC_RAA271081_EOT_PD_ACTION_ENTER_PSTBY               PMIC_RAA27108X_EOT_PD_ACTION_ENTER_PSTBY /* PRQA S 1534 # Advisory R-2.5 */            ///< Enter PSTBY.
#define PMIC_RAA271081_EOT_PD_ACTION_ENTER_EOT_ONLY            PMIC_RAA27108X_EOT_PD_ACTION_ENTER_EOT_ONLY /* PRQA S 1534 # Advisory R-2.5 */         ///< Enter EOT_ONLY.

/** Action taken when the EOT wake-up alarm occurs. */
typedef pmic_raa27108x_eot_wu_action_t pmic_raa271081_eot_wu_action_t;                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_EOT_WU_ACTION_NONE                      PMIC_RAA27108X_EOT_WU_ACTION_NONE /* PRQA S 1534 # Advisory R-2.5 */                   ///< No state change.
#define PMIC_RAA271081_EOT_WU_ACTION_EXIT_DEEPSTOP             PMIC_RAA27108X_EOT_WU_ACTION_EXIT_DEEPSTOP /* PRQA S 1534 # Advisory R-2.5 */          ///< Exit DeepSTOP.
#define PMIC_RAA271081_EOT_WU_ACTION_EXIT_PSTBY                PMIC_RAA27108X_EOT_WU_ACTION_EXIT_PSTBY /* PRQA S 1534 # Advisory R-2.5 */             ///< Exit PSTBY.
#define PMIC_RAA271081_EOT_WU_ACTION_EXIT_EOT_ONLY             PMIC_RAA27108X_EOT_WU_ACTION_EXIT_EOT_ONLY /* PRQA S 1534 # Advisory R-2.5 */          ///< Exit EOT_ONLY.

/** PMIC pin override mode. */
typedef pmic_raa27108x_pin_mode_t pmic_raa271081_pin_mode_t;                                                                                          /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_PIN_MODE_TRANSPARENT                    PMIC_RAA27108X_PIN_MODE_TRANSPARENT /* PRQA S 1534 # Advisory R-2.5 */                 ///< Follow the external pin.
#define PMIC_RAA271081_PIN_MODE_HOLD                           PMIC_RAA27108X_PIN_MODE_HOLD /* PRQA S 1534 # Advisory R-2.5 */                        ///< Hold the latched level.
#define PMIC_RAA271081_PIN_MODE_INOUT_SET_TO_LOW               PMIC_RAA27108X_PIN_MODE_INOUT_SET_TO_LOW /* PRQA S 1534 # Advisory R-2.5 */            ///< Force low.
#define PMIC_RAA271081_PIN_MODE_INOUT_SET_TO_HIGH              PMIC_RAA27108X_PIN_MODE_INOUT_SET_TO_HIGH /* PRQA S 1534 # Advisory R-2.5 */           ///< Force high.

/** PMIC power sequencer state.*/
typedef pmic_raa27108x_sequencer_state_t pmic_raa271081_sequencer_state_t;                                                                            /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SEQUENCER_STATE_OFF                     PMIC_RAA27108X_SEQUENCER_STATE_OFF /* PRQA S 1534 # Advisory R-2.5 */                  ///< Waiting for WAKE.
#define PMIC_RAA271081_SEQUENCER_STATE_START_DCDC1             PMIC_RAA27108X_SEQUENCER_STATE_START_DCDC1 /* PRQA S 1534 # Advisory R-2.5 */          ///< VCC is powered and DCDC1 is in its startup phase
#define PMIC_RAA271081_SEQUENCER_STATE_EOT_ONLY                PMIC_RAA27108X_SEQUENCER_STATE_EOT_ONLY /* PRQA S 1534 # Advisory R-2.5 */             ///< PMIC is in EOT_ONLY (End-Of-Test only) state
#define PMIC_RAA271081_SEQUENCER_STATE_POWER_UP                PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP /* PRQA S 1534 # Advisory R-2.5 */             ///< DCDC2 and LDO1..LDO4 are in their startup phase
#define PMIC_RAA271081_SEQUENCER_STATE_REGS_UP                 PMIC_RAA27108X_SEQUENCER_STATE_REGS_UP /* PRQA S 1534 # Advisory R-2.5 */              ///< All regulators are up and running (ACTIVE)
#define PMIC_RAA271081_SEQUENCER_STATE_POWER_DN                PMIC_RAA27108X_SEQUENCER_STATE_POWER_DN /* PRQA S 1534 # Advisory R-2.5 */             ///< All regulators are being shut down in sequence
#define PMIC_RAA271081_SEQUENCER_STATE_DEEP_STOP               PMIC_RAA27108X_SEQUENCER_STATE_DEEP_STOP /* PRQA S 1534 # Advisory R-2.5 */            ///< PMIC is in DeepSTOP state
#define PMIC_RAA271081_SEQUENCER_STATE_PSTBY_DN                PMIC_RAA27108X_SEQUENCER_STATE_PSTBY_DN /* PRQA S 1534 # Advisory R-2.5 */             ///< Shutting down rails except DCDC1.
#define PMIC_RAA271081_SEQUENCER_STATE_PSTBY                   PMIC_RAA27108X_SEQUENCER_STATE_PSTBY /* PRQA S 1534 # Advisory R-2.5 */                ///< PMIC is in PSTBY (power standby) state
#define PMIC_RAA271081_SEQUENCER_STATE_FAULT_REG               PMIC_RAA27108X_SEQUENCER_STATE_FAULT_REG /* PRQA S 1534 # Advisory R-2.5 */            ///< Waiting before fault restart.
#define PMIC_RAA271081_SEQUENCER_STATE_FAULTED                 PMIC_RAA27108X_SEQUENCER_STATE_FAULTED /* PRQA S 1534 # Advisory R-2.5 */              ///< Faulted latch-off state (Case 2 fault response)
#define PMIC_RAA271081_SEQUENCER_STATE_FAULTED_OFF             PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_OFF /* PRQA S 1534 # Advisory R-2.5 */          ///< Ready to restart from a faulted condition
#define PMIC_RAA271081_SEQUENCER_STATE_POWER_UP_FROM_DS_0      PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_0 /* PRQA S 1534 # Advisory R-2.5 */   ///< Loading DeepSTOP exit timing.
#define PMIC_RAA271081_SEQUENCER_STATE_POWER_UP_FROM_DS_1      PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_1 /* PRQA S 1534 # Advisory R-2.5 */   ///< Rails wake up from DeepSTOP in sequence
#define PMIC_RAA271081_SEQUENCER_STATE_FAULTED_DN              PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_DN /* PRQA S 1534 # Advisory R-2.5 */           ///< Rails are being shut down in sequence after a fault

/** FuSa monitor state. Values match FUSA_STATE.FUSA_STATE. */
typedef pmic_raa27108x_fusa_state_t pmic_raa271081_fusa_state_t;                                                                                      /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_FUSA_STATE_OFF                          PMIC_RAA27108X_FUSA_STATE_OFF /* PRQA S 1534 # Advisory R-2.5 */                       ///< FuSa monitors are off
#define PMIC_RAA271081_FUSA_STATE_STARTUP_MON                  PMIC_RAA27108X_FUSA_STATE_STARTUP_MON /* PRQA S 1534 # Advisory R-2.5 */               ///< FuSa monitors are starting up
#define PMIC_RAA271081_FUSA_STATE_SYSTEM_SELF_TEST             PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST /* PRQA S 1534 # Advisory R-2.5 */          ///< PMIC is in System Self-Test state
#define PMIC_RAA271081_FUSA_STATE_VMON_DETECT                  PMIC_RAA27108X_FUSA_STATE_VMON_DETECT /* PRQA S 1534 # Advisory R-2.5 */               ///< PMIC is in VMON detect state
#define PMIC_RAA271081_FUSA_STATE_ACTIVE                       PMIC_RAA27108X_FUSA_STATE_ACTIVE /* PRQA S 1534 # Advisory R-2.5 */                    ///< PMIC is in ACTIVE state (monitors fully operational)
#define PMIC_RAA271081_FUSA_STATE_DEEPSTOP                     PMIC_RAA27108X_FUSA_STATE_DEEPSTOP /* PRQA S 1534 # Advisory R-2.5 */                  ///< PMIC is in DeepSTOP state

/** VMONB wait control for RSTB release. */
typedef pmic_raa27108x_vmonb_rstb_ctrl_t pmic_raa271081_vmonb_rstb_ctrl_t;                                                                            /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VMONB_RSTB_CTRL_NOT_WAIT                PMIC_RAA27108X_VMONB_RSTB_CTRL_NOT_WAIT /* PRQA S 1534 # Advisory R-2.5 */             ///< Do not wait for VMONB/RSTB assertion
#define PMIC_RAA271081_VMONB_RSTB_CTRL_WAIT                    PMIC_RAA27108X_VMONB_RSTB_CTRL_WAIT /* PRQA S 1534 # Advisory R-2.5 */                 ///< Wait for VMONB/RSTB assertion before proceeding

/** ERRB monitoring period source. */
typedef pmic_raa27108x_errb_used_per_t pmic_raa271081_errb_used_per_t;                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_ERRB_USED_PER1                          PMIC_RAA27108X_ERRB_USED_PER1 /* PRQA S 1534 # Advisory R-2.5 */                       ///< ERRB uses monitoring period 1
#define PMIC_RAA271081_ERRB_USED_PER2                          PMIC_RAA27108X_ERRB_USED_PER2 /* PRQA S 1534 # Advisory R-2.5 */                       ///< ERRB uses monitoring period 2

/** ERRB detection mode. */
typedef pmic_raa27108x_errb_mode_t pmic_raa271081_errb_mode_t;                                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_ERRB_MODE_LEVEL                         PMIC_RAA27108X_ERRB_MODE_LEVEL /* PRQA S 1534 # Advisory R-2.5 */                      ///< ERRB is interpreted as a static level
#define PMIC_RAA271081_ERRB_MODE_EDGES                         PMIC_RAA27108X_ERRB_MODE_EDGES /* PRQA S 1534 # Advisory R-2.5 */                      ///< ERRB is interpreted as edges (transitions)

/** ERRB input monitoring period. */
typedef pmic_raa27108x_mon_per_t pmic_raa271081_mon_per_t;                                                                                            /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_MON_PER_INPUT_IGNORED                   PMIC_RAA27108X_MON_PER_INPUT_IGNORED /* PRQA S 1534 # Advisory R-2.5 */                ///< ERRB input ignored
#define PMIC_RAA271081_MON_PER_227_NS                          PMIC_RAA27108X_MON_PER_227_NS /* PRQA S 1534 # Advisory R-2.5 */                       ///< 227 ns
#define PMIC_RAA271081_MON_PER_455_NS                          PMIC_RAA27108X_MON_PER_455_NS /* PRQA S 1534 # Advisory R-2.5 */                       ///< 455 ns
#define PMIC_RAA271081_MON_PER_909_NS                          PMIC_RAA27108X_MON_PER_909_NS /* PRQA S 1534 # Advisory R-2.5 */                       ///< 909 ns
#define PMIC_RAA271081_MON_PER_1_818_US                        PMIC_RAA27108X_MON_PER_1_818_US /* PRQA S 1534 # Advisory R-2.5 */                     ///< 1.818 us
#define PMIC_RAA271081_MON_PER_3_636_US                        PMIC_RAA27108X_MON_PER_3_636_US /* PRQA S 1534 # Advisory R-2.5 */                     ///< 3.636 us
#define PMIC_RAA271081_MON_PER_7_273_US                        PMIC_RAA27108X_MON_PER_7_273_US /* PRQA S 1534 # Advisory R-2.5 */                     ///< 7.273 us
#define PMIC_RAA271081_MON_PER_14_454_US                       PMIC_RAA27108X_MON_PER_14_454_US /* PRQA S 1534 # Advisory R-2.5 */                    ///< 14.454 us
#define PMIC_RAA271081_MON_PER_29_091_US                       PMIC_RAA27108X_MON_PER_29_091_US /* PRQA S 1534 # Advisory R-2.5 */                    ///< 29.091 us
#define PMIC_RAA271081_MON_PER_58_182_US                       PMIC_RAA27108X_MON_PER_58_182_US /* PRQA S 1534 # Advisory R-2.5 */                    ///< 58.182 us
#define PMIC_RAA271081_MON_PER_116_364_US                      PMIC_RAA27108X_MON_PER_116_364_US /* PRQA S 1534 # Advisory R-2.5 */                   ///< 116.364 us
#define PMIC_RAA271081_MON_PER_232_7_US                        PMIC_RAA27108X_MON_PER_232_7_US /* PRQA S 1534 # Advisory R-2.5 */                     ///< 232.7 us
#define PMIC_RAA271081_MON_PER_465_5_US                        PMIC_RAA27108X_MON_PER_465_5_US /* PRQA S 1534 # Advisory R-2.5 */                     ///< 465.5 us
#define PMIC_RAA271081_MON_PER_930_9_US                        PMIC_RAA27108X_MON_PER_930_9_US /* PRQA S 1534 # Advisory R-2.5 */                     ///< 930.9 us
#define PMIC_RAA271081_MON_PER_1_8629_MS                       PMIC_RAA27108X_MON_PER_1_8629_MS /* PRQA S 1534 # Advisory R-2.5 */                    ///< 1.8629 ms
#define PMIC_RAA271081_MON_PER_3_724_MS                        PMIC_RAA27108X_MON_PER_3_724_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 3.724 ms
#define PMIC_RAA271081_MON_PER_7_45_MS                         PMIC_RAA27108X_MON_PER_7_45_MS /* PRQA S 1534 # Advisory R-2.5 */                      ///< 7.45 ms
#define PMIC_RAA271081_MON_PER_14_89_MS                        PMIC_RAA27108X_MON_PER_14_89_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 14.89 ms
#define PMIC_RAA271081_MON_PER_29_79_MS                        PMIC_RAA27108X_MON_PER_29_79_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 29.79 ms
#define PMIC_RAA271081_MON_PER_59_58_MS                        PMIC_RAA27108X_MON_PER_59_58_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 59.58 ms
#define PMIC_RAA271081_MON_PER_119_2_MS                        PMIC_RAA27108X_MON_PER_119_2_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 119.2 ms
#define PMIC_RAA271081_MON_PER_238_3_MS                        PMIC_RAA27108X_MON_PER_238_3_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 238.3 ms
#define PMIC_RAA271081_MON_PER_476_6_MS                        PMIC_RAA27108X_MON_PER_476_6_MS /* PRQA S 1534 # Advisory R-2.5 */                     ///< 476.6 ms

/** Status pin used during state polling. */
typedef pmic_raa27108x_check_pin_t pmic_raa271081_check_pin_t;                                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_CHECK_PIN_VMONB                         PMIC_RAA27108X_CHECK_PIN_VMONB /* PRQA S 1534 # Advisory R-2.5 */                      ///< Poll the VMONB pin
#define PMIC_RAA271081_CHECK_PIN_ERRB                          PMIC_RAA27108X_CHECK_PIN_ERRB /* PRQA S 1534 # Advisory R-2.5 */                       ///< Poll the ERRB pin

/** Driver state derived from the sequencer and FuSa states. */
typedef pmic_raa27108x_state_t pmic_raa271081_state_t;                                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_STATE_UNKNOWN                           PMIC_RAA27108X_STATE_UNKNOWN /* PRQA S 1534 # Advisory R-2.5 */                        ///< PMIC state could not be determined
#define PMIC_RAA271081_STATE_PMIC_OFF                          PMIC_RAA27108X_STATE_PMIC_OFF /* PRQA S 1534 # Advisory R-2.5 */                       ///< PMIC is powered off
#define PMIC_RAA271081_STATE_INIT                              PMIC_RAA27108X_STATE_INIT /* PRQA S 1534 # Advisory R-2.5 */                           ///< PMIC is initializing (boot/self-test in progress)
#define PMIC_RAA271081_STATE_ACTIVE                            PMIC_RAA27108X_STATE_ACTIVE /* PRQA S 1534 # Advisory R-2.5 */                         ///< PMIC is in ACTIVE state, all configured rails are up
#define PMIC_RAA271081_STATE_DEEPSTOP                          PMIC_RAA27108X_STATE_DEEPSTOP /* PRQA S 1534 # Advisory R-2.5 */                       ///< PMIC is in DeepSTOP low-power state
#define PMIC_RAA271081_STATE_PSTBY                             PMIC_RAA27108X_STATE_PSTBY /* PRQA S 1534 # Advisory R-2.5 */                          ///< PMIC is in PSTBY (power standby) state
#define PMIC_RAA271081_STATE_EOT                               PMIC_RAA27108X_STATE_EOT /* PRQA S 1534 # Advisory R-2.5 */                            ///< PMIC is in Engine Off Timer state
#define PMIC_RAA271081_STATE_FAULTED                           PMIC_RAA27108X_STATE_FAULTED /* PRQA S 1534 # Advisory R-2.5 */                        ///< PMIC has latched a fault and is no longer operating normally

/** SST run state. */
typedef pmic_raa27108x_sst_run_state_t pmic_raa271081_sst_run_state_t;                                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_RUN_STATE_STOPPED                   PMIC_RAA27108X_SST_RUN_STATE_STOPPED /* PRQA S 1534 # Advisory R-2.5 */                ///< SST sequence is not running
#define PMIC_RAA271081_SST_RUN_STATE_RUNNING                   PMIC_RAA27108X_SST_RUN_STATE_RUNNING /* PRQA S 1534 # Advisory R-2.5 */                ///< SST sequence is currently running

/** LDO0 state during PMIC shutdown. */
typedef pmic_raa27108x_off_mode_t pmic_raa271081_off_mode_t;                                                                                          /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_OFF_MODE_LDO0_REMAINS_ON                PMIC_RAA27108X_OFF_MODE_LDO0_REMAINS_ON /* PRQA S 1534 # Advisory R-2.5 */             ///< LDO0 keeps supplying its rail while the PMIC is OFF
#define PMIC_RAA271081_OFF_MODE_LDO0_OFF                       PMIC_RAA27108X_OFF_MODE_LDO0_OFF /* PRQA S 1534 # Advisory R-2.5 */                    ///< LDO0 is also turned OFF together with the PMIC

/** Output rail identifiers supported by the RAA271081 PMIC. */
typedef pmic_raa27108x_output_t pmic_raa271081_output_t;                                                                                              /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_OUTPUT_LDO0                             PMIC_RAA27108X_OUTPUT_LDO0 /* PRQA S 1534 # Advisory R-2.5 */                          ///< LDO0 output rail
#define PMIC_RAA271081_OUTPUT_LDO1                             PMIC_RAA27108X_OUTPUT_LDO1 /* PRQA S 1534 # Advisory R-2.5 */                          ///< LDO1 output rail
#define PMIC_RAA271081_OUTPUT_LDO2                             PMIC_RAA27108X_OUTPUT_LDO2 /* PRQA S 1534 # Advisory R-2.5 */                          ///< LDO2 output rail
#define PMIC_RAA271081_OUTPUT_LDO3                             PMIC_RAA27108X_OUTPUT_LDO3 /* PRQA S 1534 # Advisory R-2.5 */                          ///< LDO3 output rail (LDO or Tracker mode)
#define PMIC_RAA271081_OUTPUT_LDO4                             PMIC_RAA27108X_OUTPUT_LDO4 /* PRQA S 1534 # Advisory R-2.5 */                          ///< LDO4 output rail (LDO or Tracker mode)
#define PMIC_RAA271081_OUTPUT_DCDC1                            PMIC_RAA27108X_OUTPUT_DCDC1 /* PRQA S 1534 # Advisory R-2.5 */                         ///< DCDC1 output rail
#define PMIC_RAA271081_OUTPUT_DCDC2                            PMIC_RAA27108X_OUTPUT_DCDC2 /* PRQA S 1534 # Advisory R-2.5 */                         ///< DCDC2 output rail

/** Configured output voltage for LDO1-4 when operating in LDO mode. */
typedef pmic_raa27108x_vout_t pmic_raa271081_vout_t;                                                                                                  /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VOUT_3V3                                PMIC_RAA27108X_VOUT_3V3 /* PRQA S 1534 # Advisory R-2.5 */                             ///< Output configured to 3.3 V
#define PMIC_RAA271081_VOUT_5V0                                PMIC_RAA27108X_VOUT_5V0 /* PRQA S 1534 # Advisory R-2.5 */                             ///< Output configured to 5.0 V
#define PMIC_RAA271081_VOUT_NONE                               PMIC_RAA27108X_VOUT_NONE /* PRQA S 1534 # Advisory R-2.5 */                            ///< Output voltage not applicable (e.g., LDO0/DCDC1/DCDC2)

/** Operating mode for LDO3 and LDO4. */
typedef pmic_raa27108x_vout_mode_t pmic_raa271081_vout_mode_t;                                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VOUT_MODE_TRACKER                       PMIC_RAA27108X_VOUT_MODE_TRACKER /* PRQA S 1534 # Advisory R-2.5 */                    ///< Output operates in tracker mode
#define PMIC_RAA271081_VOUT_MODE_LDO                           PMIC_RAA27108X_VOUT_MODE_LDO /* PRQA S 1534 # Advisory R-2.5 */                        ///< Output operates in standalone LDO mode

/** Voltage warning threshold. */
typedef pmic_raa27108x_warn_thresh_t pmic_raa271081_warn_thresh_t;                                                                                    /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WARN_THRESH_4                           PMIC_RAA27108X_WARN_THRESH_4 /* PRQA S 1534 # Advisory R-2.5 */                        ///< Warning threshold at +/- 4 %
#define PMIC_RAA271081_WARN_THRESH_6                           PMIC_RAA27108X_WARN_THRESH_6 /* PRQA S 1534 # Advisory R-2.5 */                        ///< Warning threshold at +/- 6 %
#define PMIC_RAA271081_WARN_THRESH_8                           PMIC_RAA27108X_WARN_THRESH_8 /* PRQA S 1534 # Advisory R-2.5 */                        ///< Warning threshold at +/- 8 %
#define PMIC_RAA271081_WARN_THRESH_12                          PMIC_RAA27108X_WARN_THRESH_12 /* PRQA S 1534 # Advisory R-2.5 */                       ///< Warning threshold at +/- 12 %

/** Severe voltage threshold. */
typedef pmic_raa27108x_sev_thresh_t pmic_raa271081_sev_thresh_t;                                                                                      /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SEV_THRESH_8                            PMIC_RAA27108X_SEV_THRESH_8 /* PRQA S 1534 # Advisory R-2.5 */                         ///< Severe threshold at +/- 8 %
#define PMIC_RAA271081_SEV_THRESH_10                           PMIC_RAA27108X_SEV_THRESH_10 /* PRQA S 1534 # Advisory R-2.5 */                        ///< Severe threshold at +/- 10 %
#define PMIC_RAA271081_SEV_THRESH_14                           PMIC_RAA27108X_SEV_THRESH_14 /* PRQA S 1534 # Advisory R-2.5 */                        ///< Severe threshold at +/- 14 %

/** Shared algorithm encodings, RAA271081 uses a fixed hardware algorithm. */
typedef pmic_raa27108x_algorithm_t pmic_raa271081_algorithm_t;                                                                                        /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_ALGORITHM_SPREAD_SPECTRUM_DIS           PMIC_RAA27108X_ALGORITHM_SPREAD_SPECTRUM_DIS /* PRQA S 1534 # Advisory R-2.5 */        ///< Fixed switching frequency.
#define PMIC_RAA271081_ALGORITHM_TWO_SLOPE_MODULATION          PMIC_RAA27108X_ALGORITHM_TWO_SLOPE_MODULATION /* PRQA S 1534 # Advisory R-2.5 */       ///< Two-slope modulation.
#define PMIC_RAA271081_ALGORITHM_RANDOM_DWELL_1_8_CYC          PMIC_RAA27108X_ALGORITHM_RANDOM_DWELL_1_8_CYC /* PRQA S 1534 # Advisory R-2.5 */       ///< Random dwell from 1 to 8 cycles.
#define PMIC_RAA271081_ALGORITHM_RANDOM_DWELL_4_32_CYC         PMIC_RAA27108X_ALGORITHM_RANDOM_DWELL_4_32_CYC /* PRQA S 1534 # Advisory R-2.5 */      ///< Pseudo-random dwell between 4 and 32 cycles
#define PMIC_RAA271081_ALGORITHM_TRIANGULAR_MODULATION         PMIC_RAA27108X_ALGORITHM_TRIANGULAR_MODULATION /* PRQA S 1534 # Advisory R-2.5 */      ///< Triangular modulation.
#define PMIC_RAA271081_ALGORITHM_FIXED_DWELL_4_CYC             PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_4_CYC /* PRQA S 1534 # Advisory R-2.5 */          ///< Fixed dwell of 4 cycles with pseudo-random frequency
#define PMIC_RAA271081_ALGORITHM_FIXED_DWELL_8_CYC             PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_8_CYC /* PRQA S 1534 # Advisory R-2.5 */          ///< Fixed dwell of 8 cycles with pseudo-random frequency
#define PMIC_RAA271081_ALGORITHM_FIXED_DWELL_24_CYC            PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_24_CYC /* PRQA S 1534 # Advisory R-2.5 */         ///< Fixed dwell of 24 cycles with pseudo-random frequency

/** AMUX signal selection. Values match AMUX_SEL.AMUX_SEL. */
typedef pmic_raa27108x_amux_sel_t pmic_raa271081_amux_sel_t;                                                                                          /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_AMUX_SEL_DISABLED                       PMIC_RAA27108X_AMUX_SEL_DISABLED /* PRQA S 1534 # Advisory R-2.5 */                    ///< AMUX disabled
#define PMIC_RAA271081_AMUX_SEL_VCC_REG_DIV4                   PMIC_RAA27108X_AMUX_SEL_VCC_REG_DIV4 /* PRQA S 1534 # Advisory R-2.5 */                ///< VCC 5V regulation voltage / 4
#define PMIC_RAA271081_AMUX_SEL_VCC_SAFE_DIV4                  PMIC_RAA27108X_AMUX_SEL_VCC_SAFE_DIV4 /* PRQA S 1534 # Advisory R-2.5 */               ///< VCC 5V safety voltage / 4
#define PMIC_RAA271081_AMUX_SEL_VREF_REG                       PMIC_RAA27108X_AMUX_SEL_VREF_REG /* PRQA S 1534 # Advisory R-2.5 */                    ///< 1.200 V VREF regulation voltage
#define PMIC_RAA271081_AMUX_SEL_VREF_SAFE                      PMIC_RAA27108X_AMUX_SEL_VREF_SAFE /* PRQA S 1534 # Advisory R-2.5 */                   ///< 1.200 V VREF safety voltage
#define PMIC_RAA271081_AMUX_SEL_GND                            PMIC_RAA27108X_AMUX_SEL_GND /* PRQA S 1534 # Advisory R-2.5 */                         ///< GND
#define PMIC_RAA271081_AMUX_SEL_VDDIO_DIV4                     PMIC_RAA27108X_AMUX_SEL_VDDIO_DIV4 /* PRQA S 1534 # Advisory R-2.5 */                  ///< VDDIO / 4
#define PMIC_RAA271081_AMUX_SEL_TEMP_SENSOR                    PMIC_RAA27108X_AMUX_SEL_TEMP_SENSOR /* PRQA S 1534 # Advisory R-2.5 */                 ///< On-chip temperature sensor
#define PMIC_RAA271081_AMUX_SEL_VBAT_DIV40                     PMIC_RAA27108X_AMUX_SEL_VBAT_DIV40 /* PRQA S 1534 # Advisory R-2.5 */                  ///< VBAT / 40
#define PMIC_RAA271081_AMUX_SEL_DCDC1_FB_DIV5                  PMIC_RAA27108X_AMUX_SEL_DCDC1_FB_DIV5 /* PRQA S 1534 # Advisory R-2.5 */               ///< DCDC1 feedback voltage / 5
#define PMIC_RAA271081_AMUX_SEL_DCDC2_FB                       PMIC_RAA27108X_AMUX_SEL_DCDC2_FB /* PRQA S 1534 # Advisory R-2.5 */                    ///< DCDC2 feedback voltage / 5 on RAA271081 (RAA271081 Rev.1.01 7.22). RAA271084 Rev.1.07 7.22 documents no divider.
#define PMIC_RAA271081_AMUX_SEL_LDO1_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO1_VOUT_DIV4 /* PRQA S 1534 # Advisory R-2.5 */              ///< LDO1 VOUT / 4
#define PMIC_RAA271081_AMUX_SEL_LDO2_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO2_VOUT_DIV4 /* PRQA S 1534 # Advisory R-2.5 */              ///< LDO2 VOUT / 4
#define PMIC_RAA271081_AMUX_SEL_LDO3_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO3_VOUT_DIV4 /* PRQA S 1534 # Advisory R-2.5 */              ///< LDO3 VOUT / 4
#define PMIC_RAA271081_AMUX_SEL_LDO4_VOUT_DIV4                 PMIC_RAA27108X_AMUX_SEL_LDO4_VOUT_DIV4 /* PRQA S 1534 # Advisory R-2.5 */              ///< LDO4 VOUT / 4
#define PMIC_RAA271081_AMUX_SEL_VTR34_DIV4                     PMIC_RAA27108X_AMUX_SEL_VTR34_DIV4 /* PRQA S 1534 # Advisory R-2.5 */                  ///< Tracker input VTR3/4 / 4 (last analog code)
#define PMIC_RAA271081_AMUX_SEL_EOT_CLOCK_32768HZ              PMIC_RAA27108X_AMUX_SEL_EOT_CLOCK_32768HZ /* PRQA S 1534 # Advisory R-2.5 */           ///< EOT clock, 32768 Hz (digital output)
#define PMIC_RAA271081_AMUX_SEL_SYSTEM_CLOCK_DIV64             PMIC_RAA27108X_AMUX_SEL_SYSTEM_CLOCK_DIV64 /* PRQA S 1534 # Advisory R-2.5 */          ///< System clock 17.6 MHz / 64 (digital output)

/** AMUX output drive. Open-drain applies to digital outputs only. */
typedef pmic_raa27108x_amux_drive_t pmic_raa271081_amux_drive_t;                                                                                      /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_AMUX_DRIVE_PUSH_PULL                    PMIC_RAA27108X_AMUX_DRIVE_PUSH_PULL /* PRQA S 1534 # Advisory R-2.5 */                 ///< Push-pull drive
#define PMIC_RAA271081_AMUX_DRIVE_OPEN_DRAIN                   PMIC_RAA27108X_AMUX_DRIVE_OPEN_DRAIN /* PRQA S 1534 # Advisory R-2.5 */                ///< Open-drain drive (digital outputs only)

/** Offset correction source for pmic_offset_t::type (amuxGet). */
typedef pmic_raa27108x_offset_type_t pmic_raa271081_offset_type_t;                                                                                    /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_OFFSET_TYPE_AMUX_BUFFER                 PMIC_RAA27108X_OFFSET_TYPE_AMUX_BUFFER /* PRQA S 1534 # Advisory R-2.5 */              ///< Stored AMUX buffer offset correction value

/** WDENB output source. */
typedef pmic_raa27108x_wdenb_source_t pmic_raa271081_wdenb_source_t;                                                                                  /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WDENB_SOURCE_POWER_GOOD                 PMIC_RAA27108X_WDENB_SOURCE_POWER_GOOD /* PRQA S 1534 # Advisory R-2.5 */              ///< Power-good source.
#define PMIC_RAA271081_WDENB_SOURCE_DATA                       PMIC_RAA27108X_WDENB_SOURCE_DATA /* PRQA S 1534 # Advisory R-2.5 */                    ///< Output is driven from the WDENB_DATA bit

/** WDENB output drive. */
typedef pmic_raa27108x_wdenb_drive_t pmic_raa271081_wdenb_drive_t;                                                                                    /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WDENB_DRIVE_PUSH_PULL                   PMIC_RAA27108X_WDENB_DRIVE_PUSH_PULL /* PRQA S 1534 # Advisory R-2.5 */                ///< Push-pull drive
#define PMIC_RAA271081_WDENB_DRIVE_OPEN_DRAIN                  PMIC_RAA27108X_WDENB_DRIVE_OPEN_DRAIN /* PRQA S 1534 # Advisory R-2.5 */               ///< Open-drain drive

/** Pin direction. */
typedef pmic_raa27108x_pin_cfg_dir_t pmic_raa271081_pin_cfg_dir_t;                                                                                    /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_PIN_CFG_DIR_INPUT                       PMIC_RAA27108X_PIN_CFG_DIR_INPUT /* PRQA S 1534 # Advisory R-2.5 */                    ///< Set to input
#define PMIC_RAA271081_PIN_CFG_DIR_OUTPUT                      PMIC_RAA27108X_PIN_CFG_DIR_OUTPUT /* PRQA S 1534 # Advisory R-2.5 */                   ///< Set to output

/** Pin mode config. */
typedef pmic_raa27108x_pin_cfg_mode_t pmic_raa271081_pin_cfg_mode_t;                                                                                  /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_PIN_CFG_MODE_MISSION                    PMIC_RAA27108X_PIN_CFG_MODE_MISSION /* PRQA S 1534 # Advisory R-2.5 */                 ///< Set to mission mode
#define PMIC_RAA271081_PIN_CFG_MODE_TEST                       PMIC_RAA27108X_PIN_CFG_MODE_TEST /* PRQA S 1534 # Advisory R-2.5 */                    ///< Set to test mode

/** WAKE pin control. */
typedef pmic_raa27108x_wake_pin_use_t pmic_raa271081_wake_pin_use_t;                                                                                  /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_WAKE_PIN_USE_WAKE1                      PMIC_RAA27108X_WAKE_PIN_USE_WAKE1                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_WAKE_PIN_USE_BOTH                       PMIC_RAA27108X_WAKE_PIN_USE_BOTH                                                       /* PRQA S 1534 # Advisory R-2.5 */

/** VDDIO external supply source selection. */
typedef pmic_raa27108x_vddio_external_source_t pmic_raa271081_vddio_external_source_t;                                                                /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VDDIO_EXTERNAL_SOURCE_ALWAYS_POWERED    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_ALWAYS_POWERED /* PRQA S 1534 # Advisory R-2.5 */ ///< VDDIO is always powered externally.
#define PMIC_RAA271081_VDDIO_EXTERNAL_SOURCE_LDO1              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO1 /* PRQA S 1534 # Advisory R-2.5 */           ///< VDDIO is supplied from LDO1.
#define PMIC_RAA271081_VDDIO_EXTERNAL_SOURCE_LDO2              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO2 /* PRQA S 1534 # Advisory R-2.5 */           ///< VDDIO is supplied from LDO2.
#define PMIC_RAA271081_VDDIO_EXTERNAL_SOURCE_LDO3              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO3 /* PRQA S 1534 # Advisory R-2.5 */           ///< VDDIO is supplied from LDO3.
#define PMIC_RAA271081_VDDIO_EXTERNAL_SOURCE_LDO4              PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO4 /* PRQA S 1534 # Advisory R-2.5 */           ///< VDDIO is supplied from LDO4.
#define PMIC_RAA271081_VDDIO_EXTERNAL_SOURCE_DCDC2             PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_DCDC2 /* PRQA S 1534 # Advisory R-2.5 */          ///< VDDIO is supplied from DCDC2.

/** Output pull-down request flags. */
typedef pmic_raa27108x_pull_down_flag_t pmic_raa271081_pull_down_flag_t;                                                                              /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN        PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN /* PRQA S 1534 # Advisory R-2.5 */     ///< Enable pull-down on DCDC1 when regulator is off
#define PMIC_RAA271081_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS       PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS /* PRQA S 1534 # Advisory R-2.5 */    ///< Disable pull-down on DCDC1 (output floats)
#define PMIC_RAA271081_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN        PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN /* PRQA S 1534 # Advisory R-2.5 */     ///< Enable pull-down on DCDC2 when regulator is off
#define PMIC_RAA271081_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS       PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS /* PRQA S 1534 # Advisory R-2.5 */    ///< Disable pull-down on DCDC2 (output floats)
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN /* PRQA S 1534 # Advisory R-2.5 */      ///< Enable pull-down on LDO1 when regulator is off
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS /* PRQA S 1534 # Advisory R-2.5 */     ///< Disable pull-down on LDO1 (output floats)
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN /* PRQA S 1534 # Advisory R-2.5 */      ///< Enable pull-down on LDO2 when regulator is off
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS /* PRQA S 1534 # Advisory R-2.5 */     ///< Disable pull-down on LDO2 (output floats)
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN /* PRQA S 1534 # Advisory R-2.5 */      ///< Enable pull-down on LDO3 when regulator is off
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS /* PRQA S 1534 # Advisory R-2.5 */     ///< Disable pull-down on LDO3 (output floats)
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN         PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN /* PRQA S 1534 # Advisory R-2.5 */      ///< Enable pull-down on LDO4 when regulator is off
#define PMIC_RAA271081_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS        PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS /* PRQA S 1534 # Advisory R-2.5 */     ///< Disable pull-down on LDO4 (output floats)

/* Configuration aliases for API parity with RAA271084. ASIL-B is not aliased because RAA271081 supports ASIL-D only. */

/** Size limits of generated/raw OPT shadow configuration. */
#define PMIC_RAA271081_OPT_SHADOW_RAW_MAX                      PMIC_RAA27108X_OPT_SHADOW_RAW_MAX             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_GENERATED_BACKUP_MAX                    PMIC_RAA27108X_GENERATED_BACKUP_MAX           /* PRQA S 1534 # Advisory R-2.5 */

/** VMONB monitoring period in use (shared encoding). */
typedef pmic_raa27108x_vmonb_used_per_t pmic_raa271081_vmonb_used_per_t;                                     /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_VMONB_USED_PER1                         PMIC_RAA27108X_VMONB_USED_PER1                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_VMONB_USED_PER2                         PMIC_RAA27108X_VMONB_USED_PER2                /* PRQA S 1534 # Advisory R-2.5 */

/** DeepSTOP exit BIST selection (shared encoding). */
typedef pmic_raa27108x_ds_exit_bist_t pmic_raa271081_ds_exit_bist_t;                                         /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_DS_EXIT_BIST_KEEP                       PMIC_RAA27108X_DS_EXIT_BIST_KEEP              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_DS_EXIT_BIST_ENABLE                     PMIC_RAA27108X_DS_EXIT_BIST_ENABLE            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_DS_EXIT_BIST_DISABLE                    PMIC_RAA27108X_DS_EXIT_BIST_DISABLE           /* PRQA S 1534 # Advisory R-2.5 */

/** LDO3/LDO4 operating mode applied in Open (shared encoding). */
typedef pmic_raa27108x_ldo_mode_cfg_t pmic_raa271081_ldo_mode_cfg_t;                                         /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_LDO_MODE_KEEP                           PMIC_RAA27108X_LDO_MODE_KEEP                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_LDO_MODE_TRACKER                        PMIC_RAA27108X_LDO_MODE_TRACKER               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_LDO_MODE_LDO                            PMIC_RAA27108X_LDO_MODE_LDO                   /* PRQA S 1534 # Advisory R-2.5 */

/** SST timer settings applied in Open (shared encodings). */
typedef pmic_raa27108x_sst_kick_cfg_t pmic_raa271081_sst_kick_cfg_t;                                         /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_KICK_KEEP                           PMIC_RAA27108X_SST_KICK_KEEP                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_KICK_NOT_REQUIRED                   PMIC_RAA27108X_SST_KICK_NOT_REQUIRED          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_KICK_REQUIRED                       PMIC_RAA27108X_SST_KICK_REQUIRED              /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_sst_timeout_cfg_t pmic_raa271081_sst_timeout_cfg_t;                                   /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_TIMEOUT_KEEP                        PMIC_RAA27108X_SST_TIMEOUT_KEEP               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_64MS                        PMIC_RAA27108X_SST_TIMEOUT_64MS               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_128MS                       PMIC_RAA27108X_SST_TIMEOUT_128MS              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_256MS                       PMIC_RAA27108X_SST_TIMEOUT_256MS              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_512MS                       PMIC_RAA27108X_SST_TIMEOUT_512MS              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_1024MS                      PMIC_RAA27108X_SST_TIMEOUT_1024MS             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_4096MS                      PMIC_RAA27108X_SST_TIMEOUT_4096MS             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_32768MS                     PMIC_RAA27108X_SST_TIMEOUT_32768MS            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_TIMEOUT_65535MS                     PMIC_RAA27108X_SST_TIMEOUT_65535MS            /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_sst_resp_cfg_t pmic_raa271081_sst_resp_cfg_t;                                         /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_RESP_CFG_KEEP                       PMIC_RAA27108X_SST_RESP_CFG_KEEP              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_RESP_CFG_IGNORE                     PMIC_RAA27108X_SST_RESP_CFG_IGNORE            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_RESP_CFG_CASE1                      PMIC_RAA27108X_SST_RESP_CFG_CASE1             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_RESP_CFG_CASE2                      PMIC_RAA27108X_SST_RESP_CFG_CASE2             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_RESP_CFG_CASE3                      PMIC_RAA27108X_SST_RESP_CFG_CASE3             /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_sst_wdenb_cfg_t pmic_raa271081_sst_wdenb_cfg_t;                                       /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_WDENB_KEEP                          PMIC_RAA27108X_SST_WDENB_KEEP                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_WDENB_CAN_DISABLE                   PMIC_RAA27108X_SST_WDENB_CAN_DISABLE          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_WDENB_CANNOT_DISABLE                PMIC_RAA27108X_SST_WDENB_CANNOT_DISABLE       /* PRQA S 1534 # Advisory R-2.5 */

/** SST checks run before EXIT_SST (shared encodings). */
typedef pmic_raa27108x_sst_spi_check_t pmic_raa271081_sst_spi_check_t;                                       /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_SPI_CHECK_DISABLE                   PMIC_RAA27108X_SST_SPI_CHECK_DISABLE          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_SPI_CHECK_ENABLE                    PMIC_RAA27108X_SST_SPI_CHECK_ENABLE           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_SPI_CHECK_SKIP_DS_EXIT              PMIC_RAA27108X_SST_SPI_CHECK_SKIP_DS_EXIT     /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_sst_bist_check_t pmic_raa271081_sst_bist_check_t;                                     /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_BIST_CHECK_DISABLE                  PMIC_RAA27108X_SST_BIST_CHECK_DISABLE         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_BIST_CHECK_ENABLE                   PMIC_RAA27108X_SST_BIST_CHECK_ENABLE          /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_sst_parity_check_t pmic_raa271081_sst_parity_check_t;                                 /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_PARITY_CHECK_DISABLE                PMIC_RAA27108X_SST_PARITY_CHECK_DISABLE       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_PARITY_CHECK_ENABLE                 PMIC_RAA27108X_SST_PARITY_CHECK_ENABLE        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_PARITY_CHECK_SELF_TEST              PMIC_RAA27108X_SST_PARITY_CHECK_SELF_TEST     /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_rstb_cnt_check_t pmic_raa271081_rstb_cnt_check_t;                                     /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_RSTB_CNT_CHECK_DISABLE                  PMIC_RAA27108X_RSTB_CNT_CHECK_DISABLE         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_RSTB_CNT_CHECK_ENABLE                   PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_RSTB_CNT_CHECK_ENABLE_CLEAR             PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE_CLEAR    /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_sst_rail_pg_check_t pmic_raa271081_sst_rail_pg_check_t;                               /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_RAIL_PG_CHECK_DISABLE               PMIC_RAA27108X_SST_RAIL_PG_CHECK_DISABLE      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_RAIL_PG_CHECK_ENABLE                PMIC_RAA27108X_SST_RAIL_PG_CHECK_ENABLE       /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_host_msgcnt_check_t pmic_raa271081_host_msgcnt_check_t;                               /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_HOST_MSGCNT_CHECK_DISABLE               PMIC_RAA27108X_HOST_MSGCNT_CHECK_DISABLE      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_HOST_MSGCNT_CHECK_ENABLE                PMIC_RAA27108X_HOST_MSGCNT_CHECK_ENABLE       /* PRQA S 1534 # Advisory R-2.5 */

/** Fault response programming (shared encodings, sheet rows 59-97 describe 1084/81 jointly against 1088). */
typedef pmic_raa27108x_flt_resp_t pmic_raa271081_flt_resp_t;                                                 /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_FLT_RESP_KEEP                           PMIC_RAA27108X_FLT_RESP_KEEP                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_CASE0                          PMIC_RAA27108X_FLT_RESP_CASE0                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_CASE1                          PMIC_RAA27108X_FLT_RESP_CASE1                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_CASE2                          PMIC_RAA27108X_FLT_RESP_CASE2                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_CASE3                          PMIC_RAA27108X_FLT_RESP_CASE3                 /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_tsd_shdn_t pmic_raa271081_tsd_shdn_t;                                                 /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_TSD_SHDN_KEEP                           PMIC_RAA27108X_TSD_SHDN_KEEP                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_TSD_SHDN_IGNORE                         PMIC_RAA27108X_TSD_SHDN_IGNORE                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_TSD_SHDN_SHUTDOWN                       PMIC_RAA27108X_TSD_SHDN_SHUTDOWN              /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_flt_resp_1bit_t  pmic_raa271081_flt_resp_1bit_t;                                      /* PRQA S 1535 # Advisory R-2.3 */
typedef pmic_raa27108x_flt_resp_c23_t   pmic_raa271081_flt_resp_c23_t;                                       /* PRQA S 1535 # Advisory R-2.3 */
typedef pmic_raa27108x_flt_resp_field_t pmic_raa271081_flt_resp_field_t;                                     /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_FLT_RESP_1BIT_KEEP                      PMIC_RAA27108X_FLT_RESP_1BIT_KEEP             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_1BIT_CASE0                     PMIC_RAA27108X_FLT_RESP_1BIT_CASE0            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_1BIT_CASE1                     PMIC_RAA27108X_FLT_RESP_1BIT_CASE1            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_C23_KEEP                       PMIC_RAA27108X_FLT_RESP_C23_KEEP              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_C23_CASE2                      PMIC_RAA27108X_FLT_RESP_C23_CASE2             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_C23_CASE3                      PMIC_RAA27108X_FLT_RESP_C23_CASE3             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_VBAT_UVLO                PMIC_RAA27108X_FLT_RESP_FIELD_VBAT_UVLO       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_REG_CHK                  PMIC_RAA27108X_FLT_RESP_FIELD_REG_CHK         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_SYSCLK                   PMIC_RAA27108X_FLT_RESP_FIELD_SYSCLK          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_ERRB                     PMIC_RAA27108X_FLT_RESP_FIELD_ERRB            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_VMONB                    PMIC_RAA27108X_FLT_RESP_FIELD_VMONB           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_VDDIO                    PMIC_RAA27108X_FLT_RESP_FIELD_VDDIO           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC1_OC2                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_OC2       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC1_SEV                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_SEV       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC1_WARN               PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_WARN      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC2_SEV                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_SEV       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC2_WARN               PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_WARN      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO2_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_SEV        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO2_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_WARN       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO1_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_SEV        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO1_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_WARN       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO4_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_SEV        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO4_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_WARN       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO3_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_SEV        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO3_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_WARN       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_TSD                      PMIC_RAA27108X_FLT_RESP_FIELD_TSD             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC2_OC2                PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_OC2       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_ARCH_MON                 PMIC_RAA27108X_FLT_RESP_FIELD_ARCH_MON        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_COREMON_SEV_UV           PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_SEV_UV  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_COREMON_SEV_OV           PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_SEV_OV  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_COREMON_WARN_UV          PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_WARN_UV /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_COREMON_WARN_OV          PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_WARN_OV /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO0_SEV                 PMIC_RAA27108X_FLT_RESP_FIELD_LDO0_SEV        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO0_WARN                PMIC_RAA27108X_FLT_RESP_FIELD_LDO0_WARN       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_SSPB                     PMIC_RAA27108X_FLT_RESP_FIELD_SSPB            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_RSTB                     PMIC_RAA27108X_FLT_RESP_FIELD_RSTB            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO4_TSD_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_TSD_SHDN   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO3_TSD_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_TSD_SHDN   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC2_SEV_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_SEV_SHDN  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_DCDC2_WARN_SHDN          PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_WARN_SHDN /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO4_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_SEV_SHDN   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO4_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_WARN_SHDN  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO3_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_SEV_SHDN   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO3_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_WARN_SHDN  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO2_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_SEV_SHDN   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO2_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_WARN_SHDN  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO1_SEV_SHDN            PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_SEV_SHDN   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_LDO1_WARN_SHDN           PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_WARN_SHDN  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_MANUAL_FAULT             PMIC_RAA27108X_FLT_RESP_FIELD_MANUAL_FAULT    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_FLT_RESP_FIELD_MAX                      PMIC_RAA27108X_FLT_RESP_FIELD_MAX             /* PRQA S 1534 # Advisory R-2.5 */

/** Power sequencer slot and slot delay (shared encodings, sheet row 23: 4 slots, 0/1/2/5 ms on 1084/81). */
typedef pmic_raa27108x_seq_slot_t pmic_raa271081_seq_slot_t;                                                 /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SEQ_SLOT_KEEP                           PMIC_RAA27108X_SEQ_SLOT_KEEP                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SEQ_SLOT_0                              PMIC_RAA27108X_SEQ_SLOT_0                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SEQ_SLOT_1                              PMIC_RAA27108X_SEQ_SLOT_1                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SEQ_SLOT_2                              PMIC_RAA27108X_SEQ_SLOT_2                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SEQ_SLOT_3                              PMIC_RAA27108X_SEQ_SLOT_3                     /* PRQA S 1534 # Advisory R-2.5 */
typedef pmic_raa27108x_slot_time_t pmic_raa271081_slot_time_t;                                               /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SLOT_TIME_KEEP                          PMIC_RAA27108X_SLOT_TIME_KEEP                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SLOT_TIME_0MS                           PMIC_RAA27108X_SLOT_TIME_0MS                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SLOT_TIME_1MS                           PMIC_RAA27108X_SLOT_TIME_1MS                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SLOT_TIME_2MS                           PMIC_RAA27108X_SLOT_TIME_2MS                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SLOT_TIME_5MS                           PMIC_RAA27108X_SLOT_TIME_5MS                  /* PRQA S 1534 # Advisory R-2.5 */

/** SST check that failed in the last SST run (debug / test information). */
typedef pmic_raa27108x_sst_fail_t pmic_raa271081_sst_fail_t;                                                 /* PRQA S 1535 # Advisory R-2.3 */
#define PMIC_RAA271081_SST_FAIL_NONE                           PMIC_RAA27108X_SST_FAIL_NONE                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_VMONB                          PMIC_RAA27108X_SST_FAIL_VMONB                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_ERRB                           PMIC_RAA27108X_SST_FAIL_ERRB                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_SPI_COMM                       PMIC_RAA27108X_SST_FAIL_SPI_COMM              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_SPI_SAFETY                     PMIC_RAA27108X_SST_FAIL_SPI_SAFETY            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_SSPB                           PMIC_RAA27108X_SST_FAIL_SSPB                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_BIST                           PMIC_RAA27108X_SST_FAIL_BIST                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_REG_CRC                        PMIC_RAA27108X_SST_FAIL_REG_CRC               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_REG_PARITY                     PMIC_RAA27108X_SST_FAIL_REG_PARITY            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271081_SST_FAIL_RAIL_PG                        PMIC_RAA27108X_SST_FAIL_RAIL_PG               /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Structure definitions
 **********************************************************************************************************************/

/** Protocol resources used by the RAA271081 driver. */
typedef pmic_raa27108x_protocol_t pmic_raa271081_protocol_t;                           /* PRQA S 1535 # Advisory R-2.3 */

/** AMUX pin configuration. */
typedef pmic_raa27108x_amux_pin_config_t pmic_raa271081_amux_pin_config_t;             /* PRQA S 1535 # Advisory R-2.3 */

/** Test-mode configuration for INTB, RSTB, and SSPB. */
typedef pmic_raa27108x_test_pin_config_t pmic_raa271081_test_pin_config_t;             /* PRQA S 1535 # Advisory R-2.3 */

/** Pull-down request mapping for one regulator output. */
typedef pmic_raa27108x_pull_down_map_entry_t pmic_raa271081_pull_down_map_entry_t;     /* PRQA S 1535 # Advisory R-2.3 */

/** WDENB pin configuration. */
typedef pmic_raa27108x_wdenb_pin_config_t pmic_raa271081_wdenb_pin_config_t;           /* PRQA S 1535 # Advisory R-2.3 */

/** Voltage monitor thresholds for one output. */
typedef pmic_raa27108x_vout_thresh_info_t pmic_raa271081_vout_thresh_info_t;           /* PRQA S 1535 # Advisory R-2.3 */

/** Voltage and monitor thresholds for one output. */
typedef pmic_raa27108x_output_config_voltage_t pmic_raa271081_output_config_voltage_t; /* PRQA S 1535 # Advisory R-2.3 */

/** Power monitor configuration. */
typedef pmic_raa27108x_power_cfg_t pmic_raa271081_power_cfg_t;                         /* PRQA S 1535 # Advisory R-2.3 */

/** Watchdog settings generated by the configurator. */
typedef pmic_raa27108x_wdt_generated_cfg_t pmic_raa271081_wdt_generated_cfg_t;         /* PRQA S 1535 # Advisory R-2.3 */

/** COREMON settings generated by the configurator. */
typedef pmic_raa27108x_coremon_generated_cfg_t pmic_raa271081_coremon_generated_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */

/** EOT settings generated by the configurator. */
typedef pmic_raa27108x_eot_generated_cfg_t pmic_raa271081_eot_generated_cfg_t;         /* PRQA S 1535 # Advisory R-2.3 */

/** Pin direction / mode configuration generated by the configurator. */
typedef pmic_raa27108x_pin_dir_cfg_t pmic_raa271081_pin_dir_cfg_t;                     /* PRQA S 1535 # Advisory R-2.3 */

/** Register layout of a test-mode capable pin (INTB, RSTB, or SSPB). */
typedef pmic_raa27108x_test_pin_layout_t pmic_raa271081_test_pin_layout_t;             /* PRQA S 1535 # Advisory R-2.3 */

/** One raw OPT shadow register update generated by the configurator. */
typedef pmic_raa27108x_opt_shadow_reg_cfg_t pmic_raa271081_opt_shadow_reg_cfg_t;       /* PRQA S 1535 # Advisory R-2.3 */

/** OPT shadow-register configuration. */
typedef pmic_raa27108x_opt_shadow_cfg_t pmic_raa271081_opt_shadow_cfg_t;

/** DCDC switching frequency settings (shared layout). Must be NULL or disabled on RAA271081 (sheet rows 11, 148). */
typedef pmic_raa27108x_dcdc_freq_generated_cfg_t pmic_raa271081_dcdc_freq_generated_cfg_t;   /* PRQA S 1535 # Advisory R-2.3 */

/** ERRB settings generated by the configurator. */
typedef pmic_raa27108x_errb_generated_cfg_t pmic_raa271081_errb_generated_cfg_t;             /* PRQA S 1535 # Advisory R-2.3 */

/** VMONB settings generated by the configurator. */
typedef pmic_raa27108x_vmonb_generated_cfg_t pmic_raa271081_vmonb_generated_cfg_t;           /* PRQA S 1535 # Advisory R-2.3 */

/** Fault response settings generated by the configurator. */
typedef pmic_raa27108x_fault_resp_generated_cfg_t pmic_raa271081_fault_resp_generated_cfg_t; /* PRQA S 1535 # Advisory R-2.3 */

/** Power sequencer slot settings generated by the configurator. */
typedef pmic_raa27108x_seq_slot_generated_cfg_t pmic_raa271081_seq_slot_generated_cfg_t;     /* PRQA S 1535 # Advisory R-2.3 */

/** RAA271081 extended configuration. */
typedef pmic_raa27108x_extended_cfg_t pmic_raa271081_extended_cfg_t;

/** ERRB/VMONB runtime state saved before DeepSTOP entry and restored on DeepSTOP exit. */
typedef pmic_raa27108x_ds_snapshot_t pmic_raa271081_ds_snapshot_t; /* PRQA S 1535 # Advisory R-2.3 */

/** RAA271081 instance control block. */
typedef pmic_raa27108x_instance_ctrl_t pmic_raa271081_instance_ctrl_t;

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/** RAA271081 PMIC device API. */
extern pmic_device_api_t const g_pmic_device_on_raa271081;

/***********************************************************************************************************************
 * Public API definitions
 **********************************************************************************************************************/

fsp_err_t RM_PMIC_RAA271081_Open(pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg);
fsp_err_t RM_PMIC_RAA271081_Close(pmic_device_ctrl_t * const p_api_ctrl);
fsp_err_t RM_PMIC_RAA271081_FaultStatusGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271081_PowerGoodStatusGet(pmic_device_ctrl_t * const       p_api_ctrl,
                                               pmic_power_good_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271081_ClearFaults(pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271081_ConfigureWDT(pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_cfg);
fsp_err_t RM_PMIC_RAA271081_TriggerWWDT(pmic_device_ctrl_t * const p_api_ctrl);
fsp_err_t RM_PMIC_RAA271081_Read(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data);
fsp_err_t RM_PMIC_RAA271081_Write(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data);
fsp_err_t RM_PMIC_RAA271081_SpreadSpectrumSet(pmic_device_ctrl_t * const p_api_ctrl,
                                              pmic_algorithm_t const     spread_spectrum_mode);
fsp_err_t RM_PMIC_RAA271081_OutputPullDownSet(pmic_device_ctrl_t * const        p_api_ctrl,
                                              pmic_output_pull_down_cfg_t const p_config);
fsp_err_t RM_PMIC_RAA271081_StateSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config);
fsp_err_t RM_PMIC_RAA271081_StateGet(pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state);
fsp_err_t RM_PMIC_RAA271081_PinConfig(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_cfg);
fsp_err_t RM_PMIC_RAA271081_PinStatusGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271081_AMUXGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux);

/* PRQA S 1712 ++ # Required R-5.1 */
fsp_err_t RM_PMIC_RAA271081_OutputVoltageSet(pmic_device_ctrl_t * const              p_api_ctrl,
                                             pmic_output_voltage_cfg_t const * const p_cfg);
fsp_err_t RM_PMIC_RAA271081_OutputVoltageGet(pmic_device_ctrl_t * const        p_api_ctrl,
                                             pmic_output_voltage_cfg_t * const p_cfg);

/* PRQA S 1712 -- */
fsp_err_t RM_PMIC_RAA271081_ThresholdSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_cfg);

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_RAA271081)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_RAA271081_H */
