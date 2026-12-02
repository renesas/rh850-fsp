/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_sense_encoder.h"    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_SENSE_ENCODER_OPEN       (0x4D545345U)
#define MOTOR_SENSE_ENCODER_CLOSE      (0U)
#define MOTOR_SENSE_ENCODER_QUARTER    (0.25F)

#ifndef MOTOR_SENSE_ENCODER_ERROR_RETURN
 #define MOTOR_SENSE_ENCODER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN(((a)), ((err)))
#endif

#define MOTOR_SENSE_ENCODER_FLAG_CLEAR        (0U) /* PRQA S 1534 EOF # Advisory R-2.5 */
#define MOTOR_SENSE_ENCODER_CW                (0U)
#define MOTOR_SENSE_ENCODER_PI                (3.14159265358979F)
#define MOTOR_SENSE_ENCODER_TWOPI             (3.14159265358979F * 2.0F)

/* position and speed calculation mode */
#define MOTOR_SENSE_ENCODER_CTRL_INTERRUPT    (1U)

/* encoder const definition */
#define MOTOR_SENSE_ENCODER_CALCULATE_KHz     (1000.0F)
#define MOTOR_SENSE_ENCODER_CALCULATE_60      (60.0F)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_cyclic(motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl);
static void rm_motor_sense_encoder_init(motor_sense_encoder_parameter_t    * p_encoder,
                                        motor_sense_encoder_config_t const * p_config);
static void rm_motor_sense_encoder_reset(motor_sense_encoder_parameter_t * p_encoder); /* PRQA S 1710 EOF # Advisory D-4.5 */
static void rm_motor_sense_encoder_highspeed_init(motor_sense_encoder_highspeed_t          * p_ehighspeed,
                                                  motor_sense_encoder_extended_cfg_t const * p_extended_cfg);
