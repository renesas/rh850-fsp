/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_motor_speed_opl_damp_ctrl.c
 * Description : The processes of open-loop damping control
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/

/* Standard library headers */
#include <math.h>

/* Main associated header file */
#include "rm_motor_speed.h"            /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_motor_speed_library.h"
#define     OPL_MTR_TWOPI       (3.14159265358979F * 2.0F)
#define     OPL_MULTIPLE_TWO    (2.0F)

/***********************************************************************************************************************
 * Prototype definitions
 **********************************************************************************************************************/
static void rm_motor_speed_opl_damp_set_limit(motor_speed_oldamp_sub_t * p_opl_damp, float f4_limit_rate); /* PRQA S 5209 EOF # Advisory D-4.6 */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_opl_damp_ctrl
 * Description   : Open-loop damping control
 * Arguments     : p_opl_damp - damping control structure (pointer)
 *                 f4_ed - d-axis BEMF
 *                 f4_speed_ref - reference speed
 * Return Value  : Feedback value for reference speed
 **********************************************************************************************************************/
float rm_motor_speed_opl_damp_ctrl (motor_speed_oldamp_sub_t * p_opl_damp, float f4_ed, float f4_speed_ref)
{
    float f4_temp0;
    float f4_temp_ed_lpf_output;
    float f4_temp_delta_ed;
    float f4_temp_damp_comp_gain;
    float f4_temp_damp_comp_speed;

    /* HPF for ed */
    f4_temp_ed_lpf_output = rm_motor_speed_first_order_lpf(&p_opl_damp->st_ed_lpf, f4_ed);
    f4_temp_delta_ed      = f4_ed - f4_temp_ed_lpf_output;

    /* Calculate feedback speed */
    if (f4_speed_ref < 0.0F)
    {
        f4_temp_damp_comp_gain = -(p_opl_damp->f_damp_comp_gain);
    }
    else if (f4_speed_ref > 0.0F)
    {
        f4_temp_damp_comp_gain = p_opl_damp->f_damp_comp_gain;
    }
    else
    {
        f4_temp_damp_comp_gain = 0.0F;
    }

    f4_temp_damp_comp_speed = f4_temp_delta_ed * f4_temp_damp_comp_gain;

    /* Feedback speed limit */
    f4_temp0                = f4_speed_ref * p_opl_damp->f_fb_speed_limit_rate;
    f4_temp0                = fabsf(f4_temp0);
    f4_temp_damp_comp_speed = rm_motor_speed_limitfabs(f4_temp_damp_comp_speed, f4_temp0);

    return f4_temp_damp_comp_speed;
}                                      /* End of function rm_motor_speed_opl_damp_ctrl */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_opl_damp_init
 * Description   : Initializes open-loop damping control
 * Arguments     : p_opl_damp - Open-loop damping control structure (pointer)
 *                 f4_fb_speed_limit_rate -  Rate of reference speed for feedback speed limiter
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_opl_damp_init (motor_speed_oldamp_sub_t * p_opl_damp, float f4_fb_speed_limit_rate)
{
    /* Setup initial limiters */
    rm_motor_speed_opl_damp_set_limit(p_opl_damp, f4_fb_speed_limit_rate);

    /* Reset open-loop damping control */
    rm_motor_speed_opl_damp_reset(p_opl_damp);
}                                      /* End of function rm_motor_speed_opl_damp_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_opl_damp_reset
 * Description   : Resets open-loop damping control (except for gains and limiters)
 * Arguments     : p_opl_damp - Open-loop damping control structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_opl_damp_reset (motor_speed_oldamp_sub_t * p_opl_damp)
{
    p_opl_damp->st_ed_lpf.f_pre_output = 0.0F;
    p_opl_damp->st_ed_lpf.f_pre_input  = 0.0F;
}                                      /* End of function rm_motor_speed_opl_damp_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_opl_damp_r_set_gain
 * Description   : Designs and sets open-loop damping control gains
 * Arguments     : p_opl_damp - Open-loop damping control structure (pointer)
 *                 u2_pp - Pole pairs
 *                 f4_ke - Magnetic flux [Wb]
 *                 f4_j - Inertia [kgm^2]
 *                 f4_zeta - Damping ratio of open-loop damping control
 *                 f4_ed_hpf_fc - Cutoff frequency of HPF for ed [Hz]
 *                 f4_opl_current - The current (Id reference)[A] in open-loop
 *                 f4_id_down_speed - Sensor-less control switch speed [rad/s]
 *                 f4_tc - Control period [s]
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_opl_damp_r_set_gain (motor_speed_oldamp_sub_t * p_opl_damp,
                                         uint16_t                   u2_pp,
                                         float                      f4_ke,
                                         float                      f4_j,
                                         float                      f4_zeta,
                                         float                      f4_ed_hpf_fc,
                                         float                      f4_opl_current,
                                         float                      f4_id_down_speed,
                                         float                      f4_tc)
{
    float f4_temp0;

    /* Setup gains */
    f4_temp0  = OPL_MULTIPLE_TWO * ((float) u2_pp * f4_zeta);
    f4_temp0 *= sqrtf((f4_ke * f4_opl_current) / f4_j);
    p_opl_damp->f_damp_comp_gain = f4_temp0 / (f4_ke * f4_id_down_speed);
    f4_temp0 = (OPL_MTR_TWOPI * f4_ed_hpf_fc) * f4_tc;
    p_opl_damp->st_ed_lpf.f_omega_t = f4_temp0;
    p_opl_damp->st_ed_lpf.f_gain_ka = (OPL_MULTIPLE_TWO - f4_temp0) / (OPL_MULTIPLE_TWO + f4_temp0);
    p_opl_damp->st_ed_lpf.f_gain_kb = f4_temp0 / (OPL_MULTIPLE_TWO + f4_temp0);
}                                      /* End of function rm_motor_speed_opl_damp_r_set_gain */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_opl_damp_set_limit
 * Description   : Sets open-loop damping control limiters
 * Arguments     : p_opl_damp - Open-loop damping control structure (pointer)
 *                 f4_limit_rate - Rate of reference speed for feedback speed limiter
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_opl_damp_set_limit (motor_speed_oldamp_sub_t * p_opl_damp, float f4_limit_rate)
{
    /* Setup limiters */
    p_opl_damp->f_fb_speed_limit_rate = f4_limit_rate;
}                                      /* End of function rm_motor_speed_opl_damp_set_limit */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_limitfabs
 * Description   : Limit with absolute value
 * Arguments     : f4_value       - Target value
 *                 f4_limit_value - Limit
 * Return Value  : Limited value
 **********************************************************************************************************************/
float rm_motor_speed_limitfabs (float f4_value, float f4_limit_value)
{
    float f4_temp0;
    float f4_value_val = f4_value;

    f4_temp0 = fabsf(f4_value_val);
    if (f4_temp0 > f4_limit_value)
    {
        f4_value_val = copysignf(f4_limit_value, f4_value_val);
    }

    return f4_value_val;
}                                      /* End of function rm_motor_speed_limitfabs */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_first_order_lpf
 * Description   : First Order LPF
 * Arguments     : p_lpf   - First order LPF structure (pointer)
 *               : f4_input - Input value
 * Return Value  : Filtered value
 **********************************************************************************************************************/
float rm_motor_speed_first_order_lpf (motor_speed_lpf_t * p_lpf, float f_input)
{
    float f_temp0;

    f_temp0  = (p_lpf->f_gain_ka * p_lpf->f_pre_output);
    f_temp0 += (p_lpf->f_gain_kb * (f_input + p_lpf->f_pre_input));

    p_lpf->f_pre_input  = f_input;
    p_lpf->f_pre_output = f_temp0;

    return f_temp0;
}                                      /* End of function rm_motor_speed_first_order_lpf */
