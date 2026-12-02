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

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MTR_VOLT_COMP_LIMIT          (20.0F * 2.0F / 1000.0F)

#define MTR_VOLT_COMP_REF_VOLTAGE    (24.0F)

/***********************************************************************************************************************
 * Function Name : rm_motor_volt_comp_calc
 * Description   : Calculates compensation voltage form current
 * Arguments     : p_f4_i_array - The pointer to the motor three phase current
 *                 st_volt_comp - The pointer to voltage error compensation structure
 * Return Value  : none
 **********************************************************************************************************************/
static inline void rm_motor_volt_comp_calc (float const                          * p_f4_i_array, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                            motor_current_voltage_compensation_t * st_volt_comp)
{
    float   f4_i_sign[3];
    float   f4_i_vec[3];
    float   f4_temp[3];
    uint8_t index;

    /* Calculate absolute value and direction of the u phase current */
    if (p_f4_i_array[0] >= 0.0F)
    {
        f4_i_sign[0] = 1.0F;
        f4_i_vec[0]  = p_f4_i_array[0];
    }
    else
    {
        f4_i_sign[0] = -1.0F;
        f4_i_vec[0]  = -p_f4_i_array[0];
    }

    /* Calculate absolute value and direction of the v phase current */
    if (p_f4_i_array[1] >= 0.0F)
    {
        f4_i_sign[1] = 1.0F;
        f4_i_vec[1]  = p_f4_i_array[1];
    }
    else
    {
        f4_i_sign[1] = -1.0F;
        f4_i_vec[1]  = -p_f4_i_array[1];
    }

    /* Calculate absolute value and direction of the w phase current */
    if (p_f4_i_array[2] >= 0.0F)
    {
        f4_i_sign[2] = 1.0F;
        f4_i_vec[2]  = p_f4_i_array[2];
    }
    else
    {
        f4_i_sign[2] = -1.0F;
        f4_i_vec[2]  = -p_f4_i_array[2];
    }

    /*============================================*/
    /*  U phase compensation voltage calculation  */
    /*============================================*/
    if (f4_i_vec[0] < st_volt_comp->f_comp_i[2])
    {
        if (f4_i_vec[0] >= st_volt_comp->f_comp_i[1])
        {
            index = 2;
        }
        else if (f4_i_vec[0] >= st_volt_comp->f_comp_i[0])
        {
            index = 1;
        }
        else
        {
            index = 0;
        }
    }
    else
    {
        if (f4_i_vec[0] <= st_volt_comp->f_comp_i[3])
        {
            index = 3;
        }
        else if (f4_i_vec[0] <= st_volt_comp->f_comp_i[4])
        {
            index = 4;
        }
        else
        {
            index = 5;
        }
    }

    f4_temp[0] = ((f4_i_vec[0] * st_volt_comp->f_slope[index]) + st_volt_comp->f_intcept[index]);

    /* Scale the table by DC bus voltage  */
    f4_temp[0] = (st_volt_comp->f_vdc * f4_temp[0]) * (1.0F / MTR_VOLT_COMP_REF_VOLTAGE);

    if (f4_temp[0] > (st_volt_comp->f_volt_comp_limit))
    {
        f4_temp[0] = st_volt_comp->f_volt_comp_limit;
    }

    st_volt_comp->f_volt_comp_array[0] = f4_i_sign[0] * f4_temp[0];

    /*============================================*/
    /*  V phase compensation voltage calculation  */
    /*============================================*/
    if (f4_i_vec[1] < st_volt_comp->f_comp_i[2])
    {
        if (f4_i_vec[1] >= st_volt_comp->f_comp_i[1])
        {
            index = 2;
        }
        else if (f4_i_vec[1] >= st_volt_comp->f_comp_i[0])
        {
            index = 1;
        }
        else
        {
            index = 0;
        }
    }
    else
    {
        if (f4_i_vec[1] <= st_volt_comp->f_comp_i[3])
        {
            index = 3;
        }
        else if (f4_i_vec[1] <= st_volt_comp->f_comp_i[4])
        {
            index = 4;
        }
        else
        {
            index = 5;
        }
    }

    f4_temp[1] = ((f4_i_vec[1] * st_volt_comp->f_slope[index]) + st_volt_comp->f_intcept[index]);

    /* Scale the table by DC bus voltage  */
    f4_temp[1] = (st_volt_comp->f_vdc * f4_temp[1]) * (1.0F / MTR_VOLT_COMP_REF_VOLTAGE);

    if (f4_temp[1] > (st_volt_comp->f_volt_comp_limit))
    {
        f4_temp[1] = st_volt_comp->f_volt_comp_limit;
    }

    st_volt_comp->f_volt_comp_array[1] = f4_i_sign[1] * f4_temp[1];

    /*============================================*/
    /*  W phase compensation voltage calculation  */
    /*============================================*/
    if (f4_i_vec[2] < st_volt_comp->f_comp_i[2])
    {
        if (f4_i_vec[2] >= st_volt_comp->f_comp_i[1])
        {
            index = 2;
        }
        else if (f4_i_vec[2] >= st_volt_comp->f_comp_i[0])
        {
            index = 1;
        }
        else
        {
            index = 0;
        }
    }
    else
    {
        if (f4_i_vec[2] <= st_volt_comp->f_comp_i[3])
        {
            index = 3;
        }
        else if (f4_i_vec[2] <= st_volt_comp->f_comp_i[4])
        {
            index = 4;
        }
        else
        {
            index = 5;
        }
    }

    f4_temp[2] = ((f4_i_vec[2] * st_volt_comp->f_slope[index]) + st_volt_comp->f_intcept[index]);

    /*  Scale the table by DC bus voltage  */
    f4_temp[2] = (st_volt_comp->f_vdc * f4_temp[2]) * (1.0F / MTR_VOLT_COMP_REF_VOLTAGE);

    if (f4_temp[2] > (st_volt_comp->f_volt_comp_limit))
    {
        f4_temp[2] = st_volt_comp->f_volt_comp_limit;
    }

    st_volt_comp->f_volt_comp_array[2] = f4_i_sign[2] * f4_temp[2];
}                                                                                                   /* End of function rm_motor_volt_comp_calc() */

