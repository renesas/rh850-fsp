/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include <stdint.h>
#include "rm_motor_180_control_sensorless.h"                              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_180_CONTROL_SENSORLESS_OPEN               (0x31383053U) /* "180S" in ASCII */
#define     MOTOR_180_CONTROL_SENSORLESS_CLOSE              (0U)

#define     MOTOR_180_CONTROL_SENSORLESS_TWOPI              (3.14159265358979F * 2.0F)

/* To translate (rpm) => (rad/s) */
#define     MOTOR_180_CONTROL_SENSORLESS_TWOPI_DIV_60       (MOTOR_180_CONTROL_SENSORLESS_TWOPI / 60.0F)

/* Forced electrical angle for draw-in positions */
#define     MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_ANGLE_1    (0.0F)                                      /* 0 rad  */
#define     MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_ANGLE_2    (MOTOR_180_CONTROL_SENSORLESS_TWOPI / 6.0F) /* pi/3 rad */

#define     MOTOR_180_CONTROL_SENSORLESS_SQRT3_DIV2         (0.86602540378443865F)                      /* sqrt(3)/2 */
#define     MOTOR_180_CONTROL_SENSORLESS_SQRT3              (1.7320508F)                                /* sqrt(3)   */

#define     MOTOR_180_CONTROL_SENSORLESS_FLOAT_EPSILON      (1.0e-6F)

/* Speed [rad/s] threshold treated as stopped */
#define MOTOR_180_SENSORLESS_MIN_SPEED_RAD                  (1.0F)

/* Default phase-error divergence threshold [rad] if f4_phase_err_limit is not configured */
#define MOTOR_180_SENSORLESS_PHASE_ERR_LIMIT_DEF            (0.78539816F) /* pi/4 */

#ifndef MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN

 #define    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

void rm_motor_180_control_sensorless_speed_cyclic(timer_callback_args_t * p_args); /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
void rm_motor_180_control_sensorless_driver_callback(motor_180_driver_callback_args_t * p_args);

