/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup MOTOR_HW_ENHANCED_API Motor hardware enhanced Interface
 * @brief Interface for motor hardware enhanced functions.
 *
 * @section MOTOR_HW_ENHANCED_API_Summary Summary
 * The Motor hardware enhanced interface for getting the PWM modulation duty from electric current and speed
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_MOTOR_HW_ENHANCED_API_H
#define RM_MOTOR_HW_ENHANCED_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_emu3s_api.h"
#include "r_adc_api.h"

#if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW)
 #include "r_gtm_mcs_api.h"
#endif
#include "r_timer_api.h"
#include "r_pic_api.h"
#include "rm_motor_angle_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* UVW current multiplication coefficient */
typedef enum e_motor_hw_enhanced_current_coef
{
    HW_ENHANCED_UVW_CURRENT_GAIN_AUTO   = 0U, ///< Coefficient is calculated from shunt resistance, CSA Gain and ADC resolution
    HW_ENHANCED_UVW_CURRENT_GAIN_MANUAL = 1U  ///< Coefficient is directly inputted by user
} motor_hw_enhanced_current_coef_t;

/* encoder angle adjustment status */
typedef enum e_motor_hw_enhanced_angle_adjust
{
    MOTOR_HW_ENHANCED_ANGLE_ADJUST_90_DEGREE = 1U, ///< Rotor Angle Adjustment to pull in 90 degree
    MOTOR_HW_ENHANCED_ANGLE_ADJUST_0_DEGREE  = 2U, ///< Rotor Angle Adjustment to pull in 0 degree
    MOTOR_HW_ENHANCED_ANGLE_ADJUST_FINISH    = 3U, ///< Rotor Angle Adjustment Finish
    MOTOR_HW_ENHANCED_ANGLE_ADJUST_OPENLOOP  = 4U  ///< Rotor Angle Adjustment in open-loop
} motor_hw_enhanced_angle_adjust_t;

/** Events that can trigger a callback function */
typedef enum e_motor_hw_enhanced_event
{
    MOTOR_HW_ENHANCED_EVENT_FORWARD  = 1U, ///< Event forward hw enhanced
    MOTOR_HW_ENHANCED_EVENT_DATA_SET = 2U, ///< Event set speed control output data
    MOTOR_HW_ENHANCED_EVENT_BACKWARD = 3U  ///< Event backward hw enhanced
} motor_hw_enhanced_event_t;

/** Input parameters */
typedef struct st_motor_hw_enhanced_current_input
{
    float f_id_ref;                    ///< D-axis current reference [A] for calculation
    float f_iq_ref;                    ///< Q-axis current reference [A] for calculation

    float f_ref_speed_rad_ctrl;        ///< Command speed value for speed PI control[rad/s]
    float f_damp_comp_speed;           ///< The speed for open-loop damping

    uint8_t u1_flag_pi;                ///< PI output started flag
} motor_hw_enhanced_input_t;

typedef struct st_motor_hw_enhanced_current_get
{
    float f_iu_ad;                     ///< U phase current [A]
    float f_iv_ad;                     ///< V phase current [A]
    float f_iw_ad;                     ///< W phase current [A]
    float f_id_ad;                     ///< D-axis current after Clarke-Park conversion [A]
    float f_iq_ad;                     ///< Q-axis current after Clarke-Park conversion [A]
} motor_hw_enhanced_current_get_t;

/** Struct to get motor current */
typedef struct st_motor_hw_enhanced_get_voltage
{
    float u_voltage;                   ///< U phase voltage[V]
    float v_voltage;                   ///< V phase voltage[V]
    float w_voltage;                   ///< W phase voltage[V]
    float vd_reference;                ///< d-axis voltage reference
    float vq_reference;                ///< q-axis voltage reference
} motor_hw_enhanced_voltage_get_t;

