/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_GTM_DTM_H
#define R_GTM_DTM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_gtm_dtm_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "DTM" in ASCII. Used to determine if the control block is open. */
#define GTM_DTM_OPEN                            (0x0044544DU)
#define GTM_DTM_CLEAR                           (0U)

/* Releases the shut-off (Resets signal SHUTOFF_SYNC_[x]). */
#define GTM_DTM_SHUT_OFF_RESET                  (1U)

/* Typical bit range. */
#define GTM_DTM_BIT_RANGE_1                     ((uint32_t) 1U)
#define GTM_DTM_BIT_RANGE_2                     ((uint32_t) 2U)
#define GTM_DTM_BIT_RANGE_3                     ((uint32_t) 3U) /* PRQA S 1534 # Advisory R-2.5 */

/* Typical value. */
#define GTM_DTM_ZERO                            ((uint32_t) 0U)
#define GTM_DTM_ONE                             ((uint32_t) 1U)

/* DTM channel. */
#define GTM_DTM_CHANNEL_0                       (0U)      /* DTM Channel 0. */
#define GTM_DTM_CHANNEL_1                       (1U)      /* DTM Channel 1. */
#define GTM_DTM_CHANNEL_2                       (2U)      /* DTM Channel 2. */ /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_DTM_CHANNEL_3                       (3U)      /* DTM Channel 3. */

#define GTM_DTM_HRES_MICROSTEP_MASK             (0x1FU)
#define GTM_DTM_HRES_SYS_STEPS_MASK             (0xFFU)   /* 8-bit field: [12:5] for Rise or [28:21] for Fall */

/* DTM maximum of dead time values. */
#define GTM_DTM_MAXIMUM_DEAD_TIME_VALUE         (0x1FFFU) /* Bit field RELRISE_SR / RELFALL_SR has 13-bit data. */                              /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_DTM_HRES_MAXIMUM_DEAD_TIME_VALUE    (0xFFU)   /* In HRES mode, only the 8-bit sys_steps field is kept (see GTM_DTM_HRES_SYS_STEPS_MASK). */ /* PRQA S 1534 # Advisory R-2.5 */

/* Registers bit offset. */
#define DTM_CH_CTRL1_BITS_PER_CHANNEL           (8U)      /* Number of bits allocated per DTM channel in CH_CTRL1 register. */
#define DTM_CH_CTRL1_O1SEL_OFFSET               (0U)      /* Bit offset for O1SEL_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL1_SWAP_OFFSET                (3U)      /* Bit offset for SWAP_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL1_O1F_OFFSET                 (4U)      /* Bit offset for O1F_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL1_SH_EN_OFFSET               (2U)      /* Bit offset for SH_EN_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL1_I1SEL_OFFSET               (1U)      /* Bit offset for I1SEL_[x] within each channel's 8-bit block. */

#define DTM_CH_CTRL2_BITS_PER_CHANNEL           (8U)      /* Number of bits allocated per DTM channel in CH_CTRL2 register. */
#define DTM_CH_CTRL2_DT0_OFFSET                 (3U)      /* Bit offset for DT0_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_DT1_OFFSET                 (7U)      /* Bit offset for DT1_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_POL0_OFFSET                (0U)      /* Bit offset for POL0_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_POL1_OFFSET                (4U)      /* Bit offset for POL1_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_OC0_OFFSET                 (1U)      /* Bit offset for OC0_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_OC1_OFFSET                 (5U)      /* Bit offset for OC1_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SL0_OFFSET                 (2U)      /* Bit offset for SL0_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SL1_OFFSET                 (6U)      /* Bit offset for SL1_[x] within each channel's 8-bit block. */

#define DTM_CH_CTRL2_SR_BITS_PER_CHANNEL        (8U)      /* Number of bits allocated per DTM channel in CH_CTRL2_SR register. */
#define DTM_CH_CTRL2_SR_DT0_OFFSET              (3U)      /* Bit offset for DT0_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_DT1_OFFSET              (7U)      /* Bit offset for DT1_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_POL0_OFFSET             (0U)      /* Bit offset for POL0_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_POL1_OFFSET             (4U)      /* Bit offset for POL1_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_OC0_OFFSET              (1U)      /* Bit offset for OC0_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_OC1_OFFSET              (5U)      /* Bit offset for OC1_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_SL0_OFFSET              (2U)      /* Bit offset for SL0_[x]_SR within each channel's 8-bit block. */
#define DTM_CH_CTRL2_SR_SL1_OFFSET              (6U)      /* Bit offset for SL1_[x]_SR within each channel's 8-bit block. */

#define DTM_CH_SR_BITS_PER_CHANNEL              (2U)      /* Number of bits allocated per DTM channel in CH_SR register. */
#define DTM_CH_SR_SL0_OFFSET                    (0U)      /* Bit offset for SL0_[x]_SR_SR within each channel's 2-bit block. */
#define DTM_CH_SR_SL1_OFFSET                    (1U)      /* Bit offset for SL1_[x]_SR_SR within each channel's 2-bit block. */

#define DTM_CH_CTRL3_BITS_PER_CHANNEL           (8U)      /* Number of bits allocated per DTM channel in CH_CTRL3 register. */
#define DTM_CH_CTRL3_CII_OFFSET                 (0U)      /* Bit offset for CII[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL3_CIS_OFFSET                 (1U)      /* Bit offset for CIS[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL3_TSEL0_OFFSET               (2U)      /* Bit offset for TSEL0_[x] within each channel's 8-bit block. */
#define DTM_CH_CTRL3_TSEL1_OFFSET               (3U)      /* Bit offset for TSEL1_[x] within each channel's 8-bit block. */

