/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_sense_resolver.h"   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define  MOTOR_SENSE_RESOLVER_OPEN       (0x4D545345U)

#define  MOTOR_SENSE_RESOLVER_QUARTER    (0.25F) /* PRQA S 1534 EOF # Advisory R-2.5 */

#ifndef MOTOR_SENSE_RESOLVER_ERROR_RETURN

 #define MOTOR_SENSE_RESOLVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#define MOTOR_SENSE_RESOLVER_CW          (0U)
#define MOTOR_SENSE_RESOLVER_CCW         (1U)

#define MOTOR_SENSE_RESOLVER_PI          (3.14159265358979F)
#define MOTOR_SENSE_RESOLVER_TWOPI       (MOTOR_SENSE_RESOLVER_PI * 2.0F)
#define MOTOR_SENSE_RESOLVER_TWOPI_60    (MOTOR_SENSE_RESOLVER_TWOPI / 60.0F)

/* Lower boundary to avoid noise in angle feedback ~ 0.5 Angle resolution [rad]*/
#define MOTOR_SENSE_RESOLVER_ANGLE_RAD_RESOLUTION(x)    (MOTOR_SENSE_RESOLVER_PI / (float) (x)) /* PRQA S 5209, 3472 EOF # Advisory D-4.6, Advisory D-4.9 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void  rm_motor_sense_resolver_cyclic(motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl);
static void  rm_motor_sense_resolver_reset_param(motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl);
static float rm_motor_sense_resolver_wrap_0_2pi(float f_angle_rad);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_angle_api_t g_motor_angle_on_motor_resolver =  /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                  = RM_MOTOR_SENSE_RESOLVER_Open, /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                 = RM_MOTOR_SENSE_RESOLVER_Close,
    .reset                 = RM_MOTOR_SENSE_RESOLVER_Reset,
    .internalCalculate     = RM_MOTOR_SENSE_RESOLVER_InternalCalculate,
    .angleSpeedGet         = RM_MOTOR_SENSE_RESOLVER_AngleSpeedGet,
    .angleAdjust           = RM_MOTOR_SENSE_RESOLVER_AngleAdjust,
    .cyclicProcess         = RM_MOTOR_SENSE_RESOLVER_CyclicProcess,
    .infoGet               = RM_MOTOR_SENSE_RESOLVER_InfoGet,
    .parameterUpdate       = RM_MOTOR_SENSE_RESOLVER_ParameterUpdate,
    .currentSet            = RM_MOTOR_SENSE_RESOLVER_CurrentSet,
    .speedSet              = RM_MOTOR_SENSE_RESOLVER_SpeedSet,
    .flagPiCtrlSet         = RM_MOTOR_SENSE_RESOLVER_FlagPiCtrlSet,
    .estimatedComponentGet = RM_MOTOR_SENSE_RESOLVER_EstimatedComponentGet,
    .sensorDataSet         = RM_MOTOR_SENSE_RESOLVER_SensorDataSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSE_RESOLVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Angle Resolver module. Implements @ref motor_angle_api_t::open.
 *
 * @retval FSP_SUCCESS              Angle Resolver module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_Open (motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif
    motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_sense_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

    p_instance_ctrl->p_cfg = p_cfg;
    motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_sense_resolver_extended_cfg_t const *) p_cfg->p_extend;