typedef struct st_motor_hw_enhanced_get_angle_speed
{
    float f_speed_rad;                 ///< Speed value [rad/s]
    float f_speed_rpm;                 ///< Speed value [rpm]
    float f_rotor_angle;               ///< Motor rotor angle [rad]
    float f_phase_err_rad;             ///< Phase error [rad]
} motor_hw_enhanced_angle_speed_get_t;

/** Structure of callback */
typedef struct st_motor_hw_enhanced_callback_args
{
    void const              * p_context;
    motor_hw_enhanced_event_t event;
} motor_hw_enhanced_callback_args_t;

/** Structure of interface to speed control */
/** Output parameters */
typedef struct st_motor_hw_enhanced_output
{
    float f_iu;                                       ///< U phase current [A]
    float f_iv;                                       ///< V phase current [A]
    float f_iw;                                       ///< W phase current [A]
    float f_id;                                       ///< D-axis current [A]
    float f_iq;                                       ///< Q-axis current [A]

    float f_vbus;                                     ///< Main line voltage [V]
    float f_speed_rad;                                ///< Speed value [rad/s]
    float f_speed_rpm;                                ///< Speed value [rpm]
    float f_rotor_angle;                              ///< Motor rotor angle [rad]
    float f_position_rad;                             ///< Motor rotor position [rad]

    float f_ed;                                       ///< Estimated d-axis component[V] of flux due to the permanent magnet
    float f_eq;                                       ///< Estimated q-axis component[V] of flux due to the permanent magnet
    float f_phase_err_rad;                            ///< Phase error [rad]

    uint8_t u1_flag_get_iref;                         ///< Flag to set d/q-axis current reference

    /* Encoder interface */
    motor_hw_enhanced_angle_adjust_t e_adjust_status; ///< Angle Adjustment Status
    uint8_t  u1_adjust_count_full;                    ///< Angle adjustment count full
    uint16_t u2_mech_offset;                          ///< Angle count offset value

    /* Induction sensor adjustment interface */
    uint8_t u1_openloop_status;                       ///< Openloop status
    float   f_openloop_speed;                         ///< Openloop speed
    float   f_openloop_id_ref;                        ///< Openloop d-axis current
} motor_hw_enhanced_output_t;

/** Configuration parameters. */
typedef struct st_motor_hw_enhanced_cfg
{
    /* Dependency Module */
    /* Angle Module */
    motor_angle_instance_t const * p_motor_angle_instance;

    /* Three phase output module */
#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_TSG3 == (1))
    timer_instance_t const * p_tsg3_instance;
#endif
#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
    timer_instance_t const ** pp_gtm_three_phase_instance;
#endif

    /* EMU3S Module */
    emu3s_instance_t const * p_emu3s_instance;

    /* PIC Module */

    pic_instance_t const * p_pic_instance;

    /* ADC Module */
    adc_instance_t const * p_adc_instance;

#if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW == (1))

    /* GTM_MCS Module */
    gtm_mcs_instance_t const * p_gtm_mcs_instance;
#endif

    /* ADC Channel assignment */
    adc_channel_t iu_ad_ch;            ///< A/D Channel for U Phase Current
    adc_channel_t iv_ad_ch;            ///< A/D Channel for V Phase Current
    adc_channel_t iw_ad_ch;            ///< A/D Channel for W Phase Current
    adc_channel_t vdc_ad_ch;           ///< A/D Channel for Main Line Voltage
    adc_channel_t sin_ad_ch;           ///< A/D Channel for induction sensor sin signal
    adc_channel_t cos_ad_ch;           ///< A/D Channel for induction sensor cos signal

    adc_instance_t const * p_adc2_instance;

    /* Callback function */
    void (* p_callback)(motor_hw_enhanced_callback_args_t * p_args);
    void       * p_context;            ///< Placeholder for user data.
    void const * p_extend;
} motor_hw_enhanced_cfg_t;

/** Control block.
 * Allocate an instance specific control block to pass into the API calls.
 */
typedef void motor_hw_enhanced_ctrl_t;