static void rm_motor_sense_encoder_highspeed_reset(motor_sense_encoder_highspeed_t * p_ehighspeed);
static void rm_motor_sense_encoder_input_reset(motor_sense_encoder_input_t * p_st_input);
static void rm_motor_sense_encoder_calculate_count_difference(motor_sense_encoder_instance_ctrl_t * const p_ctrl);
static void rm_motor_sense_encoder_highspeed_calculate(motor_sense_encoder_instance_ctrl_t * const p_ctrl,
                                                       float                                       f4_position_err, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                       float                                       f4_ctrl_period);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_angle_api_t g_motor_angle_on_motor_encoder =  /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                  = RM_MOTOR_SENSE_ENCODER_Open, /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                 = RM_MOTOR_SENSE_ENCODER_Close,
    .reset                 = RM_MOTOR_SENSE_ENCODER_Reset,
    .internalCalculate     = RM_MOTOR_SENSE_ENCODER_InternalCalculate,
    .angleSpeedGet         = RM_MOTOR_SENSE_ENCODER_AngleSpeedGet,
    .angleAdjust           = RM_MOTOR_SENSE_ENCODER_AngleAdjust,
    .encoderCyclic         = RM_MOTOR_SENSE_ENCODER_EncoderCyclic,
    .cyclicProcess         = RM_MOTOR_SENSE_ENCODER_CyclicProcess,
    .infoGet               = RM_MOTOR_SENSE_ENCODER_InfoGet,
    .parameterUpdate       = RM_MOTOR_SENSE_ENCODER_ParameterUpdate,
    .currentSet            = RM_MOTOR_SENSE_ENCODER_CurrentSet,
    .speedSet              = RM_MOTOR_SENSE_ENCODER_SpeedSet,
    .flagPiCtrlSet         = RM_MOTOR_SENSE_ENCODER_FlagPiCtrlSet,
    .estimatedComponentGet = RM_MOTOR_SENSE_ENCODER_EstimatedComponentGet,
    .sensorDataSet         = RM_MOTOR_SENSE_ENCODER_SensorDataSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSE_ENCODER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Angle Encoder module. Implements @ref motor_angle_api_t::open.
 *
 * @retval FSP_SUCCESS              Angle Encoder module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_Open (motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * const p_cfg)  /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif

    p_instance_ctrl->p_cfg = p_cfg;
    motor_sense_encoder_extended_cfg_t const * p_extended_cfg =
        (motor_sense_encoder_extended_cfg_t const *) p_cfg->p_extend;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_extended_cfg);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    rm_motor_sense_encoder_init(&(p_instance_ctrl->st_encoder_parameter), &(p_extended_cfg->encoder_config));
    rm_motor_sense_encoder_highspeed_init(&(p_instance_ctrl->st_encoder_highspeed), p_extended_cfg);
    rm_motor_sense_encoder_input_reset(&(p_instance_ctrl->st_input));

    /* Set used instances */
    if (NULL != p_extended_cfg->p_enca_instance)
    {
        err = p_extended_cfg->p_enca_instance->p_api->open(p_extended_cfg->p_enca_instance->p_ctrl,
                                                           p_extended_cfg->p_enca_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            p_instance_ctrl->p_enca = p_extended_cfg->p_enca_instance;
        }
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->f_speed_rad      = 0.0F;
        p_instance_ctrl->f_mech_speed_rad = 0.0F;
        p_instance_ctrl->e_loop_mode      = p_extended_cfg->loop_mode;

        p_instance_ctrl->p_cfg        = p_cfg;
        p_instance_ctrl->u1_direction = MOTOR_SENSE_ENCODER_CW;

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_SENSE_ENCODER_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Encoder module. Implements @ref motor_angle_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_Close (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_encoder_extended_cfg_t const * p_extended_cfg =
        (motor_sense_encoder_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    rm_motor_sense_encoder_reset(&(p_instance_ctrl->st_encoder_parameter));
    rm_motor_sense_encoder_highspeed_reset(&(p_instance_ctrl->st_encoder_highspeed));
    rm_motor_sense_encoder_input_reset(&(p_instance_ctrl->st_input));

    /* Close used instances */
    if (NULL != p_extended_cfg->p_enca_instance)
    {
        err = p_instance_ctrl->p_enca->p_api->close(p_instance_ctrl->p_enca->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->f_speed_rad      = 0.0F;
        p_instance_ctrl->f_mech_speed_rad = 0.0F;

        p_instance_ctrl->open = MOTOR_SENSE_ENCODER_CLOSE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Encoder module. Implements @ref motor_angle_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_Reset (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_encoder_extended_cfg_t const * p_extended_cfg =
        (motor_sense_encoder_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    rm_motor_sense_encoder_reset(&(p_instance_ctrl->st_encoder_parameter));
    rm_motor_sense_encoder_highspeed_reset(&(p_instance_ctrl->st_encoder_highspeed));
    rm_motor_sense_encoder_input_reset(&(p_instance_ctrl->st_input));

    p_instance_ctrl->f_speed_rad      = 0.0F;
    p_instance_ctrl->f_mech_speed_rad = 0.0F;
    p_instance_ctrl->u1_direction     = MOTOR_SENSE_ENCODER_CW;

    /* Reset used instances */
    if (NULL != p_instance_ctrl->p_enca)
    {
        err = p_instance_ctrl->p_enca->p_api->stop(p_instance_ctrl->p_enca->p_ctrl);

        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_enca->p_api->close(p_instance_ctrl->p_enca->p_ctrl);
        }
    }

    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_enca_instance)
        {
            err = p_extended_cfg->p_enca_instance->p_api->open(p_extended_cfg->p_enca_instance->p_ctrl,
                                                               p_extended_cfg->p_enca_instance->p_cfg);

            if (FSP_SUCCESS == err)
            {
                p_instance_ctrl->p_enca = p_extended_cfg->p_enca_instance;
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Calculate internal parameters. Implements @ref motor_angle_api_t::internalCalculate
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_InternalCalculate (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl;
    float         f4_temp         = 0.0F;
    float         f4_temp_pos_err = 0.0F;
    enca_status_t enca_status;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_sense_encoder_extended_cfg_t const * p_extended_cfg =
        (motor_sense_encoder_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_instance_ctrl->p_enca)
    {
        /* Read ENCA status */
        p_instance_ctrl->p_enca->p_api->statusGet(p_instance_ctrl->p_enca->p_ctrl, &enca_status);

        /* Decide direction */
        p_instance_ctrl->u1_direction = (uint8_t) enca_status.direction; /* PRQA S 4424 # Advisory R-10.3 */

        /* Capture current timer value */
        p_instance_ctrl->st_encoder_parameter.u4_encoder_timer_capture = enca_status.counter;
    }

    if (MOTOR_SENSE_ENCODER_ANGLE_ADJUST_FINISH == p_instance_ctrl->st_encoder_parameter.u1_encoder_angle_adj_status)
    {
        /* Angle & speed calculation */
        /* Integrate encoder counter difference */
        rm_motor_sense_encoder_calculate_count_difference(p_instance_ctrl);

        /* At Speed Mode */
        if (MOTOR_SENSE_ENCODER_LOOP_SPEED == p_instance_ctrl->e_loop_mode)
        {
            /* Limit count value to counts of one rotation */
            if (p_instance_ctrl->st_encoder_highspeed.s4_encoder_highspeed_angle_count >=
                (int32_t) p_instance_ctrl->st_encoder_parameter.s2_encoder_cpr)
            {
                p_instance_ctrl->st_encoder_highspeed.s4_encoder_highspeed_angle_count -=
                    (int32_t) p_instance_ctrl->st_encoder_parameter.s2_encoder_cpr;
            }
            else if (p_instance_ctrl->st_encoder_highspeed.s4_encoder_highspeed_angle_count < 0)
            {
                p_instance_ctrl->st_encoder_highspeed.s4_encoder_highspeed_angle_count +=
                    (int32_t) p_instance_ctrl->st_encoder_parameter.s2_encoder_cpr;
            }
            else
            {
                /* Do Nothing */
            }
        }

        /* Calculate angle (mechanical) */
        f4_temp = MOTOR_SENSE_ENCODER_TWOPI *
                  (float) p_instance_ctrl->st_encoder_highspeed.s8_encoder_highspeed_angle_count_cont;
        p_instance_ctrl->st_encoder_highspeed.f4_encoder_highspeed_position_rad =
            f4_temp * p_instance_ctrl->st_encoder_parameter.f4_encoder_cpr_inverse;

        /* Speed calculation */
        f4_temp_pos_err += p_instance_ctrl->st_encoder_highspeed.f4_encoder_highspeed_position_rad -
                           p_instance_ctrl->st_encoder_highspeed.f4_encoder_highspeed_previous_rad;

        /* Limit the value */
        if (f4_temp_pos_err > MOTOR_SENSE_ENCODER_PI)
        {
            f4_temp_pos_err -= MOTOR_SENSE_ENCODER_TWOPI;
        }
        else if (f4_temp_pos_err < -MOTOR_SENSE_ENCODER_PI)
        {
            f4_temp_pos_err += MOTOR_SENSE_ENCODER_TWOPI;
        }
        else
        {
            /* Do Nothing */
        }

        rm_motor_sense_encoder_highspeed_calculate(p_instance_ctrl,
                                                   f4_temp_pos_err,
                                                   p_extended_cfg->f_current_ctrl_period);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Gets the current rotor's angle and rotation speed. Implements @ref motor_angle_api_t::angleSpeedGet
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_AngleSpeedGet (motor_angle_ctrl_t * const p_ctrl,
                                                float * const              p_angle,
                                                float * const              p_speed,
                                                float * const              p_phase_err)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl;
    float  f4_temp_speed = 0.0F;
    float  f4_angle_rad  = 0.0F;
    double d_temp        = 0.0;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_angle);
    FSP_ASSERT(NULL != p_speed);
    FSP_ASSERT(NULL != p_phase_err);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_encoder_extended_cfg_t const * p_extended_cfg =
        (motor_sense_encoder_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_SENSE_ENCODER_ANGLE_ADJUST_FINISH !=
        p_instance_ctrl->st_encoder_parameter.u1_encoder_angle_adj_status)
    {
        {
            if (MOTOR_SENSE_ENCODER_ANGLE_ADJUST_90_DEGREE ==
                p_instance_ctrl->st_encoder_parameter.u1_encoder_angle_adj_status)
            {
                /* Set alignment angle to Pi/2[rad] */
                f4_angle_rad = MOTOR_SENSE_ENCODER_TWOPI * MOTOR_SENSE_ENCODER_QUARTER;
            }
        }
    }
    else
    {
        if (MOTOR_SENSE_ENCODER_CTRL_INTERRUPT ==
            p_instance_ctrl->st_encoder_highspeed.u1_encoder_position_speed_calc_mode)
        {
            /* High speed sensing */
            /* Electrical Speed Radian */
            f4_temp_speed = p_instance_ctrl->st_encoder_highspeed.f4_encoder_highspeed_speed_rad *
                            (float) p_extended_cfg->st_motor_params.u2_mtr_pp;
            *p_speed = f4_temp_speed;
            p_instance_ctrl->f_speed_rad = f4_temp_speed;

            /* Mechanical Speed Radian */
            p_instance_ctrl->f_mech_speed_rad = p_instance_ctrl->st_encoder_highspeed.f4_encoder_highspeed_speed_rad;

            /* Position Radian */
            *p_phase_err = p_instance_ctrl->st_encoder_highspeed.f4_encoder_highspeed_position_rad;
        }

        /* Convert mechanical angle to electrical angle */
        d_temp       = (double) (*p_phase_err) * (double) p_extended_cfg->st_motor_params.u2_mtr_pp;
        f4_angle_rad = (float) fmod(d_temp, (double) MOTOR_SENSE_ENCODER_TWOPI);
    }

    if (f4_angle_rad < 0.0F)
    {
        f4_angle_rad += MOTOR_SENSE_ENCODER_TWOPI;
    }

    *p_angle = f4_angle_rad;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Angle Adjustment Process. Implements @ref motor_angle_api_t::angleAdjust
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_AngleAdjust (motor_angle_ctrl_t * const p_ctrl) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Encoder Cyclic Process (Call in cyclic timer). Implements @ref motor_angle_api_t::encoderCyclic
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense encoder software encoderCyclic is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_EncoderCyclic (motor_angle_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Perform cyclic process. Implements @ref motor_angle_api_t::cyclicProcess
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_CyclicProcess (motor_angle_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_sense_encoder_cyclic(p_instance_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Gets information of Encoder Angle Module. Implements @ref motor_angle_api_t::infoGet
 *
 * @retval FSP_SUCCESS              Successfully data calculated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_InfoGet (motor_angle_ctrl_t * const p_ctrl, motor_angle_encoder_info_t * const p_info)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */
    uint8_t temp_full = 0U;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_info->e_adjust_status = p_instance_ctrl->st_encoder_parameter.u1_encoder_angle_adj_status;

    if (p_instance_ctrl->st_encoder_parameter.u2_encoder_angle_adj_count >=
        p_instance_ctrl->st_encoder_parameter.u2_encoder_angle_adj_time)
    {
        temp_full = 1U;
    }

    p_info->u1_adjust_count_full = temp_full;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle&Speed calculation with an encoder. Implements @ref motor_angle_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data is update.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_ParameterUpdate (motor_angle_ctrl_t * const p_ctrl, motor_angle_cfg_t const * p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl = (motor_sense_encoder_instance_ctrl_t *) p_ctrl;

#if (MOTOR_SENSE_ENCODER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MOTOR_SENSE_ENCODER_ERROR_RETURN(MOTOR_SENSE_ENCODER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_sense_encoder_extended_cfg_t const * p_extended_cfg =
        (motor_sense_encoder_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->e_loop_mode = p_extended_cfg->loop_mode;
    rm_motor_sense_encoder_init(&(p_instance_ctrl->st_encoder_parameter), &(p_extended_cfg->encoder_config));
    rm_motor_sense_encoder_highspeed_init(&(p_instance_ctrl->st_encoder_highspeed), p_extended_cfg);

    p_instance_ctrl->p_cfg = p_cfg;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set d/q-axis Current Data & Voltage Reference. Implements @ref motor_angle_api_t::currentSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense encoder software currentSet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_CurrentSet (motor_angle_ctrl_t * const              p_ctrl,
                                             motor_angle_current_t * const           p_st_current,
                                             motor_angle_voltage_reference_t * const p_st_voltage)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_st_current);
    FSP_PARAMETER_NOT_USED(p_st_voltage);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Set Speed Information. Implements @ref motor_angle_api_t::speedSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense encoder software speedSet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_SpeedSet (motor_angle_ctrl_t * const p_ctrl,
                                           float const                speed_ctrl,
                                           float const                damp_speed)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(speed_ctrl);
    FSP_PARAMETER_NOT_USED(damp_speed);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Set the flag of PI Control runs. Implements @ref motor_angle_api_t::flagPiCtrlSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Motor sense encoder software flagPiCtrlSet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_FlagPiCtrlSet (motor_angle_ctrl_t * const p_ctrl, uint32_t const flag_pi)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(flag_pi);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Gets estimated d/q-axis component. Implements @ref motor_angle_api_t::estimatedComponentGet
 *
 * @retval FSP_ERR_UNSUPPORTED       Motor sense encoder software estimatedComponentGet is not supported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_EstimatedComponentGet (motor_angle_ctrl_t * const p_ctrl,
                                                        float * const              p_ed,
                                                        float * const              p_eq)
{
    /* This function isn't supported.  It is defined only to implement a required function of motor_angle_api_t.
     * Mark the input parameter as unused since this function isn't supported. */

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_ed);
    FSP_PARAMETER_NOT_USED(p_eq);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Set sensor data. Implements @ref motor_angle_api_t::sensorDataSet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSE_ENCODER_SensorDataSet (motor_angle_ctrl_t * const    p_ctrl,
                                                motor_angle_ad_data_t * const p_ad_data)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_ad_data);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSE_ENCODER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_cyclic
 * Description   : Cyclic process of Encoder (Call at timer interrupt)
 * Arguments     : p_instance - The pointer to encoder calculate instance structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_cyclic (motor_sense_encoder_instance_ctrl_t * const p_instance_ctrl)
{
/* Switch to highspeed sense mode */
    p_instance_ctrl->st_encoder_highspeed.u1_encoder_position_speed_calc_mode = MOTOR_SENSE_ENCODER_CTRL_INTERRUPT;

    /* Set the angle adjust status to finish */
    if (p_instance_ctrl->st_input.e_adjust_status == MOTOR_SENSE_ENCODER_ANGLE_ADJUST_FINISH)
    {
        /* Get the mech angle offset from hw_enhanced module */
        p_instance_ctrl->st_encoder_parameter.u2_enc_mech_offset =
            p_instance_ctrl->st_input.u2_enc_mech_offset;
        p_instance_ctrl->st_encoder_parameter.u2_encoder_angle_adj_count =
            p_instance_ctrl->st_encoder_parameter.u2_encoder_angle_adj_time;
        p_instance_ctrl->st_encoder_parameter.u1_encoder_angle_adj_status =
            MOTOR_SENSE_ENCODER_ANGLE_ADJUST_FINISH;
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_init
 * Description   : Initialize variables when encoder control init
 * Arguments     : p_encoder  - encoder structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_init (motor_sense_encoder_parameter_t    * p_encoder,
                                         motor_sense_encoder_config_t const * p_config)
{
    p_encoder->s2_encoder_cpr            = (int16_t) p_config->u2_cpr;
    p_encoder->f4_encoder_cpr_inverse    = 1.0F / (float) p_config->u2_cpr;
    p_encoder->u2_encoder_angle_adj_time = p_config->u2_angle_adjust_time;

    rm_motor_sense_encoder_reset(p_encoder);
}                                      /* End of function rm_motor_sense_encoder_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_reset
 * Description   : Reset variables when encoder control
 * Arguments     : p_encoder  - encoder structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_reset (motor_sense_encoder_parameter_t * p_encoder)
{
    p_encoder->u1_encoder_angle_adj_status = MOTOR_SENSE_ENCODER_ANGLE_ADJUST_90_DEGREE;
    p_encoder->u2_encoder_angle_adj_count  = 0U;
    p_encoder->u4_encoder_timer_capture    = 0U;
    p_encoder->u2_enc_mech_offset          = 0U;
}                                      /* End of function rm_motor_sense_encoder_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_highspeed_init
 * Description   : Initialize variables when motor control start
 * Arguments     : p_ehighspeed  - encoder highspeed structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_highspeed_init (motor_sense_encoder_highspeed_t          * p_ehighspeed,
                                                   motor_sense_encoder_extended_cfg_t const * p_extended_cfg)
{
    FSP_PARAMETER_NOT_USED(p_extended_cfg);
    rm_motor_sense_encoder_highspeed_reset(p_ehighspeed);
}                                      /* End of function rm_motor_sense_encoder_highspeed_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_input_reset
 * Description   : Reset input variables when start and reset motor
 * Arguments     : p_st_input  - encoder input structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_input_reset (motor_sense_encoder_input_t * p_st_input)
{
    p_st_input->e_adjust_status      = MOTOR_SENSE_ENCODER_ANGLE_ADJUST_90_DEGREE;
    p_st_input->u2_enc_mech_offset   = 0U;
    p_st_input->u1_adjust_count_full = 0U;
}                                      /* End of function rm_motor_sense_encoder_input_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_highspeed_reset
 * Description   : Reset variables when motor control start
 * Arguments     : p_ehighspeed  - encoder highspeed structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_highspeed_reset (motor_sense_encoder_highspeed_t * p_ehighspeed)
{
    p_ehighspeed->u1_encoder_position_speed_calc_mode   = MOTOR_SENSE_ENCODER_CTRL_INTERRUPT;
    p_ehighspeed->u2_encoder_highspeed_pre_phase_count  = 0;
    p_ehighspeed->s4_encoder_highspeed_angle_count      = 0;
    p_ehighspeed->s8_encoder_highspeed_angle_count_cont = 0;
    p_ehighspeed->f4_encoder_highspeed_position_rad     = 0.0F;
    p_ehighspeed->f4_encoder_highspeed_previous_rad     = 0.0F;
    p_ehighspeed->f4_encoder_highspeed_speed_rad        = 0.0F;
    p_ehighspeed->f4_encoder_highspeed_speed_pre_rad    = 0.0F;
}                                      /* End of function rm_motor_sense_encoder_highspeed_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_calculate_count_difference
 * Description   : Enncoder count difference calculation
 * Arguments     : p_ctrl  - encoder calculate structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_calculate_count_difference (motor_sense_encoder_instance_ctrl_t * const p_ctrl)
{
    motor_sense_encoder_highspeed_t * p_ehighspeed = &(p_ctrl->st_encoder_highspeed);
    uint16_t u2_temp;
    int16_t  s2_encd_delta_tcnt;
    int32_t  s2_temp_sum = (int32_t) p_ctrl->st_encoder_parameter.u4_encoder_timer_capture +
                           (int32_t) p_ctrl->st_encoder_parameter.u2_enc_mech_offset;
    int16_t encd_cpr = p_ctrl->st_encoder_parameter.s2_encoder_cpr;

    if (s2_temp_sum >= (int32_t) encd_cpr)
    {
        s2_temp_sum -= (int32_t) encd_cpr;
    }

    u2_temp = (uint16_t) s2_temp_sum;

    s2_encd_delta_tcnt = (int16_t) (-(int32_t) p_ehighspeed->u2_encoder_highspeed_pre_phase_count + (int32_t) u2_temp);
    p_ehighspeed->s4_encoder_highspeed_angle_count += (int32_t) s2_encd_delta_tcnt;

    if (s2_encd_delta_tcnt >= (int16_t) (encd_cpr / 2))
    {
        s2_encd_delta_tcnt = (int16_t) (s2_encd_delta_tcnt - encd_cpr);
    }
    else if (s2_encd_delta_tcnt < (int16_t) -(encd_cpr / 2))
    {
        s2_encd_delta_tcnt = (int16_t) (s2_encd_delta_tcnt + encd_cpr);
    }
    else
    {
        /* Do nothing */
    }

    p_ehighspeed->s8_encoder_highspeed_angle_count_cont += (int64_t) s2_encd_delta_tcnt;
    p_ehighspeed->u2_encoder_highspeed_pre_phase_count   = u2_temp;
}                                      /* End of function rm_motor_sense_encoder_calculate_count_difference */

/***********************************************************************************************************************
 * Function Name : rm_motor_sense_encoder_highspeed_calculate
 * Description   : Calculate speed
 * Arguments     : st_ehighspeed   - encoder highspeed structure (pointer)
 *                 f4_position_err - position error [rad]
 *                 f4_ctrl_period  - control period
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sense_encoder_highspeed_calculate (motor_sense_encoder_instance_ctrl_t * const p_ctrl,
                                                        float                                       f4_position_err,
                                                        float                                       f4_ctrl_period)
{
    float f4_temp_speed_rad;
    motor_sense_encoder_highspeed_t          * p_ehighspeed = &(p_ctrl->st_encoder_highspeed);
    motor_sense_encoder_extended_cfg_t const * p_extend     =
        (motor_sense_encoder_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    f4_temp_speed_rad = f4_position_err / f4_ctrl_period;
    p_ehighspeed->f4_encoder_highspeed_previous_rad = p_ehighspeed->f4_encoder_highspeed_position_rad;
    p_ehighspeed->f4_encoder_highspeed_speed_rad    = p_ehighspeed->f4_encoder_highspeed_speed_pre_rad +
                                                      (p_extend->encoder_config.f_highspeed_lpf_parameter *
                                                       (f4_temp_speed_rad -
                                                        p_ehighspeed->f4_encoder_highspeed_speed_pre_rad));
    p_ehighspeed->f4_encoder_highspeed_speed_pre_rad = p_ehighspeed->f4_encoder_highspeed_speed_rad;
}                                      /* End of function rm_motor_sense_encoder_highspeed_calculate */
