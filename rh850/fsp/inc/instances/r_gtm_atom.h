/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_ATOM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_GTM_ATOM_H
#define R_GTM_ATOM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_timer_api.h"
#include "r_gtm_atom_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_ATOM_HRES_MICROSTEP_MASK    (0x1FU)                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_ATOM_HRES_SYS_STEPS_MASK    (0x7FFFFU)                                                     /* PRQA S 1534 # Advisory R-2.5 */

/** Check if the operation mode is valid */
#define GTM_ATOM_IS_VALID_OPERATION_MODE(mode)         ((mode) <= GTM_ATOM_MODE_SOMB)                  /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define GTM_ATOM_SOMP_IS_VALID_OPERATION_MODE(mode)    ((mode) <= GTM_ATOM_SOMP_MODE_ONE_SHOT_UP_DOWN) /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */

/* Software reset of channel. */
#define GTM_ATOM_RST_CHANNEL                              (1U)
#define GTM_ATOM_RST_CH_POS                               (8U)

/* SOMP ARU data selection field position. */
#define GTM_ATOM_SOMP_ARU_DATA_SEL_POS                    (4U)

/* Up/down counter mode disabled. */
#define GTM_ATOM_SOMP_UP_DOWN_COUNTER_DISABLE             (0U)

/* One-shot mode. */
#define GTM_ATOM_OSM_CONTINUOUS                           (0U)
#define GTM_ATOM_OSM_ONE_SHOT                             (1U)

/* SOMP one-shot trigger settings. */
#define GTM_ATOM_SOMP_OSM_TRIGGER_DISABLE                 (0U)
#define GTM_ATOM_SOMP_OSM_TRIGGER_ENABLE                  (1U)

/* SOMP ARU input stream enable. */
#define GTM_ATOM_SOMP_ARU_INPUT_STREAM_DISABLED           (0U)

/* Reset source of CCU0. */
#define GTM_ATOM_SOMP_RESET_CNT_ON_MATCHING_COMPARISON    (0U)
#define GTM_ATOM_SOMP_RESET_CNT_ON_TRIGGER                (1U)

/* SOMP EXT_TRIGIN trigger source selection. */
#define GTM_ATOM_SOMP_TRIGGER_SOURCE_CHANNEL              (0U)
#define GTM_ATOM_SOMP_TRIGGER_SOURCE_EXTERNAL             (1U)

/* Trigger output selection. */
#define GTM_ATOM_TRIGOUT_SOURCE_INPUT                     (0U)
#define GTM_ATOM_TRIGOUT_SOURCE_CCU0                      (1U)

/* Trigger-output input selection. */
#define GTM_ATOM_TRIGOUT_INPUT_CHANNEL                    (0U)
#define GTM_ATOM_TRIGOUT_INPUT_EXTERNAL                   (1U)

/* SOMP PCM mode for odd numbered ATOM channels. */
#define GTM_ATOM_SOMP_PCM_ODD_NUMBERED_CHANNELS           (1U)

/* SOMP bit-reverse mode field position. */
#define GTM_ATOM_SOMP_BITREV_POS                          (6U)

/* SOMP SR0 trigger field position. */
#define GTM_ATOM_SOMP_SR0_TRIG_POS                        (7U)

/* SOMC signal-level control field position. */
#define GTM_ATOM_SOMC_SIGNAL_LEVEL_CTRL_POS               (4U)

/* SOMC compare-strategy field position. */
#define GTM_ATOM_SOMC_COMPARE_STRATEGY_POS                (6U)

/* SOMC time-base selection field position. */
#define GTM_ATOM_SOMC_TB12_SEL_POS                        (2U)

/* SOMC CCUx compare-strategy selection field position. */
#define GTM_ATOM_SOMC_CMP_CTRL_POS                        (9U)

/* SOMC extended-update-mode field position. */
#define GTM_ATOM_SOMC_EUPM_POS                            (10U)

/* SOMS shift-direction field position (ACB0). */
#define GTM_ATOM_SOMS_ACB0_POS                            (4U)

/* SOMS double-shift-output field position (DSO). */
#define GTM_ATOM_SOMS_DSO_POS                             (7U)

/* SOMS one-shot-mode field position. */
#define GTM_ATOM_SOMS_OSM_POS                             (26U)

/* SOMS external-force-update field position. */
#define GTM_ATOM_SOMS_EXT_FUPD_POS                        (29U)

/* SOMB time-base selection field position. */
#define GTM_ATOM_SOMB_TB12_SEL_POS                        (2U)

/* SOMB signal-level-control field position (ACB[1:0]). */
#define GTM_ATOM_SOMB_ACB10_POS                           (4U)

/* SOMB compare-strategy field position (ACB[4:2]). */
#define GTM_ATOM_SOMB_ACB42_POS                           (6U)

/* SOMB Mode Enable. */
#define  GTM_ATOM_SOMB_ENABLE                             (1U)

/* Width of each AGC channel-control field. */
#define GTM_ATOM_AGC_CHANNEL_CTRL_WIDTH                   (2U)

/* Start position of UPEN_CTRL0 in AGC_GLB_CTRL. */
#define GTM_ATOM_AGC_UPEN_CTRL_POS                        (16U)

