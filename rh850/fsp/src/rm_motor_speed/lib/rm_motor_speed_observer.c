/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_motor_speed_observer.c
 * Description : Definitions of a speed observer processes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/

/* Standard library headers */
#include <stdint.h>
#include <math.h>

/* Main associated header file */
#include "rm_motor_speed.h"            /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_motor_speed_library.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* design parameter */
#define     MOTOR_SPEED_OBSERVER_HPF_OMEGA    (1.0F) /* natural frequency for speed observer HPF */

#define     MOTOR_SPEED_OBSERVER_TWO          (2.0F)
#define     MOTOR_SPEED_OBSERVER_FOUR         (4.0F)
#define     MOTOR_SPEED_OBSERVER_EIGHT        (8.0F)
#define     MOTOR_SPEED_OBSERVER_TWOPI        (3.14159265358979F * 2.0F)

/***********************************************************************************************************************
 * Prototype definitions
 **********************************************************************************************************************/

/* control gains calculation */

/***********************************************************************************************************************
 * Prototype definition of static functions
 **********************************************************************************************************************/
static void  r_motor_speed_secondorderlpffinit(motor_speed_2nd_order_lpf_t * p_lpf);
static void  r_motor_speed_secondorderlpffreset(motor_speed_2nd_order_lpf_t * p_lpf);
static float r_motor_speed_secondorderlpff(motor_speed_2nd_order_lpf_t * p_lpf, float f4_input); /* PRQA S 5209 EOF # Advisory D-4.6 */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_observer_init
 * Description   : Initialize variables when speed observer init
 * Arguments     : p_sob               - speed observer structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_observer_init (motor_speed_observer_t * p_sob)
{
    /* speed observer */
    p_sob->f4_speed_rad             = 0.0F;
    p_sob->f4_ref_torque            = 0.0F;
    p_sob->f4_ref_pre_torque        = 0.0F;
    p_sob->f4_ref_speed_rad         = 0.0F;
    p_sob->f4_ref_pre_speed_rad     = 0.0F;
    p_sob->f4_hpf_ref_speed_rad     = 0.0F;
    p_sob->f4_hpf_ref_pre_speed_rad = 0.0F;
    p_sob->f4_hpf_omega             = MOTOR_SPEED_OBSERVER_HPF_OMEGA;
    r_motor_speed_secondorderlpffinit(&p_sob->st_lpf);
}                                      /* End of function rm_motor_speed_observer_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_observer_reset
 * Description   : Reset variables when speed observer control
 * Arguments     : p_sob               - speed observer structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_observer_reset (motor_speed_observer_t * p_sob)
{
    /* speed observer */
    p_sob->f4_speed_rad             = 0.0F;
    p_sob->f4_ref_torque            = 0.0F;
    p_sob->f4_ref_pre_torque        = 0.0F;
    p_sob->f4_ref_speed_rad         = 0.0F;
    p_sob->f4_ref_pre_speed_rad     = 0.0F;
    p_sob->f4_hpf_ref_speed_rad     = 0.0F;
    p_sob->f4_hpf_ref_pre_speed_rad = 0.0F;
    r_motor_speed_secondorderlpffreset(&p_sob->st_lpf);
}                                      /* End of function rm_motor_speed_observer_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_observer_gain_calc
 * Description   : Initialize variables when motor control reset
 * Arguments     : p_sob               - The speed observer structure
 *                 p_design_params     - The pointer to the design parameter structure
 *                 f4_speed_ctrl_period - control period for speed loop
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_observer_gain_calc (motor_speed_observer_t            * p_sob,
                                        const motor_speed_design_params_t * p_design_params,
                                        float                               f4_speed_ctrl_period)
{
    float f4_temp0;
    float f4_temp1;
    float f4_temp2;

    /* speed observer HPF */
    f4_temp0         = MOTOR_SPEED_OBSERVER_TWOPI * p_sob->f4_hpf_omega;
    f4_temp1         = MOTOR_SPEED_OBSERVER_TWO / f4_speed_ctrl_period;
    p_sob->f4_hpf_k1 = 1.0F / (f4_temp0 + f4_temp1);
    p_sob->f4_hpf_k2 = f4_temp1;
    p_sob->f4_hpf_k3 = -(1.0F - f4_temp1);

    /* speed observer */
    p_sob->st_lpf.f4_omega_t =
        (MOTOR_SPEED_OBSERVER_TWOPI * p_design_params->f_observer_omega) * f4_speed_ctrl_period;
    p_sob->st_lpf.f4_omega2_t =
        p_sob->st_lpf.f4_omega_t * (MOTOR_SPEED_OBSERVER_TWOPI * p_design_params->f_observer_omega);
    p_sob->st_lpf.f4_omega2_t2 = p_sob->st_lpf.f4_omega2_t * f4_speed_ctrl_period;

    f4_temp0     = p_design_params->f_observer_zeta * p_sob->st_lpf.f4_omega_t;
    p_sob->f4_k1 = (MOTOR_SPEED_OBSERVER_TWO * (f4_temp0 + 1.0F)) / p_sob->st_lpf.f4_omega2_t;
    p_sob->f4_k2 = (MOTOR_SPEED_OBSERVER_TWO * (f4_temp0 - 1.0F)) / p_sob->st_lpf.f4_omega2_t;

    f4_temp0                 = MOTOR_SPEED_OBSERVER_FOUR / p_sob->st_lpf.f4_omega2_t2;
    f4_temp1                 = MOTOR_SPEED_OBSERVER_FOUR * p_design_params->f_observer_zeta;
    f4_temp2                 = (f4_temp1 / p_sob->st_lpf.f4_omega_t) + 1.0F;
    f4_temp1                 = -f4_temp1 / p_sob->st_lpf.f4_omega_t;
    p_sob->st_lpf.f4_gain_ka = 1.0F / (f4_temp0 + f4_temp2);
    p_sob->st_lpf.f4_gain_kb = MOTOR_SPEED_OBSERVER_TWO - (MOTOR_SPEED_OBSERVER_EIGHT / p_sob->st_lpf.f4_omega2_t2);
    p_sob->st_lpf.f4_gain_kc = (MOTOR_SPEED_OBSERVER_FOUR / p_sob->st_lpf.f4_omega2_t2) + (f4_temp1 + 1.0F);
}                                                                             /* End of function rm_motor_speed_observer_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_observer
 * Description   : speed observer
 * Arguments     : p_sob           - speed observer structure
 *                 p_motor         - The pointer to the motor parameter structure
 *                 f4_iq_ref        - reference iq [A]
 *                 f4_speed_rad     - motor speed [rad/s]
 * Return Value  : f4_ref_speed_sob - observer output speed [rad/s]
 **********************************************************************************************************************/
