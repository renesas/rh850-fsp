/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include <math.h>
#include "rm_motor_sense_hall.h"       /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "MTSH" in ASCII, used to determine if channel is open */
#define     MOTOR_SENSE_HALL_OPEN                (0x4D545348U)
#define     MOTOR_SENSE_HALL_CLOSE               (0U)

#define     MOTOR_SENSE_HALL_PI                  (3.14159265358979F)
#define     MOTOR_SENSE_HALL_TWOPI               (MOTOR_SENSE_HALL_PI * 2.0F)
#define     MOTOR_SENSE_HALL_30DEGREE            (MOTOR_SENSE_HALL_TWOPI / 12.0F)
#define     MOTOR_SENSE_HALL_60DEGREE            (60.0F)
#define     MOTOR_SENSE_HALL_360DEGREE           (360.0F)
#define     MOTOR_SENSE_HALL_SECTOR_ANGLE        (MOTOR_SENSE_HALL_PI / 3.0F)
#define     MOTOR_SENSE_HALL_HALF                (0.5F)

#define     MOTOR_SENSE_HALL_U_SHIFT             (2)
#define     MOTOR_SENSE_HALL_V_SHIFT             (1)

#define     MOTOR_SENSE_HALL_CALCULATE_KHZ       (1000.0F)

#define     MOTOR_SENSE_HALL_FLAG_SET            (1U)
#define     MOTOR_SENSE_HALL_FLAG_CLEAR          (0U)

#define     MOTOR_SENSE_HALL_FLAG_INVALID_IDX    (0xFFU)

#ifndef MTR_SENSE_HALL_ERROR_RETURN

 #define MTR_SENSE_HALL_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void    motor_sense_hall_reset(motor_sense_hall_instance_ctrl_t * const p_ctrl);
static float   motor_sense_hall_wrap_2pi(float f_angle); /* PRQA S 5209 EOF # Advisory D-4.6 */
static uint8_t rm_motor_sense_hall_read_hall_signal(motor_sense_hall_extended_cfg_t const * p_extended_cfg);
static uint8_t rm_motor_sense_hall_check_hall_signal(motor_sense_hall_extended_cfg_t const * p_extended_cfg,
                                                     uint8_t                                 input_hall_signal,
                                                     uint8_t                                 start_index,
                                                     uint8_t                                 end_index);
