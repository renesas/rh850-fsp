/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_POSITION_SENSOR_H
#define RM_POSITION_SENSOR_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup POSITION_SENSOR
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_position_sensor_api.h"
#include "rm_position_sensor_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Total register for NVM */
#define POSITION_SENSROR_NVM_NUM_REGS    (29U)
#define POSITION_SENSROR_LZ_NUM_REGS     (24U)

/* Extern declaration for reg_address */
extern const uint16_t g_position_sensor_ctrl_nvm_reg_address[POSITION_SENSROR_NVM_NUM_REGS];
extern const uint16_t g_position_sensor_ctrl_linearization_reg_address[POSITION_SENSROR_LZ_NUM_REGS];

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Enumeration for selecting the UART output driver mode in position sensors. */
typedef enum e_position_sensor_e_uart                        /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_E_UART_OD = 0,                           ///< Open Drain output
    POSITION_SENSOR_E_UART_PP = 1                            ///< Push Pull output
} position_sensor_e_uart_t;

/** Enumeration for enabling or disabling the address strap feature in position sensors. */
typedef enum e_position_sensor_e_addr_strp                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_E_ADDR_STRP_DIS = 0,                     ///< Address strap disable
    POSITION_SENSOR_E_ADDR_STRP_EN  = 1                      ///< Address strap enable (use strap pins for LSB)
} position_sensor_e_addr_strp_t;

/** Enumeration for enabling or disabling UART auto-adaptation in position sensors. */
typedef enum e_position_sensor_uart_auto_adapt               /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_UART_AUTO_ADAPT_DIS = 0,                 ///< UART auto adaptation disabled
    POSITION_SENSOR_UART_AUTO_ADAPT_EN  = 1                  ///< UART auto adaptation enabled
} position_sensor_uart_auto_adapt_t;

/** Enumeration for configuring the PWM prescaler settings in position sensors. */
typedef enum e_position_sensor_pwm_prescaler                 /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PWM_PRESCALER_NO_PRE = 0,                ///< no prescaler
    POSITION_SENSOR_PWM_PRESCALER_DIV2   = 1,                ///< div-by-2
    POSITION_SENSOR_PWM_PRESCALER_DIV4   = 2,                ///< div-by-4
    POSITION_SENSOR_PWM_PRESCALER_DIV8   = 3                 ///< div-by-8
} position_sensor_pwm_prescaler_t;

/** Enumeration for configuring the PWM output frequency in position sensors. */
typedef enum e_position_sensor_pwmo_freq                     /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PWMO_FREQ_100  = 0,                      ///< 109Hz freq
    POSITION_SENSOR_PWMO_FREQ_200  = 1,                      ///< 219Hz freq
    POSITION_SENSOR_PWMO_FREQ_500  = 2,                      ///< 547Hz freq
    POSITION_SENSOR_PWMO_FREQ_1000 = 3,                      ///< 1094Hz freq
    POSITION_SENSOR_PWMO_FREQ_1500 = 4,                      ///< 1641Hz freq
    POSITION_SENSOR_PWMO_FREQ_2000 = 5,                      ///< 2188Hz freq
    POSITION_SENSOR_PWMO_FREQ_3000 = 6,                      ///< 3282Hz freq
    POSITION_SENSOR_PWMO_FREQ_4000 = 7                       ///< 4376Hz freq
} position_sensor_pwmo_freq_t;

/** Enumeration for selecting the PWM output mode in position sensors. */
typedef enum e_position_sensor_pwmo_mode                     /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PWM_MODE_OD = 0,                         ///< Open drain
    POSITION_SENSOR_PWM_MODE_PP = 1                          ///< Push-pull
} position_sensor_pwmo_mode_t;

/** Enumeration for selecting the polarity order of PWM output in position sensors. */
typedef enum e_position_sensor_pwmo_pol_sel                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PWM_POL_SEL_10 = 0,                      ///< First high semi-period, then low semi-period
    POSITION_SENSOR_PWM_POL_SEL_01 = 1                       ///< First low semi-period, then high semi-period
} position_sensor_pwmo_pol_sel_t;

/** Enumeration for selecting the resolution order of PWM output in position sensors. */
typedef enum e_position_sensor_pwmo_res_sel                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PWM_RES_SEL_12B = 0,                     ///< First high semi-period, then low semi-period
    POSITION_SENSOR_PWM_RES_SEL_14B = 1                      ///< First low semi-period, then high semi-period
} position_sensor_pwmo_res_sel_t;

/** Enumeration for configuring diagnostic settings in PWM mode for position sensors. */
typedef enum e_position_sensor_pwm_diag_cfg                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PWM_DIAG_CFG_DIS0   = 0,                 ///< default - disabled
    POSITION_SENSOR_PWM_DIAG_CFG_DIS1   = 1,                 ///< default - disabled
    POSITION_SENSOR_PWM_DIAG_CFG_EN_LDC = 2,                 ///< diag enabled Low DC
    POSITION_SENSOR_PWM_DIAG_CFG_EN_HDC = 3                  ///< diag enabled High DC
} position_sensor_pwm_diag_cfg_t;

/** Enumeration for configuring the tick prescale in position sensors. */
typedef enum e_position_sensor_tick_prescale                 /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_STICK_PRESCALE_ANALOG_1_5US = 0x05A,     ///< 1.5us tick time
    POSITION_SENSOR_STICK_PRESCALE_ANALOG_3US   = 0x0B5,     ///< 3us tick time
    POSITION_SENSOR_STICK_PRESCALE_ANALOG_6US   = 0x16B      ///< 6us tick time
} position_sensor_tick_prescale_t;

/** Enumeration for selecting CRC calculation method in position sensors. */
typedef enum e_position_sensor_crc_calc_sel                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_CRC_CALC_SEL_RECOMMENDED_CRC = 0,        ///< Recommended calculation
    POSITION_SENSOR_CRC_CALC_SEL_LEGACY_CRC      = 1         ///< Legacy calculation
} position_sensor_crc_calc_sel_t;

/** Enumeration for configuring pause pulse settings in position sensors. */
typedef enum e_position_sensor_pause_cfg                     /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_PAUSE_CFG_DIS0         = 0,              ///< No pause pulse
    POSITION_SENSOR_PAUSE_CFG_DIS1         = 1,              ///< No pause pulse
    POSITION_SENSOR_PAUSE_CFG_EN           = 2,              ///< Pause pulse enabled - fixed length
    POSITION_SENSOR_PAUSE_CFG_EN_CONST_FRM = 3               ///< Pause pulse enabled - constant frame length
} position_sensor_pause_cfg_t;