/* The interrupt signal ATOM_CCU0TC[x]_IRQ is not visible outside GTM-IP. */
#define GTM_ATOM_INTR_DISABLED                            (0U)

/* SW interrupt FORCINT protection .*/
#define GTM_ATOM_FORCINT_DISABLED                         (0U)

/* Clear interrupt flag. */
#define GTM_ATOM_CLR_INTR_FLAG                            (1U)

/* TB_TRIG Set trigger request. */
#define GTM_ATOM_TB_TRIG_NO_TRIGGER_REQUEST               (0U)

/* Trigger request signal (see AGC) to update the register ATOM[i]_AGC_ENDIS_STAT and ATOM[i]_AGC_OUTEN_STAT. */
#define GTM_ATOM_HOST_TRIG_SET_TRIGGER_REQUEST            (1U)

/* Maximum CCM_CLK_RES index selectable by an ATOM channel clock source. */
#define GTM_ATOM_CCM_CLK_RES_MAX                          (7U) /* PRQA S 1534 EOF # Advisory R-2.5 */

#define GTM_ATOM_CLOCK_FREQ_ZERO                          (0U)

/* Maximum CMx count when reset source of CCU0 is an external trigger or a trigger out of preceding channel. */
#define GTM_ATOM_COMPARE_VALUES_COUNT_MAX                 (0xFFFFFFU)

/*
 * For U2A, when ECLK_SRC is 1, CLK_SRC_SR values 3..6 are reserved,
 * stopped, or trigger-based sources and do not select a calculable CMU clock.
 */
#define GTM_ATOM_U2A_ECLK_NON_CMU_CLK_SRC_INDEX_3         (3U)
#define GTM_ATOM_U2A_ECLK_NON_CMU_CLK_SRC_INDEX_6         (6U)

/* 8 channels per instance, up to 10 instances. */
#define GTM_ATOM_ISR_MAX_ENTRIES                          (80U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef volatile R_GTM0_ATOM_CLS_Type    gtm_atom_cls_reg_t;
typedef volatile R_GTM0_ATOM_CLS_CH_Type gtm_atom_cls_ch_reg_t;

/** \brief ATOM channel mode. */
typedef enum e_gtm_atom_mode                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_MODE_SOMI = 0U,                   ///< Immediate signal output mode.
    GTM_ATOM_MODE_SOMC = 1U,                   ///< Compare signal output mode.
    GTM_ATOM_MODE_SOMP = 2U,                   ///< PWM signal output mode.
    GTM_ATOM_MODE_SOMS = 3U,                   ///< Serial signal output mode.
    GTM_ATOM_MODE_SOMB = 4U,                   ///< Buffered compare signal output mode.
} gtm_atom_mode_t;

/** \brief Clock source for the ATOM channels. */
typedef enum e_gtm_atom_ch_clk_src             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_CH_CLK_SRC_CCM0        = 0U,      ///< Clock source CCM0.
    GTM_ATOM_CH_CLK_SRC_CCM1        = 1U,      ///< Clock source CCM1.
    GTM_ATOM_CH_CLK_SRC_CCM2        = 2U,      ///< Clock source CCM2.
    GTM_ATOM_CH_CLK_SRC_CCM3        = 3U,      ///< Clock source CCM3.
    GTM_ATOM_CH_CLK_SRC_CCM4        = 4U,      ///< Clock source CCM4.
    GTM_ATOM_CH_CLK_SRC_CCM5        = 5U,      ///< Clock source CCM5.
    GTM_ATOM_CH_CLK_SRC_CCM6        = 6U,      ///< Clock source CCM6.
    GTM_ATOM_CH_CLK_SRC_CCM7        = 7U,      ///< Clock source CCM7.
    GTM_ATOM_CH_CLK_SRC_TRIGGER_OUT = 13U,     ///< Trigger out source.
    GTM_ATOM_CH_CLK_SRC_EXT_TRIGGER = 14U,     ///< External trigger source.
} gtm_atom_ch_clk_src_t;

/** \brief Signal active state definition. */
typedef enum e_gtm_atom_active_state           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_ACTIVE_STATE_LOW  = 0U,           ///< Signal is low active.
    GTM_ATOM_ACTIVE_STATE_HIGH = 1U,           ///< Signal is high active.
} gtm_atom_active_state_t;

/** \brief Signal level output control. */
typedef enum e_gtm_atom_output_signal_level    /* PRQA S 1536 # Advisory R-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    GTM_ATOM_OUTPUT_SIGNAL_LEVEL_INVERSE = 0U, ///< Set output to the inverse value of Signal level bit.
    GTM_ATOM_OUTPUT_SIGNAL_LEVEL         = 1U, ///< Set output to the value of Signal level bit.

    /* PRQA S 1710 -- */
} gtm_atom_output_signal_level_t;

/** \brief Disable/Enable Channel. */
typedef enum e_gtm_atom_channel_control                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_CHANNEL_CONTROL_DISABLE = 1U,                                            ///< Disable channel.
    GTM_ATOM_CHANNEL_CONTROL_ENABLE  = 2U,                                            ///< Enable channel.
} gtm_atom_channel_control_t;

