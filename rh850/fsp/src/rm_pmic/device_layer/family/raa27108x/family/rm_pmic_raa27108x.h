/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_RAA27108X_H
#define RM_PMIC_RAA27108X_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_RAA27108X RAA27108X PMIC Device
 * @ingroup RM_PMIC_SUPPORTED_DEVICES
 *
 * @brief Shared data types and core implementation for the RAA27108X device family.
 *
 * @note @ref PMIC_PIN_GPIO is advertised by the generic PMIC API (@ref pmic_pin_t) but is not supported by the
 *       RAA27108X devices. Requesting it through the device PinConfig API returns FSP_ERR_INVALID_ARGUMENT.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "bsp_api.h"
#include "rm_pmic_device.h"
#include "rm_pmic_transport.h"
#include "rm_pmic_cfg.h"
#include "r_crc_api.h"
#include "r_timer_api.h"
#include "r_ioport.h"

FSP_HEADER

/* PRQA S 1534 ++ # Advisory R-2.5 */
/** Encode an AMUX selection and output drive into pmic_pin_config_t::value. */
#define PMIC_RAA27108X_AMUX_VALUE(sel, drive)   \
    ((uint32_t) ((((uint32_t) (sel)) & 0x1FU) | \
                 ((((uint32_t) (drive)) << 8U) & 0x100U)))

/** Encode test enable and test data into pmic_pin_config_t::value. */
#define PMIC_RAA27108X_TEST_PIN_VALUE(test_en, test_data) \
    ((uint32_t) ((((uint32_t) (test_en)) & 0x01U) |       \
                 ((((uint32_t) (test_data)) << 1U) & 0x02U)))

/** Encode WDENB source, data, and output drive into pmic_pin_config_t::value. */
#define PMIC_RAA27108X_WDENB_VALUE(source, data, drive)  \
    ((uint32_t) ((((uint32_t) (source)) & 0x01U) |       \
                 ((((uint32_t) (data)) << 1U) & 0x02U) | \
                 ((((uint32_t) (drive)) << 8U) & 0x100U)))

/* PRQA S 1534 -- */
/** Number of supported output rails */
#define PMIC_RAA27108X_OUTPUT_MAX              (7U)

#define PMIC_RAA27108X_PIN_VALUE_HIGH          (1U)
#define PMIC_RAA27108X_PIN_VALUE_LOW           (0U)      /* PRQA S 1534 # Advisory R-2.5 */

#define RAA27108X_UINT32_MAX                   (0xFFFFFFFFU)
#define RAA27108X_UINT16_MAX                   (0xFFFFU) /* PRQA S 1534 # Advisory R-2.5 */

/** Maximum number of raw OPT shadow configuration entries. */
#define PMIC_RAA27108X_OPT_SHADOW_RAW_MAX      (55U)

/** Additional unique backup registers: COREMON_CTRL (1), EOT (8), SEL_DEV_MODE1 (1), OPT_WDT_CONFIG1 (1). */
#define PMIC_RAA27108X_GENERATED_BACKUP_MAX    (11U)

/** Shared backup capacity for raw OPT and generated settings. Rebuild all users of the control block. */
#define PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX \
    (PMIC_RAA27108X_OPT_SHADOW_RAW_MAX + PMIC_RAA27108X_GENERATED_BACKUP_MAX)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Runtime device identity selected by the device Open API. */
typedef enum e_pmic_raa27108x_device_model                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_DEVICE_RAA271084 = 0U,                    ///< RAA271084 device.
    PMIC_RAA27108X_DEVICE_RAA271081,                         ///< RAA271081 device.
} pmic_raa27108x_device_model_t;

/** RAA27108X safety variant. */
typedef enum e_pmic_raa27108x_device_variant                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VARIANT_ASIL_D = 0U,                      ///< ASIL-D device.
    PMIC_RAA27108X_VARIANT_ASIL_B,                           ///< ASIL-B device.
} pmic_raa27108x_device_variant_t;

/** Watchdog refresh mode. */
typedef enum e_pmic_raa27108x_wdt_kick_mode                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WDT_KICK_BASIC = 0U,                      ///< Basic windowed refresh.
    PMIC_RAA27108X_WDT_KICK_4QA,                             ///< Four-question challenge-response.
    PMIC_RAA27108X_WDT_KICK_16QA,                            ///< Sixteen-question challenge-response.
} pmic_raa27108x_wdt_kick_mode_t;

/** Watchdog counter tick period. */
typedef enum e_pmic_raa27108x_wdt_tick                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WDT_TICK_10_US = 0U,                      ///< 10 us tick.
    PMIC_RAA27108X_WDT_TICK_100_US,                          ///< 100 us tick.
    PMIC_RAA27108X_WDT_TICK_1_MS,                            ///< 1 ms tick.
    PMIC_RAA27108X_WDT_TICK_10_MS,                           ///< 10 ms tick.
    PMIC_RAA27108X_WDT_TICK_100_MS,                          ///< 100 ms tick.
    PMIC_RAA27108X_WDT_TICK_1_S,                             ///< 1 s tick.
} pmic_raa27108x_wdt_tick_t;

/** Watchdog LFSR update mode. */
typedef enum e_pmic_raa27108x_wdt_lfsr_mode_cfg              /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WDT_LFSR_RANDOM = 0U,                     ///< Pseudo-random questions.
    PMIC_RAA27108X_WDT_LFSR_INCREMENTING,                    ///< Sequential questions.
} pmic_raa27108x_wdt_lfsr_mode_cfg_t;

/** Output pull-down state. */
typedef enum e_pmic_raa27108x_output_pulldown                /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_OUTPUT_PULLDOWN_DISABLE = 0,              ///< Pull-down disabled.
    PMIC_RAA27108X_OUTPUT_PULLDOWN_ENABLE  = 1               ///< Pull-down enabled.
} pmic_raa27108x_output_pulldown_t;

/** Power-good output state. */
typedef enum e_pmic_raa27108x_pg                             /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_PG_DISABLE = 0,                           ///< Power-good output disabled.
    PMIC_RAA27108X_PG_ENABLE  = 1                            ///< Power-good output enabled.
} pmic_raa27108x_pg_t;

/** VMONB monitor state. */
typedef enum e_pmic_raa27108x_vmonb_enable                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VMONB_DISABLE = 0,                        ///< VMONB monitoring disabled.
    PMIC_RAA27108X_VMONB_ENABLE  = 1                         ///< VMONB monitoring enabled.
} pmic_raa27108x_vmonb_enable_t;

/** VMONB monitoring period. */
typedef enum e_pmic_raa27108x_vmonb_timer                    /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VMONB_TIMER_IGNORED = 0,                  ///< VMONB input ignored.

    PMIC_RAA27108X_VMONB_TIMER_227_NS     = 1,               ///< 227 ns.
    PMIC_RAA27108X_VMONB_TIMER_455_NS     = 2,               ///< 455 ns.
    PMIC_RAA27108X_VMONB_TIMER_909_NS     = 3,               ///< 909 ns.
    PMIC_RAA27108X_VMONB_TIMER_1_818_US   = 4,               ///< 1.818 us.
    PMIC_RAA27108X_VMONB_TIMER_3_636_US   = 5,               ///< 3.636 us.
    PMIC_RAA27108X_VMONB_TIMER_7_273_US   = 6,               ///< 7.273 us.
    PMIC_RAA27108X_VMONB_TIMER_14_454_US  = 7,               ///< 14.454 us.
    PMIC_RAA27108X_VMONB_TIMER_29_091_US  = 8,               ///< 29.091 us.
    PMIC_RAA27108X_VMONB_TIMER_58_182_US  = 9,               ///< 58.182 us.
    PMIC_RAA27108X_VMONB_TIMER_116_364_US = 10,              ///< 116.364 us.
    PMIC_RAA27108X_VMONB_TIMER_232_7_US   = 11,              ///< 232.7 us.
    PMIC_RAA27108X_VMONB_TIMER_465_5_US   = 12,              ///< 465.5 us.
    PMIC_RAA27108X_VMONB_TIMER_930_9_US   = 13,              ///< 930.9 us.
    PMIC_RAA27108X_VMONB_TIMER_1_8629_MS  = 14,              ///< 1.8629 ms.
    PMIC_RAA27108X_VMONB_TIMER_3_724_MS   = 15,              ///< 3.724 ms.
    PMIC_RAA27108X_VMONB_TIMER_7_45_MS    = 16,              ///< 7.45 ms.
    PMIC_RAA27108X_VMONB_TIMER_14_89_MS   = 17,              ///< 14.89 ms.
    PMIC_RAA27108X_VMONB_TIMER_29_79_MS   = 18,              ///< 29.79 ms.
    PMIC_RAA27108X_VMONB_TIMER_59_58_MS   = 19,              ///< 59.58 ms.
    PMIC_RAA27108X_VMONB_TIMER_119_2_MS   = 20,              ///< 119.2 ms.
    PMIC_RAA27108X_VMONB_TIMER_238_3_MS   = 21,              ///< 238.3 ms.
    PMIC_RAA27108X_VMONB_TIMER_476_6_MS   = 22               ///< 476.6 ms.
} pmic_raa27108x_vmonb_timer_t;

/** COREMON monitor state. */
typedef enum e_pmic_raa27108x_coremon_enable                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_COREMON_DISABLE = 0,                      ///< COREMON disabled.
    PMIC_RAA27108X_COREMON_ENABLE  = 1                       ///< COREMON enabled.
} pmic_raa27108x_coremon_enable_t;                           /* PRQA S 1535 # Advisory R-2.3 */

/** COREMON over-voltage warning threshold. */
typedef enum e_pmic_raa27108x_coremon_ov_warn                /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_OV_WARN_4  = 0,                           ///< 4 percent.
    PMIC_RAA27108X_OV_WARN_8  = 1,                           ///< 8 percent.
    PMIC_RAA27108X_OV_WARN_12 = 2                            ///< 12 percent.
} pmic_raa27108x_coremon_ov_warn_t;                          /* PRQA S 1535 # Advisory R-2.3 */

/** COREMON under-voltage warning threshold. */
typedef enum e_pmic_raa27108x_coremon_uv_warn                /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_UV_WARN_M4  = 0,                          ///< -4 percent.
    PMIC_RAA27108X_UV_WARN_M8  = 1,                          ///< -8 percent.
    PMIC_RAA27108X_UV_WARN_M12 = 2                           ///< -12 percent.
} pmic_raa27108x_coremon_uv_warn_t;                          /* PRQA S 1535 # Advisory R-2.3 */

/** COREMON severe over-voltage threshold. */
typedef enum e_pmic_raa27108x_coremon_ov_severe              /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_OV_SEV_10 = 0,                            ///< 10 percent.
    PMIC_RAA27108X_OV_SEV_14 = 1                             ///< 14 percent.
} pmic_raa27108x_coremon_ov_severe_t;                        /* PRQA S 1535 # Advisory R-2.3 */

