/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_stepper_motor_speed_library.h
 * Description : Definitions for Motor Speed library functions
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_SPEED_LIBRARY_H
 #define RM_STEPPER_MOTOR_SPEED_LIBRARY_H

 #ifdef __cplusplus
extern "C" {
 #endif

void rm_stepper_motor_speed_pi_gain_calc(const stepper_motor_speed_motor_parameter_t * p_motor,
                                         const stepper_motor_speed_design_params_t   * p_design_params,
                                         stepper_motor_speed_pi_params_t             * p_pi_speed,
                                         float                                         f4_speed_ctrl_period); /* PRQA S 5209 EOF # Advisory D-4.6 */

void rm_stepper_motor_speed_fluxwkn_init(stepper_motor_speed_flux_weakening_t        * p_fluxwkn,             /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
                                         float                                         f4_ia_max,
                                         float                                         f4_va_max,
                                         const stepper_motor_speed_motor_parameter_t * p_mtr);
void rm_stepper_motor_speed_fluxwkn_reset(stepper_motor_speed_flux_weakening_t * p_fluxwkn);
void rm_stepper_motor_speed_fluxwkn_set_motor(stepper_motor_speed_flux_weakening_t        * p_fluxwkn,
                                              const stepper_motor_speed_motor_parameter_t * p_mtr);
void     rm_stepper_motor_speed_fluxwkn_set_vamax(stepper_motor_speed_flux_weakening_t * p_fluxwkn, float f4_va_max);
void     rm_stepper_motor_speed_fluxwkn_set_iamax(stepper_motor_speed_flux_weakening_t * p_fluxwkn, float f4_ia_max);
uint16_t rm_stepper_motor_speed_fluxwkn_run(stepper_motor_speed_flux_weakening_t * p_fluxwkn,
                                            float                                  f4_speed_rad,
                                            const float                          * p_f4_idq,
                                            float                                * p_f4_idq_ref);
uint8_t rm_stepper_motor_speed_fluxwkn_check_bypass(stepper_motor_speed_flux_weakening_t * p_fluxwkn);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_STEPPER_MOTOR_SPEED_LIBRARY_H */