#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_extended_cfg);
    MOTOR_SENSE_RESOLVER_ERROR_RETURN(MOTOR_SENSE_RESOLVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Set used instances */
    if (NULL != p_extended_cfg->p_rdc_instance)
    {
        err = p_extended_cfg->p_rdc_instance->p_api->open(p_extended_cfg->p_rdc_instance->p_ctrl,
                                                          p_extended_cfg->p_rdc_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            p_instance_ctrl->p_rdc_instance = p_extended_cfg->p_rdc_instance;
        }
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->f_speed_rad       = 0.0F;
        p_instance_ctrl->f_mech_speed_rad  = 0.0F;
        p_instance_ctrl->f_position_rad    = 0.0F;
        p_instance_ctrl->f_rotor_angle     = 0.0F;
        p_instance_ctrl->f_rotor_angle_pre = 0.0F;

        p_instance_ctrl->p_cfg        = p_cfg;
        p_instance_ctrl->u1_direction = MOTOR_SENSE_RESOLVER_CW;

        /* Start RDC */
        if (NULL != p_instance_ctrl->p_rdc_instance)
        {
            err = p_instance_ctrl->p_rdc_instance->p_api->start(p_instance_ctrl->p_rdc_instance->p_ctrl,
                                                                p_instance_ctrl->p_rdc_instance->p_cfg);
        }
    }

    /* Mark driver as open */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_SENSE_RESOLVER_OPEN;
    }

    return err;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Resolver module. Implements @ref motor_angle_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_Close (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_sense_resolver_instance_ctrl_t *) p_ctrl;
#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_RESOLVER_ERROR_RETURN(MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_sense_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Close used instances */
    if (NULL != p_extended_cfg->p_rdc_instance)
    {
        err = p_instance_ctrl->p_rdc_instance->p_api->close(p_instance_ctrl->p_rdc_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        rm_motor_sense_resolver_reset_param(p_instance_ctrl);

        /* Mark module as close */
        p_instance_ctrl->open = 0U;
    }

    return err;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_Close */

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Resolver module. Implements @ref motor_angle_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_Reset (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_sense_resolver_instance_ctrl_t *) p_ctrl;
#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_RESOLVER_ERROR_RETURN(MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_sense_resolver_reset_param(p_instance_ctrl);

    /* Reset used instances */
    if (NULL != p_instance_ctrl->p_rdc_instance)
    {
        err = p_instance_ctrl->p_rdc_instance->p_api->stop(p_instance_ctrl->p_rdc_instance->p_ctrl);

        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_rdc_instance->p_api->reset(p_instance_ctrl->p_rdc_instance->p_ctrl);
        }
    }

    return err;
}                                                                                       /* End of function RM_MOTOR_SENSE_RESOLVER_Reset */

/*******************************************************************************************************************//**
 * @brief Calculate internal parameters. Implements @ref motor_angle_api_t::internalCalculate
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_InternalCalculate (motor_angle_ctrl_t * const p_ctrl) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_InternalCalculate */