/** COREMON severe under-voltage threshold. */
typedef enum e_pmic_raa27108x_coremon_uv_severe              /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_UV_SEV_M10 = 0,                           ///< -10 percent.
    PMIC_RAA27108X_UV_SEV_M14 = 1                            ///< -14 percent.
} pmic_raa27108x_coremon_uv_severe_t;                        /* PRQA S 1535 # Advisory R-2.3 */

/** DCDC switching frequency. */
typedef enum e_pmic_raa27108x_dcdc_freq                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_DCDC_FREQ_440KHZ = 0,                     ///< 440 kHz.
    PMIC_RAA27108X_DCDC_FREQ_2_2MHZ = 1                      ///< 2.2 MHz.
} pmic_raa27108x_dcdc_freq_t;                                /* PRQA S 1535 # Advisory R-2.3 */

/** DCDC spread spectrum mode. */
typedef enum e_pmic_raa27108x_spread                         /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SPREAD_DISABLED    = 0,                   ///< Spread spectrum disabled.
    PMIC_RAA27108X_SPREAD_TWO_SLOPE   = 1,                   ///< Two-slope modulation.
    PMIC_RAA27108X_SPREAD_RANDOM_1_8  = 2,                   ///< Random dwell from 1 to 8 cycles.
    PMIC_RAA27108X_SPREAD_RANDOM_4_32 = 3,                   ///< Random dwell from 4 to 32 cycles.
    PMIC_RAA27108X_SPREAD_TRIANGULAR  = 4,                   ///< Triangular modulation.
    PMIC_RAA27108X_SPREAD_FIXED_4     = 5,                   ///< Fixed dwell of 4 cycles.
    PMIC_RAA27108X_SPREAD_FIXED_8     = 6,                   ///< Fixed dwell of 8 cycles.
    PMIC_RAA27108X_SPREAD_FIXED_24    = 7                    ///< Fixed dwell of 24 cycles.
} pmic_raa27108x_spread_t;                                   /* PRQA S 1535 # Advisory R-2.3 */

/** Device reset mode. */
typedef enum e_pmic_raa27108x_reset_mode                     /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_RESET_SOFT = 0,                           ///< Software reset.
    PMIC_RAA27108X_RESET_HARD = 1,                           ///< Hardware reset.
    PMIC_RAA27108X_RESET_PMIC = 2                            ///< PMIC reset.
} pmic_raa27108x_reset_mode_t;                               /* PRQA S 1535 # Advisory R-2.3 */

/** EOT counter rate. */
typedef enum e_pmic_raa27108x_eot_rate                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_EOT_RATE_1HZ   = 0,                       ///< 1 Hz.
    PMIC_RAA27108X_EOT_RATE_32KHZ = 1                        ///< 32.768 kHz.
} pmic_raa27108x_eot_rate_t;

/** EOT reset command. */
typedef enum e_pmic_raa27108x_eot_reset                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_EOT_RESET_NO_ACTION = 0,                  ///< No reset request.
    PMIC_RAA27108X_EOT_RESET_SET       = 1                   ///< Reset EOT counter.
} pmic_raa27108x_eot_reset_t;                                /* PRQA S 1535 # Advisory R-2.3 */

/** EOT counter state. */
typedef enum e_pmic_raa27108x_eot_enable                     /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_EOT_DISABLE = 0,                          ///< EOT disabled.
    PMIC_RAA27108X_EOT_ENABLE  = 1                           ///< EOT enabled.
} pmic_raa27108x_eot_enable_t;                               /* PRQA S 1535 # Advisory R-2.3 */

/** Action taken when the count-down timer alarm occurs. */
typedef enum e_pmic_raa27108x_eot_cd_action                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_EOT_CD_ACTION_NONE          = 0U,         ///< No state change.
    PMIC_RAA27108X_EOT_CD_ACTION_EXIT_DEEPSTOP = 1U,         ///< Exit DeepSTOP.
    PMIC_RAA27108X_EOT_CD_ACTION_EXIT_PSTBY    = 2U,         ///< Exit PSTBY.
    PMIC_RAA27108X_EOT_CD_ACTION_EXIT_EOT_ONLY = 3U          ///< Exit EOT_ONLY.
} pmic_raa27108x_eot_cd_action_t;

/** Action taken when the EOT power-down alarm occurs. */
typedef enum e_pmic_raa27108x_eot_pd_action                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_EOT_PD_ACTION_NONE           = 0U,        ///< No state change.
    PMIC_RAA27108X_EOT_PD_ACTION_ENTER_DEEPSTOP = 1U,        ///< Enter DeepSTOP.
    PMIC_RAA27108X_EOT_PD_ACTION_ENTER_PSTBY    = 2U,        ///< Enter PSTBY.
    PMIC_RAA27108X_EOT_PD_ACTION_ENTER_EOT_ONLY = 3U         ///< Enter EOT_ONLY.
} pmic_raa27108x_eot_pd_action_t;

/** Action taken when the EOT wake-up alarm occurs. */
typedef enum e_pmic_raa27108x_eot_wu_action                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_EOT_WU_ACTION_NONE          = 0U,         ///< No state change.
    PMIC_RAA27108X_EOT_WU_ACTION_EXIT_DEEPSTOP = 1U,         ///< Exit DeepSTOP.
    PMIC_RAA27108X_EOT_WU_ACTION_EXIT_PSTBY    = 2U,         ///< Exit PSTBY.
    PMIC_RAA27108X_EOT_WU_ACTION_EXIT_EOT_ONLY = 3U          ///< Exit EOT_ONLY.
} pmic_raa27108x_eot_wu_action_t;

/** PMIC pin override mode. */
typedef enum e_pmic_raa27108x_pin_mode                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_PIN_MODE_TRANSPARENT = 0,                 ///< Follow the external pin.
    PMIC_RAA27108X_PIN_MODE_HOLD,                            ///< Hold the latched level.
    PMIC_RAA27108X_PIN_MODE_INOUT_SET_TO_LOW,                ///< Force low.
    PMIC_RAA27108X_PIN_MODE_INOUT_SET_TO_HIGH                ///< Force high.
} pmic_raa27108x_pin_mode_t;                                 /* PRQA S 1535 # Advisory R-2.3 */

/** PMIC power sequencer state.*/
typedef enum e_pmic_raa27108x_sequencer_state                /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SEQUENCER_STATE_OFF                = 0U,  ///< Waiting for WAKE.
    PMIC_RAA27108X_SEQUENCER_STATE_START_DCDC1        = 1U,  ///< VCC is powered and DCDC1 is in its startup phase
    PMIC_RAA27108X_SEQUENCER_STATE_EOT_ONLY           = 2U,  ///< PMIC is in EOT_ONLY (End-Of-Test only) state
    PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP           = 3U,  ///< DCDC2 and LDO1..LDO4 are in their startup phase
    PMIC_RAA27108X_SEQUENCER_STATE_REGS_UP            = 4U,  ///< All regulators are up and running (ACTIVE)
    PMIC_RAA27108X_SEQUENCER_STATE_POWER_DN           = 5U,  ///< All regulators are being shut down in sequence
    PMIC_RAA27108X_SEQUENCER_STATE_DEEP_STOP          = 6U,  ///< PMIC is in DeepSTOP state
    PMIC_RAA27108X_SEQUENCER_STATE_PSTBY_DN           = 7U,  ///< Shutting down rails except DCDC1.
    PMIC_RAA27108X_SEQUENCER_STATE_PSTBY              = 8U,  ///< PMIC is in PSTBY (power standby) state
    PMIC_RAA27108X_SEQUENCER_STATE_FAULT_REG          = 10U, ///< Waiting before fault restart.
    PMIC_RAA27108X_SEQUENCER_STATE_FAULTED            = 11U, ///< Faulted latch-off state (Case 2 fault response)
    PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_OFF        = 12U, ///< Ready to restart from a faulted condition
    PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_0 = 13U, ///< Loading DeepSTOP exit timing.
    PMIC_RAA27108X_SEQUENCER_STATE_POWER_UP_FROM_DS_1 = 14U, ///< Rails wake up from DeepSTOP in sequence
    PMIC_RAA27108X_SEQUENCER_STATE_FAULTED_DN         = 15U, ///< Rails are being shut down in sequence after a fault
} pmic_raa27108x_sequencer_state_t;

/** FuSa monitor state. Values match FUSA_STATE.FUSA_STATE. */
typedef enum e_pmic_raa27108x_fusa_state                     /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_FUSA_STATE_OFF              = 0U,         ///< FuSa monitors are off
    PMIC_RAA27108X_FUSA_STATE_STARTUP_MON      = 1U,         ///< FuSa monitors are starting up
    PMIC_RAA27108X_FUSA_STATE_SYSTEM_SELF_TEST = 2U,         ///< PMIC is in System Self-Test state
    PMIC_RAA27108X_FUSA_STATE_VMON_DETECT      = 3U,         ///< PMIC is in VMON detect state
    PMIC_RAA27108X_FUSA_STATE_ACTIVE           = 6U,         ///< PMIC is in ACTIVE state (monitors fully operational)
    PMIC_RAA27108X_FUSA_STATE_DEEPSTOP         = 7U,         ///< PMIC is in DeepSTOP state
} pmic_raa27108x_fusa_state_t;

/** VMONB wait control for RSTB release. */
typedef enum e_pmic_raa27108x_vmonb_rstb_ctrl                /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VMONB_RSTB_CTRL_NOT_WAIT = 0U,            ///< Do not wait for VMONB/RSTB assertion
    PMIC_RAA27108X_VMONB_RSTB_CTRL_WAIT,                     ///< Wait for VMONB/RSTB assertion before proceeding
} pmic_raa27108x_vmonb_rstb_ctrl_t;

/** ERRB monitoring period source. */
typedef enum e_pmic_raa27108x_errb_used_per                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_ERRB_USED_PER1 = 0U,                      ///< ERRB uses monitoring period 1
    PMIC_RAA27108X_ERRB_USED_PER2,                           ///< ERRB uses monitoring period 2
} pmic_raa27108x_errb_used_per_t;                            /* PRQA S 1535 # Advisory R-2.3 */

/** VMONB monitoring period in use (VMONB_CTRL2.VMONB_PER_USED). VMONB has no mode bit, PER2 is selected by writing
 * VMONB_CTRL2. */
typedef enum e_pmic_raa27108x_vmonb_used_per                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VMONB_USED_PER1 = 0U,                     ///< VMONB uses monitoring period 1 (OPT_VMONB_PER1)
    PMIC_RAA27108X_VMONB_USED_PER2,                          ///< VMONB uses monitoring period 2 (VMONB_PER2)
} pmic_raa27108x_vmonb_used_per_t;                           /* PRQA S 1535 # Advisory R-2.3 */

/** ERRB detection mode. */
typedef enum e_pmic_raa27108x_errb_mode                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_ERRB_MODE_LEVEL = 0U,                     ///< OPT_ERRB_MODE = 0: Mode 0, low level. ERRB uses PER1 (OPT_ERRB_PER1)
    PMIC_RAA27108X_ERRB_MODE_EDGES,                          ///< OPT_ERRB_MODE = 1: Mode 1, rising edge + first kick. ERRB uses PER2 (ERRB_PER2) only
} pmic_raa27108x_errb_mode_t;

