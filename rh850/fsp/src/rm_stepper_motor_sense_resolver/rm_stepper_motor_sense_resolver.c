/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_stepper_motor_sense_resolver.h" /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "SMSR" in ASCII, used to determine if unit is open. */
#define  STEPPER_MOTOR_SENSE_RESOLVER_OPEN    (0x534D5352U)

#ifndef STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN
 #define STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#define STEPPER_MOTOR_SENSE_RESOLVER_CW          (0U)
#define STEPPER_MOTOR_SENSE_RESOLVER_CCW         (1U)
#define STEPPER_MOTOR_SENSE_RESOLVER_FLG_CLR     (0U) /* For flag clear */
#define STEPPER_MOTOR_SENSE_RESOLVER_FLG_SET     (1U) /* For flag set */

#define STEPPER_MOTOR_SENSE_RESOLVER_PI          (3.14159265358979F)
#define STEPPER_MOTOR_SENSE_RESOLVER_TWOPI       (STEPPER_MOTOR_SENSE_RESOLVER_PI * 2.0F)
#define STEPPER_MOTOR_SENSE_RESOLVER_TWOPI_60    (STEPPER_MOTOR_SENSE_RESOLVER_TWOPI / 60.0F)

/* Lower boundary to avoid noise in angle feedback ~ 0.5 Angle resolution [rad] */
#define STEPPER_MOTOR_SENSE_RESOLVER_ANGLE_RAD_RESOLUTION(x)    (STEPPER_MOTOR_SENSE_RESOLVER_PI / (float) (x)) /* PRQA S 5209, 3472 # Advisory D-4.6, Advisory D-4.9 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_stepper_motor_sense_resolver_reset_param(
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl);
static float rm_stepper_motor_sense_resolver_wrap_0_2pi(float f_angle_rad); /* PRQA S 5209 EOF # Advisory D-4.6 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const stepper_motor_angle_api_t g_stepper_motor_angle_on_stepper_motor_sense_resolver = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                = RM_STEPPER_MOTOR_SENSE_RESOLVER_Open,                        /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close               = RM_STEPPER_MOTOR_SENSE_RESOLVER_Close,
    .reset               = RM_STEPPER_MOTOR_SENSE_RESOLVER_Reset,
    .internalCalculate   = RM_STEPPER_MOTOR_SENSE_RESOLVER_InternalCalculate,
    .angleSpeedGet       = RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleSpeedGet,
    .cyclicProcess       = RM_STEPPER_MOTOR_SENSE_RESOLVER_CyclicProcess,
    .infoGet             = RM_STEPPER_MOTOR_SENSE_RESOLVER_InfoGet,
    .parameterUpdate     = RM_STEPPER_MOTOR_SENSE_RESOLVER_ParameterUpdate,
    .resetFilter         = RM_STEPPER_MOTOR_SENSE_RESOLVER_ResetFilter,
    .angleOffsetStateSet = RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleOffsetStateSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_SENSE_RESOLVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open and configure the Angle Resolver module. Implements ref stepper_motor_angle_api_t::open.
 *
 * @retval FSP_SUCCESS              Angle Resolver module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_Open (stepper_motor_angle_ctrl_t * const      p_ctrl, /* PRQA S 1505 EOF # Advisory R-8.7 */
                                                stepper_motor_angle_cfg_t const * const p_cfg)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_sense_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */
    stepper_motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_sense_resolver_extended_cfg_t const *) p_cfg->p_extend;

