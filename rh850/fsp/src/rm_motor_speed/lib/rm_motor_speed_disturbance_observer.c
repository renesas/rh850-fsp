/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_motor_speed_disturbance_observer.c
 * Description : Disturbance observer which estimates speed and disturbance torque
 *               from torque command and measured speed
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "rm_motor_speed.h"            /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_motor_speed_library.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define     MOTOR_SPEED_DISTURBANCE_OBSERVER_TWO      (2.0F)
#define     MOTOR_SPEED_DISTURBANCE_OBSERVER_THREE    (3.0F)
#define     MOTOR_SPEED_DISTURBANCE_OBSERVER_TWOPI    (3.14159265358979F * 2.0F)

/***********************************************************************************************************************
 * Prototype definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private (static) variables and functions
 **********************************************************************************************************************/
static void rm_motor_speed_disturb_obs_natural_freq_set(motor_speed_disturbance_observer_t * p_st_observer,
                                                        float                                f4_natural_freq_hz, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                        float                                f4_ctrl_period);
static void rm_motor_speed_disturb_obs_lpf_gain_calc(motor_speed_lpf_t * p_st_lpf, float f4_omega,
                                                     float f4_ctrl_period);
static float rm_motor_speed_disturb_obs_lpf(motor_speed_lpf_t * p_st_lpf, float f4_input);
static void  rm_motor_speed_disturb_obs_lpf_init(motor_speed_lpf_t * p_st_lpf);

/***********************************************************************************************************************
 * Global functions definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_init
 * Description   : Initializes the disturbance observer with given parameters
 * Arguments     : p_st_observer        - The pointer to the disturbance observer structure
 *                 f4_natural_freq_hz - The natural frequency [Hz] that determine gain of the observer
 *                 f4_ctrl_period   - The sample period [s]
 *                 f4_inertia_kgms2   - The inertia moment [kgm/s^2]
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_disturb_obs_init (motor_speed_disturbance_observer_t * p_st_observer,
                                      float                                f4_natural_freq_hz,
                                      float                                f4_ctrl_period,
                                      float                                f4_inertia_kgms2)
{
    p_st_observer->f4_estimated_speed      = 0.0F;
    p_st_observer->f4_estimated_distubance = 0.0F;
    p_st_observer->f4_inertia              = f4_inertia_kgms2;
    p_st_observer->f4_ctrl_period          = f4_ctrl_period;
    rm_motor_speed_disturb_obs_natural_freq_set(p_st_observer, f4_natural_freq_hz, f4_ctrl_period);
    rm_motor_speed_disturb_obs_lpf_init(&p_st_observer->st_lpf);
}                                      /* End of function rm_motor_speed_disturb_obs_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_reset
 * Description   : Resets the disturbance observer without reseting the parameters
 * Arguments     : p_st_observer - The pointer to the disturbance observer structure
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_disturb_obs_reset (motor_speed_disturbance_observer_t * p_st_observer)
{
    p_st_observer->f4_estimated_speed      = 0.0F;
    p_st_observer->f4_estimated_distubance = 0.0F;
    rm_motor_speed_disturb_obs_lpf_init(&p_st_observer->st_lpf);
}                                      /* End of function rm_motor_speed_disturb_obs_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_run
 * Description   : Executes the disturbance observer tick processes
 * Arguments     : p_st_observer    - The pointer to the disturbance observer structure
 *                 f4_torque_cmd_nm - The torque command [Nm],
 *                 the actual torque output should be used if the Iq saturate
 *                 f4_speed_rad     - The rotor speed [rad/s]
 * Return Value  : Estimated mechanical speed [rad/s]
 **********************************************************************************************************************/