/** DeepSTOP exit BIST selection. */
typedef enum e_pmic_raa27108x_ds_exit_bist                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_DS_EXIT_BIST_KEEP = 0U,                   ///< 0x207 not written in R_PMIC_Open: keep the device (OTP / raw OPT shadow) value
    PMIC_RAA27108X_DS_EXIT_BIST_ENABLE,                      ///< OPT_DS_EXIT_BIST = 1: execute LBIST on DeepSTOP exit
    PMIC_RAA27108X_DS_EXIT_BIST_DISABLE,                     ///< OPT_DS_EXIT_BIST = 0: skip LBIST on DeepSTOP exit
} pmic_raa27108x_ds_exit_bist_t;                             /* PRQA S 1535 # Advisory R-2.3 */

/** LDO3/LDO4 operating mode applied in R_PMIC_Open (OPT_DEV_MODE1.OPT_LDO3_MODE / OPT_LDO4_MODE, PMIC_REQ_027). */
typedef enum e_pmic_raa27108x_ldo_mode_cfg                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_LDO_MODE_KEEP = 0U,                       ///< Not written in R_PMIC_Open: keep the device (OTP / raw OPT shadow) value
    PMIC_RAA27108X_LDO_MODE_TRACKER,                         ///< OPT_LDOx_MODE = 0: Tracker mode (output tracks VTRx)
    PMIC_RAA27108X_LDO_MODE_LDO,                             ///< OPT_LDOx_MODE = 1: standalone LDO mode (OPT_VOUT is used)
} pmic_raa27108x_ldo_mode_cfg_t;                             /* PRQA S 1535 # Advisory R-2.3 */

/** SST timer kick requirement applied in Open. */
typedef enum e_pmic_raa27108x_sst_kick_cfg                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_KICK_KEEP = 0U,                       ///< Not written in R_PMIC_Open: keep the device (OTP / raw OPT shadow) value
    PMIC_RAA27108X_SST_KICK_NOT_REQUIRED,                    ///< OPT_USE_SST_KICK = 0: EXIT_SST kick not required to enter ACTIVE
    PMIC_RAA27108X_SST_KICK_REQUIRED,                        ///< OPT_USE_SST_KICK = 1: EXIT_SST kick required, otherwise remain in INIT
} pmic_raa27108x_sst_kick_cfg_t;                             /* PRQA S 1535 # Advisory R-2.3 */

/** SST timeout applied in Open. */
typedef enum e_pmic_raa27108x_sst_timeout_cfg                /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_TIMEOUT_KEEP = 0U,                    ///< Not written in R_PMIC_Open: keep the device (OTP / raw OPT shadow) value
    PMIC_RAA27108X_SST_TIMEOUT_64MS,                         ///< OPT_SST_TIMEOUT = 0: 64 ms
    PMIC_RAA27108X_SST_TIMEOUT_128MS,                        ///< OPT_SST_TIMEOUT = 1: 128 ms
    PMIC_RAA27108X_SST_TIMEOUT_256MS,                        ///< OPT_SST_TIMEOUT = 2: 256 ms
    PMIC_RAA27108X_SST_TIMEOUT_512MS,                        ///< OPT_SST_TIMEOUT = 3: 512 ms
    PMIC_RAA27108X_SST_TIMEOUT_1024MS,                       ///< OPT_SST_TIMEOUT = 4: 1024 ms
    PMIC_RAA27108X_SST_TIMEOUT_4096MS,                       ///< OPT_SST_TIMEOUT = 5: 4096 ms
    PMIC_RAA27108X_SST_TIMEOUT_32768MS,                      ///< OPT_SST_TIMEOUT = 6: 32.768 s
    PMIC_RAA27108X_SST_TIMEOUT_65535MS,                      ///< OPT_SST_TIMEOUT = 7: 65.535 s
} pmic_raa27108x_sst_timeout_cfg_t;                          /* PRQA S 1535 # Advisory R-2.3 */

/** SST fault response applied in Open. */
typedef enum e_pmic_raa27108x_sst_resp_cfg                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_RESP_CFG_KEEP = 0U,                   ///< Not written in R_PMIC_Open: keep the device (OTP / raw OPT shadow) value
    PMIC_RAA27108X_SST_RESP_CFG_IGNORE,                      ///< OPT_SST_RESP = 0: Ignore
    PMIC_RAA27108X_SST_RESP_CFG_CASE1,                       ///< OPT_SST_RESP = 1: Follow Case 1 response
    PMIC_RAA27108X_SST_RESP_CFG_CASE2,                       ///< OPT_SST_RESP = 2: Follow Case 2 response
    PMIC_RAA27108X_SST_RESP_CFG_CASE3,                       ///< OPT_SST_RESP = 3: Follow Case 3 response
} pmic_raa27108x_sst_resp_cfg_t;                             /* PRQA S 1535 # Advisory R-2.3 */

/** WDENB pin control of the SST timer applied in Open. */
typedef enum e_pmic_raa27108x_sst_wdenb_cfg                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_WDENB_KEEP = 0U,                      ///< Not written in R_PMIC_Open: keep the device (OTP / raw OPT shadow) value
    PMIC_RAA27108X_SST_WDENB_CAN_DISABLE,                    ///< OPT_SST_WDENB_CTRL = 0: WDENB high at SST entry disables the SST timer
    PMIC_RAA27108X_SST_WDENB_CANNOT_DISABLE,                 ///< OPT_SST_WDENB_CTRL = 1: WDENB pin cannot disable the SST timer
} pmic_raa27108x_sst_wdenb_cfg_t;                            /* PRQA S 1535 # Advisory R-2.3 */
/** SST SPI safety check: dummy SPI transactions run by raa27108x_sst_check before EXIT_SST (PMIC_REQ_029). */
typedef enum e_pmic_raa27108x_sst_spi_check                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_SPI_CHECK_DISABLE = 0U,               ///< No dummy SPI transaction in SST
    PMIC_RAA27108X_SST_SPI_CHECK_ENABLE,                     ///< Run at every SST exit, including DeepSTOP exit
    PMIC_RAA27108X_SST_SPI_CHECK_SKIP_DS_EXIT,               ///< Run at every SST exit except DeepSTOP exit
} pmic_raa27108x_sst_spi_check_t;

/** SST BIST / register CRC check run by raa27108x_sst_check before EXIT_SST (PMIC_REQ_089, PMIC_REQ_030). */
typedef enum e_pmic_raa27108x_sst_bist_check                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_BIST_CHECK_DISABLE = 0U,              ///< No BIST / register CRC check in SST
    PMIC_RAA27108X_SST_BIST_CHECK_ENABLE,                    ///< ABIST/LBIST result (INIT) and CRC_RECHECK_FAULT_RECORD checked before EXIT_SST
} pmic_raa27108x_sst_bist_check_t;

/** SST R/W register parity check run by raa27108x_sst_check before EXIT_SST (PMIC_REQ_030). */
typedef enum e_pmic_raa27108x_sst_parity_check               /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_PARITY_CHECK_DISABLE = 0U,            ///< No register parity check in SST
    PMIC_RAA27108X_SST_PARITY_CHECK_ENABLE,                  ///< FAULT_STATUS_7.RW_REG_FAULT_RECORD must be 0 before EXIT_SST
    PMIC_RAA27108X_SST_PARITY_CHECK_SELF_TEST,               ///< Parity self-test at every SST (MON_TEST force fail, Case 0 forced + restored) + RW_REG_FAULT_RECORD check
} pmic_raa27108x_sst_parity_check_t;

/** RSTB startup counter check in Open. */
typedef enum e_pmic_raa27108x_rstb_cnt_check                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_RSTB_CNT_CHECK_DISABLE = 0U,              ///< RSTB_CNT is not read
    PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE,                    ///< RSTB_CNT is read and compared with rstb_cnt_max
    PMIC_RAA27108X_RSTB_CNT_CHECK_ENABLE_CLEAR,              ///< RSTB_CNT is read, compared, then cleared (RSTB_CNT_CLR, once per power cycle)
} pmic_raa27108x_rstb_cnt_check_t;

/** Rail power-good check in SST (PG_STATUS 0x05, PMIC_REQ_077). */
typedef enum e_pmic_raa27108x_sst_rail_pg_check              /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_RAIL_PG_CHECK_DISABLE = 0U,           ///< No rail power-good check in SST
    PMIC_RAA27108X_SST_RAIL_PG_CHECK_ENABLE,                 ///< DCDC1, LDO0 and every sequenced rail must be power good before EXIT_SST
} pmic_raa27108x_sst_rail_pg_check_t;

/** Host message counter check in rm_pmic_raa27108x_write (PMIC_REQ_081). */
typedef enum e_pmic_raa27108x_host_msgcnt_check              /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_HOST_MSGCNT_CHECK_DISABLE = 0U,           ///< HOST_MSGCNT is not checked
    PMIC_RAA27108X_HOST_MSGCNT_CHECK_ENABLE,                 ///< HOST_MSGCNT must increase by 2 with automatic secure unlock, otherwise by 1
} pmic_raa27108x_host_msgcnt_check_t;

/** Fault response selection for one OPT_FLT_RESPx field (Case 0-3). KEEP = field not written in R_PMIC_Open. */
typedef enum e_pmic_raa27108x_flt_resp                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_FLT_RESP_KEEP = 0U,                       ///< Field not written: keep the device (OTP) value
    PMIC_RAA27108X_FLT_RESP_CASE0,                           ///< Field = 0: Case 0, fault ignored
    PMIC_RAA27108X_FLT_RESP_CASE1,                           ///< Field = 1: follow Case 1 response
    PMIC_RAA27108X_FLT_RESP_CASE2,                           ///< Field = 2: follow Case 2 response
    PMIC_RAA27108X_FLT_RESP_CASE3,                           ///< Field = 3: follow Case 3 response
} pmic_raa27108x_flt_resp_t;

/** Shutdown-on-fault bit selection (OPT_FLT_SHDN1 / OPT_FLT_SHDN2). KEEP = bit not written in R_PMIC_Open. */
typedef enum e_pmic_raa27108x_tsd_shdn                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_TSD_SHDN_KEEP = 0U,                       ///< Bit not written: keep the device (OTP) value
    PMIC_RAA27108X_TSD_SHDN_IGNORE,                          ///< Bit = 0: ignore the fault (no rail shutdown)
    PMIC_RAA27108X_TSD_SHDN_SHUTDOWN,                        ///< Bit = 1: shut down the regulator on the fault (re-enable by SPI)
} pmic_raa27108x_tsd_shdn_t;

/** Fault response selection for a 1-bit OPT_FLT_RESPx field coded Case 0 / Case 1 (xxx_WARN_UVOV_RESP). */
typedef enum e_pmic_raa27108x_flt_resp_1bit                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_FLT_RESP_1BIT_KEEP = 0U,                  ///< Bit not written: keep the device (OTP) value
    PMIC_RAA27108X_FLT_RESP_1BIT_CASE0,                      ///< Bit = 0: Case 0, fault ignored
    PMIC_RAA27108X_FLT_RESP_1BIT_CASE1,                      ///< Bit = 1: follow Case 1 response
} pmic_raa27108x_flt_resp_1bit_t;

