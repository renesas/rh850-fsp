/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_motor_speed_opl2less.c
 * Description : The processes of sensor-less switch control
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes <System Includes> , "Project Includes"
 **********************************************************************************************************************/

/* Standard library headers */
#include <math.h>

/* Main associated header file */
#include "rm_motor_speed.h"            /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_motor_speed_library.h"
#define     OL2LESS_MULTIPLE_TWO    (2.0F)

/***********************************************************************************************************************
 * Prototype definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_opl2less_iq_calc
 * Description   : Set Iq reference when sensor-less switch control
 * Arguments     : f4_ed - d-axis BEMF
 *                 f4_eq - q-axis BEMF
 *                 f4_id - d-axis current reference
 *                 f4_torque_current - torque current when open-loop mode
 *                 f4_phase_err - phase error between the real motor axis and the controlled axis
 * Return Value  : Iq reference
 **********************************************************************************************************************/
float rm_motor_speed_opl2less_iq_calc (float f4_ed, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                       float f4_eq,
                                       float f4_id,
                                       float f4_torque_current,
                                       float f4_phase_err)
{
    float f4_temp0;
    float f4_temp1;
    float f4_temp_iq_ref;

    f4_temp0       = f4_ed / f4_eq;
    f4_temp0       = f4_id * f4_temp0;
    f4_temp1       = f4_torque_current / cosf(f4_phase_err);
    f4_temp_iq_ref = f4_temp1 - f4_temp0;

    return f4_temp_iq_ref;
}                                      /* End of function rm_motor_speed_opl2less_iq_calc */

/***********************************************************************************************************************
 * Function Name: rm_motor_speed_opl2less_torque_current_calc
 * Description  : Calculates the torque current required for eliminating the phase error
 * Arguments    : p_motor - The pointer to the FOC data structure
 *                f4_opl2less_sw_time - The transition period [s] from open-loop to normal FOC
 *                f4_ol_id_ref - The Id reference in open-loop drive mode
 *                f4_phase_err_rad_lpf - The phase error [rad] processed by an LPF
 * Return Value : Torque current required [A]
 **********************************************************************************************************************/
float rm_motor_speed_opl2less_torque_current_calc (const motor_speed_motor_parameter_t * p_motor,
                                                   float                                 f4_opl2less_sw_time,
                                                   float                                 f4_ol_id_ref,
                                                   float                                 f4_phase_err_rad_lpf)
{
    float f4_temp0;
    float f4_temp1;
    float f4_delta_i_gamma;
    float f4_init_phase_err_rad;
    float f4_opl_torque_current;

    f4_init_phase_err_rad = f4_phase_err_rad_lpf;

    /* Torque current calculation for switching open-loop to sensor-less */
    f4_temp0              = p_motor->f4_mtr_j / ((float) p_motor->u2_mtr_pp * p_motor->f4_mtr_m);
    f4_temp1              = f4_opl2less_sw_time * f4_opl2less_sw_time;
    f4_temp1              = (OL2LESS_MULTIPLE_TWO * f4_init_phase_err_rad) / f4_temp1;
    f4_delta_i_gamma      = f4_temp0 * f4_temp1;
    f4_opl_torque_current = (f4_ol_id_ref * sinf(f4_init_phase_err_rad)) + f4_delta_i_gamma;

    return f4_opl_torque_current;
}                                      /* End of function rm_motor_speed_opl2less_torque_current_calc */
