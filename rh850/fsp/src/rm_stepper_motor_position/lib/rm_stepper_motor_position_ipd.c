/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_stepper_motor_position_ipd.c
 * Description : IPD control processes implementation
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 ***********************************************************************************************************************/

/* Standard library headers */
#include <math.h>
#include "rm_stepper_motor_position.h" /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_stepper_motor_position_library.h"

/***********************************************************************************************************************
 * MACRO Definitions
 ***********************************************************************************************************************/
#define     RM_STEPPER_MOTOR_POSITION_IPD_HALF     (0.5F)
#define     RM_STEPPER_MOTOR_POSITION_IPD_TWO      (2.0F)
#define     RM_STEPPER_MOTOR_POSITION_IPD_FOUR     (4.0F)
#define     RM_STEPPER_MOTOR_POSITION_IPD_EIGHT    (8.0F)

/***********************************************************************************************************************
 * Prototype Definition of functions
 ***********************************************************************************************************************/

static float rm_stepper_motor_position_limitf_abs(float f4_value, float f4_limit_value); /* PRQA S 5209 EOF # Advisory D-4.6 */

static void  rm_stepper_motor_position_second_order_lpf_init(stepper_motor_position_2nd_order_lpf_t * p_lpf);
static void  rm_stepper_motor_position_second_order_lpf_reset(stepper_motor_position_2nd_order_lpf_t * p_lpf);
static float rm_stepper_motor_position_second_order_lpf(stepper_motor_position_2nd_order_lpf_t * p_lpf, float f4_input);

/***********************************************************************************************************************
 * External Functions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl_init
 * Description   : Initialize variables when IPD control init
 * Arguments     : st_ipd  - The pointer to the IPD control structure
 * Return Value  : None
 ***********************************************************************************************************************/
void rm_stepper_motor_position_ipd_ctrl_init (stepper_motor_position_ipd_t                        * st_ipd, /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
                                              stepper_motor_position_ipd_lpf_t                      ipd_lpf,
                                              const stepper_motor_position_ipd_design_parameter_t * d_param)
{
    /* I-PD control */
    st_ipd->u1_ipd_lpf_flag = ipd_lpf;

    st_ipd->f4_ipd_pos_kp_ratio  = d_param->f4_ipd_pos_kp_ratio;
    st_ipd->f4_ipd_pos_ff_ratio  = d_param->f4_ipd_pos_ff_ratio;
    st_ipd->f4_ipd_speed_k_ratio = d_param->f4_ipd_speed_k_ratio;
    st_ipd->f4_ipd_err_limit_1   = d_param->f4_ipd_err_limit_1;
    st_ipd->f4_ipd_err_limit_2   = d_param->f4_ipd_err_limit_2;
    st_ipd->f4_ipd_lpf_omega     = d_param->f4_ipd_lpf_omega;
    st_ipd->f4_ipd_lpf_zeta      = d_param->f4_ipd_lpf_zeta;

    rm_stepper_motor_position_ipd_ctrl_reset(st_ipd);
    rm_stepper_motor_position_second_order_lpf_init(&(st_ipd->st_pos_lpf));
}                                      /* End of function rm_stepper_motor_position_ipd_ctrl_init */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl_reset
 * Description   : Reset variables when IPD control
 * Arguments     : st_ipd  - The pointer to the IPD control structure
 * Return Value  : None
 ***********************************************************************************************************************/
void rm_stepper_motor_position_ipd_ctrl_reset (stepper_motor_position_ipd_t * st_ipd)
{
    /* I-PD control */
    st_ipd->f4_ref_pos_pre_rad_ctrl   = 0.0F;
    st_ipd->f4_ipd_pos_1st_fb_rad     = 0.0F;
    st_ipd->f4_ipd_pos_1st_fb_pre_rad = 0.0F;
    st_ipd->f4_ipd_pos_2nd_fb_rad     = 0.0F;
    st_ipd->f4_ipd_ref_pos_rad        = 0.0F;
    st_ipd->f4_ipd_err_rad            = 0.0F;
    st_ipd->f4_ipd_pos_ff_rad         = 0.0F;
    st_ipd->f4_ipd_pos_p_rad          = 0.0F;
    st_ipd->f4_ipd_ref_speed_rad      = 0.0F;

    /* position LPF structure */
    st_ipd->st_pos_lpf.f4_pre_input   = 0.0F;
    st_ipd->st_pos_lpf.f4_pre2_input  = 0.0F;
    st_ipd->st_pos_lpf.f4_pre_output  = 0.0F;
    st_ipd->st_pos_lpf.f4_pre2_output = 0.0F;

    rm_stepper_motor_position_second_order_lpf_reset(&(st_ipd->st_pos_lpf));
}                                      /* End of function rm_stepper_motor_position_ipd_ctrl_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl_gain_calc
 * Description   : Initialize variables when motor control reset
 * Arguments     : st_motor             - The pointer to the motor parameter structure
 *                 st_ipd               - The pointer to the IPD control structure
 *                 f4_pos_omega         - Natural frequency for loop gain design
 *                 f4_speed_ctrl_period - control period for speed roop
 * Return Value  : None
 ***********************************************************************************************************************/