/** Enumeration for configuring the inclusion of the status nibble in CRC calculation for position sensors. */
typedef enum e_position_sensor_crc_w_sts_nibb                /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_CRC_W_STS_NIBB_EX_CRC = 0,               ///< Status nibble NOT included in CRC calculation
    POSITION_SENSOR_CRC_W_STS_NIBB_IN_CRC = 1                ///< Status nibble included in CRC calculation
} position_sensor_crc_w_sts_nibb_t;

/** Enumeration for selecting the iteration length of the slow protocol data messages in position sensors. */
typedef enum e_position_sensor_sp_iter_sel                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_SP_ITER_SEL_SHORT_SP = 0,                ///< 16 slow protocol data messages
    POSITION_SENSOR_SP_ITER_SEL_LONG_SP  = 1                 ///< 32 slow protocol data messages
} position_sensor_sp_iter_sel_t;

/** Enumeration for setting signal polarity selection in position sensors. */
typedef enum e_position_sensor_pol_sel                       /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_POL_SEL_DEFAULT  = 0,                    ///< Default as per standard
    POSITION_SENSOR_POL_SEL_INVERTED = 1                     ///< Inverted (for SPC)
} position_sensor_pol_sel_t;

/** Enumeration for configuring serial protocol settings in position sensors. */
typedef enum e_position_sensor_sp_cfg                        /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_SP_CFG_DIS0 = 0,                         ///< Serial protocol (Slow channel) disabled
    POSITION_SENSOR_SP_CFG_DIS1 = 1,                         ///< Serial protocol (Slow channel) disabled
    POSITION_SENSOR_SP_CFG_DIS2 = 2,                         ///< Serial protocol (Slow channel) disabled
    POSITION_SENSOR_SP_CFG_DIS3 = 3,                         ///< Serial protocol (Slow channel) disabled
    POSITION_SENSOR_SP_CFG_EN4  = 4,                         ///< DO NOT USE; NOT SUPPORTED FOR SEMMERING
    POSITION_SENSOR_SP_CFG_EN5  = 5,                         ///< DO NOT USE; NOT SUPPORTED FOR SEMMERING
    POSITION_SENSOR_SP_CFG_CFG0 = 6,                         ///< Enhanced serial protocol with 12-bits Data and 8-bits ID enabled
    POSITION_SENSOR_SP_CFG_CFG1 = 7                          ///< DO NOT USE; NOT SUPPORTED FOR SEMMERING
} position_sensor_sp_cfg_t;

/** Enumeration for configuring channel formats in position sensors, specifying different sensor configurations. */
typedef enum e_position_sensor_fst_chnl_cfg                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_FST_CHNL_CFG_SS_12PCOIL         = 0,     ///< Single secure sensor
    POSITION_SENSOR_FST_CHNL_CFG_DT_12PCOIL_12ANA1  = 1,     ///< Dual throttle position sensor format
    POSITION_SENSOR_FST_CHNL_CFG_DT_14PCOIL_10ANA1  = 2,     ///< Dual throttle position sensor format
    POSITION_SENSOR_FST_CHNL_CFG_DT_12PCOIL_12SCOIL = 3,     ///< Dual throttle position sensor format
    POSITION_SENSOR_FST_CHNL_CFG_TS_12PCOIL_12ADIFF = 4,     ///< Torque sensor
    POSITION_SENSOR_FST_CHNL_CFG_TS_14PCOIL_10PTCNT = 5,     ///< Torque sensor
    POSITION_SENSOR_FST_CHNL_CFG_HIGH_RES           = 6,     ///< High resolution format
    POSITION_SENSOR_FST_CHNL_CFG_DA_10PCOIL_10SCOIL = 7      ///< Dual angle + RC sensor format
} position_sensor_fst_chnl_cfg_t;

/** Enumeration for configuring phase shift compensation in EMC filters for position sensor receivers. */
typedef enum e_position_sensor_rx_emc_filt_cfg               /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_RX_EMC_FILT_CFG_NO_PH_SHFT    = 0,       ///< No phase shift compensation
    POSITION_SENSOR_RX_EMC_FILT_CFG_PH_SHFT_100PF = 1,       ///< Phase shift compensation for 220 Ohm + 100pF
    POSITION_SENSOR_RX_EMC_FILT_CFG_SHFT_250PF    = 2,       ///< Phase shift compensation for 220 Ohm + 250pF
    POSITION_SENSOR_RX_EMC_FILT_CFG_SHFT_680PF    = 3        ///< Phase shift compensation for 220 Ohm + 680pF
} position_sensor_rx_emc_filt_cfg_t;

/** Enumeration for configuring the Fault Detection Time Interval (FDTI) in position sensors. */
typedef enum e_position_sensor_fdt_cfg                       /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_FDT_CFG_20MS  = 0,                       ///< FDTI is 20ms
    POSITION_SENSOR_FDT_CFG_2_3MS = 1                        ///< FDTI is 2.3ms
} position_sensor_fdt_cfg_t;

/** Enumeration for configuring the supply voltage (VDD) levels in position sensors. */
typedef enum e_position_sensor_vdd_cfg                       /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_VDD_CFG_3V3 = 0,                         ///< VDD is 3.3V
    POSITION_SENSOR_VDD_CFG_5V0 = 1                          ///< VDD is 5V
} position_sensor_vdd_cfg_t;

/** Enumeration for configuring IC access and programming mode related to the cyber lock settings. */
typedef enum e_position_sensor_cyber_lock                    /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_CYBER_LOCK_RD_WR   = 0,                  ///< IC read/write allowed; programming mode enabled; startup 5ms
    POSITION_SENSOR_CYBER_LOCK_RD_ONLY = 1,                  ///< IC read allowed; programming mode enabled; startup 5ms
    POSITION_SENSOR_CYBER_LOCK_LOCKED  = 2,                  ///< IC locked; programming mode disabled; startup 3ms
    POSITION_SENSOR_CYBER_LOCK_UNLOCK  = 3                   ///< IC read/write allowed; programming mode enabled; startup 5ms
} position_sensor_cyber_lock_t;