float rm_motor_speed_observer (motor_speed_observer_t              * p_sob,
                               const motor_speed_motor_parameter_t * p_motor, /* PRQA S 1710 EOF # Advisory D-4.5 */
                               float                                 f4_iq_ref,
                               float                                 f4_speed_rad)
{
    float f4_temp0;
    float f4_temp1;
    float f4_temp2;
    float f4_sob_ref_speed;

    /* HPF */
    p_sob->f4_ref_pre_torque        = p_sob->f4_ref_torque;
    p_sob->f4_ref_torque            = f4_iq_ref * (float) p_motor->u2_mtr_pp * p_motor->f4_mtr_m;
    f4_temp1                        = p_sob->f4_hpf_k2 * (p_sob->f4_ref_torque - p_sob->f4_ref_pre_torque);
    p_sob->f4_hpf_ref_pre_speed_rad = p_sob->f4_hpf_ref_speed_rad;
    f4_temp2                        = p_sob->f4_hpf_k3 * p_sob->f4_hpf_ref_pre_speed_rad;
    p_sob->f4_hpf_ref_speed_rad     = p_sob->f4_hpf_k1 * (f4_temp1 + f4_temp2);

    f4_temp0 = (float) p_motor->u2_mtr_pp / p_motor->f4_mtr_j;
    f4_temp1 = f4_temp0 * p_sob->f4_hpf_ref_speed_rad;
    f4_temp2 = f4_temp0 * p_sob->f4_hpf_ref_pre_speed_rad;

    /* 2nd LPF */
    f4_temp1 = p_sob->f4_k1 * f4_temp1;
    f4_temp2 = p_sob->f4_k2 * f4_temp2;
    p_sob->f4_ref_pre_speed_rad = p_sob->f4_ref_speed_rad;
    p_sob->f4_ref_speed_rad     = f4_temp1 + f4_temp2 - p_sob->f4_ref_pre_speed_rad;

    p_sob->f4_speed_rad = p_sob->f4_ref_speed_rad + f4_speed_rad;

    /* 2nd order LPF */
    f4_sob_ref_speed = r_motor_speed_secondorderlpff(&p_sob->st_lpf, p_sob->f4_speed_rad);

    return f4_sob_ref_speed;
}                                      /* End of function rm_motor_speed_observer */