#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_extended_cfg->p_rdc_instance);
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN != p_instance_ctrl->open,
                                              FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    /* Set used instances */
    if (NULL != p_extended_cfg->p_rdc_instance)
    {
        err = p_extended_cfg->p_rdc_instance->p_api->open(p_extended_cfg->p_rdc_instance->p_ctrl,
                                                          p_extended_cfg->p_rdc_instance->p_cfg);
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->p_rdc_instance = p_extended_cfg->p_rdc_instance;

        rm_stepper_motor_sense_resolver_reset_param(p_instance_ctrl);

        p_instance_ctrl->p_cfg        = p_cfg;
        p_instance_ctrl->u1_direction = STEPPER_MOTOR_SENSE_RESOLVER_CW;

        /* Start RDC */
        if (NULL != p_instance_ctrl->p_rdc_instance)
        {
            err = p_instance_ctrl->p_rdc_instance->p_api->start(p_instance_ctrl->p_rdc_instance->p_ctrl,
                                                                p_instance_ctrl->p_rdc_instance->p_cfg);
        }
    }

    if (FSP_SUCCESS == err)
    {
        /* Mark driver as open */
        p_instance_ctrl->open = STEPPER_MOTOR_SENSE_RESOLVER_OPEN;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_Open */

/*******************************************************************************************************************//**
 * @brief Disable specified Angle Resolver module. Implements ref stepper_motor_angle_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_Close (stepper_motor_angle_ctrl_t * const p_ctrl)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_sense_resolver_instance_ctrl_t *) p_ctrl;

#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif
    stepper_motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_sense_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Close used instances */
    if (NULL != p_extended_cfg->p_rdc_instance)
    {
        err = p_instance_ctrl->p_rdc_instance->p_api->close(p_instance_ctrl->p_rdc_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        rm_stepper_motor_sense_resolver_reset_param(p_instance_ctrl);

        /* Mark module as close */
        p_instance_ctrl->open = 0U;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_Close */

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Resolver module. Implements ref stepper_motor_angle_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_Reset (stepper_motor_angle_ctrl_t * const p_ctrl)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
#endif

    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_sense_resolver_instance_ctrl_t *) p_ctrl;

#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    rm_stepper_motor_sense_resolver_reset_param(p_instance_ctrl);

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
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_Reset */

/*******************************************************************************************************************//**
 * @brief Calculate internal parameters of angle process. Implements ref stepper_motor_angle_api_t::internalCalculate
 * @retval FSP_SUCCESS              Successfully calculated data.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_InternalCalculate (stepper_motor_angle_ctrl_t * const p_ctrl)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
#endif

    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_sense_resolver_instance_ctrl_t *) p_ctrl;

#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
#endif
    stepper_motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_sense_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    rdc_result_data_t rdc_result;

    float    f4_mechanical_offset = p_instance_ctrl->st_resolver_parameter.f4_resolver_angle_offset;
    uint16_t u2_pole_pairs        = p_extended_cfg->st_motor_params.u2_mtr_pp;
    uint32_t u4_shift_amount      = (uint32_t) p_instance_ctrl->p_rdc_instance->p_cfg->resolution;
    uint32_t u4_resolution        = ((uint32_t) 1U) << u4_shift_amount;

    /* Read raw angle and speed value from RDC */
    if (NULL != p_instance_ctrl->p_rdc_instance)
    {
        err = p_instance_ctrl->p_rdc_instance->p_api->posSpdCalc(p_instance_ctrl->p_rdc_instance->p_ctrl,
                                                                 p_instance_ctrl->p_rdc_instance->p_cfg,
                                                                 &rdc_result);
    }

    if (STEPPER_MOTOR_SENSE_RESOLVER_PLL_FILTER_ENABLE == p_extended_cfg->pll_filter_enable)
    {
        /* Use PLL Filter for speed and position data */

        float f4_kp_pll          = p_extended_cfg->st_pll_filter_params.f_kp;
        float f4_ki_pll          = p_extended_cfg->st_pll_filter_params.f_ki;
        float f4_filter_fre      = p_extended_cfg->st_pll_filter_params.f_filter_fre;
        float f4_speed_threshold = p_extended_cfg->st_pll_filter_params.f_speed_threshold;

        float f_pos_error = 0.0F;

        /* Read and wrap raw mechanical angle */
        p_instance_ctrl->f_raw_mech_angle_rad =
            rm_stepper_motor_sense_resolver_wrap_0_2pi(((float) rdc_result.angle_conversion / (float) u4_resolution) *
                                                       STEPPER_MOTOR_SENSE_RESOLVER_TWOPI + f4_mechanical_offset); /* PRQA S 3395 EOF # Advisory R-12.1 */

        /* Initialize filter state on first cycle (also runs after every ResetFilter call) */
        if (STEPPER_MOTOR_SENSE_RESOLVER_FLG_SET == p_instance_ctrl->u1_first_time_sense)
        {
            p_instance_ctrl->f_filtered_mech_angle_rad          = p_instance_ctrl->f_raw_mech_angle_rad;
            p_instance_ctrl->f_filtered_absolute_mech_angle_rad = p_instance_ctrl->f_raw_mech_angle_rad;
            p_instance_ctrl->u1_first_time_sense                = STEPPER_MOTOR_SENSE_RESOLVER_FLG_CLR;
        }

        /* Snapshot wrapped angle BEFORE PLL update */
        float f4_filtered_mech_angle_prev = p_instance_ctrl->f_filtered_mech_angle_rad;

        /* Read raw velocity */
        p_instance_ctrl->f_raw_mech_speed_rad = rdc_result.velocity * STEPPER_MOTOR_SENSE_RESOLVER_TWOPI_60;

        /* PLL angle error, wrapped to (-pi, pi] */
        f_pos_error = p_instance_ctrl->f_raw_mech_angle_rad - p_instance_ctrl->f_filtered_mech_angle_rad;

        if (f_pos_error > STEPPER_MOTOR_SENSE_RESOLVER_PI)
        {
            f_pos_error -= STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
        }
        else if (f_pos_error < -STEPPER_MOTOR_SENSE_RESOLVER_PI)
        {
            f_pos_error += STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
        }
        else
        {
            /* Do nothing */
        }

        /* PLL integrator + proportional update */
        p_instance_ctrl->f_filtered_mech_speed_rad += f4_filter_fre * f4_ki_pll * f_pos_error;
        p_instance_ctrl->f_filtered_mech_angle_rad += f4_filter_fre *
                                                      (p_instance_ctrl->f_filtered_mech_speed_rad +
                                                       f4_kp_pll * f_pos_error);

        /* Mechanical speed limit */
        if (p_instance_ctrl->f_filtered_mech_speed_rad > f4_speed_threshold)
        {
            p_instance_ctrl->f_filtered_mech_speed_rad = f4_speed_threshold;
        }
        else if (p_instance_ctrl->f_filtered_mech_speed_rad < -f4_speed_threshold)
        {
            p_instance_ctrl->f_filtered_mech_speed_rad = -f4_speed_threshold;
        }
        else
        {
            /* Do nothing */
        }

        /*
         * Wrap filtered mechanical angle back to [0, 2pi).
         * Required for PLL numerical stability (keeps internal state bounded).
         */
        if (p_instance_ctrl->f_filtered_mech_angle_rad > STEPPER_MOTOR_SENSE_RESOLVER_TWOPI)
        {
            p_instance_ctrl->f_filtered_mech_angle_rad -= STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
        }
        else if (p_instance_ctrl->f_filtered_mech_angle_rad < 0.0F)
        {
            p_instance_ctrl->f_filtered_mech_angle_rad += STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
        }
        else
        {
            /* Do nothing */
        }

        /* Electrical angle and speed */
        p_instance_ctrl->f_filtered_elec_angle_rad =
            rm_stepper_motor_sense_resolver_wrap_0_2pi(
                p_instance_ctrl->f_filtered_mech_angle_rad * (float) u2_pole_pairs);

        p_instance_ctrl->f_filtered_elec_speed_rad = p_instance_ctrl->f_filtered_mech_speed_rad *
                                                     (float) u2_pole_pairs;

        /* Absolute mechanical angle */
        if (STEPPER_MOTOR_SENSE_RESOLVER_LOOP_POSITION == p_extended_cfg->loop_mode)
        {
            if (STEPPER_MOTOR_ANGLE_ANGLE_ADJ_FIN != p_instance_ctrl->st_resolver_parameter.u1_angle_adj_state)
            {
                /* Calibration not done yet */
                if (p_instance_ctrl->f_filtered_mech_angle_rad > STEPPER_MOTOR_SENSE_RESOLVER_PI)
                {
                    p_instance_ctrl->f_filtered_absolute_mech_angle_rad =
                        p_instance_ctrl->f_filtered_mech_angle_rad - STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
                }
                else
                {
                    p_instance_ctrl->f_filtered_absolute_mech_angle_rad =
                        p_instance_ctrl->f_filtered_mech_angle_rad;
                }
            }
            else
            {
                /* Calibration done */
                float f4_delta = p_instance_ctrl->f_filtered_mech_angle_rad - f4_filtered_mech_angle_prev;

                if (f4_delta > STEPPER_MOTOR_SENSE_RESOLVER_PI)
                {
                    f4_delta -= STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
                }
                else if (f4_delta < -STEPPER_MOTOR_SENSE_RESOLVER_PI)
                {
                    f4_delta += STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
                }
                else
                {
                    /* Do nothing */
                }

                p_instance_ctrl->f_filtered_absolute_mech_angle_rad += f4_delta;
            }
        }
        else
        {
            /* Speed mode: absolute angle is not meaningful, return wrapped value */
            p_instance_ctrl->f_filtered_absolute_mech_angle_rad = p_instance_ctrl->f_filtered_mech_angle_rad;
        }

        /* Direction */
        if (p_instance_ctrl->f_filtered_mech_speed_rad >= 0.0F)
        {
            p_instance_ctrl->u1_direction = STEPPER_MOTOR_SENSE_RESOLVER_CW;
        }
        else
        {
            p_instance_ctrl->u1_direction = STEPPER_MOTOR_SENSE_RESOLVER_CCW;
        }
    }
    else
    {
        /* Use original data read from resolver */
        float  f4_mech_speed         = 0.0F;
        float  f4_elec_speed         = 0.0F;
        float  f4_mech_angle         = 0.0F;
        float  f4_elec_angle         = 0.0F;
        float  f4_temp_angle         = 0.0F;
        double d_temp                = 0.0;
        float  f_mech_angle_corr_rad = 0.0F;
        float  delta_angle_rad       = 0.0F;

        /* Mechanical speed (rad/s) */  /* PRQA S 2053 EOF # Advisory D-4.4 */
        f4_mech_speed = rdc_result.velocity * STEPPER_MOTOR_SENSE_RESOLVER_TWOPI_60;

        /* Electrical speed (rad/s) */
        f4_elec_speed = f4_mech_speed * (float) u2_pole_pairs;

        /* Mechanical angle (rad) */
        f4_mech_angle = ((float) rdc_result.angle_conversion / (float) u4_resolution) *
                        STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;

        if (STEPPER_MOTOR_ANGLE_ANGLE_ADJ_FIN != p_instance_ctrl->st_resolver_parameter.u1_angle_adj_state)
        {
            /* Wrap mechanical angle with offset */
            f4_mech_angle = rm_stepper_motor_sense_resolver_wrap_0_2pi(f4_mech_angle + f4_mechanical_offset);
            f4_temp_angle = f4_mech_angle * (float) u2_pole_pairs;
            d_temp        = (double) f4_temp_angle;
            f4_elec_angle = (float) (fmod(d_temp, (double) STEPPER_MOTOR_SENSE_RESOLVER_TWOPI));
            f4_elec_angle = rm_stepper_motor_sense_resolver_wrap_0_2pi(f4_elec_angle);

            /* Speed must be zero while adjusting angle */
            p_instance_ctrl->f_raw_mech_speed_rad     = 0.0F;
            p_instance_ctrl->f_raw_elec_speed_rad     = 0.0F;
            p_instance_ctrl->f_raw_mech_angle_rad     = f4_mech_angle;
            p_instance_ctrl->f_raw_mech_angle_rad_old = f4_mech_angle;

            if (f4_mech_angle > STEPPER_MOTOR_SENSE_RESOLVER_PI)
            {
                p_instance_ctrl->f_raw_absolute_mech_angle_rad =
                    f4_mech_angle - STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
            }
            else
            {
                p_instance_ctrl->f_raw_absolute_mech_angle_rad = f4_mech_angle;
            }
        }
        else
        {
            /* Calibration done: normal operation */
            p_instance_ctrl->f_raw_mech_speed_rad = f4_mech_speed;
            p_instance_ctrl->f_raw_elec_speed_rad = f4_elec_speed;

            /* Feedback angle with offset */
            f_mech_angle_corr_rad = rm_stepper_motor_sense_resolver_wrap_0_2pi(f4_mech_angle + f4_mechanical_offset);

            /* Electrical angle in rad */
            p_instance_ctrl->f_raw_elec_angle_rad =
                rm_stepper_motor_sense_resolver_wrap_0_2pi(f_mech_angle_corr_rad * (float) u2_pole_pairs);

            /* Delta-accumulation for absolute mechanical angle */
            p_instance_ctrl->f_raw_mech_angle_rad_old = p_instance_ctrl->f_raw_mech_angle_rad;
            p_instance_ctrl->f_raw_mech_angle_rad     = f_mech_angle_corr_rad;
            delta_angle_rad = p_instance_ctrl->f_raw_mech_angle_rad - p_instance_ctrl->f_raw_mech_angle_rad_old;

            if (delta_angle_rad > STEPPER_MOTOR_SENSE_RESOLVER_PI)
            {
                delta_angle_rad -= STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
            }
            else if (delta_angle_rad < -STEPPER_MOTOR_SENSE_RESOLVER_PI)
            {
                delta_angle_rad += STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
            }
            else
            {
                /* Do nothing */
            }

            if (fabsf(delta_angle_rad) < STEPPER_MOTOR_SENSE_RESOLVER_ANGLE_RAD_RESOLUTION(u4_resolution)) /* PRQA S 3469 # Advisory D-4.9 */
            {
                delta_angle_rad = 0.0F;
            }

            if (STEPPER_MOTOR_SENSE_RESOLVER_LOOP_POSITION == p_extended_cfg->loop_mode)
            {
                p_instance_ctrl->f_raw_absolute_mech_angle_rad += delta_angle_rad;
            }
            else
            {
                /* Speed mode: always return wrapped mechanical angle */
                p_instance_ctrl->f_raw_absolute_mech_angle_rad = p_instance_ctrl->f_raw_mech_angle_rad;
            }

            /* Direction */
            if (p_instance_ctrl->f_raw_mech_speed_rad >= 0.0F)
            {
                p_instance_ctrl->u1_direction = STEPPER_MOTOR_SENSE_RESOLVER_CW;
            }
            else
            {
                p_instance_ctrl->u1_direction = STEPPER_MOTOR_SENSE_RESOLVER_CCW;
            }
        }
    }

    return err;
}                                                                                                   /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_InternalCalculate */

/*******************************************************************************************************************//**
 * @brief Get the current rotor's angle and rotation speed. Implements ref stepper_motor_angle_api_t::angleSpeedGet
 *
 * @retval FSP_SUCCESS              Successfully get calculated data.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleSpeedGet (stepper_motor_angle_ctrl_t * const p_ctrl, /* PRQA S 3673 EOF # Advisory R-8.13 */
                                                         float * const                      p_angle,
                                                         float * const                      p_speed,
                                                         float * const                      p_phase_err)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_angle);
    FSP_ASSERT(NULL != p_speed);
    FSP_ASSERT(NULL != p_phase_err);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl = /* PRQA S 3678 EOF # Advisory R-8.13 */
                                                                           (stepper_motor_sense_resolver_instance_ctrl_t
                                                                            *) p_ctrl;

