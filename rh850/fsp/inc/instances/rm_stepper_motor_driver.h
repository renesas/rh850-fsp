/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_STEPPER_MOTOR_DRIVER_H
#define RM_STEPPER_MOTOR_DRIVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_stepper_motor_driver_cfg.h"
#include "rm_stepper_motor_driver_api.h"
#include "r_ioport.h"
#include "r_pic.h"

#if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
 #include "r_adcj.h"
#else
 #include "r_adck.h"
#endif
#if (1 == STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
 #include "r_tsg3.h"
#endif

#if (1 == STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
 #include "r_gtm.h"
 #include "r_gtm_atom.h"
 #include "r_gtm_dtm.h"
#endif

#if (1 == STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD)
 #include "r_taud.h"
 #include "r_tapa.h"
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
typedef enum e_stepper_motor_driver_gtm_submodule         /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_GTM           = 0, ///< r_gtm stack
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH = 1, ///< r_gtm_atom stack of AH phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_AH  = 2, ///< r_gtm_dtm stack of AH phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL = 3, ///< r_gtm_atom stack of AL phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_AL  = 4, ///< r_gtm_dtm stack of AL phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH = 5, ///< r_gtm_atom stack of BH phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_BH  = 6, ///< r_gtm_dtm stack of BH phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL = 7, ///< r_gtm_atom stack of BL phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_BL  = 8, ///< r_gtm_dtm stack of BL phase
    STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_NUMBER        = 9, ///< Total number of GTM sub-modules
} stepper_motor_driver_gtm_submodule_t;                   /* PRQA S 1535 EOF # Advisory R-2.3 */

/** List of used TAUD sub-modules */
typedef enum e_stepper_motor_driver_taud_submodule
{
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER        = 0, ///< TAUD Master stack
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH      = 1, ///< TAUD Slave even unit for AH phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH_COMP = 2, ///< TAUD Slave odd unit for AH Complementary phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AL      = 3, ///< TAUD Slave even unit for AL phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AL_COMP = 4, ///< TAUD Slave odd unit for AL Complementary phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BH      = 5, ///< TAUD Slave even unit for BH phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BH_COMP = 6, ///< TAUD Slave odd unit for BH Complementary phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BL      = 7, ///< TAUD Slave even unit for BL phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BL_COMP = 8, ///< TAUD Slave odd unit for BL Complementary phase PWM Generation
    STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_NUMBER             = 9, ///< Total number of TAUD sub-modules
} stepper_motor_driver_taud_submodule_t;

/* Stepper Motor drive direction */
typedef enum e_stepper_motor_driver_direction                   /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    STEPPER_MOTOR_DRIVER_DIRECTION_CW  = 0,                     ///< Stepper CW rotation direction
    STEPPER_MOTOR_DRIVER_DIRECTION_CCW = 1                      ///< Stepper CCW rotation direction
} stepper_motor_driver_direction_t;

/* Stepper Motor control mode */
typedef enum e_stepper_motor_driver_algorithm
{
    STEPPER_MOTOR_DRIVER_ALGORITHM_FOC       = 0, ///< Field-Oriented Control algorithm
    STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP = 1  ///< Open-loop Control algorithm
} stepper_motor_driver_algorithm_t;

/* Stepper Motor open-loop control mode */
typedef enum e_stepper_motor_driver_control_mode
{
    STEPPER_MOTOR_DRIVER_MODE_FULLSTEP = 0, ///< Stepper full step control mode
    STEPPER_MOTOR_DRIVER_MODE_HALFSTEP = 1  ///< Stepper half step control mode
} stepper_motor_driver_control_mode_t;

/* Stepper Motor open-loop phase state */
typedef enum e_stepper_motor_driver_phase
{
    STEPPER_MOTOR_DRIVER_PHASE_A_HIGH = 0U, ///< Stepper phase A high
    STEPPER_MOTOR_DRIVER_PHASE_A_LOW  = 1U, ///< Stepper phase A low
    STEPPER_MOTOR_DRIVER_PHASE_B_HIGH = 2U, ///< Stepper phase B high
    STEPPER_MOTOR_DRIVER_PHASE_B_LOW  = 3U  ///< Stepper phase B low
} stepper_motor_driver_phase_t;             /* PRQA S 1535 EOF # Advisory R-2.3 */

/* Pin configuration index for pin control by IO Port function */
typedef enum e_stepper_motor_driver_pin_index
{
    STEPPER_MOTOR_DRIVER_PIN_AP = 0,   ///< Stepper pin for AH phase
    STEPPER_MOTOR_DRIVER_PIN_AP_COMP,  ///< Stepper pin for AH Complementary phase
    STEPPER_MOTOR_DRIVER_PIN_AN,       ///< Stepper pin for AL phase
    STEPPER_MOTOR_DRIVER_PIN_AN_COMP,  ///< Stepper pin for AL Complementary phase
    STEPPER_MOTOR_DRIVER_PIN_BP,       ///< Stepper pin for BH phase
    STEPPER_MOTOR_DRIVER_PIN_BP_COMP,  ///< Stepper pin for BH Complementary phase
    STEPPER_MOTOR_DRIVER_PIN_BN,       ///< Stepper pin for BL phase
    STEPPER_MOTOR_DRIVER_PIN_BN_COMP,  ///< Stepper pin for BL Complementary phase
    STEPPER_MOTOR_DRIVER_PIN_NUM       ///< Number of pin use to control stepper motor
} stepper_motor_driver_pin_index_t;