/*******************************************************************************************************************//**
 * @brief Gets the current rotor's angle and rotation speed. Implements @ref motor_angle_api_t::angleSpeedGet
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_AngleSpeedGet (motor_angle_ctrl_t * const p_ctrl,
                                                 float * const              p_angle,
                                                 float * const              p_speed,
                                                 float * const              p_phase_err)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_sense_resolver_instance_ctrl_t *) p_ctrl;
    float             f4_mech_speed = 0.0F;
    float             f4_elec_speed = 0.0F;
    float             f4_mech_angle = 0.0F;
    float             f4_elec_angle = 0.0F;
    float             f4_temp_angle = 0.0F;
    double            d_temp        = 0.0;
    rdc_result_data_t rdc_result;

#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_angle);
    FSP_ASSERT(NULL != p_speed);
    FSP_ASSERT(NULL != p_phase_err);
    MOTOR_SENSE_RESOLVER_ERROR_RETURN(MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_sense_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    uint16_t u2_pole_pairs   = p_extended_cfg->st_motor_params.u2_mtr_pp;
    uint32_t u4_shift_amount = (uint32_t) p_instance_ctrl->p_rdc_instance->p_cfg->resolution;
    uint32_t resolution      = ((uint32_t) 1U) << u4_shift_amount;

    float offset                = p_instance_ctrl->st_resolver_parameter.f4_resolver_angle_offset;
    float f_mech_angle_corr_rad = 0.0F;
    float delta_angle_rad       = 0.0F;

    if (NULL != p_instance_ctrl->p_rdc_instance)
    {
        p_instance_ctrl->p_rdc_instance->p_api->posSpdCalc(p_instance_ctrl->p_rdc_instance->p_ctrl,
                                                           p_instance_ctrl->p_rdc_instance->p_cfg,
                                                           &rdc_result);
    }

    /* Mechanical speed radian per second */
    f4_mech_speed = rdc_result.velocity * MOTOR_SENSE_RESOLVER_TWOPI_60;

    /* Electrical speed radian per second */
    f4_elec_speed = f4_mech_speed * (float) u2_pole_pairs;

    /* Mechanical angle (rad) */
    f4_mech_angle = ((float) rdc_result.angle_conversion / (float) resolution) * MOTOR_SENSE_RESOLVER_TWOPI;

    /* During angle adjust, keep speed = 0 */
    if (MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_FINISH !=
        p_instance_ctrl->st_resolver_parameter.u1_resolver_angle_adj_status)
    {
        /* Convert mechanical angle to electrical angle (rad) */
        f4_temp_angle = f4_mech_angle * (float) u2_pole_pairs;
        d_temp        = (double) f4_temp_angle;
        f4_elec_angle = (float) (fmod(d_temp, (double) MOTOR_SENSE_RESOLVER_TWOPI));
        f4_elec_angle = rm_motor_sense_resolver_wrap_0_2pi(f4_elec_angle);

        /* Speed must be zero while adjusting angle */
        p_instance_ctrl->f_mech_speed_rad = 0.0F;
        p_instance_ctrl->f_speed_rad      = 0.0F;
        *p_speed = 0.0F;

        /* Output raw mech_angle and elec_angle during angle adjust */
        *p_phase_err = f4_mech_angle;
        *p_angle     = f4_elec_angle;
        p_instance_ctrl->f_rotor_angle_pre = f4_mech_angle;
        p_instance_ctrl->f_rotor_angle     = f4_mech_angle;
    }
    else
    {
        /* Angle adjustment done, calculate elec_speed from RDC module */
        p_instance_ctrl->f_mech_speed_rad = f4_mech_speed;
        p_instance_ctrl->f_speed_rad      = f4_elec_speed;
        *p_speed = f4_elec_speed;

        /* Feedback angle with offset */
        f_mech_angle_corr_rad = rm_motor_sense_resolver_wrap_0_2pi(f4_mech_angle + offset);

        /* Electrical angle in rad */
        *p_angle = rm_motor_sense_resolver_wrap_0_2pi(f_mech_angle_corr_rad * (float) u2_pole_pairs);

        /* Accumulated mechanical position for multiple turn */
        p_instance_ctrl->f_rotor_angle_pre = p_instance_ctrl->f_rotor_angle;
        p_instance_ctrl->f_rotor_angle     = f_mech_angle_corr_rad;
        delta_angle_rad = p_instance_ctrl->f_rotor_angle - p_instance_ctrl->f_rotor_angle_pre;

        if (delta_angle_rad > MOTOR_SENSE_RESOLVER_PI)
        {
            delta_angle_rad -= MOTOR_SENSE_RESOLVER_TWOPI;
        }
        else if (delta_angle_rad < -MOTOR_SENSE_RESOLVER_PI)
        {
            delta_angle_rad += MOTOR_SENSE_RESOLVER_TWOPI;
        }
        else
        {
            /* Do nothing */
        }

        if (((float) fabs(delta_angle_rad)) < MOTOR_SENSE_RESOLVER_ANGLE_RAD_RESOLUTION(resolution)) /* PRQA S 3469 # Advisory D-4.9 */
        {
            delta_angle_rad = 0.0F;
        }

        p_instance_ctrl->f_position_rad += delta_angle_rad;
        *p_phase_err = p_instance_ctrl->f_position_rad;
    }

    return err;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_AngleSpeedGet */

