/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_MOTOR_DRIVER_H
#define RM_MOTOR_DRIVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

#include "rm_motor_driver_cfg.h"
#include "rm_motor_driver_api.h"
#include "r_ioport.h"
#include "r_pic.h"

#if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
 #include "r_adcj.h"
#else
 #include "r_adck.h"
#endif

#if (MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == 1)
 #include "r_tsg3.h"
#endif
#if (MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P == 1)
 #include "r_taud_three_phase.h"
#endif
#if (MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == 1)
 #include "r_gtm.h"
 #include "r_gtm_atom.h"
 #include "r_gtm_dtm.h"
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
typedef enum e_motor_driver_gtm_submodule        /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    MOTOR_DRIVER_GTM_SUBMODULE_GTM          = 0, ///< r_gtm stack
    MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U = 1, ///< r_gtm_atom stack of phase U
    MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_U  = 2, ///< r_gtm_dtm stack of phase U
    MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V = 3, ///< r_gtm_atom stack of phase V
    MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_V  = 4, ///< r_gtm_dtm stack of phase V
    MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W = 5, ///< r_gtm_atom stack of phase W
    MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_W  = 6, ///< r_gtm_dtm stack of phase W
    MOTOR_DRIVER_GTM_SUBMODULE_NUMBER       = 7, ///< Total number of GTM sub-modules
} motor_driver_gtm_submodule_t;                  /* PRQA S 1535 EOF # Advisory R-2.3 */

/* For 1shunt phase detection */
typedef enum e_motor_driver_phase
{
    MOTOR_DRIVER_PHASE_U_PHASE = 0,
    MOTOR_DRIVER_PHASE_V_PHASE,
    MOTOR_DRIVER_PHASE_W_PHASE,
} motor_driver_phase_t;

typedef enum e_motor_driver_1shunt_period
{
    MOTOR_DRIVER_1SHUNT_PERIOD_FIRST_SAMPLE = 0,
    MOTOR_DRIVER_1SHUNT_PERIOD_SECOND_SAMPLE,
    MOTOR_DRIVER_1SHUNT_PERIOD_CONTROL_PROCESSING,
    MOTOR_DRIVER_1SHUNT_PERIOD_MODIFIED,
    MOTOR_DRIVER_1SHUNT_PERIOD_NUMBER,
} motor_driver_1shunt_period_t;

/** Support two ADC instance valid for adc */
typedef enum e_motor_driver_select_adc_instance
{
    MOTOR_DRIVER_SELECT_ADC_INSTANCE_FIRST  = 0, ///< Use first ADC instance
    MOTOR_DRIVER_SELECT_ADC_INSTANCE_SECOND = 1, ///< Use second ADC instanse
} motor_driver_select_adc_instance_t;

/* Modulation type selection */
typedef enum  e_motor_driver_modulation_method
{
    MOTOR_DRIVER_MODULATION_METHOD_SPWM  = 0, ///< Sinusoidal pulse-width-modulation
    MOTOR_DRIVER_MODULATION_METHOD_SVPWM = 1, ///< Space vector pulse-width-modulation
} motor_driver_modulation_method_t;

typedef struct st_motor_driver_1shunt_timer   /* PRQA S 3630 # Advisory D-4.8 */
{
    timer_compare_match_t cmp_register;       ///< TSG3 compare match register
    timer_event_t         timer_event;        ///< TSG3 interrupt event
} motor_driver_1shunt_timer_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_driver_modulation
{
    float   f4_vdc;                    ///< Main line voltage (Vdc) [V]
    float   f4_1_div_vdc;              ///< 1/Vdc (Inverse Vdc for calculation)
    float   f4_voltage_error_ratio;    ///< The voltage error ratio (VoltageError/Vdc)
    float   f4_max_duty;               ///< Maximum duty cycle
    float   f4_min_duty;               ///< Minimum duty cycle
    float   f4_neutral_duty;           ///< Neutral duty cycle value corresponding to 0[V] phase voltage output
    uint8_t u1_sat_flag;               ///< Saturation flag
} motor_driver_modulation_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_driver_extended_cfg
{
    uint16_t u2_pwm_timer_freq;                                ///< PWM timer frequency [MHz]
    uint16_t u2_pwm_carrier_freq;                              ///< PWM carrier frequency [kHz]
    uint16_t u2_deadtime;                                      ///< PWM deadtime [usec]

    float f_current_range;                                     ///< A/D current measure range (max current) [A]
    float f_vdc_range;                                         ///< A/D main line voltage measure range (max voltage) [V]
    float f_ad_resolution;                                     ///< A/D resolution
    float f_ad_voltage_conversion;                             ///< A/D conversion level

    uint16_t u2_offset_calc_count;                             ///< Calculation counts for current offset

    motor_driver_modulation_method_t modulation_method;        ///< Modulation method

    /* PWM output port */
    bsp_io_port_pin_t port_up;                                 ///< PWM output port UP
    bsp_io_port_pin_t port_un;                                 ///< PWM output port UN
    bsp_io_port_pin_t port_vp;                                 ///< PWM output port VP
    bsp_io_port_pin_t port_vn;                                 ///< PWM output port VN
    bsp_io_port_pin_t port_wp;                                 ///< PWM output port WP
    bsp_io_port_pin_t port_wn;                                 ///< PWM output port WN

    adc_group_mask_t adc_group;                                ///< Used ADC scan group for measuring current and VDC in case 2/3-shunt. In case using 1-shunt only for measuring Phase current

    /* For 1shunt */
    adc_group_mask_t adc_group_continuous;                     ///< Used ADC scan group for measuring VDC (in case using 1-shunt) and invalid in case 2/3 shunt
    int32_t          s4_difference_minimum;                    ///< Minimum difference of PWM duty (only valid in case using 1-shunt)
    int32_t          s4_adjust_adc_delay;                      ///< Adjustment delay for A/D conversion (only valid in case using 1-shunt)
    motor_driver_1shunt_timer_t const * cyclic_handling_timer; ///< TSG3 timer event to trigger the ADC measurement and PWM modulation calculation (only valid in case using 1-shunt)

    motor_driver_modulation_t mod_param;

    /* Extended three-phase option */
    timer_instance_t const * p_tsg3_three_phase_instance; ///< Select TSG3 Three Phase as extended PWM output option
    pic_instance_t const   * p_pic_instance;              ///< Select PIC as internal signals trigger

    timer_instance_t const ** p_gtm_three_phase_instance; ///< Select GTM Three Phase as extended PWM output option
} motor_driver_extended_cfg_t;

