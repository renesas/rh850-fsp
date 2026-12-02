/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name    : rm_stepper_motor_speed_fluxwkn.c
 * Description  : This module performs flux weakening in FOC
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 **********************************************************************************************************************/

/* Standard library headers */
#include <stdint.h>
#include <math.h>

/* Main associated header file */
#include "rm_stepper_motor_speed.h"    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "../rm_stepper_motor_speed_library.h"
#define     STEPPER_MOTOR_SPEED_FLXWKN_MULTIPLE_TWO    (2.0F)

/***********************************************************************************************************************
 * Prototype definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_get_vec
 * Description  : Calculates one component of a vector from the absolute value and the other component of the vector
 * Arguments    : f4_abs - The magnitude of the vector
 *                f4_vec1 - The known component of the vector
 * Return Value : The other component of the vector
 **********************************************************************************************************************/
static inline float rm_stepper_motor_speed_fluxwkn_get_vec (float f4_abs, float f4_vec1) /* PRQA S 1712, 5209 # DP_MSR_R-5.1_UC1, Advisory D-4.6 */
{
    float res;                                                                           /* PRQA S 5209 EOF # Advisory D-4.6 */
    res = (f4_abs * f4_abs) - (f4_vec1 * f4_vec1);
    if (res < 0.0F)
    {
        res = 0.0F;
    }
    else
    {
        res = sqrtf(res);
    }

    return res;
}                                                                                         /* End of function rm_stepper_motor_speed_fluxwkn_get_vec */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_vec_abs
 * Description  : Calculates magnitude of the vector
 * Arguments    : f4_vec1 and f4_vec2 - The components of the vector
 * Return Value : magnitude of the vector
 **********************************************************************************************************************/
static inline float rm_stepper_motor_speed_fluxwkn_vec_abs (float f4_vec1, float f4_vec2) /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
{
    return sqrtf((f4_vec1 * f4_vec1) + (f4_vec2 * f4_vec2));
}                                                                                         /* End of function rm_stepper_motor_speed_fluxwkn_vec_abs */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_set_v_fwratio
 * Description  : Sets the maximum available voltage ratio for the flux-weakening module
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 *                f4_vfw_ratio - The maximum ratio of voltage available for flux-weakening module
 * Return Value : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_fluxwkn_set_v_fwratio (stepper_motor_speed_flux_weakening_t * p_fluxwkn,
                                                          float                                  f4_vfw_ratio)
{
    if ((f4_vfw_ratio >= STEPPER_MOTOR_SPEED_FLUXWKN_DEF_VFWRATIO_MIN) && (f4_vfw_ratio <= 1.0F))
    {
        p_fluxwkn->f4_vfw_ratio = f4_vfw_ratio;

        if (STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_VFWRATIO == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_VFWRATIO;
    }
}                                                                                                         /* End of function rm_stepper_motor_speed_fluxwkn_set_v_fwratio */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_is_error
 * Description  : Checks if the status is an error (include "invalid parameter error")
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 * Return Value : True(1) or False(0)
 **********************************************************************************************************************/
static uint8_t rm_stepper_motor_speed_fluxwkn_is_error (stepper_motor_speed_flux_weakening_t * p_fluxwkn) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    return (uint8_t) ((p_fluxwkn->u2_fw_status & STEPPER_MOTOR_SPEED_FLUXWKN_CHK_MASK) != 0U);            /* PRQA S 4304 EOF # Advisory R-10.5 */
}                                                                                                         /* End of function rm_stepper_motor_speed_fluxwkn_is_error */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_is_invalid_parameter
 * Description  : Checks if the status is an invalid parameter error
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 * Return Value : True(1) or False(0)
 **********************************************************************************************************************/
