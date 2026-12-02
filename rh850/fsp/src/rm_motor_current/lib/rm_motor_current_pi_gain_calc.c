/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include <math.h>
#include "rm_motor_current.h"          /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_motor_current_library.h"
#define  MTR_MULTIPLE_TWO    (2.0F)
#define  MTR_TWOPI           (2.0F * 3.14159265359F)

/***********************************************************************************************************************
 * Function Name : rm_motor_current_pi_gain_calc
 * Description   : Designs current pi control gain by given parameters
 * Arguments     : st_motor             - The pointer to the motor parameter structure
 *                 st_design_params     - The pointer to the motor control parameter structure
 *                 st_cc                - The pointer to the current current control structure
 *                 f4_ctrl_period       - The control period[s] for current loop
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_current_pi_gain_calc (motor_current_motor_parameter_t const  * st_motor,
                                    motor_current_design_parameter_t const * st_design_params,
                                    motor_current_pi_params_t              * st_pi_id,
                                    motor_current_pi_params_t              * st_pi_iq,
                                    float                                    f4_ctrl_period) /* PRQA S 5209 EOF # Advisory D-4.6 */
{
    float f4_temp0;
    float f4_temp1;

    /* D-axis q-axis current PI gain */
    f4_temp0       = MTR_MULTIPLE_TWO * st_design_params->f_current_zeta;
    f4_temp1       = MTR_TWOPI * st_design_params->f_current_omega;
    f4_temp0       = f4_temp0 * f4_temp1;
    f4_temp1       = (f4_temp1 * f4_temp1) * f4_ctrl_period;
    st_pi_id->f_kp = (f4_temp0 * st_motor->f4_mtr_ld) - st_motor->f4_mtr_r;
    st_pi_id->f_ki = f4_temp1 * st_motor->f4_mtr_ld;
    st_pi_iq->f_kp = (f4_temp0 * st_motor->f4_mtr_lq) - st_motor->f4_mtr_r;
    st_pi_iq->f_ki = f4_temp1 * st_motor->f4_mtr_lq;
}                                      /* End of function rm_motor_current_pi_gain_calc() */
