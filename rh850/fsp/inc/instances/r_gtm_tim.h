/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_GTM_TIM_H
#define R_GTM_TIM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_gtm_tim_cfg.h"
#include "r_timer_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Generic numeric constants  */
#define GTM_TIM_ZERO                           (0U)
#define GTM_TIM_ONE                            (1U)

/* Bit masks for field extraction  */
#define GTM_TIM_MASK_1BIT                      (1U)
#define GTM_TIM_MASK_2BIT                      (3U)
#define GTM_TIM_MASK_4BIT                      (0xFU)
#define GTM_TIM_MASK_8BIT                      (0xFFU)
#define GTM_TIM_MASK_24BIT                     (0x00FFFFFFU)

/* GPRx[31:24] holds ECNT[7:0] latched by the hardware when the register is captured (not TIM[i]_CH[x]_ECNT).
 * ECNT[7:1] is compared to check that GPR0 and GPR1 belong to the same sample. ECNT[0] shows the input level
 * and is not compared. */
#define GTM_TIM_GPR_ECNT_POS                   (24U)
#define GTM_TIM_GPR_ECNT_CHK_Msk               (0xFEU)

/* Mask of ECNT[7:1] after it is shifted to bits 6:0. Used to count the samples between two captures. */
#define GTM_TIM_ECNT_7BIT_Msk                  (0x7FU)

/* Maximum value of the event counters. The counters stop at this value. */
#define GTM_TIM_COUNTER_MAX                    (0xFFFFFFFFU)

/**
 * Layout of timer_callback_args_t::capture for TIMER_EVENT_INPUT_CAPTURE (same value as gtm_tim_info_t::capture):
 *   [23:0]   GPR0[23:0]
 *   [55:32]  GPR1[23:0]
 *   [56]     GTM_TIM_CAPTURE_FLAG_OVERRUN
 *   [57]     GTM_TIM_CAPTURE_FLAG_INCONSISTENT
 *   [58]     GTM_TIM_CAPTURE_FLAG_WRAP_AMBIGUOUS
 *   [59]     GTM_TIM_CAPTURE_FLAG_SAMPLES_LOST
 *   [63:60]  sample_number[3:0]
 * All other bits are 0. A flag bit set to 1 means a problem with this sample.
 * The meaning of GPR0 and GPR1 depends on the channel mode, EGPRx_SEL/GPRx_SEL and EXT_CAP_EN.
 */
#define GTM_TIM_CAPTURE_GPR1_POS               (32U)
#define GTM_TIM_CAPTURE_SEQ_POS                (60U)
#define GTM_TIM_CAPTURE_SEQ_Msk                (0xFU)

/* GPROFL: the previous sample was overwritten before it was read. */
#define GTM_TIM_CAPTURE_FLAG_OVERRUN           (((uint64_t) 1U) << 56U)

/* ECNT[7:1] of GPR0 and GPR1 are not equal: GPR0 and GPR1 may belong to different samples. */
#define GTM_TIM_CAPTURE_FLAG_INCONSISTENT      (((uint64_t) 1U) << 57U)

/* CNTOFL was handled together with this sample: cnt_overflows may be 1 lower than the real number. */
#define GTM_TIM_CAPTURE_FLAG_WRAP_AMBIGUOUS    (((uint64_t) 1U) << 58U)

/* lost_samples is valid and not 0: one or more samples were lost before this sample. */
#define GTM_TIM_CAPTURE_FLAG_SAMPLES_LOST      (((uint64_t) 1U) << 59U)

/* All problem flags of the capture data */
#define GTM_TIM_CAPTURE_FLAG_ALL_Msk           (GTM_TIM_CAPTURE_FLAG_OVERRUN | GTM_TIM_CAPTURE_FLAG_INCONSISTENT | /* PRQA S 1534 # Advisory R-2.5 */ \
                                                GTM_TIM_CAPTURE_FLAG_WRAP_AMBIGUOUS | GTM_TIM_CAPTURE_FLAG_SAMPLES_LOST)

/* Decode helper for the TIMER_EVENT_INPUT_CAPTURE callback: GPR0[23:0] of the sample */
#define GTM_TIM_CAPTURE_GPR0(capture)                                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    ((uint32_t) ((capture) & ((uint64_t) GTM_TIM_MASK_24BIT)))

/* Decode helper for the TIMER_EVENT_INPUT_CAPTURE callback: GPR1[23:0] of the sample */
#define GTM_TIM_CAPTURE_GPR1(capture)                                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    ((uint32_t) (((capture) >> GTM_TIM_CAPTURE_GPR1_POS) & ((uint64_t) GTM_TIM_MASK_24BIT)))

/* Decode helper for the TIMER_EVENT_INPUT_CAPTURE callback: sample_number[3:0] of the sample */
#define GTM_TIM_CAPTURE_SEQ(capture)                                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    ((uint32_t) (((capture) >> GTM_TIM_CAPTURE_SEQ_POS) & ((uint64_t) GTM_TIM_CAPTURE_SEQ_Msk)))

/* Decode helper for the TIMER_EVENT_INPUT_CAPTURE callback: true when no problem flag is set */
#define GTM_TIM_CAPTURE_IS_CLEAN(capture)                                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    (0U == ((capture) & GTM_TIM_CAPTURE_FLAG_ALL_Msk))

/* TIM_INP_VAL register bit positions  */
#define GTM_TIM_INP_VAL_FOUT_POS          (0U)
#define GTM_TIM_INP_VAL_FIN_POS           (8U)
#define GTM_TIM_INP_VAL_TIMIN_POS         (16U)

/* Bit positions in TIM_IN_SRC (MODE_VAL), TIM_CH_CNTS (TSSM fields), TIM_CH_CTRL.CLK_SEL and CCM_TIM_AUX_IN_SRC */
#define GTM_TIM_MODE_VAL_POS              (4U)
#define GTM_TIM_CNTS_VALUE_TSSM_POS       (0U)
#define GTM_TIM_CNTS_SHIFTCLK_POS         (16U)
#define GTM_TIM_CNTS_EXTCAP_POS           (18U)
#define GTM_TIM_CNTS_TSSM_OUT_POS         (20U)
#define GTM_TIM_CNTS_GPR0_SHADOW_POS      (22U)
#define GTM_TIM_CLK_SEL_TDU_SAMPLE_EVT    (0U)
#define GTM_TIM_SEL_OUT_N_CH_POS          (16U)

/* TIM interrupt notification masks */
#define GTM_TIM_IRQ_NOTIFY_ALL_Msk        (0x3FU)
#define GTM_TIM_IN_SRC_CH_Msk             (0x0FU)
#define GTM_TIM_IRQ_NEWVAL_Msk            (1U << 0)
#define GTM_TIM_IRQ_ECNTOFL_Msk           (1U << 1)
#define GTM_TIM_IRQ_CNTOFL_Msk            (1U << 2)
#define GTM_TIM_IRQ_GPROFL_Msk            (1U << 3)
#define GTM_TIM_IRQ_TODET_Msk             (1U << 4)
#define GTM_TIM_IRQ_GLITCHDET_Msk         (1U << 5)

/* IRQ flags that generate TIMER_EVENT_ERROR_DETECTION: GPROFL and TODET */
#define GTM_TIM_IRQ_ERROR_Msk             (GTM_TIM_IRQ_GPROFL_Msk | GTM_TIM_IRQ_TODET_Msk)

/* IRQ flags that generate TIMER_EVENT_WARNING_DETECTION: ECNTOFL, CNTOFL and GLITCHDET */
#define GTM_TIM_IRQ_WARN_Msk              (GTM_TIM_IRQ_ECNTOFL_Msk | GTM_TIM_IRQ_CNTOFL_Msk | GTM_TIM_IRQ_GLITCHDET_Msk)

#define GTM_TIM_ISR_MAX_ENTRIES           (56U) /* 8 channels per instance, up to 7 instances */

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_TIM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** TIM instance */
typedef enum e_gtm_tim_unit                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_UNIT0 = 0,                                               ///< TIM Unit 0.
    GTM_TIM_UNIT1 = 1,                                               ///< TIM Unit 1.
    GTM_TIM_UNIT2 = 2,                                               ///< TIM Unit 2.
    GTM_TIM_UNIT3 = 3,                                               ///< TIM Unit 3.
    GTM_TIM_UNIT4 = 4,                                               ///< TIM Unit 4.
    GTM_TIM_UNIT5 = 5,                                               ///< TIM Unit 5.
    GTM_TIM_UNIT6 = 6,                                               ///< TIM Unit 6.
} gtm_tim_unit_t;                                                    /* PRQA S 1535 # Advisory R-2.3 */

/** GTM TIM channel */
typedef enum e_gtm_tim_ch                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CH00 = 0,                                                ///< TIM Channel 0.
    GTM_TIM_CH01 = 1,                                                ///< TIM Channel 1.
    GTM_TIM_CH02 = 2,                                                ///< TIM Channel 2.
    GTM_TIM_CH03 = 3,                                                ///< TIM Channel 3.
    GTM_TIM_CH04 = 4,                                                ///< TIM Channel 4.
    GTM_TIM_CH05 = 5,                                                ///< TIM Channel 5.
    GTM_TIM_CH06 = 6,                                                ///< TIM Channel 6.
    GTM_TIM_CH07 = 7,                                                ///< TIM Channel 7.
} gtm_tim_ch_t;                                                      /* PRQA S 1535 # Advisory R-2.3 */

/** TIM interrupt mode (TIM_CH_IRQ_MODE) */
typedef enum e_gtm_tim_intr_type                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_INTR_LEVEL_MODE        = 0,                              ///< Interrupt mode level.
    GTM_TIM_INTR_PULSE_MODE        = 1,                              ///< Interrupt mode pulse.
    GTM_TIM_INTR_PULSE_NOTIFY_MODE = 2,                              ///< Interrupt mode pulse notify.
    GTM_TIM_INTR_SINGLE_PULSE_MODE = 3,                              ///< Interrupt mode single pulse.
} gtm_tim_intr_type_t;

/** Enable NEWVAL_IRQ */
typedef enum e_gtm_tim_newval_irq_enable                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_NEWVAL_IRQ_DISABLE = 0,                                  ///< Disable NEWVAL_IRQ.
    GTM_TIM_NEWVAL_IRQ_ENABLE  = 1,                                  ///< Enable NEWVAL_IRQ.
} gtm_tim_newval_irq_enable_t;

/** Enable NEWVAL_EIRQ */
typedef enum e_gtm_tim_newval_eirq_enable                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_NEWVAL_EIRQ_DISABLE = 0,                                 ///< Disable NEWVAL_EIRQ.
    GTM_TIM_NEWVAL_EIRQ_ENABLE  = 1,                                 ///< Enable NEWVAL_EIRQ.
} gtm_tim_newval_eirq_enable_t;

