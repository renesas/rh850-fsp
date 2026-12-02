/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_180_DRIVER_H
#define RM_MOTOR_180_DRIVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_ioport.h"
#include "rm_motor_180_driver_cfg.h"
#include "rm_motor_180_driver_api.h"
#include "r_pic.h"

#if (1U == BSP_FEATURE_ADCJ_HWIP_SUPPORT)
 #include "r_adcj.h"
#endif

#if (1U == BSP_FEATURE_ADCK_HWIP_SUPPORT)
 #include "r_adck.h"
#endif

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
 #include "r_tsg3.h"
#endif
#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
 #include "r_taud_three_phase.h"
#endif

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** 180 driver active flag */
typedef enum  e_motor_180_driver_status   /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_DRIVER_STATUS_INACTIVE = 0, ///< 180 driver status inactive
    MOTOR_180_DRIVER_STATUS_ACTIVE   = 1  ///< 180 driver status active
} motor_180_driver_status_t;

/** 180 degree control type */
typedef enum  e_motor_180_driver_type     /* PRQA S 1536 # Advisory R-2.4 */
{
    MOTOR_180_DRIVER_TYPE_SENSORLESS = 0, ///< 180 degree sensorless control
    MOTOR_180_DRIVER_TYPE_HALL       = 1  ///< 180 degree hall control
} motor_180_driver_type_t;

/** Modulation parameter */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_driver_modulation /* PRQA S 1536 # Advisory R-2.4 */
{
    float f4_vdc;                             ///< Main line voltage (VDC) (V)
    float f4_max_duty;                        ///< Maximum duty cycle
    float f4_min_duty;                        ///< Minimum duty cycle
    float f4_neutral_duty;                    ///< Duty cycle that represents 0 (V)
} motor_180_driver_modulation_t;

/* PRQA S 5209 -- */

