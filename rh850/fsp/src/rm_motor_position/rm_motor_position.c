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
#include "rm_motor_position.h"         /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_motor_position_library.h"
#include "bsp_api.h"
#include "bsp_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void  motor_position_control_init(motor_position_variables_t * st_pc);
static void  motor_position_set_reference_position(motor_position_variables_t * st_pc, int16_t s2_ref_position_deg);
static float motor_position_p_ctrl(motor_position_variables_t             * st_pc, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                   const motor_position_motor_parameter_t * st_motor,
                                   float                                    f4_pos_err_rad);
static float motor_position_speed_feedforward(motor_position_instance_ctrl_t * const p_instance_ctrl,
                                              float                                  f4_speed_ff_rad,
                                              float                                  f4_speed_ref_calc_rad,
                                              unsigned short                         u2_mtr_pp);
static float motor_position_deadband_set(motor_position_instance_ctrl_t * const p_instance_ctrl, float f4_dead_band);

/* For position profiling */
static void motor_position_profiling_init(motor_position_profiling_t               * st_pf,
                                          const motor_position_profiling_setting_t * setting);
static void  motor_position_profiling_reset(motor_position_profiling_t * st_pf);
static float motor_position_speed_profile_feed_forward(motor_position_profiling_t * st_pf);
static float motor_position_profile(motor_position_instance_ctrl_t * const p_instance_ctrl);
static float motor_position_triangle(motor_position_profiling_t * st_pf);
static float motor_position_trapezoid(motor_position_profiling_t * st_pf);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_position_api_t g_motor_position_on_motor_position = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                         = RM_MOTOR_POSITION_Open,     /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                        = RM_MOTOR_POSITION_Close,
    .reset                        = RM_MOTOR_POSITION_Reset,
    .positionGet                  = RM_MOTOR_POSITION_PositionGet,
    .positionSet                  = RM_MOTOR_POSITION_PositionSet,
    .positionReferenceSet         = RM_MOTOR_POSITION_PositionReferenceSet,
    .controlModeSet               = RM_MOTOR_POSITION_ControlModeSet,
    .positionControl              = RM_MOTOR_POSITION_PositionControl,
    .ipdSpeedPControl             = RM_MOTOR_POSITION_IpdSpeedPControl,
    .speedReferencePControlGet    = RM_MOTOR_POSITION_SpeedReferencePControlGet, /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
    .speedReferenceIpdControlGet  = RM_MOTOR_POSITION_SpeedReferenceIpdControlGet,
    .speedReferenceFeedforwardGet = RM_MOTOR_POSITION_SpeedReferenceFeedforwardGet,
    .infoGet                      = RM_MOTOR_POSITION_InfoGet,
    .parameterUpdate              = RM_MOTOR_POSITION_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_POSITION
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Motor Position Module. Implements @ref motor_position_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor Position Module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_Open (motor_position_ctrl_t * const p_ctrl, motor_position_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;           /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif
    motor_position_extended_cfg_t const * p_extended_cfg = (motor_position_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    FSP_ERROR_RETURN(MOTOR_POSITION_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->st_variable.f4_pos_rad = 0.0F;
    motor_position_control_init(&(p_instance_ctrl->st_variable));
    motor_position_ipd_ctrl_init(&(p_instance_ctrl->st_ipd), p_extended_cfg->ipd_lpf, &(p_extended_cfg->st_ipd_design));
    motor_position_profiling_init(&(p_instance_ctrl->st_profiling), &(p_extended_cfg->st_profiling_set));

    p_instance_ctrl->st_variable.f4_pos_kp = MOTOR_POSITION_TWOPI * p_extended_cfg->f_pos_omega;

    motor_position_ipd_ctrl_gain_calc(&(p_extended_cfg->st_motor),
                                      &(p_instance_ctrl->st_ipd),
                                      p_extended_cfg->f_pos_omega,
                                      p_extended_cfg->f_speed_ctrl_period);

    /* Mark driver as open */
    p_instance_ctrl->open = MOTOR_POSITION_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Motor Position Module. Implements @ref motor_position_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_Close (motor_position_ctrl_t * const p_ctrl)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->st_variable.f4_pos_rad = 0.0F;
    motor_position_control_init(&(p_instance_ctrl->st_variable));
    motor_position_ipd_ctrl_reset(&(p_instance_ctrl->st_ipd));
    motor_position_profiling_reset(&(p_instance_ctrl->st_profiling));

    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset the variables of Motor Position Module. Implements @ref motor_position_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_Reset (motor_position_ctrl_t * const p_ctrl)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_position_control_init(&(p_instance_ctrl->st_variable));
    motor_position_ipd_ctrl_reset(&(p_instance_ctrl->st_ipd));
    motor_position_profiling_reset(&(p_instance_ctrl->st_profiling));

    p_instance_ctrl->e_ctrl_mode = MOTOR_POSITION_CTRL_MODE_TRAPEZOID;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Rotor Position Data [degree]. Implements @ref motor_position_api_t::positionGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_PositionGet (motor_position_ctrl_t * const p_ctrl, int16_t * const p_position) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;    /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_POSITION_ERROR_RETURN(NULL != p_position, FSP_ERR_INVALID_ARGUMENT);
#endif

    float f4_position = p_instance_ctrl->st_variable.f4_pos_rad * MOTOR_POSITION_360_TWOPI;
    *p_position = (int16_t) (f4_position);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Data from Encoder [radian]. Implements @ref motor_position_api_t::positionSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_PositionSet (motor_position_ctrl_t * const p_ctrl, float const position_rad)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->st_variable.f4_pos_rad = position_rad;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Reference Data [degree]. Implements @ref motor_position_api_t::positionReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_PositionReferenceSet (motor_position_ctrl_t * const p_ctrl,
                                                  int16_t const                 position_reference_deg)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_position_set_reference_position(&(p_instance_ctrl->st_variable), position_reference_deg);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Control Mode. Implements @ref motor_position_api_t::controlModeSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_ControlModeSet (motor_position_ctrl_t * const p_ctrl, motor_position_ctrl_mode_t const mode)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->e_ctrl_mode = mode;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates internal position reference.(Main process of Position Control) Implements @ref motor_position_api_t::positionControl
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_PositionControl (motor_position_ctrl_t * const p_ctrl)
{
    float f_temp;
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    switch (p_instance_ctrl->e_ctrl_mode)
    {
        /* For speed control mode */
        case MOTOR_POSITION_CTRL_MODE_CONSTANT:
        {
            /* Position zero constant */
            p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl = 0.0F;
            break;
        }

        /* For postion control mode */
        case MOTOR_POSITION_CTRL_MODE_TRAPEZOID:
        {
            /* Check reference position update */
            f_temp = p_instance_ctrl->st_variable.f4_ref_pos_pre_rad - p_instance_ctrl->st_variable.f4_ref_pos_rad;
            if ((f_temp > 0.0F) || (f_temp < 0.0F))
            {
                p_instance_ctrl->st_profiling.f4_pos_st_rad     = p_instance_ctrl->st_variable.f4_ref_pos_pre_rad;
                p_instance_ctrl->st_profiling.f4_pos_ed_rad     = p_instance_ctrl->st_variable.f4_ref_pos_rad;
                p_instance_ctrl->st_variable.f4_ref_pos_pre_rad = p_instance_ctrl->st_variable.f4_ref_pos_rad;
            }

            p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl =
                motor_position_profile(p_instance_ctrl);
            break;
        }

        /* For postion control mode */
        case MOTOR_POSITION_CTRL_MODE_STEP:
        {
            p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl = p_instance_ctrl->st_variable.f4_ref_pos_rad;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates the q-axis current reference by P control. Implements @ref motor_position_api_t::ipdSpeedPControl
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_IpdSpeedPControl (motor_position_ctrl_t * const p_ctrl,
                                              float const                   ref_speed_rad,
                                              float const                   speed_rad,
                                              float * const                 p_iq_ref)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_POSITION_ERROR_RETURN(NULL != p_iq_ref, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_iq_ref = motor_position_ipd_speed_p_ctrl(&(p_instance_ctrl->st_ipd), ref_speed_rad, speed_rad);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Reference by P Control. Implements @ref motor_position_api_t::speedReferencePControlGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_SpeedReferencePControlGet (motor_position_ctrl_t * const p_ctrl, float * const p_speed_ref)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_POSITION_ERROR_RETURN(NULL != p_speed_ref, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_position_extended_cfg_t const * p_extended_cfg =
        (motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->st_variable.f4_pos_err_rad =
        p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl - p_instance_ctrl->st_variable.f4_pos_rad;

    p_instance_ctrl->st_variable.f4_pos_err_rad =
        motor_position_deadband_set(p_instance_ctrl, p_instance_ctrl->st_variable.f4_pos_err_rad);
    *p_speed_ref = motor_position_p_ctrl(&(p_instance_ctrl->st_variable),
                                         &(p_extended_cfg->st_motor),
                                         p_instance_ctrl->st_variable.f4_pos_err_rad);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Reference by IPD Control. Implements @ref motor_position_api_t::speedReferenceIpdControlGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_SpeedReferenceIpdControlGet (motor_position_ctrl_t * const p_ctrl,
                                                         float const                   max_speed_rad,
                                                         float * const                 p_speed_ref)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_POSITION_ERROR_RETURN(NULL != p_speed_ref, FSP_ERR_INVALID_ARGUMENT);
#endif
    motor_position_extended_cfg_t const * p_extended_cfg =
        (motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->st_variable.f4_pos_err_rad =
        motor_position_ipd_error_calc(&(p_instance_ctrl->st_ipd),
                                      p_instance_ctrl->st_variable.f4_pos_rad,
                                      p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl);
    p_instance_ctrl->st_variable.f4_pos_err_rad =
        motor_position_deadband_set(p_instance_ctrl, p_instance_ctrl->st_variable.f4_pos_err_rad);
    *p_speed_ref = motor_position_ipd_ctrl(&(p_instance_ctrl->st_ipd),
                                           &(p_extended_cfg->st_motor),
                                           p_instance_ctrl->st_variable.f4_pos_err_rad,
                                           max_speed_rad);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Reference by Feedforward. Implements @ref motor_position_api_t::speedReferenceFeedforwardGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_SpeedReferenceFeedforwardGet (motor_position_ctrl_t * const p_ctrl,
                                                          float * const                 p_speed_ref)
{
    float f4_speed_ff_rad = 0.0F;
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_POSITION_ERROR_RETURN(NULL != p_speed_ref, FSP_ERR_INVALID_ARGUMENT);
#endif
    motor_position_extended_cfg_t const * p_extended_cfg =
        (motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    float f_temp_speed_ref = *p_speed_ref;

    f4_speed_ff_rad = motor_position_speed_profile_feed_forward(&(p_instance_ctrl->st_profiling));
    *p_speed_ref    = motor_position_speed_feedforward(p_instance_ctrl,
                                                       f4_speed_ff_rad,
                                                       f_temp_speed_ref,
                                                       p_extended_cfg->st_motor.u2_mtr_pp);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get position information.
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_InfoGet (motor_position_ctrl_t * const p_ctrl, motor_position_info_t * const p_info)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_POSITION_ERROR_RETURN(NULL != p_info, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_info->u1_state_position_profile = p_instance_ctrl->st_profiling.u1_state_pos_pf;

    /* Calculation position in degree */
    float f4_position_degree = p_instance_ctrl->st_variable.f4_pos_rad * MOTOR_POSITION_360_TWOPI;
    p_info->s2_position_degree = (int16_t) (f4_position_degree);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Position Control Calculation. Implements @ref motor_position_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_POSITION_ParameterUpdate (motor_position_ctrl_t * const      p_ctrl,
                                             motor_position_cfg_t const * const p_cfg)
{
    motor_position_instance_ctrl_t * const p_instance_ctrl = (motor_position_instance_ctrl_t *) p_ctrl;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MOTOR_POSITION_ERROR_RETURN(MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_position_extended_cfg_t const * p_extended_cfg = (motor_position_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(0.0F <= p_extended_cfg->f_speed_ctrl_period, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->st_variable.f4_pos_kp = MOTOR_POSITION_TWOPI * p_extended_cfg->f_pos_omega;

    motor_position_ipd_ctrl_init(&(p_instance_ctrl->st_ipd), p_extended_cfg->ipd_lpf, &(p_extended_cfg->st_ipd_design));
    motor_position_ipd_ctrl_gain_calc(&(p_extended_cfg->st_motor),
                                      &(p_instance_ctrl->st_ipd),
                                      p_extended_cfg->f_pos_omega,
                                      p_extended_cfg->f_speed_ctrl_period);
    motor_position_profiling_init(&(p_instance_ctrl->st_profiling), &(p_extended_cfg->st_profiling_set));

    p_instance_ctrl->p_cfg = p_cfg;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_POSITION)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : motor_position_control_init
 * Description   : Initialize variables when motor position control init
 * Arguments     : st_pc               - position control structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_position_control_init (motor_position_variables_t * st_pc)
{
    /* position control */
    st_pc->f4_pos_rad          = 0.0F;
    st_pc->f4_pos_err_rad      = 0.0F;
    st_pc->f4_ref_pos_rad      = 0.0F;
    st_pc->f4_ref_pos_pre_rad  = 0.0F;
    st_pc->f4_ref_pos_rad_ctrl = 0.0F;
    st_pc->f4_speed_ff_rad     = 0.0F;
}                                      /* End of function motor_position_control_init */

/***********************************************************************************************************************
 * Function Name : motor_position_set_reference_position
 * Description   : Set position reference
 * Arguments     : st_pc               - position control structure (pointer)
 *                 s2_ref_position_deg - position reference [degree]
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_position_set_reference_position (motor_position_variables_t * st_pc, int16_t s2_ref_position_deg)
{
    st_pc->f4_ref_pos_rad = (float) s2_ref_position_deg * MOTOR_POSITION_TWOPI_360;
    if (MOTOR_POSITION_LIMIT <= st_pc->f4_ref_pos_rad)
    {
        /* Maximum 32767 degree */
        st_pc->f4_ref_pos_rad = MOTOR_POSITION_LIMIT;
    }
    else if (-(MOTOR_POSITION_LIMIT + MOTOR_POSITION_TWOPI_360) >= st_pc->f4_ref_pos_rad)
    {
        /* Maximum -32768 degree */
        st_pc->f4_ref_pos_rad = -(MOTOR_POSITION_LIMIT + MOTOR_POSITION_TWOPI_360);
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function motor_position_set_reference_position */

/***********************************************************************************************************************
 * Function Name : motor_position_p_ctrl
 * Description   : Position Proportional control
 * Arguments     : st_pc          - position control structure (pointer)
 *               : st_motor       - motor parameter structure (pointer)
 *               : f4_pos_err_rad - position error [rad]
 * Return Value  : Speed reference [rad/s]
 **********************************************************************************************************************/
static float motor_position_p_ctrl (motor_position_variables_t             * st_pc,
                                    const motor_position_motor_parameter_t * st_motor,
                                    float                                    f4_pos_err_rad)
{
    float f4_speed_ref_calc_rad;

    f4_speed_ref_calc_rad = f4_pos_err_rad * st_pc->f4_pos_kp * (float) st_motor->u2_mtr_pp;

    return f4_speed_ref_calc_rad;
}                                      /* End of function motor_position_p_ctrl */

/***********************************************************************************************************************
 * Function Name : motor_position_speed_feedforward
 * Description   : speed feed-forword control
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 *                 f4_speed_ff_rad - feed forwarded speed [rad/s]
 *                 f4_ref_calc_rad - current speed reference [rad/s]
 *                 u2_mtr_pp       - Motor Pole Pairs
 * Return Value  : Speed reference [rad/s]
 **********************************************************************************************************************/
static float motor_position_speed_feedforward (motor_position_instance_ctrl_t * const p_instance_ctrl,
                                               float                                  f4_speed_ff_rad,
                                               float                                  f4_speed_ref_calc_rad,
                                               unsigned short                         u2_mtr_pp)
{
    float f4_temp0  = 0.0F;
    float speed_val = f4_speed_ref_calc_rad;
    motor_position_extended_cfg_t const * p_extended_cfg =
        (motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Speed feed-forward control */
    p_instance_ctrl->st_variable.f4_speed_ff_rad = f4_speed_ff_rad;
    f4_temp0 = p_extended_cfg->f_speed_ff_ratio * p_instance_ctrl->st_variable.f4_speed_ff_rad *
               (float) u2_mtr_pp;
    speed_val += f4_temp0;

    return speed_val;
}                                      /* End of function motor_position_speed_feedforward */

/***********************************************************************************************************************
 * Function Name : motor_position_deadband_set
 * Description   : Set position dead-band
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 *               : f4_dead_band  - Dead band
 * Return Value  : None
 **********************************************************************************************************************/
static float motor_position_deadband_set (motor_position_instance_ctrl_t * const p_instance_ctrl, float f4_dead_band)
{
    float f4_temp0         = 0.0F;
    float f4_dead_band_val = f4_dead_band;
    motor_position_extended_cfg_t const * p_extended_cfg =
        (motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    f4_temp0 = fabsf(f4_dead_band_val);
    if (((float) p_extended_cfg->u2_pos_dead_band * p_extended_cfg->f_encd_angle_diff) >= f4_temp0)
    {
        f4_dead_band_val = 0.0F;
    }

    return f4_dead_band_val;
}                                      /* End of function motor_position_deadband_set */

/* For position profiling */

/***********************************************************************************************************************
 * Function Name : motor_position_profiling_init
 * Description   : Initialize variables when motor position profiling init
 * Arguments     : st_pf  - position profiling structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_position_profiling_init (motor_position_profiling_t               * st_pf,
                                           const motor_position_profiling_setting_t * setting)
{
    /* Initialize member of position profiling structure */
    st_pf->u1_state_pos_pf         = MOTOR_POSITION_STEADY_STATE;
    st_pf->u1_pos_ref_mode         = MOTOR_POSITION_CTRL_TRIANGLE;
    st_pf->u2_interval_time        = setting->u2_interval_time;
    st_pf->u2_interval_time_buff   = setting->u2_interval_time;
    st_pf->f4_accel_time           = setting->f4_accel_time;
    st_pf->f4_accel_time_buff      = setting->f4_accel_time;
    st_pf->f4_accel_time_inv       = 1.0F / setting->f4_accel_time;
    st_pf->f4_accel_max_speed      = setting->f4_accel_max_speed * MOTOR_POSITION_TWOPI_60;
    st_pf->f4_accel_max_speed_buff = setting->f4_accel_max_speed * MOTOR_POSITION_TWOPI_60;
    st_pf->f4_max_accel_time       = st_pf->f4_accel_max_speed / setting->f4_max_accel;

    motor_position_profiling_reset(st_pf);
}                                      /* End of function motor_position_profiling_init */

/***********************************************************************************************************************
 * Function Name : motor_position_profiling_reset
 * Description   : Reset variables when motor control
 * Arguments     : st_pf  - position profiling structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_position_profiling_reset (motor_position_profiling_t * st_pf)
{
    /* Position profiling structure */
    st_pf->f4_time_sec          = 0.0F;
    st_pf->u2_interval_time_cnt = 0U;
    st_pf->f4_pos_dt_rad        = 0.0F;
    st_pf->f4_pos_st_rad        = 0.0F;
    st_pf->f4_pos_ed_rad        = 0.0F;
    st_pf->f4_pos_dt_time_sec   = 0.0F;
}                                      /* End of function motor_position_profiling_reset */

/***********************************************************************************************************************
 * Function Name : motor_position_triangle
 * Description   : triangle profile for position reference
 *               : Acceleration does not reach the maximum speed
 *               : (f4_accel_max_ref_speed_rad * f4_accel_time) >= f4_pos_dt_rad
 * Arguments     : st_pf         - position profiling structure (pointer)
 * Return Value  : reference position
 **********************************************************************************************************************/
static float motor_position_triangle (motor_position_profiling_t * st_pf)
{
    float f4_temp0            = 0.0F;
    float f4_temp1            = 0.0F;
    float f4_temp2            = 0.0F;
    float f4_temp3            = 0.0F;
    float f4_ref_pos_rad_calc = 0.0F;

    if (st_pf->f4_time_sec <= st_pf->f4_accel_time)
    {
        f4_temp0            = st_pf->f4_time_sec * st_pf->f4_time_sec;
        f4_temp0            = st_pf->f4_accel_max_speed * f4_temp0;
        f4_temp1            = MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp0            = f4_temp0 * f4_temp1;
        f4_ref_pos_rad_calc = f4_temp0 + st_pf->f4_pos_st_rad;
    }                                  /* Rise section for triangle */
    else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) &&
             (st_pf->f4_time_sec <= (MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time)))
    {
        f4_temp0            = MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_max_speed;
        f4_temp0            = f4_temp0 * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_time_sec * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_accel_max_speed * f4_temp1;
        f4_temp2            = MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp1            = -(f4_temp1 * f4_temp2);
        f4_temp2            = st_pf->f4_pos_dt_rad * MOTOR_POSITION_PROFILE_HALF;
        f4_temp3            = st_pf->f4_accel_max_speed * st_pf->f4_accel_time;
        f4_temp3            = MOTOR_POSITION_PROFILE_MULTIPLE_THREE * f4_temp3;
        f4_temp3            = -(f4_temp3 * MOTOR_POSITION_PROFILE_HALF);
        f4_ref_pos_rad_calc = f4_temp0 + f4_temp1 + f4_temp3 + f4_temp2 + st_pf->f4_pos_st_rad;
    }                                  /* Reduce the speed */
    /* Reach the target position */
    else if (st_pf->f4_time_sec > (MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time))
    {
        st_pf->f4_pos_st_rad = st_pf->f4_pos_ed_rad;
        f4_ref_pos_rad_calc  = st_pf->f4_pos_st_rad;
    }
    else
    {
        /* Do nothing */
    }

    return f4_ref_pos_rad_calc;
}                                      /* End of function motor_position_triangle */

/***********************************************************************************************************************
 * Function Name : motor_position_trapezoid
 * Description   : trapezoid profile for position reference
 *               : Acceleration reach the maximum speed
 *               : (f4_accel_max_ref_speed_rad * f4_accel_time) <  f4_pos_dt_rad
 * Arguments     : st_pf         - position profiling structure (pointer)
 * Return Value  : reference position
 **********************************************************************************************************************/
static float motor_position_trapezoid (motor_position_profiling_t * st_pf)
{
    float f4_temp0            = 0.0F;
    float f4_temp1            = 0.0F;
    float f4_temp2            = 0.0F;
    float f4_temp3            = 0.0F;
    float f4_temp4            = 0.0F;
    float f4_temp5            = 0.0F;
    float f4_ref_pos_rad_calc = 0.0F;

    if (st_pf->f4_time_sec <= st_pf->f4_accel_time)
    {
        f4_temp0            = st_pf->f4_time_sec * st_pf->f4_time_sec;
        f4_temp0            = st_pf->f4_accel_max_speed * f4_temp0;
        f4_temp1            = MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp0            = f4_temp0 * f4_temp1;
        f4_ref_pos_rad_calc = f4_temp0 + st_pf->f4_pos_st_rad;
    }                                  /* Speed up */
    else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) && (st_pf->f4_time_sec <= st_pf->f4_pos_dt_time_sec))
    {
        f4_temp0            = st_pf->f4_accel_max_speed * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_accel_max_speed * st_pf->f4_accel_time;
        f4_temp1            = -(f4_temp1 * MOTOR_POSITION_PROFILE_HALF);
        f4_ref_pos_rad_calc = f4_temp0 + f4_temp1 + st_pf->f4_pos_st_rad;
    }                                  /* Constant speed */
    else if ((st_pf->f4_time_sec > st_pf->f4_pos_dt_time_sec) &&
             (st_pf->f4_time_sec <= (st_pf->f4_pos_dt_time_sec + st_pf->f4_accel_time)))
    {
        f4_temp0            = st_pf->f4_accel_max_speed * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_time_sec * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_accel_max_speed * f4_temp1;
        f4_temp2            = MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp1            = -(f4_temp1 * f4_temp2);
        f4_temp2            = st_pf->f4_pos_dt_rad * st_pf->f4_time_sec;
        f4_temp2            = f4_temp2 * st_pf->f4_accel_time_inv;;
        f4_temp3            = st_pf->f4_accel_max_speed * st_pf->f4_accel_time;
        f4_temp3            = -(f4_temp3 * MOTOR_POSITION_PROFILE_HALF);
        f4_temp4            = st_pf->f4_pos_dt_rad * st_pf->f4_pos_dt_rad;
        f4_temp5            = MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp4            = -(f4_temp4 * f4_temp5) / st_pf->f4_accel_max_speed;
        f4_ref_pos_rad_calc = f4_temp0 + f4_temp1 + f4_temp2 + f4_temp3 + f4_temp4 + st_pf->f4_pos_st_rad;
    }                                  /* Reduce the speed */
    else if (st_pf->f4_time_sec > (st_pf->f4_pos_dt_time_sec + st_pf->f4_accel_time))
    {
        st_pf->f4_pos_st_rad = st_pf->f4_pos_ed_rad;
        f4_ref_pos_rad_calc  = st_pf->f4_pos_st_rad;
    }                                  /* Reach the target position */
    else
    {
        /* Do nothing */
    }

    return f4_ref_pos_rad_calc;
}                                      /* End of function motor_position_trapezoid */

/***********************************************************************************************************************
 * Function Name : motor_position_speed_profile_feed_forward
 * Description   : trapezoid profile for speed feed-forward
 * Arguments     : st_pf         - position profiling structure (pointer)
 * Return Value  : reference speed (feed-forward)
 **********************************************************************************************************************/
static float motor_position_speed_profile_feed_forward (motor_position_profiling_t * st_pf)
{
    float f4_speed_ff_rad = 0.0F;
    float f4_temp0        = 0.0F;
    float f4_temp1        = 0.0F;

    /* Speed feed-forward profile for triangle*/
    if (MOTOR_POSITION_CTRL_TRIANGLE == st_pf->u1_pos_ref_mode)
    {
        if (st_pf->f4_time_sec <= st_pf->f4_accel_time)
        {
            f4_speed_ff_rad = (st_pf->f4_accel_max_speed * st_pf->f4_time_sec) * st_pf->f4_accel_time_inv;
        }
        else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) &&
                 (st_pf->f4_time_sec <= (MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time)))
        {
            f4_temp0        = (st_pf->f4_accel_max_speed * st_pf->f4_time_sec) * st_pf->f4_accel_time_inv;
            f4_speed_ff_rad = (MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_max_speed) - f4_temp0;
        }
        else if (st_pf->f4_time_sec > (MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time))
        {
            f4_speed_ff_rad = 0.0F;
        }
        else
        {
            /* Do nothing */
        }
    }
    /* Speed feed-forward profile for trapezoidal*/
    else if (MOTOR_POSITION_CTRL_TRAPEZOIDAL == st_pf->u1_pos_ref_mode)
    {
        if (st_pf->f4_time_sec <= st_pf->f4_accel_time)
        {
            f4_speed_ff_rad = (st_pf->f4_accel_max_speed * st_pf->f4_time_sec) * st_pf->f4_accel_time_inv;
        }
        else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) && (st_pf->f4_time_sec <= st_pf->f4_pos_dt_time_sec))
        {
            f4_speed_ff_rad = st_pf->f4_accel_max_speed;
        }
        else if ((st_pf->f4_time_sec > st_pf->f4_pos_dt_time_sec) &&
                 (st_pf->f4_time_sec <= (st_pf->f4_pos_dt_time_sec + st_pf->f4_accel_time)))
        {
            f4_temp0        = st_pf->f4_pos_dt_rad * st_pf->f4_accel_time_inv;
            f4_temp1        = (st_pf->f4_accel_max_speed * st_pf->f4_time_sec) * st_pf->f4_accel_time_inv;
            f4_speed_ff_rad = st_pf->f4_accel_max_speed + f4_temp0 - f4_temp1;
        }
        else if (st_pf->f4_time_sec > (st_pf->f4_pos_dt_time_sec + st_pf->f4_accel_time))
        {
            f4_speed_ff_rad = 0.0F;
        }
        else
        {
            /* Do nothing */
        }
    }
    else
    {
        /* Do nothing */
    }

    return f4_speed_ff_rad;
}                                      /* End of function motor_position_speed_profile_feed_forward */

/***********************************************************************************************************************
 * Function Name : motor_position_profile
 * Description   : position profile (trapezoid)
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : reference position
 **********************************************************************************************************************/
static float motor_position_profile (motor_position_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_temp_diff        = 0.0F;
    float f4_temp0            = 0.0F;
    float f4_ref_pos_rad_calc = 0.0F;
    motor_position_profiling_t          * st_pf    = &(p_instance_ctrl->st_profiling);
    motor_position_extended_cfg_t const * p_extend =
        (motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    f4_ref_pos_rad_calc = st_pf->f4_pos_st_rad;

    /* Position control reference state - steady state */
    if (MOTOR_POSITION_STEADY_STATE == st_pf->u1_state_pos_pf)
    {
        f4_temp_diff = st_pf->f4_pos_st_rad - st_pf->f4_pos_ed_rad;

        /* Difference in reference position check */
        if ((f4_temp_diff > 0.0F) || (f4_temp_diff < 0.0F))
        {
            /* Update variables */
            st_pf->f4_accel_max_speed = st_pf->f4_accel_max_speed_buff;
            st_pf->f4_accel_time      = st_pf->f4_accel_time_buff;
            st_pf->f4_accel_time_inv  = 1.0F / st_pf->f4_accel_time;
            st_pf->u2_interval_time   = st_pf->u2_interval_time_buff;
            st_pf->f4_time_sec        = 0.0F;
            st_pf->f4_pos_dt_rad      = st_pf->f4_pos_ed_rad - st_pf->f4_pos_st_rad;
            f4_temp0 = fabsf(st_pf->f4_pos_dt_rad);
            st_pf->f4_pos_dt_time_sec = f4_temp0 / st_pf->f4_accel_max_speed;

            /* Trapezoid mode check */
            if ((st_pf->f4_accel_time * st_pf->f4_accel_max_speed) >= f4_temp0)
            {
                st_pf->u1_pos_ref_mode    = MOTOR_POSITION_CTRL_TRIANGLE;
                st_pf->f4_accel_max_speed = st_pf->f4_pos_dt_rad * st_pf->f4_accel_time_inv;
            }
            else
            {
                st_pf->u1_pos_ref_mode    = MOTOR_POSITION_CTRL_TRAPEZOIDAL;
                st_pf->f4_accel_max_speed = copysignf(st_pf->f4_accel_max_speed, st_pf->f4_pos_dt_rad);
            }

            st_pf->u1_state_pos_pf = MOTOR_POSITION_TRANSITION_STATE;
        }
    }

    /* Position control reference state - transition state */
    if (MOTOR_POSITION_TRANSITION_STATE == st_pf->u1_state_pos_pf)
    {
        if (MOTOR_POSITION_CTRL_TRIANGLE == st_pf->u1_pos_ref_mode)
        {
            /* Profiling triangle position reference */
            f4_ref_pos_rad_calc = motor_position_triangle(st_pf);
        }
        else if (MOTOR_POSITION_CTRL_TRAPEZOIDAL == st_pf->u1_pos_ref_mode)
        {
            /* Profiling trapezoid position reference */
            f4_ref_pos_rad_calc = motor_position_trapezoid(st_pf);
        }
        else
        {
            /* Do nothing */
        }

        st_pf->f4_time_sec += p_extend->st_profiling_set.f4_timer_update_step;

        /* Reach the target position */
        f4_temp_diff = st_pf->f4_pos_st_rad - st_pf->f4_pos_ed_rad;
        if ((f4_temp_diff > 0.0F) || (f4_temp_diff < 0.0F))
        {
        }
        else
        {
            /* Transition interval time */
            if (st_pf->u2_interval_time <= st_pf->u2_interval_time_cnt)
            {
                st_pf->u2_interval_time_cnt = 0U;
                st_pf->u1_state_pos_pf      = MOTOR_POSITION_STEADY_STATE;
            }
            else
            {
                st_pf->u2_interval_time_cnt =
                    (uint16_t) (st_pf->u2_interval_time_cnt + 1U);
            }

            f4_ref_pos_rad_calc = st_pf->f4_pos_st_rad;
        }
    }

    return f4_ref_pos_rad_calc;
}                                      /* End of function motor_position_profile */
