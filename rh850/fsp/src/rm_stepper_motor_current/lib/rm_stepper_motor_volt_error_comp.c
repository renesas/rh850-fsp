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

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define STEPPER_MOTOR_VOLT_COMP_LIMIT          (20.0F * 2.0F / 1000.0F)

#define STEPPER_MOTOR_VOLT_COMP_REF_VOLTAGE    (24.0F)

/***********************************************************************************************************************
 * Prototype definition
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_volt_comp_calc
 * Description   : Calculates compensation voltage form current
 * Arguments     : p_f4_i_array - The pointer to the motor three phase current
 *                 st_volt_comp - The pointer to voltage error compensation structure
 * Return Value  : none
 **********************************************************************************************************************/
static inline void rm_stepper_motor_volt_comp_calc (float                                        * p_f4_i_array, /* PRQA S 3673, 5209 EOF # Advisory R-8.13, Advisory D-4.6 */
                                                    stepper_motor_current_voltage_compensation_t * st_volt_comp)
{
    float   f4_i_sign[2];
    float   f4_i_vec[2];
    float   f4_temp[2];
    uint8_t index;

    /* Calculate absolute value and direction of the alpha / beta phase current */
    for (int ph = 0; ph < 2; ph++)
    {
        if (p_f4_i_array[ph] >= 0.0F)
        {
            f4_i_sign[ph] = 1.0F;
            f4_i_vec[ph]  = p_f4_i_array[ph];
        }
        else
        {
            f4_i_sign[ph] = -1.0F;
            f4_i_vec[ph]  = -p_f4_i_array[ph];
        }
    }

    /*=======================================================*/
    /*  Alpha / Beta phase compensation voltage calculation  */
    /*=======================================================*/

    for (int ph = 0; ph < 2; ph++)
    {
        if (f4_i_vec[ph] < st_volt_comp->f_comp_i[2])
        {
            if (f4_i_vec[ph] >= st_volt_comp->f_comp_i[1])
            {
                index = 2U;
            }
            else if (f4_i_vec[ph] >= st_volt_comp->f_comp_i[0])
            {
                index = 1U;
            }
            else
            {
                index = 0U;
            }
        }
        else
        {
            if (f4_i_vec[ph] <= st_volt_comp->f_comp_i[3])
            {
                index = 3U;
            }
            else if (f4_i_vec[ph] <= st_volt_comp->f_comp_i[4])
            {
                index = 4U;
            }
            else
            {
                index = 5U;
            }
        }

        f4_temp[ph] = (f4_i_vec[ph] * st_volt_comp->f_slope[index]) + st_volt_comp->f_intcept[index];

        /* Scale the table by DC bus voltage */
        f4_temp[ph] = (st_volt_comp->f_vdc * f4_temp[ph]) * (1.0F / STEPPER_MOTOR_VOLT_COMP_REF_VOLTAGE);

        if (f4_temp[ph] > st_volt_comp->f_volt_comp_limit)
        {
            f4_temp[ph] = st_volt_comp->f_volt_comp_limit;
        }

        st_volt_comp->f_volt_comp_array[ph] = f4_i_sign[ph] * f4_temp[ph];
    }
}                                                                                                                   /* End of function rm_stepper_motor_volt_comp_calc */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_voltage_error_compensation_init
 * Description   : Initializes voltage error compensation module
 * Arguments     : st_volt_comp - The pointer to voltage error compensation structure
 * Return Value  : none
 ***********************************************************************************************************************/
void rm_stepper_motor_voltage_error_compensation_init (stepper_motor_current_voltage_compensation_t * st_volt_comp) /* PRQA S 1712, 1503 EOF # DP_MSR_R-5.1_UC1, DP_MSR_R-2.1_UC1 */
{
    uint8_t array_index;
    float   f4_temp0;
    float   f4_temp1;

    for (array_index = 0U; array_index < 2U; array_index++)
    {
        st_volt_comp->f_volt_comp_array[array_index] = 0.0F;
    }

    /* linear interpolation table */
    for (array_index = 0U;
         array_index < (uint8_t) (STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE + 1U);
         array_index++)
    {
        if (0U == array_index)
        {
            f4_temp0 = st_volt_comp->f_comp_v[array_index];
            f4_temp1 = st_volt_comp->f_comp_i[array_index];
            st_volt_comp->f_slope[array_index]   = f4_temp0 / f4_temp1;
            st_volt_comp->f_intcept[array_index] = 0.0F;
        }
        else if ((uint8_t) STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE == array_index)
        {
            st_volt_comp->f_slope[array_index]   = 0.0F;
            st_volt_comp->f_intcept[array_index] =
                st_volt_comp->f_comp_v[STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE - 1U];
        }
        else
        {
            f4_temp0 = st_volt_comp->f_comp_v[array_index] - st_volt_comp->f_comp_v[array_index - 1U];
            f4_temp1 = st_volt_comp->f_comp_i[array_index] - st_volt_comp->f_comp_i[array_index - 1U];
            st_volt_comp->f_slope[array_index]   = f4_temp0 / f4_temp1;
            st_volt_comp->f_intcept[array_index] =
                st_volt_comp->f_comp_v[array_index] -
                (st_volt_comp->f_slope[array_index] * st_volt_comp->f_comp_i[array_index]);
        }
    }
}                                      /* End of function rm_stepper_motor_voltage_error_compensation_init */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_voltage_error_compensation_reset
 * Description   : Resets compensation voltage error value
 * Arguments     : st_volt_comp - The pointer to voltage error compensation structure
 * Return Value  : none
 ***********************************************************************************************************************/
void rm_stepper_motor_voltage_error_compensation_reset (stepper_motor_current_voltage_compensation_t * st_volt_comp)
{
    uint8_t index;

    for (index = 0U; index < 2U; index++)
    {
        st_volt_comp->f_volt_comp_array[index] = 0.0F;
    }
}                                      /* End of function rm_stepper_motor_voltage_error_compensation_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_voltage_error_compensation_main
 * Description   : Compensates voltage error
 * Arguments     : st_volt_comp - The pointer to voltage error compensation structure
 *                 p_f4_v_array - The pointer to the compensation amount of the motor three phase voltage
 *                 p_f4_i_array - The pointer to the motor three phase current
 *                 f4_vdc       - Inverter bus voltage
 * Return Value  : none
 ***********************************************************************************************************************/
void rm_stepper_motor_voltage_error_compensation_main (stepper_motor_current_voltage_compensation_t * st_volt_comp,
                                                       float                                        * p_f4_v_array,
                                                       float                                        * p_f4_i_array,
                                                       float                                          f4_vdc)
{
    if (STEPPER_MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_ENABLE == st_volt_comp->u1_volt_err_comp_enable)
    {
        st_volt_comp->f_vdc = f4_vdc;

        /*===============================================*/
        /* Calculate compensation voltage limit          */
        /*===============================================*/
        st_volt_comp->f_volt_comp_limit = STEPPER_MOTOR_VOLT_COMP_LIMIT * st_volt_comp->f_vdc;

        /*===============================================*/
        /*      Calculate compensation voltage           */
        /*===============================================*/
        rm_stepper_motor_volt_comp_calc(p_f4_i_array, st_volt_comp);

        p_f4_v_array[0] += st_volt_comp->f_volt_comp_array[0];
        p_f4_v_array[1] += st_volt_comp->f_volt_comp_array[1];
    }
    else
    {
        st_volt_comp->f_volt_comp_array[0] = 0.0F;
        st_volt_comp->f_volt_comp_array[1] = 0.0F;
    }
}                                      /* End of function rm_stepper_motor_voltage_error_compensation_main */