static void rm_motor_180_control_sensorless_ctrl_reset(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_start_openloop(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_speed_calc(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_wait_motorstop(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_sine_modulation(motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                            motor_180_driver_instance_t const            * p_driver);

static void rm_motor_180_control_sensorless_speed_ref_set(motor_180_control_sensorless_instance_ctrl_t * const p_ctrl);
static void rm_motor_180_control_sensorless_voltage_ref_set(
    motor_180_control_sensorless_instance_ctrl_t * const p_ctrl);
static void rm_motor_180_control_sensorless_check_timeout_error(motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                                uint32_t                                       u4_timeout_limit);
static float rm_motor_180_control_sensorless_limitf(float f4_value, float f4_max, float f4_min); /* PRQA S 5209 EOF # Advisory D-4.6 */
static float rm_motor_180_control_sensorless_limitf_h(float f4_value, float f4_max);
static float rm_motor_180_control_sensorless_limitf_l(float f4_value, float f4_min);
static float rm_motor_180_control_sensorless_limitf_abs(float f4_value, float f4_limit_value);
static float rm_motor_180_control_sensorless_pi_ctrl(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);

/* Internal sinusoidal sensorless (BEMF observer + PLL) function prototypes */
static void rm_motor_180_control_sensorless_obs_gain_calc(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_current_to_dq(motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                          float                                          f4_iu,
                                                          float                                          f4_iw);
static void rm_motor_180_control_sensorless_bemf_observer(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_angle_speed_update(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_sensorless_angle_integrate(motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                            float                                          f4_speed_rad);
static void rm_motor_180_control_sensorless_diverge_detect(motor_180_control_sensorless_instance_ctrl_t * p_ctrl);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_180_control_api_t g_motor_180_control_on_motor_180_control_sensorless = /* PRQA S 1514 # Advisory R-8.7 & Advisory R-8.9 */
{
    .open                = &RM_MOTOR_180_CONTROL_SENSORLESS_Open,
    .close               = &RM_MOTOR_180_CONTROL_SENSORLESS_Close,
    .run                 = &RM_MOTOR_180_CONTROL_SENSORLESS_Run,
    .stop                = &RM_MOTOR_180_CONTROL_SENSORLESS_Stop,
    .reset               = &RM_MOTOR_180_CONTROL_SENSORLESS_Reset,
    .speedSet            = &RM_MOTOR_180_CONTROL_SENSORLESS_SpeedSet,
    .speedGet            = &RM_MOTOR_180_CONTROL_SENSORLESS_SpeedGet,
    .currentGet          = &RM_MOTOR_180_CONTROL_SENSORLESS_CurrentGet,
    .waitStopFlagGet     = &RM_MOTOR_180_CONTROL_SENSORLESS_WaitStopFlagGet,
    .timeoutErrorFlagGet = &RM_MOTOR_180_CONTROL_SENSORLESS_TimeoutErrorFlagGet,
    .patternErrorFlagGet = &RM_MOTOR_180_CONTROL_SENSORLESS_PatternErrorFlagGet,
    .voltageRefGet       = &RM_MOTOR_180_CONTROL_SENSORLESS_VoltageRefGet,
    .parameterUpdate     = &RM_MOTOR_180_CONTROL_SENSORLESS_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_CONTROL_SENSORLESS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the motor 180 sensorless control module. Implements @ref motor_180_control_api_t::open.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 * @param[in]     p_cfg  Pointer to the sensorless control configuration.
 *
 * @retval FSP_SUCCESS              Motor 180 sensorless control module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer or invalid configuration.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Open (motor_180_control_ctrl_t * const      p_ctrl, /* PRQA S 1505 EOF # Advisory R-8.7 */
                                                motor_180_control_cfg_t const * const p_cfg)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN != p_instance_ctrl->open,
                                              FSP_ERR_ALREADY_OPEN);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_cfg->p_extend;

    /* Always-on safety validation */
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.u4_motor_pp != 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.f4_motor_r > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.f4_motor_ld > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.f4_motor_lq > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_extended_cfg->u4_v_up_time != 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_extended_cfg->f4_adc_period_s > 0.0F, FSP_ERR_INVALID_ARGUMENT);

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->f4_rpm2rad = (float) (p_instance_ctrl->p_cfg->motor_param.u4_motor_pp) *
                                  MOTOR_180_CONTROL_SENSORLESS_TWOPI_DIV_60;

    fsp_err_t err = FSP_SUCCESS;

    /* Open motor 180 driver access module */
    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        err = p_extended_cfg->p_motor_180_driver_instance->p_api->open(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl,
            p_extended_cfg->p_motor_180_driver_instance->p_cfg);
    }

    if (FSP_SUCCESS == err)
    {
        /* Open speed cyclic timer module */
        if (NULL != p_extended_cfg->p_speed_cyclic_timer_instance)
        {
            err = p_extended_cfg->p_speed_cyclic_timer_instance->p_api->open(
                p_extended_cfg->p_speed_cyclic_timer_instance->p_ctrl,
                p_extended_cfg->p_speed_cyclic_timer_instance->p_cfg);

            if (FSP_SUCCESS == err)
            {
                err = p_extended_cfg->p_speed_cyclic_timer_instance->p_api->start(
                    p_extended_cfg->p_speed_cyclic_timer_instance->p_ctrl);
            }
        }
    }

    if (FSP_SUCCESS == err)
    {
        /* Compute the (time-invariant) BEMF observer + PLL gains from motor params and control period */
        rm_motor_180_control_sensorless_obs_gain_calc(p_instance_ctrl);

        /* Initialize all state (zeroes speed PI, angle, observer/PLL state) */
        rm_motor_180_control_sensorless_ctrl_reset(p_instance_ctrl);

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_180_CONTROL_SENSORLESS_OPEN;
    }
    else
    {
        (void) g_motor_180_control_on_motor_180_control_sensorless.close(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified motor 180 sensorless control module. Implements @ref motor_180_control_api_t::close.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Close (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    fsp_err_t err_close        = FSP_SUCCESS;
    fsp_err_t err_driver       = FSP_SUCCESS;
    fsp_err_t err_cyclic_timer = FSP_SUCCESS;

    rm_motor_180_control_sensorless_ctrl_reset(p_instance_ctrl);

    /* Close driver module */
    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        err_driver = p_extended_cfg->p_motor_180_driver_instance->p_api->close(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl);

        if ((FSP_SUCCESS == err_close) && (FSP_SUCCESS != err_driver))
        {
            err_close = err_driver;
        }
    }

    /* Close speed cyclic timer module */
    if (NULL != p_extended_cfg->p_speed_cyclic_timer_instance)
    {
        err_cyclic_timer = p_extended_cfg->p_speed_cyclic_timer_instance->p_api->close(
            p_extended_cfg->p_speed_cyclic_timer_instance->p_ctrl);

        if ((FSP_SUCCESS == err_close) && (FSP_SUCCESS != err_cyclic_timer))
        {
            err_close = err_cyclic_timer;
        }
    }

    if (FSP_SUCCESS == err_close)
    {
        p_instance_ctrl->open = MOTOR_180_CONTROL_SENSORLESS_CLOSE;
    }

    return err_close;
}

/*******************************************************************************************************************//**
 * @brief Run motor (Start motor rotation). Implements @ref motor_180_control_api_t::run.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Run (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->active = MOTOR_180_CONTROL_STATUS_ACTIVE;

    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        return p_extended_cfg->p_motor_180_driver_instance->p_api->run(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_180_control_api_t::stop.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Stop (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    rm_motor_180_control_sensorless_ctrl_reset(p_instance_ctrl);

    /* Re-arm the wait-stop countdown after reset (reset clears it) so that
     * the next Run() waits for the motor to spin down before restarting */
    p_instance_ctrl->flag_wait_stop   = MOTOR_180_CONTROL_WAIT_STOP_FLAG_SET;
    p_instance_ctrl->u4_cnt_wait_stop = p_extended_cfg->u4_stop_judge_time;

    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        return p_extended_cfg->p_motor_180_driver_instance->p_api->stop(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of motor 180 sensorless control module. Implements @ref motor_180_control_api_t::reset.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_Reset (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    fsp_err_t err = FSP_SUCCESS;

    rm_motor_180_control_sensorless_ctrl_reset(p_instance_ctrl);

    /* Reset motor 180 driver access */
    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        err = p_extended_cfg->p_motor_180_driver_instance->p_api->reset(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set speed[rpm]. Implements @ref motor_180_control_api_t::speedSet.
 *
 * @param[in,out] p_ctrl    Pointer to the sensorless control instance control block.
 * @param[in]     speed_rpm Speed reference in rpm.
 *
 * @retval FSP_SUCCESS              Successfully set speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_SpeedSet (motor_180_control_ctrl_t * const p_ctrl, float const speed_rpm)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_rotation_direction_t new_direction;
    float f4_new_speed_mag;

    /* Decode sign -> requested direction, and magnitude -> speed reference [rad/s] */
    if (0.0F <= speed_rpm)
    {
        new_direction    = MOTOR_180_CONTROL_ROTATION_DIRECTION_CW;
        f4_new_speed_mag = speed_rpm * p_instance_ctrl->f4_rpm2rad;
    }
    else
    {
        new_direction    = MOTOR_180_CONTROL_ROTATION_DIRECTION_CCW;
        f4_new_speed_mag = (-speed_rpm) * p_instance_ctrl->f4_rpm2rad;
    }

    /* Always remember the latest request */
    p_instance_ctrl->direction_pending        = new_direction;
    p_instance_ctrl->f4_ref_speed_rad_pending = f4_new_speed_mag;

    if ((MOTOR_180_CONTROL_STATUS_ACTIVE != p_instance_ctrl->active) ||
        (new_direction == p_instance_ctrl->direction) ||
        (p_instance_ctrl->f4_ref_speed_rad_ctrl < MOTOR_180_SENSORLESS_MIN_SPEED_RAD))
    {
        /* Stopped, same direction, or already near zero: apply immediately.
         * Reversing the angle-integration sign here is safe because the rotor is
         * (near) standstill. */
        p_instance_ctrl->direction        = new_direction;
        p_instance_ctrl->f4_ref_speed_rad = f4_new_speed_mag;
    }
    else
    {
        /* Spinning and a direction reversal is requested. Flipping the angle
         * integrator now would slam the commutation into reverse and lose sync,
         * so first force a ramp-down to zero. speed_ref_set() applies the pending
         * direction (and pending speed magnitude) once the ramped speed reaches ~0. */
        p_instance_ctrl->f4_ref_speed_rad = 0.0F;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get speed. Implements @ref motor_180_control_api_t::speedGet.
 *
 * @param[in,out] p_ctrl      Pointer to the sensorless control instance control block.
 * @param[out]    p_speed_rpm Pointer to store the signed speed in rpm.
 *
 * @retval FSP_SUCCESS              Successfully got speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_SpeedGet (motor_180_control_ctrl_t * const p_ctrl, float * const p_speed_rpm) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =                                                    /* PRQA S 3678 EOF # Advisory R-8.13 */
                                                                     (motor_180_control_sensorless_instance_ctrl_t *)
                                                                     p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_speed_rpm != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* f4_speed_rad is the signed BEMF/PLL-estimated electrical speed (negative for CCW),
     * so the reported mechanical speed carries the sign of rotation directly. */
    *p_speed_rpm = p_instance_ctrl->f4_speed_rad / p_instance_ctrl->f4_rpm2rad;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get current. Implements @ref motor_180_control_api_t::currentGet.
 *
 * @param[in,out] p_ctrl           Pointer to the sensorless control instance control block.
 * @param[out]    p_current_status Pointer to store measured phase current status.
 *
 * @retval FSP_SUCCESS              Successfully got current.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_CurrentGet (motor_180_control_ctrl_t * const          p_ctrl,
                                                      motor_180_driver_current_status_t * const p_current_status)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *)
        p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(NULL != p_current_status, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        return p_extended_cfg->p_motor_180_driver_instance->p_api->currentGet(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl,
            p_current_status);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref motor_180_control_api_t::waitStopFlagGet.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 * @param[out]    p_flag Pointer to store the wait-stop flag.
 *
 * @retval FSP_SUCCESS              Successfully got wait stop flag.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_WaitStopFlagGet (motor_180_control_ctrl_t * const           p_ctrl,
                                                           motor_180_control_wait_stop_flag_t * const p_flag)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *)
        p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_flag != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_flag = p_instance_ctrl->flag_wait_stop;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get timeout error flag. Implements @ref motor_180_control_api_t::timeoutErrorFlagGet.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 * @param[out]    p_timeout_error_flag Pointer to store the timeout error flag.
 *
 * @retval FSP_SUCCESS              Successfully got timeout error flag.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_TimeoutErrorFlagGet (motor_180_control_ctrl_t * const               p_ctrl,
                                                               motor_180_control_timeout_error_flag_t * const p_timeout_error_flag)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *)
        p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_timeout_error_flag != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_timeout_error_flag = p_instance_ctrl->timeout_error_flag;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get pattern error flag. Implements @ref motor_180_control_api_t::patternErrorFlagGet.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 * @param[out]    p_pattern_error_flag Pointer to store the pattern error flag.
 *
 * @retval FSP_SUCCESS              Successfully got pattern error flag.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_PatternErrorFlagGet (motor_180_control_ctrl_t * const               p_ctrl,
                                                               motor_180_control_pattern_error_flag_t * const p_pattern_error_flag)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *)
        p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_pattern_error_flag != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_pattern_error_flag = p_instance_ctrl->pattern_error_flag;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get voltage ref. Implements @ref motor_180_control_api_t::voltageRefGet.
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 * @param[out]    p_voltage_ref Pointer to store the voltage reference mode.
 *
 * @retval FSP_SUCCESS              Successfully got voltage ref.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_VoltageRefGet (motor_180_control_ctrl_t * const        p_ctrl,
                                                         motor_180_control_voltage_ref_t * const p_voltage_ref)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *)
        p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_voltage_ref != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_voltage_ref = p_instance_ctrl->flag_voltage_ref;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of the motor 180 sensorless control module. Implements @ref motor_180_control_api_t::parameterUpdate
 *
 * @param[in,out] p_ctrl Pointer to the sensorless control instance control block.
 * @param[in]     p_cfg  Pointer to the updated sensorless control configuration.
 *
 * @retval FSP_SUCCESS              Successfully updated the parameters.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_SENSORLESS_ParameterUpdate (motor_180_control_ctrl_t * const      p_ctrl,
                                                           motor_180_control_cfg_t const * const p_cfg)
{
    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(MOTOR_180_CONTROL_SENSORLESS_OPEN == p_instance_ctrl->open,
                                              FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_cfg->p_extend;

    /* Always-on safety validation */
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.u4_motor_pp != 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.f4_motor_r > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.f4_motor_ld > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_cfg->motor_param.f4_motor_lq > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_SENSORLESS_ERROR_RETURN(p_extended_cfg->f4_adc_period_s > 0.0F, FSP_ERR_INVALID_ARGUMENT);

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->f4_rpm2rad = (float) (p_instance_ctrl->p_cfg->motor_param.u4_motor_pp) *
                                  MOTOR_180_CONTROL_SENSORLESS_TWOPI_DIV_60;

    rm_motor_180_control_sensorless_obs_gain_calc(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_CONTROL_SENSORLESS)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_speed_cyclic
 * Description   : Cyclic process of speed control (Call at timer interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_control_sensorless_speed_cyclic (timer_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_180_control_instance_t const * p_instance = (motor_180_control_instance_t const *) p_args->p_context;

    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_instance->p_ctrl;

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_180_driver_instance_t const * p_driver_instance = p_extended_cfg->p_motor_180_driver_instance;

    motor_180_driver_flag_offset_calc_t u1_temp_flag_offset;

    motor_180_control_callback_args_t temp_args_t;

    if (NULL != p_instance->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_CONTROL_EVENT_CYCLE_FORWARD;
        temp_args_t.p_context = p_instance->p_cfg->p_context;
        (p_instance->p_cfg->p_callback)(&temp_args_t);
    }

    if (MOTOR_180_CONTROL_STATUS_ACTIVE == p_instance_ctrl->active)
    {
        /* RUN mode state management */
        switch (p_instance_ctrl->run_mode)
        {
            /* Init state: wait for ADC offset calibration */
            case MOTOR_180_CONTROL_RUN_MODE_INIT:
            {
                p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl, &u1_temp_flag_offset);

                /* When offset calibration finished and motor stopped, enter BOOT (draw-in) mode */
                if ((MOTOR_180_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH == u1_temp_flag_offset) &&
                    (MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR == p_instance_ctrl->flag_wait_stop))
                {
                    p_instance_ctrl->run_mode     = MOTOR_180_CONTROL_RUN_MODE_BOOT;
                    p_instance_ctrl->flag_draw_in = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_1ST_TIME;
                    p_instance_ctrl->f4_angle_rad = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_ANGLE_1;
                }

                break;
            }

            /* Boot state: draw-in then open-loop forced angle ramp */
            case MOTOR_180_CONTROL_RUN_MODE_BOOT:
            {
                rm_motor_180_control_sensorless_speed_ref_set(p_instance_ctrl);
                rm_motor_180_control_sensorless_voltage_ref_set(p_instance_ctrl);

                if (MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_1ST_TIME == p_instance_ctrl->flag_draw_in)
                {
                    p_instance_ctrl->f4_angle_rad = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_ANGLE_1;
                }
                else if (MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_2ND_TIME == p_instance_ctrl->flag_draw_in)
                {
                    p_instance_ctrl->f4_angle_rad = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_ANGLE_2;
                }
                else
                {
                    /* DRAW_IN_POSITION_INIT: angle advances in driver_callback via start_openloop() */
                }

                /* Hand over to DRIVE once the open-loop voltage ramp is done. The DRIVE behaviour
                 * depends on the configured method:
                 *   - OPENLOOP_VF     : stay open-loop (forced angle from ref, V/f voltage). PLL OFF.
                 *   - CLOSEDLOOP_BEMF : engage the BEMF observer + PLL (closed loop). The estimated angle
                 *                       is continuous because the observer warmed up (open loop) on the
                 *                       same forced angle during the ramp. */
                if (MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT == p_instance_ctrl->flag_voltage_ref)
                {
                    p_instance_ctrl->u1_flg_closed_loop =
                        (MOTOR_180_CONTROL_SENSORLESS_METHOD_CLOSEDLOOP_BEMF == p_extended_cfg->method) ? 1U : 0U;
                    p_instance_ctrl->u1_flg_pll_start = 1U;
                    p_instance_ctrl->run_mode         = MOTOR_180_CONTROL_RUN_MODE_DRIVE;
                }

                break;
            }

            case MOTOR_180_CONTROL_RUN_MODE_DRIVE:
            {
                rm_motor_180_control_sensorless_speed_ref_set(p_instance_ctrl);
                rm_motor_180_control_sensorless_voltage_ref_set(p_instance_ctrl);

                /* Sensorless DRIVE uses BEMF/PLL divergence detection instead of timeout counting.
                 * Keep the timeout counter clear so timeout detection is limited to startup/boot phases. */
                p_instance_ctrl->u4_cnt_timeout = 0U;

                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }

        /* Timeout error handling */
        /* Check run mode */
        if (MOTOR_180_CONTROL_RUN_MODE_INIT != p_instance_ctrl->run_mode)
        {
            if (p_instance_ctrl->u4_cnt_timeout <= p_instance->p_cfg->u4_timeout_cnt)
            {
                p_instance_ctrl->u4_cnt_timeout++;
            }
        }
        else
        {
            p_instance_ctrl->u4_cnt_timeout = 0;
        }
    }

    if (NULL != p_instance->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_CONTROL_EVENT_CYCLE_BACKWARD;
        temp_args_t.p_context = p_instance->p_cfg->p_context;
        (p_instance->p_cfg->p_callback)(&temp_args_t);
    }
}                                                                                                /* End of function rm_motor_180_control_sensorless_speed_cyclic() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_driver_callback
 * Description   : Cyclic process for driver access (Call at A/D conversion finish interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_control_sensorless_driver_callback (motor_180_driver_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_180_control_instance_t * p_instance = (motor_180_control_instance_t *) p_args->p_context;

    motor_180_control_sensorless_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_sensorless_instance_ctrl_t *) p_instance->p_ctrl;

    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_180_driver_instance_t const * p_driver_instance = p_extended_cfg->p_motor_180_driver_instance;

    motor_180_control_callback_args_t temp_args_t;

    switch (p_args->event)
    {
        case MOTOR_180_DRIVER_EVENT_FORWARD:
        {
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_180_CONTROL_EVENT_ADC_FORWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_180_DRIVER_EVENT_180_CONTROL:
        {
            /* Guard against NULL driver instance */
            if (NULL == p_driver_instance)
            {
                break;
            }

            p_driver_instance->p_api->currentOffsetCalc(p_driver_instance->p_ctrl);

            /* Wait motor stop */
            rm_motor_180_control_sensorless_wait_motorstop(p_instance_ctrl);

            rm_motor_180_control_sensorless_check_timeout_error(p_instance_ctrl, p_instance->p_cfg->u4_timeout_cnt);

            if (MOTOR_180_CONTROL_STATUS_ACTIVE == p_instance_ctrl->active)
            {
                if (MOTOR_180_CONTROL_RUN_MODE_BOOT == p_instance_ctrl->run_mode)
                {
                    /* Open-loop phase: advance the forced angle from the open-loop speed reference.
                     * The angle is forced here (not yet from the PLL) for reliable pull-in. */
                    if (MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_INIT == p_instance_ctrl->flag_draw_in)
                    {
                        rm_motor_180_control_sensorless_start_openloop(p_instance_ctrl);

                        /* Warm up the BEMF observer during the open-loop ramp so that its
                         * disturbance estimate has converged before the PLL takes over at
                         * the BOOT->DRIVE handover. Currents are transformed at the forced
                         * angle; the PLL stays off (open loop). */
                        {
                            motor_180_driver_current_status_t st_current = {0};
                            p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &st_current);
                            rm_motor_180_control_sensorless_current_to_dq(p_instance_ctrl, st_current.iu,
                                                                          st_current.iw);
                            rm_motor_180_control_sensorless_bemf_observer(p_instance_ctrl);
                        }

                        /* Keep the reported/feedback speed tracking the open-loop command (signed),
                         * so SpeedGet() is sane and the BEMF cross-term is seeded for handover. */
                        p_instance_ctrl->f4_speed_rad =
                            (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_instance_ctrl->direction) ?
                            p_instance_ctrl->f4_ref_speed_rad_ctrl : -p_instance_ctrl->f4_ref_speed_rad_ctrl;
                    }

                    /* Output sinusoidal voltages at the forced angle */
                    rm_motor_180_control_sensorless_sine_modulation(p_instance_ctrl, p_driver_instance);
                }
                else if (MOTOR_180_CONTROL_RUN_MODE_DRIVE == p_instance_ctrl->run_mode)
                {
                    if (0U != p_instance_ctrl->u1_flg_closed_loop)
                    {
                        /* CLOSED-LOOP BEMF/PLL */
                        rm_motor_180_control_sensorless_speed_calc(p_instance_ctrl);
                    }
                    else
                    {
                        /* OPEN-LOOP V/f - forced-commutation DRIVE */
                        rm_motor_180_control_sensorless_start_openloop(p_instance_ctrl);

                        p_instance_ctrl->f4_speed_rad =
                            (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_instance_ctrl->direction) ?
                            p_instance_ctrl->f4_ref_speed_rad_ctrl : -p_instance_ctrl->f4_ref_speed_rad_ctrl;
                    }

                    /* Output sinusoidal voltages using the current angle (estimated or forced) */
                    rm_motor_180_control_sensorless_sine_modulation(p_instance_ctrl, p_driver_instance);
                }
                else
                {
                    /* INIT mode: no output yet */
                }
            }

            break;
        }

        case MOTOR_180_DRIVER_EVENT_BACKWARD:
        {
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_180_CONTROL_EVENT_ADC_BACKWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_180_control_sensorless_driver_callback() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_ctrl_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor 180 sensorless control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_ctrl_reset (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    p_ctrl->active             = MOTOR_180_CONTROL_STATUS_INACTIVE;
    p_ctrl->run_mode           = MOTOR_180_CONTROL_RUN_MODE_INIT;
    p_ctrl->timeout_error_flag = MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_CLEAR;
    p_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR;

    p_ctrl->direction                = MOTOR_180_CONTROL_ROTATION_DIRECTION_CW;
    p_ctrl->direction_pending        = MOTOR_180_CONTROL_ROTATION_DIRECTION_CW;
    p_ctrl->f4_v_ref                 = 0.0F;
    p_ctrl->f4_angle_rad             = 0.0F;
    p_ctrl->f4_ref_speed_rad         = 0.0F;
    p_ctrl->f4_ref_speed_rad_pending = 0.0F;
    p_ctrl->f4_ref_speed_rad_ctrl    = 0.0F;
    p_ctrl->u4_cnt_speed_pi          = 0U;
    p_ctrl->flag_wait_stop           = MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR;
    p_ctrl->f4_speed_rad             = 0.0F;
    p_ctrl->flag_draw_in             = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_INIT;
    p_ctrl->u4_cnt_adj_v             = 0U;
    p_ctrl->flag_speed_ref           = MOTOR_180_CONTROL_SPEED_REF_ZERO_CONST;
    p_ctrl->flag_voltage_ref         = MOTOR_180_CONTROL_VOLTAGE_REF_ZERO_CONST;
    p_ctrl->u4_cnt_timeout           = 0U;
    p_ctrl->u4_cnt_wait_stop         = p_extended_cfg->u4_stop_judge_time;

    /* Speed PI state */
    p_ctrl->f4_pi_ctrl_err  = 0.0F;
    p_ctrl->f4_pi_ctrl_refi = 0.0F;

    /* Reset BEMF observer + PLL state (gains are preserved - set in Open) */
    p_ctrl->f4_id = 0.0F;
    p_ctrl->f4_iq = 0.0F;

    p_ctrl->f4_obs_id_pre = 0.0F;
    p_ctrl->f4_obs_id_est = 0.0F;
    p_ctrl->f4_obs_dest_d = 0.0F;
    p_ctrl->f4_obs_iq_pre = 0.0F;
    p_ctrl->f4_obs_iq_est = 0.0F;
    p_ctrl->f4_obs_dest_q = 0.0F;

    p_ctrl->f4_ed            = 0.0F;
    p_ctrl->f4_eq            = 0.0F;
    p_ctrl->f4_phase_err_rad = 0.0F;

    p_ctrl->f4_pll_i_speed = 0.0F;

    p_ctrl->u1_flg_closed_loop  = 0U;
    p_ctrl->u1_flg_pll_start    = 1U;
    p_ctrl->u1_using_est        = 0U;
    p_ctrl->u4_diverge_cnt      = 0U;
    p_ctrl->f4_pseudo_speed_rad = 0.0F;
}                                      /* End of function rm_motor_180_control_sensorless_ctrl_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_speed_calc
 * Description   : DRIVE-mode per-interrupt sensorless update (closed loop):
 *                   1. Read phase currents, transform to dq at theta_est (Clarke + Park)
 *                   2. Run the dq BEMF (voltage-disturbance) observer
 *                   3. PLL on the phase error -> estimated speed, integrate -> theta_est
 *                   4. Divergence (loss-of-sync) detection on the phase error
 * Arguments     : p_ctrl - pointer to sensorless control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_speed_calc (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    motor_180_driver_instance_t const * p_driver_instance = p_extended_cfg->p_motor_180_driver_instance;

    motor_180_driver_current_status_t st_current = {0};

    /* Step 1: fetch measured phase currents (offset-compensated) and transform to dq */
    if (NULL != p_driver_instance)
    {
        p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &st_current);
    }

    rm_motor_180_control_sensorless_current_to_dq(p_ctrl, st_current.iu, st_current.iw);

    /* Step 2: dq BEMF voltage-disturbance observer (uses Vd=0, Vq=f4_v_ref) */
    rm_motor_180_control_sensorless_bemf_observer(p_ctrl);

    /* Step 3: phase error -> PLL -> estimated speed -> integrate estimated angle */
    rm_motor_180_control_sensorless_angle_speed_update(p_ctrl);

    /* Step 4: loss-of-sync (phase-error divergence) detection */
    rm_motor_180_control_sensorless_diverge_detect(p_ctrl);
}                                      /* End of function rm_motor_180_control_sensorless_speed_calc() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_wait_motorstop
 * Description   : Wait for motor stop
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_wait_motorstop (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    /* Wait motor stop */
    if (MOTOR_180_CONTROL_WAIT_STOP_FLAG_SET == p_ctrl->flag_wait_stop)
    {
        /* Check for zero before decrement to prevent uint32_t underflow.
         * If u4_stop_judge_time = 0, the counter starts at 0 and a bare decrement
         * would wrap to 0xFFFFFFFF - causing the stop flag to never clear and
         * permanently blocking motor restart. */
        if (0U == p_ctrl->u4_cnt_wait_stop)
        {
            p_ctrl->flag_wait_stop = MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR;
        }
        else
        {
            p_ctrl->u4_cnt_wait_stop--;

            /* Motor stop detect counter */
            if (0U == p_ctrl->u4_cnt_wait_stop)
            {
                p_ctrl->flag_wait_stop = MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR;
            }
        }
    }
}                                      /* End of function rm_motor_180_control_sensorless_wait_motorstop() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_start_openloop
 * Description   : Advance the forced electrical angle using open-loop speed reference (called each ADC interrupt
 *               : during open-loop ramp phase in BOOT mode)
 * Arguments     : p_ctrl - The pointer to the motor 180 control sensorless instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_start_openloop (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_delta;

    /* Advance angle by (open-loop_speed [rad/s]) * (ADC_period [s]) */
    f4_delta = p_ctrl->f4_ref_speed_rad_ctrl * p_extended_cfg->f4_adc_period_s;

    if (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_ctrl->direction)
    {
        p_ctrl->f4_angle_rad += f4_delta;
    }
    else
    {
        p_ctrl->f4_angle_rad -= f4_delta;
    }

    /* Wrap to [0, 2*pi) */
    if (p_ctrl->f4_angle_rad >= MOTOR_180_CONTROL_SENSORLESS_TWOPI)
    {
        p_ctrl->f4_angle_rad -= MOTOR_180_CONTROL_SENSORLESS_TWOPI;
    }

    if (p_ctrl->f4_angle_rad < 0.0F)
    {
        p_ctrl->f4_angle_rad += MOTOR_180_CONTROL_SENSORLESS_TWOPI;
    }
}                                      /* End of function rm_motor_180_control_sensorless_start_openloop() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_sine_modulation
 * Description   : Compute 3-phase sinusoidal voltage references and output via phaseVoltageSet
 * Arguments     : p_ctrl   - The pointer to the motor 180 control sensorless instance
 *               : p_driver - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_sine_modulation (motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                             motor_180_driver_instance_t const            * p_driver)
{
    float f4_v_alpha;
    float f4_v_beta;

    float f_ref_u;                     /* PRQA S 1710 # Advisory D-4.5 */
    float f_ref_v;                     /* PRQA S 1710 # Advisory D-4.5 */
    float f_ref_w;                     /* PRQA S 1710 # Advisory D-4.5 */

    /* alphabeta voltage vector with InvPark convention (Vd=0, Vq=f4_v_ref):
     *   Valpha = Vd*cos(theta) - Vq*sin(theta) = -f4_v_ref*sin(theta)
     *   Vbeta = Vd*sin(theta) + Vq*cos(theta) = +f4_v_ref*cos(theta)
     * Identical convention is used in BOOT and DRIVE, so there is no voltage
     * discontinuity at the BOOT->DRIVE handover. */
    f4_v_alpha = -sinf(p_ctrl->f4_angle_rad) * p_ctrl->f4_v_ref;
    f4_v_beta  = cosf(p_ctrl->f4_angle_rad) * p_ctrl->f4_v_ref;

    /* Inverse Clarke: alphabeta -> 3-phase (amplitude-invariant) */
    f_ref_u = f4_v_alpha;
    f_ref_v = (-0.5F * f4_v_alpha) + (MOTOR_180_CONTROL_SENSORLESS_SQRT3_DIV2 * f4_v_beta);
    f_ref_w = (-0.5F * f4_v_alpha) - (MOTOR_180_CONTROL_SENSORLESS_SQRT3_DIV2 * f4_v_beta);

    /* Store the Voltages by phaseVoltageSet() */
    p_driver->p_api->phaseVoltageSet(p_driver->p_ctrl, f_ref_u, f_ref_v, f_ref_w);

    /* Converts the Voltages to PWM duty cycles and writes to TAUD3P/TSG3 hardware registers */
    p_driver->p_api->phasePatternSet(p_driver->p_ctrl, MOTOR_180_DRIVER_PHASE_PATTERN_SINE_ALL);
}                                      /* End of function rm_motor_180_control_sensorless_sine_modulation() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_speed_ref_set
 * Description   : Set speed reference
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_speed_ref_set (motor_180_control_sensorless_instance_ctrl_t * const p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_ref_speed_rad_buff;
    float f4_limit_speed_change;
    float f4_ol_rate_rad;
    float f4_ol_change_rad;

    f4_ref_speed_rad_buff = p_ctrl->f4_ref_speed_rad_ctrl;

    switch (p_ctrl->flag_speed_ref)
    {
        case MOTOR_180_CONTROL_SPEED_REF_ZERO_CONST:
        {
            f4_ref_speed_rad_buff = 0.0F;

            /* When voltage transitions to OPENLOOP, jump to initial open-loop speed */
            if (MOTOR_180_CONTROL_VOLTAGE_REF_OPENLOOP == p_ctrl->flag_voltage_ref)
            {
                f4_ref_speed_rad_buff  = (float) p_extended_cfg->s4_ol_start_rpm * p_ctrl->f4_rpm2rad;
                p_ctrl->flag_speed_ref = MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_1;
            }

            break;
        }

        case MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_1:
        {
            /* Ramp speed at mode1 rate; exit when threshold reached */
            f4_ol_rate_rad         = p_extended_cfg->f4_ol_mode1_rate_rpm * p_ctrl->f4_rpm2rad;
            f4_ref_speed_rad_buff += f4_ol_rate_rad;
            f4_ol_change_rad       = (float) p_extended_cfg->s4_ol_mode1_change_rpm * p_ctrl->f4_rpm2rad;
            if (f4_ref_speed_rad_buff > f4_ol_change_rad)
            {
                p_ctrl->flag_speed_ref = MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_2;
            }

            break;
        }

        case MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_2:
        {
            f4_ol_rate_rad         = p_extended_cfg->f4_ol_mode2_rate_rpm * p_ctrl->f4_rpm2rad;
            f4_ref_speed_rad_buff += f4_ol_rate_rad;
            f4_ol_change_rad       = (float) p_extended_cfg->s4_ol_mode2_change_rpm * p_ctrl->f4_rpm2rad;

            /* If the user target is lower than the ol_mode2_change threshold,
             * limit the open-loop speed at the user target to avoid overshoot. */
            if (p_ctrl->f4_ref_speed_rad < f4_ol_change_rad)
            {
                f4_ol_change_rad = p_ctrl->f4_ref_speed_rad;
            }

            if (f4_ref_speed_rad_buff > f4_ol_change_rad)
            {
                f4_ref_speed_rad_buff  = f4_ol_change_rad;
                p_ctrl->flag_speed_ref = MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_3;
            }

            break;
        }

        case MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_3:
        {
            /* If the user target exceeds the open-loop handover speed,
             * continue ramping at mode2 rate while the voltage ramp is complete. */
            if (f4_ref_speed_rad_buff < p_ctrl->f4_ref_speed_rad)
            {
                f4_ol_rate_rad         = p_extended_cfg->f4_ol_mode2_rate_rpm * p_ctrl->f4_rpm2rad;
                f4_ref_speed_rad_buff += f4_ol_rate_rad;
                f4_ref_speed_rad_buff  = rm_motor_180_control_sensorless_limitf_h(f4_ref_speed_rad_buff,
                                                                                  p_ctrl->f4_ref_speed_rad);
            }

            /* Switch to closed-loop PI when voltage ramp is complete. */
            if (MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT == p_ctrl->flag_voltage_ref)
            {
                p_ctrl->flag_speed_ref = MOTOR_180_CONTROL_SPEED_REF_CHANGE;
            }

            break;
        }

        case MOTOR_180_CONTROL_SPEED_REF_CHANGE:
        {
            f4_limit_speed_change = p_ctrl->p_cfg->f4_limit_speed_change;

            /* Safe fallback: 1 rpm/cycle */
            if (f4_limit_speed_change <= 0.0F)
            {
                f4_limit_speed_change = 1.0F * p_ctrl->f4_rpm2rad;
            }

            if (p_ctrl->f4_ref_speed_rad > f4_ref_speed_rad_buff)
            {
                f4_ref_speed_rad_buff += f4_limit_speed_change;
                f4_ref_speed_rad_buff  = rm_motor_180_control_sensorless_limitf_h(f4_ref_speed_rad_buff,
                                                                                  p_ctrl->f4_ref_speed_rad);
            }
            else if (p_ctrl->f4_ref_speed_rad < f4_ref_speed_rad_buff)
            {
                f4_ref_speed_rad_buff -= f4_limit_speed_change;
                f4_ref_speed_rad_buff  = rm_motor_180_control_sensorless_limitf_l(f4_ref_speed_rad_buff,
                                                                                  p_ctrl->f4_ref_speed_rad);
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    p_ctrl->f4_ref_speed_rad_ctrl = f4_ref_speed_rad_buff;

    /* Deferred rotation-direction reversal: a reversal requested by SpeedSet() while
     * spinning is held off until the ramped speed has decayed to ~standstill. Only then
     * is it safe to flip the angle-integration sign (and re-arm the target magnitude). */
    if ((p_ctrl->direction_pending != p_ctrl->direction) &&
        (p_ctrl->f4_ref_speed_rad_ctrl < MOTOR_180_SENSORLESS_MIN_SPEED_RAD))
    {
        p_ctrl->direction        = p_ctrl->direction_pending;
        p_ctrl->f4_ref_speed_rad = p_ctrl->f4_ref_speed_rad_pending;
    }
}                                      /* End of function rm_motor_180_control_sensorless_speed_ref_set() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_voltage_ref_set
 * Description   : Set voltage reference
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_voltage_ref_set (motor_180_control_sensorless_instance_ctrl_t * const p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_temp;
    float f4_v_up_step;

    switch (p_ctrl->flag_voltage_ref)
    {
        case MOTOR_180_CONTROL_VOLTAGE_REF_ZERO_CONST:
        {
            p_ctrl->f4_v_ref = 0.0F;

            /* Start ramping voltage when BOOT mode begins */
            if (MOTOR_180_CONTROL_RUN_MODE_BOOT == p_ctrl->run_mode)
            {
                p_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_UP;
            }

            break;
        }

        case MOTOR_180_CONTROL_VOLTAGE_REF_UP:
        {
            /* Ramp voltage up to f4_boot_ref_v over u4_v_up_time cycles */
            f4_v_up_step = p_extended_cfg->f4_boot_ref_v / (float) p_extended_cfg->u4_v_up_time;
            f4_temp      = p_ctrl->f4_v_ref + f4_v_up_step;
            if (f4_temp >= p_extended_cfg->f4_boot_ref_v)
            {
                f4_temp = p_extended_cfg->f4_boot_ref_v;
                p_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_CONST;
            }

            p_ctrl->f4_v_ref = rm_motor_180_control_sensorless_limitf_h(f4_temp, p_extended_cfg->f4_max_boot_v);
            break;
        }

        case MOTOR_180_CONTROL_VOLTAGE_REF_CONST:
        {
            /* Hold voltage; manage draw-in position transitions */
            p_ctrl->u4_cnt_adj_v++;
            f4_temp = p_extended_cfg->f4_boot_ref_v;

            if (p_ctrl->u4_cnt_adj_v >= p_extended_cfg->u4_v_const_time)
            {
                p_ctrl->u4_cnt_adj_v = 0U;

                if (MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_1ST_TIME == p_ctrl->flag_draw_in)
                {
                    /* 1st draw-in done; ramp up to 2nd draw-in position */
                    f4_temp                  = 0.0F;
                    p_ctrl->flag_draw_in     = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_2ND_TIME;
                    p_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_UP;
                }
                else if (MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_2ND_TIME == p_ctrl->flag_draw_in)
                {
                    /* 2nd draw-in done; begin open-loop ramp.
                     * Assign f4_v_ref directly and break - the shared
                     * limitf_h(f4_max_boot_v) below is a draw-in safety cap and must NOT
                     * constrain f4_ol_start_refv which is an independent open-loop parameter. */
                    p_ctrl->f4_v_ref         = p_extended_cfg->f4_ol_start_refv;
                    p_ctrl->flag_draw_in     = MOTOR_180_CONTROL_SENSORLESS_DRAW_IN_POSITION_INIT;
                    p_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_OPENLOOP;
                    break;
                }
                else
                {
                    /* Do nothing */
                }
            }

            p_ctrl->f4_v_ref = rm_motor_180_control_sensorless_limitf_h(f4_temp, p_extended_cfg->f4_max_boot_v);
            break;
        }

        case MOTOR_180_CONTROL_VOLTAGE_REF_OPENLOOP:
        {
            /* Ramp voltage during open-loop speed ramp modes 2 and 3 */
            if (MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_2 == p_ctrl->flag_speed_ref)
            {
                p_ctrl->f4_v_ref += p_extended_cfg->f4_ol_mode2_rate_refv;
            }
            else if (MOTOR_180_CONTROL_SPEED_REF_OPENLOOP_3 == p_ctrl->flag_speed_ref)
            {
                p_ctrl->f4_v_ref += p_extended_cfg->f4_ol_mode3_rate_refv;
                if (p_ctrl->f4_v_ref >= p_extended_cfg->f4_ol_mode3_max_refv)
                {
                    p_ctrl->f4_v_ref = p_extended_cfg->f4_ol_mode3_max_refv;

                    /* DRIVE voltage = BEMF feed-forward(omega_ref) [+ PI trim in SENSORLESS].
                     * Feed-forward carries the bulk steady voltage, so the PI TRIM integrator starts
                     * at 0 and only corrects small errors. The applied voltage steps from the forced
                     * open-loop voltage down to the feed-forward level (~BEMF) at handover. */
                    p_ctrl->f4_pi_ctrl_refi = 0.0F;
                    p_ctrl->f4_v_ref        = p_ctrl->p_cfg->motor_param.f4_motor_m *
                                              p_ctrl->f4_ref_speed_rad_ctrl * p_extended_cfg->f4_vf_margin;
                    p_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT;
                }
            }
            else
            {
                /* Mode 1: voltage held constant at f4_ol_start_refv */
            }

            /* Ensure voltage reference stays non-negative - negative f4_v_ref would
             * flip the sine_modulation phase rotation, causing the rotor to be driven backwards */
            p_ctrl->f4_v_ref = rm_motor_180_control_sensorless_limitf_l(p_ctrl->f4_v_ref, 0.0F);

            break;
        }

        /* DRIVE voltage: V/f feed-forward [+ speed PI] */
        case MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT:
        {
            /* BEMF feed-forward from the speed REFERENCE (V/f term). f4_ref_speed_rad_ctrl is
             * electrical rad/s; BEMF amplitude = flux*omega. Common to both methods. */
            float f4_vf_voltage = p_ctrl->p_cfg->motor_param.f4_motor_m * p_ctrl->f4_ref_speed_rad_ctrl *
                                  p_extended_cfg->f4_vf_margin;

            if (0U == p_ctrl->u1_flg_closed_loop)
            {
                /* OPEN-LOOP V/f: voltage = pure V/f profile of the (ramped) speed reference.
                 * No PI, no rotor feedback -> stable; speed is set by the forced angle frequency. */
                p_ctrl->f4_v_ref = rm_motor_180_control_sensorless_limitf(f4_vf_voltage,
                                                                          p_extended_cfg->f4_v_ref_max,
                                                                          p_extended_cfg->f4_v_ref_min);

                break;
            }

            /* SENSORLESS: V/f feed-forward + decimated speed PI trim using omega_est feedback. */
            p_ctrl->u4_cnt_speed_pi++;

            if (p_ctrl->p_cfg->u4_speed_pi_decimation < p_ctrl->u4_cnt_speed_pi)
            {
                float f4_total;
                float f4_v_ref_limited;

                p_ctrl->u4_cnt_speed_pi = 0U;

                /* Speed error from the REAL BEMF/PLL speed (signed -> magnitudes so Vref >= 0;
                 * direction is carried by the estimated angle). PI only TRIMS around f4_vf_voltage, so
                 * keep f4_pi_ctrl_ilimit small to bound the trim authority. */
                p_ctrl->f4_pi_ctrl_err = p_ctrl->f4_ref_speed_rad_ctrl - fabsf(p_ctrl->f4_speed_rad);

                f4_temp  = rm_motor_180_control_sensorless_pi_ctrl(p_ctrl);
                f4_total = f4_vf_voltage + f4_temp;

                f4_v_ref_limited = rm_motor_180_control_sensorless_limitf(f4_total,
                                                                          p_extended_cfg->f4_v_ref_max,
                                                                          p_extended_cfg->f4_v_ref_min);

                /* Back-calculation anti-windup on the total */
                if (fabsf(f4_total - f4_v_ref_limited) > MOTOR_180_CONTROL_SENSORLESS_FLOAT_EPSILON)
                {
                    p_ctrl->f4_pi_ctrl_refi -= (f4_total - f4_v_ref_limited);
                }

                p_ctrl->f4_v_ref = f4_v_ref_limited;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_180_control_sensorless_voltage_ref_set() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_check_timeout_error
 * Description   : Check timeout error
 * Arguments     : p_ctrl - The pointer to the motor 180 sensorless control instance,
 *               : u4_timeout_limit - Timeout error detection limit (counts),
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_check_timeout_error (motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                                 uint32_t                                       u4_timeout_limit)
{
    if (p_ctrl->u4_cnt_timeout > u4_timeout_limit)
    {
        /* Timeout error */
        p_ctrl->timeout_error_flag = MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_SET;
    }
    else
    {
        p_ctrl->timeout_error_flag = MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_CLEAR;
    }
}                                      /* End of function rm_motor_180_control_sensorless_check_timeout_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_limitf
 * Description   : Limit with max limit value and minimum limit value
 * Arguments     : f4_value - Target value,
 *               : f4_max   - Max limit value,
 *               : f4_min   - Minimum limit value
 * Return Value  : limited target value
 **********************************************************************************************************************/
static float rm_motor_180_control_sensorless_limitf (float f4_value, float f4_max, float f4_min)
{
    float f4_temp;

    f4_temp = f4_value;
    if (f4_value > f4_max)
    {
        f4_temp = f4_max;
    }
    else if (f4_value < f4_min)
    {
        f4_temp = f4_min;
    }
    else
    {
        /* Do nothing */
    }

    return f4_temp;
}                                      /* End of function rm_motor_180_control_sensorless_limitf() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_limitf_h
 * Description   : Limit with max limit value and minimum limit value
 * Arguments     : f4_value - Target value, f4_max - Max limit value
 * Return Value  : limited target value
 **********************************************************************************************************************/
static float rm_motor_180_control_sensorless_limitf_h (float f4_value, float f4_max)
{
    float f4_temp;
    f4_temp = f4_value;

    if (f4_value > f4_max)
    {
        f4_temp = f4_max;
    }

    return f4_temp;
}                                      /* End of function rm_motor_180_control_sensorless_limitf_h() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_limitf_l
 * Description   : Limit with minimum limit value
 * Arguments     : f4_value - Target value, f4_min - Minimum limit value
 * Return Value  : limited target value
 **********************************************************************************************************************/
static float rm_motor_180_control_sensorless_limitf_l (float f4_value, float f4_min)
{
    float f4_temp;
    f4_temp = f4_value;

    if (f4_value < f4_min)
    {
        f4_temp = f4_min;
    }

    return f4_temp;
}                                      /* End of function rm_motor_180_control_sensorless_limitf_l() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_limitf_abs
 * Description   : Limit a value to +/- f4_limit_value (symmetric clamp)
 * Arguments     : f4_value - Target value, f4_limit_value - Absolute limit
 * Return Value  : limited value
 **********************************************************************************************************************/
static float rm_motor_180_control_sensorless_limitf_abs (float f4_value, float f4_limit_value)
{
    float f4_limited_value = f4_value;

    if (fabsf(f4_value) > f4_limit_value)
    {
        f4_limited_value = copysignf(f4_limit_value, f4_value);
    }

    return f4_limited_value;
}                                      /* End of function rm_motor_180_control_sensorless_limitf_abs() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_pi_ctrl
 * Description   : Speed PI control. Output = voltage magnitude reference [V].
 * Arguments     : p_ctrl - pointer to sensorless control instance
 * Return Value  : PI control output value [V]
 **********************************************************************************************************************/
static float rm_motor_180_control_sensorless_pi_ctrl (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    float f4_err    = p_ctrl->f4_pi_ctrl_err;
    float f4_kp     = p_ctrl->p_cfg->f4_pi_ctrl_kp;
    float f4_ki     = p_ctrl->p_cfg->f4_pi_ctrl_ki;
    float f4_refi   = p_ctrl->f4_pi_ctrl_refi;
    float f4_ilimit = p_ctrl->p_cfg->f4_pi_ctrl_ilimit;
    float f4_refp;

    /* Proportional part */
    f4_refp = f4_err * f4_kp;

    /* Integral part (with limit) */
    f4_refi                += f4_err * f4_ki;
    f4_refi                 = rm_motor_180_control_sensorless_limitf_abs(f4_refi, f4_ilimit);
    p_ctrl->f4_pi_ctrl_refi = f4_refi;

    /* PI output */
    return f4_refp + f4_refi;
}                                      /* End of function rm_motor_180_control_sensorless_pi_ctrl() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_obs_gain_calc
 * Description   : Compute the (time-invariant) BEMF observer & PLL gains from the motor electrical
 *                 parameters, the observer/PLL design constants and the control period. Call once at Open().
 *                 Formulas are identical to the rm_motor_estimate library (ported inline).
 * Arguments     : p_ctrl - pointer to sensorless control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_obs_gain_calc (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_dt = p_extended_cfg->f4_adc_period_s;
    float f4_r  = p_ctrl->p_cfg->motor_param.f4_motor_r;
    float f4_ld = p_ctrl->p_cfg->motor_param.f4_motor_ld;
    float f4_lq = p_ctrl->p_cfg->motor_param.f4_motor_lq;
    float f4_omega;
    float f4_omega2;
    float f4_t0;

    p_ctrl->f4_obs_dt = f4_dt;

    /* BEMF observer gains: k1 = 2*zeta*wn - R/L ; k2 = wn^2 * L */
    f4_omega  = MOTOR_180_CONTROL_SENSORLESS_TWOPI * p_extended_cfg->f4_obs_omega_hz;
    f4_omega2 = f4_omega * f4_omega;

    p_ctrl->f4_obs_k1_d = (2.0F * p_extended_cfg->f4_obs_zeta * f4_omega) - (f4_r / f4_ld);
    p_ctrl->f4_obs_k2_d = f4_omega2 * f4_ld;
    p_ctrl->f4_obs_k1_q = (2.0F * p_extended_cfg->f4_obs_zeta * f4_omega) - (f4_r / f4_lq);
    p_ctrl->f4_obs_k2_q = f4_omega2 * f4_lq;

    p_ctrl->f4_obs_dest_limit = p_extended_cfg->f4_mtr_i_nominal * MOTOR_180_CONTROL_SENSORLESS_SQRT3 * 3.0F;

    /* PLL gains: kp = 2*zeta*wn ; ki = wn^2 * dt */
    f4_t0             = MOTOR_180_CONTROL_SENSORLESS_TWOPI * p_extended_cfg->f4_pll_omega_hz;
    p_ctrl->f4_pll_kp = 2.0F * f4_t0 * p_extended_cfg->f4_pll_zeta;
    p_ctrl->f4_pll_ki = (f4_t0 * f4_t0) * f4_dt;
}                                      /* End of function rm_motor_180_control_sensorless_obs_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_current_to_dq
 * Description   : Transform measured phase currents to the dq frame at the estimated angle.
 *                 Clarke (amplitude-invariant, inverse of the modulation's inverse-Clarke) then
 *                 Park (inverse of the modulation's inverse-Park, Vd=0/Vq convention):
 *                   ialpha = iu ; ibeta = (iv - iw)/sqrt3 = -(iu + 2*iw)/sqrt3   [iv = -(iu+iw)]
 *                   id =  ialpha*cos(theta) + ibeta*sin(theta)
 *                   iq = -ialpha*sin(theta) + ibeta*cos(theta)
 * Arguments     : p_ctrl - pointer to sensorless control instance
 *               : f4_iu  - measured U-phase current [A]
 *               : f4_iw  - measured W-phase current [A]
 * Return Value  : None (writes p_ctrl->f4_id, f4_iq)
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_current_to_dq (motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                           float                                          f4_iu,
                                                           float                                          f4_iw)
{
    float f4_cos    = cosf(p_ctrl->f4_angle_rad);
    float f4_sin    = sinf(p_ctrl->f4_angle_rad);
    float f4_ialpha = f4_iu;
    float f4_ibeta  = -(f4_iu + (2.0F * f4_iw)) / MOTOR_180_CONTROL_SENSORLESS_SQRT3;

    p_ctrl->f4_id = (f4_ialpha * f4_cos) + (f4_ibeta * f4_sin);
    p_ctrl->f4_iq = (-f4_ialpha * f4_sin) + (f4_ibeta * f4_cos);
}                                      /* End of function rm_motor_180_control_sensorless_current_to_dq */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_bemf_observer
 * Description   : dq voltage-disturbance (BEMF) observer. Estimates the d/q disturbance voltages
 *                 (f4_obs_dest_d/q) from the applied voltage reference (Vd=0, Vq=f4_v_ref) and the
 *                 measured dq currents. Ported inline from rm_motor_estimate_bemf_observer().
 * Arguments     : p_ctrl - pointer to sensorless control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_bemf_observer (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    float f4_dt = p_ctrl->f4_obs_dt;
    float f4_r  = p_ctrl->p_cfg->motor_param.f4_motor_r; /* motor params from cfg */
    float f4_ld = p_ctrl->p_cfg->motor_param.f4_motor_ld;
    float f4_lq = p_ctrl->p_cfg->motor_param.f4_motor_lq;
    float f4_temp;
    float f4_i_est;

    /* ---- d-axis (Vd = 0) ---- */
    f4_i_est              = p_ctrl->f4_obs_id_est;
    f4_temp               = (p_ctrl->f4_obs_id_pre - f4_i_est) * (f4_ld * p_ctrl->f4_obs_k1_d);
    f4_temp              -= (f4_i_est * f4_r);
    f4_temp              += (0.0F + p_ctrl->f4_obs_dest_d);
    f4_temp              *= (f4_dt / f4_ld);
    f4_temp              += f4_i_est;
    f4_temp               = rm_motor_180_control_sensorless_limitf_abs(f4_temp, p_ctrl->f4_obs_dest_limit);
    p_ctrl->f4_obs_id_est = f4_temp;

    p_ctrl->f4_obs_dest_d = ((p_ctrl->f4_id - f4_temp) * (p_ctrl->f4_obs_k2_d * f4_dt)) + p_ctrl->f4_obs_dest_d;
    p_ctrl->f4_obs_id_pre = p_ctrl->f4_id;

    /* ---- q-axis (Vq = f4_v_ref) ---- */
    f4_i_est              = p_ctrl->f4_obs_iq_est;
    f4_temp               = (p_ctrl->f4_obs_iq_pre - f4_i_est) * (f4_lq * p_ctrl->f4_obs_k1_q);
    f4_temp              -= (f4_i_est * f4_r);
    f4_temp              += (p_ctrl->f4_v_ref + p_ctrl->f4_obs_dest_q);
    f4_temp              *= (f4_dt / f4_lq);
    f4_temp              += f4_i_est;
    f4_temp               = rm_motor_180_control_sensorless_limitf_abs(f4_temp, p_ctrl->f4_obs_dest_limit);
    p_ctrl->f4_obs_iq_est = f4_temp;

    p_ctrl->f4_obs_dest_q = ((p_ctrl->f4_iq - f4_temp) * (p_ctrl->f4_obs_k2_q * f4_dt)) + p_ctrl->f4_obs_dest_q;
    p_ctrl->f4_obs_iq_pre = p_ctrl->f4_iq;
}                                      /* End of function rm_motor_180_control_sensorless_bemf_observer */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_angle_integrate
 * Description   : Integrate the estimated electrical angle by a signed speed: theta += speed*Ts, wrap [0, 2pi).
 * Arguments     : p_ctrl       - pointer to sensorless control instance
 *               : f4_speed_rad - signed electrical speed [rad/s]
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_angle_integrate (motor_180_control_sensorless_instance_ctrl_t * p_ctrl,
                                                             float                                          f4_speed_rad)
{
    p_ctrl->f4_angle_rad += f4_speed_rad * p_ctrl->f4_obs_dt;

    /* Wrap angle to [0, 2pi) */
    if (p_ctrl->f4_angle_rad >= MOTOR_180_CONTROL_SENSORLESS_TWOPI)
    {
        p_ctrl->f4_angle_rad -= MOTOR_180_CONTROL_SENSORLESS_TWOPI;
    }

    if (p_ctrl->f4_angle_rad < 0.0F)
    {
        p_ctrl->f4_angle_rad += MOTOR_180_CONTROL_SENSORLESS_TWOPI;
    }
}                                      /* End of function rm_motor_180_control_sensorless_angle_integrate */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_angle_speed_update
 * Description   : Compute the BEMF phase error, run the PLL (closed loop) or pass through the commanded
 *                 speed (open loop), then integrate the estimated angle. Ported inline from
 *                 rm_motor_estimate AngleSpeedGet() + speed_pll().
 * Arguments     : p_ctrl - pointer to sensorless control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_angle_speed_update (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_ed;
    float f4_eq;
    float f4_pe;
    float f4_signed_ref;
    float f4_t0;
    float f4_est_speed;

    /* Estimated BEMF from the observed disturbance and the previous speed estimate */
    f4_ed = (p_ctrl->f4_speed_rad * (p_ctrl->p_cfg->motor_param.f4_motor_lq * p_ctrl->f4_iq)) - p_ctrl->f4_obs_dest_d;
    f4_eq = (p_ctrl->f4_speed_rad * (-p_ctrl->p_cfg->motor_param.f4_motor_ld * p_ctrl->f4_id)) - p_ctrl->f4_obs_dest_q;

    /* Phase error uses atan2f(ed, eq) for full-quadrant handling and safe eq == 0 behavior. */
    f4_pe = atan2f(f4_ed, f4_eq);
    if (f4_pe != f4_pe)
    {
        f4_pe = 0.0F;
    }

    p_ctrl->f4_ed            = f4_ed;
    p_ctrl->f4_eq            = f4_eq;
    p_ctrl->f4_phase_err_rad = f4_pe;

    /* Signed speed reference: forward (CW) positive, reverse (CCW) negative */
    f4_signed_ref = (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_ctrl->direction) ?
                    p_ctrl->f4_ref_speed_rad_ctrl : -p_ctrl->f4_ref_speed_rad_ctrl;

    if (0U == p_ctrl->u1_flg_closed_loop)
    {
        /* Pure open-loop (not used by CLOSEDLOOP_BEMF DRIVE; kept for completeness):
         * estimated speed follows the command; arm the PLL seed. */
        p_ctrl->u1_flg_pll_start = 1U;
        p_ctrl->u1_using_est     = 0U;
        p_ctrl->f4_speed_rad     = f4_signed_ref;
        rm_motor_180_control_sensorless_angle_integrate(p_ctrl, p_ctrl->f4_speed_rad);

        return;
    }

    /* Closed-loop: run the PLL, then blend with a forced pseudo-speed at low BEMF */

    /* Seed PLL integrator + pseudo-speed with the commanded speed on the first step (bumpless) */
    if (0U != p_ctrl->u1_flg_pll_start)
    {
        p_ctrl->f4_pll_i_speed      = f4_signed_ref;
        p_ctrl->f4_pseudo_speed_rad = p_ctrl->f4_ref_speed_rad_ctrl; /* magnitude */
        p_ctrl->u1_flg_pll_start    = 0U;
    }

    /* PLL: drive the phase error to zero -> estimated electrical speed */
    f4_t0 = -f4_pe;
    p_ctrl->f4_pll_i_speed += (f4_t0 * p_ctrl->f4_pll_ki);
    f4_est_speed            = (f4_t0 * p_ctrl->f4_pll_kp) + p_ctrl->f4_pll_i_speed;

    /* Pseudo-speed blend (auto open-loop <-> closed-loop):
     * While the estimated speed is below the startup threshold the BEMF is too small to trust,
     * so the angle is driven by a forced pseudo-speed ramped toward the commanded speed (forced
     * commutation). Once |omega_est| rises above the threshold, the PLL estimate takes over.
     * The pseudo-speed tracks |omega_est| while estimating so a later fallback is bumpless. */
    if (fabsf(f4_est_speed) < p_extended_cfg->f4_startup_speed_threshold_rad)
    {
        /* Ramp pseudo-speed magnitude toward the commanded magnitude */
        p_ctrl->f4_pseudo_speed_rad += p_extended_cfg->f4_pseudo_speed_step_rad;
        if (p_ctrl->f4_pseudo_speed_rad > p_ctrl->f4_ref_speed_rad_ctrl)
        {
            p_ctrl->f4_pseudo_speed_rad = p_ctrl->f4_ref_speed_rad_ctrl;
        }

        p_ctrl->f4_speed_rad = (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_ctrl->direction) ?
                               p_ctrl->f4_pseudo_speed_rad : -p_ctrl->f4_pseudo_speed_rad;
        p_ctrl->u1_using_est = 0U;
    }
    else
    {
        /* Trust the PLL estimate; keep pseudo-speed synced for a bumpless fallback */
        p_ctrl->f4_pseudo_speed_rad = fabsf(f4_est_speed);
        p_ctrl->f4_speed_rad        = f4_est_speed;
        p_ctrl->u1_using_est        = 1U;
    }

    /* Integrate the electrical angle from the selected (signed) speed */
    rm_motor_180_control_sensorless_angle_integrate(p_ctrl, p_ctrl->f4_speed_rad);
}                                      /* End of function rm_motor_180_control_sensorless_angle_speed_update */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_sensorless_diverge_detect
 * Description   : Loss-of-sync detection. If the estimated phase error stays above the configured limit
 *                 (f4_phase_err_limit) for a sustained number of cycles, set pattern_error_flag.
 *                 Suppressed at very low speed (startup transient).
 * Arguments     : p_ctrl - pointer to sensorless control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_sensorless_diverge_detect (motor_180_control_sensorless_instance_ctrl_t * p_ctrl)
{
    motor_180_control_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_limit = p_extended_cfg->f4_phase_err_limit;

    /* Only meaningful when actually tracking with the PLL estimate. While forced (open-loop
     * or the low-BEMF pseudo-speed region) the phase error may legitimately be large, so do
     * not flag divergence. */
    if ((0U == p_ctrl->u1_flg_closed_loop) || (0U == p_ctrl->u1_using_est))
    {
        p_ctrl->u4_diverge_cnt     = 0U;
        p_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR;

        return;
    }

    /* Fall back to a safe default if the limit is not configured */
    if (f4_limit <= 0.0F)
    {
        f4_limit = MOTOR_180_SENSORLESS_PHASE_ERR_LIMIT_DEF;
    }

    /* Suppress during the low-speed startup transient (BEMF too small to be reliable) */
    if (p_ctrl->f4_ref_speed_rad_ctrl < MOTOR_180_SENSORLESS_MIN_SPEED_RAD)
    {
        p_ctrl->u4_diverge_cnt     = 0U;
        p_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR;

        return;
    }

    if (fabsf(p_ctrl->f4_phase_err_rad) > f4_limit)
    {
        p_ctrl->u4_diverge_cnt++;

        if (p_ctrl->u4_diverge_cnt > p_extended_cfg->u4_diverge_cnt_limit)
        {
            p_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_SET;
        }
    }
    else
    {
        p_ctrl->u4_diverge_cnt     = 0U;
        p_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR;
    }
}                                      /* End of function rm_motor_180_control_sensorless_diverge_detect */