void rm_stepper_motor_position_ipd_ctrl_gain_calc (const stepper_motor_position_motor_parameter_t * st_motor,
                                                   stepper_motor_position_ipd_t                   * st_ipd,
                                                   float                                            f4_pos_omega,
                                                   float                                            f4_speed_ctrl_period)
{
    float f4_temp0;
    float f4_temp1;
    float f4_temp2;
    float f4_pos_kp;

    /* speed I-PD gain */
    f4_temp0               = (float) st_motor->u2_mtr_pp * (float) st_motor->u2_mtr_pp * st_motor->f4_mtr_m;
    f4_temp1               = st_ipd->f4_ipd_speed_k_ratio * (STEPPER_MOTOR_POSITION_TWOPI * f4_pos_omega);
    st_ipd->f4_ipd_speed_k = (f4_temp1 * st_motor->f4_mtr_j) / f4_temp0;

    /* position I-PD gain */
    f4_temp0                = STEPPER_MOTOR_POSITION_TWOPI * f4_pos_omega;
    f4_pos_kp               = f4_temp0;
    st_ipd->f4_ipd_pos_k    = ((f4_temp0 * f4_temp0) * RM_STEPPER_MOTOR_POSITION_IPD_HALF) * f4_speed_ctrl_period;
    st_ipd->f4_ipd_pos_fb_k = RM_STEPPER_MOTOR_POSITION_IPD_TWO / (f4_temp0 * f4_speed_ctrl_period);
    st_ipd->f4_ipd_pos_ff_k = st_ipd->f4_ipd_pos_fb_k;
    st_ipd->f4_ipd_pos_kp   = st_ipd->f4_ipd_pos_kp_ratio * f4_pos_kp;

    /* position LPF */
    st_ipd->st_pos_lpf.f4_omega_t  = (STEPPER_MOTOR_POSITION_TWOPI * st_ipd->f4_ipd_lpf_omega) * f4_speed_ctrl_period;
    st_ipd->st_pos_lpf.f4_omega2_t = st_ipd->st_pos_lpf.f4_omega_t *
                                     (STEPPER_MOTOR_POSITION_TWOPI * st_ipd->f4_ipd_lpf_omega);
    st_ipd->st_pos_lpf.f4_omega2_t2 = st_ipd->st_pos_lpf.f4_omega2_t * f4_speed_ctrl_period;

    f4_temp0 = RM_STEPPER_MOTOR_POSITION_IPD_FOUR / st_ipd->st_pos_lpf.f4_omega2_t2;
    f4_temp1 = RM_STEPPER_MOTOR_POSITION_IPD_FOUR * st_ipd->f4_ipd_lpf_zeta;
    f4_temp2 = (f4_temp1 / st_ipd->st_pos_lpf.f4_omega_t) + 1.0F;
    f4_temp1 = -f4_temp1 / st_ipd->st_pos_lpf.f4_omega_t;
    st_ipd->st_pos_lpf.f4_gain_ka = 1.0F / (f4_temp0 + f4_temp2);
    st_ipd->st_pos_lpf.f4_gain_kb = RM_STEPPER_MOTOR_POSITION_IPD_TWO -
                                    (RM_STEPPER_MOTOR_POSITION_IPD_EIGHT / st_ipd->st_pos_lpf.f4_omega2_t2);
    st_ipd->st_pos_lpf.f4_gain_kc = (RM_STEPPER_MOTOR_POSITION_IPD_FOUR / st_ipd->st_pos_lpf.f4_omega2_t2) +
                                    (f4_temp1 + 1.0F);
}                                                                                        /* End of function rm_stepper_motor_position_ipd_ctrl_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_speed_p_ctrl
 * Description   : Position propotional control for IPD
 * Arguments     : st_ipd            - The pointer to the IPD control structure
 *                 f4_ref_speed_rad  - command speed value [rad/s]
 *                 f4_speed_rad      - speed [rad/s]
 * Return Value  : f4_iq_ref_calc    - q axis current reference
 ***********************************************************************************************************************/