/** \brief Disable/Enable force update channel. */
typedef enum e_gtm_atom_channel_force_update                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_CHANNEL_FORCE_UPDATE_DISABLE = 1U,                                       ///< Disable force update channel.
    GTM_ATOM_CHANNEL_FORCE_UPDATE_ENABLE  = 2U,                                       ///< Enable force update channel.
} gtm_atom_channel_force_update_t;

/** \brief Disable/Enable update shadow channel. */
typedef enum e_gtm_atom_channel_shadow_update                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_CHANNEL_SHADOW_UPDATE_DISABLE = 1U,                                      ///< Disable update channel.
    GTM_ATOM_CHANNEL_SHADOW_UPDATE_ENABLE  = 2U,                                      ///< Enable update channel.
} gtm_atom_channel_shadow_update_t;

/** \brief Output enable control of ATOM [i] channel [k] output ATOM_OUT[x:x]. */
typedef enum e_gtm_atom_output_control                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_OUTPUT_CONTROL_DISABLE = 1U,                                             ///< Disable output.
    GTM_ATOM_OUTPUT_CONTROL_ENABLE  = 2U,                                             ///< Enable output.
} gtm_atom_output_control_t;

/** \brief SOMP mode. */
typedef enum e_gtm_atom_somp_mode                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMP_MODE_CONTINUOUS_UP      = 0U,                                       ///< Continuous counting up.
    GTM_ATOM_SOMP_MODE_CONTINUOUS_UP_DOWN = 1U,                                       ///< Continuous counting up-down.
    GTM_ATOM_SOMP_MODE_ONE_SHOT_UP        = 2U,                                       ///< One-shot counting up.
    GTM_ATOM_SOMP_MODE_ONE_SHOT_UP_DOWN   = 3U                                        ///< One-shot counting up-down.
} gtm_atom_somp_mode_t;

/** \brief SOMP High-Resolution PWM. */
typedef enum e_gtm_atom_somp_hres                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMP_MODE_HRES_DISABLED = 0U,                                            ///< High-resolution support disabled.
    GTM_ATOM_SOMP_MODE_HRES_ENABLED  = 1U,                                            ///< High-resolution support disabled.
} gtm_atom_somp_hres_t;

/** \brief SOMP HRES microstep value (5-bit: 0..31). */
typedef enum e_gtm_atom_somp_hres_microstep                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMP_HRES_MICROSTEP_0  = 0U,                                             ///< 0 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_1  = 1U,                                             ///< 1 microstep.
    GTM_ATOM_SOMP_HRES_MICROSTEP_2  = 2U,                                             ///< 2 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_3  = 3U,                                             ///< 3 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_4  = 4U,                                             ///< 4 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_5  = 5U,                                             ///< 5 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_6  = 6U,                                             ///< 6 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_7  = 7U,                                             ///< 7 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_8  = 8U,                                             ///< 8 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_9  = 9U,                                             ///< 9 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_10 = 10U,                                            ///< 10 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_11 = 11U,                                            ///< 11 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_12 = 12U,                                            ///< 12 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_13 = 13U,                                            ///< 13 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_14 = 14U,                                            ///< 14 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_15 = 15U,                                            ///< 15 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_16 = 16U,                                            ///< 16 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_17 = 17U,                                            ///< 17 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_18 = 18U,                                            ///< 18 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_19 = 19U,                                            ///< 19 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_20 = 20U,                                            ///< 20 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_21 = 21U,                                            ///< 21 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_22 = 22U,                                            ///< 22 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_23 = 23U,                                            ///< 23 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_24 = 24U,                                            ///< 24 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_25 = 25U,                                            ///< 25 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_26 = 26U,                                            ///< 26 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_27 = 27U,                                            ///< 27 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_28 = 28U,                                            ///< 28 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_29 = 29U,                                            ///< 29 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_30 = 30U,                                            ///< 30 microsteps.
    GTM_ATOM_SOMP_HRES_MICROSTEP_31 = 31U,                                            ///< 31 microsteps.
} gtm_atom_somp_hres_microstep_t;

/** \brief Up/down counter mode. */
typedef enum e_gtm_atom_somp_udmode                                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMP_UDMODE_AT_ZERO                      = 1U,                           ///< ATOM[i]_CH[x]_CN0.CN0 counts up and down, ATOM[i]_CH[x]_CM0.CM0, ATOM[i]_CH[x]_CM1.CM1, ATOM[i]_CH[x]_CTRL_SOMP.SL and ATOM[i]_CH[x]_CTRL_SOMP.CLK_SRC are updated if ATOM[i]_CH[x]_CN0.CN0 is 0
    GTM_ATOM_SOMP_UDMODE_AT_PEAK_OR_TRIG_DOWN         = 2U,                           ///< ATOM[i]_CH[x]_CN0.CN0 counts up and down, ATOM[i]_CH[x]_CM0.CM0, ATOM[i]_CH[x]_CM1.CM1, ATOM[i]_CH[x]_CTRL_SOMP.SL and ATOM[i]_CH[x]_CTRL_SOMP.CLK_SRC are updated if ATOM[i]_CH[x]_CN0.CN0 reaches the value of ATOM[i]_CH[x]_CM0.CM0 -1 or the channel receives the trigger signal and the counting direction changes from up to down.
    GTM_ATOM_SOMP_UDMODE_AT_ZERO_OR_PEAK_OR_TRIG_DOWN = 3U,                           ///< ATOM[i]_CH[x]_CN0.CN0 counts up and down, ATOM[i]_CH[x]_CM0.CM0, ATOM[i]_CH[x]_CM1.CM1, ATOM[i]_CH[x]_CTRL_SOMP.SL and ATOM[i]_CH[x]_CTRL_SOMP.CLK_SRC are updated if ATOM[i]_CH[x]_CN0.CN0 is 0 or reaches the value of ATOM[i]_CH[x]_CM0.CM0 -1 or the channel receives the trigger signal and the counting direction changes from up to down.
} gtm_atom_somp_udmode_t;