/** Enumeration for configuring filtering options for the Magnitude Static Check (MSC). */
typedef enum e_position_sensor_msc_filt_coil1                /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_MSC_FILT_COIL1_NO_FILTER            = 0, ///< No filter; immediate assertion and deassertion
    POSITION_SENSOR_MSC_FILT_COIL1_FILT_ASSERT          = 1, ///< Filtered assertion, immediate deassertion
    POSITION_SENSOR_MSC_FILT_COIL1_IMM_ASSERT           = 2, ///< Immediate assertion, filtered deassertion
    POSITION_SENSOR_MSC_FILT_COIL1_FILT_ASSERT_DEASSERT = 3  ///< Filtered assertion and deassertion
} position_sensor_msc_filt_coil1_t;

/** Enumeration for enabling or disabling the Magnitude Static Check (MSC) for coil1 in position sensors. */
typedef enum e_position_sensor_msc_coil1_en                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_MSC_COIL1_EN_DISABLE = 0,                ///< Magnitude static check for PC is disabled
    POSITION_SENSOR_MSC_COIL1_EN_ENABLE  = 1                 ///< Magnitude static check for PC is enabled
} position_sensor_msc_coil1_en_t;

/** Enumeration for setting initial gain values for angle1 measurement in position sensors. */
/* PRQA S 1710 ++ # DP_MSR_D-4.5_UC1 */
typedef enum e_position_sensor_angle1_init_gain          /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_INIT_GAIN_00          = 0x00, ///< Typ: ts[us] *8.416
    POSITION_SENSOR_ANGLE1_INIT_GAIN_01          = 0x01, ///< Typ: ts[us] * 10.008
    POSITION_SENSOR_ANGLE1_INIT_GAIN_02          = 0x02, ///< Typ: ts[us] * 11.901
    POSITION_SENSOR_ANGLE1_INIT_GAIN_03          = 0x03, ///< Typ: ts[us] * 14.153
    POSITION_SENSOR_ANGLE1_INIT_GAIN_04          = 0x04, ///< Typ: ts[us] * 16.831
    POSITION_SENSOR_ANGLE1_INIT_GAIN_05          = 0x05, ///< Typ: ts[us] * 20.016
    POSITION_SENSOR_ANGLE1_INIT_GAIN_06          = 0x06, ///< Typ: ts[us] * 23.083
    POSITION_SENSOR_ANGLE1_INIT_GAIN_07          = 0x07, ///< Typ: ts[us] * 28.307
    POSITION_SENSOR_ANGLE1_INIT_GAIN_08          = 0x08, ///< Typ: ts[us] * 33.682
    POSITION_SENSOR_ANGLE1_INIT_GAIN_09          = 0x09, ///< Typ: ts[us] * 40.032
    POSITION_SENSOR_ANGLE1_INIT_GAIN_0A          = 0x0A, ///< Typ: ts[us] * 47.406
    POSITION_SENSOR_ANGLE1_INIT_GAIN_0B          = 0x0B, ///< Typ: ts[us] * 56.613
    POSITION_SENSOR_ANGLE1_INIT_GAIN_0C          = 0x0C, ///< Typ: ts[us] * 67.325
    POSITION_SENSOR_ANGLE1_INIT_GAIN_0D          = 0x0D, ///< Typ: ts[us] * 80.063
    POSITION_SENSOR_ANGLE1_INIT_GAIN_0E          = 0x0E, ///< Typ: ts[us] * 95.212
    POSITION_SENSOR_ANGLE1_INIT_GAIN_0F          = 0x0F, ///< Typ: ts[us] * 113.227
    POSITION_SENSOR_ANGLE1_INIT_GAIN_10          = 0x10, ///< Typ: ts[us] * 134.65
    POSITION_SENSOR_ANGLE1_INIT_GAIN_11          = 0x11, ///< Typ: ts[us] * 160.127
    POSITION_SENSOR_ANGLE1_INIT_GAIN_12          = 0x12, ///< Typ: ts[us] * 190.424
    POSITION_SENSOR_ANGLE1_INIT_GAIN_13          = 0x13, ///< Typ: ts[us] * 226.453
    POSITION_SENSOR_ANGLE1_INIT_GAIN_14          = 0x14, ///< Typ: ts[us] * 269.3
    POSITION_SENSOR_ANGLE1_INIT_GAIN_15          = 0x15, ///< Typ: ts[us] * 320.253
    POSITION_SENSOR_ANGLE1_INIT_GAIN_16          = 0x16, ///< Typ: ts[us] * 380.847
    POSITION_SENSOR_ANGLE1_INIT_GAIN_17          = 0x17, ///< Typ: ts[us] * 452.907
    POSITION_SENSOR_ANGLE1_INIT_GAIN_18          = 0x18, ///< Typ: ts[us] * 538.696
    POSITION_SENSOR_ANGLE1_INIT_GAIN_19          = 0x19, ///< Typ: ts[us] * 640.506
    POSITION_SENSOR_ANGLE1_INIT_GAIN_1A          = 0x1A, ///< Typ: ts[us] * 781.694
    POSITION_SENSOR_ANGLE1_INIT_GAIN_1B          = 0x1B, ///< Typ: ts[us] * 905.813
    POSITION_SENSOR_ANGLE1_INIT_GAIN_1C_RESERVED = 0x1C, ///< Reserved gain setting, must not be used
    POSITION_SENSOR_ANGLE1_INIT_GAIN_1D_RESERVED = 0x1D, ///< Reserved gain setting, must not be used
    POSITION_SENSOR_ANGLE1_INIT_GAIN_1E_RESERVED = 0x1E, ///< Reserved gain setting, must not be used
    POSITION_SENSOR_ANGLE1_INIT_GAIN_1F_RESERVED = 0x1F  ///< Reserved gain setting, must not be used
} position_sensor_angle1_init_gain_t;

/* PRQA S 1710 -- */

/** Enumeration for enabling or disabling Automatic Gain Control (AGC) for angle1 in position sensors. */
typedef enum e_position_sensor_angle1_agc_en                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_AGC_EN_DISABLE = 0,                    ///< AGC main loop is disabled; runs in passive (monitor only) mode if en_intgr_chng=0
    POSITION_SENSOR_ANGLE1_AGC_EN_ENABLE  = 1                     ///< AGC main loop is enabled
} position_sensor_angle1_agc_en_t;