/** Enable ECNTOFL_IRQ */
typedef enum e_gtm_tim_ecntofl_irq_enable                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECNTOFL_IRQ_DISABLE = 0,                                 ///< Disable ECNTOFL_IRQ.
    GTM_TIM_ECNTOFL_IRQ_ENABLE  = 1,                                 ///< Enable ECNTOFL_IRQ.
} gtm_tim_ecntofl_irq_enable_t;

/** Enable ECNTOFL_EIRQ */
typedef enum e_gtm_tim_ecntofl_eirq_enable                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECNTOFL_EIRQ_DISABLE = 0,                                ///< Disable ECNTOFL_EIRQ.
    GTM_TIM_ECNTOFL_EIRQ_ENABLE  = 1,                                ///< Enable ECNTOFL_EIRQ.
} gtm_tim_ecntofl_eirq_enable_t;

/** Enable CNTOFL_IRQ */
typedef enum e_gtm_tim_cntofl_irq_enable                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CNTOFL_IRQ_DISABLE = 0,                                  ///< Disable CNTOFL_IRQ.
    GTM_TIM_CNTOFL_IRQ_ENABLE  = 1,                                  ///< Enable CNTOFL_IRQ.
} gtm_tim_cntofl_irq_enable_t;

/** Enable CNTOFL_EIRQ */
typedef enum e_gtm_tim_cntofl_eirq_enable                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CNTOFL_EIRQ_DISABLE = 0,                                 ///< Disable CNTOFL_EIRQ.
    GTM_TIM_CNTOFL_EIRQ_ENABLE  = 1,                                 ///< Enable CNTOFL_EIRQ.
} gtm_tim_cntofl_eirq_enable_t;

/** Enable GPROFL_IRQ */
typedef enum e_gtm_tim_gprofl_irq_enable                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPROFL_IRQ_DISABLE = 0,                                  ///< Disable GPROFL_IRQ.
    GTM_TIM_GPROFL_IRQ_ENABLE  = 1,                                  ///< Enable GPROFL_IRQ.
} gtm_tim_gprofl_irq_enable_t;

/** Enable GPROFL_EIRQ */
typedef enum e_gtm_tim_gprofl_eirq_enable                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPROFL_EIRQ_DISABLE = 0,                                 ///< Disable GPROFL_EIRQ.
    GTM_TIM_GPROFL_EIRQ_ENABLE  = 1,                                 ///< Enable GPROFL_EIRQ.
} gtm_tim_gprofl_eirq_enable_t;

/** Enable TODET_IRQ */
typedef enum e_gtm_tim_todet_irq_enable                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TODET_IRQ_DISABLE = 0,                                   ///< Disable TODET_IRQ.
    GTM_TIM_TODET_IRQ_ENABLE  = 1,                                   ///< Enable TODET_IRQ.
} gtm_tim_todet_irq_enable_t;

/** Enable TODET_EIRQ */
typedef enum e_gtm_tim_todet_eirq_enable                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TODET_EIRQ_DISABLE = 0,                                  ///< Disable TODET_EIRQ.
    GTM_TIM_TODET_EIRQ_ENABLE  = 1,                                  ///< Enable TODET_EIRQ.
} gtm_tim_todet_eirq_enable_t;

/** Enable GLITCHDET_IRQ */
typedef enum e_gtm_tim_glitchdet_irq_enable                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GLITCHDET_IRQ_DISABLE = 0,                               ///< Disable GLITCHDET_IRQ.
    GTM_TIM_GLITCHDET_IRQ_ENABLE  = 1,                               ///< Enable GLITCHDET_IRQ.
} gtm_tim_glitchdet_irq_enable_t;

/** Enable GLITCHDET_EIRQ */
typedef enum e_gtm_tim_glitchdet_eirq_enable                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GLITCHDET_EIRQ_DISABLE = 0,                              ///< Disable GLITCHDET_EIRQ.
    GTM_TIM_GLITCHDET_EIRQ_ENABLE  = 1,                              ///< Enable GLITCHDET_EIRQ.
} gtm_tim_glitchdet_eirq_enable_t;

/** TIM interrupt source. */
typedef enum e_gtm_tim_intr_src                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_IRQTYPE_NEW_VAL        = 0,                              ///< New measurement value detected by SMU of channel.
    GTM_TIM_IRQTYPE_ECNT_OVERFLOW  = 1,                              ///< ECNT counter overflow of channel.
    GTM_TIM_IRQTYPE_CNT_OVERFLOW   = 2,                              ///< CNT counter overflow of channel.
    GTM_TIM_IRQTYPE_GPR_OVERFLOW   = 3,                              ///< GPR0 and GPR1 data overflow.
    GTM_TIM_IRQTYPE_TIMEOUT_DETECT = 4,                              ///< Time out reached for input signal of channel.
    GTM_TIM_IRQTYPE_GLITCH_DETECT  = 5,                              ///< A glitch was detected by the TIM filter of channel.
    GTM_TIM_INTR_NONE              = 6,                              ///< Number of sources, not a valid source.
} gtm_tim_intr_src_t;

/** GTM TIM Channel Mode */
typedef enum e_gtm_tim_channel_mode                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_PWM_MEASUREMENT_MODE         = 0,                        ///< TIM PWM Measurement Mode (TPWM).
    GTM_TIM_PULSE_INTEGRATION_MODE       = 1,                        ///< TIM Pulse Integration Mode (TPIM).
    GTM_TIM_INPUT_EVENT_MODE             = 2,                        ///< TIM Input Event Mode (TIEM).
    GTM_TIM_INPUT_PRESCALER_MODE         = 3,                        ///< TIM Input Prescaler Mode (TIPM).
    GTM_TIM_BIT_COMPRESSION_MODE         = 4,                        ///< TIM Bit Compression Mode (TBCM).
    GTM_TIM_GATED_PERIODIC_SAMPLING_MODE = 5,                        ///< TIM Gated Periodic Sampling Mode (TGPS).
    GTM_TIM_SERIAL_SHIFT_MODE            = 6,                        ///< TIM Serial Shift Mode (TSSM).
} gtm_tim_channel_mode_t;

/** GTM TIM One Shot Mode */
typedef enum e_gtm_tim_one_shot_mode                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CONTINUOUS_OPERATION_MODE = 0,                           ///< Continuous operation mode.
    GTM_TIM_ONE_SHOT_MODE             = 1,                           ///< One shot mode.
} gtm_tim_one_shot_mode_t;

/** DSL. TPWM / TPIM: measured level. TIEM / TIPM: active edge. TGPS: gate level. TSSM: see shift_direction. */
typedef enum e_gtm_tim_signal_level_control                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_START_WITH_FALLING_EDGE = 0,                             ///< Level low measurement.
    GTM_TIM_START_WITH_RISING_EDGE  = 1,                             ///< Level high measurement.
} gtm_tim_signal_level_control_t;

/** GTM TIM Start the measurement immediately */
typedef enum e_gtm_tim_start_measurement                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_START_WITH_FIRST_ACTIVE_EDGE = 0,                        ///< Start with first active edge the measurement.
    GTM_TIM_START_AFTER_ENABLE_TIM_EN    = 1,                        ///< Start immediately after enable (TIM_EN = 1) the measurement.
} gtm_tim_start_measurement_t;

/** Select input data source for TIM channel */
typedef enum e_gtm_tim_input_source_chx                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_INPUT_SOURCE_CHX_LOCAL_FILTER_UNIT = 0,                  ///< Use input data of local filter unit for channel measurements.
    GTM_TIM_INPUT_SOURCE_CHX_PREVIOUS_CHANNEL  = 1,                  ///< Use input data of previous channel (after filter unit) for channel measurements.
} gtm_tim_input_source_chx_t;

/** Swap point in time of capturing TIM_CH_CNTS and TIM_CH_GPR1 */
typedef enum e_gtm_tim_swap_point                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_SWAP_POINT_NO_SWAP   = 0,                                ///< No swap point, normal operation.
    GTM_TIM_SWAP_POINT_SWAP_TIME = 1,                                ///< inactive edge will capture data in TIM[i]_CH[x]_GPR1; TIM_NEWVAL_IRQ event will capture data in TIM[i]_CH[x]_CNTS.
} gtm_tim_swap_point_t;

/** GTM TIM CMU clock source select for TIM_CHx */
typedef enum e_gtm_tim_ccm_clk_res                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CCM_CLK_RES_0 = 0,                                       ///< CCM[i]_CLK_RES[0:0] resolution in use.
    GTM_TIM_CCM_CLK_RES_1 = 1,                                       ///< CCM[i]_CLK_RES[1:1] resolution in use.
    GTM_TIM_CCM_CLK_RES_2 = 2,                                       ///< CCM[i]_CLK_RES[2:2] resolution in use.
    GTM_TIM_CCM_CLK_RES_3 = 3,                                       ///< CCM[i]_CLK_RES[3:3] resolution in use.
    GTM_TIM_CCM_CLK_RES_4 = 4,                                       ///< CCM[i]_CLK_RES[4:4] resolution in use.
    GTM_TIM_CCM_CLK_RES_5 = 5,                                       ///< CCM[i]_CLK_RES[5:5] resolution in use.
    GTM_TIM_CCM_CLK_RES_6 = 6,                                       ///< CCM[i]_CLK_RES[6:6] resolution in use.
    GTM_TIM_CCM_CLK_RES_7 = 7,                                       ///< CCM[i]_CLK_RES[7:7] resolution in use.
} gtm_tim_ccm_clk_res_t;

/** GTM TIM Ignore signal level */
typedef enum e_gtm_tim_ignore_signal_level                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_IGNORE_SIGNAL_LEVEL_USE_DSL    = 0,                      ///< Use TIM[i]_CH[x]_CTRL.DSL bit for selecting active signal level (TIEM).
    GTM_TIM_IGNORE_SIGNAL_LEVEL_IGNORE_DSL = 1,                      ///< Ignore TIM[i]_CH[x]_CTRL.DSL and treat both edges as active edge (TIEM).
} gtm_tim_ignore_signal_level_t;

/** Enables resetting of counter in certain modes */
typedef enum e_gtm_tim_ecnt_reset_mode0                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECNT_RESET_ACTIVE_EDGE = 0,                              ///< ECNT in wrap around mode, CNT reset on active edge.
    GTM_TIM_ECNT_RESET_BOTH_EDGE   = 1,                              ///< ECNT in wrap around mode, CNT reset on both edge.
} gtm_tim_ecnt_reset_mode0_t;