/** Functions implemented at the Motor Hardware Enhanced Module will follow these APIs. */
typedef struct st_motor_hw_enhanced_api
{
    /** Initialize the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(motor_hw_enhanced_ctrl_t * const p_ctrl, motor_hw_enhanced_cfg_t const * const p_cfg);

    /** Close (Finish) the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(motor_hw_enhanced_ctrl_t * const p_ctrl);

    /** Reset variables for the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(motor_hw_enhanced_ctrl_t * const p_ctrl);

    /** Activate the motor current control.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* run)(motor_hw_enhanced_ctrl_t * const p_ctrl);

    /** Set (Input) Current reference into the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  id_reference D-axis current reference [A]
     * @param[in]  iq_reference Q-axis current reference [A]
     */
    fsp_err_t (* currentReferenceSet)(motor_hw_enhanced_ctrl_t * const p_ctrl, float const id_reference,
                                      float const iq_reference);

    /** Set (Input) Speed & Phase data into the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  speed_rad    Rotational speed [rad/s]
     * @param[in]  phase_rad    Rotor phase [rad]
     */
    fsp_err_t (* speedPhaseSet)(motor_hw_enhanced_ctrl_t * const p_ctrl, float const speed_rad, float const phase_rad);

    /** Get (output) parameters from the motor hardware enhanced module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_speed_rpm  Pointer to get the rotation speed [rpm]
     */
    fsp_err_t (* speedGet)(motor_hw_enhanced_ctrl_t * const p_ctrl, float * const p_speed_rpm);

    /** Get (output) parameters from the motor hardware enhanced module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_st_output  Pointer to output data structure (speed control output data)
     */
    fsp_err_t (* parameterGet)(motor_hw_enhanced_ctrl_t * const p_ctrl, motor_hw_enhanced_output_t * const p_st_output);

    /** Set (Input) parameters into the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_st_input   Pointer to input data structure(speed control output data)
     */
    fsp_err_t (* parameterSet)(motor_hw_enhanced_ctrl_t * const        p_ctrl,
                               motor_hw_enhanced_input_t const * const p_st_input);

    /** Get phase output voltage
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_voltage    Pointer to get voltages
     */
    fsp_err_t (* phaseVoltageGet)(motor_hw_enhanced_ctrl_t * const        p_ctrl,
                                  motor_hw_enhanced_voltage_get_t * const p_voltage);

    /** Update parameters for the calculation in the motor hardware enhanced module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters.
     */
    fsp_err_t (* parameterUpdate)(motor_hw_enhanced_ctrl_t * const p_ctrl, motor_hw_enhanced_cfg_t const * const p_cfg);

    /** Get Phase current, Vdc and Va_max data from the motor hardware enhanced Module
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[out] p_current_get    Pointer to get data structure.
     */
    fsp_err_t (* currentGet)(motor_hw_enhanced_ctrl_t * const        p_ctrl,
                             motor_hw_enhanced_current_get_t * const p_current_get);

    /** Get the flag of finish current offset detection from the motor hardware enhanced Module
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_flag_offset   Flag of finish current offset detection
     */
    fsp_err_t (* flagCurrentOffsetGet)(motor_hw_enhanced_ctrl_t * const p_ctrl, uint8_t * const p_flag_offset);

    /** Get the flag of finish current offset detection from the motor hardware enhanced Module
     *
     * @param[in]  p_ctrl          Pointer to control structure.
     * @param[out] p_flag_offset   Flag of finish angle offset detection
     */
    fsp_err_t (* flagAngleOffsetGet)(motor_hw_enhanced_ctrl_t * const p_ctrl, uint8_t * const p_flag_offset);

    /** Restart current offset detection
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* currentOffsetRestart)(motor_hw_enhanced_ctrl_t * const p_ctrl);
} motor_hw_enhanced_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_motor_hw_enhanced_instance
{
    motor_hw_enhanced_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    motor_hw_enhanced_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    motor_hw_enhanced_api_t const * p_api;  ///< Pointer to the API structure for this instance
} motor_hw_enhanced_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_HW_ENHANCED_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_MOTOR_HW_ENHANCED_API_H */