static uint8_t rm_stepper_motor_speed_fluxwkn_is_invalid_parameter (stepper_motor_speed_flux_weakening_t * p_fluxwkn)
{
    return (uint8_t) ((p_fluxwkn->u2_fw_status & STEPPER_MOTOR_SPEED_FLUXWKN_CHK_MASK) ==
                      STEPPER_MOTOR_SPEED_FLUXWKN_INVALID_CHK);
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_is_invalid_parameter */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_init
 * Description  : Initializes flux-weakening module
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 *                f4_ia_max - The maximum magnitude of current vector
 *                f4_va_max - The maximum magnitude of voltage vector
 *                p_mtr - The pointer to the motor parameter data structure
 * Note         : Other parameters will be set to the corresponding default value
 * Return Value : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_fluxwkn_init (stepper_motor_speed_flux_weakening_t        * p_fluxwkn,
                                          float                                         f4_ia_max,
                                          float                                         f4_va_max,
                                          const stepper_motor_speed_motor_parameter_t * p_mtr)
{
    /* Set up motor */
    rm_stepper_motor_speed_fluxwkn_set_motor(p_fluxwkn, p_mtr);

    /* Set up circle limitation of current vector and voltage vector */
    rm_stepper_motor_speed_fluxwkn_set_vamax(p_fluxwkn, f4_va_max);
    rm_stepper_motor_speed_fluxwkn_set_iamax(p_fluxwkn, f4_ia_max);

    /* Set up flux-weakening voltage margin */
    rm_stepper_motor_speed_fluxwkn_set_v_fwratio(p_fluxwkn, STEPPER_MOTOR_SPEED_FLUXWKN_DEF_VFWRATIO);

    /* Reset module */
    rm_stepper_motor_speed_fluxwkn_reset(p_fluxwkn);
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_init */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_reset
 * Description  : Resets flux-weakening module
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 * Return Value : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_fluxwkn_reset (stepper_motor_speed_flux_weakening_t * p_fluxwkn)
{
    /* Reset only when parameters are valid */
    if (0U == rm_stepper_motor_speed_fluxwkn_is_invalid_parameter(p_fluxwkn))
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED;
    }
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_reset */

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_run
 * Description  : Executes the flux-weakening module
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 *                f4_speed_rad - The electrical speed of motor in [rad/s]
 *                p_f4_idq - The pointer to the measured current vector (array) in format {Id,Iq}
 *                p_f4_idq_ref - The pointer to the reference current vector (array) in format {Idref, Iqref}
 * Return Value : Status of the module, refer to @ref Flux-weakening-states
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
uint16_t rm_stepper_motor_speed_fluxwkn_run (stepper_motor_speed_flux_weakening_t * p_fluxwkn,
                                             float                                  f4_speed_rad,
                                             const float                          * p_f4_idq,
                                             float                                * p_f4_idq_ref)
{
    float f4_idref;
    float f4_iqref;                    /* PRQA S 1710 # Advisory D-4.5 */
    float f4_v_om;
    float f4_id_est;
    float f4_iq_max_abs;
    float f4_flux_abs;
    float f4_flux_q;
    float f4_flux_d;
    float f4_temp;
    float f4_flux_pm = p_fluxwkn->p_motor_parameter->f4_mtr_m;
    float f4_ld      = p_fluxwkn->p_motor_parameter->f4_mtr_ld;
    float f4_lq      = p_fluxwkn->p_motor_parameter->f4_mtr_lq;
    float f4_r       = p_fluxwkn->p_motor_parameter->f4_mtr_r;

    /* Check if any error have occurred */
    if (0U != rm_stepper_motor_speed_fluxwkn_is_error(p_fluxwkn))
    {
        return p_fluxwkn->u2_fw_status;
    }

    /* Prevent zero denominator, return a runtime error when input speed is 0 */
    if (0.0F < f4_speed_rad)
    {
        /* parameter is valid */
    }
    else if (0.0F > f4_speed_rad)
    {
        /* parameter is valid */
    }
    else
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_ERROR;

        return p_fluxwkn->u2_fw_status;
    }

    /* Calculate Voltage vector limit exclude resistance voltage vector */
    f4_temp = f4_r * rm_stepper_motor_speed_fluxwkn_vec_abs(p_f4_idq[0], p_f4_idq[1]);
    f4_v_om = (p_fluxwkn->f4_va_max - f4_temp) * p_fluxwkn->f4_vfw_ratio;

    /* Store the Vom for monitoring */
    p_fluxwkn->f4_v_fw = f4_v_om;

    /* Calculate d-axis value of the intersection between voltage limit circle and current limit circle */
    f4_temp   = (f4_v_om * f4_v_om) / ((f4_speed_rad * f4_speed_rad) * (f4_ld * f4_ld));
    f4_temp  -= (p_fluxwkn->f4_id_demag * p_fluxwkn->f4_id_demag);
    f4_temp  -= (p_fluxwkn->f4_ia_max * p_fluxwkn->f4_ia_max);
    f4_id_est = f4_temp / (-(STEPPER_MOTOR_SPEED_FLXWKN_MULTIPLE_TWO) *p_fluxwkn->f4_id_demag);

    /* Calculate q-axis current limit */
    if (f4_id_est > 0.0F)
    {
        /* If id_est > 0, flux-weakening is not necessary at max torque, maximum Iq is only limited by current limit
         * and maximum iq is determined by ia_max */
        f4_iq_max_abs = p_fluxwkn->f4_ia_max;
    }
    else if (f4_id_est < p_fluxwkn->f4_id_demag)
    {
        /* Since more current on minus d-axis dose not benefit, maximum Iq is only limited by the voltage limit circle
         */
        f4_iq_max_abs = fabsf(f4_v_om / (f4_lq * f4_speed_rad));
    }
    else
    {
        /* Normal flux-weakening, at max torque */
        f4_iq_max_abs = rm_stepper_motor_speed_fluxwkn_get_vec(p_fluxwkn->f4_ia_max, f4_id_est);
    }

    /* Limit Iq reference */
    f4_iqref = p_f4_idq_ref[1];
    if (f4_iqref > f4_iq_max_abs)
    {
        f4_iqref = f4_iq_max_abs;
    }
    else if (f4_iqref < (-f4_iq_max_abs))
    {
        f4_iqref = -f4_iq_max_abs;
    }
    else
    {
        /* Do nothing */
    }

    /* Calculate Id reference */
    f4_flux_abs = f4_v_om / f4_speed_rad;
    f4_flux_d   = f4_lq * f4_iqref;
    f4_flux_q   = rm_stepper_motor_speed_fluxwkn_get_vec(f4_flux_abs, f4_flux_d);
    f4_idref    = (f4_flux_q - f4_flux_pm) / (f4_ld);

    if (f4_idref <= p_fluxwkn->f4_id_min)
    {
        f4_idref                = p_fluxwkn->f4_id_min;
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_IDSAT;
    }
    else if (f4_idref >= 0.0F)
    {
        f4_idref                = 0.0F;
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED;
    }
    else
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_FLUXWKN;
    }

    p_f4_idq_ref[0] = f4_idref;
    p_f4_idq_ref[1] = f4_iqref;

    return p_fluxwkn->u2_fw_status;
}                                                                                                       /* End of function rm_stepper_motor_speed_fluxwkn_run */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_set_motor
 * Description  : Set up the motor parameter
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 *                p_mtr - The motor parameters to be used flux-weakening module
 * Return Value : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_fluxwkn_set_motor (stepper_motor_speed_flux_weakening_t        * p_fluxwkn, /* PRQA S 1505 EOF # Advisory R-8.7 */
                                               const stepper_motor_speed_motor_parameter_t * p_mtr)
{
    bool is_valid_motor;

    /* Check if any of motor parameter is obviously invalid */
    is_valid_motor = (NULL != p_mtr);
    is_valid_motor = is_valid_motor && (p_mtr->f4_mtr_m > 0.0F);
    is_valid_motor = is_valid_motor && (p_mtr->f4_mtr_ld > 0.0F);
    is_valid_motor = is_valid_motor && (p_mtr->f4_mtr_lq > 0.0F);
    is_valid_motor = is_valid_motor && (p_mtr->f4_mtr_r > 0.0F);

    if (false != is_valid_motor)
    {
        p_fluxwkn->p_motor_parameter = p_mtr;
        p_fluxwkn->f4_id_demag       = -(p_mtr->f4_mtr_m / p_mtr->f4_mtr_ld);
        if (STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_MOTOR == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_MOTOR;
    }
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_set_motor */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_set_iamax
 * Description  : Sets the maximum magnitude of current vector
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 *                f4_ia_max - The maximum magnitude of current vector
 * Return Value : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_fluxwkn_set_iamax (stepper_motor_speed_flux_weakening_t * p_fluxwkn, float f4_ia_max)
{
    if (f4_ia_max > 0.0F)
    {
        p_fluxwkn->f4_ia_max = f4_ia_max;

        /* Limit minimum d-axis current with min(-f4_ia_max,f4_id_demag) */
        if (p_fluxwkn->f4_id_demag > (-p_fluxwkn->f4_ia_max))
        {
            p_fluxwkn->f4_id_min = p_fluxwkn->f4_id_demag;
        }
        else
        {
            p_fluxwkn->f4_id_min = -p_fluxwkn->f4_ia_max;
        }

        if (STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_IAMAX == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_IAMAX;
    }
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_set_iamax */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_set_vamax
 * Description  : Sets the maximum magnitude of voltage vector
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 *                f4_va_max - The maximum magnitude of voltage vector
 * Return Value : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_fluxwkn_set_vamax (stepper_motor_speed_flux_weakening_t * p_fluxwkn, float f4_va_max)
{
    if (f4_va_max > 0.0F)
    {
        p_fluxwkn->f4_va_max = f4_va_max;

        if (STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_VAMAX == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = STEPPER_MOTOR_SPEED_FLUXWKN_STATE_INVALID_VAMAX;
    }
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_set_vamax */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_speed_fluxwkn_check_bypass
 * Description  : Check the status of flux-weakening module is Bypassed or not
 * Arguments    : p_fluxwkn - The pointer to the structure of flux-weakening module
 * Return Value : 0:Bypassed  1:Not Bypass
 **********************************************************************************************************************/
uint8_t rm_stepper_motor_speed_fluxwkn_check_bypass (stepper_motor_speed_flux_weakening_t * p_fluxwkn)
{
    uint8_t ret = 0U;
    if (STEPPER_MOTOR_SPEED_FLUXWKN_STATE_BYPASSED != p_fluxwkn->u2_fw_status)
    {
        ret = 1U;
    }

    return ret;
}                                      /* End of function rm_stepper_motor_speed_fluxwkn_check_bypass */