/** Enables resetting of counter in certain modes */
typedef enum e_gtm_tim_ecnt_reset_mode5                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECNT_RESET_WRAP_AROUND       = 0,                        ///< ECNT counter operating in wrap around mode.
    GTM_TIM_ECNT_RESET_PERIODIC_SAMPLING = 1,                        ///< ECNT counter is reset with periodic sampling.
} gtm_tim_ecnt_reset_mode5_t;

/** Enables resetting of counter in certain modes */
typedef enum e_gtm_tim_ecnt_reset_mode6                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECNT_RESET_SHIFT_REGISTER_INITIAL_0 = 0,                 ///< Shift register initial polarity to 0.
    GTM_TIM_ECNT_RESET_SHIFT_REGISTER_INITIAL_1 = 1,                 ///< Shift register initial polarity to 1.
} gtm_tim_ecnt_reset_mode6_t;

/** GTM TIM Selection for TIM_CH_CNTS register */
typedef enum e_gtm_tim_cnts_source                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CNTS_SOURCE_USE_CNT_AS_INPUT     = 0,                    ///< Use TIM[i]_CH[x]_CNT register as input.
    GTM_TIM_CNTS_SOURCE_USE_TBU_TS0_AS_INPUT = 1,                    ///< Use TIM_TBU_TS0 as input.
} gtm_tim_cnts_source_t;

/** GTM TIM Selection for TIM_CH_GPR0 register */
typedef enum e_gtm_tim_gpr0_source                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR0_SOURCE_USE_TS0_AS_INPUT  = 0,                       ///< Use TIM_TBU_TS0 as input.
    GTM_TIM_GPR0_SOURCE_USE_TS1_AS_INPUT  = 1,                       ///< Use TIM_TBU_TS1 as input.
    GTM_TIM_GPR0_SOURCE_USE_TS2_AS_INPUT  = 2,                       ///< Use TIM_TBU_TS2 as input.
    GTM_TIM_GPR0_SOURCE_USE_CNTS_AS_INPUT = 3,                       ///< Use TIM[i]_CH[x]_CNTS as input.
} gtm_tim_gpr0_source_t;

/** GTM TIM Selection for TIM_CH_GPR0 register with Extension */
typedef enum e_gtm_tim_gpr0_extension                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR0_EXTENSION_USE_ECNT_INPUT    = 0,                    ///< Use TIM[i]_CH[x]_ECNT as input.
    GTM_TIM_GPR0_EXTENSION_USE_INP_VAL_INPUT = 1,                    ///< Use TIM[i]_INP_VAL as input.
} gtm_tim_gpr0_extension_t;

/** GTM TIM Selection for TIM_CH_GPR1 register */
typedef enum e_gtm_tim_gpr1_source                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR1_SOURCE_USE_TS0_AS_INPUT = 0,                        ///< Use TIM_TBU_TS0 as input.
    GTM_TIM_GPR1_SOURCE_USE_TS1_AS_INPUT = 1,                        ///< Use TIM_TBU_TS1 as input.
    GTM_TIM_GPR1_SOURCE_USE_TS2_AS_INPUT = 2,                        ///< Use TIM_TBU_TS2 as input.
    GTM_TIM_GPR1_SOURCE_USE_CNT_AS_INPUT = 3,                        ///< Use TIM[i]_CH[x]_CNT as input.
} gtm_tim_gpr1_source_t;

/** GTM TIM Selection for TIM_CH_GPR1 register with Extension */
typedef enum e_gtm_tim_gpr1_extension                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR1_EXTENSION_USE_ECNT_INPUT    = 0,                    ///< Use TIM[i]_CH[x]_ECNT as input.
    GTM_TIM_GPR1_EXTENSION_USE_INP_VAL_INPUT = 1,                    ///< Use TIM[i]_INP_VAL as input.
} gtm_tim_gpr1_extension_t;

/** GTM TIM Enable Filter Mode */
typedef enum e_gtm_tim_filter_state                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_FILTER_STATE_DISABLE = 0,                                ///< Filter disabled.
    GTM_TIM_FILTER_STATE_ENABLE  = 1,                                ///< Filter enabled.
} gtm_tim_filter_state_t;

/** GTM TIM Input using TDU_SAMPLE_EVT or CMU_CLK_RES */
typedef enum e_gtm_tim_eclk_sel                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECLK_SEL_USE_CMU = 0,                                    ///< Use CMU_CLK_RES as input.
    GTM_TIM_ECLK_SEL_USE_TDU = 1,                                    ///< Use TDU_SAMPLE_EVT as input.
} gtm_tim_eclk_sel_t;

/** GTM TIM Extension GRP0 */
typedef enum e_gtm_tim_extension_gpr0                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_EXTENSION_GPR0_0 = 0,                                    ///< EGPR0_SEL = 0: GPR0_SEL selects TS0, TS1, TS2 or CNTS.
    GTM_TIM_EXTENSION_GPR0_1 = 1,                                    ///< EGPR0_SEL = 1: GPR0_SEL selects ECNT or INP_VAL.
} gtm_tim_extension_gpr0_t;

/** GTM TIM Extension GRP1 */
typedef enum e_gtm_tim_extension_gpr1                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_EXTENSION_GPR1_0 = 0,
    GTM_TIM_EXTENSION_GPR1_1 = 1,                                    ///< EGPR1_SEL = 0: GPR1_SEL selects TS0, TS1, TS2 or CNT.
} gtm_tim_extension_gpr1_t;                                          ///< EGPR1_SEL = 1: GPR1_SEL selects ECNT or INP_VAL.

/** GTM TIM Filter Rising Mode */
typedef enum e_gtm_tim_filter_mode_rising                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_FILTER_MODE_RISING_IMMEDIATE_EDGE_PROPAGATION      = 0,  ///< Immediate edge propagation mode.
    GTM_TIM_FILTER_MODE_RISING_INDIVIDUAL_DEGLITCH_TIME_UPDOWN = 1,  ///< Individual deglitch time mode (Up Down).
    GTM_TIM_FILTER_MODE_RISING_INDIVIDUAL_DEGLITCH_TIME_HOLD   = 2,  ///< Individual deglitch time mode (Hold).
    GTM_TIM_FILTER_MODE_RISING_INDIVIDUAL_DEGLITCH_TIME_RESET  = 3,  ///< Individual deglitch time mode (Reset).
} gtm_tim_filter_mode_rising_t;

/** GTM TIM Filter Falling Mode */
typedef enum e_gtm_tim_filter_mode_falling                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_FILTER_MODE_FALLING_IMMEDIATE_EDGE_PROPAGATION      = 0, ///< Immediate edge propagation mode.
    GTM_TIM_FILTER_MODE_FALLING_INDIVIDUAL_DEGLITCH_TIME_UPDOWN = 1, ///< Individual deglitch time mode (Up Down).
    GTM_TIM_FILTER_MODE_FALLING_INDIVIDUAL_DEGLITCH_TIME_HOLD   = 2, ///< Individual deglitch time mode (Hold).
    GTM_TIM_FILTER_MODE_FALLING_INDIVIDUAL_DEGLITCH_TIME_RESET  = 3, ///< Individual deglitch time mode (Reset).
} gtm_tim_filter_mode_falling_t;

/** Filter counter Frequency Selection */
typedef enum e_gtm_tim_filter_counter_freq                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_FILTER_COUNTER_FREQ_CMU_CLK0 = 0,                        ///< FLT_CNT counts with CMU_CLK0.
    GTM_TIM_FILTER_COUNTER_FREQ_CMU_CLK1 = 1,                        ///< FLT_CNT counts with CMU_CLK1.
    GTM_TIM_FILTER_COUNTER_FREQ_CMU_CLK6 = 2,                        ///< FLT_CNT counts with CMU_CLK6.
    GTM_TIM_FILTER_COUNTER_FREQ_CMU_CLK7 = 3,                        ///< FLT_CNT counts with CMU_CLK7.
} gtm_tim_filter_counter_freq_t;

/** GTM TIM Channel Input Control */
typedef enum e_gtm_tim_channel_input_control                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CURRENT_CHANNEL  = 0,                                    ///< Use signal TIM_INx as input for channel x.
    GTM_TIM_ADJACENT_CHANNEL = 1,                                    ///< Use signal TIM_INx-1 as input for channel x.
} gtm_tim_channel_input_control_t;

/** GTM TIM Input Source AUX_IN */
typedef enum e_gtm_tim_aux_in_source                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_AUX_IN_SOURCE_DTM0_OUT0 = 0,                             ///< DTM0_OUT0 as AUX_IN source.
    GTM_TIM_AUX_IN_SOURCE_DTM4_OUT0 = 1,                             ///< DTM4_OUT0 as AUX_IN source.
    GTM_TIM_AUX_IN_SOURCE_DTM0_OUT1 = 2,                             ///< DTM0_OUT1 as AUX_IN source.
    GTM_TIM_AUX_IN_SOURCE_DTM4_OUT1 = 3,                             ///< DTM4_OUT1 as AUX_IN source.
} gtm_tim_aux_in_source_t;

/** GTM TIM Use LUT */
typedef enum e_gtm_tim_lut_mode                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_LUT_MODE_NOT_USE          = 0,                           ///< No LUT.
    GTM_TIM_LUT_MODE_WITH_EXT_CAPTURE = 1,                           ///< Simple Lookup Table.
    GTM_TIM_LUT_MODE_WITH_FOUT_PREV   = 2,                           ///< Full Lookup Table.
    GTM_TIM_LUT_MODE_USE_TSSM_OUT     = 3,                           ///< Full LUT and special mode (ARU or TSSM interface).
} gtm_tim_lut_mode_t;

/** GTM TIM Slicing without LUT */
typedef enum e_gtm_tim_slicing_without_lut                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_SLICE2_1x24BIT = 0,    ///< Combine slice2, slice1, slice0 to one 24bit counter.
    GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_1x16BIT        = 1,    ///< Combine slice1, slice0 to one 16bit counter use slice2 as one 8bit counter.
    GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_SLICE2_3x8BIT  = 2,    ///< Use slice2, slice1, slice0 as three 8bit counters.
    GTM_TIM_SLICING_WITHOUT_LUT_SLICE0_SLICE1_2x8BIT         = 3,    ///< Use slice1, slice0 as two 8bit counters.
} gtm_tim_slicing_without_lut_t;