/** Fault response selection for fields that support only Case 2 or Case 3. */
typedef enum e_pmic_raa27108x_flt_resp_c23                   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_FLT_RESP_C23_KEEP = 0U,                   ///< Field not written: keep the device (OTP) value
    PMIC_RAA27108X_FLT_RESP_C23_CASE2,                       ///< Follow Case 2 response
    PMIC_RAA27108X_FLT_RESP_C23_CASE3,                       ///< Follow Case 3 response
} pmic_raa27108x_flt_resp_c23_t;

/** Fault response field index used by p_fault_resp_cfg. */
typedef enum e_pmic_raa27108x_flt_resp_field                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_FLT_RESP_FIELD_VBAT_UVLO = 0U,            ///< OPT_FLT_RESP1 0x120 OPT_VBAT_BELOW_2P5V_FLT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_REG_CHK,                   ///< OPT_FLT_RESP1 0x120 OPT_REG_CHK_FLT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_SYSCLK,                    ///< OPT_FLT_RESP1 0x120 OPT_SYSCLK_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_ERRB,                      ///< OPT_FLT_RESP1 0x120 OPT_ERRB_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_VMONB,                     ///< OPT_FLT_RESP1 0x120 OPT_VMONB_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_VDDIO,                     ///< OPT_FLT_RESP2 0x121 OPT_VDDIO_FLT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_OC2,                 ///< OPT_FLT_RESP2 0x121 OPT_DCDC1_OC2_RESP (ASIL-D only)
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_SEV,                 ///< OPT_FLT_RESP2 0x121 OPT_DCDC1_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC1_WARN,                ///< OPT_FLT_RESP2 0x121 OPT_DCDC1_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_SEV,                 ///< OPT_FLT_RESP3 0x122 OPT_DCDC2_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_WARN,                ///< OPT_FLT_RESP3 0x122 OPT_DCDC2_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_SEV,                  ///< OPT_FLT_RESP4 0x123 OPT_LDO2_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_WARN,                 ///< OPT_FLT_RESP4 0x123 OPT_LDO2_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_SEV,                  ///< OPT_FLT_RESP4 0x123 OPT_LDO1_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_WARN,                 ///< OPT_FLT_RESP4 0x123 OPT_LDO1_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_SEV,                  ///< OPT_FLT_RESP5 0x124 OPT_LDO4_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_WARN,                 ///< OPT_FLT_RESP5 0x124 OPT_LDO4_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_SEV,                  ///< OPT_FLT_RESP5 0x124 OPT_LDO3_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_WARN,                 ///< OPT_FLT_RESP5 0x124 OPT_LDO3_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_TSD,                       ///< OPT_FLT_RESP6 0x125 OPT_TSD_FUSA_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_OC2,                 ///< OPT_FLT_RESP6 0x125 OPT_DCDC2_OC2_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_ARCH_MON,                  ///< OPT_FLT_RESP6 0x125 OPT_ARCH_MON_FLT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_SEV_UV,            ///< OPT_FLT_RESP7 0x126 OPT_COREMON_SEV_UV_RESP (ASIL-D only)
    PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_SEV_OV,            ///< OPT_FLT_RESP7 0x126 OPT_COREMON_SEV_OV_RESP (ASIL-D only)
    PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_WARN_UV,           ///< OPT_FLT_RESP7 0x126 OPT_COREMON_UV_RESP (ASIL-D only)
    PMIC_RAA27108X_FLT_RESP_FIELD_COREMON_WARN_OV,           ///< OPT_FLT_RESP7 0x126 OPT_COREMON_OV_RESP (ASIL-D only)
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO0_SEV,                  ///< OPT_FLT_RESP8 0x127 OPT_LDO0_SEV_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO0_WARN,                 ///< OPT_FLT_RESP8 0x127 OPT_LDO0_WARN_UVOV_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_SSPB,                      ///< OPT_FLT_RESP8 0x127 OPT_SSPB_FLT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_RSTB,                      ///< OPT_FLT_RESP8 0x127 OPT_RSTB_FLT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_TSD_SHDN,             ///< OPT_FLT_SHDN1 0x128 OPT_LDO4_TSD_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_TSD_SHDN,             ///< OPT_FLT_SHDN1 0x128 OPT_LDO3_TSD_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_SEV_SHDN,            ///< OPT_FLT_SHDN1 0x128 OPT_DCDC2_SEV_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_DCDC2_WARN_SHDN,           ///< OPT_FLT_SHDN1 0x128 OPT_DCDC2_WARN_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_SEV_SHDN,             ///< OPT_FLT_SHDN2 0x129 OPT_LDO4_SEV_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO4_WARN_SHDN,            ///< OPT_FLT_SHDN2 0x129 OPT_LDO4_WARN_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_SEV_SHDN,             ///< OPT_FLT_SHDN2 0x129 OPT_LDO3_SEV_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO3_WARN_SHDN,            ///< OPT_FLT_SHDN2 0x129 OPT_LDO3_WARN_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_SEV_SHDN,             ///< OPT_FLT_SHDN2 0x129 OPT_LDO2_SEV_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO2_WARN_SHDN,            ///< OPT_FLT_SHDN2 0x129 OPT_LDO2_WARN_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_SEV_SHDN,             ///< OPT_FLT_SHDN2 0x129 OPT_LDO1_SEV_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_LDO1_WARN_SHDN,            ///< OPT_FLT_SHDN2 0x129 OPT_LDO1_WARN_UVOV_SHDN
    PMIC_RAA27108X_FLT_RESP_FIELD_MANUAL_FAULT,              ///< FAULT_RESP9 0x12A MANUAL_FAULT_RESP
    PMIC_RAA27108X_FLT_RESP_FIELD_MAX,                       ///< Number of fault response fields
} pmic_raa27108x_flt_resp_field_t;

/** Power sequencer startup slot (OPT_SLOT_DCDC / OPT_SLOT_LDO). KEEP = field not written in R_PMIC_Open. */
typedef enum e_pmic_raa27108x_seq_slot                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SEQ_SLOT_KEEP = 0U,                       ///< Field not written: keep the device (OTP) value
    PMIC_RAA27108X_SEQ_SLOT_0,                               ///< Field = 0: Slot 0
    PMIC_RAA27108X_SEQ_SLOT_1,                               ///< Field = 1: Slot 1
    PMIC_RAA27108X_SEQ_SLOT_2,                               ///< Field = 2: Slot 2
    PMIC_RAA27108X_SEQ_SLOT_3,                               ///< Field = 3: Slot 3
} pmic_raa27108x_seq_slot_t;

/** Delay between two power sequencer slots (OPT_SLOT_TIME). KEEP = field not written in R_PMIC_Open. */
typedef enum e_pmic_raa27108x_slot_time                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SLOT_TIME_KEEP = 0U,                      ///< Field not written: keep the device (OTP) value
    PMIC_RAA27108X_SLOT_TIME_0MS,                            ///< Field = 0: 0 ms
    PMIC_RAA27108X_SLOT_TIME_1MS,                            ///< Field = 1: 1 ms
    PMIC_RAA27108X_SLOT_TIME_2MS,                            ///< Field = 2: 2 ms
    PMIC_RAA27108X_SLOT_TIME_5MS,                            ///< Field = 3: 5 ms
} pmic_raa27108x_slot_time_t;

/** ERRB input monitoring period. */
typedef enum e_pmic_raa27108x_mon_per                        /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_MON_PER_INPUT_IGNORED = 0U,               ///< ERRB input ignored

    PMIC_RAA27108X_MON_PER_227_NS = 1U,                      ///< 227 ns
    PMIC_RAA27108X_MON_PER_455_NS = 2U,                      ///< 455 ns
    PMIC_RAA27108X_MON_PER_909_NS = 3U,                      ///< 909 ns

    PMIC_RAA27108X_MON_PER_1_818_US  = 4U,                   ///< 1.818 us
    PMIC_RAA27108X_MON_PER_3_636_US  = 5U,                   ///< 3.636 us
    PMIC_RAA27108X_MON_PER_7_273_US  = 6U,                   ///< 7.273 us
    PMIC_RAA27108X_MON_PER_14_454_US = 7U,                   ///< 14.454 us
    PMIC_RAA27108X_MON_PER_29_091_US = 8U,                   ///< 29.091 us
    PMIC_RAA27108X_MON_PER_58_182_US = 9U,                   ///< 58.182 us

    PMIC_RAA27108X_MON_PER_116_364_US = 10U,                 ///< 116.364 us
    PMIC_RAA27108X_MON_PER_232_7_US   = 11U,                 ///< 232.7 us
    PMIC_RAA27108X_MON_PER_465_5_US   = 12U,                 ///< 465.5 us
    PMIC_RAA27108X_MON_PER_930_9_US   = 13U,                 ///< 930.9 us

    PMIC_RAA27108X_MON_PER_1_8629_MS = 14U,                  ///< 1.8629 ms
    PMIC_RAA27108X_MON_PER_3_724_MS  = 15U,                  ///< 3.724 ms
    PMIC_RAA27108X_MON_PER_7_45_MS   = 16U,                  ///< 7.45 ms
    PMIC_RAA27108X_MON_PER_14_89_MS  = 17U,                  ///< 14.89 ms
    PMIC_RAA27108X_MON_PER_29_79_MS  = 18U,                  ///< 29.79 ms
    PMIC_RAA27108X_MON_PER_59_58_MS  = 19U,                  ///< 59.58 ms
    PMIC_RAA27108X_MON_PER_119_2_MS  = 20U,                  ///< 119.2 ms
    PMIC_RAA27108X_MON_PER_238_3_MS  = 21U,                  ///< 238.3 ms
    PMIC_RAA27108X_MON_PER_476_6_MS  = 22U                   ///< 476.6 ms
} pmic_raa27108x_mon_per_t;

/** Status pin used during state polling. */
typedef enum e_pmic_raa27108x_check_pin                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_CHECK_PIN_VMONB = 0U,                     ///< Poll the VMONB pin
    PMIC_RAA27108X_CHECK_PIN_ERRB,                           ///< Poll the ERRB pin
} pmic_raa27108x_check_pin_t;