#define DTM_CTRL2_BITS_PER_CHANNEL              (8U)      /* Number of bits allocated per DTM channel in CTRL2 register. */            /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CTRL2_SHUTOFF_SEL_OFFSET            (0U)      /* Bit offset for SHUTOFF_SEL_[x] within each channel's 8-bit block. */      /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CTRL2_SHUTOFF_POL_OFFSET            (3U)      /* Bit offset for SHUTOFF_POL_[x] within each channel's 8-bit block. */      /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CTRL2_UPD_MODE_OFFSET               (4U)      /* Bit offset for UPD_MODE_[x] within each channel's 8-bit block. */         /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CTRL2_SHUT_OFF_RST_OFFSET           (6U)      /* Bit offset for SHUT_OFF_RST_[x] within each channel's 8-bit block. */     /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CTRL2_WR_EN_OFFSET                  (7U)      /* Bit offset for WR_EN_[x] within each channel's 8-bit block. */            /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CTRL2_WR_EN_ENABLE                  (1U)      /* Write enable bit fields is enabled. */                                    /* PRQA S 1534 # Advisory R-2.5 */

#define DTM_CH_DTV_SR_RELRISE_UPD_EN_DISABLE    (0U)      /* Update mechanism of RELRISE is disabled. */ /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CH_DTV_SR_RELRISE_UPD_EN_ENABLE     (1U)      /* Update mechanism of RELRISE is enabled. */  /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CH_DTV_SR_RELFALL_UPD_EN_DISABLE    (0U)      /* Update mechanism of RELFALL is disabled. */ /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CH_DTV_SR_RELFALL_UPD_EN_ENABLE     (1U)      /* Update mechanism of RELFALL is enabled. */  /* PRQA S 1534 # Advisory R-2.5 */

#define DTM_CH_CTRL1_XDT_EN_0_1_DISABLE         (0U)      /* Disable the cross dead time on channel 0 and 1. */ /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CH_CTRL1_XDT_EN_0_1_ENABLE          (1U)      /* Enable the cross dead time on channel 0 and 1. */  /* PRQA S 1534 # Advisory R-2.5 */

#define DTM_CH_CTRL1_XDT_EN_2_3_DISABLE         (0U)      /* Disable the cross dead time on channel 2 and 3. */ /* PRQA S 1534 # Advisory R-2.5 */
#define DTM_CH_CTRL1_XDT_EN_2_3_ENABLE          (1U)      /* Enable the cross dead time on channel 2 and 3. */  /* PRQA S 1534 # Advisory R-2.5 */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_DTM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Instance index of the Cluster Dead Time Module (CDTM). */
typedef enum e_gtm_cdtm_index                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CDTM_INDEX_0 = 0U,                                      ///< CDTM Index 0.
    GTM_CDTM_INDEX_1 = 1U,                                      ///< CDTM Index 1.
    GTM_CDTM_INDEX_2 = 2U,                                      ///< CDTM Index 2.
    GTM_CDTM_INDEX_3 = 3U,                                      ///< CDTM Index 3.
    GTM_CDTM_INDEX_4 = 4U,                                      ///< CDTM Index 4.
    GTM_CDTM_INDEX_5 = 5U,                                      ///< CDTM Index 5.
    GTM_CDTM_INDEX_6 = 6U                                       ///< CDTM Index 6.
} gtm_cdtm_index_t;

/** DTM unit. */
typedef enum e_gtm_dtm_unit                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_UNIT0 = 0U,                                         ///< DTM Unit 0.
    GTM_DTM_UNIT1 = 1U,                                         ///< DTM Unit 1.
    GTM_DTM_UNIT4 = 4U,                                         ///< DTM Unit 4.
    GTM_DTM_UNIT5 = 5U,                                         ///< DTM Unit 5.
    GTM_DTM_UNIT6 = 6U,                                         ///< DTM Unit 6.
    GTM_DTM_UNIT7 = 7U                                          ///< DTM Unit 7.
} gtm_dtm_unit_t;

/** DTM clock resolution selection (Bit field setting of CLK_SEL). */
typedef enum e_gtm_dtm_clock_source                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_CLOCK_SOURCE_CLS_CLK   = 0U,                        ///< CLS[i]_CLK resolution selected (cluster clock).
    GTM_DTM_CLOCK_SOURCE_CLK_RES_0 = 1U,                        ///< CCM[i]_CLK_RES[0] resolution in use, selected input CLK_RES[0].
    GTM_DTM_CLOCK_SOURCE_CLK_RES_1 = 2U,                        ///< CCM[i]_FXCLK_RES[0] (DTM is connected to TOM) or CCM[i]_CLK_RES[1] (DTM is connected to ATOM / TIO) resolution in use, selected input CLK_RES[1].
    GTM_DTM_CLOCK_SOURCE_CLK_RES_2 = 3U                         ///< CCM[i]_FXCLK_RES[1] (DTM is connected to TOM) or CCM[i]_CLK_RES[2] (DTM is connected to ATOM / TIO) resolution in use, selected input CLK_RES[2].
} gtm_dtm_clock_source_t;