/** GTM TIM Slicing with LUT */
typedef enum e_gtm_tim_slicing_with_lut                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_SLICING_WITH_LUT_SLICE0_SLICE1_1x16BIT = 1,              ///< Combine slice1, slice0 to one 16bit slice2 not usable.
    GTM_TIM_SLICING_WITH_LUT_SLICE0_SLICE1_2x8BIT  = 2,              ///< Use slice1, slice0 as two 8bit counters slice2 not usable.
    GTM_TIM_SLICING_WITH_LUT_2x8BIT                = 3,              ///< Use slice1, slice0 as two 8bit counters.
} gtm_tim_slicing_with_lut_t;

typedef enum e_gtm_tim_ext_cap_src                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_EXTCAP_SRC_NEWVAL_EVT     = 0,                           ///< NEWVAL_EVT of following channel selected.
    GTM_TIM_EXTCAP_SRC_AUX_IN         = 1,                           ///< AUX_IN selected.
    GTM_TIM_EXTCAP_SRC_CNTOFL_EVT     = 2,                           ///< CNTOFL_EVT of following channel selected.
    GTM_TIM_EXTCAP_SRC_TIM_IN         = 3,                           ///< CICTRL 0: TIM_INx, 1: TIM_INx-1.
    GTM_TIM_EXTCAP_SRC_ECNTOFL_EVT    = 4,                           ///< ECNTOFL_EVT of following channel selected.
    GTM_TIM_EXTCAP_SRC_TODET_EVT      = 5,                           ///< TODET_EVT of following channel selected.
    GTM_TIM_EXTCAP_SRC_GLITCHDET_EVT  = 6,                           ///< GLITCHDET_EVT of following channel selected.
    GTM_TIM_EXTCAP_SRC_GPROFL_EVT     = 7,                           ///< GPROFL_EVT of following channel selected.
    GTM_TIM_EXTCAP_SRC_CCM_CLK_RES    = 8,                           ///< CCM[i]_CLK_RES selected by TIM[i]_CH[x]_CTRL.CLK_SEL of following channel.
    GTM_TIM_EXTCAP_SRC_REDGE_DET      = 9,                           ///< REDGE_DET of following channel selected.
    GTM_TIM_EXTCAP_SRC_FEDGE_DET      = 10,                          ///< FEDGE_DET of following channel selected.
    GTM_TIM_EXTCAP_SRC_BOTH_EDGES     = 11,                          ///< Logical or of (FEDGE_DET, REDGE_DET) of following channel selected.
    GTM_TIM_EXTCAP_SRC_TDU_SAMPLE_EVT = 12,                          ///< TDU_SAMPLE_EVT of local TDU selected.
    GTM_TIM_EXTCAP_SRC_TDU_WORD_EVT   = 13,                          ///< TDU_WORD_EVT of local TDU selected.
    GTM_TIM_EXTCAP_SRC_TDU_FRAME_EVT  = 14,                          ///< TDU_FRAME_EVT of local TDU selected.
} gtm_tim_ext_cap_src_t;

/**  Use TDU_SAMPLE_EVT as Timeout Clock  */
typedef enum e_gtm_tim_tdu_tcs_use_sample_evt                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_TO_CNT_USE_CMU_CLK        = 0,                       ///< CMU_CLK selected by TCS is in use by TO_CNT.
    GTM_TIM_TDU_TO_CNT_USE_TDU_SAMPLE_EVT = 1,                       ///< TDU_SAMPLE_EVT clocks TO_CNT (not TCS).
} gtm_tim_tdu_tcs_use_sample_evt_t;

/**  Define clocking of TO_CNT, TO_CNT1  */
typedef enum e_gtm_tim_tdu_same_cnt_clk                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_TO_CNT1_USE_TDU_WORD_EVT = 0,                        ///< TO_CNT1 clocked on tdu_word_evt.
    GTM_TIM_TDU_TO_CNT1_USE_AS_TO_CNT    = 1,                        ///< TO_CNT1 uses same clock as TO_CNT.
} gtm_tim_tdu_same_cnt_clk_t;

/**  Timeout clock selection  */
typedef enum e_gtm_tim_tdu_tcs                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_TCS_CCM_RES_0 = 0,                                   ///< CCM[i]_CLK_RES[0:0] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_1 = 1,                                   ///< CCM[i]_CLK_RES[1:1] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_2 = 2,                                   ///< CCM[i]_CLK_RES[2:2] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_3 = 3,                                   ///< CCM[i]_CLK_RES[3:3] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_4 = 4,                                   ///< CCM[i]_CLK_RES[4:4] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_5 = 5,                                   ///< CCM[i]_CLK_RES[5:5] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_6 = 6,                                   ///< CCM[i]_CLK_RES[6:6] resolution in use.
    GTM_TIM_TDU_TCS_CCM_RES_7 = 7,                                   ///< CCM[i]_CLK_RES[7:7] resolution in use.
} gtm_tim_tdu_tcs_t;

/**  Timeout control  */
typedef enum e_gtm_tim_tdu_timeout_ctrl                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_TOCTRL_RISING  = 1,                                  ///< enable for rising edge only.
    GTM_TIM_TDU_TOCTRL_FALLING = 2,                                  ///< enable for falling edge only.
    GTM_TIM_TDU_TOCTRL_BOTH    = 3,                                  ///< enable for both edges.
} gtm_tim_tdu_timeout_ctrl_t;

/**  Defines condition which will start the TDU unit.  */
typedef enum e_gtm_tim_tdu_start                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_START_IMMEDIATE_ON_000_EVENT      = 0,               ///< Start once immediate on TDU_START_000_EVENT.
    GTM_TIM_TDU_START_FIRST_CMUCLK_ON_TIM_EN      = 1,               ///< Start once with occurrence of first cmu_clk selected by TIM[i]_CH[x]_CTRL.CLK_SEL.
    GTM_TIM_TDU_START_FIRST_EDGE_RESTART_ON_FRAME = 2,               ///< Start once with occurrence of first active edge selected by TIM[i]_CH[x]_CTRL.TOCTRL; restart on TDU_FRAME_EVT if TDU is stopped.
    GTM_TIM_TDU_START_FIRST_EDGE_ONCE             = 3,               ///< Start once with occurrence of first active edge selected by TIM[i]_CH[x]_CTRL.TOCTRL.
    GTM_TIM_TDU_START_EXT_CAP_RESTART             = 4,               ///< Start/restart with occurrence of external capture event.
    GTM_TIM_TDU_START_FIRST_CMUCLK_RESTART        = 5,               ///< Start/restart with occurrence of first cmu_clk selected by TIM[i]_CH[x]_CTRL.CLK_SEL.
    GTM_TIM_TDU_START_EXT_CAP_RESTART_ON_FRAME    = 6,               ///< Start once with occurrence of external capture event; restart on TDU_FRAME_EVT if TDU is stopped.
    GTM_TIM_TDU_START_FIRST_EDGE_RESTART          = 7,               ///< Start/restart with occurrence of first active edge selected by TIM[i]_CH[x]_CTRL.TOCTRL.
} gtm_tim_tdu_start_t;

/**  Defines condition which will stop the TDU unit.  */
/** For SLICING == 2 or 3 */
typedef enum e_gtm_tim_tdu_stop_sl23   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_STOP_SL23_IMMEDIATE_ON_TOCTRL0  = 0,
    GTM_TIM_TDU_STOP_SL23_ON_WORD_OR_TOCTRL0    = 1,
    GTM_TIM_TDU_STOP_SL23_ON_FRAME_OR_TOCTRL0   = 2,
    GTM_TIM_TDU_STOP_SL23_ON_TIMEOUT_OR_TOCTRL0 = 3,
    GTM_TIM_TDU_STOP_SL23_EXTCAP_OR_TOCTRL0     = 4,
    GTM_TIM_TDU_STOP_SL23_COMPLEX_WORD_TO_CNT   = 5,
    GTM_TIM_TDU_STOP_SL23_COMPLEX_FRAME_TO_CNT  = 6,
} gtm_tim_tdu_stop_sl23_t;

/** For SLICING == 0 or 1*/
typedef enum e_gtm_tim_tdu_stop_sl01   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_STOP_SL01_IMMEDIATE_ON_TOCTRL0  = 0,
    GTM_TIM_TDU_STOP_SL01_ON_WORD_OR_TOCTRL0    = 1,
    GTM_TIM_TDU_STOP_SL01_ON_FRAME_OR_TOCTRL0   = 2,
    GTM_TIM_TDU_STOP_SL01_ON_TIMEOUT_OR_TOCTRL0 = 3,
    GTM_TIM_TDU_STOP_SL01_EXTCAP_OR_TOCTRL0     = 4,
} gtm_tim_tdu_stop_sl01_t;

/**  Defines condition which will resynchronize the TDU unit.  */
/** For SLICING == 0 */
typedef enum e_gtm_tim_tdu_resync_sl0  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_RESYNC_SL0_0000 = 0,
    GTM_TIM_TDU_RESYNC_SL0_0001 = 1,
    GTM_TIM_TDU_RESYNC_SL0_0010 = 2,
    GTM_TIM_TDU_RESYNC_SL0_0011 = 3,
    GTM_TIM_TDU_RESYNC_SL0_0100 = 4,
    GTM_TIM_TDU_RESYNC_SL0_0101 = 5,
    GTM_TIM_TDU_RESYNC_SL0_0110 = 6,
    GTM_TIM_TDU_RESYNC_SL0_0111 = 7,
    GTM_TIM_TDU_RESYNC_SL0_1000 = 8,
    GTM_TIM_TDU_RESYNC_SL0_1001 = 9,
    GTM_TIM_TDU_RESYNC_SL0_1010 = 10,
    GTM_TIM_TDU_RESYNC_SL0_1011 = 11,
    GTM_TIM_TDU_RESYNC_SL0_1100 = 12,
    GTM_TIM_TDU_RESYNC_SL0_1101 = 13,
    GTM_TIM_TDU_RESYNC_SL0_1110 = 14,
    GTM_TIM_TDU_RESYNC_SL0_1111 = 15,
} gtm_tim_tdu_resync_sl0_t;

/** For SLICING == 1 */
typedef enum e_gtm_tim_tdu_resync_sl1  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_RESYNC_SL1_0000 = 0,
    GTM_TIM_TDU_RESYNC_SL1_0001 = 1,
    GTM_TIM_TDU_RESYNC_SL1_0010 = 2,
    GTM_TIM_TDU_RESYNC_SL1_0011 = 3,
    GTM_TIM_TDU_RESYNC_SL1_0100 = 4,
    GTM_TIM_TDU_RESYNC_SL1_0101 = 5,
    GTM_TIM_TDU_RESYNC_SL1_0110 = 6,
    GTM_TIM_TDU_RESYNC_SL1_0111 = 7,
    GTM_TIM_TDU_RESYNC_SL1_1000 = 8,
    GTM_TIM_TDU_RESYNC_SL1_1001 = 9,
    GTM_TIM_TDU_RESYNC_SL1_1010 = 10,
    GTM_TIM_TDU_RESYNC_SL1_1011 = 11,
    GTM_TIM_TDU_RESYNC_SL1_1100 = 12,
    GTM_TIM_TDU_RESYNC_SL1_1101 = 13,
    GTM_TIM_TDU_RESYNC_SL1_1110 = 14,
    GTM_TIM_TDU_RESYNC_SL1_1111 = 15,
} gtm_tim_tdu_resync_sl1_t;