/** SST check that failed in the last raa27108x_sst_check run (debug / test information). */
typedef enum e_pmic_raa27108x_sst_fail                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_FAIL_NONE = 0U,                       ///< No SST check failed
    PMIC_RAA27108X_SST_FAIL_VMONB,                           ///< VMONB check failed (timeout, PMIC left SST or SPI error)
    PMIC_RAA27108X_SST_FAIL_ERRB,                            ///< ERRB check failed (timeout, PMIC left SST or SPI error)
    PMIC_RAA27108X_SST_FAIL_SPI_COMM,                        ///< SST SPI check: SPI access error
    PMIC_RAA27108X_SST_FAIL_SPI_SAFETY,                      ///< SST SPI check: write data store / message counter / CRC mismatch
    PMIC_RAA27108X_SST_FAIL_SSPB,                            ///< SSPB stayed LOW while the PMIC reports ACTIVE (SST not passed)
    PMIC_RAA27108X_SST_FAIL_BIST,                            ///< SST BIST check: ABIST/LBIST not done or not passed (BIST_DIAG_7)
    PMIC_RAA27108X_SST_FAIL_REG_CRC,                         ///< SST register check: CRC_RECHECK_FAULT_RECORD set (FAULT_STATUS_6)
    PMIC_RAA27108X_SST_FAIL_REG_PARITY,                      ///< SST parity check: RW_REG_FAULT_RECORD set or parity self-test failed (FAULT_STATUS_7 / MON_TEST)
    PMIC_RAA27108X_SST_FAIL_RAIL_PG,                         ///< SST rail check: an expected rail is not power good (PG_STATUS)
} pmic_raa27108x_sst_fail_t;

/** Driver state derived from the sequencer and FuSa states. */
typedef enum e_pmic_raa27108x_state                          /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_STATE_UNKNOWN = 0U,                       ///< PMIC state could not be determined
    PMIC_RAA27108X_STATE_PMIC_OFF,                           ///< PMIC is powered off
    PMIC_RAA27108X_STATE_INIT,                               ///< PMIC is initializing (boot/self-test in progress)
    PMIC_RAA27108X_STATE_ACTIVE,                             ///< PMIC is in ACTIVE state, all configured rails are up
    PMIC_RAA27108X_STATE_DEEPSTOP,                           ///< PMIC is in DeepSTOP low-power state
    PMIC_RAA27108X_STATE_PSTBY,                              ///< PMIC is in PSTBY (power standby) state
    PMIC_RAA27108X_STATE_EOT,                                ///< PMIC is in Engine Off Timer state
    PMIC_RAA27108X_STATE_FAULTED                             ///< PMIC has latched a fault and is no longer operating normally
} pmic_raa27108x_state_t;

/** SST run state. */
typedef enum e_pmic_raa27108x_sst_run_state                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SST_RUN_STATE_STOPPED = 0U,               ///< SST sequence is not running
    PMIC_RAA27108X_SST_RUN_STATE_RUNNING,                    ///< SST sequence is currently running
} pmic_raa27108x_sst_run_state_t;

/** LDO0 state during PMIC shutdown. */
typedef enum e_pmic_raa27108x_off_mode                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_OFF_MODE_LDO0_REMAINS_ON = 0U,            ///< LDO0 keeps supplying its rail while the PMIC is OFF
    PMIC_RAA27108X_OFF_MODE_LDO0_OFF,                        ///< LDO0 is also turned OFF together with the PMIC
} pmic_raa27108x_off_mode_t;

/** Output rail identifiers supported by the RAA27108X PMIC. */
typedef enum e_pmic_raa27108x_output                         /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_OUTPUT_LDO0 = 0U,                         ///< LDO0 output rail
    PMIC_RAA27108X_OUTPUT_LDO1,                              ///< LDO1 output rail
    PMIC_RAA27108X_OUTPUT_LDO2,                              ///< LDO2 output rail
    PMIC_RAA27108X_OUTPUT_LDO3,                              ///< LDO3 output rail (LDO or Tracker mode)
    PMIC_RAA27108X_OUTPUT_LDO4,                              ///< LDO4 output rail (LDO or Tracker mode)
    PMIC_RAA27108X_OUTPUT_DCDC1,                             ///< DCDC1 output rail
    PMIC_RAA27108X_OUTPUT_DCDC2,                             ///< DCDC2 output rail
} pmic_raa27108x_output_t;

/** Configured output voltage for LDO1-4 when operating in LDO mode. */
typedef enum e_pmic_raa27108x_vout                           /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VOUT_3V3 = 0U,                            ///< Output configured to 3.3 V
    PMIC_RAA27108X_VOUT_5V0,                                 ///< Output configured to 5.0 V
    PMIC_RAA27108X_VOUT_NONE,                                ///< Output voltage not applicable (e.g., LDO0/DCDC1/DCDC2)
} pmic_raa27108x_vout_t;

/** Operating mode for LDO3 and LDO4. */
typedef enum e_pmic_raa27108x_vout_mode                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VOUT_MODE_TRACKER = 0U,                   ///< Output operates in tracker mode
    PMIC_RAA27108X_VOUT_MODE_LDO,                            ///< Output operates in standalone LDO mode
} pmic_raa27108x_vout_mode_t;

/** Voltage warning threshold. */
typedef enum e_pmic_raa27108x_warn_thresh                    /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WARN_THRESH_4 = 0U,                       ///< Warning threshold at +/- 4 %
    PMIC_RAA27108X_WARN_THRESH_6,                            ///< Warning threshold at +/- 6 %
    PMIC_RAA27108X_WARN_THRESH_8,                            ///< Warning threshold at +/- 8 %
    PMIC_RAA27108X_WARN_THRESH_12,                           ///< Warning threshold at +/- 12 %
} pmic_raa27108x_warn_thresh_t;                              /* PRQA S 1535 # Advisory R-2.3 */

/** Severe voltage threshold. */
typedef enum e_pmic_raa27108x_sev_thresh                     /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_SEV_THRESH_8 = 0U,                        ///< Severe threshold at +/- 8 %
    PMIC_RAA27108X_SEV_THRESH_10,                            ///< Severe threshold at +/- 10 %
    PMIC_RAA27108X_SEV_THRESH_14,                            ///< Severe threshold at +/- 14 %
} pmic_raa27108x_sev_thresh_t;                               /* PRQA S 1535 # Advisory R-2.3 */

/** DCDC spread spectrum algorithm. */
typedef enum e_pmic_raa27108x_algorithm                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_ALGORITHM_SPREAD_SPECTRUM_DIS   = 0U,     ///< Fixed switching frequency.
    PMIC_RAA27108X_ALGORITHM_TWO_SLOPE_MODULATION  = 1U,     ///< Two-slope modulation.
    PMIC_RAA27108X_ALGORITHM_RANDOM_DWELL_1_8_CYC  = 2U,     ///< Random dwell from 1 to 8 cycles.
    PMIC_RAA27108X_ALGORITHM_RANDOM_DWELL_4_32_CYC = 3U,     ///< Pseudo-random dwell between 4 and 32 cycles
    PMIC_RAA27108X_ALGORITHM_TRIANGULAR_MODULATION = 4U,     ///< Triangular modulation.
    PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_4_CYC     = 5U,     ///< Fixed dwell of 4 cycles with pseudo-random frequency
    PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_8_CYC     = 6U,     ///< Fixed dwell of 8 cycles with pseudo-random frequency
    PMIC_RAA27108X_ALGORITHM_FIXED_DWELL_24_CYC    = 7U,     ///< Fixed dwell of 24 cycles with pseudo-random frequency
} pmic_raa27108x_algorithm_t;

/** AMUX signal selection. Values match AMUX_SEL.AMUX_SEL. */
typedef enum e_pmic_raa27108x_amux_sel                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_AMUX_SEL_DISABLED      = 0U,              ///< AMUX disabled
    PMIC_RAA27108X_AMUX_SEL_VCC_REG_DIV4  = 1U,              ///< VCC 5V regulation voltage / 4
    PMIC_RAA27108X_AMUX_SEL_VCC_SAFE_DIV4 = 2U,              ///< VCC 5V safety voltage / 4

    /* Code 3 is reserved. */
    PMIC_RAA27108X_AMUX_SEL_VREF_REG           = 4U,         ///< 1.200 V VREF regulation voltage
    PMIC_RAA27108X_AMUX_SEL_VREF_SAFE          = 5U,         ///< 1.200 V VREF safety voltage
    PMIC_RAA27108X_AMUX_SEL_GND                = 6U,         ///< GND
    PMIC_RAA27108X_AMUX_SEL_VDDIO_DIV4         = 7U,         ///< VDDIO / 4
    PMIC_RAA27108X_AMUX_SEL_TEMP_SENSOR        = 8U,         ///< On-chip temperature sensor
    PMIC_RAA27108X_AMUX_SEL_VBAT_DIV40         = 9U,         ///< VBAT / 40
    PMIC_RAA27108X_AMUX_SEL_DCDC1_FB_DIV5      = 10U,        ///< DCDC1 feedback voltage / 5
    PMIC_RAA27108X_AMUX_SEL_DCDC2_FB           = 11U,        ///< DCDC2 feedback voltage
    PMIC_RAA27108X_AMUX_SEL_LDO1_VOUT_DIV4     = 12U,        ///< LDO1 VOUT / 4
    PMIC_RAA27108X_AMUX_SEL_LDO2_VOUT_DIV4     = 13U,        ///< LDO2 VOUT / 4
    PMIC_RAA27108X_AMUX_SEL_LDO3_VOUT_DIV4     = 14U,        ///< LDO3 VOUT / 4
    PMIC_RAA27108X_AMUX_SEL_LDO4_VOUT_DIV4     = 15U,        ///< LDO4 VOUT / 4
    PMIC_RAA27108X_AMUX_SEL_VTR34_DIV4         = 16U,        ///< Tracker input VTR3/4 / 4 (last analog code)
    PMIC_RAA27108X_AMUX_SEL_EOT_CLOCK_32768HZ  = 17U,        ///< EOT clock, 32768 Hz (digital output)
    PMIC_RAA27108X_AMUX_SEL_SYSTEM_CLOCK_DIV64 = 18U,        ///< System clock 17.6 MHz / 64 (digital output)

    /* Codes 19..31 are reserved. */
} pmic_raa27108x_amux_sel_t;

/** AMUX output drive. Open-drain applies to digital outputs only. */
typedef enum e_pmic_raa27108x_amux_drive         /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_AMUX_DRIVE_PUSH_PULL  = 0U,   ///< Push-pull drive
    PMIC_RAA27108X_AMUX_DRIVE_OPEN_DRAIN = 1U,   ///< Open-drain drive (digital outputs only)
} pmic_raa27108x_amux_drive_t;

/** Offset correction source for pmic_offset_t::type (amuxGet). */
typedef enum e_pmic_raa27108x_offset_type        /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_OFFSET_TYPE_AMUX_BUFFER = 0U, ///< Stored AMUX buffer offset correction value (OPT_AMUX_BUF_OFFSET).
} pmic_raa27108x_offset_type_t;

/** WDENB output source. */
typedef enum e_pmic_raa27108x_wdenb_source       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WDENB_SOURCE_POWER_GOOD = 0U, ///< Power-good source.
    PMIC_RAA27108X_WDENB_SOURCE_DATA       = 1U, ///< Output is driven from the WDENB_DATA bit
} pmic_raa27108x_wdenb_source_t;

/** WDENB output drive. */
typedef enum e_pmic_raa27108x_wdenb_drive        /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WDENB_DRIVE_PUSH_PULL  = 0U,  ///< Push-pull drive
    PMIC_RAA27108X_WDENB_DRIVE_OPEN_DRAIN = 1U,  ///< Open-drain drive
} pmic_raa27108x_wdenb_drive_t;