/***********************************************************************************************************************
 * Function Name : rm_motor_voltage_error_compensation_init
 * Description   : Initializes voltage error compensation module
 * Arguments     : st_volt_comp - The pointer to voltage error compensation structure
 * Return Value  : none
 ***********************************************************************************************************************/
void rm_motor_voltage_error_compensation_init (motor_current_voltage_compensation_t * st_volt_comp) /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
{
    uint8_t array_index;
    float   f4_temp0;
    float   f4_temp1;

    for (array_index = 0U; array_index < 3U; array_index++)
    {
        st_volt_comp->f_volt_comp_array[array_index] = 0.0F;
    }

    /* linear interpolation table */
    for (array_index = 0U;
         array_index < (MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE + 1U);
         array_index++)
    {
        if (0U == array_index)
        {
            f4_temp0 = st_volt_comp->f_comp_v[array_index];
            f4_temp1 = st_volt_comp->f_comp_i[array_index];

            st_volt_comp->f_slope[array_index]   = f4_temp0 / f4_temp1;
            st_volt_comp->f_intcept[array_index] = 0.0F;
        }
        else if ((uint8_t) MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE == array_index)
        {
            st_volt_comp->f_slope[array_index]   = 0.0F;
            st_volt_comp->f_intcept[array_index] =
                st_volt_comp->f_comp_v[MOTOR_CURRENT_VOLTAGE_COMPENSATION_TABLE_ARRAY_SIZE - 1U];
        }
        else
        {
            f4_temp0 = st_volt_comp->f_comp_v[array_index] -
                       st_volt_comp->f_comp_v[array_index - 1U];
            f4_temp1 = st_volt_comp->f_comp_i[array_index] -
                       st_volt_comp->f_comp_i[array_index - 1U];

            st_volt_comp->f_slope[array_index]   = f4_temp0 / f4_temp1;
            st_volt_comp->f_intcept[array_index] =
                st_volt_comp->f_comp_v[array_index] -
                (st_volt_comp->f_slope[array_index] * st_volt_comp->f_comp_i[array_index]);
        }
    }
}                                      /* End of function rm_motor_voltage_error_compensation_init() */

/***********************************************************************************************************************
 * Function Name : rm_motor_voltage_error_compensation_reset
 * Description   : Resets compensation voltage error value
 * Arguments     : st_volt_comp - The pointer to voltage error compensation structure
 * Return Value  : none
 ***********************************************************************************************************************/
void rm_motor_voltage_error_compensation_reset (motor_current_voltage_compensation_t * st_volt_comp)
{
    uint8_t index;

    for (index = 0U; index < 3U; index++)
    {
        st_volt_comp->f_volt_comp_array[index] = 0.0F;
    }
}                                      /* End of function rm_motor_voltage_error_compensation_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_voltage_error_compensation_calc
 * Description   : Calculate compensates voltage error
 * Arguments     : st_volt_comp - The pointer to voltage error compensation structure
 *                 p_f4_i_array - The pointer to the motor three phase current
 *                 f4_vdc       - Inverter bus voltage
 * Return Value  : none
 ***********************************************************************************************************************/
void rm_motor_voltage_error_compensation_calc (motor_current_voltage_compensation_t * st_volt_comp,
                                               float const                          * p_f4_i_array,
                                               float                                  f4_vdc)
{
    if (MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_ENABLE == st_volt_comp->u1_volt_err_comp_enable) /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
    {
        st_volt_comp->f_vdc = f4_vdc;

        /*===============================================*/
        /* Calculate compensation voltage limit          */
        /*===============================================*/
        st_volt_comp->f_volt_comp_limit = MTR_VOLT_COMP_LIMIT * st_volt_comp->f_vdc;
        rm_motor_volt_comp_calc(p_f4_i_array, st_volt_comp);
    }
    else
    {
        st_volt_comp->f_volt_comp_array[0] = 0.0F;
        st_volt_comp->f_volt_comp_array[1] = 0.0F;
        st_volt_comp->f_volt_comp_array[2] = 0.0F;
    }
}                                      /* End of function rm_motor_voltage_error_compensation_calc() */
