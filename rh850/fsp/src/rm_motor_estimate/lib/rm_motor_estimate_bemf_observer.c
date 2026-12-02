/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include <math.h>

/* Main associated header file */
#include "rm_motor_estimate.h"         /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_motor_estimate_library.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define  MTR_BEMF_OBS_TWOPI        (3.14159265358979F * 2.0F)
#define  MTR_BEMF_OBS_MULTIPLE2    (2.0F)
#define  MTR_BEMF_OBS_MULTIPLE3    (3.0F)
#define  MTR_BEMF_OBS_SQRT_3       (1.7320508F)

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
static void motor_bemf_obs_set_gain(motor_estimate_bemf_observer_t * p_bemf_obs,
                                    float                            f4_dt, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                    float                            f4_k1_d,
                                    float                            f4_k2_d,
                                    float                            f4_k1_q,
                                    float                            f4_k2_q);

static void  motor_angle_speed_set_gain(motor_estimate_pll_est_t * p_pll_est, float f4_kp, float f4_ki);
static float motor_current_filter_limitf_abs(float f4_value, float f4_limit_value);

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_bemf_observer
 * Description   : Estimate voltage disturbance on dq-axis
 * Arguments     : p_bemf_obs - BEMF observer structure (pointer)
 *                 f4_vd_ref - d-axis voltage reference
 *                 f4_vq_ref - q-axis voltage reference
 *                 f4_id - d-axis detected current
 *                 f4_iq - q-axis detected current
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_bemf_observer (motor_estimate_bemf_observer_t * p_bemf_obs, /* PRQA S 1712 # DP_MSR_R-5.1_UC1 */
                                      float                            f4_vd_ref,
                                      float                            f4_vq_ref,
                                      float                            f4_id,
                                      float                            f4_iq)
{
    float f4_temp0;
    float f4_l;
    float f4_r;
    motor_estimate_bemf_obs_axis_t * paxis;

    /***************************************/
    /* Estimate d-axis voltage disturbance */
    /***************************************/
    paxis = &(p_bemf_obs->st_d_axis);
    f4_l  = p_bemf_obs->st_motor_params.f4_mtr_ld;
    f4_r  = p_bemf_obs->st_motor_params.f4_mtr_r;

    /* Estimate d-axis current */
    f4_temp0  = (paxis->f4_i_pre - paxis->f4_i_est_pre);
    f4_temp0 *= (f4_l * paxis->f4_k_e_obs_1);
    f4_temp0 -= (paxis->f4_i_est_pre * f4_r);
    f4_temp0 += (f4_vd_ref + paxis->f4_d_est_pre);
    f4_temp0 *= (p_bemf_obs->f4_dt / f4_l);
    f4_temp0 += paxis->f4_i_est_pre;

    /* limitation */
    f4_temp0 = motor_current_filter_limitf_abs(f4_temp0, paxis->f4_d_est_limit);

    /* Store estimated current */
    paxis->f4_i_est_pre = f4_temp0;

    /* Estimate d-axis voltage disturbance */
    f4_temp0        = f4_id - f4_temp0;
    f4_temp0       *= (paxis->f4_k_e_obs_2 * p_bemf_obs->f4_dt);
    f4_temp0       += paxis->f4_d_est_pre;
    paxis->f4_d_est = f4_temp0;

    /* Store estimated voltage disturbance */
    paxis->f4_d_est_pre = f4_temp0;

    /* Store current */
    paxis->f4_i_pre = f4_id;

    /***************************************/
    /* Estimate q-axis voltage disturbance */
    /***************************************/
    paxis = &(p_bemf_obs->st_q_axis);
    f4_l  = p_bemf_obs->st_motor_params.f4_mtr_lq;

    /* Estimate q-axis current */
    f4_temp0  = (paxis->f4_i_pre - paxis->f4_i_est_pre);
    f4_temp0 *= (f4_l * paxis->f4_k_e_obs_1);
    f4_temp0 -= (paxis->f4_i_est_pre * f4_r);
    f4_temp0 += (f4_vq_ref + paxis->f4_d_est_pre);
    f4_temp0 *= (p_bemf_obs->f4_dt / f4_l);
    f4_temp0 += paxis->f4_i_est_pre;

    /* limitation */
    f4_temp0 = motor_current_filter_limitf_abs(f4_temp0, paxis->f4_d_est_limit);

    /* Store estimated current */
    paxis->f4_i_est_pre = f4_temp0;

    /* Estimate q-axis voltage disturbance */
    f4_temp0        = f4_iq - f4_temp0;
    f4_temp0       *= (paxis->f4_k_e_obs_2 * p_bemf_obs->f4_dt);
    f4_temp0       += paxis->f4_d_est_pre;
    paxis->f4_d_est = f4_temp0;

    /* Store estimated voltage disturbance */
    paxis->f4_d_est_pre = f4_temp0;

    /* Store current */
    paxis->f4_i_pre = f4_iq;
}                                      /* End of function rm_motor_estimate_bemf_observer */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_bemf_calc_d
 * Description   : Calculate d-axis BEMF
 * Arguments     : p_bemf_obs - BEMF observer structure (pointer)
 *                 f4_speed_rad - Motor speed
 *                 f4_iq - q-axis detected current
 * Return Value  : D-axis BEMF
 **********************************************************************************************************************/