/** Pin direction. */
typedef enum e_pmic_raa27108x_pin_cfg_dir        /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_PIN_CFG_DIR_INPUT  = 0U,      ///< Set to input
    PMIC_RAA27108X_PIN_CFG_DIR_OUTPUT = 1U,      ///< Set to output
} pmic_raa27108x_pin_cfg_dir_t;

/** Pin mode config. */
typedef enum e_pmic_raa27108x_pin_cfg_mode       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_PIN_CFG_MODE_MISSION = 0U,    ///< Set to mission mode
    PMIC_RAA27108X_PIN_CFG_MODE_TEST    = 1U,    ///< Set to test mode
} pmic_raa27108x_pin_cfg_mode_t;

/** WAKE pin control. */
typedef enum e_pmic_raa27108x_wake_pin_use       /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_WAKE_PIN_USE_WAKE1 = 0U,
    PMIC_RAA27108X_WAKE_PIN_USE_BOTH,
} pmic_raa27108x_wake_pin_use_t;

/** VDDIO external supply source selection. */
typedef enum e_pmic_raa27108x_vddio_external_source                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_ALWAYS_POWERED = 0U,       ///< VDDIO is always powered externally.
    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO1,                      ///< VDDIO is supplied from LDO1.
    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO2,                      ///< VDDIO is supplied from LDO2.
    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO3,                      ///< VDDIO is supplied from LDO3.
    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_LDO4,                      ///< VDDIO is supplied from LDO4.
    PMIC_RAA27108X_VDDIO_EXTERNAL_SOURCE_DCDC2,                     ///< VDDIO is supplied from DCDC2.
} pmic_raa27108x_vddio_external_source_t;                           /* PRQA S 1535 # Advisory R-2.3 */

/** Output pull-down request flags. */
typedef enum e_pmic_raa27108x_pull_down_flag                        /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_EN  = (1UL << 0),  ///< Enable pull-down on DCDC1 when regulator is off
    PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC1_PULLDOWN_DIS = (1UL << 1),  ///< Disable pull-down on DCDC1 (output floats)
    PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_EN  = (1UL << 2),  ///< Enable pull-down on DCDC2 when regulator is off
    PMIC_RAA27108X_PULL_DOWN_FLAG_DCDC2_PULLDOWN_DIS = (1UL << 3),  ///< Disable pull-down on DCDC2 (output floats)
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_EN   = (1UL << 4),  ///< Enable pull-down on LDO1 when regulator is off
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO1_PULLDOWN_DIS  = (1UL << 5),  ///< Disable pull-down on LDO1 (output floats)
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_EN   = (1UL << 6),  ///< Enable pull-down on LDO2 when regulator is off
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO2_PULLDOWN_DIS  = (1UL << 7),  ///< Disable pull-down on LDO2 (output floats)
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_EN   = (1UL << 8),  ///< Enable pull-down on LDO3 when regulator is off
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO3_PULLDOWN_DIS  = (1UL << 9),  ///< Disable pull-down on LDO3 (output floats)
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_EN   = (1UL << 10), ///< Enable pull-down on LDO4 when regulator is off
    PMIC_RAA27108X_PULL_DOWN_FLAG_LDO4_PULLDOWN_DIS  = (1UL << 11), ///< Disable pull-down on LDO4 (output floats)
} pmic_raa27108x_pull_down_flag_t;                                  /* PRQA S 1535 # Advisory R-2.3 */

/***********************************************************************************************************************
 * Structure definitions
 **********************************************************************************************************************/

/** Protocol resources used by the RAA27108X driver. */
typedef struct st_pmic_raa27108x_protocol                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_transport_instance_t const * p_transport_instance;                                       ///< PMIC transport instance.
    crc_instance_t const            * p_crc_instance;                                             ///< CRC instance used for protocol frames.
    bool crc_enable;                                                                              ///< Protocol CRC state.
    bool crc_error;                                                                               ///< Sticky: a read frame failed the protocol CRC check (cleared by the driver before a check sequence).
} pmic_raa27108x_protocol_t;

/** AMUX pin configuration. */
typedef struct st_pmic_raa27108x_amux_pin_config                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_raa27108x_amux_sel_t   selection;                                                        ///< Signal routed to AMUX.
    pmic_raa27108x_amux_drive_t drive;                                                            ///< AMUX output drive.
} pmic_raa27108x_amux_pin_config_t;

/** Test-mode configuration for INTB, RSTB, and SSPB. */
typedef struct st_pmic_raa27108x_test_pin_config                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    bool test_enable;                                                                             ///< Test-mode state.
    bool test_data;                                                                               ///< Pin level used in test mode.
} pmic_raa27108x_test_pin_config_t;

/** Pull-down request mapping for one regulator output. */
typedef struct st_pmic_raa27108x_pull_down_map_entry                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t enable_flag;                                                                         ///< Request flag that enables the pull-down.
    uint32_t disable_flag;                                                                        ///< Request flag that disables the pull-down.
    uint8_t  reg_mask;                                                                            ///< OPT_PD_CTRL field mask.
} pmic_raa27108x_pull_down_map_entry_t;

/** WDENB pin configuration. */
typedef struct st_pmic_raa27108x_wdenb_pin_config                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_raa27108x_wdenb_source_t source;                                                         ///< WDENB output source.
    pmic_raa27108x_wdenb_drive_t  drive;                                                          ///< WDENB output drive.
    bool data;                                                                                    ///< Level used when source is WDENB_DATA.
} pmic_raa27108x_wdenb_pin_config_t;

/** Voltage monitor thresholds for one output. */
typedef struct st_pmic_raa27108x_vout_thresh_info                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t warn_ov;                                                                              ///< Over-voltage warning threshold.
    uint8_t warn_uv;                                                                              ///< Under-voltage warning threshold.
    uint8_t sev_ov;                                                                               ///< Severe over-voltage threshold.
    uint8_t sev_uv;                                                                               ///< Severe under-voltage threshold.
} pmic_raa27108x_vout_thresh_info_t;

/** Voltage and monitor thresholds for one output. */
typedef struct st_pmic_raa27108x_output_config_voltage                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_raa27108x_vout_t             value;                                                      ///< Output voltage selection.
    pmic_raa27108x_vout_thresh_info_t thresh_info;                                                ///< Voltage monitor thresholds.
} pmic_raa27108x_output_config_voltage_t;                                                         /* PRQA S 1535 # Advisory R-2.3 */

/** Power monitor configuration. */
typedef struct st_pmic_raa27108x_power_cfg                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_raa27108x_output_pulldown_t output_pulldown;                                             ///< Output pull-down state.
    pmic_raa27108x_pg_t              pg_enable;                                                   ///< Power-good output state.
    pmic_raa27108x_vmonb_enable_t    vmonb_enable;                                                ///< VMONB monitor state.
    pmic_raa27108x_vmonb_timer_t     vmonb_timer;                                                 ///< VMONB monitor period.
} pmic_raa27108x_power_cfg_t;                                                                     /* PRQA S 1535 # Advisory R-2.3 */

/** Watchdog settings generated by the configurator. */
typedef struct st_pmic_raa27108x_wdt_generated_cfg                                                /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    pmic_raa27108x_device_variant_t    device_variant;                                            ///< RAA27108X safety variant.
    pmic_raa27108x_wdt_kick_mode_t     kick_mode;                                                 ///< Watchdog refresh mode.
    pmic_raa27108x_wdt_tick_t          fast_tick;                                                 ///< Lower window tick.
    pmic_raa27108x_wdt_tick_t          slow_tick;                                                 ///< Upper window tick.
    pmic_raa27108x_wdt_tick_t          timeout_tick;                                              ///< Timeout counter tick.
    pmic_raa27108x_wdt_lfsr_mode_cfg_t lfsr_mode;                                                 ///< Watchdog question mode.
    bool    pin_kick_enable;                                                                      ///< External pin refresh state.
    bool    accumulator_clear_on_configure;                                                       ///< Clear error accumulator during configure.
    bool    timeout_accumulator_clear_on_configure;                                               ///< Clear timeout accumulator during configure.
    uint8_t pin_kick_edge;                                                                        ///< External pin refresh edge.
    uint8_t accumulator_response;                                                                 ///< Error accumulator fault response.
    uint8_t timeout_accumulator_response;                                                         ///< Timeout accumulator fault response.
    uint8_t accumulator_threshold;                                                                ///< Error accumulator threshold.
    uint8_t timeout_accumulator_threshold;                                                        ///< Timeout accumulator threshold.
    uint8_t timeout_count;                                                                        ///< Watchdog timeout count.
} pmic_raa27108x_wdt_generated_cfg_t;

/** COREMON settings generated by the configurator. */
typedef struct st_pmic_raa27108x_coremon_generated_cfg                                            /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    bool warning_ov_enable;                                                                       ///< Over-voltage warning monitor state.
    bool warning_uv_enable;                                                                       ///< Under-voltage warning monitor state.
    bool severe_ov_enable;                                                                        ///< Severe over-voltage monitor state.
    bool severe_uv_enable;                                                                        ///< Severe under-voltage monitor state.
} pmic_raa27108x_coremon_generated_cfg_t;

/** EOT settings generated by the configurator. */
typedef struct st_pmic_raa27108x_eot_generated_cfg                                                /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    pmic_raa27108x_eot_rate_t cd_rate;                                                            ///< Count-down timer rate.
    bool cd_stop;                                                                                 ///< Count-down timer stop request.
    bool cd_set;                                                                                  ///< Count-down timer set command.
    bool cd_enable;                                                                               ///< Count-down timer state.
    pmic_raa27108x_eot_rate_t eot_rate;                                                           ///< EOT counter rate.
    bool eot_stop;                                                                                ///< EOT stop request.
    bool eot_reset;                                                                               ///< EOT reset command.
    bool eot_enable;                                                                              ///< EOT counter state.
    bool cd_alarm_enable;                                                                         ///< Count-down alarm state.
    bool overflow_alarm_enable;                                                                   ///< Overflow alarm state.
    bool power_down_alarm_enable;                                                                 ///< Power-down alarm state.
    bool wake_up_alarm_enable;                                                                    ///< Wake-up alarm state.
    pmic_raa27108x_eot_cd_action_t cd_action;                                                     ///< Count-down alarm action.
    pmic_raa27108x_eot_pd_action_t power_down_action;                                             ///< Power-down alarm action.
    pmic_raa27108x_eot_wu_action_t wake_up_action;                                                ///< Wake-up alarm action.
    uint16_t power_down_alarm;                                                                    ///< Power-down alarm count.
    uint32_t wake_up_alarm;                                                                       ///< Wake-up alarm count.
} pmic_raa27108x_eot_generated_cfg_t;