/*******************************************************************************************************************//**
 * @brief Angle Adjustment Process. Implements @ref motor_angle_api_t::angleAdjust
 *
 * @retval FSP_ERR_UNSUPPORTED   Unsupported
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_AngleAdjust (motor_angle_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_AngleAdjust */

/*******************************************************************************************************************//**
 * @brief Perform cyclic process. Implements @ref motor_angle_api_t::cyclicProcess
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_CyclicProcess (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_sense_resolver_instance_ctrl_t *) p_ctrl;
#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_RESOLVER_ERROR_RETURN(MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_sense_resolver_cyclic(p_instance_ctrl);

    return err;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_CyclicProcess */

/*******************************************************************************************************************//**
 * @brief Gets information of Resolver Angle Module. Implements @ref motor_angle_api_t::infoGet
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_InfoGet (motor_angle_ctrl_t * const p_ctrl, motor_angle_encoder_info_t * const p_info)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_sense_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */
    uint8_t temp_full = 0U;

#if (MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    MOTOR_SENSE_RESOLVER_ERROR_RETURN(MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_info->e_adjust_status =
        (motor_sense_encoder_angle_adjust_t) p_instance_ctrl->st_resolver_parameter.u1_resolver_angle_adj_status; /* PRQA S 4322 EOF # Advisory R-10.5 */

    if (p_instance_ctrl->st_resolver_parameter.u2_resolver_angle_adj_count >=
        p_instance_ctrl->st_resolver_parameter.u2_resolver_angle_adj_time)
    {
        temp_full = 1U;
    }

    p_info->u1_adjust_count_full = temp_full;

    return err;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_InfoGet */

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle&Speed calculation with an resolver. Implements @ref motor_angle_api_t::parameterUpdate
 *
 * @retval FSP_ERR_UNSUPPORTED   Unsupported
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_ParameterUpdate (motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * p_cfg)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_cfg);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_ParameterUpdate */

/*******************************************************************************************************************//**
 * @brief Set d/q-axis Current Data & Voltage Reference. Implements @ref motor_angle_api_t::currentSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense resolver software currentSet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_CurrentSet (motor_angle_ctrl_t * const              p_ctrl,
                                              motor_angle_current_t * const           p_st_current,
                                              motor_angle_voltage_reference_t * const p_st_voltage)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_st_current);
    FSP_PARAMETER_NOT_USED(p_st_voltage);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_CurrentSet */

/*******************************************************************************************************************//**
 * @brief Set Speed Information. Implements @ref motor_angle_api_t::speedSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense resolver software speedSet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_SpeedSet (motor_angle_ctrl_t * const p_ctrl,
                                            float const                speed_ctrl,
                                            float const                damp_speed)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(speed_ctrl);
    FSP_PARAMETER_NOT_USED(damp_speed);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_SpeedSet */

/*******************************************************************************************************************//**
 * @brief Set the flag of PI Control runs. Implements @ref motor_angle_api_t::flagPiCtrlSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense resolver software flagPiCtrlSet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_FlagPiCtrlSet (motor_angle_ctrl_t * const p_ctrl, uint32_t const flag_pi)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(flag_pi);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_FlagPiCtrlSet */

/*******************************************************************************************************************//**
 * @brief Gets estimated d/q-axis component. Implements @ref motor_angle_api_t::estimatedComponentGet
 *
 * @retval FSP_ERR_UNSUPPORTED       Motor sense resolver software estimatedComponentGet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_EstimatedComponentGet (motor_angle_ctrl_t * const p_ctrl,
                                                         float * const              p_ed,
                                                         float * const              p_eq)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_ed);
    FSP_PARAMETER_NOT_USED(p_eq);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_EstimatedComponentGet */

