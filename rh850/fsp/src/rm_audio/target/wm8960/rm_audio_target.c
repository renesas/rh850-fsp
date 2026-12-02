/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_audio_target_wm8960.h"    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define CODEC_DATA_MASK            (0xFFU)
#define CODEC_WAIT_I2C_TRANSMIT    (0xFFFFFU)
#define WM8960_INIT_SEQ_LEN        (sizeof(g_wm8960_init_seq) / sizeof(g_wm8960_init_seq[0]))

/***********************************************************************************************************************
 * Private Types
 **********************************************************************************************************************/

/* Audio codec register initialization entry. */
typedef struct st_rm_audio_codec_reg_init /* PRQA S 3213, 1536 # Advisory R-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    uint8_t reg;                          // Codec register address

    /* PRQA S 1710 -- */
    uint16_t val;                         // Register configuration value
} rm_audio_codec_reg_init_t;

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Constants
 **********************************************************************************************************************/
static const rm_audio_codec_reg_init_t g_wm8960_init_seq[] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {AUDIO_CODEC_WM8960_RESET_REG_ADDRESS,               AUDIO_CODEC_WM8960_RESET_DATA              },
    {AUDIO_CODEC_WM8960_L_INPUT_VOLUME_REG_ADDRESS,      AUDIO_CODEC_WM8960_L_INPUT_VOLUME_DATA     },
    {AUDIO_CODEC_WM8960_R_INPUT_VOLUME_REG_ADDRESS,      AUDIO_CODEC_WM8960_R_INPUT_VOLUME_DATA     },
    {AUDIO_CODEC_WM8960_ADC_DAC_CTRL_1_REG_ADDRESS,      AUDIO_CODEC_WM8960_ADC_DAC_CTRL_1_DATA     },
    {AUDIO_CODEC_WM8960_ADC_DAC_CTRL_2_REG_ADDRESS,      AUDIO_CODEC_WM8960_ADC_DAC_CTRL_2_DATA     },
    {AUDIO_CODEC_WM8960_ADCL_SIGNAL_PATH_REG_ADDRESS,    AUDIO_CODEC_WM8960_ADCL_SIGNAL_PATH_DATA   },
    {AUDIO_CODEC_WM8960_ADCR_SIGNAL_PATH_REG_ADDRESS,    AUDIO_CODEC_WM8960_ADCR_SIGNAL_PATH_DATA   },
    {AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_1_REG_ADDRESS, AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_1_DATA},
    {AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_2_REG_ADDRESS, AUDIO_CODEC_WM8960_INPUT_BOOST_MIXER_2_DATA},
    {AUDIO_CODEC_WM8960_LEFT_ADC_VOLUME_REG_ADDRESS,     AUDIO_CODEC_WM8960_LEFT_ADC_VOLUME_DATA    },
    {AUDIO_CODEC_WM8960_RIGHT_ADC_VOLUME_REG_ADDRESS,    AUDIO_CODEC_WM8960_RIGHT_ADC_VOLUME_DATA   },
    {AUDIO_CODEC_WM8960_POWER_MGMT_REG_ADDRESS,          AUDIO_CODEC_WM8960_POWER_MGMT_DATA         },
    {AUDIO_CODEC_WM8960_POWER_MGMT_2_REG_ADDRESS,        AUDIO_CODEC_WM8960_POWER_MGMT_2_DATA       },
    {AUDIO_CODEC_WM8960_POWER_MGMT_3_REG_ADDRESS,        AUDIO_CODEC_WM8960_POWER_MGMT_3_DATA       },
    {AUDIO_CODEC_WM8960_CLOCKING_REG_ADDRESS,            AUDIO_CODEC_WM8960_CLOCKING_DATA           },
    {AUDIO_CODEC_WM8960_CLOCKING_2_REG_ADDRESS,          AUDIO_CODEC_WM8960_CLOCKING_2_DATA         },
    {AUDIO_CODEC_WM8960_PLL_1_REG_ADDRESS,               AUDIO_CODEC_WM8960_PLL_1_DATA              },
    {AUDIO_CODEC_WM8960_PLL_2_REG_ADDRESS,               AUDIO_CODEC_WM8960_PLL_2_DATA              },
    {AUDIO_CODEC_WM8960_PLL_3_REG_ADDRESS,               AUDIO_CODEC_WM8960_PLL_3_DATA              },
    {AUDIO_CODEC_WM8960_PLL_4_REG_ADDRESS,               AUDIO_CODEC_WM8960_PLL_4_DATA              },
    {AUDIO_CODEC_WM8960_ADC_DAC_CTRL_1_REG_ADDRESS,      AUDIO_CODEC_WM8960_ADC_DAC_CTRL_1_DATA     },
    {AUDIO_CODEC_WM8960_LOUT_1_VOLUME_REG_ADDRESS,       AUDIO_CODEC_WM8960_LOUT_1_VOLUME_DATA      },
    {AUDIO_CODEC_WM8960_ROUT_1_VOLUME_REG_ADDRESS,       AUDIO_CODEC_WM8960_ROUT_1_VOLUME_DATA      },
    {AUDIO_CODEC_WM8960_L_SPEAKER_1_VOLUME_REG_ADDRESS,  AUDIO_CODEC_WM8960_L_SPEAKER_1_VOLUME_DATA },
    {AUDIO_CODEC_WM8960_R_SPEAKER_1_VOLUME_REG_ADDRESS,  AUDIO_CODEC_WM8960_R_SPEAKER_1_VOLUME_DATA },
    {AUDIO_CODEC_WM8960_CLASS_D_CONTROL_REG_ADDRESS,     AUDIO_CODEC_WM8960_CLASS_D_CONTROL_DATA    },
    {AUDIO_CODEC_WM8960_L_ADC_VOLUME_REG_ADDRESS,        AUDIO_CODEC_WM8960_L_ADC_VOLUME_DATA       },
    {AUDIO_CODEC_WM8960_R_ADC_VOLUME_REG_ADDRESS,        AUDIO_CODEC_WM8960_R_ADC_VOLUME_DATA       },
    {AUDIO_CODEC_WM8960_L_OUT_MIX_REG_ADDRESS,           AUDIO_CODEC_WM8960_L_OUT_MIX_DATA          },
    {AUDIO_CODEC_WM8960_R_OUT_MIX_REG_ADDRESS,           AUDIO_CODEC_WM8960_R_OUT_MIX_DATA          },
    {AUDIO_CODEC_WM8960_ADD_CONTROL_1_REG_ADDRESS,       AUDIO_CODEC_WM8960_ADD_CONTROL_1_DATA      },
    {AUDIO_CODEC_WM8960_ADD_CONTROL_2_REG_ADDRESS,       AUDIO_CODEC_WM8960_ADD_CONTROL_2_DATA      },
    {AUDIO_CODEC_WM8960_ADD_CONTROL_4_REG_ADDRESS,       AUDIO_CODEC_WM8960_ADD_CONTROL_4_DATA      },
    {AUDIO_CODEC_WM8960_AUDIO_INTERFACE_REG_ADDRESS,     AUDIO_CODEC_WM8960_AUDIO_INTERFACE_DATA    },
};