/** Specifies the DTM update mode (Bit field setting of UPD_MODE). */
typedef enum e_gtm_dtm_update_mode                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_UPDATE_MODE_ASYNC_UPDATE      = 0U,                 ///< Asynchronous update - CDTM[i]_DTM[d]_CH_CTRL2_SR not used for update of CDTM[i]_DTM[d]_CH_CTRL2.
    GTM_DTM_UPDATE_MODE_SHUT_OFF_RST      = 1U,                 ///< Shut-off release by writing 1 to bit SHUT_OFF_RST (Using API Reset).
    GTM_DTM_UPDATE_MODE_DTM_SEL           = 2U,                 ///< Shut-off release by DTM signal edge (Defined by bit field DTM_SEL).
    GTM_DTM_UPDATE_MODE_PSU_SHUT_OFF      = 3U,                 ///< Shut-off release by shut-off signal PSU_SHUT_OFF (Defined by bits PSU_IN_SEL and IN_POL and DTM_SEL[2]).
    GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_0 = 4U,                 ///< Synchronous update triggered by IN_EDGE[0] (channel 0), CH_CTRL2 is updated from CH_CTRL2_SR.
    GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_1 = 5U,                 ///< Synchronous update triggered by IN_EDGE[1] (channel 1), CH_CTRL2 is updated from CH_CTRL2_SR.
    GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_2 = 6U,                 ///< Synchronous update triggered by IN_EDGE[2] (channel 2), CH_CTRL2 is updated from CH_CTRL2_SR.
    GTM_DTM_UPDATE_MODE_IN_EDGE_CHANNEL_3 = 7U                  ///< Synchronous update triggered by IN_EDGE[3] (channel 3), CH_CTRL2 is updated from CH_CTRL2_SR.
} gtm_dtm_update_mode_t;

/** Specifies the dead time path for DTM output (Bit field setting of DT0_[x] / DT1_[x], or their shadow registers). */
typedef enum e_gtm_dtm_dead_time_path                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_DEAD_TIME_PATH_DISABLE = 0U,                        ///< Direct path from DTM input to output (No dead time applied).
    GTM_DTM_DEAD_TIME_PATH_ENABLE  = 1U                         ///< Dead time path enabled (Apply configured dead time).
} gtm_dtm_dead_time_path_t;

/** Specifies the DTM polarity output (Bit field setting of POL0_[x] / POL1_[x], or their shadow registers). */
typedef enum e_gtm_dtm_polarity_output                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_POLARITY_OUTPUT_NOT_INVERTED = 0U,                  ///< Output signal not inverted.
    GTM_DTM_POLARITY_OUTPUT_INVERTED     = 1U                   ///< Output signal inverted.
} gtm_dtm_polarity_output_t;

/** Specifies the DTM output mode control (Bit field setting of OC0_[x] / OC1_[x], or their shadow registers). */
typedef enum e_gtm_dtm_output_mode_control                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_OUTPUT_MODE_CONTROL_FUNCTIONAL_OUTPUT = 0U,         ///< Functional output.
    GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT   = 1U          ///< Constant output defined by bit SL0 of CH_CTRL2 register.
} gtm_dtm_output_mode_control_t;

/** Specifies the DTM output level in constant output mode (Bit field setting of SL0_[x] / SL1_[x], or their shadow registers). */
typedef enum e_gtm_dtm_output_signal_level                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_OUTPUT_SIGNAL_LEVEL_0 = 0U,                         ///< Set signal level to 0.
    GTM_DTM_OUTPUT_SIGNAL_LEVEL_1 = 1U                          ///< Set signal level to 1.
} gtm_dtm_output_signal_level_t;

/** Specifies the Output 1 function selection for DTM channel (Bit field setting of O1F_[x]). */
typedef enum e_gtm_dtm_output_1_function                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_OUTPUT_1_FUNCTION_EDGE_TRIGG            = 0U,       ///< Selects EDGE_TRIGG[x] signal of the channel.
    GTM_DTM_OUTPUT_1_FUNCTION_CII_MUX_XOR_PSU_SHIFT = 1U,       ///< XOR of CII[x]_MUX and PSU_SHIFT signals.
    GTM_DTM_OUTPUT_1_FUNCTION_CII_MUX_AND_PSU_SHIFT = 2U,       ///< AND of CII[x]_MUX and PSU_SHIFT signals.
    GTM_DTM_OUTPUT_1_FUNCTION_DTM_IN_T              = 3U        ///< Selects DTM_IN_T signal of the instance.
} gtm_dtm_output_1_function_t;

/** Specifies the input signal of Input 1 (Bit field setting of I1SEL_[x]). */
typedef enum e_gtm_dtm_input_1_signal_select                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_INPUT_1_SIGNAL_SELECT_PSU_SHIFT = 0U,               ///< Select PSU_SHIFT signal.
    GTM_DTM_INPUT_1_SIGNAL_SELECT_COUT      = 1U                ///< Select DTM_COUT3_I (With I1SEL_0) or COUT (With I1SEL_1 ... I1SEL_3) signal.
} gtm_dtm_input_1_signal_select_t;

/** Specifies the output signal of Output 1 (Bit field setting of O1SEL_[x]). */
typedef enum e_gtm_dtm_output_1_signal_select                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_OUTPUT_1_SIGNAL_SELECT_INVERSE_DEAD_TIME = 0U,      ///< Inverse dead time signal selected.
    GTM_DTM_OUTPUT_1_SIGNAL_SELECT_SPECIAL_FUNCTION  = 1U       ///< Special function on Output 1 selected (Defined by bit O1F of CH_CTRL1 register).
} gtm_dtm_output_1_signal_select_t;