#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif
    stepper_motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_sense_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (STEPPER_MOTOR_SENSE_RESOLVER_PLL_FILTER_ENABLE == p_extended_cfg->pll_filter_enable)
    {
        /* During angle adjust, keep speed = 0 */
        if (STEPPER_MOTOR_ANGLE_ANGLE_ADJ_FIN !=
            p_instance_ctrl->st_resolver_parameter.u1_angle_adj_state)
        {
            /* Electrical speed (rad/s) */
            *p_speed = 0.0F;

            /* Mechanical angle (rad) */
            *p_phase_err = p_instance_ctrl->f_filtered_mech_angle_rad;

            /* Electrical angle (rad) */
            *p_angle = p_instance_ctrl->f_filtered_elec_angle_rad;
        }
        else
        {
            /* Electrical speed (rad/s) */
            *p_speed = p_instance_ctrl->f_filtered_elec_speed_rad;

            /* Absolute mechanical angle (rad) */
            *p_phase_err = p_instance_ctrl->f_filtered_absolute_mech_angle_rad;

            /* Electrical angle (rad) */
            *p_angle = p_instance_ctrl->f_filtered_elec_angle_rad;
        }
    }
    else
    {
        /* During angle adjust, keep speed = 0 */
        if (STEPPER_MOTOR_ANGLE_ANGLE_ADJ_FIN !=
            p_instance_ctrl->st_resolver_parameter.u1_angle_adj_state)
        {
            /* Electrical speed (rad/s) */
            *p_speed = 0.0F;

            /* Mechanical angle (rad) */
            *p_phase_err = p_instance_ctrl->f_raw_mech_angle_rad;

            /* Electrical angle (rad) */
            *p_angle = p_instance_ctrl->f_raw_elec_angle_rad;
        }
        else
        {
            /* Electrical speed (rad/s) */
            *p_speed = p_instance_ctrl->f_raw_elec_speed_rad;

            /* Absolute mechanical angle (rad) */
            *p_phase_err = p_instance_ctrl->f_raw_absolute_mech_angle_rad;

            /* Electrical angle (rad) */
            *p_angle = p_instance_ctrl->f_raw_elec_angle_rad;
        }
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleSpeedGet */

/*******************************************************************************************************************//**
 * @brief Perform cyclic process. Implements ref stepper_motor_angle_api_t::cyclicProcess
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_CyclicProcess (stepper_motor_angle_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_CyclicProcess */

/*******************************************************************************************************************//**
 * @brief Get information of the Resolver Angle Module. Implements ref stepper_motor_angle_api_t::infoGet
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_InfoGet (stepper_motor_angle_ctrl_t * const p_ctrl,
                                                   stepper_motor_angle_info_t * const p_info)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_InfoGet */

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle and Speed calculation. Implements ref stepper_motor_angle_api_t::parameterUpdate
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_ParameterUpdate (stepper_motor_angle_ctrl_t * const p_ctrl,
                                                           stepper_motor_angle_cfg_t const  * p_cfg)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_cfg);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_ParameterUpdate */