/*******************************************************************************************************************//**
 * @brief Set sensor data. Implements @ref motor_angle_api_t::sensorDataSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_RESOLVER_SensorDataSet (motor_angle_ctrl_t * const    p_ctrl,
                                                 motor_angle_ad_data_t * const p_ad_data)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_ad_data);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_SENSE_RESOLVER_SensorDataSet */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSE_RESOLVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name: rm_motor_sense_resolver_wrap_0_2pi
 * Description  : Wrap angle in 0..2pi
 * Arguments    : f_angle_rad - motor angle [rad]
 * Return Value : f_angle_rad - motor angle [rad]
 **********************************************************************************************************************/

static float rm_motor_sense_resolver_wrap_0_2pi (float f_angle_rad)
{
    float f_angle_val = f_angle_rad;
    f_angle_val = fmodf(f_angle_val, MOTOR_SENSE_RESOLVER_TWOPI);
    if (f_angle_val < 0.0F)
    {
        f_angle_val += MOTOR_SENSE_RESOLVER_TWOPI;
    }

    return f_angle_val;
}                                      /* End of function rm_motor_sense_resolver_wrap_0_2pi */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_resolver_cyclic
 * Description   : Cyclic process of Resolver (Call at timer interrupt)
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_resolver_cyclic (motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl)
{
    /* Set the angle adjust status to finish */
    if (p_instance_ctrl->st_input.e_adjust_status == MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_FINISH)
    {
        /* Get the mech angle offset from motor_current module */
        p_instance_ctrl->st_resolver_parameter.f4_resolver_angle_offset =
            p_instance_ctrl->st_input.f4_resolver_angle_offset;

        /* Get the angle count offset from hw_enhanced module */
        p_instance_ctrl->st_resolver_parameter.u2_resolver_mech_offset =
            p_instance_ctrl->st_input.u2_resolver_mech_offset;

        p_instance_ctrl->st_resolver_parameter.u2_resolver_angle_adj_count =
            p_instance_ctrl->st_resolver_parameter.u2_resolver_angle_adj_time;

        p_instance_ctrl->st_resolver_parameter.u1_resolver_angle_adj_status = MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_FINISH;
    }
}                                      /* End of function rm_motor_sense_resolver_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_resolver_reset_param
 * Description   : Reset all runtime parameters in instance
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_resolver_reset_param (motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl)
{
    /* Reset instance data */
    p_instance_ctrl->u1_direction      = 0U;
    p_instance_ctrl->f_speed_rad       = 0.0F;
    p_instance_ctrl->f_mech_speed_rad  = 0.0F;
    p_instance_ctrl->f_position_rad    = 0.0F;
    p_instance_ctrl->f_rotor_angle     = 0.0F;
    p_instance_ctrl->f_rotor_angle_pre = 0.0F;

    p_instance_ctrl->st_input.e_adjust_status          = MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_90_DEGREE;
    p_instance_ctrl->st_input.f4_resolver_angle_offset = 0.0F;
    p_instance_ctrl->st_input.u1_adjust_count_full     = 0U;
    p_instance_ctrl->st_input.u2_resolver_mech_offset  = 0U;

    p_instance_ctrl->st_resolver_parameter.f4_resolver_angle_offset     = 0.0F;
    p_instance_ctrl->st_resolver_parameter.f4_resolver_position_rad     = 0.0F;
    p_instance_ctrl->st_resolver_parameter.f4_resolver_speed_rad        = 0.0F;
    p_instance_ctrl->st_resolver_parameter.u1_resolver_angle_adj_status = MOTOR_SENSE_RESOLVER_ANGLE_ADJUST_90_DEGREE;
    p_instance_ctrl->st_resolver_parameter.u2_resolver_angle_adj_count  = 0U;
    p_instance_ctrl->st_resolver_parameter.u2_resolver_angle_adj_time   = 0U;
    p_instance_ctrl->st_resolver_parameter.u2_resolver_mech_offset      = 0U;
}                                      /* End of function rm_motor_sense_resolver_reset_param */