/** For SLICING == 2 */
typedef enum e_gtm_tim_tdu_resync_sl2  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_RESYNC_SL2_0000 = 0,
    GTM_TIM_TDU_RESYNC_SL2_0001 = 1,
    GTM_TIM_TDU_RESYNC_SL2_0010 = 2,
    GTM_TIM_TDU_RESYNC_SL2_0011 = 3,
    GTM_TIM_TDU_RESYNC_SL2_0100 = 4,
    GTM_TIM_TDU_RESYNC_SL2_0101 = 5,
    GTM_TIM_TDU_RESYNC_SL2_0110 = 6,
    GTM_TIM_TDU_RESYNC_SL2_0111 = 7,
    GTM_TIM_TDU_RESYNC_SL2_1000 = 8,
    GTM_TIM_TDU_RESYNC_SL2_1001 = 9,
    GTM_TIM_TDU_RESYNC_SL2_1010 = 10,
    GTM_TIM_TDU_RESYNC_SL2_1011 = 11,
    GTM_TIM_TDU_RESYNC_SL2_1100 = 12,
    GTM_TIM_TDU_RESYNC_SL2_1101 = 13,
    GTM_TIM_TDU_RESYNC_SL2_1110 = 14,
    GTM_TIM_TDU_RESYNC_SL2_1111 = 15,
} gtm_tim_tdu_resync_sl2_t;

/** For SLICING == 3 */
typedef enum e_gtm_tim_tdu_resync_sl3  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_RESYNC_SL3_0000 = 0,
    GTM_TIM_TDU_RESYNC_SL3_0001 = 1,
    GTM_TIM_TDU_RESYNC_SL3_0010 = 2,
    GTM_TIM_TDU_RESYNC_SL3_0011 = 3,
    GTM_TIM_TDU_RESYNC_SL3_0100 = 4,
    GTM_TIM_TDU_RESYNC_SL3_0101 = 5,
    GTM_TIM_TDU_RESYNC_SL3_0110 = 6,
    GTM_TIM_TDU_RESYNC_SL3_0111 = 7,
    GTM_TIM_TDU_RESYNC_SL3_1000 = 8,
    GTM_TIM_TDU_RESYNC_SL3_1001 = 9,
    GTM_TIM_TDU_RESYNC_SL3_1010 = 10,
    GTM_TIM_TDU_RESYNC_SL3_1011 = 11,
    GTM_TIM_TDU_RESYNC_SL3_1110 = 14,
    GTM_TIM_TDU_RESYNC_SL3_1111 = 15,
} gtm_tim_tdu_resync_sl3_t;

/** Select input data source for TDU */
typedef enum e_gtm_tim_tdu_use_prev_in                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_USE_LOCAL_FILTER = 0,                      ///< Use input data of local filter for TDU.
    GTM_TIM_TDU_USE_PREV_CHANNEL = 1,                      ///< Use input data of previous channel (after filter unit) for TDU.
} gtm_tim_tdu_use_prev_in_t;

/** Selection of source for TIM_TODET_IRQ */
typedef enum e_gtm_tim_tdu_todet_irq_src                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_USE_TDU_TIMEOUT_EVT = 0,                   ///< Use TDU_TIMEOUT_EVT.
    GTM_TIM_TDU_USE_TDU_WORD_EVT    = 1,                   ///< Use TDU_WORD_EVT.
    GTM_TIM_TDU_USE_TDU_FRAME_EVT   = 2,                   ///< Use TDU_FRAME_EVT.
    GTM_TIM_TDU_USE_TDU_SAMPLE_EVT  = 3,                   ///< Use TDU_SAMPLE_EVT.
} gtm_tim_tdu_todet_irq_src_t;

/** TRIGGER signal output select */
typedef enum e_gtm_map_trigger_output_sel                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TRIGGER_OUTPUT_TIM_MAP_DATA0 = 0,              ///< TIM_MAP_DATA[0] selected as TRIGGER output signal.
    GTM_MAP_TRIGGER_OUTPUT_TSPP0         = 1,              ///< TSPP0 output selected as TRIGGER output signal.
} gtm_map_trigger_output_sel_t;

/** STATE signal output select */
typedef enum e_gtm_map_state_output_sel                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_STATE_OUTPUT_TIM_MAP_DATA1 = 0,                ///< TIM_MAP_DATA[1][48:48] selected as STATE output signal.
    GTM_MAP_STATE_OUTPUT_TIM_MAP_DATA2 = 1,                ///< TIM_MAP_DATA[2][48:48] selected as STATE output signal.
    GTM_MAP_STATE_OUTPUT_TIM_MAP_DATA3 = 2,                ///< TIM_MAP_DATA[3][48:48] selected as STATE output signal.
    GTM_MAP_STATE_OUTPUT_TIM_MAP_DATA4 = 3,                ///< TIM_MAP_DATA[4][48:48] selected as STATE output signal.
    GTM_MAP_STATE_OUTPUT_TIM_MAP_DATA5 = 4,                ///< TIM_MAP_DATA[5][48:48] selected as STATE output signal.
    GTM_MAP_STATE_OUTPUT_TSPP0         = 5,                ///< TSPP1 output selected as STATE (enum name is TSPP0).
} gtm_map_state_output_sel_t;

/** TIM_MAP_DATA6 input level that encodes TRIGGER in forward direction (MAP_CTRL.LSEL) */
typedef enum e_gtm_map_data6_input_sel                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_DATA6_INPUT_0 = 0,                             ///< TIM_MAP_DATA[6][48:48] input level '0' encodes TRIGGER in forward direction.
    GTM_MAP_DATA6_INPUT_1 = 1,                             ///< TIM_MAP_DATA[6][48:48] input level '1' encodes TRIGGER in forward direction.
} gtm_map_data6_input_sel_t;

/** Enable of TSPP0 subunit */
typedef enum e_gtm_map_tspp0_mode                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP0_DISABLED = 0,                            ///< TSPP0 disabled.
    GTM_MAP_TSPP0_ENABLED  = 1,                            ///< TSPP0 enabled.
} gtm_map_tspp0_mode_t;

/** DIR level definition bit */
typedef enum e_gtm_map_tspp0_dir_level_def                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP0_DIR_LEVEL_NORMAL   = 0,                  ///< SPE[i]_DIR signal is routed through as is.
    GTM_MAP_TSPP0_DIR_LEVEL_INVERTED = 1,                  ///< SPE[i]_DIR signal is inverted.
} gtm_map_tspp0_dir_level_def_t;

/** Disable of TSPP0 TIM_MAP_DATA0 input line */
typedef enum e_gtm_map_tspp0_input0_line_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP0_INPUT0_LINE_ENABLED  = 0,                ///< Input line enabled.
    GTM_MAP_TSPP0_INPUT0_LINE_DISABLED = 1,                ///< Input line disabled; input for TSPP0 is set to 0.
} gtm_map_tspp0_input0_line_ctrl_t;

/** Disable of TSPP0 TIM_MAP_DATA1 input line */
typedef enum e_gtm_map_tspp0_input1_line_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP0_INPUT1_LINE_ENABLED  = 0,                ///< Input line enabled.
    GTM_MAP_TSPP0_INPUT1_LINE_DISABLED = 1,                ///< Input line disabled; input for TSPP0 is set to 0.
} gtm_map_tspp0_input1_line_ctrl_t;

/** Disable of TSPP0 TIM_MAP_DATA2 input line */
typedef enum e_gtm_map_tspp0_input2_line_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP0_INPUT2_LINE_ENABLED  = 0,                ///< Input line enabled.
    GTM_MAP_TSPP0_INPUT2_LINE_DISABLED = 1,                ///< Input line disabled; input for TSPP0 is set to 0.
} gtm_map_tspp0_input2_line_ctrl_t;

/** Enable of TSPP1 subunit */
typedef enum e_gtm_map_tspp1_mode                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP1_DISABLED = 0,                            ///< TSPP1 disabled.
    GTM_MAP_TSPP1_ENABLED  = 1,                            ///< TSPP1 enabled.
} gtm_map_tspp1_mode_t;

/** DIR level definition bit */
typedef enum e_gtm_map_tspp1_dir_level_def                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP1_DIR_LEVEL_NORMAL   = 0,                  ///< SPE[i]_DIR signal is routed through as is.
    GTM_MAP_TSPP1_DIR_LEVEL_INVERTED = 1,                  ///< SPE[i]_DIR signal is inverted.
} gtm_map_tspp1_dir_level_def_t;

/** Disable of TSPP1 TIM_MAP_DATA0 input line */
typedef enum e_gtm_map_tspp1_input0_line_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP1_INPUT0_LINE_ENABLED  = 0,                ///< Input line enabled.
    GTM_MAP_TSPP1_INPUT0_LINE_DISABLED = 1,                ///< Input line disabled; input for TSPP1 is set to 0.
} gtm_map_tspp1_input0_line_ctrl_t;

/** Disable of TSPP1 TIM_MAP_DATA1 input line */
typedef enum e_gtm_map_tspp1_input1_line_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP1_INPUT1_LINE_ENABLED  = 0,                ///< Input line enabled.
    GTM_MAP_TSPP1_INPUT1_LINE_DISABLED = 1,                ///< Input line disabled; input for TSPP1 is set to 0.
} gtm_map_tspp1_input1_line_ctrl_t;

/** Disable of TSPP1 TIM_MAP_DATA2 input line */
typedef enum e_gtm_map_tspp1_input2_line_ctrl              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MAP_TSPP1_INPUT2_LINE_ENABLED  = 0,                ///< Input line enabled.
    GTM_MAP_TSPP1_INPUT2_LINE_DISABLED = 1,                ///< Input line disabled; input for TSPP1 is set to 0.
} gtm_map_tspp1_input2_line_ctrl_t;

/** LUT_IN0 input source: 4-bit TIM_IN_SRC field of the channel. 0110b is read back as 0011b */
typedef enum e_gtm_tim_lut_in0_source                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_LUT_IN0_TIM_IN  = 5,                           ///< 0101b: TIM_IN
    GTM_TIM_LUT_IN0_AUX_IN  = 6,                           ///< 0110b: AUX_IN
    GTM_TIM_LUT_IN0_STATE_0 = 9,                           ///< 1001b
    GTM_TIM_LUT_IN0_STATE_1 = 10,                          ///< 1010b
} gtm_tim_lut_in0_source_t;