/*******************************************************************************************************************//**
 * @brief Reset Angle and Speed calculation filter parameters. Implements ref stepper_motor_angle_api_t::resetFilter
 *
 * @retval FSP_SUCCESS              Successfully clean specific data.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_ResetFilter (stepper_motor_angle_ctrl_t * const p_ctrl)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
#endif
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_sense_resolver_instance_ctrl_t *) p_ctrl;
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
#endif
    stepper_motor_sense_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_sense_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (STEPPER_MOTOR_SENSE_RESOLVER_PLL_FILTER_ENABLE == p_extended_cfg->pll_filter_enable)
    {
        /* Reset specific filter's parameters */
        p_instance_ctrl->f_raw_mech_angle_rad               = 0.0F;
        p_instance_ctrl->f_raw_mech_angle_rad_old           = 0.0F;
        p_instance_ctrl->f_filtered_mech_angle_rad          = 0.0F;
        p_instance_ctrl->f_filtered_elec_angle_rad          = 0.0F;
        p_instance_ctrl->f_filtered_absolute_mech_angle_rad = 0.0F;
        p_instance_ctrl->f_filtered_mech_speed_rad          = 0.0F;
        p_instance_ctrl->f_filtered_elec_speed_rad          = 0.0F;
        p_instance_ctrl->u1_first_time_sense                = 1U;
    }
    else
    {
        /* Reset normal raw parameters */
        p_instance_ctrl->f_raw_mech_angle_rad          = 0.0F;
        p_instance_ctrl->f_raw_mech_angle_rad_old      = 0.0F;
        p_instance_ctrl->f_raw_elec_angle_rad          = 0.0F;
        p_instance_ctrl->f_raw_mech_speed_rad          = 0.0F;
        p_instance_ctrl->f_raw_elec_speed_rad          = 0.0F;
        p_instance_ctrl->f_raw_absolute_mech_angle_rad = 0.0F;
    }

    return FSP_SUCCESS;
}                                      /* End of function RM_STEPPER_MOTOR_SENSE_RESOLVER_ResetFilter */