/** \brief SR0 usage selection in SOMP mode. */
typedef enum e_gtm_atom_somp_sr0_trig                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMP_SR0_AS_SHADOW_CM0 = 0U,                                             ///< SR0 is used as a shadow register for CM0.
    GTM_ATOM_SOMP_SR0_AS_TRIGGER    = 1U                                              ///< SR0 is compared with CN0 and generates a trigger pulse on ATOM_OUT_T when equal.
} gtm_atom_somp_sr0_trig_t;

/** \brief Trigger output pulse length of one cluster clock period. */
typedef enum e_gtm_atom_somp_sr0_trig_pulse                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMP_SR0_TRIG_PULSE_AS_LONG_AS_CN0_EQUALS_SR0 = 0U,                      ///< Output on ATOM_OUT_T[x:x] is '1' as long as ATOM[i]_CH[x]_CN0.CN0=ATOM[i]_CH[x]_SR0.SR0.
    GTM_ATOM_SOMP_SR0_TRIG_PULSE_ONE_SYS_CLK_PERIOD        = 1U                       ///< Output on ATOM_OUT_T[x:x] is '1' for only one cluster clock period if ATOM[i]_CH[x]_CN0.CN0=ATOM[i]_CH[x]_SR0.SR.
} gtm_atom_somp_sr0_trig_pulse_t;

/** \brief TBU timestamp selection. */
typedef enum e_gtm_atom_select_tbu_time_stamp                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SELECT_TBU_TIME_STAMP_TS0 = 0U,                                          ///< Select TBU timestamp 0.
    GTM_ATOM_SELECT_TBU_TIME_STAMP_TS1 = 1U,                                          ///< Select TBU timestamp 1.
    GTM_ATOM_SELECT_TBU_TIME_STAMP_TS2 = 2U                                           ///< Select TBU timestamp 2.
} gtm_atom_select_gtm_time_stamp_t;

/** \brief GTM interrupt mode. */
typedef enum e_gtm_atom_irq_mode                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_IRQ_MODE_LEVEL        = 0U,                                              ///< Level interrupt mode.
    GTM_ATOM_IRQ_MODE_PULSE        = 1U,                                              ///< Pulse interrupt mode.
    GTM_ATOM_IRQ_MODE_PULSE_NOTIFY = 2U,                                              ///< Pulse notify interrupt mode.
    GTM_ATOM_IRQ_MODE_SINGLE_PULSE = 3U                                               ///< Single pulse interrupt mode.
} gtm_atom_irq_mode_t;

/** \brief ATOM interrupt type. */
typedef enum e_gtm_atom_intr_type                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_INTR_TYPE_CCU0TC_IRQ_EN = 0U,                                            ///< ATOM_CCU0TC[x]_IRQ interrupt enable.
    GTM_ATOM_INTR_TYPE_CCU1TC_IRQ_EN = 1U,                                            ///< ATOM_CCU1TC[x]_IRQ interrupt enable.
} gtm_atom_intr_type_t;

/** \brief SOMS shift direction control */
typedef enum e_gtm_atom_soms_direction                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMS_SHIFT_RIGHT = 0U,                                                   ///< Right shift.
    GTM_ATOM_SOMS_SHIFT_LEFT  = 1U,                                                   ///< Left shift.
} gtm_atom_soms_direction_t;

/** \brief SOMC Compare strategy. */
typedef enum e_gtm_atom_somc_compare_strategy                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMC_COMPARE_STRATEGY_SERVE_FIRST_MODE1 = 0U,                            ///< Serve first mode 1.
    GTM_ATOM_SOMC_COMPARE_STRATEGY_SERVE_FIRST_MODE2 = 1U,                            ///< Serve first mode 2.
    GTM_ATOM_SOMC_COMPARE_STRATEGY_COMPARE_IN_CCU0   = 2U,                            ///< Use CCU0 for comparison.
    GTM_ATOM_SOMC_COMPARE_STRATEGY_COMPARE_IN_CCU1   = 3U,                            ///< Use CCU1 for comparison.
    GTM_ATOM_SOMC_COMPARE_STRATEGY_SERVE_LAST_MODE1  = 4U,                            ///< Serve last mode 1.
    GTM_ATOM_SOMC_COMPARE_STRATEGY_SERVE_LAST_MODE2  = 5U,                            ///< Serve last mode 2.
    GTM_ATOM_SOMC_COMPARE_STRATEGY_SERVE_LAST_MODE3  = 6U,                            ///< Serve last mode 3.
    GTM_ATOM_COMPARE_STRATEGY_CANCEL_PENDING         = 7U,                            ///< Cancel pending comparison.
} gtm_atom_somc_compare_strategy_t;