float rm_motor_estimate_bemf_calc_d (motor_estimate_bemf_observer_t const * p_bemf_obs, float f4_speed_rad, float f4_iq)
{
    float f4_temp;
    float f4_flux_lqiq;

    f4_flux_lqiq = p_bemf_obs->st_motor_params.f4_mtr_lq * f4_iq;
    f4_temp      = (f4_speed_rad * f4_flux_lqiq) - p_bemf_obs->st_d_axis.f4_d_est;

    return f4_temp;
}                                      /* End of function rm_motor_estimate_bemf_calc_d */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_bemf_calc_q
 * Description   : Calculate q-axis BEMF
 * Arguments     : p_bemf_obs - BEMF observer structure (pointer)
 *                 f4_speed_rad - Motor speed
 *                 f4_id - d-axis detected current
 * Return Value  : Q-axis BEMF
 **********************************************************************************************************************/
float rm_motor_estimate_bemf_calc_q (motor_estimate_bemf_observer_t const * p_bemf_obs, float f4_speed_rad, float f4_id)
{
    float f4_temp;
    float f4_flux_ldid;

    f4_flux_ldid = p_bemf_obs->st_motor_params.f4_mtr_ld * f4_id;
    f4_temp      = (f4_speed_rad * (-f4_flux_ldid)) - p_bemf_obs->st_q_axis.f4_d_est;

    return f4_temp;
}                                      /* End of function rm_motor_estimate_bemf_calc_q */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_bemf_obs_reset
 * Description   : Reset BEMF observer (except for gains and limiters)
 * Arguments     : p_bemf_obs - BEMF observer structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_bemf_obs_reset (motor_estimate_bemf_observer_t * p_bemf_obs)
{
    p_bemf_obs->st_d_axis.f4_i_pre     = 0.0F;
    p_bemf_obs->st_d_axis.f4_i_est_pre = 0.0F;
    p_bemf_obs->st_d_axis.f4_d_est     = 0.0F;
    p_bemf_obs->st_d_axis.f4_d_est_pre = 0.0F;
    p_bemf_obs->st_q_axis.f4_i_pre     = 0.0F;
    p_bemf_obs->st_q_axis.f4_i_est_pre = 0.0F;
    p_bemf_obs->st_q_axis.f4_d_est     = 0.0F;
    p_bemf_obs->st_q_axis.f4_d_est_pre = 0.0F;
}                                      /* End of function rm_motor_estimate_bemf_obs_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_bemf_obs_init
 * Description   : Initialize BEMF observer
 * Arguments     : p_bemf_obs - BEMF observer structure (pointer)
 *                 p_motor_params - Motor parameters structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_bemf_obs_init (motor_estimate_bemf_observer_t         * p_bemf_obs,
                                      motor_estimate_motor_parameter_t const * p_motor_params)
{
    /* Link motor parameters */
    p_bemf_obs->st_motor_params = *p_motor_params;

    /* Reset BEMF observer*/
    rm_motor_estimate_bemf_obs_reset(p_bemf_obs);
}                                      /* End of function rm_motor_estimate_bemf_obs_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_bemf_observer_gain_calc
 * Description   : Set BEMF observer gains
 * Arguments     : p_motor -  Motor parameters structure(pointer)
 *                 p_design_params - Design parameter structure (pointer)
 *                 p_bemf_obs - BEMF observer structure (pointer)
 *                 f4_ctrl_period - The control period
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_bemf_observer_gain_calc (motor_estimate_motor_parameter_t const * p_motor,
                                                motor_estimate_extended_cfg_t const    * p_design_params,
                                                motor_estimate_bemf_observer_t         * p_bemf_obs,
                                                float                                    f4_ctrl_period)
{
    float f4_omega_rad;
    float f4_omega_rad_square;
    float f4_r_div_ld;
    float f4_k_ed_obs_1;
    float f4_k_ed_obs_2;
    float f4_k_eq_obs_1;
    float f4_k_eq_obs_2;

    /***** BEMF observer gain *****/
    f4_omega_rad        = MTR_BEMF_OBS_TWOPI * p_design_params->f_e_obs_omega;
    f4_omega_rad_square = f4_omega_rad * f4_omega_rad;
    f4_r_div_ld         = p_motor->f4_mtr_r / p_motor->f4_mtr_ld;
    f4_k_ed_obs_1       = (MTR_BEMF_OBS_MULTIPLE2 * (p_design_params->f_e_obs_zeta * f4_omega_rad)) - f4_r_div_ld;
    f4_k_ed_obs_2       = f4_omega_rad_square * p_motor->f4_mtr_ld;
    f4_r_div_ld         = p_motor->f4_mtr_r / p_motor->f4_mtr_lq;
    f4_k_eq_obs_1       = (MTR_BEMF_OBS_MULTIPLE2 * (p_design_params->f_e_obs_zeta * f4_omega_rad)) - f4_r_div_ld;
    f4_k_eq_obs_2       = f4_omega_rad_square * p_motor->f4_mtr_lq;

    /* Set gains */
    motor_bemf_obs_set_gain(p_bemf_obs, f4_ctrl_period, f4_k_ed_obs_1, f4_k_ed_obs_2, f4_k_eq_obs_1, f4_k_eq_obs_2);

    /* Limit calculation */
    p_bemf_obs->st_d_axis.f4_d_est_limit = p_motor->f4_mtr_nominal_current * MTR_BEMF_OBS_SQRT_3 *
                                           MTR_BEMF_OBS_MULTIPLE3;
    p_bemf_obs->st_q_axis.f4_d_est_limit = p_motor->f4_mtr_nominal_current * MTR_BEMF_OBS_SQRT_3 *
                                           MTR_BEMF_OBS_MULTIPLE3;
}                                      /* End of function rm_motor_estimate_bemf_observer_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_speed_pll
 * Description   : Calculate angle and speed using BEMF observer
 * Arguments     : p_pll_est - PLL estimator structure (pointer)
 *                 f4_phase_err - Estimated phase error from actual rotor electrical angle
 *                 f4_speed - Electrical speed (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_speed_pll (motor_estimate_pll_est_t * p_pll_est, float f4_phase_err, float * p_f4_speed)
{
    float f4_temp0;
    float f4_temp1;

    f4_temp0 = -f4_phase_err;

    /* Speed calculation*/
    f4_temp1 = f4_temp0 * p_pll_est->f4_kp_est_speed;
    p_pll_est->f4_i_est_speed += (f4_temp0 * p_pll_est->f4_ki_est_speed);
    *p_f4_speed                = f4_temp1 + p_pll_est->f4_i_est_speed;
}                                      /* End of function rm_motor_estimate_speed_pll */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_speed_gain_calc
 * Description   : Set angle/speed estimator gains
 * Arguments     : p_design_params - Design parameter structure (pointer)
 *                 p_pll_est - PLL estimator structure (pointer)
 *                 f4_ctrl_period - The control period
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_speed_gain_calc (motor_estimate_extended_cfg_t const * p_design_params,
                                        motor_estimate_pll_est_t            * p_pll_est,
                                        float                                 f4_ctrl_period)
{
    float f4_temp0;
    float f4_kp_speed_estimation;
    float f4_ki_speed_estimation;

    /***** PLL Speed estimate loop gain *****/
    f4_temp0               = MTR_BEMF_OBS_TWOPI * p_design_params->f_pll_est_omega;
    f4_kp_speed_estimation = MTR_BEMF_OBS_MULTIPLE2 * (f4_temp0 * p_design_params->f_pll_est_zeta);
    f4_ki_speed_estimation = (f4_temp0 * f4_temp0) * f4_ctrl_period;

    /* Set gains */
    motor_angle_speed_set_gain(p_pll_est, f4_kp_speed_estimation, f4_ki_speed_estimation);
}                                      /* End of function rm_motor_estimate_speed_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_estimate_speed_reset
 * Description   : Reset angle/speed estimator (except for gains and limiters)
 * Arguments     : p_pll_est - PLL estimator structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_estimate_speed_reset (motor_estimate_pll_est_t * p_pll_est)
{
    p_pll_est->f4_i_est_speed = 0.0F;
}                                      /* End of function rm_motor_estimate_speed_reset */