/** GTM TIM TDU Enable */
typedef enum e_gtm_tim_tdu_enable                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TDU_DISABLE = 0,                               ///< TDU disable.
    GTM_TIM_TDU_ENABLE  = 1,                               ///< TDU enable.
} gtm_tim_tdu_enable_t;

/** GPR0 and GPR1 values routed to ARU */
typedef enum e_gtm_tim_aru_en                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ARU_NOT_ROUTED = 0,                            ///< Registers content not routed.
    GTM_TIM_ARU_ROUTED     = 1,                            ///< Registers content routed.
} gtm_tim_aru_en_t;

/** GTM TIM ECNT overflow behavior */
typedef enum e_gtm_tim_ecnt_ovf_behavior                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_ECNT_OVF_BEHAVIOR_SIGNALLED_ON_WIDTH_8    = 0, ///< Overflow signalled on ECNT bit width = 8.
    GTM_TIM_ECNT_OVF_BEHAVIOR_SIGNALLED_ON_WIDTH_FULL = 1, ///< Overflow signalled on ECNT full bit width.
} gtm_tim_ecnt_ovf_behavior_t;

/** GTM TIM TBU_TS0 bits select for GPR0/GPR1 */
typedef enum e_gtm_tim_gpr_select                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR_SELECT_TBU_TS0_0_23 = 0,                   ///< Use TBU_TS0(23 to 0) to store in GPR0/GPR1.
    GTM_TIM_GPR_SELECT_TBU_TS0_3_26 = 1,                   ///< Use TBU_TS0(26 to 3) to store in GPR0/GPR1.
} gtm_tim_gpr_select_t;

/** GTM TIM TSSM_EXT_CAPTURE source */
typedef enum e_gtm_tim_tssm_extcap_source                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TSSM_EXTCAP_SOURCE_EXT_CAPTURE   = 0,          ///< Source selection by TIM[i]_CH[x]_ECTRL.EXT_CAP_SRC is in use.
    GTM_TIM_TSSM_EXTCAP_SOURCE_TDU_WORD_EVT  = 1,          ///< TDU_WORD_EVT signal will be used as source.
    GTM_TIM_TSSM_EXTCAP_SOURCE_TDU_FRAME_EVT = 2,          ///< TDU_FRAME_EVT signal will be used as source.
} gtm_tim_tssm_extcap_source_t;

/** GTM TIM CNTS shift clock */
typedef enum e_gtm_tim_cnts_shift_clk                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_CNTS_SHIFTCLK_USED_CLK_RES           = 0,      ///< 0b00: Use USED_CLK_RES.
    GTM_TIM_CNTS_SHIFTCLK_TDU_WORD_EVT           = 1,      ///< 0b01: Use TDU_WORD_EVT.
    GTM_TIM_CNTS_SHIFTCLK_TDU_WORD_EVT_GATED     = 2,      ///< 0b10: USED_CLK_RES gated with TDU_WORD_EVT.
    GTM_TIM_CNTS_SHIFTCLK_TDU_WORD_EVT_INV_GATED = 3,      ///< 0b11: USED_CLK_RES gated with inverted TDU_WORD_EVT.
} gtm_tim_cnts_shift_clk_t;

/** TSSM: CNTS_SEL, source of the latched / registered TSSM_OUT */
typedef enum e_gtm_tim_cnts_select                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TSSM_OUT_F_OUT  = 0,                           ///< TSSM_OUT F_OUT.
    GTM_TIM_TSSM_OUT_TIM_IN = 1,                           ///< TSSM_OUT TIM_IN.
} gtm_tim_cnts_select_t;

/** GTM TIM shift direction */
typedef enum e_gtm_tim_shift_direction                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_SHIFT_DIRECTION_LEFT  = 0,                     ///< Shift left.
    GTM_TIM_SHIFT_DIRECTION_RIGHT = 1,                     ///< Shift right.
} gtm_tim_shift_direction_t;

/** GTM TIM TSSM_IN selection */
typedef enum e_gtm_tim_tssm_in_sel                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TSSM_IN_USE_F_OUT      = 0,                    ///< TSSM_IN select F_OUT.
    GTM_TIM_TSSM_IN_USE_ECNT_RESET = 1,                    ///< TSSM_IN select ECNT_RESET defined polarity.
} gtm_tim_tssm_in_sel_t;

/** GTM TIM TSSM_OUT selection */
typedef enum e_gtm_tim_tssm_out_sel                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_TSSM_OUT_USE_CONSTANT_0        = 0,            ///< TSSM_OUT use constant 0.
    GTM_TIM_TSSM_OUT_USE_SHIFT_OUTPUT      = 1,            ///< TSSM_OUT use shift output.
    GTM_TIM_TSSM_OUT_USE_LATCHED_OUTPUT    = 2,            ///< TSSM_OUT use latched.
    GTM_TIM_TSSM_OUT_USE_REGISTERED_OUTPUT = 3,            ///< TSSM_OUT use registered.
} gtm_tim_tssm_out_sel_t;

/** GTM TIM GPR0 a shadow register */
typedef enum e_gtm_tim_gpr0_shadow                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR0_SHADOW_DISABLED = 0,                      ///< TSSM GPR0 not as a shadow register.
    GTM_TIM_GPR0_SHADOW_ENABLED  = 1,                      ///< TSSM GPR0 as a shadow register.
} gtm_tim_gpr0_shadow_t;

/** GTM TIM External Capture Function */
typedef enum e_gtm_tim_extcap_en                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_EXTCAP_EN_DISABLED = 0,                        ///< External Capture disable.
    GTM_TIM_EXTCAP_EN_ENABLED  = 1,                        ///< External Capture enable.
} gtm_tim_extcap_en_t;

/** Defines whether this TIM instance uses the shared MAP resource. */
typedef enum e_gtm_tim_map_usage                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_MAP_USAGE_NOT_USED = 0,                        ///< This TIM instance does not use MAP.
    GTM_TIM_MAP_USAGE_USED     = 1,                        ///< This TIM instance uses the shared MAP resource.
} gtm_tim_map_usage_t;

/** GTM status (override of the common timer_status_t)
 *  @note The *_irq_pending fields show the current state of TIM_CH_IRQ_NOTIFY. The ISR clears a flag whose interrupt
 *        is enabled. A flag whose interrupt is disabled is not cleared by the driver. Use the sample and counters in
 *        gtm_tim_info_t (R_GTM_TIM_CommonInfoGet) to observe the events handled by the ISR.
 */
typedef struct st_gtm_tim_status                           /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory D-4.8 */
{
    bool glitch_irq_pending;                               ///< Set when the GLITCHDET flag of the channel is set
    bool todet_irq_pending;                                ///< Set when the TODET flag of the channel is set
    bool newval_irq_pending;                               ///< Set when the NEWVAL flag of the channel is set
    bool gprofl_irq_pending;                               ///< Set when the GPROFL flag of the channel is set
    bool cntofl_irq_pending;                               ///< Set when the CNTOFL flag of the channel is set
    bool ecntofl_irq_pending;                              ///< Set when the ECNTOFL flag of the channel is set
} gtm_tim_status_t;

/** Data type of the GPR0 or GPR1 data of a sample. It is decoded from TIM_MODE, EGPRx_SEL, GPRx_SEL and, for GPR0 in TSSM, CNTS[22]. */
typedef enum e_gtm_tim_gpr_data_type                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_GPR_DATA_TYPE_TBU_TS0       = 0,               ///< TBU time stamp TS0 (24 bits).
    GTM_TIM_GPR_DATA_TYPE_TBU_TS1       = 1,               ///< TBU time stamp TS1 (24 bits).
    GTM_TIM_GPR_DATA_TYPE_TBU_TS2       = 2,               ///< TBU time stamp TS2 (24 bits).
    GTM_TIM_GPR_DATA_TYPE_CNTS          = 3,               ///< TIM[i]_CH[x]_CNTS value latched at the capture (GPR0 only).
    GTM_TIM_GPR_DATA_TYPE_CNT           = 4,               ///< TIM[i]_CH[x]_CNT value latched at the capture (GPR1 only).
    GTM_TIM_GPR_DATA_TYPE_ECNT          = 5,               ///< TIM[i]_CH[x]_ECNT value (edge counter).
    GTM_TIM_GPR_DATA_TYPE_INP_VAL       = 6,               ///< TIM[i]_INP_VAL: input signal states.
    GTM_TIM_GPR_DATA_TYPE_TIM_INPUTS    = 7,               ///< TGPS, channel 0, GPR0: F_OUT of the 8 channels in bits [7:0].
    GTM_TIM_GPR_DATA_TYPE_PARALLEL_DATA = 8,               ///< TBCM, GPR1: signal levels of the 8 channels in bits [7:0] (GPR1_SEL is ignored).
    GTM_TIM_GPR_DATA_TYPE_SHADOW        = 9,               ///< TSSM, GPR0 with CNTS[22] = 1: shadow register of CNT, no capture data.
    GTM_TIM_GPR_DATA_TYPE_PROHIBITED    = 10,              ///< EGPRx_SEL = 1 with GPRx_SEL = 2 or 3: prohibited setting.
} gtm_tim_gpr_data_type_t;

/** GTM info (override of the common timer_info_t), returned by R_GTM_TIM_CommonInfoGet.
 *  - Input state fields (ext_cap_src, tim_in_val, fin_val, fout_val) show the state when the function is called.
 *  - Event counters (*_count) count the events handled by the ISR. An event whose interrupt is disabled is not
 *    counted. The counters stop at the maximum value.
 *  - All other fields hold the last sample stored by the ISR. They are updated only when the NEWVAL interrupt is
 *    enabled. Calls of the function (also from the callback) do not change them.
 *  - Full CNT count of the last sample = cnt_overflows * 2^24 + counter_value.
 *  - lost_samples is computed from the ECNT that the hardware latches in GPR0[31:24] at each capture (not from
 *    TIM[i]_CH[x]_ECNT), so a late ISR does not change it. It is valid only in TPWM, TPIM, TIEM and TIPM without
 *    external capture (TIPM: CNTS below 127, or below 255 when both edges are counted) and in TBCM, and never for
 *    the first sample after Open, Start or Reset.
 *  - ecounter_value is the TIM[i]_CH[x]_ECNT value read by the ISR. It can be newer than the latched ECNT.
 *  - pulse_width and period always hold the raw 24-bit GPR0 and GPR1 data. GPR0 and GPR1 are general purpose registers.
 *    What they hold depends on channel_mode, EGPRx_SEL, GPRx_SEL (and CNTS[22] in TSSM) and on ext_cap_enabled.
 *    gpr0_data_type and gpr1_data_type give this data type, so the application does not have to decode the registers.
 *    pulse_width is a pulse width and period is a period only if channel_mode is GTM_TIM_PWM_MEASUREMENT_MODE,
 *    ext_cap_enabled is false, gpr0_data_type is GTM_TIM_GPR_DATA_TYPE_CNTS and gpr1_data_type is GTM_TIM_GPR_DATA_TYPE_CNT.
 *  - The driver only reads GPR0 and GPR1. In TGPS and TSSM, GPR1 (and GPR0 when CNTS[22] = 1 in TSSM) is also a
 *    shadow register that the application can write. The driver never writes it.
 */