/** \brief SOMC Signal level control. */
typedef enum e_gtm_atom_somc_signal_level_ctrl                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMC_SIGNAL_LEVEL_CTRL_NO_CHANGE      = 0U,                              ///< No signal level change.
    GTM_ATOM_SOMC_SIGNAL_LEVEL_CTRL_SET_INVERSE_SL = 1U,                              ///< Set output to inverse of SL bit.
    GTM_ATOM_SOMC_SIGNAL_LEVEL_CTRL_SET_SL         = 2U,                              ///< Set output to SL bit.
    GTM_ATOM_SOMC_SIGNAL_LEVEL_CTRL_TOGGLE         = 3U,                              ///< Toggle output signal level.
} gtm_atom_somc_signal_level_ctrl_t;

/** \brief SOMC CCU[x] compare strategy select. */
typedef enum e_gtm_atom_somc_cmp_ctrl                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMC_CMP_CTRL_UP_COUNT_COMPARE   = 0U,                                   ///< Cyclic event compare executed when selected TBU time base is up-counting.
    GTM_ATOM_SOMC_CMP_CTRL_DOWN_COUNT_COMPARE = 1U,                                   ///< Cyclic event compare executed when selected TBU time base is down-counting.
} gtm_atom_somc_cmp_ctrl_t;

/** \brief SOMC Extended update mode. */
typedef enum e_gtm_atom_somc_eupm                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMC_EUPM_DISABLED = 0U,                                                 ///< No extended update of CM0/CM1 via configuration interface or ARU.
    GTM_ATOM_SOMC_EUPM_ENABLED  = 1U,                                                 ///< Extended update mode for 'serve last': CM1 update after CCU0 compare match via ARU or config.
} gtm_atom_somc_eupm_t;

/** \brief SOMC Extended update mode. */
typedef enum e_gtm_atom_somc_trigout                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMC_TRIGOUT_TRIGIN = 0U,                                                ///< TRIGOUT uses ATOM_CH_TRIGIN[x:x] or EXT_TRIGIN[x:x].
    GTM_ATOM_SOMC_TRIGOUT_EXT    = 1U,                                                ///< TRIGOUT uses ATOM_CH_TRIGIN[x:x] or EXT_TRIGIN[x:x].
    GTM_ATOM_SOMC_TRIGOUT_CCU0   = 2U,                                                ///< TRIGOUT uses ATOM_TRIG_CCU0.
} gtm_atom_somc_trigout_t;

/** \brief SOMB Compare strategy. */
typedef enum e_gtm_atom_somb_compare_strategy                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMB_COMPARE_STRATEGY_NO_CHANGE                     = 0U,                ///< Initial value; no function in this mode.
    GTM_ATOM_SOMB_COMPARE_STRATEGY_CCU0_TS0                      = 2U,                ///< Compare in CCU0 only against CCM[i]_TBU_TS0.
    GTM_ATOM_SOMB_COMPARE_STRATEGY_CCU1_TS1_OR_TS2               = 3U,                ///< Compare in CCU1 only against CCM[i]_TBU_TS1 or CCM[i]_TBU_TS2.
    GTM_ATOM_SOMB_COMPARE_STRATEGY_CCU0_THEN_CCU1_TS0            = 4U,                ///< Compare first in CCU0 and then in CCU1 using CCM[i]_TBU_TS0.
    GTM_ATOM_SOMB_COMPARE_STRATEGY_CCU0_THEN_CCU1_TS1_OR_TS2     = 5U,                ///< Compare first in CCU0 and then in CCU1 using CCM[i]_TBU_TS1 or CCM[i]_TBU_TS2.
    GTM_ATOM_SOMB_COMPARE_STRATEGY_CCU0_TS0_THEN_CCU1_TS1_OR_TS2 = 6U,                ///< Compare first in CCU0 using CCM[i]_TBU_TS0, then in CCU1 using CCM[i]_TBU_TS1 or CCM[i]_TBU_TS2.
    GTM_ATOM_SOMB_COMPARE_STRATEGY_CANCEL_PENDING                = 7U                 ///< Cancel pending comparisons independently of the ARU_EN setting.
} gtm_atom_somb_compare_strategy_t;

/** \brief SOMB Signal level control. */
typedef enum e_gtm_atom_somb_signal_level_control                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMB_SIGNAL_LEVEL_CONTROL_NO_SIGNAL     = 0U,                            ///< No signal level change at output.
    GTM_ATOM_SOMB_SIGNAL_LEVEL_CONTROL_OUTPUT_TO_1   = 1U,                            ///< Set output signal level to 1 when ATOM[i]_CH[x]_CTRL_SOMB.SL bit = 0 else output signal level to 0.
    GTM_ATOM_SOMB_SIGNAL_LEVEL_CONTROL_OUTPUT_TO_0   = 2U,                            ///< Set output signal level to 0 when ATOM[i]_CH[x]_CTRL_SOMB.SL bit = 0 else output signal level to 1.
    GTM_ATOM_SOMB_SIGNAL_LEVEL_CONTROL_TOGGLE_OUTPUT = 3U,                            ///< Toggle output signal level.
} gtm_atom_somb_signal_level_control_t;

