/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_stepper_motor_speed_gain_calc.c
 * Description : The processes of control gain designing
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include <math.h>
#include "rm_stepper_motor_speed.h"    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_stepper_motor_speed_library.h"
#define  GAIN_CALC_MULTIPLE_TWO    (2.0F)
#define  GAIN_CALC_TWOPI           (3.14159265359F * 2.0F)

/***********************************************************************************************************************
 * Prototype definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_pi_gain_calc
 * Description   : Designs speed pi control gain by given parameters
 * Arguments     : p_motor             - The pointer to the motor parameter structure
 *                 p_design_params     - The pointer to the motor control parameter structure
 *                 p_sc                - The pointer to the speed control structure
 *                 f4_speed_ctrl_period - The control period[s] for speed loop
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_pi_gain_calc (const stepper_motor_speed_motor_parameter_t * p_motor,
                                          const stepper_motor_speed_design_params_t   * p_design_params,
                                          stepper_motor_speed_pi_params_t             * p_pi_speed,
                                          float                                         f4_speed_ctrl_period) /* PRQA S 5209 EOF # Advisory D-4.6 */
{
    float f4_temp0;
    float f4_temp1;
    float f4_temp2;

    /* Speed PI gain */
    f4_temp0         = GAIN_CALC_MULTIPLE_TWO * p_design_params->f_speed_zeta;
    f4_temp1         = GAIN_CALC_TWOPI * p_design_params->f_speed_omega;
    f4_temp2         = (f4_temp0 * f4_temp1) * p_motor->f4_mtr_j;
    f4_temp0         = (f4_temp1 * f4_temp1) * p_motor->f4_mtr_j;
    f4_temp0         = f4_temp0 * f4_speed_ctrl_period;
    f4_temp1         = (float) (p_motor->u2_mtr_pp) * (float) (p_motor->u2_mtr_pp) * p_motor->f4_mtr_m;
    p_pi_speed->f_kp = f4_temp2 / f4_temp1;
    p_pi_speed->f_ki = f4_temp0 / f4_temp1;
}                                      /* End of function rm_stepper_motor_speed_pi_gain_calc */