/* Stepper Motor PWM modulation structure */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_driver_modulation
{
    float f4_vdc;                      ///< Main line voltage (Vdc) [V]
    float f4_1_div_vdc;                ///< 1/Vdc (Inverse Vdc for calculation)
    float f4_voltage_error_ratio;      ///< The voltage error ratio (VoltageError/Vdc)
    float f4_max_duty;                 ///< Maximum duty cycle
    float f4_min_duty;                 ///< Minimum duty cycle
    float f4_neutral_duty;             ///< Duty cycle that represents 0[V]
} stepper_motor_driver_modulation_t;

/* PRQA S 5209 -- */
/** Optional Stepper motor driver extension data structure.*/
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_driver_extended_cfg
{
    uint16_t u2_pwm_timer_freq;                         ///< PWM timer frequency [MHz]
    uint16_t u2_pwm_carrier_freq;                       ///< PWM carrier frequency [kHz]
    uint16_t u2_deadtime;                               ///< PWM deadtime [usec]

    /* Algorithm select */
    stepper_motor_driver_algorithm_t control_algorithm; ///< Select control algorithm

    /* Open-loop algorithm specific variables */
    stepper_motor_driver_control_mode_t control_mode;   ///< Select mode control (full step or half step)
    uint16_t steps_per_rev;                             ///< Number of steps per revolution
    float    f_v_ref_a;                                 ///< Voltage reference phase A
    float    f_v_ref_b;                                 ///< Voltage reference phase B

    /* Voltage and current calculation parameters */
    float f_ad_voltage_conversion;                      ///< A/D conversion level
    float f4_ad_volt_per_digit;                         ///< The voltage[V] per ADC digit
    float f4_ad_crnt_per_digit;                         ///< The current[A] per ADC digit

    /* Current offset measurement parameters */
    uint16_t u2_offset_calc_count;                      ///< Calculation counts for current offset
    uint16_t u2_offset_initial_skip_count;              ///< Initial skip counts for current offset

    stepper_motor_driver_modulation_t mod_param;        ///< Modulation parameters

    /* Extended three-phase option */
    bsp_io_port_pin_t pin_ap_h;                         ///< AP High pin
    bsp_io_port_pin_t pin_ap_l;                         ///< AP Low pin
    bsp_io_port_pin_t pin_an_h;                         ///< AN High pin
    bsp_io_port_pin_t pin_an_l;                         ///< AN Low pin
    bsp_io_port_pin_t pin_bp_h;                         ///< BP High pin
    bsp_io_port_pin_t pin_bp_l;                         ///< BP Low pin
    bsp_io_port_pin_t pin_bn_h;                         ///< BN High pin
    bsp_io_port_pin_t pin_bn_l;                         ///< BN Low pin

    ioport_cfg_t const * p_pin_cfg;                     ///< Pin table used to read peripheral function

    /* PWM output units */
#if (1 == STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)

    /* TSG3 PWM Output */
    timer_instance_t const * p_tsg3_three_phase_a_instance; ///< Select TSG3 as extended PWM output option
    timer_instance_t const * p_tsg3_three_phase_b_instance; ///< Select TSG3 as extended PWM output option
#endif

#if (1 == STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)

    /* GTM PWM Output */
    timer_instance_t const ** p_gtm_pwm_instance; ///< Select GTM as extended PWM output option
#endif

#if (1 == STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD)

    /* TAUD PWM Output */
    timer_instance_t const ** p_taud_pwm_instance; ///< Select TAUD as extended PWM output option

    /* TAPA support for TAUD PWM module */
    tapa_instance_t const * p_taud_tapa;           ///< TAPA instance used for AD conversion trigger with TAUD PWM
#endif

    /* Specific timer unit for open-loop algorithm */
    timer_instance_t const * p_timer_instance;     ///< Interrupt timer control speed

    pic_instance_t const * p_pic_instance;         ///< Select PIC as internal signals trigger
} stepper_motor_driver_extended_cfg_t;

