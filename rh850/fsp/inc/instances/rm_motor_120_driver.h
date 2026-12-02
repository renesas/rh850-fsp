/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_120_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_120_DRIVER_H
#define RM_MOTOR_120_DRIVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_ioport.h"
#include "rm_motor_120_driver_cfg.h"
#include "rm_motor_120_driver_api.h"
#include "r_pic.h"

#if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
 #include "r_adcj.h"
#else
 #include "r_adck.h"
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
 #include "r_tsg3.h"
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
 #include "r_taud_three_phase.h"
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
 #include "r_gtm.h"
 #include "r_gtm_spe.h"
 #include "r_gtm_tom.h"
 #include "r_gtm_tim.h"
 #if GTM_ATOM_ADTM_INSTANCE_USED
  #include "r_gtm_atom.h"
 #endif
#endif

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** List of used GTM sub-modules */
typedef enum e_motor_120_driver_gtm_submodule          /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_120_DRIVER_GTM_SUBMODULE_GTM          = 0U,  ///< r_gtm stack
    MOTOR_120_DRIVER_GTM_SUBMODULE_SPE          = 1U,  ///< r_gtm_spe stack
    MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U  = 2U,  ///< r_gtm_tom for phase U high
    MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_UN = 3U,  ///< r_gtm_tom for phase U low
    MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_V  = 4U,  ///< r_gtm_tom for phase V high
    MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_VN = 5U,  ///< r_gtm_tom for phase V low
    MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_W  = 6U,  ///< r_gtm_tom for phase W high
    MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_WN = 7U,  ///< r_gtm_tom for phase W low
    MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_U  = 8U,  ///< r_gtm_tim for detect pattern of phase U
    MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_V  = 9U,  ///< r_gtm_tim for detect pattern of phase V
    MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_W  = 10U, ///< r_gtm_tim for detect pattern of phase W
    MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U = 11U, ///< r_gtm_atom for setting pattern of TIM phase U
    MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V = 12U, ///< r_gtm_atom for setting pattern of TIM phase V
    MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W = 13U, ///< r_gtm_atom for setting pattern of TIM phase W
    MOTOR_120_DRIVER_GTM_SUBMODULE_NUMBER       = 14U, ///< Total number of GTM sub-modules
} motor_120_driver_gtm_submodule_t;                    /* PRQA S 1535 # Advisory R-2.3 */

/** 120 driver active flag */
typedef enum  e_motor_120_driver_status
{
    MOTOR_120_DRIVER_STATUS_INACTIVE = 0, ///< 120 driver status inactive
    MOTOR_120_DRIVER_STATUS_ACTIVE   = 1  ///< 120 driver status active
} motor_120_driver_status_t;

/** 120 degree control type */
typedef enum  e_motor_120_driver_type
{
    MOTOR_120_DRIVER_TYPE_SENSORLESS = 0, ///< 120 degree sensorless control
    MOTOR_120_DRIVER_TYPE_HALL       = 1  ///< 120 degree hall control
} motor_120_driver_type_t;

/** Modulation parameter */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_120_driver_modulation
{
    float f4_vdc;                      ///< Main line voltage (VDC) (V)
    float f4_max_duty;                 ///< Maximum duty cycle
    float f4_min_duty;                 ///< Minimum duty cycle
    float f4_neutral_duty;             ///< Neutral duty cycle value corresponding to 0[V] phase voltage output
} motor_120_driver_modulation_t;

/* PRQA S 5209 -- */

/** Rotation direction */
typedef enum  e_motor_120_dirver_rotation_direction
{
    MOTOR_120_DRIVER_ROTATION_DIRECTION_CW  = 0, ///< Clockwise
    MOTOR_120_DRIVER_ROTATION_DIRECTION_CCW = 1, ///< Counter clockwise
    MOTOR_120_DRIVER_ROTATION_DIRECTION_MAX = 2, ///< Maximum value
} motor_120_dirver_rotation_direction_t;