/***********************************************************************************************************************
 * Private Function
 **********************************************************************************************************************/
void             rm_audio_iic_callback(i2c_master_callback_args_t * p_args);
static fsp_err_t rm_audio_send_iic(audio_instance_ctrl_t * p_ctrl, uint8_t addr, uint16_t data);

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * Performs a write to the I2C device to set up the Codec.
 * @retval FSP_SUCCESS                     The audio codec is initialized.
 * @retval FSP_ERR_ABORTED                 I2C message transmission incomplete.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
fsp_err_t rm_audio_start_codec_hw (audio_instance_ctrl_t * p_ctrl)                                  /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */
{
    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err;

    /* Register I2C callback */
    err =
        p_extend->p_iic_master->p_api->callbackSet(p_extend->p_iic_master->p_ctrl, rm_audio_iic_callback, p_ctrl, NULL); /* PRQA S 3635 # Advisory R-17.12 */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Walk the init table; abort on first error */
    for (uint32_t i = 0U; i < WM8960_INIT_SEQ_LEN; i++)                                                                  /* PRQA S 1710 # Advisory D-4.5 */
    {
        err = rm_audio_send_iic(p_ctrl, g_wm8960_init_seq[i].reg, g_wm8960_init_seq[i].val);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Performs a write to the I2C device.
 *
 * @retval FSP_SUCCESS                     I2C message transmitted successfully.
 * @retval FSP_ERR_ABORTED                 I2C message transmission incomplete.
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                         possible return codes.
 **********************************************************************************************************************/
static fsp_err_t rm_audio_send_iic (audio_instance_ctrl_t * p_ctrl, uint8_t addr, uint16_t data)
{
    audio_extended_cfg_t const * p_extend = (audio_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err;
    uint8_t   pack_data[2];
    uint32_t  timeout = CODEC_WAIT_I2C_TRANSMIT;
    p_ctrl->i2c_callback_event = (i2c_master_event_t) 0U;                                           /* PRQA S 4342 # Advisory R-10.5 */

    pack_data[0] = (uint8_t) (((uint16_t) (addr << 1U)) | ((data >> 8U) & 0x01U));                  /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */
    pack_data[1] = (uint8_t) (data & CODEC_DATA_MASK);

    err = p_extend->p_iic_master->p_api->write(p_extend->p_iic_master->p_ctrl, pack_data, 2, false);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Wait for I2C transmit complete with timeout */
    while ((I2C_MASTER_EVENT_TX_COMPLETE != p_ctrl->i2c_callback_event) && (timeout > 0U))
    {
        if (I2C_MASTER_EVENT_ABORTED == p_ctrl->i2c_callback_event)
        {
            break;
        }

        timeout--;
    }

    if ((0U == timeout) || (I2C_MASTER_EVENT_TX_COMPLETE != p_ctrl->i2c_callback_event))
    {
        p_extend->p_iic_master->p_api->abort(p_extend->p_iic_master->p_ctrl);

        return FSP_ERR_ABORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Audio callback function from I2C master Driver.
 **********************************************************************************************************************/
void rm_audio_iic_callback (i2c_master_callback_args_t * p_args)                  /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    audio_instance_ctrl_t * p_ctrl = (audio_instance_ctrl_t *) p_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    p_ctrl->i2c_callback_event = p_args->event;
}