/** Enumeration for configuring offset percentages in position sensor lower limit settings. */
typedef enum e_position_sensor_msc_llmt_offs_pc                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_0_PERCENTS    = 0,           ///< Offset 0%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_1P2_PERCENTS  = 1,           ///< Offset 1.2%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_2P4_PERCENTS  = 2,           ///< Offset 2.4%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_3P6_PERCENTS  = 3,           ///< Offset 3.6%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_4P8_PERCENTS  = 4,           ///< Offset 4.8%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_6_PERCENTS    = 5,           ///< Offset 6%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_7P2_PERCENTS  = 6,           ///< Offset 7.2%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_8P4_PERCENTS  = 7,           ///< Offset 8.4%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_9P6_PERCENTS  = 8,           ///< Offset 9.6%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_10P8_PERCENTS = 9,           ///< Offset 10.8%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_12_PERCENTS   = 10,          ///< Offset 12%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_13P2_PERCENTS = 11,          ///< Offset 13.2%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_14P4_PERCENTS = 12,          ///< Offset 14.4%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_15P6_PERCENTS = 13,          ///< Offset 15.6%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_16P8_PERCENTS = 14,          ///< Offset 16.8%
    POSITION_SENSOR_MSC_LLMT_OFFS_PC_18_PERCENTS   = 15           ///< Offset 18%
} position_sensor_msc_llmt_offs_pc_t;

/** Enumeration for configuring offset percentages in position sensor ultra-limited settings. */
typedef enum e_position_sensor_msc_ulmt_offs_pc                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_0_PERCENTS    = 0,           ///< Offset 0%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_1P2_PERCENTS  = 1,           ///< Offset 1.2%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_2P4_PERCENTS  = 2,           ///< Offset 2.4%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_3P6_PERCENTS  = 3,           ///< Offset 3.6%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_4P8_PERCENTS  = 4,           ///< Offset 4.8%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_6_PERCENTS    = 5,           ///< Offset 6%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_7P2_PERCENTS  = 6,           ///< Offset 7.2%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_8P4_PERCENTS  = 7,           ///< Offset 8.4%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_9P6_PERCENTS  = 8,           ///< Offset 9.6%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_10P8_PERCENTS = 9,           ///< Offset 10.8%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_12_PERCENTS   = 10,          ///< Offset 12%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_13P2_PERCENTS = 11,          ///< Offset 13.2%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_14P4_PERCENTS = 12,          ///< Offset 14.4%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_15P6_PERCENTS = 13,          ///< Offset 15.6%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_16P8_PERCENTS = 14,          ///< Offset 16.8%
    POSITION_SENSOR_MSC_ULMT_OFFS_PC_18_PERCENTS   = 15           ///< Offset 18%
} position_sensor_msc_ulmt_offs_pc_t;

/** Enumeration for configuring angle hysteresis levels in position sensors, specified in LSB increments. */
typedef enum e_position_sensor_angle_hyst                         /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_HYST_NO_HYST = 0,                             ///< No hysteresis
    POSITION_SENSOR_HYST_1X16LSB = 1,                             ///< Hysteresis of 16 LSB
    POSITION_SENSOR_HYST_2X16LSB = 2,                             ///< Hysteresis of 32 LSB
    POSITION_SENSOR_HYST_3X16LSB = 3,                             ///< Hysteresis of 48 LSB
    POSITION_SENSOR_HYST_4X16LSB = 4,                             ///< Hysteresis of 64 LSB
    POSITION_SENSOR_HYST_5X16LSB = 5,                             ///< Hysteresis of 80 LSB
    POSITION_SENSOR_HYST_6X16LSB = 6,                             ///< Hysteresis of 96 LSB
    POSITION_SENSOR_HYST_7X16LSB = 7                              ///< Hysteresis of 112 LSB
} position_sensor_angle_hyst_t;

/** Enumeration for configuring linearisation options for position sensors. */
typedef enum e_position_sensor_lin_cfg                            /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_LIN_CFG_DISABLE = 0,                          ///< Disable linearisation
    POSITION_SENSOR_LIN_CFG_16POINT = 21                          ///< 16 points
} position_sensor_lin_cfg_t;

/** Enumeration for configuring automatic amplitude and offset compensation modes for angle1. */
typedef enum e_position_sensor_angle1_auto_comp                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_AUTO_COMP_DISABLE                 = 0, ///< Disable Amplitude correction for PC
    POSITION_SENSOR_ANGLE1_AUTO_COMP_STAT_AMP_CORR_AC_PC     = 1, ///< Static amplitude correction for PC
    POSITION_SENSOR_ANGLE1_AUTO_COMP_DYN_STAT_AMP_CORR_AC_PC = 2, ///< Dynamic amplitude amplitude and offset calculation and correction for PC
    POSITION_SENSOR_ANGLE1_AUTO_COMP_DYN_AMP_CORR_PC         = 3  ///< Dynamic amplitude correction for PC
} position_sensor_angle1_auto_comp_t;

/** Enumeration for configuring the automatic compensation filter depth for angle1 measurement. */
typedef enum e_position_sensor_angle1_auto_comp_filter            /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_DEPTH_4_MAF  = 0,     ///< Averaging every 4 measurements
    POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_DEPTH_8_MAF  = 1,     ///< Averaging every 8 measurements
    POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_DEPTH_16_MAF = 2,     ///< Averaging every 16 measurements
    POSITION_SENSOR_ANGLE1_AUTO_COMP_FILTER_DEPTH_32_MAF = 3      ///< Averaging every 32 measurements
} position_sensor_angle1_auto_comp_filter_t;

/** Enumeration for enabling or disabling the angle1 direction inversion in position sensors. */
typedef enum e_position_sensor_angle1_direction                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_DIRECTION_DISABLE = 0,                 ///< Disabled
    POSITION_SENSOR_ANGLE1_DIRECTION_ENABLE  = 1                  ///< Enabled
} position_sensor_angle1_direction_t;

/** Enumeration for enabling or disabling the low-pass filter for angle1 measurement in position sensors. */
typedef enum e_position_sensor_angle1_filter_en                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_FILTER_EN_DISABLE = 1,                 ///< Disabled
    POSITION_SENSOR_ANGLE1_FILTER_EN_ENABLE  = 0                  ///< Enabled
} position_sensor_angle1_filter_en_t;