/* PRQA S 5209 -- */
/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_driver_instance_ctrl
{
    uint32_t open;                                          ///< Whether or not driver is open

    /* Carrier for duty cycle calculation */
    uint16_t u2_carrier_base;                               ///< PWM carrier base counts
    uint16_t u2_deadtime_count;                             ///< Deadtime counts

    /* Specific variables for open-loop algorithm */
    uint32_t u4_step_num;                                   ///< Number of steps to move
    uint32_t u4_step_moved;                                 ///< Number of steps moved
    uint32_t u4_period_count;                               ///< Period count
    uint8_t  u1_sequence_index;                             ///< Sequence index value
    uint8_t  u1_active;                                     ///< Flag to set active/inactive the step control
    uint8_t  u1_speed_valid;                                ///< Flag to set valid/invalid the speed setting
    stepper_motor_driver_direction_t direction;             ///< Rotation direction

    /* Duty cycle output */
    float f_duty_cycle_a;                                   ///< Duty cycle phase A
    float f_duty_cycle_b;                                   ///< Duty cycle phase B

    /* Voltage and current variables */
    float f_ia_ad;                                          ///< Alpha axis current [A]
    float f_ib_ad;                                          ///< Beta axis current [A]
    float f_vdc_ad;                                         ///< Main line voltage [V]

    float f_v_ref_a;                                        ///< Calculated Alpha axis output voltage [V]
    float f_v_ref_b;                                        ///< Calculated Beta axis output voltage [V]

    /* Variable for current offset calculation */
    uint8_t  u1_flag_offset_calc;                           ///< The flag represents that the offset measurement is finished
    uint16_t u2_offset_calc_times;                          ///< Calculation times for current offset
    uint16_t u2_skip_offset_sample;                         ///< Initial skip number of current offset measurement
    float    f_offset_ia;                                   ///< Alpha axis current offset value [A]
    float    f_offset_ib;                                   ///< Beta axis current offset value [A]
    float    f_sum_ia_ad;                                   ///< Alpha axis current summation value to calculate offset [A]
    float    f_sum_ib_ad;                                   ///< Beta axis current summation value to calculate offset [A]
    float    f_ia_raw_ad;                                   ///< Alpha axis current raw ADC value
    float    f_ib_raw_ad;                                   ///< Beta axis current raw ADC value

    /* Port configuration */
    uint32_t u4_pin_cfg_peri[STEPPER_MOTOR_DRIVER_PIN_NUM]; ///< Original PWM IO Port configuration.
    uint32_t pin_ap_h;                                      ///< I/O port control for AP High pin
    uint32_t pin_ap_l;                                      ///< I/O port control for AP Low pin
    uint32_t pin_an_h;                                      ///< I/O port control for AN High pin
    uint32_t pin_an_l;                                      ///< I/O port control for AN Low pin
    uint32_t pin_bp_h;                                      ///< I/O port control for BP High pin
    uint32_t pin_bp_l;                                      ///< I/O port control for BP Low pin
    uint32_t pin_bn_h;                                      ///< I/O port control for BN High pin
    uint32_t pin_bn_l;                                      ///< I/O port control for BN Low pin
    uint8_t  u1_flag_port_enable;                           ///< The flag represents that PWM port should be enabled.

    /* PWM Modulation type */
    stepper_motor_driver_modulation_t  st_modulation;       ///< PWM modulation type
    stepper_motor_driver_cfg_t const * p_cfg;               ///< Pointer to initial configurations

    /* For ADC callback */
    adc_callback_args_t adc_callback_args;                  ///< For call ADC callbackSet function

    /* For Timer callback */
    timer_callback_args_t timer_callback_args;              ///< For call Timer callbackSet function
} stepper_motor_driver_instance_ctrl_t;

/* PRQA S 5209 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const stepper_motor_driver_api_t g_stepper_motor_driver_on_stepper_motor_driver;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_Open(stepper_motor_driver_ctrl_t * const      p_ctrl,
                                       stepper_motor_driver_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_Close(stepper_motor_driver_ctrl_t * const p_ctrl);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_Reset(stepper_motor_driver_ctrl_t * const p_ctrl);             /* PRQA S 1710 # Advisory D-4.5 */

fsp_err_t RM_STEPPER_MOTOR_DRIVER_PhaseVoltageSet(stepper_motor_driver_ctrl_t * const p_ctrl,
                                                  float const                         a_voltage, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                  float const                         b_voltage);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_CurrentGet(stepper_motor_driver_ctrl_t * const        p_ctrl,  /* PRQA S 1712, 1710 # DP_MSR_R-5.1_UC1, Advisory D-4.5 */
                                             stepper_motor_driver_current_get_t * const p_current_get);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_FlagCurrentOffsetGet(stepper_motor_driver_ctrl_t * const p_ctrl,
                                                       uint8_t * const                     p_flag_offset);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_CurrentOffsetRestart(stepper_motor_driver_ctrl_t * const p_ctrl); /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_DRIVER_ParameterUpdate(stepper_motor_driver_ctrl_t * const      p_ctrl,
                                                  stepper_motor_driver_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_SpeedSet(stepper_motor_driver_ctrl_t * const p_ctrl, float const speed_rpm);

fsp_err_t RM_STEPPER_MOTOR_DRIVER_StepSet(stepper_motor_driver_ctrl_t * const p_ctrl, uint32_t step_num);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_DRIVER_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_DRIVER)
 **********************************************************************************************************************/
