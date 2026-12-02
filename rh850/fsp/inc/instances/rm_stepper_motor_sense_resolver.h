/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_SENSE_RESOLVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef RM_STEPPER_MOTOR_SENSE_RESOLVER_H
#define RM_STEPPER_MOTOR_SENSE_RESOLVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>

#include "rm_stepper_motor_angle_api.h"
#include "rm_stepper_motor_sense_resolver_cfg.h"
#include "r_rdc3al.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_stepper_motor_sense_resolver_loop     /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    STEPPER_MOTOR_SENSE_RESOLVER_LOOP_SPEED    = 0U, ///< Speed control mode
    STEPPER_MOTOR_SENSE_RESOLVER_LOOP_POSITION = 1U  ///< Position control mode
} stepper_motor_sense_resolver_loop_t;

/* Structure of input parameters */
typedef struct st_stepper_motor_sense_resolver_parameter
{
    stepper_motor_angle_angle_adj_state_t u1_angle_adj_state; ///< Rotor angle adjustment state

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float f4_resolver_angle_offset;                           ///< Mechanical angle offset value for resolver

    /* PRQA S 5209 -- */
} stepper_motor_sense_resolver_parameter_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_sense_resolver_motor_parameter
{
    uint16_t u2_mtr_pp;                ///< Pole pairs or Rotor teeth (Nr)
    float    f4_mtr_r;                 ///< Resistance [ohm]
    float    f4_mtr_ld;                ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                ///< Inductance for q-axis [H]
    float    f4_mtr_m;                 ///< Magnet flux [Wb]
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2]
} stepper_motor_sense_resolver_motor_parameter_t;

/* PRQA S 5209 -- */
typedef enum e_stepper_motor_sense_resolver_pll_filter
{
    STEPPER_MOTOR_SENSE_RESOLVER_PLL_FILTER_DISABLE = 0U, ///< Disable PLL Filter
    STEPPER_MOTOR_SENSE_RESOLVER_PLL_FILTER_ENABLE  = 1U  ///< Enable PLL Filter
} stepper_motor_sense_resolver_pll_filter_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_sense_resolver_pll_filter_parameter
{
    float f_omega_3db;                 ///< 3 decibel cut-off frequency
    float f_kp;                        ///< Kp Gain of PLL Filter
    float f_ki;                        ///< Ki Gain of PLL Filter
    float f_filter_fre;                ///< Filter's frequency
    float f_speed_threshold;           ///< Max mechanical speed of motor
} motor_sense_resolver_pll_filter_parameter_t;

/* PRQA S 5209 -- */
typedef struct st_stepper_motor_sense_resolver_extended_cfg
{
    rdc_instance_t const * p_rdc_instance;                            ///< RDC3AL Module

    stepper_motor_sense_resolver_pll_filter_t   pll_filter_enable;    ///< Phase-Locked Loop filter enable or disable
    motor_sense_resolver_pll_filter_parameter_t st_pll_filter_params; ///< Phase-Locked Loop filter configuration

    stepper_motor_sense_resolver_loop_t            loop_mode;         ///< Control loop mode
    stepper_motor_sense_resolver_motor_parameter_t st_motor_params;   /// Motor configuration parameters
} stepper_motor_sense_resolver_extended_cfg_t;

/* PRQA S 5209 ++ # Advisory D-4.6 */
typedef struct st_stepper_motor_sense_resolver_instance_ctrl
{
    uint32_t open;                                                  ///< Instance open status

    uint8_t u1_direction;                                           ///< Direction of resolver

    /* Raw sensing data */
    float f_raw_mech_angle_rad;                                     ///< Raw mechanical angle [rad]
    float f_raw_mech_angle_rad_old;                                 ///< Previous raw mechanical angle [rad]
    float f_raw_elec_angle_rad;                                     ///< Raw electrical angle [rad]
    float f_raw_mech_speed_rad;                                     ///< Raw mechanical speed [rad/s]
    float f_raw_elec_speed_rad;                                     ///< Raw electrical speed [rad/s]
    float f_raw_absolute_mech_angle_rad;                            ///< Raw absolute mechanical angle [rad]

    /* Filtered sensing data */
    float   f_filtered_mech_angle_rad;                              ///< Filtered mechanical angle [rad]
    float   f_filtered_elec_angle_rad;                              ///< Filtered electrical angle [rad]
    float   f_filtered_absolute_mech_angle_rad;                     ///< Filtered absolute mechanical angle [rad]
    float   f_filtered_elec_speed_rad;                              ///< Filtered electrical speed [rad/s]
    float   f_filtered_mech_speed_rad;                              ///< Filtered mechanical speed [rad/s]
    uint8_t u1_first_time_sense;                                    ///< Flag for first time enter filter

    const rdc_instance_t * p_rdc_instance;                          ///< RDC3AL Module Instance

    stepper_motor_sense_resolver_parameter_t st_resolver_parameter; ///< Resolver parameter structure

    stepper_motor_angle_cfg_t const * p_cfg;                        ///< Pointer to initial configurations.
} stepper_motor_sense_resolver_instance_ctrl_t;

/* PRQA S 5209 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const stepper_motor_angle_api_t g_stepper_motor_angle_on_stepper_motor_sense_resolver;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_Open(stepper_motor_angle_ctrl_t * const      p_ctrl,           /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                               stepper_motor_angle_cfg_t const * const p_cfg);

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_Close(stepper_motor_angle_ctrl_t * const p_ctrl);              /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_Reset(stepper_motor_angle_ctrl_t * const p_ctrl);              /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_InternalCalculate(stepper_motor_angle_ctrl_t * const p_ctrl);  /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleSpeedGet(stepper_motor_angle_ctrl_t * const p_ctrl,       /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                                        float * const                      p_angle,      /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                        float * const                      p_speed,
                                                        float * const                      p_phase_err);

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_CyclicProcess(stepper_motor_angle_ctrl_t * const p_ctrl);      /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_InfoGet(stepper_motor_angle_ctrl_t * const p_ctrl,             /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                                  stepper_motor_angle_info_t * const p_info);

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_ParameterUpdate(stepper_motor_angle_ctrl_t * const p_ctrl,     /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                                          stepper_motor_angle_cfg_t const  * p_cfg);

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_ResetFilter(stepper_motor_angle_ctrl_t * const p_ctrl);        /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */

fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleOffsetStateSet(stepper_motor_angle_ctrl_t * const p_ctrl, /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                                              float                              angle_offset,
                                                              uint8_t                            state);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_STEPPER_MOTOR_SENSE_RESOLVER_H

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_SENSE_RESOLVER)
 **********************************************************************************************************************/
