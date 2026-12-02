/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* guard against multiple inclusion */
#ifndef RM_STEPPER_MOTOR_POSITION_LIBRARY_H
#define RM_STEPPER_MOTOR_POSITION_LIBRARY_H

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 ***********************************************************************************************************************/
#include "rm_stepper_motor_position.h" /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Global structure
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Global function definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl_init
 * Description   : Initialize variables when IPD control init
 * Arguments     : st_ipd - The pointer to the IPD control structure
 * Return Value  : None
 ***********************************************************************************************************************/
void rm_stepper_motor_position_ipd_ctrl_init(stepper_motor_position_ipd_t                        * st_ipd, /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
                                             stepper_motor_position_ipd_lpf_t                      ipd_lpf,
                                             const stepper_motor_position_ipd_design_parameter_t * d_param);

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl_reset
 * Description   : Reset variables when IPD control reset
 * Arguments     : st_ipd - The pointer to the IPD control structure
 * Return Value  : None
 ***********************************************************************************************************************/
void rm_stepper_motor_position_ipd_ctrl_reset(stepper_motor_position_ipd_t * st_ipd);

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl_gain_calc
 * Description   : Gain calculation for IPD control
 * Arguments     : st_motor             - The pointer to the motor parameter structure
 *                st_ipd               - The pointer to the IPD control structure
 *                f4_pos_omega         - Position Control Natural frequency for loop gain design
 *                f4_speed_ctrl_period - control period for speed loop
 * Return Value  : None
 ***********************************************************************************************************************/
void rm_stepper_motor_position_ipd_ctrl_gain_calc(const stepper_motor_position_motor_parameter_t * st_motor,
                                                  stepper_motor_position_ipd_t                   * st_ipd,
                                                  float                                            f4_pos_omega, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                  float                                            f4_speed_ctrl_period);

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_speed_p_ctrl
 * Description   : Speed propotional control for IPD
 * Arguments     : st_ipd               - The pointer to the IPD control structure
 *                 f4_ref_speed_rad     - command value of speed value [rad/s]
 *                 f4_speed_rad         - speed [rad/s] (electrical)
 * Return Value  : f4_iq_ref_calc       - q axis current reference
 ***********************************************************************************************************************/
float rm_stepper_motor_position_ipd_speed_p_ctrl(stepper_motor_position_ipd_t * st_ipd,
                                                 float                          f4_ref_speed_rad,
                                                 float                          f4_speed_rad);

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_error_calc
 * Description   : position error calcuration for IPD
 * Arguments     : st_ipd               - The pointer to the IPD control structure
 *                 f4_pos_rad           - position [rad] (mechancal)
 *                 f4_ref_pos_rad_ctrl  - command value of position control
 * Return Value  : f4_pos_err           - position error [rad] (mechanical)
 ***********************************************************************************************************************/
float rm_stepper_motor_position_ipd_error_calc(stepper_motor_position_ipd_t * st_ipd,
                                               float                          f4_pos_rad,
                                               float                          f4_ref_pos_rad_ctrl);

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_ipd_ctrl
 * Description   : IPD control
 * Arguments     : st_ipd                - The pointer to the IPD control structure
 *                 st_motor              - The pointer to the motor parameter structure
 *                 f4_pos_err_rad        - position error [rad] (mechanical)
 *                 f4_max_speed_rad      - maximum speed [rad/s]
 * Return Value  : f4_speed_ref_calc_rad - Speed reference [rad/s]
 ***********************************************************************************************************************/
float rm_stepper_motor_position_ipd_ctrl(stepper_motor_position_ipd_t                   * st_ipd,
                                         const stepper_motor_position_motor_parameter_t * st_motor,
                                         float                                            f4_pos_err_rad,
                                         float                                            f4_max_speed_rad);

/** Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_POSITION_LIBRARY_H */