/** Enumeration for configuring the filter depth for angle1 measurement in position sensors. */
typedef enum e_position_sensor_angle1_filter_depth                /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_1_LPF_PC = 0,             ///< Divide by 2
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_2_LPF_PC = 1,             ///< Divide by 4
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_3_LPF_PC = 2,             ///< Divide by 8
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_4_LPF_PC = 3,             ///< Divide by 16
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_5_LPF_PC = 4,             ///< Divide by 32
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_6_LPF_PC = 5,             ///< Divide by 64
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_7_LPF_PC = 6,             ///< Divide by 128
    POSITION_SENSOR_ANGLE1_FILTER_DEPTH_8_LPF_PC = 7              ///< Divide by 256
} position_sensor_angle1_filter_depth_t;

/** Enumeration for setting the full-scale percentage for linearisation coefficient Y at 360 degrees. */
typedef enum e_position_sensor_lin_coeff_y_360                    /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_LIN_COEFF_Y_360_0   = 1,                      ///< 0% FS for linearisation coefficient Y
    POSITION_SENSOR_LIN_COEFF_Y_360_100 = 0                       ///< 100% FS for linearisation coefficient Y
} position_sensor_lin_coeff_y_360_t;

/** Enumeration for setting the full-scale percentage for linearisation coefficient Y. */
typedef enum e_position_sensor_lin_coeff_y_0                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_LIN_COEFF_Y_0_0   = 1,                        ///< 0% FS for linearisation coefficient Y
    POSITION_SENSOR_LIN_COEFF_Y_0_100 = 0                         ///< 100% FS for linearisation coefficient Y
} position_sensor_lin_coeff_y_0_t;

/** Enumeration for enabling or disabling the position sensor digital clamp functionality. */
typedef enum e_position_sensor_dclamp_pc_dis                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_DCLAMP_PC_DIS_ENABLE  = 0,                    ///< Enable
    POSITION_SENSOR_DCLAMP_PC_DIS_DISABLE = 1                     ///< Disabled
} position_sensor_dclamp_pc_dis_t;

/** Enumeration for setting percentage limits for magnetic field ripple detection. */
typedef enum e_position_sensor_magn1_rpl_lim                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_MAGN1_RPL_LIM_10 = 0,                         ///< 16'd8 - 8% limit
    POSITION_SENSOR_MAGN1_RPL_LIM_12 = 1,                         ///< 16'd10 - 10% limit
    POSITION_SENSOR_MAGN1_RPL_LIM_14 = 2,                         ///< 16'd12 - 12% limit
    POSITION_SENSOR_MAGN1_RPL_LIM_16 = 3                          ///< 16'd14 - 14% limit
} position_sensor_magn1_rpl_lim_t;

/** Enumeration for enabling or disabling the ripple check feature in position sensors. */
typedef enum e_position_sensor_ripple_check                       /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_RIPPLE_CHECK_ENABLE  = 1,                     ///< Enable
    POSITION_SENSOR_RIPPLE_CHECK_DISABLE = 0                      ///< Disabled
} position_sensor_ripple_check_t;

/** Enumeration for configuring OUT2 drive strength settings for Open Drain. */
typedef enum e_position_sensor_out2_i2c                           /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_OUT2_I2C_DIS = 0,                             ///< OUT2 Drive Strength for Open Drain Disabled
    POSITION_SENSOR_OUT2_I2C_EN  = 1                              ///< OUT2 Drive Strength for Open Drain Enabled
} position_sensor_out2_i2c_t;

/** Enumeration for configuring the OUT2 discharge current settings in microamps. */
typedef enum e_position_sensor_e_out2_dis_ua                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_E_OUT2_DIS_UA_30UA  = 0,                      ///< 30UA
    POSITION_SENSOR_E_OUT2_DIS_UA_30UA3 = 1,                      ///< 30UA3
    POSITION_SENSOR_E_OUT2_DIS_UA_150UA = 2,                      ///< 150UA
    POSITION_SENSOR_E_OUT2_DIS_UA_75UA  = 3                       ///< 75UA
} position_sensor_e_out2_dis_ua_t;

/** Enumeration for configuring bias current settings based on output mode for position sensors. */
typedef enum e_position_sensor_aout_bias_set_cfg                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_AOUT_BIAS_SET_CFG_G5UA_L20UA  = 0,            ///< 20uA - Use for Analog Output mode
    POSITION_SENSOR_AOUT_BIAS_SET_CFG_G10UA_L30UA = 1,            ///< 30uA - Use for Analog Output (better EMC immunity)
    POSITION_SENSOR_AOUT_BIAS_SET_CFG_G20UA_L40UA = 2,            ///< 40uA - Use for Digital Modes (OD/PP)
    POSITION_SENSOR_AOUT_BIAS_SET_CFG_G40UA_L60UA = 3             ///< 60uA - Use for SENT mode
} position_sensor_aout_bias_set_cfg_t;

/** Enumeration for SENT tick time configuration or Analog Output selection. */
typedef enum e_position_sensor_dac_filt_ctrl_cfg                  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_DAC_FILT_CTRL_CFG_SENT_1P5US      = 0,        ///< SENT tick_time = 1.5us
    POSITION_SENSOR_DAC_FILT_CTRL_CFG_SENT_3US        = 1,        ///< SENT tick_time = 3us
    POSITION_SENSOR_DAC_FILT_CTRL_CFG_RSVD            = 2,        ///< Reserved value, must not be used
    POSITION_SENSOR_DAC_FILT_CTRL_CFG_SENT_6US_ANAOUT = 3         ///< SENT tick_time = 6us or Analog Output
} position_sensor_dac_filt_ctrl_cfg_t;

/** Enumeration for enabling or disabling the strap for angle1 measurement. */
typedef enum E_position_sensor_angle1_en_strap                    /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_EN_STRAP_DIS = 0,                      ///< Strap disabled for angle1 measurement
    POSITION_SENSOR_ANGLE1_EN_STRAP_EN  = 1                       ///< Strap enabled for angle1 measurement
} position_sensor_angle1_en_strap_t;

/** Enumeration for the source strap configuration of angle1. */
typedef enum e_position_sensor_angle1_strap_src                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    POSITION_SENSOR_ANGLE1_STRAP_SRC_DIS = 0,                     ///< Source strap disabled for angle1
    POSITION_SENSOR_ANGLE1_STRAP_SRC_EN  = 1                      ///< Source strap enabled for angle1
} position_sensor_angle1_strap_src_t;