float rm_stepper_motor_position_ipd_speed_p_ctrl (stepper_motor_position_ipd_t * st_ipd, /* PRQA S 3673 # Advisory R-8.13 */
                                                  float                          f4_ref_speed_rad,
                                                  float                          f4_speed_rad)
{
    float f4_iq_ref_calc;
    float f4_speed_err;

    /* (2*Wo) / K */
    f4_speed_err   = f4_ref_speed_rad - f4_speed_rad;
    f4_iq_ref_calc = st_ipd->f4_ipd_speed_k * f4_speed_err;

    return f4_iq_ref_calc;
}                                      /* End of function rm_stepper_motor_position_ipd_speed_p_ctrl */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_error_calc
 * Description   : position error calcuration for IPD
 * Arguments     : st_ipd               - The pointer to the IPD control structure
 *                 f4_pos_rad           - position [rad]
 *                 f4_ref_pos_rad_ctrl  - command position value for control
 * Return Value  : f4_pos_err           - position error [rad]
 ***********************************************************************************************************************/
float rm_stepper_motor_position_ipd_error_calc (stepper_motor_position_ipd_t * st_ipd,
                                                float                          f4_pos_rad,
                                                float                          f4_ref_pos_rad_ctrl)
{
    float f4_ref_pos_err;
    float f4_pos_err;
    float f4_pos_ff_gain;

    /* the difference of reference position */
    f4_ref_pos_err = f4_ref_pos_rad_ctrl - st_ipd->f4_ref_pos_pre_rad_ctrl;
    st_ipd->f4_ref_pos_pre_rad_ctrl = f4_ref_pos_rad_ctrl;

    /* position feed-forward gain */
    f4_pos_ff_gain = st_ipd->f4_ipd_pos_ff_ratio * st_ipd->f4_ipd_pos_ff_k;

    /* position feed-forward */
    st_ipd->f4_ipd_pos_ff_rad = f4_ref_pos_err * f4_pos_ff_gain;

    /* 2nd order LPF of feedback position */
    if (STEPPER_MOTOR_POSITION_IPD_LPF_ENABLE == st_ipd->u1_ipd_lpf_flag)
    {
        st_ipd->f4_ipd_pos_1st_fb_rad = rm_stepper_motor_position_second_order_lpf(&(st_ipd->st_pos_lpf), f4_pos_rad);
    }
    else
    {
        st_ipd->f4_ipd_pos_1st_fb_rad = f4_pos_rad;
    }

    /* reference position + feed-forward position */
    st_ipd->f4_ipd_ref_pos_rad = (f4_ref_pos_rad_ctrl + st_ipd->f4_ipd_pos_ff_rad);

    /* error calc */
    f4_pos_err = st_ipd->f4_ipd_ref_pos_rad - st_ipd->f4_ipd_pos_1st_fb_rad;

    return f4_pos_err;
}                                      /* End of function rm_stepper_motor_position_ipd_error_calc */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl
 * Description   : IPD control
 * Arguments     : st_ipd                - The pointer to the IPD control structure
 *                 st_motor              - The pointer to the motor parameter structure
 *                 f4_pos_err_rad        - position error [rad]
 *                 f4_max_speed_rad      - maximum speed [rad/s]
 * Return Value  : f4_speed_ref_calc_rad - Speed reference [rad/s]
 ***********************************************************************************************************************/