/** Specifies the swap output in the high-resolution PWM support (Bit field setting of SWAP_[x]). */
typedef enum e_gtm_dtm_swap_output                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SWAP_OUTPUT_DISABLE = 0U,                           ///< The outputs not swapped.
    GTM_DTM_SWAP_OUTPUT_ENABLE  = 1U                            ///< Swap outputs between DTM_OUT0[0] and DTM_OUT1[0] (Before final output).
} gtm_dtm_swap_output_t;

/** Specifies the enable / disable of the cross dead time for channels 0 and 1 (Bit field setting of XDT_EN_0_1) / channels 2 and 3 (Bit field setting of XDT_EN_2_3). */
typedef enum e_gtm_dtm_cross_dead_time_channels                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_CROSS_DEAD_TIME_CHANNELS_DISABLE = 0U,              ///< Disable the cross dead time for channels 0 and 1 / channels 2 and 3.
    GTM_DTM_CROSS_DEAD_TIME_CHANNELS_ENABLE  = 1U               ///< Enable the cross dead time for channels 0 and 1 / channels 2 and 3.
} gtm_dtm_cross_dead_time_channels_t;

/** Specifies the input selection combinational logic path (Bit field setting of TSEL1_[x]). */
typedef enum e_gtm_dtm_input_combinational                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_INPUT_COMBINATIONAL_DTM_INT1   = 0U,                ///< Use DTM_IN as input for combinational logic path.
    GTM_DTM_INPUT_COMBINATIONAL_DTM_INT1_T = 1U                 ///< Use DTM_IN_T as input for combinational logic path.
} gtm_dtm_input_combinational_t;

/** Specifies the input selection for dead time / edge trigger generation (Bit field setting of TSEL0_[x]). */
typedef enum e_gtm_dtm_input_dead_time                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_INPUT_DEAD_TIME_DTM_INT1   = 0U,                    ///< Use DTM_IN[x] as input for dead time / edge trigger generation.
    GTM_DTM_INPUT_DEAD_TIME_DTM_INT1_T = 1U                     ///< Use DTM_IN_T[x] as input for dead time / edge trigger generation.
} gtm_dtm_input_dead_time_t;

/** Specifies the combinational input select in a DTM channel (Bit field setting of CIS[x]). */
typedef enum e_gtm_dtm_combinational_input_select               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_COMBINATIONAL_INPUT_SELECT_DTM_IN_OR_DTM_IN_T = 0U, ///< Select the input DTM_IN[x] or DTM_IN_T[x] (Depending the setting of TSEL0_[x]).
    GTM_DTM_COMBINATIONAL_INPUT_SELECT_EDGE_TRIGG         = 1U  ///< Select internal signal EDGE_TRIGG_[x].
} gtm_dtm_combinational_input_select_t;

/** Specifies the combinational input invert in a DTM channel (Bit field setting of CII[x]). */
typedef enum e_gtm_dtm_combinational_input_invert               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_COMBINATIONAL_INPUT_INVERT_DISABLE = 0U,            ///< Do not invert input.
    GTM_DTM_COMBINATIONAL_INPUT_INVERT_ENABLE  = 1U             ///< Invert input.
} gtm_dtm_combinational_input_invert_t;

/** Specifies the enable / disable of shadow register update, which is applied to the shut-off feature (Bit field setting of SR_UPD_EN). */
typedef enum e_gtm_dtm_update_shadow_register                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHADOW_REGISTER_UPDATE_DISABLE = 0U,                ///< Disable the update of shadow register.
    GTM_DTM_SHADOW_REGISTER_UPDATE_ENABLE  = 1U                 ///< Enable the update of shadow register.
} gtm_dtm_update_shadow_register_t;

/* Note:
 *       The high-resolution PWM support for DTM modes:
 *           + Standard Dead Time.
 *           + Phase Shift Mode.
 *       Not support for DTM modes:
 *           + Cross Channel Dead Time.
 *           + Multiple Output Signal Combination.
 *           + Pulse Generation On Edge.
 */

/** Specifies the high-resolution PWM support (Bit field setting of HRES). */
typedef enum e_gtm_dtm_hres_mode                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_HRES_MODE_DISABLE = 0U,                                          ///< Disable the high-resolution PWM (HRES). HRES is not supported in Cross Channel Dead Time or Multi-output combination modes.
    GTM_DTM_HRES_MODE_ENABLE  = 1U                                           ///< Enable the high-resolution PWM (HRES). HRES is only supported in Standard Dead Time and Phase Shift modes.
} gtm_dtm_hres_mode_t;

/** Specifies the enable / disable of shift function in a DTM channel (Bit field setting of SH_EN_[x], not applied for DTM channel 0). */
typedef enum e_gtm_dtm_shift_channel                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHIFT_CHANNEL_DISABLE = 0U,                                      ///< Disable shift channel.
    GTM_DTM_SHIFT_CHANNEL_ENABLE  = 1U                                       ///< Enable shift channel.
} gtm_dtm_shift_channel_t;

/** Selects the trigger source for Phase Shift Unit (PSU) down counter reload in DTM channel(s) (Bit field setting of SHIFT_SEL). */
typedef enum e_gtm_dtm_psu_shift_sel                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_PSU_SHIFT_SEL_IN_EDGE_0 = 0U,                                    ///< Reload down counter on IN_EDGE[0] (DTM channel 0).
    GTM_DTM_PSU_SHIFT_SEL_IN_EDGE_1 = 1U,                                    ///< Reload down counter on IN_EDGE[1] (DTM channel 1).
    GTM_DTM_PSU_SHIFT_SEL_IN_EDGE_2 = 2U,                                    ///< Reload down counter on IN_EDGE[2] (DTM channel 2).
    GTM_DTM_PSU_SHIFT_SEL_NO_RELOAD = 3U                                     ///< No reload (blanking window feature deactivated).
} gtm_dtm_psu_shift_sel_t;