/* Union defining the structure for an I2C read frame request, including command CRC, register and device address. */
/* PRQA S 0750 ++ # Advisory R-19.2 */
typedef union u_position_sensor_i2c_read_frame_request   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    struct
    {
        uint16_t REG;                                    ///< Register address to write
        uint8_t  devAddr;                                ///< Device I2C address
    } fields;

    uint8_t cmdData[3];                                  ///< Split byte representation of data
} position_sensor_i2c_read_frame_request_t;

/** Type definition for a read data frame, includes data and device address */
typedef union  u_position_sensor_i2c_read_frame_response /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    struct
    {
        uint16_t DATA;                                   ///< Sensor data value
    };                                                   /* PRQA S 0660 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    struct
    {
        uint8_t dataData[2];                             ///< Split byte representation of sensor data
    };                                                   /* PRQA S 0660 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t data[3];                                     ///< Combined byte array for sensor data
} position_sensor_i2c_read_frame_response_t;

/** Type definition for a write data frame, includes data and device address */
typedef union u_position_sensor_i2c_write_data_frame     /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    struct
    {
        uint16_t DATA;                                   ///< Data to write to sensor register
        uint8_t  devAddr;                                ///< Device I2C address
    }       fields;
    uint8_t dataData[2];                                 ///< Split byte representation of data
} position_sensor_i2c_write_data_frame_t;

/** Type definition for a write command frame, includes register address and device address. */
typedef union u_position_sensor_i2c_write_command_frame  /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    struct
    {
        uint16_t REG;                                    ///< Register address to write
        uint8_t  devAddr;                                ///< Device I2C address
    }       fields;
    uint8_t cmdData[3];                                  ///< Command data combining register and device address
} position_sensor_i2c_write_command_frame_t;

/* PRQA S 0750 -- */
/** Position sensor instance control structure. */
typedef struct st_position_sensor_instance_ctrl                                        /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    position_sensor_cfg_t const * p_cfg;                                               ///< Pointer to the configuration structure
    uint32_t open;                                                                     ///< Flag to determine if the device is open
    uint32_t setNVMcfg;                                                                ///< Flag to determine if the device is open
    volatile i2c_master_event_t i2c_callback_event;                                    ///< Variable used to check the event status
} position_sensor_instance_ctrl_t;

/** POSITION_SENSOR extended configuration */
typedef struct st_position_sensor_extended_cfg                                         /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    position_sensor_out2_i2c_t        position_sensor_output_driver_i2c;               ///< Position sensor output driver I2C configuration
    position_sensor_e_addr_strp_t     position_sensor_trap;                            ///< Position sensor trap address configuration
    position_sensor_uart_auto_adapt_t position_sensor_adapt;                           ///< UART auto adapt configuration for sensor
    position_sensor_pwm_prescaler_t   position_sensor_pwm_prescaler;                   ///< PWM prescaler settings
    position_sensor_pwmo_freq_t       position_sensor_pwmo_freq;                       ///< PWM output frequency configuration
    position_sensor_pwmo_mode_t       position_sensor_pwmo_mode;                       ///< PWM output mode selection
    position_sensor_pwmo_pol_sel_t    position_sensor_pwmo_pol_sel;                    ///< PWM output polarity selection
    position_sensor_pwmo_res_sel_t    position_sensor_pwmo_res_sel;                    ///< PWM output resolution selection
    position_sensor_pwm_diag_cfg_t    position_sensor_pwm_diag_cfg;                    ///< Diagnostics configuration for PWM
    position_sensor_tick_prescale_t   position_sensor_tick_prescale;                   ///< Tick prescaler configuration
    position_sensor_sp_cfg_t          position_sensor_sp_cfg;                          ///< SP configuration for the sensor
    position_sensor_crc_calc_sel_t    position_sensor_crc_calc_sel;                    ///< CRC calculation selection
    uint16_t position_sensor_pause_ticks;                                              ///< Number of pause ticks
    position_sensor_pause_cfg_t       position_sensor_pause_cfg;                       ///< Configuration for sensor pause
    position_sensor_sp_iter_sel_t     position_sensor_sp_iter_sel;                     ///< SP iteration selection
    position_sensor_crc_w_sts_nibb_t  position_sensor_crc_w_sts_nibb;                  ///< CRC status nibble
    position_sensor_pol_sel_t         position_sensor_pol_sel;                         ///< Polarity selection
    position_sensor_fst_chnl_cfg_t    position_sensor_fst_chnl_cfg;                    ///< First channel configuration
    position_sensor_rx_emc_filt_cfg_t position_sensor_rx_emc_filt_cfg;                 ///< EMC filter configuration for RX
    uint16_t position_sensor_lc_oscillator;                                            ///< LC Oscillator settings
    uint16_t position_sensor_frequency_lower;                                          ///< Frequency lower bound
    uint16_t position_sensor_frequency_upper;                                          ///< Frequency upper bound
    position_sensor_fdt_cfg_t          position_sensor_fdt_cfg;                        ///< FDT configuration
    position_sensor_vdd_cfg_t          position_sensor_vdd_cfg;                        ///< VDD configuration
    position_sensor_cyber_lock_t       position_sensor_cyber_lock;                     ///< Cyber lock settings
    position_sensor_msc_filt_coil1_t   position_sensor_msc_filt_coil1;                 ///< Filter settings for coil 1
    position_sensor_msc_coil1_en_t     position_sensor_msc_coil1_en;                   ///< Enable settings for coil 1
    position_sensor_angle1_init_gain_t position_sensor_angle1_init_gain;               ///< Initial gain for angle 1
    position_sensor_angle1_agc_en_t    position_sensor_angle1_agc_en;                  ///< Angle 1 AGC enable
    uint16_t position_sensor_offset_cos;                                               ///< COS offset value
    uint16_t position_sensor_offset_sin;                                               ///< SIN offset value
    position_sensor_msc_ulmt_offs_pc_t        position_sensor_msc_ulmt_offs_pc;        ///< Upper limit offset in percent
    position_sensor_msc_llmt_offs_pc_t        position_sensor_msc_llmt_offs_pc;        ///< Lower limit offset in percent
    position_sensor_angle_hyst_t              position_sensor_angle_hyst;              ///< Angle hysteresis settings
    position_sensor_lin_cfg_t                 position_sensor_lin_cfg;                 ///< Linear configuration
    position_sensor_angle1_auto_comp_t        position_sensor_angle1_auto_comp;        ///< Auto compensation for angle 1
    position_sensor_angle1_auto_comp_filter_t position_sensor_angle1_auto_comp_filter; ///< Auto compensation filter settings
    position_sensor_angle1_direction_t        position_sensor_angle1_direction;        ///< Direction setting for angle 1
    position_sensor_angle1_filter_en_t        position_sensor_angle1_filter_en;        ///< Filter enable for angle 1
    position_sensor_angle1_filter_depth_t     position_sensor_angle1_filter_depth;     ///< Filter depth for angle 1
    position_sensor_lin_coeff_y_360_t         position_sensor_lin_coeff_y_360;         ///< Linear coefficient Y at 360 degrees
    position_sensor_lin_coeff_y_0_t           position_sensor_lin_coeff_y_0;           ///< Linear coefficient Y at 0 degrees
    position_sensor_dclamp_pc_dis_t           position_sensor_dclamp_pc_dis;           ///< Disable clamp in percent
    position_sensor_magn1_rpl_lim_t           position_sensor_magn1_rpl_lim;           ///< Ripple limit for magnet 1
    position_sensor_ripple_check_t            position_sensor_magn1_rpl_en;            ///< Ripple check enable
    uint16_t position_sensor_coefficient_value_sin;                                    ///< SIN coefficient value
    uint16_t position_sensor_coefficient_value_cos;                                    ///< COS coefficient value
    position_sensor_angle1_en_strap_t  position_sensor_angle1_en_strap;                ///< Enable strap settings for angle 1
    position_sensor_angle1_strap_src_t position_sensor_angle1_strap_src;               ///< Strap source for angle 1
    uint16_t                            position_sensor_clamp_level_high;              ///< High clamp level
    uint16_t                            position_sensor_clamp_level_low;               ///< Low clamp level
    uint16_t                            position_sensor_pra_high;                      ///< High PRA settings
    uint16_t                            position_sensor_pra_low;                       ///< Low PRA settings
    position_sensor_e_uart_t            position_sensor_output_driver_uart;            ///< UART output driver configuration
    position_sensor_e_out2_dis_ua_t     position_sensor_e_out2_dis_ua;                 ///< Disable UA setting for out2
    position_sensor_aout_bias_set_cfg_t position_sensor_aout_bias_set;                 ///< Bias set configuration for AOUT
    position_sensor_dac_filt_ctrl_cfg_t position_sensor_dac_filt_ctrl;                 ///< DAC filter control configuration
    uint16_t                            position_sensor_magnutide_upper_limit;         ///< Upper limit for magnet magnitude
    uint16_t                            position_sensor_magnutide_lower_limit;         ///< Lower limit for magnet magnitude
    uint16_t                            position_sensor_cust_id0;                      ///< Custom ID 0
    uint16_t                            position_sensor_cust_id1;                      ///< Custom ID 1
    uint16_t                            position_sensor_cust_id2;                      ///< Custom ID 2
} position_sensor_extended_cfg_t;