/** Extended configurations for motor 180 driver */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_driver_extended_cfg                 /* PRQA S 1536 # Advisory R-2.4 */
{
    motor_180_driver_type_t motor_180_type;                     ///< 180 degree control type

    adc_channel_t iu_ad_ch;                                     ///< A/D channel for U phase current
    adc_channel_t iw_ad_ch;                                     ///< A/D channel for W phase current
    adc_channel_t vdc_ad_ch;                                    ///< A/D channel for main line voltage
    adc_channel_t vu_ad_ch;                                     ///< A/D channel for U phase voltage
    adc_channel_t vv_ad_ch;                                     ///< A/D channel for V phase voltage
    adc_channel_t vw_ad_ch;                                     ///< A/D channel for W phase voltage

    adc_group_mask_t adc_group;                                 ///< Used ADC scan group

    bsp_io_port_pin_t port_up;                                  ///< PWM output port Up
    bsp_io_port_pin_t port_un;                                  ///< PWM output port Un
    bsp_io_port_pin_t port_vp;                                  ///< PWM output port Vp
    bsp_io_port_pin_t port_vn;                                  ///< PWM output port Vn
    bsp_io_port_pin_t port_wp;                                  ///< PWM output port Wp
    bsp_io_port_pin_t port_wn;                                  ///< PWM output port Wn

    uint32_t u4_pwm_timer_freq;                                 ///< PWM timer frequency (MHz)
    uint32_t u4_pwm_carrier_freq;                               ///< PWM carrier frequency (KHz)
    uint32_t u4_deadtime;                                       ///< PWM dead time (Usec)

    float f_current_range;                                      ///< A/D current measure range (max current) (A)
    float f_vdc_range;                                          ///< A/D main line voltage measure range (max voltage) (V)
    float f_ad_resolution;                                      ///< A/D resolution
    float f_ad_current_offset;                                  ///< A/D offset (Center value)
    float f_ad_voltage_conversion;                              ///< A/D conversion level

    uint32_t u4_offset_calc_count;                              ///< Calculation counts for current offset

    motor_180_driver_modulation_t mod_param;                    ///< Modulation parameter

    /* Dead-time compensation parameters */
    float f_dt_comp_duty;                                       ///< Peak duty offset for dead-time compensation
    float f_dt_comp_i_thr;                                      ///< Current threshold [A] for full compensation

    adc_instance_t const * p_adc_instance;                      ///< Select ADC module instance
    pic_instance_t const * p_pic_instance;                      ///< Select PIC as internal signals trigger

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_three_phase_instance;       ///< Select TSG3 for Three Phase PWM output
#endif

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    three_phase_instance_t const * p_taud_three_phase_instance; ///< Select TAUD3P for Three Phase PWM output
#endif
} motor_180_driver_extended_cfg_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_180_driver_instance_ctrl             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                           ///< Used to determine if the channel is configured

    motor_180_driver_status_t u1_active;                     ///< Flag to set active/inactive the driver control

    uint32_t u4_carrier_base;                                ///< PWM carrier base counts
    uint32_t u4_deadtime_count;                              ///< Dead time counts

    float f_iu_ad;                                           ///< U phase current (A)
    float f_iw_ad;                                           ///< W phase current (A)
    float f_vdc_ad;                                          ///< Main line voltage (V)

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    float f_refu;                                            ///< Calculated U phase output voltage (V)
    float f_refv;                                            ///< Calculated V phase output voltage (V)
    float f_refw;                                            ///< Calculated W phase output voltage (V)

    /* PRQA S 1710 -- */

    float f_vu_ad;                                           ///< U phase voltage (V)
    float f_vv_ad;                                           ///< V phase voltage (V)
    float f_vw_ad;                                           ///< W phase voltage (V)

    /* for current offset calculation */
    motor_180_driver_flag_offset_calc_t u1_flag_offset_calc; ///< The flag represents that the offset measurement is finished
    uint32_t u4_offset_calc_times;                           ///< Calculation times for current offset
    float    f_offset_iu;                                    ///< U phase current offset value (A)
    float    f_offset_iw;                                    ///< W phase current offset value (A)
    float    f_sum_iu_ad;                                    ///< U phase current summation value to calculate offset (A)
    float    f_sum_iw_ad;                                    ///< W phase current summation value to calculate offset (A)
    float    f_offset_vu;                                    ///< U phase voltage offset value (V)
    float    f_offset_vv;                                    ///< V phase voltage offset value (V)
    float    f_offset_vw;                                    ///< W phase voltage offset value (V)
    float    f_offset_off_vu;                                ///< U phase off voltage offset value (V)
    float    f_offset_off_vv;                                ///< V phase off voltage offset value (V)
    float    f_offset_off_vw;                                ///< W phase off voltage offset value (V)
    float    f_sum_vu_ad;                                    ///< U phase voltage summation value to calculate offset (V)
    float    f_sum_vv_ad;                                    ///< V phase voltage summation value to calculate offset (V)
    float    f_sum_vw_ad;                                    ///< W phase voltage summation value to calculate offset (V)

    uint32_t u4_up_peripheral_cfg;                           ///< I/O port configuration for Up peripheral functions
    uint32_t u4_un_peripheral_cfg;                           ///< I/O port configuration for Un peripheral functions
    uint32_t u4_vp_peripheral_cfg;                           ///< I/O port configuration for Vp peripheral functions
    uint32_t u4_vn_peripheral_cfg;                           ///< I/O port config for Vn peripheral functions
    uint32_t u4_wp_peripheral_cfg;                           ///< I/O port configuration for Wp peripheral functions
    uint32_t u4_wn_peripheral_cfg;                           ///< I/O port configuration for Wn peripheral functions

    uint8_t u1_pins_in_peripheral_mode;                      ///< Flag to track PWM peripheral mode

    motor_180_driver_modulation_t  st_modulation;            ///< Modulation parameter
    motor_180_driver_cfg_t const * p_cfg;                    ///< Pointer of configuration structure

    /* For ADC callback */
    adc_callback_args_t   adc_callback_args;                 ///< For call ADC callbackSet function
    timer_callback_args_t timer_callback_args;               ///< For call timer callbackSet function
} motor_180_driver_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance */
extern const motor_180_driver_api_t g_motor_180_driver_on_motor_180_driver;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_Open(motor_180_driver_ctrl_t * const p_ctrl, motor_180_driver_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_180_DRIVER_Close(motor_180_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DRIVER_Run(motor_180_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DRIVER_Stop(motor_180_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DRIVER_Reset(motor_180_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DRIVER_PhaseVoltageSet(motor_180_driver_ctrl_t * const p_ctrl,
                                              float const                     u_voltage,  /* PRQA S 5209 # Advisory D-4.6 */
                                              float const                     v_voltage,  /* PRQA S 5209 # Advisory D-4.6 */
                                              float const                     w_voltage); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_180_DRIVER_PhasePatternSet(motor_180_driver_ctrl_t * const        p_ctrl,
                                              motor_180_driver_phase_pattern_t const pattern);

fsp_err_t RM_MOTOR_180_DRIVER_CurrentGet(motor_180_driver_ctrl_t * const           p_ctrl,
                                         motor_180_driver_current_status_t * const p_current_status);

fsp_err_t RM_MOTOR_180_DRIVER_CurrentOffsetCalc(motor_180_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_180_DRIVER_FlagCurrentOffsetGet(motor_180_driver_ctrl_t * const             p_ctrl,
                                                   motor_180_driver_flag_offset_calc_t * const p_flag_offset);

fsp_err_t RM_MOTOR_180_DRIVER_ParameterUpdate(motor_180_driver_ctrl_t * const      p_ctrl,
                                              motor_180_driver_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* RM_MOTOR_180_DRIVER_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_DRIVER)
 **********************************************************************************************************************/