/** DCDC switching frequency settings generated by the configurator (SEL_DEV_MODE1). */
typedef struct st_pmic_raa27108x_dcdc_freq_generated_cfg                                          /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    bool dcdc_freq_config_enable;                                                                 ///< Apply DCDC frequency settings during Open.
    pmic_raa27108x_dcdc_freq_t dcdc1_freq;                                                        ///< DCDC1 switching frequency (SEL_FREQ_REG1).
    pmic_raa27108x_dcdc_freq_t dcdc2_freq;                                                        ///< DCDC2 switching frequency (SEL_FREQ_REG2).
} pmic_raa27108x_dcdc_freq_generated_cfg_t;

/** ERRB monitoring settings generated by the configurator.
 * Mode 1 uses PER2 only and requires errb_per1 to be input ignored. A period of input ignored disables ERRB
 * monitoring. */
typedef struct st_pmic_raa27108x_errb_generated_cfg                                               /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    bool errb_config_enable;                                                                      ///< Apply ERRB settings during Open.
    pmic_raa27108x_errb_mode_t errb_mode;                                                         ///< ERRB mode (OPT_ERRB_CTRL1.OPT_ERRB_MODE): 0 -> uses PER1, 1 -> uses PER2.
    pmic_raa27108x_mon_per_t   errb_per1;                                                         ///< ERRB monitoring period PER1 (OPT_ERRB_CTRL1.OPT_ERRB_PER1), used when OPT_ERRB_MODE = 0.
    pmic_raa27108x_mon_per_t   errb_per2;                                                         ///< ERRB monitoring period PER2 (ERRB_CTRL2.ERRB_PER2), used when OPT_ERRB_MODE = 1.
} pmic_raa27108x_errb_generated_cfg_t;

/** VMONB monitoring settings generated by the configurator. A period of input ignored disables VMONB monitoring. */
typedef struct st_pmic_raa27108x_vmonb_generated_cfg                                              /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    bool vmonb_config_enable;                                                                     ///< Apply VMONB settings during Open.
    pmic_raa27108x_vmonb_timer_t    vmonb_per1;                                                   ///< VMONB monitoring period PER1 (OPT_VMONB_CTRL1.OPT_VMONB_PER1), used when vmonb_used_per = PER1.
    pmic_raa27108x_vmonb_used_per_t vmonb_used_per;                                               ///< VMONB period in use (VMONB_CTRL2.VMONB_PER_USED): PER1 or PER2.
    pmic_raa27108x_vmonb_timer_t    vmonb_per2;                                                   ///< VMONB monitoring period PER2 (VMONB_CTRL2.VMONB_PER2), used when vmonb_used_per = PER2.
} pmic_raa27108x_vmonb_generated_cfg_t;

/** Dedicated fault response settings generated by the configurator.
 * KEEP fields are not written. Do not combine a field with the raw OPT shadow entry of the same register. */
typedef struct st_pmic_raa27108x_fault_resp_generated_cfg                                         /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    pmic_raa27108x_flt_resp_t      errb_resp;                                                     ///< OPT_FLT_RESP1.OPT_ERRB_RESP (0x120 bits 3:2).
    pmic_raa27108x_flt_resp_t      vmonb_resp;                                                    ///< OPT_FLT_RESP1.OPT_VMONB_RESP (0x120 bits 1:0).
    pmic_raa27108x_flt_resp_t      tsd_resp;                                                      ///< OPT_FLT_RESP6.OPT_TSD_FUSA_RESP (0x125 bits 5:4).
    pmic_raa27108x_tsd_shdn_t      ldo3_tsd_shdn;                                                 ///< OPT_FLT_SHDN1.OPT_LDO3_TSD_SHDN (0x128 bit 4).
    pmic_raa27108x_tsd_shdn_t      ldo4_tsd_shdn;                                                 ///< OPT_FLT_SHDN1.OPT_LDO4_TSD_SHDN (0x128 bit 5).
    pmic_raa27108x_flt_resp_t      coremon_warn_ov_resp;                                          ///< OPT_FLT_RESP7.OPT_COREMON_WARN_OV_RESP (0x126 bits 1:0, ASIL-D only).
    pmic_raa27108x_flt_resp_t      coremon_warn_uv_resp;                                          ///< OPT_FLT_RESP7.OPT_COREMON_WARN_UV_RESP (0x126 bits 3:2, ASIL-D only).
    pmic_raa27108x_flt_resp_t      coremon_sev_ov_resp;                                           ///< OPT_FLT_RESP7.OPT_COREMON_SEV_OV_RESP (0x126 bits 5:4, ASIL-D only).
    pmic_raa27108x_flt_resp_t      coremon_sev_uv_resp;                                           ///< OPT_FLT_RESP7.OPT_COREMON_SEV_UV_RESP (0x126 bits 7:6, ASIL-D only).
    pmic_raa27108x_flt_resp_c23_t  vbat_uvlo_resp;                                                ///< OPT_FLT_RESP1.OPT_VBAT_BELOW_2P5V_FLT_RESP.
    pmic_raa27108x_flt_resp_t      reg_chk_resp;                                                  ///< OPT_FLT_RESP1.OPT_REG_CHK_FLT_RESP.
    pmic_raa27108x_flt_resp_c23_t  sysclk_resp;                                                   ///< OPT_FLT_RESP1.OPT_SYSCLK_RESP.
    pmic_raa27108x_flt_resp_t      vddio_resp;                                                    ///< OPT_FLT_RESP2.OPT_VDDIO_FLT_RESP.
    pmic_raa27108x_flt_resp_t      dcdc1_oc2_resp;                                                ///< OPT_FLT_RESP2.OPT_DCDC1_OC2_RESP (ASIL-D only).
    pmic_raa27108x_flt_resp_t      dcdc1_sev_resp;                                                ///< OPT_FLT_RESP2.OPT_DCDC1_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_1bit_t dcdc1_warn_resp;                                               ///< OPT_FLT_RESP2.OPT_DCDC1_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      dcdc2_sev_resp;                                                ///< OPT_FLT_RESP3.OPT_DCDC2_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      dcdc2_warn_resp;                                               ///< OPT_FLT_RESP3.OPT_DCDC2_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      ldo2_sev_resp;                                                 ///< OPT_FLT_RESP4.OPT_LDO2_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_1bit_t ldo2_warn_resp;                                                ///< OPT_FLT_RESP4.OPT_LDO2_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      ldo1_sev_resp;                                                 ///< OPT_FLT_RESP4.OPT_LDO1_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_1bit_t ldo1_warn_resp;                                                ///< OPT_FLT_RESP4.OPT_LDO1_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      ldo4_sev_resp;                                                 ///< OPT_FLT_RESP5.OPT_LDO4_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_1bit_t ldo4_warn_resp;                                                ///< OPT_FLT_RESP5.OPT_LDO4_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      ldo3_sev_resp;                                                 ///< OPT_FLT_RESP5.OPT_LDO3_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_1bit_t ldo3_warn_resp;                                                ///< OPT_FLT_RESP5.OPT_LDO3_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_c23_t  dcdc2_oc2_resp;                                                ///< OPT_FLT_RESP6.OPT_DCDC2_OC2_RESP.
    pmic_raa27108x_flt_resp_t      arch_mon_resp;                                                 ///< OPT_FLT_RESP6.OPT_ARCH_MON_FLT_RESP.
    pmic_raa27108x_flt_resp_t      ldo0_sev_resp;                                                 ///< OPT_FLT_RESP8.OPT_LDO0_SEV_UVOV_RESP.
    pmic_raa27108x_flt_resp_1bit_t ldo0_warn_resp;                                                ///< OPT_FLT_RESP8.OPT_LDO0_WARN_UVOV_RESP.
    pmic_raa27108x_flt_resp_t      sspb_resp;                                                     ///< OPT_FLT_RESP8.OPT_SSPB_FLT_RESP.
    pmic_raa27108x_flt_resp_t      rstb_resp;                                                     ///< OPT_FLT_RESP8.OPT_RSTB_FLT_RESP.
    pmic_raa27108x_tsd_shdn_t      dcdc2_sev_shdn;                                                ///< OPT_FLT_SHDN1.OPT_DCDC2_SEV_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      dcdc2_warn_shdn;                                               ///< OPT_FLT_SHDN1.OPT_DCDC2_WARN_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo4_sev_shdn;                                                 ///< OPT_FLT_SHDN2.OPT_LDO4_SEV_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo4_warn_shdn;                                                ///< OPT_FLT_SHDN2.OPT_LDO4_WARN_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo3_sev_shdn;                                                 ///< OPT_FLT_SHDN2.OPT_LDO3_SEV_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo3_warn_shdn;                                                ///< OPT_FLT_SHDN2.OPT_LDO3_WARN_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo2_sev_shdn;                                                 ///< OPT_FLT_SHDN2.OPT_LDO2_SEV_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo2_warn_shdn;                                                ///< OPT_FLT_SHDN2.OPT_LDO2_WARN_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo1_sev_shdn;                                                 ///< OPT_FLT_SHDN2.OPT_LDO1_SEV_UVOV_SHDN.
    pmic_raa27108x_tsd_shdn_t      ldo1_warn_shdn;                                                ///< OPT_FLT_SHDN2.OPT_LDO1_WARN_UVOV_SHDN.
    pmic_raa27108x_flt_resp_t      manual_fault_resp;                                             ///< FAULT_RESP9.MANUAL_FAULT_RESP.
} pmic_raa27108x_fault_resp_generated_cfg_t;

/** Power sequencer slot settings generated by the configurator.
 * DCDC1 always starts first and LDO0 is always on, so they have no slot. */
typedef struct st_pmic_raa27108x_seq_slot_generated_cfg                                           /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    pmic_raa27108x_slot_time_t slot1_time;                                                        ///< OPT_SLOT_TIME.OPT_SLOT1_TIME (0x11 bits 1:0): slot 0 -> slot 1.
    pmic_raa27108x_slot_time_t slot2_time;                                                        ///< OPT_SLOT_TIME.OPT_SLOT2_TIME (0x11 bits 3:2): slot 1 -> slot 2.
    pmic_raa27108x_slot_time_t slot3_time;                                                        ///< OPT_SLOT_TIME.OPT_SLOT3_TIME (0x11 bits 5:4): slot 2 -> slot 3.
    pmic_raa27108x_seq_slot_t  dcdc2_slot;                                                        ///< OPT_SLOT_DCDC.OPT_SLOT_DCDC2 (0x12 bits 1:0).
    pmic_raa27108x_seq_slot_t  ldo1_slot;                                                         ///< OPT_SLOT_LDO.OPT_SLOT_LDO1 (0x13 bits 1:0).
    pmic_raa27108x_seq_slot_t  ldo2_slot;                                                         ///< OPT_SLOT_LDO.OPT_SLOT_LDO2 (0x13 bits 3:2).
    pmic_raa27108x_seq_slot_t  ldo3_slot;                                                         ///< OPT_SLOT_LDO.OPT_SLOT_LDO3 (0x13 bits 5:4).
    pmic_raa27108x_seq_slot_t  ldo4_slot;                                                         ///< OPT_SLOT_LDO.OPT_SLOT_LDO4 (0x13 bits 7:6).
} pmic_raa27108x_seq_slot_generated_cfg_t;

