/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_STEPPER_MOTOR_CURRENT_LIBRARY_H
 #define RM_STEPPER_MOTOR_CURRENT_LIBRARY_H

 #ifdef __cplusplus
extern "C" {
 #endif

/***********************************************************************************************************************
 * Prototype definition
 **********************************************************************************************************************/
void rm_stepper_motor_current_pi_gain_calc(const stepper_motor_current_motor_parameter_t  * st_motor,
                                           const stepper_motor_current_design_parameter_t * st_design_params,
                                           stepper_motor_current_pi_params_t              * st_pi_id,
                                           stepper_motor_current_pi_params_t              * st_pi_iq,
                                           float                                            f4_ctrl_period);         /* PRQA S 5209 EOF # Advisory D-4.6 */
void  rm_stepper_motor_current_pi_calculation(stepper_motor_current_instance_ctrl_t * const p_ctrl);
float rm_stepper_motor_current_pi_control(stepper_motor_current_pi_params_t * pi_ctrl);
float rm_stepper_motor_current_limit_abs(float f4_value, float f4_limit_value);
void  rm_stepper_motor_voltage_error_compensation_init(stepper_motor_current_voltage_compensation_t * st_volt_comp); /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
void  rm_stepper_motor_voltage_error_compensation_reset(stepper_motor_current_voltage_compensation_t * st_volt_comp);
void  rm_stepper_motor_voltage_error_compensation_main(stepper_motor_current_voltage_compensation_t * st_volt_comp,
                                                       float                                        * p_f4_v_array,
                                                       float                                        * p_f4_i_array,
                                                       float                                          f4_vdc);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_STEPPER_MOTOR_CURRENT_LIBRARY_H */