/***********************************************************************************************************************
 * Function Name : motor_bemf_obs_set_gain
 * Description   : Set BEMF observer gains
 * Arguments     : p_bemf_obs - BEMF observer structure (pointer)
 *                 f4_dt - Control period
 *                 f4_k1_d, f4_k2_d, f4_k1_q, f4_k2_q - BEMF estimation gains
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_bemf_obs_set_gain (motor_estimate_bemf_observer_t * p_bemf_obs,
                                     float                            f4_dt,
                                     float                            f4_k1_d,
                                     float                            f4_k2_d,
                                     float                            f4_k1_q,
                                     float                            f4_k2_q)
{
    /* Setup control period */
    p_bemf_obs->f4_dt = f4_dt;

    /* Setup gains */
    p_bemf_obs->st_d_axis.f4_k_e_obs_1 = f4_k1_d;
    p_bemf_obs->st_d_axis.f4_k_e_obs_2 = f4_k2_d;
    p_bemf_obs->st_q_axis.f4_k_e_obs_1 = f4_k1_q;
    p_bemf_obs->st_q_axis.f4_k_e_obs_2 = f4_k2_q;
}                                      /* End of function motor_bemf_obs_set_gain */

/***********************************************************************************************************************
 * Function Name : motor_angle_speed_set_gain
 * Description   : Set angle/speed estimator gains
 * Arguments     : p_pll_est - PLL estimator structure (pointer)
 *                 f4_kp - The proportional gain for PLL
 *                 f4_ki - The integral gain for PLL
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_angle_speed_set_gain (motor_estimate_pll_est_t * p_pll_est, float f4_kp, float f4_ki)
{
    /* Setup gains */
    p_pll_est->f4_kp_est_speed = f4_kp;
    p_pll_est->f4_ki_est_speed = f4_ki;
}                                      /* End of function motor_angle_speed_set_gain */

/***********************************************************************************************************************
 * Function Name : motor_current_filter_limitf_abs
 * Description   : Limit with absolute value
 * Arguments     : f4_value       - Target value
 *                 f4_limit_value - Limit
 * Return Value  : Limited value
 **********************************************************************************************************************/
static float motor_current_filter_limitf_abs (float f4_value, float f4_limit_value)
{
    float f4_temp;
    float f4_value_val = f4_value;
    f4_temp = fabsf(f4_value_val);
    if (f4_temp > f4_limit_value)
    {
        f4_value_val = copysignf(f4_limit_value, f4_value_val); /* PRQA S 1338 # Advisory R-17.8 */
    }

    return f4_value_val;
}                                                               /* End of function motor_current_filter_limitf_abs */