/** Specifies the period count maximum values. */
typedef enum e_gtm_atom_period_count_max_function                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_HRES_MODE = 0x7FFFFU,                          ///< Maximum period count for HRES Mode.
    GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_CONTINUOUS_COUNTING_UP_MODE      = 0xFFFFFFU,  ///< Maximum period count for Continuous Counting Up Mode.
    GTM_ATOM_PERIOD_COUNT_MAX_FUNCTION_CONTINUOUS_COUNTING_UP_DOWN_MODE = 0x1FFFFFCU, ///< Maximum period count for Continuous Counting Up Down Mode.
} gtm_atm_period_count_max_function_t;                                                /* PRQA S 1535 # Advisory R-2.3 */

/** Specifies the duty cycle values. */
typedef enum e_gtm_atom_duty_cycle_count                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_DUTY_CYCLE_COUNT_MAX = 0xFFFFFFU,                                        ///< Maximum duty cycle count.
    GTM_ATOM_DUTY_CYCLE_COUNT_MIN = 0x0U,                                             ///< Minimum duty cycle count.
} gtm_atom_duty_cycle_count_t;                                                        /* PRQA S 1535 # Advisory R-2.3 */

/** \brief Reset CCU0. */
typedef enum e_gtm_atom_rst_ccu0                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_RESET_CCU0          = 0U,                                                ///< Reset counter on matching comparison.
    GTM_ATOM_RESET_TRIGGER_IN    = 1U,                                                ///< Reset counter on trigger of ATOM_CH_TRIGOUT[x-1:x-1].
    GTM_ATOM_RESET_EX_TRIGGER_IN = 2U,                                                ///< Reset counter on trigger of EXT_TRIGIN.
} gtm_atom_rst_ccu0_t;

/** \brief Trigger generate One-shot pulse. */
typedef enum e_gtm_atom_trigger_osm                                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_TRIGGER_OSM_CH_TRIGGER_IN = 0U,                                          ///< If ATOM[i]_CH[x]_CTRL_SOMP.RST_CCU0=1 or ATOM[i]_CH[x]_CTRL_SOMP.OSM_TRIG=1, signal ATOM_CH_TRIGIN[x:x] is selected as trigger to reset ATOM[i]_CH[x]_CN0.CN0 or to start single pulse generation.
    GTM_ATOM_TRIGGER_OSM_EX_TRIGGER_IN = 1U,                                          ///< If ATOM[i]_CH[x]_CTRL_SOMP.RST_CCU0=1 or ATOM[i]_CH[x]_CTRL_SOMP.OSM_TRIG=1, signal EXT_TRIGIN[x:x] is selected as trigger to reset ATOM[i]_CH[x]_CN0.CN0 or to start single pulse generation.
} gtm_atom_trigger_osm_t;

/** \brief Select ARU data. */
typedef enum e_gtm_atom_aru_data_sel                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_ARU_DATA_SEL_LOAD_BOTH  = 0U,                                            ///< Load both ARU words into shadow registers.
    GTM_ATOM_ARU_DATA_SEL_LOAD_LOW   = 1U,                                            ///< Load ARU low word ([23:0]) into SR0.
    GTM_ATOM_ARU_DATA_SEL_LOAD_HIGH  = 2U,                                            ///< Load ARU high word ([47:24]) into SR1.
    GTM_ATOM_ARU_DATA_SEL_PROHIBITED = 3U,                                            ///< Prohibited.
} gtm_atom_aru_data_sel_t;

/** \brief Select trigger out. */
typedef enum e_gtm_atom_trigout_sel                                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_TRIGOUT_SEL_TRIGIN     = 0U,                                             ///< Use ATOM_CH_TRIGIN[x:x] as TRIGOUT.
    GTM_ATOM_TRIGOUT_SEL_EXT_TRIGIN = 1U,                                             ///< Use EXT_TRIGIN[x:x] (after clock sync) as TRIGOUT.
    GTM_ATOM_TRIGOUT_SEL_CCU0       = 2U,                                             ///< Use ATOM_TRIG_CCU0 as TRIGOUT (TRIGOUT bit = 1).
} gtm_atom_trigout_sel_t;

/** \brief Select time base value CCM[i]_TBU_TS1 or CCM[i]_TBU_TS2. */
typedef enum e_gtm_atom_somc_tb12_sel                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMC_TB12_SEL_TS1 = 0U,                                                  ///< CCM[i]_TBU_TS1 selected for comparison.
    GTM_ATOM_SOMC_TB12_SEL_TS2 = 1U,                                                  ///< CCM[i]_TBU_TS2 selected for comparison.
} gtm_atom_somc_tb12_sel_t;

/** \brief Select time base value CCM[i]_TBU_TS1 or CCM[i]_TBU_TS2 */
typedef enum e_gtm_atom_somb_tb12_sel                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMB_TB12_SEL_TS1 = 0U,                                                  ///< CCM[i]_TBU_TS1 selected for comparison.
    GTM_ATOM_SOMB_TB12_SEL_TS2 = 1U,                                                  ///< CCM[i]_TBU_TS2 selected for comparison.
} gtm_atom_somb_tb12_sel_t;

