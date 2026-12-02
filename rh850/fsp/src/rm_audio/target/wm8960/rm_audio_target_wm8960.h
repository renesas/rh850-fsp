/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#ifndef RM_AUDIO_TARGET_WM8960_H
#define RM_AUDIO_TARGET_WM8960_H
#include <stdint.h>
#include "bsp_api.h"
#include "rm_audio.h"
#include "rm_audio_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define AUDIO_CODEC_WM8960_RESET_REG_ADDRESS                  (0x0FU)
#define AUDIO_CODEC_WM8960_L_INPUT_VOLUME_REG_ADDRESS         (0x00U)
#define AUDIO_CODEC_WM8960_R_INPUT_VOLUME_REG_ADDRESS         (0x01U)
#define AUDIO_CODEC_WM8960_ADCL_SIGNAL_PATH_REG_ADDRESS       (0x20U)
#define AUDIO_CODEC_WM8960_ADCR_SIGNAL_PATH_REG_ADDRESS       (0x21U)
#define AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_1_REG_ADDRESS    (0x2BU)
#define AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_2_REG_ADDRESS    (0x2CU)
#define AUDIO_CODEC_WM8960_LEFT_ADC_VOLUME_REG_ADDRESS        (0x15U)
#define AUDIO_CODEC_WM8960_RIGHT_ADC_VOLUME_REG_ADDRESS       (0x16U)
#define AUDIO_CODEC_WM8960_POWER_MGMT_REG_ADDRESS             (0x19U)
#define AUDIO_CODEC_WM8960_POWER_MGMT_2_REG_ADDRESS           (0x1AU)
#define AUDIO_CODEC_WM8960_POWER_MGMT_3_REG_ADDRESS           (0x2FU)
#define AUDIO_CODEC_WM8960_CLOCKING_REG_ADDRESS               (0x04U)
#define AUDIO_CODEC_WM8960_CLOCKING_2_REG_ADDRESS             (0x08U)
#define AUDIO_CODEC_WM8960_PLL_1_REG_ADDRESS                  (0x34U)
#define AUDIO_CODEC_WM8960_PLL_2_REG_ADDRESS                  (0x35U)
#define AUDIO_CODEC_WM8960_PLL_3_REG_ADDRESS                  (0x36U)
#define AUDIO_CODEC_WM8960_PLL_4_REG_ADDRESS                  (0x37U)
#define AUDIO_CODEC_WM8960_ADC_DAC_CTRL_1_REG_ADDRESS         (0x05U)
#define AUDIO_CODEC_WM8960_ADC_DAC_CTRL_2_REG_ADDRESS         (0x06U)
#define AUDIO_CODEC_WM8960_LOUT_1_VOLUME_REG_ADDRESS          (0x02U)
#define AUDIO_CODEC_WM8960_ROUT_1_VOLUME_REG_ADDRESS          (0x03U)
#define AUDIO_CODEC_WM8960_L_SPEAKER_1_VOLUME_REG_ADDRESS     (0x28U)
#define AUDIO_CODEC_WM8960_R_SPEAKER_1_VOLUME_REG_ADDRESS     (0x29U)
#define AUDIO_CODEC_WM8960_CLASS_D_CONTROL_REG_ADDRESS        (0x31U)
#define AUDIO_CODEC_WM8960_L_ADC_VOLUME_REG_ADDRESS           (0x0AU)
#define AUDIO_CODEC_WM8960_R_ADC_VOLUME_REG_ADDRESS           (0x0BU)
#define AUDIO_CODEC_WM8960_L_OUT_MIX_REG_ADDRESS              (0x22U)
#define AUDIO_CODEC_WM8960_R_OUT_MIX_REG_ADDRESS              (0x25U)
#define AUDIO_CODEC_WM8960_ADD_CONTROL_1_REG_ADDRESS          (0x17U)
#define AUDIO_CODEC_WM8960_ADD_CONTROL_2_REG_ADDRESS          (0x18U)
#define AUDIO_CODEC_WM8960_ADD_CONTROL_4_REG_ADDRESS          (0x30U)
#define AUDIO_CODEC_WM8960_AUDIO_INTERFACE_REG_ADDRESS        (0x07U)

#define AUDIO_CODEC_WM8960_RESET_DATA                         (0x0000U)
#define AUDIO_CODEC_WM8960_L_INPUT_VOLUME_DATA                (0x017FU)
#define AUDIO_CODEC_WM8960_R_INPUT_VOLUME_DATA                (0x017FU)
#define AUDIO_CODEC_WM8960_ADCL_SIGNAL_PATH_DATA              (0x0138U)
#define AUDIO_CODEC_WM8960_ADCR_SIGNAL_PATH_DATA              (0x0138U)
#define AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_1_DATA           (0x0000U)
#define AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_2_DATA           (0x0000U)
#define AUDIO_CODEC_WM8960_LEFT_ADC_VOLUME_DATA               (0x01F3U)
#define AUDIO_CODEC_WM8960_RIGHT_ADC_VOLUME_DATA              (0x01F3U)
#define AUDIO_CODEC_WM8960_POWER_MGMT_DATA                    (0x01FEU)
#define AUDIO_CODEC_WM8960_POWER_MGMT_2_DATA                  (0x01F9U)
#define AUDIO_CODEC_WM8960_POWER_MGMT_3_DATA                  (0x003CU)
#define AUDIO_CODEC_WM8960_CLOCKING_DATA                      (0x0001U)
#define AUDIO_CODEC_WM8960_CLOCKING_2_DATA                    (0x01C7U)
#define AUDIO_CODEC_WM8960_PLL_1_DATA                         (0x0037U)
#define AUDIO_CODEC_WM8960_PLL_2_DATA                         (0x0086U)
#define AUDIO_CODEC_WM8960_PLL_3_DATA                         (0x00C2U)
#define AUDIO_CODEC_WM8960_PLL_4_DATA                         (0x0026U)
#define AUDIO_CODEC_WM8960_ADC_DAC_CTRL_1_DATA                (0x0000U)
#define AUDIO_CODEC_WM8960_ADC_DAC_CTRL_2_DATA                (0x0000U)
#define AUDIO_CODEC_WM8960_LOUT_1_VOLUME_DATA                 (0x01D0U)
#define AUDIO_CODEC_WM8960_ROUT_1_VOLUME_DATA                 (0x01D0U)
#define AUDIO_CODEC_WM8960_L_SPEAKER_1_VOLUME_DATA            (0x01FFU)
#define AUDIO_CODEC_WM8960_R_SPEAKER_1_VOLUME_DATA            (0x01FFU)
#define AUDIO_CODEC_WM8960_CLASS_D_CONTROL_DATA               (0x00F7U)
#define AUDIO_CODEC_WM8960_L_ADC_VOLUME_DATA                  (0x01FFU)
#define AUDIO_CODEC_WM8960_R_ADC_VOLUME_DATA                  (0x01FFU)
#define AUDIO_CODEC_WM8960_L_OUT_MIX_DATA                     (0x0180U)
#define AUDIO_CODEC_WM8960_R_OUT_MIX_DATA                     (0x0180U)
#define AUDIO_CODEC_WM8960_ADD_CONTROL_1_DATA                 (0x01C3U)
#define AUDIO_CODEC_WM8960_ADD_CONTROL_2_DATA                 (0x0040U)
#define AUDIO_CODEC_WM8960_ADD_CONTROL_4_DATA                 (0x0009U)
#define AUDIO_CODEC_WM8960_AUDIO_INTERFACE_DATA               (0x0002U)

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t rm_audio_start_codec_hw(audio_instance_ctrl_t * p_ctrl); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

#endif