/*******************************************************************************************************************//**
 * @brief Set Angle Offset and Angle Offset Calibration State in the Stepper Motor Angle. Implements ref stepper_motor_angle_api_t::angleOffsetStateSet
 *
 * @retval FSP_SUCCESS              Successfully clean specific data.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SENSE_RESOLVER_AngleOffsetStateSet (stepper_motor_angle_ctrl_t * const p_ctrl,
                                                               float                              angle_offset,
                                                               uint8_t                            state)
{
#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_sense_resolver_instance_ctrl_t *) p_ctrl;

#if (STEPPER_MOTOR_SENSE_RESOLVER_CFG_PARAM_CHECKING_ENABLE)
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN((state <= (uint8_t) STEPPER_MOTOR_ANGLE_ANGLE_ADJ_FIN),
                                              FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_SENSE_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_SENSE_RESOLVER_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->st_resolver_parameter.u1_angle_adj_state = (stepper_motor_angle_angle_adj_state_t) state; /* PRQA S 4342 # Advisory R-10.5 */
    p_instance_ctrl->st_resolver_parameter.
    f4_resolver_angle_offset = angle_offset;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_SENSE_RESOLVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_sense_resolver_wrap_0_2pi
 * Description  : Wrap angle in 0..2pi
 * Arguments    : f_angle_rad - motor angle [rad]
 * Return Value : f_angle_rad - motor angle [rad]
 **********************************************************************************************************************/