typedef struct st_gtm_tim_info                             /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory D-4.8 */
{
    uint64_t              capture;                         ///< Capture data passed to the INPUT_CAPTURE callback
    gtm_tim_ext_cap_src_t ext_cap_src;                     ///< External capture source selection (current state)
    uint32_t              tim_in_val;                      ///< Value after input synchronization stage (current state)
    uint32_t              fin_val;                         ///< Value after input source selection, F_IN (current state)
    uint32_t              fout_val;                        ///< Value after filtering, F_OUT (current state)
    uint32_t              pulse_width;                     ///< GPR0 [23:0] of the last sample
    uint32_t              period;                          ///< GPR1 [23:0] of the last sample
    uint32_t              counter_value;                   ///< CNT read with the last sample
    uint32_t              counters_value;                  ///< CNTS [23:0] of the last sample
    uint32_t              ecounter_value;                  ///< TIM[i]_CH[x]_ECNT read in the ISR (not the GPR0 ECNT)
    uint32_t              sample_number;                   ///< Number of the last sample (wraps at 2^32)
    uint32_t              trigger_irqs;                    ///< IRQ flags handled together with the last sample
    uint32_t              cnt_overflows;                   ///< CNTOFL events counted before the last sample
    uint32_t              cntofl_count;                    ///< Total CNTOFL events since Open
    uint32_t              ecntofl_count;                   ///< Total ECNTOFL events since Open
    uint32_t              gprofl_count;                    ///< Total GPROFL events since Open
    uint32_t              todet_count;                     ///< Total TODET events since Open
    uint32_t              glitch_count;                    ///< Total GLITCHDET events since Open
    uint32_t              lost_samples;                    ///< Samples lost before the last sample (from ECNT)
    bool newval_valid;                                     ///< Set when the last sample is read for the first time
    bool cnt_overflow_uncertain;                           ///< CNTOFL came with NEWVAL: cnt_overflows may be 1 too low
    bool prev_sample_lost;                                 ///< Previous sample was overwritten before read (GPROFL)
    bool gpr_match;                                        ///< ECNT[7:1] of GPR0 and GPR1 are equal (same sample)
    bool lost_samples_valid;                               ///< lost_samples is valid for the last sample
    gtm_tim_channel_mode_t  channel_mode;                  ///< TIM_MODE of the channel (current state)
    gtm_tim_gpr_data_type_t gpr0_data_type;                ///< Data type of GPR0 (from TIM_MODE, EGPR0_SEL, GPR0_SEL, CNTS[22])
    gtm_tim_gpr_data_type_t gpr1_data_type;                ///< Data type of GPR1 (from TIM_MODE, EGPR1_SEL, GPR1_SEL)
    bool ext_cap_enabled;                                  ///< EXT_CAP_EN = 1: GPR0 and GPR1 are captured by the external event
} gtm_tim_info_t;

typedef struct st_gtm_tim_extcap_cfg                       /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_extcap_en_t          extcap_en;                ///< External capture function enable/disable
    gtm_tim_ext_cap_src_t        gtm_tim_ext_cap_src;      ///< External capture source selection
    gtm_tim_tssm_extcap_source_t tssm_extcap_source;       ///< TSSM EXT_CAPTURE source selection
} gtm_tim_extcap_cfg_t;

typedef struct st_gtm_tim_inputsrc_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_lut_mode_t              lut_mode;              ///< Use LUT or not.
    gtm_tim_channel_input_control_t channel_input_control; ///< Channel input control.
    gtm_tim_aux_in_source_t         aux_in_source;         ///< AUX_IN source selection.
    gtm_tim_lut_in0_source_t        lut_in0_source;        ///< LUT_IN0 input source.
    gtm_tim_input_source_chx_t      input_source_chx;      ///< Select input data source for TIM channel.
    uint32_t lookup_value;                                 ///< LUT value, written to TDUC.TO_CNT2 with LUT.
} gtm_tim_inputsrc_cfg_t;

typedef struct st_gtm_tim_filter_rising_edge_cfg           /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_filter_mode_rising_t filter_mode;              ///< Filter Rising Mode.
    uint32_t filter_counts;                                ///< FLT_RE: delay = (value + 1) x FLT clock.
} gtm_tim_filter_rising_edge_cfg_t;

typedef struct st_gtm_tim_filter_falling_edge_cfg          /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_filter_mode_falling_t filter_mode;             ///< Filter Falling Mode.
    uint32_t filter_counts;                                ///< FLT_FE: delay = (value + 1) x FLT clock.
} gtm_tim_filter_falling_edge_cfg_t;

typedef struct st_gtm_tim_filter_cfg                       /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_filter_state_t            filter_enable;       ///< TIM Enable Filter Mode.
    gtm_tim_filter_counter_freq_t     counter_freq;        ///< Filter counter Frequency Selection.
    gtm_tim_filter_rising_edge_cfg_t  rising;
    gtm_tim_filter_falling_edge_cfg_t falling;
} gtm_tim_filter_cfg_t;

typedef struct st_gtm_tim_tdu_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_tdu_enable_t             tdu_enable;             ///< State TDU
    gtm_tim_tdu_tcs_t                tcs;                    ///< Timeout clock selection.
    gtm_tim_tdu_tcs_use_sample_evt_t use_sample_as_clk;      ///< Use TDU_SAMPLE_EVT as Timeout Clock.
    gtm_tim_tdu_same_cnt_clk_t       same_cnt_clk;           ///< Define clocking of TO_CNT, TO_CNT1.
    gtm_tim_slicing_without_lut_t    slicing_without_lut;    ///< TIM Slicing without LUT.
    gtm_tim_tdu_timeout_ctrl_t       toctrl;                 ///< Timeout control.
    gtm_tim_tdu_use_prev_in_t        use_prev_in;            ///< Select input data source for TDU.
    gtm_tim_tdu_todet_irq_src_t      todet_irq_src;          ///< Selection of source for TIM_TODET_IRQ.
    gtm_tim_slicing_with_lut_t       slicing_with_lut;       ///< TIM Slicing with LUT.

    gtm_tim_tdu_start_t start_sel;                           ///< Defines condition which will start the TDU unit.

    gtm_tim_tdu_stop_sl01_t stop_sl01;                       ///< Defines condition which will stop the TDU unit.
    gtm_tim_tdu_stop_sl23_t stop_sl23;                       ///< Defines condition which will stop the TDU unit.

    gtm_tim_tdu_resync_sl0_t resync_sl0;                     ///< Defines condition which will resynchronize the TDU unit.
    gtm_tim_tdu_resync_sl1_t resync_sl1;                     ///< Defines condition which will resynchronize the TDU unit.
    gtm_tim_tdu_resync_sl2_t resync_sl2;                     ///< Defines condition which will resynchronize the TDU unit.
    gtm_tim_tdu_resync_sl3_t resync_sl3;                     ///< Defines condition which will resynchronize the TDU unit.

    uint32_t slice0_compare_value;                           ///< Time out compare value slice0 for channel y
    uint32_t slice1_compare_value;                           ///< Time out compare value slice1 for channel y
    uint32_t slice2_compare_value;                           ///< Time out compare value slice2 for channel y
} gtm_tim_tdu_cfg_t;

typedef struct st_gtm_tim_chx_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_signal_level_control_t signal_level_control;     ///< Signal level control
    gtm_tim_start_measurement_t    start_measurement;        ///< Start the measurement immediately
    gtm_tim_swap_point_t           swap_point;               ///< Swap point in time of capturing TIM_CH_CNTS and TIM_CH_GPR1
    gtm_tim_ccm_clk_res_t          ccm_clk_res;              ///< CMU clock source select for TIM_CHx
    gtm_tim_ignore_signal_level_t  ignore_signal_level;      ///< Ignore signal level
    gtm_tim_ecnt_reset_mode0_t     ecnt_reset_mode0;         ///< Enables resetting of counter in certain modes
    gtm_tim_ecnt_reset_mode5_t     ecnt_reset_mode5;         ///< Enables resetting of counter in certain modes
    gtm_tim_ecnt_reset_mode6_t     ecnt_reset_mode6;         ///< Enables resetting of counter in certain modes
    gtm_tim_cnts_source_t          cnts_source;              ///< Selection for TIM_CH_CNTS register
    gtm_tim_extension_gpr0_t       extension_gpr0;           ///< Extension GRP0
    gtm_tim_extension_gpr1_t       extension_gpr1;           ///< Extension GRP1

    gtm_tim_gpr0_source_t    gpr0;                           ///< Selection for TIM_CH_GPR0 register
    gtm_tim_gpr0_extension_t gpr0_extension;                 ///< Selection for TIM_CH_GPR0 register with Extension

    gtm_tim_gpr1_source_t    gpr1;                           ///< Selection for TIM_CH_GPR1 register
    gtm_tim_gpr1_extension_t gpr1_extension;                 ///< Selection for TIM_CH_GPR1 register with Extension

    gtm_tim_eclk_sel_t          eclk_sel;                    ///< Input using TDU_SAMPLE_EVT or CMU_CLK_RES
    gtm_tim_one_shot_mode_t     one_shot_mode;               ///< One Shot Mode
    gtm_tim_ecnt_ovf_behavior_t ecnt_ovf_behavior;           ///< ECNT overflow behavior
    gtm_tim_gpr_select_t        gpr_select;                  ///< TBU_TS0 bits select for GPR0/GPR1
    gtm_tim_cnts_shift_clk_t    cnts_shift_clk;              ///< CNTS shift clock
    gtm_tim_cnts_select_t       cnts_select;                 ///< TSSM_OUT selection
    gtm_tim_shift_direction_t   shift_direction;             ///< shift direction
    gtm_tim_tssm_in_sel_t       tssm_in_sel;                 ///< TSSM_IN selection
    gtm_tim_tssm_out_sel_t      tssm_out_sel;                ///< TSSM_OUT selection
    gtm_tim_gpr0_shadow_t       gpr0_shadow;                 ///< GPR0 a shadow register

    uint32_t cnts_value;                                     ///< CNTS: TIPM edges-1, TGPS clocks-1, TBCM edge select
    uint32_t cnts_value_tssm;                                ///< TSSM: CNTS[7:0], shift clocks before capture
} gtm_tim_chx_cfg_t;