/** Specifies the input polarity for the Phase Shift Unit (PSU) (Bit field setting of IN_POL). */
typedef enum e_gtm_dtm_input_polarity                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_INPUT_POLARITY_NOT_INVERTED = 0U,                                ///< Input signal is not inverted.
    GTM_DTM_INPUT_POLARITY_INVERTED     = 1U                                 ///< Input signal is inverted.
} gtm_dtm_input_polarity_t;

/** Specifies the Phase Shift Unit (PSU) input source for DTM (Bit field setting of PSU_IN_SEL). */
typedef enum e_gtm_dtm_psu_input_source                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_PSU_INPUT_SOURCE_TIM_CH_IN0_IN1 = 0U,                            ///< TIM channel input (TIM_CH_IN0 or TIM_CH_IN1) as PSU shut-off source.
    GTM_DTM_PSU_INPUT_SOURCE_DTM_AUX_IN     = 1U                             ///< DTM_AUX_IN as PSU shut-off source.
} gtm_dtm_psu_input_source_t;

/** Specifies which TIM channel input (TIM_CH_IN0 or TIM_CH_IN1) is selected as the input source for the Phase Shift Unit (PSU) (Bit field setting of TIM_SEL). */
typedef enum e_gtm_dtm_psu_tim_input_select                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_PSU_TIM_INPUT_SELECT_CH_IN0 = 0U,                                ///< TIM_CH_IN0 selected.
    GTM_DTM_PSU_TIM_INPUT_SELECT_CH_IN1 = 1U                                 ///< TIM_CH_IN1 selected.
} gtm_dtm_psu_tim_input_select_t;

/** Specifies the enable / disable of individual shut-off feature (Bit field setting of CH_SHUTOFF_EN). */
typedef enum e_gtm_dtm_shutoff_individual                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHUTOFF_INDIVIDUAL_DISABLE = 0U,                                 ///< Disable individual shut-off feature.
    GTM_DTM_SHUTOFF_INDIVIDUAL_ENABLE  = 1U                                  ///< Enable the individual shut-off feature.
} gtm_dtm_shutoff_individual_t;

/** Specifies which trigger edge is used for DTM update or PSU shut-off reset signal (Bit field setting of DTM_SEL). */
typedef enum e_gtm_dtm_shutoff_trigger_edge                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHUTOFF_TRIGGER_EDGE_CURR_FALLING_EDGE = 0U,                     ///< Falling edge on DTM[d] channel 0 input (Apply for TIM_CH_IN0 / TIM_CH_IN1 / DTM_AUX_IN signal).
    GTM_DTM_SHUTOFF_TRIGGER_EDGE_CURR_RISING_EDGE  = 1U,                     ///< Rising edge on DTM[d] channel 0 input  (Apply for TIM_CH_IN0 / TIM_CH_IN1 / DTM_AUX_IN signal).
    GTM_DTM_SHUTOFF_TRIGGER_EDGE_PREV_FALLING_EDGE = 2U,                     ///< Falling edge on DTM[d-1] channel 0 input (Apply for DTM_PSU_IN signal).
    GTM_DTM_SHUTOFF_TRIGGER_EDGE_PREV_RISING_EDGE  = 3U                      ///< Rising edge on DTM[d-1] channel 0 input  (Apply for DTM_PSU_IN signal).
} gtm_dtm_shutoff_trigger_edge_t;

/** Specifies the shut-off trigger source for an individual DTM channel (Bit field setting of SHUTOFF_SEL_[x]). */
typedef enum e_gtm_dtm_shutoff_trigger_source                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_TIM_CH_IN0      = 0U,                     ///< TIM_CH_IN0 selected.
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_TIM_CH_IN1      = 1U,                     ///< TIM_CH_IN1 selected.
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_AUX_IN_PREV_CH0 = 2U,                     ///< DTM_AUX_IN[2] from the previous instance.
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_AUX_IN_PREV_CH1 = 3U,                     ///< DTM_AUX_IN[3] from the previous instance.
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_AUX_IN_CURR_CH0 = 4U,                     ///< DTM_AUX_IN[0] from the current instance.
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_AUX_IN_CURR_CH1 = 5U,                     ///< DTM_AUX_IN[1] from the current instance.
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_CONST_LOW       = 6U,                     ///< Constant logic '0' (Always off).
    GTM_DTM_SHUTOFF_TRIGGER_SOURCE_CONST_HIGH      = 7U                      ///< Constant logic '1' (Always on).
} gtm_dtm_shutoff_trigger_source_t;

/** Specifies the shut-off polarity output for an individual DTM channel (Bit field setting of SHUTOFF_POL_[x]). */
typedef enum e_gtm_dtm_shutoff_polarity                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHUTOFF_POLARITY_NOT_INVERTED = 0U,                              ///< Inverter disabled.
    GTM_DTM_SHUTOFF_POLARITY_INVERTED     = 1U                               ///< Inverter enabled.
} gtm_dtm_shutoff_polarity_t;