static float rm_stepper_motor_sense_resolver_wrap_0_2pi (float f_angle_rad)
{
    float f4_angle_out = fmodf(f_angle_rad, STEPPER_MOTOR_SENSE_RESOLVER_TWOPI);
    if (f4_angle_out < 0.0F)
    {
        f4_angle_out += STEPPER_MOTOR_SENSE_RESOLVER_TWOPI;
    }

    return f4_angle_out;
}                                      /* End of function rm_stepper_motor_sense_resolver_wrap_0_2pi */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_sense_resolver_reset_param
 * Description   : Reset all runtime parameters in instance
 * Arguments     : p_instance - The pointer to resolver calculate instance structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_sense_resolver_reset_param (
    stepper_motor_sense_resolver_instance_ctrl_t * const p_instance_ctrl)
{
    /* Reset instance data */
    p_instance_ctrl->u1_direction = STEPPER_MOTOR_SENSE_RESOLVER_CW;

    p_instance_ctrl->f_raw_mech_angle_rad          = 0.0F;
    p_instance_ctrl->f_raw_mech_angle_rad_old      = 0.0F;
    p_instance_ctrl->f_raw_elec_speed_rad          = 0.0F;
    p_instance_ctrl->f_raw_elec_angle_rad          = 0.0F;
    p_instance_ctrl->f_raw_absolute_mech_angle_rad = 0.0F;
    p_instance_ctrl->f_raw_mech_speed_rad          = 0.0F;

    p_instance_ctrl->f_filtered_mech_angle_rad          = 0.0F;
    p_instance_ctrl->f_filtered_elec_angle_rad          = 0.0F;
    p_instance_ctrl->f_filtered_absolute_mech_angle_rad = 0.0F;
    p_instance_ctrl->f_filtered_elec_speed_rad          = 0.0F;
    p_instance_ctrl->f_filtered_mech_speed_rad          = 0.0F;
    p_instance_ctrl->u1_first_time_sense                = STEPPER_MOTOR_SENSE_RESOLVER_FLG_SET;

    p_instance_ctrl->st_resolver_parameter.u1_angle_adj_state       = STEPPER_MOTOR_ANGLE_ANGLE_ADJ_90DEG;
    p_instance_ctrl->st_resolver_parameter.f4_resolver_angle_offset = 0.0F;
}                                      /* End of function rm_stepper_motor_sense_resolver_reset_param */