/** Extended configurations for motor 120 driver */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_120_driver_extended_cfg
{
    motor_120_driver_type_t motor_120_type;                     ///< 120 degree control type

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
    uint32_t u4_deadtime;                                       ///< PWM dead time (raw counts)

    float f_current_range;                                      ///< A/D current measure range (max current) (A)
    float f_vdc_range;                                          ///< A/D main line voltage measure range (max voltage) (V)
    float f_ad_resolution;                                      ///< A/D resolution
    float f_ad_current_offset;                                  ///< A/D offset (Center value)
    float f_ad_voltage_conversion;                              ///< A/D conversion level

    uint32_t u4_offset_calc_count;                              ///< Calculation counts for current offset

    motor_120_driver_modulation_t mod_param;                    ///< Modulation parameter

    adc_instance_t const * p_adc_instance;                      ///< Select ADC module instance
    pic_instance_t const * p_pic_instance;                      ///< Select PIC as internal signals trigger

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_three_phase_instance;       ///< Select TSG3 for Three Phase PWM output
    tsg3_extended_cfg_t    * tsg3_cpy_extended_cfg;             ///< Store copy of TSG3 extended config, used in switching mode HT-PWM and 120-DC
    timer_cfg_t            * tsg3_cpy_cfg;                      ///< Store copy of TSG3 config, used in switching mode HT-PWM and 120-DC

    timer_compare_match_t compare_register_used_1;              ///< Store which TSG3 compare registers used to control pattern duty
    timer_compare_match_t compare_register_used_2;              ///< Store which TSG3 compare registers used to control pattern duty in mode Complementary first 60 degree PWM
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    three_phase_instance_t const * p_taud_three_phase_instance; ///< Select TAUD3P for Three Phase PWM output
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    timer_instance_t const ** p_gtm_three_phase_instance;       ///< Select GTM Three Phase as extended PWM output option
#endif
} motor_120_driver_extended_cfg_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_120_driver_instance_ctrl
{
    uint32_t open;                                           ///< Used to determine if the channel is configured

    motor_120_driver_status_t u1_active;                     ///< Flag to set active/inactive the driver control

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
    motor_120_driver_flag_offset_calc_t u1_flag_offset_calc; ///< The flag represents that the offset measurement is finished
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

    /* Specific TSG3 driver control */
    uint32_t u4_duty_buffer;                                 ///< Store duty counts that is switched between compare_register_used_1 and compare_register_used_2
    uint8_t  u1_flag_switch;                                 ///< Flag to determine which compare register is set
    uint8_t  u1_previous_pattern;                            ///< Previous Hall pattern
    uint8_t  u1_current_pattern;                             ///< Current Hall pattern
    motor_120_dirver_rotation_direction_t u1_direction;      ///< Rotation direction of motor

    motor_120_driver_modulation_t  st_modulation;            ///< Modulation parameter
    motor_120_driver_cfg_t const * p_cfg;                    ///< Pointer of configuration structure

    /* For ADC callback */
    adc_callback_args_t   adc_callback_args;                 ///< For call ADC callbackSet function
    timer_callback_args_t timer_callback_args;               ///< For call timer callbackSet function
} motor_120_driver_instance_ctrl_t;

/* PRQA S 5209 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance. */
extern const motor_120_driver_api_t g_motor_120_driver_on_motor_120_driver;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_Open(motor_120_driver_ctrl_t * const p_ctrl, motor_120_driver_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_120_DRIVER_Close(motor_120_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_DRIVER_Run(motor_120_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_DRIVER_Stop(motor_120_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_DRIVER_Reset(motor_120_driver_ctrl_t * const p_ctrl);              /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_MOTOR_120_DRIVER_PhaseVoltageSet(motor_120_driver_ctrl_t * const p_ctrl,
                                              float const                     u_voltage,  /* PRQA S 5209 # Advisory D-4.6 */
                                              float const                     v_voltage,  /* PRQA S 5209 # Advisory D-4.6 */
                                              float const                     w_voltage); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_120_DRIVER_PhasePatternSet(motor_120_driver_ctrl_t * const        p_ctrl,
                                              motor_120_driver_phase_pattern_t const pattern);

fsp_err_t RM_MOTOR_120_DRIVER_CurrentGet(motor_120_driver_ctrl_t * const           p_ctrl, /* PRQA S 1710 # Advisory D-4.5 */
                                         motor_120_driver_current_status_t * const p_current_status);

fsp_err_t RM_MOTOR_120_DRIVER_CurrentOffsetCalc(motor_120_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_120_DRIVER_FlagCurrentOffsetGet(motor_120_driver_ctrl_t * const             p_ctrl,
                                                   motor_120_driver_flag_offset_calc_t * const p_flag_offset);

fsp_err_t RM_MOTOR_120_DRIVER_ParameterUpdate(motor_120_driver_ctrl_t * const      p_ctrl,
                                              motor_120_driver_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_MOTOR_120_DRIVER_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_120_DRIVER)
 **********************************************************************************************************************/