/* PRQA S 5209 -- */

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_motor_driver_instance_ctrl
{
    uint32_t open;                     ///< Whether or not module is open.

    uint16_t u2_carrier_base;          ///< PWM carrier base counts
    uint16_t u2_deadtime_count;        ///< Deadtime counts

    float f_iu_ad;                     ///< U phase current [A]
    float f_iv_ad;                     ///< V phase current [A]
    float f_iw_ad;                     ///< W phase current [A]
    float f_vdc_ad;                    ///< Main line voltage [V]

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    float f_refu;                      ///< Calculated U Phase output voltage [V]
    float f_refv;                      ///< Calculated V Phase output voltage [V]
    float f_refw;                      ///< Calculated W Phase output voltage [V]

    /* PRQA S 1710 -- */

    /* for current offset calculation */
    uint8_t  u1_flag_offset_calc;                   ///< The flag represents that the offset measurement is finished
    uint16_t u2_offset_calc_times;                  ///< Calculation times for current offset
    float    f_offset_iu;                           ///< U phase current offset value [A]
    float    f_offset_iv;                           ///< V phase current offset value [A]
    float    f_offset_iw;                           ///< W phase current offset value [A]
    float    f_sum_iu_ad;                           ///< U phase current summation value to calculate offset [A]
    float    f_sum_iv_ad;                           ///< V phase current summation value to calculate offset [A]
    float    f_sum_iw_ad;                           ///< W phase current summation value to calculate offset [A]
    float    f_u_raw_ad;                            ///< U phase current raw ADC value
    float    f_v_raw_ad;                            ///< V phase current raw ADC value
    float    f_w_raw_ad;                            ///< W phase current raw ADC value

    /* for 1shunt current calculation */
    motor_driver_phase_t     min_phase;             ///< Minimum phase information to calculate 1shunt current
    motor_driver_phase_t     mid_phase;             ///< Middle phase information to calculate 1shunt current
    three_phase_duty_cycle_t duty_buffer;           ///< Store data of modulated duty cycle value and modified one for ADC measurement
    uint32_t                 u4_ad_trigger_time[2]; ///< ADC trigger time in modified period

    /* Port configuration */
    uint32_t u4_top_up_cfg;                         ///< I/O port config for UP Phase
    uint32_t u4_top_un_cfg;                         ///< I/O port config for UN Phase
    uint32_t u4_top_vp_cfg;                         ///< I/O port config for VP Phase
    uint32_t u4_top_vn_cfg;                         ///< I/O port config for VN Phase
    uint32_t u4_top_wp_cfg;                         ///< I/O port config for WP Phase
    uint32_t u4_top_wn_cfg;                         ///< I/O port config for WN Phase
    uint8_t  u1_flag_port_enable;                   ///< The flag represents that PWM port should be enabled.

    motor_driver_modulation_t  st_modulation;
    motor_driver_cfg_t const * p_cfg;

    /* For ADC callback */
    adc_callback_args_t adc_callback_args;     ///< For call ADC callbackSet function

    /* For Timer callback */
    timer_callback_args_t timer_callback_args; ///< For call Timer callbackSet function
} motor_driver_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const motor_driver_api_t g_motor_driver_on_motor_driver;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_Open(motor_driver_ctrl_t * const p_ctrl, motor_driver_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_DRIVER_Close(motor_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_DRIVER_Reset(motor_driver_ctrl_t * const p_ctrl);              /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_MOTOR_DRIVER_PhaseVoltageSet(motor_driver_ctrl_t * const p_ctrl,
                                          float const                 u_voltage,  /* PRQA S 5209 # Advisory D-4.6 */
                                          float const                 v_voltage,  /* PRQA S 5209 # Advisory D-4.6 */
                                          float const                 w_voltage); /* PRQA S 5209 # Advisory D-4.6 */

fsp_err_t RM_MOTOR_DRIVER_CurrentGet(motor_driver_ctrl_t * const        p_ctrl,   /* PRQA S 1710 # Advisory D-4.5 */
                                     motor_driver_current_get_t * const p_current_get);

fsp_err_t RM_MOTOR_DRIVER_FlagCurrentOffsetGet(motor_driver_ctrl_t * const p_ctrl, uint8_t * const p_flag_offset);

fsp_err_t RM_MOTOR_DRIVER_CurrentOffsetRestart(motor_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_DRIVER_ParameterUpdate(motor_driver_ctrl_t * const p_ctrl, motor_driver_cfg_t const * const p_cfg);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_MOTOR_DRIVER_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_DRIVER)
 **********************************************************************************************************************/