float rm_motor_speed_disturb_obs_run (motor_speed_disturbance_observer_t * p_st_observer,
                                      float                                f4_torque_cmd_nm,
                                      float                                f4_speed_rad)
{
    float f4_temp1;
    float f4_temp2;
    float f4_ctrl_period = p_st_observer->f4_ctrl_period;
    float f4_speed_err;

    /* Calculate speed error */
    f4_speed_err = f4_speed_rad - p_st_observer->f4_estimated_speed;

    /* Calculate disturbance torque*/
    f4_temp1 = rm_motor_speed_disturb_obs_lpf(&p_st_observer->st_lpf, f4_speed_err);
    f4_temp2 = f4_temp1 * p_st_observer->f4_gain_distubance_estimate;
    p_st_observer->f4_estimated_distubance += (f4_temp2 * f4_ctrl_period);

    /* Calculate estimated speed*/
    f4_temp2  = f4_temp1 * p_st_observer->f4_gain_speed_estimate;
    f4_temp2 += ((1.0F / p_st_observer->f4_inertia) * (f4_torque_cmd_nm - p_st_observer->f4_estimated_distubance));
    p_st_observer->f4_estimated_speed += (f4_temp2 * f4_ctrl_period);

    return p_st_observer->f4_estimated_speed;
}                                      /* End of function rm_motor_speed_disturb_obs_run */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_natural_freq_set
 * Description   : Sets the natural frequency of estimators
 * Arguments     : p_st_observer      - The pointer to the disturbance observer structure
 *                 f4_natural_freq_hz - The natural frequency [Hz] to set
 *                 f4_ctrl_period     - The control period [s]
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_disturb_obs_natural_freq_set (motor_speed_disturbance_observer_t * p_st_observer,
                                                         float                                f4_natural_freq_hz,
                                                         float                                f4_ctrl_period)
{
    float f4_omega_rad_s  = f4_natural_freq_hz * MOTOR_SPEED_DISTURBANCE_OBSERVER_TWOPI;
    float f4_omega_mult_3 = MOTOR_SPEED_DISTURBANCE_OBSERVER_THREE * f4_omega_rad_s;
    float f4_omega_cubic  = f4_omega_rad_s * f4_omega_rad_s * f4_omega_rad_s;
    float f4_gain_temp_distb;
    float f4_gain_temp_speed;

    p_st_observer->f4_ctrl_period = f4_ctrl_period;

    /* Calculate estimation gains */
    f4_gain_temp_distb = (-1.0F) * f4_omega_cubic * p_st_observer->f4_inertia;
    f4_gain_temp_speed = MOTOR_SPEED_DISTURBANCE_OBSERVER_THREE * f4_omega_rad_s * f4_omega_rad_s;
    p_st_observer->f4_gain_distubance_estimate = f4_gain_temp_distb / f4_omega_mult_3;
    p_st_observer->f4_gain_speed_estimate      = f4_gain_temp_speed / f4_omega_mult_3;

    rm_motor_speed_disturb_obs_lpf_gain_calc(&p_st_observer->st_lpf, f4_omega_mult_3, f4_ctrl_period);
}                                      /* End of function rm_motor_speed_disturb_obs_natural_freq_set */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_lpf_gain_calc
 * Description   : Gain Calculation for LPF
 * Arguments     : p_st_lpf - LPF structure (pointer)
 *                 f4_omega        - Natural frequency
 *                 f4_ctrl_period  - Control period
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_disturb_obs_lpf_gain_calc (motor_speed_lpf_t * p_st_lpf, float f4_omega,
                                                      float f4_ctrl_period)
{
    p_st_lpf->f_omega_t = f4_omega * f4_ctrl_period;
    p_st_lpf->f_gain_ka = (MOTOR_SPEED_DISTURBANCE_OBSERVER_TWO - p_st_lpf->f_omega_t) /
                          (p_st_lpf->f_omega_t + MOTOR_SPEED_DISTURBANCE_OBSERVER_TWO);
    p_st_lpf->f_gain_kb = p_st_lpf->f_omega_t /
                          (p_st_lpf->f_omega_t + MOTOR_SPEED_DISTURBANCE_OBSERVER_TWO);
}                                      /* End of function rm_motor_speed_disturb_obs_lpf_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_lpf
 * Description   :Low-pass filter using bilinear transformation
 * Arguments     : p_st_lpf - LPF structure (pointer)
 *              : f4_input        - Input value
 * Return Value  : Filtered value
 **********************************************************************************************************************/
static float rm_motor_speed_disturb_obs_lpf (motor_speed_lpf_t * p_st_lpf, float f4_input)
{
    float f4_temp0;

    f4_temp0  = (p_st_lpf->f_gain_ka * p_st_lpf->f_pre_output);
    f4_temp0 += (p_st_lpf->f_gain_kb * (f4_input + p_st_lpf->f_pre_input));

    p_st_lpf->f_pre_input  = f4_input;
    p_st_lpf->f_pre_output = f4_temp0;

    return f4_temp0;
}                                      /* End of function rm_motor_speed_disturb_obs_lpf */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_disturb_obs_lpf_init
 * Description   : Initialize  variables of LPF
 * Arguments     : p_st_lpf - First order LPF structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_disturb_obs_lpf_init (motor_speed_lpf_t * p_st_lpf)
{
    p_st_lpf->f_pre_output = 0.0F;
    p_st_lpf->f_pre_input  = 0.0F;
}                                      /* End of function rm_motor_speed_disturb_obs_lpf_init */