float rm_stepper_motor_position_ipd_ctrl (stepper_motor_position_ipd_t                   * st_ipd,
                                          const stepper_motor_position_motor_parameter_t * st_motor,
                                          float                                            f4_pos_err_rad,
                                          float                                            f4_max_speed_rad)
{
    float f4_speed_ref_calc_rad;
    float f4_limit_err;

    /* position feed-back */
    st_ipd->f4_ipd_pos_2nd_fb_rad =
        (st_ipd->f4_ipd_pos_1st_fb_rad - st_ipd->f4_ipd_pos_1st_fb_pre_rad) * st_ipd->f4_ipd_pos_fb_k;
    st_ipd->f4_ipd_pos_1st_fb_pre_rad = st_ipd->f4_ipd_pos_1st_fb_rad;

    /* position proportional control */
    st_ipd->f4_ipd_pos_p_rad = (f4_pos_err_rad - st_ipd->f4_ipd_pos_2nd_fb_rad) * st_ipd->f4_ipd_pos_kp;

    /* position error limit */
    f4_limit_err = rm_stepper_motor_position_limitf_abs(f4_pos_err_rad, st_ipd->f4_ipd_err_limit_1);

    /* 2nd error calculation */
    st_ipd->f4_ipd_err_rad = f4_limit_err - st_ipd->f4_ipd_pos_2nd_fb_rad;

    st_ipd->f4_ipd_ref_speed_rad += (st_ipd->f4_ipd_err_rad * st_ipd->f4_ipd_pos_k) * (float) st_motor->u2_mtr_pp;

    /* position error limit */
    st_ipd->f4_ipd_ref_speed_rad =
        rm_stepper_motor_position_limitf_abs(st_ipd->f4_ipd_ref_speed_rad,
                                             f4_max_speed_rad * st_ipd->f4_ipd_err_limit_2);

    /* speed reference = IPD + position proportional control*/
    f4_speed_ref_calc_rad = st_ipd->f4_ipd_ref_speed_rad + (st_ipd->f4_ipd_pos_p_rad * (float) st_motor->u2_mtr_pp);

    return f4_speed_ref_calc_rad;
}                                      /* End of function rm_stepper_motor_position_ipd_ctrl */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_limitf_abs
 * Description   : Limit with absolute value
 * Arguments     : f4_value       - Target value
 *                f4_limit_value - Limit
 * Return Value  : Limited value
 ***********************************************************************************************************************/
static float rm_stepper_motor_position_limitf_abs (float f4_value, float f4_limit_value)
{
    float f4_temp0        = 0.0F;
    float f4_return_value = f4_value;

    f4_temp0 = fabsf(f4_value);
    if (f4_temp0 > f4_limit_value)
    {
        f4_return_value = copysignf(f4_limit_value, f4_value);
    }

    return f4_return_value;
}                                      /* End of function rm_stepper_motor_position_limitf_abs */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_second_order_lpf_init
 * Description   : Initialize Second Order LPF
 * Arguments     : p_lpf - Second order LPF structure (pointer)
 * Return Value  : None
 ***********************************************************************************************************************/
static void rm_stepper_motor_position_second_order_lpf_init (stepper_motor_position_2nd_order_lpf_t * p_lpf)
{
    rm_stepper_motor_position_second_order_lpf_reset(p_lpf);
    p_lpf->f4_omega_t   = 0.0F;
    p_lpf->f4_omega2_t  = 0.0F;
    p_lpf->f4_omega2_t2 = 0.0F;
    p_lpf->f4_gain_ka   = 0.0F;
    p_lpf->f4_gain_kb   = 0.0F;
    p_lpf->f4_gain_kc   = 0.0F;
}                                      /* End of function rm_stepper_motor_position_second_order_lpf_init */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_second_order_lpf_reset
 * Description   : Reset Second Order LPF
 * Arguments     : p_lpf - Second order LPF structure (pointer)
 * Return Value  : None
 ***********************************************************************************************************************/
static void rm_stepper_motor_position_second_order_lpf_reset (stepper_motor_position_2nd_order_lpf_t * p_lpf)
{
    p_lpf->f4_pre_output  = 0.0F;
    p_lpf->f4_pre2_output = 0.0F;
    p_lpf->f4_pre_input   = 0.0F;
    p_lpf->f4_pre2_input  = 0.0F;
}                                      /* End of function rm_stepper_motor_position_second_order_lpf_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_second_order_lpf
 * Description   : Second Order LPF
 * Arguments     : p_lpf   - Second order LPF structure (pointer)
 *                 f4_input - Input value
 * Return Value  : Filtered value
 ***********************************************************************************************************************/
static float rm_stepper_motor_position_second_order_lpf (stepper_motor_position_2nd_order_lpf_t * p_lpf, float f4_input)
{
    float f4_temp1;
    float f4_temp2;
    float f4_temp3;
    float f4_output;

    f4_temp1  = p_lpf->f4_gain_kb * p_lpf->f4_pre_output;
    f4_temp2  = p_lpf->f4_gain_kc * p_lpf->f4_pre2_output;
    f4_temp3  = f4_input + (RM_STEPPER_MOTOR_POSITION_IPD_TWO * (p_lpf->f4_pre_input)) + p_lpf->f4_pre2_input;
    f4_output = p_lpf->f4_gain_ka * (f4_temp3 - f4_temp1 - f4_temp2);

    p_lpf->f4_pre2_input = p_lpf->f4_pre_input;
    p_lpf->f4_pre_input  = f4_input;

    p_lpf->f4_pre2_output = p_lpf->f4_pre_output;
    p_lpf->f4_pre_output  = f4_output;

    return f4_output;
}                                      /* End of function rm_stepper_motor_position_second_order_lpf */