/** Specifies the update mode of the internal SHUTOFF_SYNC_[x] signal (Bit field setting of UPD_MODE_[x]). */
typedef enum e_gtm_dtm_shutoff_update_mode                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_SHUTOFF_UPDATE_MODE_ALWAYS_CLEAR = 0U,                           ///< SHUTOFF_SYNC_[x] is always cleared; cannot be set.
    GTM_DTM_SHUTOFF_UPDATE_MODE_SHUT_OFF_RST = 1U,                           ///< SHUTOFF_SYNC_[x] is set when PSU_SHUT_OFF[x] = 1; cleared depending on bit field SHUT_OFF_RST_[x].
    GTM_DTM_SHUTOFF_UPDATE_MODE_DTM_SEL      = 2U,                           ///< SHUTOFF_SYNC_[x] is set when PSU_SHUT_OFF[x] = 1; cleared depending on the trigger edge of DTM_SEL bit field.
    GTM_DTM_SHUTOFF_UPDATE_MODE_PSU_SHUT_OFF = 3U                            ///< SHUTOFF_SYNC_[x] is set when PSU_SHUT_OFF[x] = 1; cleared when PSU_SHUT_OFF[x] = 0.
} gtm_dtm_shutoff_update_mode_t;

/** Specifies the trigger edge that used to update the values of RELRISE or RELFALL (Dead time values) (Bit field setting of RELRISE_UPD_FE0RE1 / RELFALL_UPD_FE0RE1). */
typedef enum e_gtm_dtm_dead_time_update_trigger_edge                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_DEAD_TIME_UPDATE_TRIGGER_EDGE_FALLING = 0U,                      ///< Update of RELRISE or RELFALL triggered by falling edge.
    GTM_DTM_DEAD_TIME_UPDATE_TRIGGER_EDGE_RISING  = 1U                       ///< Update of RELRISE or RELFALL triggered by rising edge.
} gtm_dtm_dead_time_update_trigger_edge_t;

/** \brief microstep value (5-bit: 0..31). */
typedef enum e_gtm_dtm_hres_microstep                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DTM_HRES_MICROSTEP_0  = 0U,                                          ///< 0 microsteps.
    GTM_DTM_HRES_MICROSTEP_1  = 1U,                                          ///< 1 microstep.
    GTM_DTM_HRES_MICROSTEP_2  = 2U,                                          ///< 2 microsteps.
    GTM_DTM_HRES_MICROSTEP_3  = 3U,                                          ///< 3 microsteps.
    GTM_DTM_HRES_MICROSTEP_4  = 4U,                                          ///< 4 microsteps.
    GTM_DTM_HRES_MICROSTEP_5  = 5U,                                          ///< 5 microsteps.
    GTM_DTM_HRES_MICROSTEP_6  = 6U,                                          ///< 6 microsteps.
    GTM_DTM_HRES_MICROSTEP_7  = 7U,                                          ///< 7 microsteps.
    GTM_DTM_HRES_MICROSTEP_8  = 8U,                                          ///< 8 microsteps.
    GTM_DTM_HRES_MICROSTEP_9  = 9U,                                          ///< 9 microsteps.
    GTM_DTM_HRES_MICROSTEP_10 = 10U,                                         ///< 10 microsteps.
    GTM_DTM_HRES_MICROSTEP_11 = 11U,                                         ///< 11 microsteps.
    GTM_DTM_HRES_MICROSTEP_12 = 12U,                                         ///< 12 microsteps.
    GTM_DTM_HRES_MICROSTEP_13 = 13U,                                         ///< 13 microsteps.
    GTM_DTM_HRES_MICROSTEP_14 = 14U,                                         ///< 14 microsteps.
    GTM_DTM_HRES_MICROSTEP_15 = 15U,                                         ///< 15 microsteps.
    GTM_DTM_HRES_MICROSTEP_16 = 16U,                                         ///< 16 microsteps.
    GTM_DTM_HRES_MICROSTEP_17 = 17U,                                         ///< 17 microsteps.
    GTM_DTM_HRES_MICROSTEP_18 = 18U,                                         ///< 18 microsteps.
    GTM_DTM_HRES_MICROSTEP_19 = 19U,                                         ///< 19 microsteps.
    GTM_DTM_HRES_MICROSTEP_20 = 20U,                                         ///< 20 microsteps.
    GTM_DTM_HRES_MICROSTEP_21 = 21U,                                         ///< 21 microsteps.
    GTM_DTM_HRES_MICROSTEP_22 = 22U,                                         ///< 22 microsteps.
    GTM_DTM_HRES_MICROSTEP_23 = 23U,                                         ///< 23 microsteps.
    GTM_DTM_HRES_MICROSTEP_24 = 24U,                                         ///< 24 microsteps.
    GTM_DTM_HRES_MICROSTEP_25 = 25U,                                         ///< 25 microsteps.
    GTM_DTM_HRES_MICROSTEP_26 = 26U,                                         ///< 26 microsteps.
    GTM_DTM_HRES_MICROSTEP_27 = 27U,                                         ///< 27 microsteps.
    GTM_DTM_HRES_MICROSTEP_28 = 28U,                                         ///< 28 microsteps.
    GTM_DTM_HRES_MICROSTEP_29 = 29U,                                         ///< 29 microsteps.
    GTM_DTM_HRES_MICROSTEP_30 = 30U,                                         ///< 30 microsteps.
    GTM_DTM_HRES_MICROSTEP_31 = 31U,                                         ///< 31 microsteps.
} gtm_dtm_hres_microstep_t;

