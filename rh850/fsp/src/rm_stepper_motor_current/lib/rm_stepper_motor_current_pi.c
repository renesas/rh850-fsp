/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include <math.h>
#include "rm_stepper_motor_current.h"  /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_stepper_motor_current_library.h"
#define  STEPPER_MOTOR_MULTIPLE_TWO    (2.0F)
#define  STEPPER_MOTOR_TWOPI           (2.0F * 3.14159265359F)

/***********************************************************************************************************************
 * Prototype definition
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_pi_gain_calc
 * Description   : Designs current pi control gain by given parameters
 * Arguments     : st_motor             - The pointer to the motor parameter structure
 *                 st_design_params     - The pointer to the motor control parameter structure
 *                 st_cc                - The pointer to the current current control structure
 *                 f4_ctrl_period       - The control period[s] for current loop
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_current_pi_gain_calc (const stepper_motor_current_motor_parameter_t  * st_motor,       /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                            const stepper_motor_current_design_parameter_t * st_design_params,
                                            stepper_motor_current_pi_params_t              * st_pi_id,
                                            stepper_motor_current_pi_params_t              * st_pi_iq,
                                            float                                            f4_ctrl_period) /* PRQA S 5209 EOF # Advisory D-4.6 */
{
    float f4_temp0;
    float f4_temp1;

    /* D-axis q-axis current PI gain */
    f4_temp0       = STEPPER_MOTOR_MULTIPLE_TWO * st_design_params->f_current_zeta;
    f4_temp1       = STEPPER_MOTOR_TWOPI * st_design_params->f_current_omega;
    f4_temp0       = f4_temp0 * f4_temp1;
    f4_temp1       = (f4_temp1 * f4_temp1) * f4_ctrl_period;
    st_pi_id->f_kp = (f4_temp0 * st_motor->f4_mtr_ld) - st_motor->f4_mtr_r;
    st_pi_id->f_ki = f4_temp1 * st_motor->f4_mtr_ld;
    st_pi_iq->f_kp = (f4_temp0 * st_motor->f4_mtr_lq) - st_motor->f4_mtr_r;
    st_pi_iq->f_ki = f4_temp1 * st_motor->f4_mtr_lq;
}                                                                                                   /* End of function rm_stepper_motor_current_pi_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_pi_calculation
 * Description   : Current PI control
 *                 Calculates the output voltage vector from current vector command and actual current vector
 * Arguments     : p_ctrl - The pointer to the FOC current control structure
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_current_pi_calculation (stepper_motor_current_instance_ctrl_t * const p_ctrl) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* The d-axis */
    p_ctrl->st_pi_id.f_err = p_ctrl->f_id_ref - p_ctrl->f_id_ad;
    p_ctrl->f_vd_ref       = rm_stepper_motor_current_pi_control(&(p_ctrl->st_pi_id));

    /* The q-axis */
    p_ctrl->st_pi_iq.f_err = p_ctrl->f_iq_ref - p_ctrl->f_iq_ad;
    p_ctrl->f_vq_ref       = rm_stepper_motor_current_pi_control(&(p_ctrl->st_pi_iq));
}                                                                                       /* End of function rm_stepper_motor_current_pi_calculation */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_pi_control
 * Description   : PI control
 * Arguments     : pi_ctrl - The pointer to the PI control structure
 * Return Value  : PI control output value
 **********************************************************************************************************************/
float rm_stepper_motor_current_pi_control (stepper_motor_current_pi_params_t * pi_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    float f4_err;
    float f4_kp;
    float f4_ki;
    float f4_refp;
    float f4_refi;
    float f4_ref;
    float f4_ilimit;

    f4_err    = pi_ctrl->f_err;
    f4_kp     = pi_ctrl->f_kp;
    f4_ki     = pi_ctrl->f_ki;
    f4_refi   = pi_ctrl->f_refi;
    f4_ilimit = pi_ctrl->f_ilimit;

    f4_refp  = f4_err * f4_kp;         /* Proportional part */
    f4_refi += (f4_err * f4_ki);       /* Integral part */

    /* Integral part limit */
    f4_refi         = rm_stepper_motor_current_limit_abs(f4_refi, f4_ilimit);
    pi_ctrl->f_refi = f4_refi;

    f4_ref = f4_refp + f4_refi;                                                 /* PI output */

    return f4_ref;
}                                                                               /* End of function rm_stepper_motor_current_pi_control */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_limit_abs
 * Description   : Limit with absolute value
 * Arguments     : f4_value       - Target value
 *                 f4_limit_value - Limit
 * Return Value  : Limited value
 **********************************************************************************************************************/
float rm_stepper_motor_current_limit_abs (float f4_value, float f4_limit_value) /* PRQA S 1505 # Advisory R-8.7 */
{
    float f4_temp0        = 0.0F;
    float f4_return_value = f4_value;

    f4_temp0 = fabsf(f4_return_value);
    if (f4_temp0 > f4_limit_value)
    {
        f4_return_value = copysignf(f4_limit_value, f4_return_value);
    }

    return f4_return_value;
}                                      /* End of function rm_stepper_motor_current_limit_abs */