/** POSITION_SENSOR register map */
typedef enum e_position_sensor_register_map                                            /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    SENSOR_CTRL_REG_IO_CFG0              = 0x0000,                                     ///< IO configuration register 0
    SENSOR_CTRL_REG_IO_CFG1              = 0x0002,                                     ///< IO configuration register 1
    SENSOR_CTRL_REG_PWMIO_CFG            = 0x0004,                                     ///< PWM and IO config register
    SENSOR_CTRL_REG_SENT_CFG0            = 0x0006,                                     ///< SENT configuration register 0
    SENSOR_CTRL_REG_SENT_CFG1            = 0x0008,                                     ///< SENT configuration register 1
    SENSOR_CTRL_REG_SENT_CFG2            = 0x000A,                                     ///< SENT configuration register 2
    SENSOR_CTRL_REG_IRQ_EN0              = 0x000C,                                     ///< IRQ enable register 0
    SENSOR_CTRL_REG_IRQ_EN1              = 0x000E,                                     ///< IRQ enable register 1
    SENSOR_CTRL_REG_IRQ_EN2              = 0x0010,                                     ///< IRQ enable register 2
    SENSOR_CTRL_REG_IRQ_EN3              = 0x0012,                                     ///< IRQ enable register 3
    SENSOR_CTRL_REG_IRQ_EN4              = 0x0014,                                     ///< IRQ enable register 4
    SENSOR_CTRL_REG_LC_OSC_CFG           = 0x0016,                                     ///< LC oscillator configuration
    SENSOR_CTRL_REG_LC_OSC_FRQ_LL        = 0x0018,                                     ///< LC oscillator low frequency limit
    SENSOR_CTRL_REG_LC_OSC_FRQ_UL        = 0x001A,                                     ///< LC oscillator upper frequency limit
    SENSOR_CTRL_REG_SYS_CFG0             = 0x001C,                                     ///< System configuration register 0
    SENSOR_CTRL_REG_SYS_CFG1             = 0x001E,                                     ///< System configuration register 1
    SENSOR_CTRL_REG_ANGLE1_AGC           = 0x0020,                                     ///< Angle1 AGC (Automatic Gain Control)
    SENSOR_CTRL_REG_ANGLE1_COIL_OFFS     = 0x0024,                                     ///< Coil offset compensation for angle1
    SENSOR_CTRL_REG_AGC_MSC_CFG          = 0x002C,                                     ///< AGC and MSC configuration
    SENSOR_CTRL_REG_DATA_PATH_CTRL0      = 0x002E,                                     ///< Data path control 0
    SENSOR_CTRL_REG_DATA_PATH_CTRL1      = 0x0030,                                     ///< Data path control 1
    SENSOR_CTRL_REG_DATA_PATH_CTRL2      = 0x0032,                                     ///< Data path control 2
    SENSOR_CTRL_REG_AMPL_CORR_SIN_ANGLE1 = 0x0034,                                     ///< Sine amplitude correction for angle1
    SENSOR_CTRL_REG_AMPL_CORR_COS_ANGLE1 = 0x0036,                                     ///< Cosine amplitude correction for angle1
    SENSOR_CTRL_REG_ZERO_POS_ANGLE1      = 0x003C,                                     ///< Zero position adjustment for angle1
    SENSOR_CTRL_REG_LIN_X01_X02          = 0x0040,                                     ///< Linearization point X01 X02
    SENSOR_CTRL_REG_LIN_X02_X03          = 0x0042,                                     ///< Linearization point X02 X03
    SENSOR_CTRL_REG_LIN_X03_X04          = 0x0044,                                     ///< Linearization point X03 X04
    SENSOR_CTRL_REG_LIN_X05_X06          = 0x0046,                                     ///< Linearization point X05 X06
    SENSOR_CTRL_REG_LIN_X06_X07          = 0x0048,                                     ///< Linearization point X06 X07
    SENSOR_CTRL_REG_LIN_X07_X08          = 0x004A,                                     ///< Linearization point X07 X08
    SENSOR_CTRL_REG_LIN_X09_X10          = 0x004C,                                     ///< Linearization point X09 X10
    SENSOR_CTRL_REG_LIN_X10_X11          = 0x004E,                                     ///< Linearization point X10 X11
    SENSOR_CTRL_REG_LIN_X11_X12          = 0x0050,                                     ///< Linearization point X11 X12
    SENSOR_CTRL_REG_LIN_X13_X14          = 0x0052,                                     ///< Linearization point X13 X14
    SENSOR_CTRL_REG_LIN_X14_X15          = 0x0054,                                     ///< Linearization point X14 X15
    SENSOR_CTRL_REG_LIN_X15_X16          = 0x0056,                                     ///< Linearization point X15 X16
    SENSOR_CTRL_REG_LIN_Y01_Y02          = 0x0058,                                     ///< Linearization point Y01 Y02
    SENSOR_CTRL_REG_LIN_Y02_Y03          = 0x005A,                                     ///< Linearization point Y02 Y03
    SENSOR_CTRL_REG_LIN_Y03_Y04          = 0x005C,                                     ///< Linearization point Y03 Y04
    SENSOR_CTRL_REG_LIN_Y05_Y06          = 0x005E,                                     ///< Linearization point Y05 Y06
    SENSOR_CTRL_REG_LIN_Y06_Y07          = 0x0060,                                     ///< Linearization point Y06 Y07
    SENSOR_CTRL_REG_LIN_Y07_Y08          = 0x0062,                                     ///< Linearization point Y07 Y08
    SENSOR_CTRL_REG_LIN_Y09_Y10          = 0x0064,                                     ///< Linearization point Y09 Y10
    SENSOR_CTRL_REG_LIN_Y10_Y11          = 0x0066,                                     ///< Linearization point Y10 Y11
    SENSOR_CTRL_REG_LIN_Y11_Y12          = 0x0068,                                     ///< Linearization point Y11 Y12
    SENSOR_CTRL_REG_LIN_Y13_Y14          = 0x006A,                                     ///< Linearization point Y13 Y14
    SENSOR_CTRL_REG_LIN_Y14_Y15          = 0x006C,                                     ///< Linearization point Y14 Y15
    SENSOR_CTRL_REG_LIN_Y15_Y16          = 0x006E,                                     ///< Linearization point Y15 Y16
    SENSOR_CTRL_REG_AOUT_DIGOUT_CFG0     = 0x0070,                                     ///< Analog/Digital output config 0
    SENSOR_CTRL_REG_AOUT_CFG1            = 0x0072,                                     ///< Analog output config 1
    SENSOR_CTRL_REG_PRA_HIGH             = 0x0074,                                     ///< PRA high byte
    SENSOR_CTRL_REG_PRA_LOW              = 0x0076,                                     ///< PRA low byte
    SENSOR_CTRL_REG_AFE_ADC_HK_CFG       = 0x007A,                                     ///< AFE ADC housekeeping config
    SENSOR_CTRL_REG_AFE_REF_MAGN_UL      = 0x007C,                                     ///< AFE reference magnitude upper limit
    SENSOR_CTRL_REG_AFE_REF_MAGN_LL      = 0x007E,                                     ///< AFE reference magnitude lower limit
    SENSOR_CTRL_REG_CUST_ID0             = 0x0080,                                     ///< Customer ID 0
    SENSOR_CTRL_REG_CUST_ID1             = 0x0082,                                     ///< Customer ID 1
    SENSOR_CTRL_REG_CUST_ID2             = 0x0084,                                     ///< Customer ID 2
    SENSOR_CTRL_REG_USRCRC               = 0x008E,                                     ///< User CRC over customer address space
    SENSOR_CTRL_ANGLE1              = 0x026A,                                          ///< Magnitude of angle1
    SENSOR_CTRL_ANGLE1_GAIN         = 0x028E,                                          ///< Current (Corrected) gain value for angle1
    SENSOR_CTRL_DATA_PATH_CTRLO     = 0x0212,                                          ///< Data path control register 0 (SR)
    SENSOR_CTRL_SRB_ZERO_POS_ANGLE1 = 0x0220,                                          ///< Zero position adjustment for angle1 (SRB)
    SENSOR_CTRL_PM_MODE             = 0x0606                                           ///< Prog mode
} position_sensor_register_map_t;                                                      /* PRQA S 1535 # DP_MSR_R-2.3_UC1 */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern position_sensor_api_t const g_position_sensor_api;