/** Dead time shadow data structure. */
typedef struct st_gtm_dtm_dead_time_shadow                                   /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    gtm_dtm_dead_time_update_trigger_edge_t rising_trigger_edge;             ///< Trigger edge selection to update the RELRISE value.
    gtm_dtm_dead_time_update_trigger_edge_t falling_trigger_edge;            ///< Trigger edge selection to update the RELFALL value.
    uint32_t dead_time_relrise_ticks;                                        ///< Shadow value for rising edge dead time (in timer ticks).
    uint32_t dead_time_relfall_ticks;                                        ///< Shadow value for falling edge dead time (in timer ticks).
} gtm_dtm_dead_time_shadow_t;

/** Phase shift data structure for runtime update. */
typedef struct gtm_dtm_dead_psu                                              /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    gtm_dtm_psu_shift_sel_t        gtm_dtm_psu_shift_sel;                    ///< Selected the shift signal.
    gtm_dtm_input_polarity_t       gtm_dtm_input_polarity;                   ///< Input polarity configuration.
    gtm_dtm_psu_input_source_t     gtm_dtm_psu_input_source;                 ///< Selected input source for the Phase Shift Unit (PSU).
    gtm_dtm_psu_tim_input_select_t gtm_dtm_psu_tim_input_select;             ///< Selected TIM channel input as input source for the Phase Shift Unit (PSU).
    uint32_t gtm_dtm_reload_value;                                           ///< The reload value for blanking window.
} gtm_dtm_dead_psu_t;

/** Shadow register data structure. */
typedef struct st_gtm_dtm_shadow_register                                    /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    gtm_dtm_dead_time_path_t      dead_time_path_output_0;                   ///< Shadow setting for dead time path of Output 0 (Bit field setting of DT0_[x]_SR).
    gtm_dtm_dead_time_path_t      dead_time_path_output_1;                   ///< Shadow setting for dead time path of Output 1 (Bit field setting of DT1_[x]_SR).
    gtm_dtm_polarity_output_t     polarity_output_0;                         ///< Shadow setting for polarity Output 0 (Bit field setting of POL0_[x]_SR).
    gtm_dtm_polarity_output_t     polarity_output_1;                         ///< Shadow setting for polarity Output 1 (Bit field setting of POL1_[x]_SR).
    gtm_dtm_output_mode_control_t output_0_mode_control;                     ///< Shadow setting for mode control of Output 0 (Bit field setting of OC0_[x]_SR).
    gtm_dtm_output_mode_control_t output_1_mode_control;                     ///< Shadow setting for mode control of Output 1 (Bit field setting of OC1_[x]_SR).
    gtm_dtm_output_signal_level_t output_0_signal_level_1st;                 ///< 1st shadow setting for signal level on Output 0 (Bit field setting of SL0_[x]_SR).
    gtm_dtm_output_signal_level_t output_1_signal_level_1st;                 ///< 1st shadow setting for signal level on Output 1 (Bit field setting of SL1_[x]_SR).

    gtm_dtm_output_signal_level_t output_0_signal_level_2nd;                 ///< 2nd shadow setting for signal level on Output 0 (Bit field setting of SL0_[x]_SR_SR).
    gtm_dtm_output_signal_level_t output_1_signal_level_2nd;                 ///< 2nd shadow setting for signal level on Output 1 (Bit field setting of SL1_[x]_SR_SR).
} gtm_dtm_shadow_register_t;

/* Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_dtm_instance_ctrl                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                                                ///< Whether or not channel is open.
    const timer_cfg_t * p_cfg;                                               ///< Pointer to initial configurations.
} gtm_dtm_instance_ctrl_t;

/** DTM phase shift extension data structure. */
typedef struct st_gtm_dtm_phase_shift_extended_cfg                           /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    gtm_dtm_shift_channel_t        gtm_dtm_shift_channel;                    ///< Enable/Disable the shift function for a specific DTM channel.
    gtm_dtm_psu_shift_sel_t        gtm_dtm_psu_shift_sel;                    ///< Selected the shift signal.
    gtm_dtm_input_polarity_t       gtm_dtm_input_polarity;                   ///< Input polarity configuration.
    gtm_dtm_psu_input_source_t     gtm_dtm_psu_input_source;                 ///< Selected input source for the Phase Shift Unit (PSU).
    gtm_dtm_psu_tim_input_select_t gtm_dtm_psu_tim_input_select;             ///< Selected TIM channel input as input source for the Phase Shift Unit (PSU).
    uint32_t gtm_dtm_reload_value;                                           ///< The reload value for blanking window.
} gtm_dtm_phase_shift_extended_cfg_t;

/** DTM shut-off individual extension data structure. */
typedef struct st_gtm_dtm_shutoff_extended_cfg                               /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    gtm_dtm_shutoff_individual_t     gtm_dtm_shutoff_individual;             ///< Enable/Disable the individual shutoff feature.
    gtm_dtm_shutoff_trigger_edge_t   gtm_dtm_shutoff_trigger_edge;           ///< Selected the trigger edge for DTM update or PSU_SHUT_OFF reset.
    gtm_dtm_shutoff_trigger_source_t gtm_dtm_shutoff_trigger_source;         ///< Selected the shut-off trigger source for an individual channel.
    gtm_dtm_shutoff_polarity_t       gtm_dtm_shutoff_polarity;               ///< Shut-off polarity configuration for an individual channel.
    gtm_dtm_shutoff_update_mode_t    gtm_dtm_shutoff_update_mode;            ///< Update mode configuration for the internal SHUTOFF_SYNC_[x] signal.
} gtm_dtm_shutoff_extended_cfg_t;