/** \brief External forced update. */
typedef enum e_gtm_atom_soms_ext_fupd                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ATOM_SOMS_EXT_FUPD_AGC_FUPD   = 0U,                                           ///< Use ATOM_FUPD[x:x] signal from AGC to force update.
    GTM_ATOM_SOMS_EXT_FUPD_EXT_TRIGIN = 1U,                                           ///< Use EXT_TRIGIN signal to force update.
} gtm_atom_soms_ext_fupd_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_atom_instance_ctrl                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                open;                                                     ///< Whether or not channel is open.
    const timer_cfg_t     * p_cfg;                                                    ///< Pointer to initial configurations.
    R_GTM0_ATOM_Type      * p_reg;                                                    ///< Base register for this channel.
    gtm_atom_cls_reg_t    * p_atom_unit_cls;                                          ///< Cached pointer to ATOM CLS register block for the configured unit.
    gtm_atom_cls_ch_reg_t * p_atom_channel_cls;                                       ///< Cached pointer to mapped ATOM channel register block for the configured channel.
    uint32_t                period;                                                   ///< Current timer period (counts).
    void (* p_callback)(timer_callback_args_t * p_arg);                               ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                                        ///< Pointer to pre-allocated callback argument.
    void const            * p_context;                                                ///< Pointer to context to be passed into callback function.
} gtm_atom_instance_ctrl_t;