/** @endcond */

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_POSITION_SENSOR_Open(position_sensor_ctrl_t * const p_api_ctrl, position_sensor_cfg_t const * const p_cfg);
fsp_err_t RM_POSITION_SENSOR_Close(position_sensor_ctrl_t * const p_api_ctrl);
fsp_err_t RM_POSITION_SENSOR_PerformI2CWrite(position_sensor_ctrl_t * const p_api_ctrl,
                                             const uint8_t * const          p_src,
                                             uint32_t const                 bytes,
                                             bool const                     restart);
fsp_err_t RM_POSITION_SENSOR_PerformI2CRead(position_sensor_ctrl_t * const p_api_ctrl,
                                            uint8_t * const                p_reg,
                                            const uint8_t * const          p_src);
fsp_err_t RM_POSITION_SENSOR_NVM_Configuration(position_sensor_ctrl_t * const p_api_ctrl);
fsp_err_t RM_POSITION_SENSOR_ReadPosition(position_sensor_ctrl_t * const p_api_ctrl,
                                          uint16_t                     * p_angle,
                                          uint16_t                     * p_angle_gain);
fsp_err_t RM_POSITION_SENSOR_SetZeroPosition(position_sensor_ctrl_t * const p_api_ctrl);
fsp_err_t RM_POSITION_SENSOR_SetLinearization(position_sensor_ctrl_t * const p_api_ctrl,
                                              uint16_t                     * p_sensor_x,
                                              uint16_t                     * p_sensor_y);

/*******************************************************************************************************************//**
 * @} (end addtogroup POSITION_SENSOR)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_POSITION_SENSOR_H */