typedef struct st_gtm_map_cfg                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_map_usage_t          map_usage;                  ///< Shared MAP resource usage.
    gtm_map_trigger_output_sel_t trigger_output_sel;         ///< TRIGGER signal output select
    gtm_map_state_output_sel_t   state_output_sel;           ///< STATE signal output select
    gtm_map_data6_input_sel_t    data6_input_sel;            ///< TIM_MAP_DATA6 input level (MAP_CTRL.LSEL)

    gtm_map_tspp0_mode_t             tspp0_mode;             ///< Enable of TSPP0 subunit
    gtm_map_tspp0_dir_level_def_t    tspp0_dir_level_def;    ///< DIR level definition bit
    gtm_map_tspp0_input0_line_ctrl_t tspp0_input0_line_ctrl; ///< Disable of TSPP0 TIM_MAP_DATA0 input line
    gtm_map_tspp0_input1_line_ctrl_t tspp0_input1_line_ctrl; ///< Disable of TSPP0 TIM_MAP_DATA1 input line
    gtm_map_tspp0_input2_line_ctrl_t tspp0_input2_line_ctrl; ///< Disable of TSPP0 TIM_MAP_DATA2 input line

    gtm_map_tspp1_mode_t             tspp1_mode;             ///< Enable of TSPP1 subunit
    gtm_map_tspp1_dir_level_def_t    tspp1_dir_level_def;    ///< DIR level definition bit
    gtm_map_tspp1_input0_line_ctrl_t tspp1_input0_line_ctrl; ///< Disable of TSPP1 TIM_MAP_DATA0 input line
    gtm_map_tspp1_input1_line_ctrl_t tspp1_input1_line_ctrl; ///< Disable of TSPP1 TIM_MAP_DATA1 input line
    gtm_map_tspp1_input2_line_ctrl_t tspp1_input2_line_ctrl; ///< Disable of TSPP1 TIM_MAP_DATA2 input line
} gtm_map_cfg_t;

typedef struct st_gtm_tim_interrupt_en                       /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_newval_irq_enable_t    newval_irq_enable;        ///< TIM_NEWVAL_IRQ interrupt enable
    gtm_tim_ecntofl_irq_enable_t   ecntofl_irq_enable;       ///< TIM_ECNTOFL_IRQ interrupt enable
    gtm_tim_cntofl_irq_enable_t    cntofl_irq_enable;        ///< TIM_CNTOFL_IRQ interrupt enable
    gtm_tim_gprofl_irq_enable_t    gprofl_irq_enable;        ///< TIM_GPROFL_IRQ interrupt enable
    gtm_tim_todet_irq_enable_t     todet_irq_enable;         ///< TIM_TODET_IRQ interrupt enable
    gtm_tim_glitchdet_irq_enable_t glitchdet_irq_enable;     ///< TIM_GLITCHDET_IRQ interrupt enable
} gtm_tim_interrupt_en_t;

typedef struct st_gtm_tim_error_interrupt_en                 /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tim_newval_eirq_enable_t    newval_eirq_enable;      ///< TIM_NEWVAL_IRQ error interrupt enable
    gtm_tim_ecntofl_eirq_enable_t   ecntofl_eirq_enable;     ///< TIM_ECNTOFL_IRQ error interrupt enable
    gtm_tim_cntofl_eirq_enable_t    cntofl_eirq_enable;      ///< TIM_CNTOFL_IRQ error interrupt enable
    gtm_tim_gprofl_eirq_enable_t    gprofl_eirq_enable;      ///< TIM_GPROFL_IRQ error interrupt enable
    gtm_tim_todet_eirq_enable_t     todet_eirq_enable;       ///< TIM_TODET_IRQ error interrupt enable
    gtm_tim_glitchdet_eirq_enable_t glitchdet_eirq_enable;   ///< TIM_GLITCHDET_IRQ error interrupt enable
} gtm_tim_error_interrupt_en_t;

/** Last measured sample. Stored by the driver before NEWVAL is cleared. */
typedef struct st_gtm_tim_sample                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint64_t callback_capture;                               ///< Capture data passed to the INPUT_CAPTURE callback
    uint32_t gpr0_value;                                     ///< GPR0 data (bits 23:0)
    uint32_t gpr1_value;                                     ///< GPR1 data (bits 23:0)
    uint32_t cnts_value;                                     ///< CNTS data (bits 23:0)
    uint32_t cnt_value;                                      ///< CNT value read together with the sample
    uint32_t ecnt_value;                                     ///< TIM[i]_CH[x]_ECNT read in the ISR (not the GPR0 ECNT)
    uint32_t trigger_irqs;                                   ///< IRQ flags handled together with the sample
    uint32_t sample_number;                                  ///< Increments by 1 for each new sample
    uint32_t cnt_overflows;                                  ///< CNT overflows counted before this sample
    uint32_t lost_samples;                                   ///< Samples lost before this sample (0 when not valid)
    bool     is_new;                                         ///< Set when the sample has not been read yet
    bool     prev_sample_lost;                               ///< Previous sample was overwritten before read
    bool     gpr_match;                                      ///< ECNT[7:1] of GPR0 and GPR1 are equal
    bool     cnt_overflow_uncertain;                         ///< cnt_overflows may be 1 too low
    bool     lost_samples_valid;                             ///< lost_samples could be computed for this sample
} gtm_tim_sample_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_tim_instance_ctrl                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                                ///< Whether or not channel is open
    bool                map_acquired;                        ///< True when this instance owns one MAP reference.
    const timer_cfg_t * p_cfg;                               ///< Pointer to initial configurations

    R_GTM0_TIM_Type                 * p_tim_reg;             ///< Base register for TIM module
    volatile R_GTM0_TIM_CLS_Type    * p_tim_unit_cls;        ///< Cached pointer to TIM CLS register block for the configured unit.
    volatile R_GTM0_TIM_CLS_CH_Type * p_tim_channel_cls;     ///< Cached pointer to mapped TIM channel register block for the configured channel.

    R_GTM0_MAP_Type * p_map_reg;                             ///< Base register for MAP module
    R_GTM0_CCM_Type * p_ccm_reg;                             ///< Base register for CCM module

    void (* p_callback)(timer_callback_args_t * p_arg);      ///< Pointer to callback
    timer_callback_args_t * p_callback_memory;               ///< Pointer to pre allocated callback argument
    void const            * p_context;                       ///< Pointer to context to be passed into callback function

    /* Last sample and event counters. Updated by the ISR. */
    volatile gtm_tim_sample_t last_sample;                   ///< Last measured sample
    volatile uint32_t         pending_cnt_overflows;         ///< CNT overflows not yet added to a sample
    volatile uint32_t         cntofl_count;                  ///< Total CNTOFL events since Open
    volatile uint32_t         ecntofl_count;                 ///< Total ECNTOFL events since Open
    volatile uint32_t         gprofl_count;                  ///< Total GPROFL events since Open
    volatile uint32_t         todet_count;                   ///< Total TODET events since Open
    volatile uint32_t         glitch_count;                  ///< Total GLITCHDET events since Open

    /* lost_samples check. ecnt_step, ecnt_shift and ecnt_mask are set by Open. ecnt_ref is updated by the ISR. */
    uint32_t          ecnt_step;                             ///< ECNT steps per sample, 0: lost_samples unsupported
    uint32_t          ecnt_shift;                            ///< 1: ECNT[7:1] is compared, 0: ECNT[7:0] is compared
    uint32_t          ecnt_mask;                             ///< Wrap mask of the compared ECNT field
    volatile uint32_t ecnt_ref;                              ///< Latched GPR0 ECNT[7:0] of the previous sample
    volatile bool     ecnt_ref_valid;                        ///< ecnt_ref is valid (cleared by Open, Start and Reset)
} gtm_tim_instance_ctrl_t;

/** Optional TIM extension data structure.*/
typedef struct st_gtm_tim_extended_cfg                       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                      gtm_tim_unit;               ///< GTM TIM unit
    gtm_tim_channel_mode_t       channel_mode;               ///< TIM channel mode
    gtm_tim_inputsrc_cfg_t       gtm_tim_inputsrc_cfg;       ///< TIM input source configuration
    gtm_tim_extcap_cfg_t         gtm_tim_extcap_cfg;         ///< TIM external capture configuration
    gtm_tim_filter_cfg_t         gtm_tim_filter_cfg;         ///< TIM filter configuration
    gtm_tim_tdu_cfg_t            gtm_tim_tdu_cfg;            ///< TIM TDU configuration
    gtm_tim_chx_cfg_t            gtm_tim_chx_cfg;            ///< TIM channel x configuration
    gtm_tim_aru_en_t             aru_en;                     ///< ARU enable/disable
    gtm_map_cfg_t                gtm_map_cfg;                ///< GTM MAP configuration
    gtm_tim_intr_type_t          gtm_tim_intr_type;          ///< Interrupt type
    gtm_tim_interrupt_en_t       gtm_tim_interrupt_en;       ///< TIM interrupt enable configuration
    gtm_tim_error_interrupt_en_t gtm_tim_error_interrupt_en; ///< TIM error interrupt enable configuration
} gtm_tim_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_tim_isr_context[GTM_TIM_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_tim;

/** @endcond */

fsp_err_t R_GTM_TIM_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIM_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_TIM_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_TIM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_TIM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_TIM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_TIM_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                void (                      * p_callback)(timer_callback_args_t * const p_args),
                                void * const                  p_context,
                                timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_TIM_Clear(timer_ctrl_t * const p_ctrl, gtm_tim_intr_src_t intr_source);
fsp_err_t R_GTM_TIM_GeneratePseudoIntr(timer_ctrl_t * const p_ctrl, gtm_tim_intr_src_t intr_source);
fsp_err_t R_GTM_TIM_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                    uint32_t const              compare_match_value,
                                    timer_compare_match_t const match_channel);

fsp_err_t R_GTM_TIM_CommonInfoGet(timer_ctrl_t * const p_ctrl, gtm_tim_info_t * const p_info);
fsp_err_t R_GTM_TIM_CommonStatusGet(timer_ctrl_t * const p_ctrl, gtm_tim_status_t * const p_status);

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_TIM)
 **********************************************************************************************************************/

/** Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_TIM_H */