/** Optional ATOM extension configuration structure */
typedef struct st_gtm_atom_extended_cfg                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                              unit;                                        ///< ATOM unit index.
    uint8_t                              channel;                                     ///< ATOM channel index.
    bool                                 gtm_atom_trigger_source_enabled;             ///< Enable trigger source.
    bool                                 gtm_atom_time_base_trigger_enable;           ///< Enable time base trigger.
    bool                                 gtm_atom_aru_enabled;                        ///< Enable ARU routing.
    bool                                 gtm_atom_freeze_mode_enable;                 ///< enable freeze mode.
    bool                                 gtm_atom_internal_channel;                   ///< Enable internal trigger from channel
    uint8_t                              gtm_atom_aru_read_addr_0;                    ///< ARU read addr 0.
    uint8_t                              gtm_atom_aru_read_addr_1;                    ///< ARU read addr 1.
    uint32_t                             gtm_atom_tbu_time_base;                      ///< Action time base.
    gtm_atom_mode_t                      gtm_atom_mode;                               ///< ATOM mode selection.
    gtm_atom_active_state_t              gtm_atom_active_state;                       ///< Initial signal active level.
    gtm_atom_ch_clk_src_t                gtm_atom_ch_clock_source;                    ///< Clock source for ATOM channel.
    gtm_atom_channel_shadow_update_t     gtm_atom_enable_update_shadow;               ///< Enable update CM0, CM1 and CLK_SRC from SR0, SR1 and CLK_SRC_SR.
    gtm_atom_channel_force_update_t      gtm_atom_enable_force_update;                ///< Enable force update.
    gtm_atom_select_gtm_time_stamp_t     gtm_atom_timestamp_select;                   ///< TBU timestamp selection.
    bool                                 gtm_atom_enable_osm_trigger;                 ///< Enable OSM trigger.
    bool                                 gtm_atom_pcm_mode_enabled;                   ///< Enable PCM mode.
    bool                                 gtm_atom_clk_src_group_sel;                  ///< Select clock source group for U2Ax devices.
    gtm_atom_somp_hres_t                 gtm_atom_hres_enabled;                       ///< Enable high-resolution PWM.
    gtm_atom_somp_hres_microstep_t       gtm_atom_somp_hres_cm0_microstep;            ///< SOMP HRES CCU0 compare microstep.
    gtm_atom_somp_hres_microstep_t       gtm_atom_somp_hres_cm1_microstep;            ///< SOMP HRES CCU1 compare microstep.
    gtm_atom_somp_hres_microstep_t       gtm_atom_somp_hres_sr0_microstep;            ///< SOMP HRES CCU0 compare shadow microstep.
    gtm_atom_somp_hres_microstep_t       gtm_atom_somp_hres_sr1_microstep;            ///< SOMP HRES CCU1 compare shadow microstep.
    uint32_t                             gtm_atom_osm_init_value;                     ///< Initial value for OSM.
    gtm_atom_somp_mode_t                 gtm_atom_somp_mode;                          ///< SOMP counting mode.
    gtm_atom_somp_udmode_t               gtm_atom_somp_udmode;                        ///< Up/down counter mode.
    gtm_atom_somp_sr0_trig_t             gtm_atom_somp_sr0_trig;                      ///< SR0 used for ATOM_OUT_T of instance i and channel x.
    gtm_atom_somp_sr0_trig_pulse_t       gtm_atom_somp_sr0_trig_pulse;                ///< Trigger output pulse length of one cluster clock period.
    uint32_t                             gtm_atom_somp_ccu0_compare_value;            ///< CCU0 compare value.
    uint32_t                             gtm_atom_somp_ccu1_compare_value;            ///< CCU1 compare value.
    uint32_t                             gtm_atom_somp_sr0_init_value;                ///< Initialize CCU0 compare shadow.
    uint32_t                             gtm_atom_somp_sr1_init_value;                ///< Initialize CCU1 compare shadow.
    gtm_atom_rst_ccu0_t                  gtm_atom_somp_reset_ccu0;                    ///< Reset CCU0 when ATOM[i]_CH[x]_CTRL_SOMP.OSM == 0.
    gtm_atom_trigger_osm_t               gtm_atom_trigger_osm;                        ///< Trigger generate One-shot pulse.
    gtm_atom_trigout_sel_t               gtm_atom_trigout_sel;                        ///< Select trigger out.
    gtm_atom_aru_data_sel_t              gtm_atom_aru_data_sel;                       ///< Select ARU data.
    bool                                 gtm_atom_somc_aru_blocking_enable;           ///< Enable aru blocking.
    uint32_t                             gtm_atom_somc_ccm0_compare;                  ///< Initialize CCU0 compare.
    uint32_t                             gtm_atom_somc_ccm1_compare;                  ///< Initialize CCU1 compare.
    gtm_atom_somc_tb12_sel_t             gtm_atom_somc_tb12_sel;                      ///< Select TB comparison.
    gtm_atom_somc_compare_strategy_t     gtm_atom_somc_compare_strategy;              ///< SOMC compare strategy ARU = 0.
    gtm_atom_somc_signal_level_ctrl_t    gtm_atom_somc_signal_level_ctrl;             ///< signal level control somc when aru = 0.
    gtm_atom_somc_cmp_ctrl_t             gtm_atom_somc_cmp_ctrl;                      ///< CCUx compare strategy.
    gtm_atom_somc_eupm_t                 gtm_atom_somc_eupm;                          ///< Extended update mode via CPU ARU.
    gtm_atom_somc_trigout_t              gtm_atom_somc_trigout;                       ///< Select input trigger for trigger out.
    bool                                 gtm_atom_soms_double_sift_enable;            ///< Double shift output when ARU = 0.
    bool                                 gtm_atom_soms_osm_enable;                    ///< Enable one shot mode.
    uint32_t                             gtm_atom_soms_ccm0_value;                    ///< Initialize CCU0 compare.
    uint32_t                             gtm_atom_soms_ccm1_value;                    ///< Initialize CCU1 compare.
    uint32_t                             gtm_atom_soms_sr0_value;                     ///< Initialize CCU0 compare shadow.
    uint32_t                             gtm_atom_soms_sr1_value;                     ///< Initialize CCU1 compare shadow.
    gtm_atom_soms_direction_t            gtm_atom_soms_shift_direction;               ///< SOMS shift direction when ARU = 0.
    gtm_atom_soms_ext_fupd_t             gtm_atom_soms_ext_fupd;                      ///< Select force update.
    gtm_atom_output_signal_level_t       gtm_atom_output_signal_level;                ///< Signal level output control.
    bool                                 gtm_atom_interrupt_ccu0_enabled;             ///< Enable interrupt CCU0.
    bool                                 gtm_atom_interrupt_ccu1_enabled;             ///< Enable interrupt CCU1.
    gtm_atom_irq_mode_t                  gtm_atom_irq_mode;                           ///< Interrupt mode.
    gtm_atom_somb_compare_strategy_t     gtm_atom_somb_compare_strategy;              ///< SOMB compare strategy.
    gtm_atom_somb_signal_level_control_t gtm_atom_somb_signal_level_control;          ///< SOMB Signal level control.
    uint32_t                             gtm_atom_somb_sr0_init_value;                ///< Initialize CCU0 compare shadow.
    uint32_t                             gtm_atom_somb_sr1_init_value;                ///< Initialize CCU1 compare shadow.
    gtm_atom_somb_tb12_sel_t             gtm_atom_somb_tb12_sel;                      ///< Select TB comparison.
    bool                                 gtm_atom_somb_aru_blocking_enable;           ///< ARU blocking mode.
    gtm_atom_channel_control_t           gtm_atom_channel_control;                    ///< Disable/Enable channel.
    gtm_atom_output_control_t            gtm_atom_output_enable_control;              ///< Disable/Enable output.
} gtm_atom_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_atom_isr_context[GTM_ATOM_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_atom;

/** @endcond */

fsp_err_t R_GTM_ATOM_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_ATOM_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_ATOM_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                     uint32_t const              compare_match_value,
                                     timer_compare_match_t const match_channel);
fsp_err_t R_GTM_ATOM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_ATOM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_ATOM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_ATOM_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                 void (                      * p_callback)(timer_callback_args_t * const p_args),
                                 void * const                  p_context,
                                 timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_ATOM_Clear(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ATOM_GeneratePseudoIntr(timer_ctrl_t * const p_ctrl, gtm_atom_intr_type_t intr_source);
fsp_err_t R_GTM_ATOM_CompareValueSet(timer_ctrl_t * const p_ctrl, uint32_t const cm0_counts, uint32_t const cm1_counts);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_ATOM_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_ATOM)
 **********************************************************************************************************************/