/***********************************************************************************************************************
 * Function Name : r_motor_speed_secondorderlpffinit
 * Description   : Initialize Second Order LPF
 * Arguments     : p_lpf - Second order LPF structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void r_motor_speed_secondorderlpffinit (motor_speed_2nd_order_lpf_t * p_lpf)
{
    r_motor_speed_secondorderlpffreset(p_lpf);
    p_lpf->f4_omega_t   = 0.0F;
    p_lpf->f4_omega2_t  = 0.0F;
    p_lpf->f4_omega2_t2 = 0.0F;
    p_lpf->f4_gain_ka   = 0.0F;
    p_lpf->f4_gain_kb   = 0.0F;
    p_lpf->f4_gain_kc   = 0.0F;
}                                      /* End of function r_motor_speed_secondorderlpffinit */

/***********************************************************************************************************************
 * Function Name : r_motor_speed_secondorderlpffreset
 * Description   : Reset Second Order LPF
 * Arguments     : p_lpf - Second order LPF structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void r_motor_speed_secondorderlpffreset (motor_speed_2nd_order_lpf_t * p_lpf)
{
    p_lpf->f4_pre_output  = 0.0F;
    p_lpf->f4_pre2_output = 0.0F;
    p_lpf->f4_pre_input   = 0.0F;
    p_lpf->f4_pre2_input  = 0.0F;
}                                      /* End of function r_motor_speed_secondorderlpffreset */

/***********************************************************************************************************************
 * Function Name : r_motor_speed_secondorderlpff
 * Description   : Second Order LPF
 * Arguments     : p_lpf   - Second order LPF structure (pointer)
 *                 f4_input - Input value
 * Return Value  : Filtered value
 **********************************************************************************************************************/
static float r_motor_speed_secondorderlpff (motor_speed_2nd_order_lpf_t * p_lpf, float f4_input)
{
    float f4_temp1;
    float f4_temp2;
    float f4_temp3;
    float f4_output;

    f4_temp1  = p_lpf->f4_gain_kb * p_lpf->f4_pre_output;
    f4_temp2  = p_lpf->f4_gain_kc * p_lpf->f4_pre2_output;
    f4_temp3  = f4_input + (MOTOR_SPEED_OBSERVER_TWO * (p_lpf->f4_pre_input)) + p_lpf->f4_pre2_input;
    f4_output = p_lpf->f4_gain_ka * (f4_temp3 - f4_temp1 - f4_temp2);

    p_lpf->f4_pre2_input = p_lpf->f4_pre_input;
    p_lpf->f4_pre_input  = f4_input;

    p_lpf->f4_pre2_output = p_lpf->f4_pre_output;
    p_lpf->f4_pre_output  = f4_output;

    return f4_output;
}                                      /* End of function r_motor_speed_secondorderlpff */