/** Pin direction / mode configuration generated by the configurator. */
typedef struct st_pmic_raa27108x_pin_dir_cfg                                                      /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    pmic_raa27108x_pin_cfg_dir_t  wdenb_dir;                                                      ///< WDENB pin direction
    pmic_raa27108x_pin_cfg_mode_t intb_mode;                                                      ///< INTB pin mode
    uint8_t intb_test_data;                                                                       ///< INTB test data in test mode
    pmic_raa27108x_pin_cfg_mode_t rstb_mode;                                                      ///< RSTB pin mode
    uint8_t rstb_test_data;                                                                       ///< RSTB test data in test mode
    pmic_raa27108x_pin_cfg_mode_t sspb_mode;                                                      ///< SSPB pin mode
    uint8_t sspb_test_data;                                                                       ///< SSPB test data in test mode
    pmic_raa27108x_wake_pin_use_t wake_use;                                                       ///< WAKE1 and WAKE2 control
    uint8_t vddio_value;                                                                          ///< VDDIO externally connected
} pmic_raa27108x_pin_dir_cfg_t;

/* Local descriptor for a "test-mode capable" pin (INTB / RSTB / SSPB). */
typedef struct st_pmic_raa27108x_test_pin_layout                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t reg;                                                                                 ///< Target register address.
    uint8_t  en_pos;                                                                              ///< TEST_EN bit position.
    uint8_t  en_mask;                                                                             ///< TEST_EN bit mask.
    uint8_t  data_pos;                                                                            ///< TEST_DATA bit position.
    uint8_t  data_mask;                                                                           ///< TEST_DATA bit mask.
} pmic_raa27108x_test_pin_layout_t;

/** One raw OPT shadow register update generated by the configurator. */
typedef struct st_pmic_raa27108x_opt_shadow_reg_cfg                                               /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    uint16_t reg;                                                                                 ///< OPT shadow register address.
    uint8_t  value;                                                                               ///< Raw value for valid writable bits in this OPT shadow register.
} pmic_raa27108x_opt_shadow_reg_cfg_t;

/** OPT shadow-register configuration. */
typedef struct st_pmic_raa27108x_opt_shadow_cfg                                                   /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory R-4.8 */
{
    bool opt_shadow_config_enable;                                                                ///< OPT shadow programming state.
    bool secure_access_enable;                                                                    ///< Allow OPT_DEV_MODE1.OPT_EN_SEC_ACC (PMIC_REQ_074). The driver writes back SECURE_KEY (0x211) before each write.
    pmic_raa27108x_opt_shadow_reg_cfg_t const * p_reg_cfg;                                        ///< Selected OPT shadow register updates.
    uint16_t reg_cfg_count;                                                                       ///< Number of selected OPT shadow register updates.
} pmic_raa27108x_opt_shadow_cfg_t;

/** RAA27108X extended configuration. */
typedef struct st_pmic_raa27108x_extended_cfg                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_transport_instance_t const                * p_transport_instance;                        ///< PMIC transport instance.
    timer_instance_t const                         * p_timer_instance;                            ///< Timer used for delays.
    pmic_raa27108x_wdt_generated_cfg_t const       * p_wdt_extended_cfg;                          ///< Watchdog settings.
    pmic_raa27108x_coremon_generated_cfg_t const   * p_coremon_cfg;                               ///< COREMON settings.
    pmic_raa27108x_eot_generated_cfg_t const       * p_eot_cfg;                                   ///< EOT settings.
    pmic_raa27108x_dcdc_freq_generated_cfg_t const * p_dcdc_freq_cfg;                             ///< DCDC switching frequency settings.
    pmic_raa27108x_pin_dir_cfg_t const             * p_pin_dir_cfg;                               ///< Pin direction settings.
    pmic_raa27108x_errb_generated_cfg_t const      * p_errb_cfg;                                  ///< ERRB monitoring settings (0x30/0x34).
    pmic_raa27108x_vmonb_generated_cfg_t const     * p_vmonb_cfg;                                 ///< VMONB monitoring settings (0x31/0x35).
    pmic_raa27108x_ds_exit_bist_t                    ds_exit_bist;                                ///< DeepSTOP exit BIST (OPT_STATE_CTRL 0x207 bit 4).
    pmic_raa27108x_sst_spi_check_t                   sst_spi_check;                               ///< SST SPI safety check (dummy SPI transactions).
    pmic_raa27108x_sst_bist_check_t                  sst_bist_check;                              ///< SST BIST (ABIST/LBIST) and register CRC recheck check.
    pmic_raa27108x_sst_parity_check_t                sst_parity_check;                            ///< SST R/W register parity check (RW_REG_FAULT_RECORD, MON_TEST self-test).
    uint8_t sst_retry_count;                                                                      ///< SST retries after a failed SST attempt (0..2, total 3 attempts, PMIC_REQ_033).
    pmic_raa27108x_rstb_cnt_check_t rstb_cnt_check;                                               ///< RSTB_CNT (0x283) check in Open (PMIC_REQ_049).
    uint8_t rstb_cnt_max;                                                                         ///< Highest accepted RSTB_CNT value (1..127). Open fails if RSTB_CNT is higher.
    pmic_raa27108x_sst_rail_pg_check_t                sst_rail_pg_check;                          ///< SST rail power-good check (PG_STATUS 0x05, PMIC_REQ_077).
    pmic_raa27108x_host_msgcnt_check_t                host_msgcnt_check;                          ///< HOST_MSGCNT check in rm_pmic_raa27108x_write.
    pmic_raa27108x_fault_resp_generated_cfg_t const * p_fault_resp_cfg;                           ///< Dedicated fault response fields (OPT_FLT_RESP1-8, OPT_FLT_SHDN1/2, FAULT_RESP9).
    pmic_raa27108x_ldo_mode_cfg_t                   ldo3_mode;                                    ///< LDO3 mode applied in Open (OPT_DEV_MODE1.OPT_LDO3_MODE).
    pmic_raa27108x_ldo_mode_cfg_t                   ldo4_mode;                                    ///< LDO4 mode applied in Open (OPT_DEV_MODE1.OPT_LDO4_MODE).
    pmic_raa27108x_sst_kick_cfg_t                   sst_kick;                                     ///< SST kick requirement applied in Open (OPT_WDT_CONFIG1.OPT_USE_SST_KICK).
    pmic_raa27108x_sst_timeout_cfg_t                sst_timeout;                                  ///< SST timeout applied in Open (OPT_WDT_CONFIG1.OPT_SST_TIMEOUT).
    pmic_raa27108x_sst_resp_cfg_t                   sst_resp;                                     ///< SST fault response applied in Open (OPT_WDT_CONFIG1.OPT_SST_RESP).
    pmic_raa27108x_sst_wdenb_cfg_t                  sst_wdenb;                                    ///< WDENB control of the SST timer applied in Open (OPT_WDT_CONFIG1.OPT_SST_WDENB_CTRL).
    pmic_raa27108x_seq_slot_generated_cfg_t const * p_seq_slot_cfg;                               ///< Power sequencer slot settings (OPT_SLOT_TIME/DCDC/LDO).
    pmic_raa27108x_opt_shadow_cfg_t const         * p_opt_shadow_cfg;                             ///< OPT shadow settings.
    bool crc_enable;                                                                              ///< Protocol CRC state.
    crc_instance_t const * p_crc_instance;                                                        ///< Protocol CRC instance.
} pmic_raa27108x_extended_cfg_t;

/** ERRB/VMONB runtime state saved before DeepSTOP entry and restored on DeepSTOP exit (PER2 is dropped by DeepSTOP). */
typedef struct st_pmic_raa27108x_ds_snapshot                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    bool    valid;                                                                                ///< Snapshot taken by the driver, restore pending.
    bool    ds_exit_bist;                                                                         ///< OPT_STATE_CTRL.OPT_DS_EXIT_BIST: LBIST runs on DeepSTOP exit.
    uint8_t errb_ctrl1;                                                                           ///< OPT_ERRB_CTRL1 (0x30): OPT_ERRB_MODE + OPT_ERRB_PER1.
    uint8_t errb_ctrl2;                                                                           ///< ERRB_CTRL2 (0x34): ERRB_PER_USED + ERRB_PER2.
    uint8_t vmonb_ctrl2;                                                                          ///< VMONB_CTRL2 (0x35): VMONB_PER_USED + VMONB_PER2.
} pmic_raa27108x_ds_snapshot_t;

/** RAA27108X instance control block. */
typedef struct st_pmic_raa27108x_instance_ctrl                                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                                                                ///< Driver open state.
    pmic_device_cfg_t const * p_cfg;                                                              ///< Device configuration.
    pmic_raa27108x_protocol_t protocol;                                                           ///< Protocol runtime state.
    uint16_t                      device_id;                                                      ///< Detected device ID.
    uint16_t                      device_rev;                                                     ///< Detected device revision.
    volatile uint8_t              timer_elapsed;                                                  ///< Delay timer completion flag.
    bool                          timer_open;                                                     ///< Timer open state.
    bool                          crc_open;                                                       ///< CRC instance open state.
    uint16_t                      opt_shadow_backup_reg[PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX];    ///< OPT shadow backup register addresses.
    uint8_t                       opt_shadow_backup_value[PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX];  ///< OPT shadow backup register values.
    uint16_t                      opt_shadow_backup_count;                                        ///< Number of backed-up OPT shadow registers.
    bool                          opt_shadow_applied;                                             ///< OPT shadow settings were applied and need restore.
    pmic_raa27108x_ds_snapshot_t  ds_snapshot;                                                    ///< ERRB/VMONB state saved before DeepSTOP entry.
    pmic_raa27108x_sst_fail_t     sst_fail_pin;                                                   ///< SST check that failed in the last SST run.
    bool                          sst_from_ds_exit;                                               ///< Current SST entry is a DeepSTOP exit.
    uint8_t                       sst_attempt_count;                                              ///< SST attempts used in the last SST exit (1..3, PMIC_REQ_033).
    uint8_t                       rstb_cnt;                                                       ///< RSTB_CNT value read in the last Open (0 if the check is disabled, PMIC_REQ_049).
    bool                          secure_access_active;                                           ///< OPT_EN_SEC_ACC is active: writes need the SECURE_KEY (PMIC_REQ_074).
    bool                          pmic_restarted;                                                 ///< PMIC restarted from OTP after Open (PMIC_OFF / EOT exit): settings applied in Open may be lost, Close() and Open() again to re-apply them.
    pmic_raa27108x_device_model_t device_model;                                                   ///< Runtime identity selected by the device Open API.
    uint8_t                       opt_shadow_mask_override[PMIC_RAA27108X_OPT_SHADOW_BACKUP_MAX]; ///< Device-specific OPT shadow valid mask per entry (0 = table mask).
    bool                          configure_coremon;                                              ///< Device layer: apply generated COREMON settings.
    bool                          configure_qa_wdt;                                               ///< Device layer: configure question-answer WDT registers.
} pmic_raa27108x_instance_ctrl_t;

/** @} */
FSP_FOOTER

#endif                                 /* RM_PMIC_RAA27108X_H */