static void rm_motor_sense_hall_direction_check(motor_sense_hall_instance_ctrl_t * const p_instance_ctrl);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_angle_api_t g_motor_angle_on_motor_sense_hall = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                  = RM_MOTOR_SENSE_HALL_Open,      /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                 = RM_MOTOR_SENSE_HALL_Close,
    .reset                 = RM_MOTOR_SENSE_HALL_Reset,
    .currentSet            = RM_MOTOR_SENSE_HALL_CurrentSet,
    .speedSet              = RM_MOTOR_SENSE_HALL_SpeedSet,
    .flagPiCtrlSet         = RM_MOTOR_SENSE_HALL_FlagPiCtrlSet,
    .angleSpeedGet         = RM_MOTOR_SENSE_HALL_AngleSpeedGet,
    .estimatedComponentGet = RM_MOTOR_SENSE_HALL_EstimatedComponentGet,
    .parameterUpdate       = RM_MOTOR_SENSE_HALL_ParameterUpdate,
    .internalCalculate     = RM_MOTOR_SENSE_HALL_InternalCalculate,
    .angleAdjust           = RM_MOTOR_SENSE_HALL_AngleAdjust,
    .encoderCyclic         = RM_MOTOR_SENSE_HALL_EncoderCyclic,
    .infoGet               = RM_MOTOR_SENSE_HALL_InfoGet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSE_HALL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the angle hall sensor module. Implements @ref motor_angle_api_t::open.
 *
 * @retval FSP_SUCCESS                      Motor Sense Hall successfully configured.
 * @retval FSP_ERR_ASSERTION                Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open. This module can only be opened once.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Hall sensor signal is invalid at initial state.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_Open (motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;   /* PRQA S 0316 EOF # Advisory R-11.5 */
    fsp_err_t err         = FSP_SUCCESS;
    uint8_t   hall_index  = 0U;
    uint8_t   hall_signal = 0U;
    uint8_t   err_flag    = MOTOR_SENSE_HALL_FLAG_SET;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    motor_sense_hall_extended_cfg_t const * p_extended_cfg =
        (motor_sense_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

    /* Set the additional step of pseudo speed */
    p_instance_ctrl->f4_add_pseudo_speed_rad  = 1.0F / (p_extended_cfg->f_pwm_carrier_freq);
    p_instance_ctrl->f4_add_pseudo_speed_rad *= p_extended_cfg->f4_target_pseudo_speed_rad;
    p_instance_ctrl->f4_add_pseudo_speed_rad /= p_extended_cfg->f4_reach_time_msec;

    motor_sense_hall_reset(p_instance_ctrl);

    hall_signal = rm_motor_sense_hall_read_hall_signal(p_extended_cfg);
    for (hall_index = 0; hall_index < MOTOR_SENSE_HALL_SPEED_COUNTS; hall_index++)
    {
        if (hall_signal == p_extended_cfg->u1_hall_pattern[hall_index])
        {
            /* found match pattern */
            err_flag = MOTOR_SENSE_HALL_FLAG_CLEAR;
            break;
        }
    }

    /* Current signal of hall sensor is invalid */
    if (MOTOR_SENSE_HALL_FLAG_SET == err_flag)
    {
        err = FSP_ERR_INVALID_HW_CONDITION;
    }
    else
    {
        p_instance_ctrl->open = MOTOR_SENSE_HALL_OPEN;
        err = FSP_SUCCESS;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Estimation module. Implements @ref motor_angle_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_Close (motor_angle_ctrl_t * const p_ctrl)
{
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_hall_reset(p_instance_ctrl);

    p_instance_ctrl->open = MOTOR_SENSE_HALL_CLOSE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Estimation module. Implements @ref motor_angle_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_Reset (motor_angle_ctrl_t * const p_ctrl)
{
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_hall_reset(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set d/q-axis Current Data & Voltage Reference. Implements @ref motor_angle_api_t::currentSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_CurrentSet (motor_angle_ctrl_t * const              p_ctrl, /* PRQA S 3673 EOF # Advisory R-8.13 */
                                          motor_angle_current_t * const           p_st_current,
                                          motor_angle_voltage_reference_t * const p_st_voltage)

{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_st_current);
    FSP_PARAMETER_NOT_USED(p_st_voltage);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Set Speed Information. Implements @ref motor_angle_api_t::speedSet
 *
 * @retval FSP_SUCCESS              Data set successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_SpeedSet (motor_angle_ctrl_t * const p_ctrl,
                                        float const                speed_ctrl,
                                        float const                damp_speed)
{
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    p_instance_ctrl->st_input.f4_ref_speed_rad_ctrl = speed_ctrl;

    FSP_PARAMETER_NOT_USED(damp_speed);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set the flag of PI Control runs. Implements @ref motor_angle_api_t::flagPiCtrlSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_FlagPiCtrlSet (motor_angle_ctrl_t * const p_ctrl, uint32_t const flag_pi)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_flg_pi_ctrl = (uint8_t) flag_pi;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Gets the current rotor's angle and rotation speed. Implements @ref motor_angle_api_t::angleSpeedGet
 *
 * @retval FSP_SUCCESS                  Successful data get.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT     Output pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_AngleSpeedGet (motor_angle_ctrl_t * const p_ctrl,
                                             float * const              p_angle,
                                             float * const              p_speed,
                                             float * const              p_phase_err)
{
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;
#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != (p_instance_ctrl));
    MTR_SENSE_HALL_ERROR_RETURN(NULL != p_angle, FSP_ERR_INVALID_ARGUMENT);
    MTR_SENSE_HALL_ERROR_RETURN(NULL != p_speed, FSP_ERR_INVALID_ARGUMENT);
    MTR_SENSE_HALL_ERROR_RETURN(NULL != p_phase_err, FSP_ERR_INVALID_ARGUMENT);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_sense_hall_extended_cfg_t const * p_extended_cfg =
        (motor_sense_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    float    f_temp0;
    uint32_t u4_uvw_sum   = 0U;
    float    f_temp_angle = 0.0F;
    uint8_t  hall_index   = 0U;
    float    period_ctrl  = 1.0F / (p_extended_cfg->f_pwm_carrier_freq * MOTOR_SENSE_HALL_CALCULATE_KHZ);

    FSP_PARAMETER_NOT_USED(p_phase_err);

    /* Position acquisition (hall sensor) read RAW pattern */
    uint8_t raw_hall = 0U;
    raw_hall = rm_motor_sense_hall_read_hall_signal(p_extended_cfg);

    /* Debounce: a new pattern must be stable for u1_trigger_hall_signal_count consecutive
     * reads before it is accepted. Rejects standstill/low-speed Hall chatter so it
     * cannot create fake edges, tiny periods, or false direction changes. */
    if (raw_hall == p_instance_ctrl->u1_hall_candidate)
    {
        if (p_instance_ctrl->u1_hall_stable_count < p_extended_cfg->u1_trigger_hall_signal_count)
        {
            p_instance_ctrl->u1_hall_stable_count++;
        }
    }
    else
    {
        p_instance_ctrl->u1_hall_candidate    = raw_hall;
        p_instance_ctrl->u1_hall_stable_count = 0U;
    }

    /* Advance the accepted signal only when the candidate is stable;
     * otherwise hold the last accepted pattern -> no edge this cycle. */
    if (p_instance_ctrl->u1_hall_stable_count >= p_extended_cfg->u1_trigger_hall_signal_count)
    {
        p_instance_ctrl->u1_last_hall_signal = p_instance_ctrl->u1_hall_signal;
        p_instance_ctrl->u1_hall_signal      = p_instance_ctrl->u1_hall_candidate;
    }

    /* Judge direction base on input command speed to make startup phase run with the same direction */
    if (MOTOR_SENSE_HALL_FLAG_SET == p_instance_ctrl->u1_startup_flag)
    {
        p_instance_ctrl->direction =
            (0.0F >
             p_instance_ctrl->st_input.f4_ref_speed_rad_ctrl) ? MOTOR_SENSE_HALL_DIRECTION_CCW :
            MOTOR_SENSE_HALL_DIRECTION_CW;
    }

    /* Initial cycle */
    if (0U == p_instance_ctrl->u1_last_hall_signal)
    {
        float   init_angle = p_extended_cfg->f_angle_correct;
        uint8_t found      = MOTOR_SENSE_HALL_FLAG_CLEAR;

        hall_index = rm_motor_sense_hall_check_hall_signal(p_extended_cfg,
                                                           p_instance_ctrl->u1_hall_signal,
                                                           0U,
                                                           MOTOR_SENSE_HALL_SPEED_COUNTS);

        /* After debounce time, u1_hall_signal has been updated with validated value
         * otherwise, hall signal pattern is not set */
        if (MOTOR_SENSE_HALL_FLAG_INVALID_IDX != hall_index)
        {
            init_angle += MOTOR_SENSE_HALL_TWOPI *
                          (MOTOR_SENSE_HALL_60DEGREE * (float) hall_index) /
                          MOTOR_SENSE_HALL_360DEGREE;

            init_angle +=
                (p_instance_ctrl->direction ==
                 MOTOR_SENSE_HALL_DIRECTION_CW) ? (-(MOTOR_SENSE_HALL_30DEGREE)) : (MOTOR_SENSE_HALL_30DEGREE);
            found = MOTOR_SENSE_HALL_FLAG_SET;
        }

        if (MOTOR_SENSE_HALL_FLAG_SET == found)
        {
            /* Set the start angle to the current position */
            init_angle = motor_sense_hall_wrap_2pi(init_angle);
            p_instance_ctrl->f_angle_est         = init_angle;
            p_instance_ctrl->u1_last_hall_signal = p_instance_ctrl->u1_hall_signal;
        }

        *p_angle = p_instance_ctrl->f_angle_est;
        *p_speed = 0.0F;

        return FSP_SUCCESS;
    }

    /* After finish d-axis alignment */
    if (MOTOR_SENSE_HALL_FLAG_SET == p_instance_ctrl->u1_flg_pi_ctrl)
    {
        /* Counts carrier interrupt for startup */
        if (p_extended_cfg->u2_trigger_carrier_count > p_instance_ctrl->u2_startup_carrier_count)
        {
            p_instance_ctrl->u2_startup_carrier_count++;
        }

        /* Count time with limitation */
        p_instance_ctrl->u2_carrier_count++;
        if (p_instance_ctrl->u2_carrier_count > p_extended_cfg->u2_maximum_period)
        {
            p_instance_ctrl->u2_carrier_count = p_extended_cfg->u2_maximum_period;
        }

        /* Speed & angle estimation */
        /* At the boundary of hall signal change */
        if (p_instance_ctrl->u1_hall_signal != p_instance_ctrl->u1_last_hall_signal)
        {
            /* startup ongoing: accumulate edges to qualify the handover */
            if (MOTOR_SENSE_HALL_FLAG_SET == p_instance_ctrl->u1_startup_flag)
            {
                if (p_instance_ctrl->u1_startup_hall_edge_count < 255U)
                {
                    p_instance_ctrl->u1_startup_hall_edge_count++;
                }
            }

            /* Rotation direction judge */
            p_instance_ctrl->last_direction = p_instance_ctrl->direction;
            rm_motor_sense_hall_direction_check(p_instance_ctrl);

            p_instance_ctrl->u2_hall_period[p_instance_ctrl->u1_period_counter] = p_instance_ctrl->u2_carrier_count;
            p_instance_ctrl->u1_period_counter++;
            if (p_instance_ctrl->u1_period_counter >= MOTOR_SENSE_HALL_SPEED_COUNTS)
            {
                p_instance_ctrl->u1_period_counter = 0;
            }

            /* When the change of rotational direction happens */
            if (p_instance_ctrl->last_direction != p_instance_ctrl->direction)
            {
                /* Once the period is set to fix value */
                p_instance_ctrl->u2_hall_period[0] = p_extended_cfg->u2_default_counts;
                p_instance_ctrl->u2_hall_period[1] = p_extended_cfg->u2_default_counts;
                p_instance_ctrl->u2_hall_period[2] = p_extended_cfg->u2_default_counts;
                p_instance_ctrl->u2_hall_period[3] = p_extended_cfg->u2_default_counts;
                p_instance_ctrl->u2_hall_period[4] = p_extended_cfg->u2_default_counts;
                p_instance_ctrl->u2_hall_period[5] = p_extended_cfg->u2_default_counts;
            }

            u4_uvw_sum = (uint32_t) p_instance_ctrl->u2_hall_period[0] + (uint32_t) p_instance_ctrl->u2_hall_period[1] +
                         (uint32_t) p_instance_ctrl->u2_hall_period[2] + (uint32_t) p_instance_ctrl->u2_hall_period[3] +
                         (uint32_t) p_instance_ctrl->u2_hall_period[4] + (uint32_t) p_instance_ctrl->u2_hall_period[5];

            p_instance_ctrl->u2_carrier_count = 0U;

            /* Increase direction */
            if (MOTOR_SENSE_HALL_DIRECTION_CW == p_instance_ctrl->direction)
            {
                p_instance_ctrl->f_angle           = -(MOTOR_SENSE_HALL_30DEGREE);
                p_instance_ctrl->f_angle_per_count = (MOTOR_SENSE_HALL_TWOPI / (float) u4_uvw_sum);
            }
            /* Decrease direction */
            else
            {
                p_instance_ctrl->f_angle           = MOTOR_SENSE_HALL_30DEGREE;
                p_instance_ctrl->f_angle_per_count = -(MOTOR_SENSE_HALL_TWOPI / (float) u4_uvw_sum);
            }

            f_temp_angle = p_extended_cfg->f_angle_correct + p_instance_ctrl->f_angle;

            float new_speed = p_instance_ctrl->f_angle_per_count *
                              (p_extended_cfg->f_pwm_carrier_freq * MOTOR_SENSE_HALL_CALCULATE_KHZ);
            p_instance_ctrl->f_calculated_speed = (MOTOR_SENSE_HALL_HALF * p_instance_ctrl->f_calculated_speed) +
                                                  (MOTOR_SENSE_HALL_HALF * new_speed);

            hall_index = rm_motor_sense_hall_check_hall_signal(p_extended_cfg,
                                                               p_instance_ctrl->u1_hall_signal,
                                                               0U,
                                                               MOTOR_SENSE_HALL_SPEED_COUNTS);

            if (MOTOR_SENSE_HALL_FLAG_INVALID_IDX != hall_index)
            {
                f_temp_angle += MOTOR_SENSE_HALL_SECTOR_ANGLE * (float) hall_index;
            }

            p_instance_ctrl->f_angle_est = f_temp_angle;

            /* Converted angle within 0..2PI */
            p_instance_ctrl->f_angle_est = motor_sense_hall_wrap_2pi(p_instance_ctrl->f_angle_est);
            *p_speed = p_instance_ctrl->f_calculated_speed;
        }
        /* During the same hall signal is detected */
        else
        {
            f_temp0 = fabsf(p_instance_ctrl->f_calculated_speed);

            /* Pseudo speed is used until the motor rotation become stable. */
            if ((p_extended_cfg->f4_start_speed_rad > f_temp0) &&
                (MOTOR_SENSE_HALL_FLAG_SET == p_instance_ctrl->u1_startup_flag))
            {
                float f4_target_pseudo_speed_rad = p_extended_cfg->f4_target_pseudo_speed_rad;

                if (p_instance_ctrl->st_input.f4_ref_speed_rad_ctrl >= 0.0F)
                {
                    p_instance_ctrl->f4_pseudo_speed_rad += p_instance_ctrl->f4_add_pseudo_speed_rad;
                    p_instance_ctrl->f4_pseudo_speed_rad  =
                        (f4_target_pseudo_speed_rad <
                         p_instance_ctrl->f4_pseudo_speed_rad) ? f4_target_pseudo_speed_rad : p_instance_ctrl->
                        f4_pseudo_speed_rad;
                }
                else
                {
                    p_instance_ctrl->f4_pseudo_speed_rad -= p_instance_ctrl->f4_add_pseudo_speed_rad;
                    p_instance_ctrl->f4_pseudo_speed_rad  =
                        (-(f4_target_pseudo_speed_rad) >
                         p_instance_ctrl->f4_pseudo_speed_rad) ? (-(f4_target_pseudo_speed_rad)) : p_instance_ctrl->
                        f4_pseudo_speed_rad;
                }

                *p_speed = p_instance_ctrl->f4_pseudo_speed_rad;

                /* Ramp up angle from pseudo speed * T_control */
                p_instance_ctrl->f_angle_est += p_instance_ctrl->f4_pseudo_speed_rad * period_ctrl;
            }
            else
            {
                /* if startup flag is clear but rotor does not rotate enough to change hall pattern */
                p_instance_ctrl->f_angle_est += p_instance_ctrl->f_calculated_speed * period_ctrl;
                *p_speed = p_instance_ctrl->f_calculated_speed;
            }

            /* Converted angle within 0..2PI */

            p_instance_ctrl->f_angle_est = motor_sense_hall_wrap_2pi(p_instance_ctrl->f_angle_est);
        }

        if (MOTOR_SENSE_HALL_FLAG_SET == p_instance_ctrl->u1_startup_flag)
        {
            /* Exceed startup threshold and has same direction with speed command
             * and enough 6 edge of rotation which is 1 full electrical round
             */
            if ((p_extended_cfg->f4_start_speed_rad < fabsf(p_instance_ctrl->f_calculated_speed)) &&
                ((p_instance_ctrl->f_calculated_speed * p_instance_ctrl->st_input.f4_ref_speed_rad_ctrl) > 0.0F) &&
                (p_instance_ctrl->u1_startup_hall_edge_count >= MOTOR_SENSE_HALL_SPEED_COUNTS))
            {
                p_instance_ctrl->u1_startup_flag = MOTOR_SENSE_HALL_FLAG_CLEAR;
                *p_speed = p_instance_ctrl->f_calculated_speed;
                p_instance_ctrl->u1_startup_hall_edge_count = 0U;
            }
        }

        *p_angle = p_instance_ctrl->f_angle_est;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Gets estimated d/q-axis component. Implements @ref motor_angle_api_t::estimatedComponentGet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_EstimatedComponentGet (motor_angle_ctrl_t * const p_ctrl,
                                                     float * const              p_ed,
                                                     float * const              p_eq)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_ed);
    FSP_PARAMETER_NOT_USED(p_eq);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle&Speed Estimation. Implements @ref motor_angle_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data is update.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_ParameterUpdate (motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * const p_cfg)
{
    motor_sense_hall_instance_ctrl_t * const p_instance_ctrl = (motor_sense_hall_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_HALL_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MTR_SENSE_HALL_ERROR_RETURN(MOTOR_SENSE_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    motor_sense_hall_extended_cfg_t const * p_extended_cfg =
        (motor_sense_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Set the additional step of pseudo speed */
    p_instance_ctrl->f4_add_pseudo_speed_rad  = 1.0F / (p_extended_cfg->f_pwm_carrier_freq);
    p_instance_ctrl->f4_add_pseudo_speed_rad *= p_extended_cfg->f4_target_pseudo_speed_rad;
    p_instance_ctrl->f4_add_pseudo_speed_rad /= p_extended_cfg->f4_reach_time_msec;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculate internal parameters. Implements @ref motor_angle_api_t::internalCalculate
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_InternalCalculate (motor_angle_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Angle Adjustment Process. Implements @ref motor_angle_api_t::angleAdjust
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_AngleAdjust (motor_angle_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Encoder Cyclic Process (Call in cyclic timer). Implements @ref motor_angle_api_t::encoderCyclic
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_EncoderCyclic (motor_angle_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Gets information of Encoder Angle Module. Implements @ref motor_angle_api_t::infoGet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_HALL_InfoGet (motor_angle_ctrl_t * const p_ctrl, motor_angle_encoder_info_t * const p_info)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSE_HALL)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : motor_sense_hall_reset
 * Description   : Reset internal variables
 * Arguments     : p_ctrl - The pointer to module variables
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_sense_hall_reset (motor_sense_hall_instance_ctrl_t * const p_ctrl)
{
    uint8_t hall_index;
    motor_sense_hall_extended_cfg_t const * p_extended_cfg =
        (motor_sense_hall_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    p_ctrl->u1_hall_signal             = 0U;
    p_ctrl->u1_last_hall_signal        = 0U;
    p_ctrl->direction                  = MOTOR_SENSE_HALL_DIRECTION_CW;
    p_ctrl->last_direction             = MOTOR_SENSE_HALL_DIRECTION_CW;
    p_ctrl->u2_carrier_count           = 0U;
    p_ctrl->u1_period_counter          = 0U;
    p_ctrl->f_angle                    = 0.0F;
    p_ctrl->f_angle_per_count          = 0.0F;
    p_ctrl->f_calculated_speed         = 0.0F;
    p_ctrl->u1_startup_hall_edge_count = 0;
    p_ctrl->u1_flg_pi_ctrl             = MOTOR_SENSE_HALL_FLAG_CLEAR;

    /* Reset startup parameters. */
    p_ctrl->f4_pseudo_speed_rad = 0.0F;

    p_ctrl->st_input.f4_ref_speed_rad_ctrl = 0.0F;
    p_ctrl->u2_startup_carrier_count       = 0U;
    p_ctrl->u1_hall_candidate              = 0U;
    p_ctrl->u1_hall_stable_count           = 0U;

    p_ctrl->u1_startup_flag = MOTOR_SENSE_HALL_FLAG_SET;
    p_ctrl->f_angle_est     = 0.0F;

    for (hall_index = 0U; hall_index < MOTOR_SENSE_HALL_SPEED_COUNTS; hall_index++)
    {
        p_ctrl->u2_hall_period[hall_index] = p_extended_cfg->u2_default_counts;
    }
}                                      /* End of function motor_sense_hall_reset */

/***********************************************************************************************************************
 * Function Name : motor_sense_hall_wrap_2pi
 * Description   : Wrap input angle to range of 0..2pi
 * Arguments     : f_angle - The input angle to be wrapped
 * Return Value  : f_angle - The wrapped angle with range 0..2pi
 **********************************************************************************************************************/
static float motor_sense_hall_wrap_2pi (float f_angle)
{
    float f_angle_val = f_angle;
    f_angle_val = fmodf(f_angle_val, MOTOR_SENSE_HALL_TWOPI);
    if (f_angle_val < 0.0F)
    {
        f_angle_val += MOTOR_SENSE_HALL_TWOPI;
    }

    return f_angle_val;
}                                      /* End of function motor_sense_hall_wrap_2pi */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_hall_read_hall_signal
 * Description   : Read and return hall sensor signal value
 * Arguments     : p_extended_cfg - The pointer to extended configuration
 * Return Value  : hall pattern value
 **********************************************************************************************************************/
static uint8_t rm_motor_sense_hall_read_hall_signal (motor_sense_hall_extended_cfg_t const * p_extended_cfg)
{
    /* Position acquisition (hall sensor) read RAW pattern */
    uint8_t  raw_hall      = 0U;
    uint32_t u4_temp_level = 0U;

    u4_temp_level = R_BSP_PinRead(p_extended_cfg->port_hall_sensor_u);
    raw_hall      = (uint8_t) (u4_temp_level << MOTOR_SENSE_HALL_U_SHIFT);
    u4_temp_level = R_BSP_PinRead(p_extended_cfg->port_hall_sensor_v);
    raw_hall     |= (uint8_t) (u4_temp_level << MOTOR_SENSE_HALL_V_SHIFT);
    u4_temp_level = R_BSP_PinRead(p_extended_cfg->port_hall_sensor_w);
    raw_hall     |= (uint8_t) (u4_temp_level);

    return raw_hall;
}                                      /* End of rm_motor_sense_hall_read_hall_signal */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_hall_check_hall_signal
 * Description   : Loop through defined hall signal pattern to check if input hall pattern is valid or invalid
 * Arguments     : p_extended_cfg    - The pointer to extended configuration
 *               : input_hall_signal - The input hall pattern signal
 *               : start_index       - The start index to check in configuration array
 *               : end_index         - The end index to check in configuration array
 * Return Value  : hall_index        - Valid index of corresponding input hall pattern signal
 *               : MOTOR_SENSE_HALL_FLAG_INVALID_IDX - Invalid index of corresponding input hall pattern signal
 **********************************************************************************************************************/
static uint8_t rm_motor_sense_hall_check_hall_signal (motor_sense_hall_extended_cfg_t const * p_extended_cfg,
                                                      uint8_t                                 input_hall_signal,
                                                      uint8_t                                 start_index,
                                                      uint8_t                                 end_index)
{
    uint8_t hall_index = MOTOR_SENSE_HALL_FLAG_INVALID_IDX;
    for (hall_index = start_index; hall_index < end_index; hall_index++)
    {
        if (input_hall_signal == p_extended_cfg->u1_hall_pattern[hall_index])
        {
            return hall_index;
        }
    }

    return MOTOR_SENSE_HALL_FLAG_INVALID_IDX;
}                                      /* End of rm_motor_sense_hall_check_hall_signal */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_hall_direction_check
 * Description   : Loop through defined hall signal pattern to check if direction is CW or CCW
 * Arguments     : p_instance_ctrl - The pointer to instance control
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_hall_direction_check (motor_sense_hall_instance_ctrl_t * const p_instance_ctrl)
{
    motor_sense_hall_extended_cfg_t const * p_extended_cfg =
        (motor_sense_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    uint8_t hall_index = 0U;
    if (MOTOR_SENSE_HALL_FLAG_CLEAR == p_instance_ctrl->u1_startup_flag)
    {
        hall_index = rm_motor_sense_hall_check_hall_signal(p_extended_cfg,
                                                           p_instance_ctrl->u1_hall_signal,
                                                           0U,
                                                           MOTOR_SENSE_HALL_SPEED_COUNTS);

        if (MOTOR_SENSE_HALL_FLAG_INVALID_IDX != hall_index)
        {
            /* Calculate previous and next indices with wraparound */
            uint8_t prev_index = (hall_index == 0U) ?
                                 (MOTOR_SENSE_HALL_SPEED_COUNTS - 1U) :
                                 (hall_index - 1U);

            uint8_t next_index = (hall_index == (MOTOR_SENSE_HALL_SPEED_COUNTS - 1U)) ?
                                 0U :
                                 (hall_index + 1U);

            /* Check CW (backward transition) */
            if (p_instance_ctrl->u1_last_hall_signal == p_extended_cfg->u1_hall_pattern[prev_index])
            {
                p_instance_ctrl->direction = MOTOR_SENSE_HALL_DIRECTION_CW;
            }
            /* Check CCW (forward transition) - only if CW didn't match */
            else if (p_instance_ctrl->u1_last_hall_signal == p_extended_cfg->u1_hall_pattern[next_index])
            {
                p_instance_ctrl->direction = MOTOR_SENSE_HALL_DIRECTION_CCW;
            }
            else
            {
                /* Do nothing */
            }
        }
    }
}                                      /* End of rm_motor_sense_hall_direction_check */