/** Optional DTM extension data structure. */
typedef struct st_gtm_dtm_extended_cfg                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cdtm_index_t       gtm_cdtm_index;                                   ///< Instance index of the Cluster Dead Time Module (CDTM).
    gtm_dtm_unit_t         gtm_dtm_unit;                                     ///< DTM unit used.
    gtm_dtm_clock_source_t gtm_dtm_clock_source;                             ///< Clock source selection for DTM.
    gtm_dtm_update_mode_t  gtm_dtm_update_mode;                              ///< DTM update mode configuration (Asynchronous Update / Synchronous Update / Shut-off Release).

    gtm_dtm_dead_time_path_t      gtm_dtm_dead_time_path_output_0;           ///< Dead time path of Output 0 configuration.
    gtm_dtm_dead_time_path_t      gtm_dtm_dead_time_path_output_1;           ///< Dead time path of Output 1 configuration.
    gtm_dtm_polarity_output_t     gtm_dtm_polarity_output_0;                 ///< Polarity Output 0 configuration.
    gtm_dtm_polarity_output_t     gtm_dtm_polarity_output_1;                 ///< Polarity Output 1 configuration.
    gtm_dtm_output_mode_control_t gtm_dtm_output_0_mode_control;             ///< Mode control of Output 0.
    gtm_dtm_output_mode_control_t gtm_dtm_output_1_mode_control;             ///< Mode control of Output 1.
    gtm_dtm_output_signal_level_t gtm_dtm_output_0_signal_level;             ///< Signal level selected on Output 0.
    gtm_dtm_output_signal_level_t gtm_dtm_output_1_signal_level;             ///< Signal level selected on Output 1.

    gtm_dtm_output_1_function_t      gtm_dtm_output_1_function;              ///< The Output 1 function configuration.
    gtm_dtm_input_1_signal_select_t  gtm_dtm_input_1_signal_select;          ///< Selected the input signal for Input 1.
    gtm_dtm_output_1_signal_select_t gtm_dtm_output_1_signal_select;         ///< Selected the output signal for Output 1.
    gtm_dtm_swap_output_t            gtm_dtm_swap_output;                    ///< Swap outputs configuration (Between DTM_OUT0[0] and DTM_OUT1[0]).

    gtm_dtm_cross_dead_time_channels_t   gtm_dtm_cross_dead_time_channels;   ///< Enable/Disable the cross dead time for channels 0 and 1 / channels 2 and 3.
    gtm_dtm_input_combinational_t        gtm_dtm_input_combinational;        ///< The input selection combinational logic path.
    gtm_dtm_input_dead_time_t            gtm_dtm_input_dead_time;            ///< The input selection for dead time / edge trigger generation.
    gtm_dtm_combinational_input_select_t gtm_dtm_combinational_input_select; ///< Combinational input select for a specific DTM channel.
    gtm_dtm_combinational_input_invert_t gtm_dtm_combinational_input_invert; ///< Combinational input invert for a specific DTM channel.

    gtm_dtm_update_shadow_register_t gtm_dtm_update_shadow_register;         ///< Enable/Disable the update of shadow register.
    gtm_dtm_hres_mode_t              gtm_dtm_hres_mode;                      ///< Enable/Disable the high-resolution PWM (HRES mode).
    uint32_t gtm_dtm_dead_time_relrise_ticks;                                ///< Dead time for rising edge (in DTM clock ticks).
    uint32_t gtm_dtm_dead_time_relfall_ticks;                                ///< Dead time for falling edge (in DTM clock ticks).

    gtm_dtm_hres_microstep_t             gtm_dtm_hres_fall_sr_microstep;     ///< FALL HRES compare microstep.
    gtm_dtm_hres_microstep_t             gtm_dtm_hres_rise_sr_microstep;     ///< RISE HRES compare microstep.
    gtm_dtm_hres_microstep_t             gtm_dtm_hres_fall_microstep;        ///< FALL HRES compare microstep.
    gtm_dtm_hres_microstep_t             gtm_dtm_hres_rise_microstep;        ///< RISE HRES compare microstep.
    gtm_dtm_phase_shift_extended_cfg_t * p_phase_shift_extended_cfg;         ///< Phase shift configuration.

    gtm_dtm_shutoff_extended_cfg_t * p_shutoff_extended_cfg;                 ///< Shut-off configuration.
} gtm_dtm_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_dtm;

/** @endcond */

fsp_err_t R_GTM_DTM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_DTM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DTM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DTM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DTM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DTM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DTM_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_DTM_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_DTM_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                    uint32_t const              compare_match_value,
                                    timer_compare_match_t const match_channel);
fsp_err_t R_GTM_DTM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_DTM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_DTM_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                void (                      * p_callback)(timer_callback_args_t * p_args),
                                void * const                  p_context,
                                timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_DTM_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DTM_DeadTimeSet(timer_ctrl_t * const                     p_ctrl,
                                gtm_dtm_dead_time_shadow_t const * const p_dead_time_update);
fsp_err_t R_GTM_DTM_PhaseShiftSet(timer_ctrl_t * const p_ctrl, gtm_dtm_dead_psu_t const * const p_dead_time_psu_update);
fsp_err_t R_GTM_DTM_SynchronousUpdate(timer_ctrl_t * const                    p_ctrl,
                                      gtm_dtm_shadow_register_t const * const p_synchronous_update);

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_DTM)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_DTM_H */
