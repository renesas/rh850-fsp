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
#include "rm_stepper_motor_position.h" /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_stepper_motor_position_library.h"
#include "bsp_api.h"
#include "bsp_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "SMPC" in ASCII, used to determine if unit is open. */
#define     STEPPER_MOTOR_POSITION_OPEN    (0x534D5043U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_stepper_motor_position_control_init(stepper_motor_position_variables_t * st_pc);
static void rm_stepper_motor_position_set_reference_position(stepper_motor_position_variables_t * st_pc,
                                                             int16_t                              s2_ref_position_deg);
static float rm_stepper_motor_position_p_ctrl(stepper_motor_position_variables_t             * st_pc, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                              const stepper_motor_position_motor_parameter_t * st_motor,
                                              float                                            f4_pos_err_rad);
static float rm_stepper_motor_position_speed_feedforward(stepper_motor_position_instance_ctrl_t * const p_instance_ctrl,
                                                         float                                          f4_speed_ff_rad,
                                                         float                                          f4_speed_ref_calc_rad,
                                                         unsigned short                                 u2_mtr_pp);
static float rm_stepper_motor_position_deadband_set(stepper_motor_position_instance_ctrl_t * const p_instance_ctrl,
                                                    float                                          f4_dead_band);

/* For Position Profiling */
static void rm_stepper_motor_position_profiling_init(stepper_motor_position_profiling_t               * st_pf,
                                                     const stepper_motor_position_profiling_setting_t * setting);
static void  rm_stepper_motor_position_profiling_reset(stepper_motor_position_profiling_t * st_pf);
static float rm_stepper_motor_position_speed_profile_feed_forward(stepper_motor_position_profiling_t * st_pf);
static float rm_stepper_motor_position_profile(stepper_motor_position_instance_ctrl_t * const p_instance_ctrl);
static float rm_stepper_motor_position_triangle(stepper_motor_position_profiling_t * st_pf);
static float rm_stepper_motor_position_trapezoid(stepper_motor_position_profiling_t * st_pf);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

const stepper_motor_position_api_t g_stepper_motor_position_on_stepper_motor_position = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                         = RM_STEPPER_MOTOR_POSITION_Open,                     /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                        = RM_STEPPER_MOTOR_POSITION_Close,
    .reset                        = RM_STEPPER_MOTOR_POSITION_Reset,
    .positionGet                  = RM_STEPPER_MOTOR_POSITION_PositionGet,
    .positionSet                  = RM_STEPPER_MOTOR_POSITION_PositionSet,
    .positionReferenceSet         = RM_STEPPER_MOTOR_POSITION_PositionReferenceSet,
    .controlModeSet               = RM_STEPPER_MOTOR_POSITION_ControlModeSet,
    .positionControl              = RM_STEPPER_MOTOR_POSITION_PositionControl,
    .ipdSpeedPControl             = RM_STEPPER_MOTOR_POSITION_IpdSpeedPControl,
    .speedReferencePControlGet    = RM_STEPPER_MOTOR_POSITION_SpeedReferencePControlGet,
    .speedReferenceIpdControlGet  = RM_STEPPER_MOTOR_POSITION_SpeedReferenceIpdControlGet,
    .speedReferenceFeedforwardGet = RM_STEPPER_MOTOR_POSITION_SpeedReferenceFeedforwardGet,
    .infoGet                      = RM_STEPPER_MOTOR_POSITION_InfoGet,
    .parameterUpdate              = RM_STEPPER_MOTOR_POSITION_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_POSITION
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open and configure the Stepper Motor Position Module. Implements @ref stepper_motor_position_api_t::open.
 *
 * @retval FSP_SUCCESS              Stepper Motor Position Module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_Open (stepper_motor_position_ctrl_t * const      p_ctrl,                            /* PRQA S 1505 EOF # Advisory R-8.7 */
                                          stepper_motor_position_cfg_t const * const p_cfg)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif
    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_cfg->p_extend;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->st_variable.f4_pos_rad = 0.0F;
    rm_stepper_motor_position_control_init(&(p_instance_ctrl->st_variable));
    rm_stepper_motor_position_ipd_ctrl_init(&(p_instance_ctrl->st_ipd), p_extended_cfg->ipd_lpf,
                                            &(p_extended_cfg->st_ipd_design));
    rm_stepper_motor_position_profiling_init(&(p_instance_ctrl->st_profiling), &(p_extended_cfg->st_profiling_set));

    p_instance_ctrl->st_variable.f4_pos_kp = STEPPER_MOTOR_POSITION_TWOPI * p_extended_cfg->f_pos_omega;

    rm_stepper_motor_position_ipd_ctrl_gain_calc(&(p_extended_cfg->st_motor),
                                                 &(p_instance_ctrl->st_ipd),
                                                 p_extended_cfg->f_pos_omega,
                                                 p_extended_cfg->f_speed_ctrl_period);

    /* Mark driver as open */
    p_instance_ctrl->open = STEPPER_MOTOR_POSITION_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Disable specified Stepper Motor Position Module. Implements @ref stepper_motor_position_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_Close (stepper_motor_position_ctrl_t * const p_ctrl)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->st_variable.f4_pos_rad = 0.0F;
    rm_stepper_motor_position_control_init(&(p_instance_ctrl->st_variable));
    rm_stepper_motor_position_ipd_ctrl_reset(&(p_instance_ctrl->st_ipd));
    rm_stepper_motor_position_profiling_reset(&(p_instance_ctrl->st_profiling));

    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset the variables of Stepper Motor Position Module. Implements @ref stepper_motor_position_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_Reset (stepper_motor_position_ctrl_t * const p_ctrl)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_stepper_motor_position_control_init(&(p_instance_ctrl->st_variable));
    rm_stepper_motor_position_ipd_ctrl_reset(&(p_instance_ctrl->st_ipd));
    rm_stepper_motor_position_profiling_reset(&(p_instance_ctrl->st_profiling));

    p_instance_ctrl->e_ctrl_mode = STEPPER_MOTOR_POSITION_CTRL_MODE_TRAPEZOID;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Rotor Position Data [degree]. Implements @ref stepper_motor_position_api_t::positionGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_PositionGet (stepper_motor_position_ctrl_t * const p_ctrl,                          /* PRQA S 3673 EOF # Advisory R-8.13 */
                                                 int16_t * const                       p_position)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(NULL != p_position, FSP_ERR_INVALID_ARGUMENT);
#endif
    float f4_position = p_instance_ctrl->st_variable.f4_pos_rad * STEPPER_MOTOR_POSITION_360_TWOPI;
    *p_position = (int16_t) f4_position;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Data from Angle module [radian]. Implements @ref stepper_motor_position_api_t::positionSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_PositionSet (stepper_motor_position_ctrl_t * const p_ctrl, float const position_rad)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->st_variable.f4_pos_rad = position_rad;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Reference Data [degree]. Implements @ref stepper_motor_position_api_t::positionReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_PositionReferenceSet (stepper_motor_position_ctrl_t * const p_ctrl,
                                                          int16_t const                         position_reference_deg)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_stepper_motor_position_set_reference_position(&(p_instance_ctrl->st_variable), position_reference_deg);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Control Mode. Implements @ref stepper_motor_position_api_t::controlModeSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_ControlModeSet (stepper_motor_position_ctrl_t * const    p_ctrl,
                                                    stepper_motor_position_ctrl_mode_t const mode)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->e_ctrl_mode = mode;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates internal position reference. Implements @ref stepper_motor_position_api_t::positionControl
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_PositionControl (stepper_motor_position_ctrl_t * const p_ctrl)
{
    float f_temp;
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    switch (p_instance_ctrl->e_ctrl_mode)
    {
        /* For speed control mode */
        case STEPPER_MOTOR_POSITION_CTRL_MODE_CONSTANT:
        {
            /* position zero constant */
            p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl = 0.0F;
            break;
        }

        /* For position control mode */
        case STEPPER_MOTOR_POSITION_CTRL_MODE_TRAPEZOID:
        {
            /* check reference position update */
            f_temp = p_instance_ctrl->st_variable.f4_ref_pos_pre_rad - p_instance_ctrl->st_variable.f4_ref_pos_rad;
            if ((f_temp > 0.0F) || (f_temp < 0.0F))
            {
                p_instance_ctrl->st_profiling.f4_pos_st_rad     = p_instance_ctrl->st_variable.f4_ref_pos_pre_rad;
                p_instance_ctrl->st_profiling.f4_pos_ed_rad     = p_instance_ctrl->st_variable.f4_ref_pos_rad;
                p_instance_ctrl->st_variable.f4_ref_pos_pre_rad = p_instance_ctrl->st_variable.f4_ref_pos_rad;
            }

            p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl =
                rm_stepper_motor_position_profile(p_instance_ctrl);
            break;
        }

        /* For position control mode */
        case STEPPER_MOTOR_POSITION_CTRL_MODE_STEP:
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
 * @brief Calculate the q-axis current reference by P control. Implements @ref stepper_motor_position_api_t::ipdSpeedPControl
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_IpdSpeedPControl (stepper_motor_position_ctrl_t * const p_ctrl,
                                                      float const                           ref_speed_rad,
                                                      float const                           speed_rad,
                                                      float * const                         p_iq_ref)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(NULL != p_iq_ref, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_iq_ref = rm_stepper_motor_position_ipd_speed_p_ctrl(&(p_instance_ctrl->st_ipd), ref_speed_rad, speed_rad);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Reference by P Control. Implements @ref stepper_motor_position_api_t::speedReferencePControlGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_SpeedReferencePControlGet (stepper_motor_position_ctrl_t * const p_ctrl,
                                                               float * const                         p_speed_ref)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(NULL != p_speed_ref, FSP_ERR_INVALID_ARGUMENT);
#endif

    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->st_variable.f4_pos_err_rad =
        p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl - p_instance_ctrl->st_variable.f4_pos_rad;

    p_instance_ctrl->st_variable.f4_pos_err_rad =
        rm_stepper_motor_position_deadband_set(p_instance_ctrl, p_instance_ctrl->st_variable.f4_pos_err_rad);
    *p_speed_ref = rm_stepper_motor_position_p_ctrl(&(p_instance_ctrl->st_variable),
                                                    &(p_extended_cfg->st_motor),
                                                    p_instance_ctrl->st_variable.f4_pos_err_rad);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Reference by IPD Control. Implements @ref stepper_motor_position_api_t::speedReferenceIpdControlGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_SpeedReferenceIpdControlGet (stepper_motor_position_ctrl_t * const p_ctrl,
                                                                 float const                           max_speed_rad,
                                                                 float * const                         p_speed_ref)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(NULL != p_speed_ref, FSP_ERR_INVALID_ARGUMENT);
#endif
    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->st_variable.f4_pos_err_rad =
        rm_stepper_motor_position_ipd_error_calc(&(p_instance_ctrl->st_ipd),
                                                 p_instance_ctrl->st_variable.f4_pos_rad,
                                                 p_instance_ctrl->st_variable.f4_ref_pos_rad_ctrl);
    p_instance_ctrl->st_variable.f4_pos_err_rad =
        rm_stepper_motor_position_deadband_set(p_instance_ctrl, p_instance_ctrl->st_variable.f4_pos_err_rad);
    *p_speed_ref = rm_stepper_motor_position_ipd_ctrl(&(p_instance_ctrl->st_ipd),
                                                      &(p_extended_cfg->st_motor),
                                                      p_instance_ctrl->st_variable.f4_pos_err_rad,
                                                      max_speed_rad);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Reference by Feedforward. Implements @ref stepper_motor_position_api_t::speedReferenceFeedforwardGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_SpeedReferenceFeedforwardGet (stepper_motor_position_ctrl_t * const p_ctrl,
                                                                  float * const                         p_speed_ref)
{
    float f4_speed_ff_rad = 0.0F;
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(NULL != p_speed_ref, FSP_ERR_INVALID_ARGUMENT);
#endif
    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    float f_temp_speed_ref = *p_speed_ref;

    f4_speed_ff_rad = rm_stepper_motor_position_speed_profile_feed_forward(&(p_instance_ctrl->st_profiling));
    *p_speed_ref    = rm_stepper_motor_position_speed_feedforward(p_instance_ctrl,
                                                                  f4_speed_ff_rad,
                                                                  f_temp_speed_ref,
                                                                  p_extended_cfg->st_motor.u2_mtr_pp);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get position information. Implements @ref stepper_motor_position_api_t::infoGet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_InfoGet (stepper_motor_position_ctrl_t * const p_ctrl,
                                             stepper_motor_position_info_t * const p_info)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(NULL != p_info, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_info->u1_state_position_profile = p_instance_ctrl->st_profiling.u1_state_pos_pf;
    float f4_position_degree = p_instance_ctrl->st_variable.f4_pos_rad * STEPPER_MOTOR_POSITION_360_TWOPI;
    p_info->s2_position_degree = (int16_t) f4_position_degree;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Position Control Calculation. Implements @ref stepper_motor_position_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_POSITION_ParameterUpdate (stepper_motor_position_ctrl_t * const      p_ctrl,
                                                     stepper_motor_position_cfg_t const * const p_cfg)
{
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_position_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_POSITION_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    STEPPER_MOTOR_POSITION_ERROR_RETURN(STEPPER_MOTOR_POSITION_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->st_variable.f4_pos_kp = STEPPER_MOTOR_POSITION_TWOPI * p_extended_cfg->f_pos_omega;

    rm_stepper_motor_position_ipd_ctrl_init(&(p_instance_ctrl->st_ipd), p_extended_cfg->ipd_lpf,
                                            &(p_extended_cfg->st_ipd_design));
    rm_stepper_motor_position_ipd_ctrl_gain_calc(&(p_extended_cfg->st_motor),
                                                 &(p_instance_ctrl->st_ipd),
                                                 p_extended_cfg->f_pos_omega,
                                                 p_extended_cfg->f_speed_ctrl_period);
    rm_stepper_motor_position_profiling_init(&(p_instance_ctrl->st_profiling), &(p_extended_cfg->st_profiling_set));

    p_instance_ctrl->p_cfg = p_cfg;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_POSITION)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_control_init
 * Description   : Initialize variables when motor position control init
 * Arguments     : st_pc               - position control structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_position_control_init (stepper_motor_position_variables_t * st_pc)
{
    /* Position control */
    st_pc->f4_pos_rad          = 0.0F;
    st_pc->f4_pos_err_rad      = 0.0F;
    st_pc->f4_ref_pos_rad      = 0.0F;
    st_pc->f4_ref_pos_pre_rad  = 0.0F;
    st_pc->f4_ref_pos_rad_ctrl = 0.0F;
    st_pc->f4_speed_ff_rad     = 0.0F;
}                                      /* End of function rm_stepper_motor_position_control_init */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_set_reference_position
 * Description   : Set position reference
 * Arguments     : st_pc               - position control structure (pointer)
 *                 s2_ref_position_deg - position reference [degree]
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_position_set_reference_position (stepper_motor_position_variables_t * st_pc,
                                                              int16_t                              s2_ref_position_deg)
{
    st_pc->f4_ref_pos_rad = (float) s2_ref_position_deg * STEPPER_MOTOR_POSITION_TWOPI_360;
    if (STEPPER_MOTOR_POSITION_LIMIT <= st_pc->f4_ref_pos_rad)
    {
        /* Maximum 32767 degree */
        st_pc->f4_ref_pos_rad = STEPPER_MOTOR_POSITION_LIMIT;
    }
    else if (-(STEPPER_MOTOR_POSITION_LIMIT + STEPPER_MOTOR_POSITION_TWOPI_360) >= st_pc->f4_ref_pos_rad)
    {
        /* Maximum -32768 degree */
        st_pc->f4_ref_pos_rad = -(STEPPER_MOTOR_POSITION_LIMIT + STEPPER_MOTOR_POSITION_TWOPI_360);
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_stepper_motor_position_set_reference_position */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_p_ctrl
 * Description   : Position Proportional control
 * Arguments     : st_pc          - position control structure (pointer)
 *               : st_motor       - motor parameter structure (pointer)
 *               : f4_pos_err_rad - position error [rad]
 * Return Value  : Speed reference [rad/s]
 **********************************************************************************************************************/
static float rm_stepper_motor_position_p_ctrl (stepper_motor_position_variables_t             * st_pc,
                                               const stepper_motor_position_motor_parameter_t * st_motor,
                                               float                                            f4_pos_err_rad)
{
    float f4_speed_ref_calc_rad;

    f4_speed_ref_calc_rad = f4_pos_err_rad * st_pc->f4_pos_kp * (float) st_motor->u2_mtr_pp;

    return f4_speed_ref_calc_rad;
}                                      /* End of function rm_stepper_motor_position_p_ctrl */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_speed_feedforward
 * Description   : speed feed-forword control
 * Arguments     : p_instance_ctrl - position control structure (pointer)
 *                 f4_speed_ff_rad - feed forwarded speed [rad/s]
 *                 f4_ref_calc_rad - current speed reference [rad/s]
 *                 u2_mtr_pp       - Motor Pole Pairs
 * Return Value  : Speed reference [rad/s]
 **********************************************************************************************************************/
static float rm_stepper_motor_position_speed_feedforward (
    stepper_motor_position_instance_ctrl_t * const p_instance_ctrl,
    float                                          f4_speed_ff_rad,
    float                                          f4_speed_ref_calc_rad,
    unsigned short                                 u2_mtr_pp)
{
    float f4_temp0             = 0.0F;
    float f4_speed_feedforward = 0.0F;
    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Speed feed-forward control */
    p_instance_ctrl->st_variable.f4_speed_ff_rad = f4_speed_ff_rad;
    f4_temp0 = p_extended_cfg->f_speed_ff_ratio * p_instance_ctrl->st_variable.f4_speed_ff_rad *
               (float) u2_mtr_pp;
    f4_speed_feedforward = f4_speed_ref_calc_rad + f4_temp0;

    return f4_speed_feedforward;
}                                      /* End of function rm_stepper_motor_position_speed_feedforward */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_deadband_set
 * Description   : Set position dead-band
 * Arguments     : p_instance_ctrl  - The pointer to position instance ctrl
 *               : f4_dead_band     - Dead band
 * Return Value  : None
 **********************************************************************************************************************/
static float rm_stepper_motor_position_deadband_set (stepper_motor_position_instance_ctrl_t * const p_instance_ctrl,
                                                     float                                          f4_dead_band)
{
    float f4_temp0            = 0.0F;
    float f4_dead_band_return = f4_dead_band;
    stepper_motor_position_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    f4_temp0 = fabsf(f4_dead_band);
    if (((float) p_extended_cfg->u2_pos_dead_band * p_extended_cfg->f4_mech_angle_per_sensor_cnt) >= f4_temp0)
    {
        f4_dead_band_return = 0.0F;
    }

    return f4_dead_band_return;
}                                      /* End of function rm_stepper_motor_position_deadband_set */

/* For Position Profiling */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_profiling_init
 * Description   : Initialize variables when motor position profiling init
 * Arguments     : st_pf  - position profiling structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_position_profiling_init (stepper_motor_position_profiling_t               * st_pf,
                                                      const stepper_motor_position_profiling_setting_t * setting)
{
    /* Initialize member of position profiling structure */
    st_pf->u1_state_pos_pf         = STEPPER_MOTOR_POSITION_STEADY_STATE;
    st_pf->u1_pos_ref_mode         = STEPPER_MOTOR_POSITION_CTRL_TRIANGLE;
    st_pf->u2_interval_time        = setting->u2_interval_time;
    st_pf->u2_interval_time_buff   = setting->u2_interval_time;
    st_pf->f4_accel_time           = setting->f4_accel_time;
    st_pf->f4_accel_time_buff      = setting->f4_accel_time;
    st_pf->f4_accel_time_inv       = 1.0F / setting->f4_accel_time;
    st_pf->f4_accel_max_speed      = setting->f4_accel_max_speed * STEPPER_MOTOR_POSITION_TWOPI_60;
    st_pf->f4_accel_max_speed_buff = setting->f4_accel_max_speed * STEPPER_MOTOR_POSITION_TWOPI_60;
    st_pf->f4_max_accel_time       = st_pf->f4_accel_max_speed / setting->f4_max_accel;

    rm_stepper_motor_position_profiling_reset(st_pf);
}                                      /* End of function rm_stepper_motor_position_profiling_init */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_profiling_reset
 * Description   : Reset variables when motor control
 * Arguments     : st_pf  - position profiling structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_position_profiling_reset (stepper_motor_position_profiling_t * st_pf)
{
    /* Position profiling structure */
    st_pf->f4_time_sec          = 0.0F;
    st_pf->u2_interval_time_cnt = 0U;
    st_pf->f4_pos_dt_rad        = 0.0F;
    st_pf->f4_pos_st_rad        = 0.0F;
    st_pf->f4_pos_ed_rad        = 0.0F;
    st_pf->f4_pos_dt_time_sec   = 0.0F;
}                                      /* End of function rm_stepper_motor_position_profiling_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_triangle
 * Description   : triangle profile for position reference
 *               : Acceleration does not reach the maximum speed
 *               : (f4_accel_max_ref_speed_rad * f4_accel_time) >= f4_pos_dt_rad
 * Arguments     : st_pf         - position profiling structure (pointer)
 * Return Value  : reference position
 **********************************************************************************************************************/
static float rm_stepper_motor_position_triangle (stepper_motor_position_profiling_t * st_pf)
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
        f4_temp1            = STEPPER_MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp0            = f4_temp0 * f4_temp1;
        f4_ref_pos_rad_calc = f4_temp0 + st_pf->f4_pos_st_rad;
    }                                  /* rise section for triangle */
    else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) &&
             (st_pf->f4_time_sec <= (STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time)))
    {
        f4_temp0            = STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_max_speed;
        f4_temp0            = f4_temp0 * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_time_sec * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_accel_max_speed * f4_temp1;
        f4_temp2            = STEPPER_MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp1            = -(f4_temp1 * f4_temp2);
        f4_temp2            = st_pf->f4_pos_dt_rad * STEPPER_MOTOR_POSITION_PROFILE_HALF;
        f4_temp3            = st_pf->f4_accel_max_speed * st_pf->f4_accel_time;
        f4_temp3            = STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_THREE * f4_temp3;
        f4_temp3            = -(f4_temp3 * STEPPER_MOTOR_POSITION_PROFILE_HALF);
        f4_ref_pos_rad_calc = f4_temp0 + f4_temp1 + f4_temp3 + f4_temp2 + st_pf->f4_pos_st_rad;
    }                                  /* Reduce the speed */
    /* Reach the target position */
    else if (st_pf->f4_time_sec > (STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time))
    {
        st_pf->f4_pos_st_rad = st_pf->f4_pos_ed_rad;
        f4_ref_pos_rad_calc  = st_pf->f4_pos_st_rad;
    }
    else
    {
        /* Do nothing */
    }

    return f4_ref_pos_rad_calc;
}                                      /* End of function rm_stepper_motor_position_triangle */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_trapezoid
 * Description   : trapezoid profile for position reference
 *               : Acceleration reach the maximum speed
 *               : (f4_accel_max_ref_speed_rad * f4_accel_time) <  f4_pos_dt_rad
 * Arguments     : st_pf         - position profiling structure (pointer)
 * Return Value  : reference position
 **********************************************************************************************************************/
static float rm_stepper_motor_position_trapezoid (stepper_motor_position_profiling_t * st_pf)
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
        f4_temp1            = STEPPER_MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp0            = f4_temp0 * f4_temp1;
        f4_ref_pos_rad_calc = f4_temp0 + st_pf->f4_pos_st_rad;
    }                                  /* Speed up */
    else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) && (st_pf->f4_time_sec <= st_pf->f4_pos_dt_time_sec))
    {
        f4_temp0            = st_pf->f4_accel_max_speed * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_accel_max_speed * st_pf->f4_accel_time;
        f4_temp1            = -(f4_temp1 * STEPPER_MOTOR_POSITION_PROFILE_HALF);
        f4_ref_pos_rad_calc = f4_temp0 + f4_temp1 + st_pf->f4_pos_st_rad;
    }                                  /* Constant speed */
    else if ((st_pf->f4_time_sec > st_pf->f4_pos_dt_time_sec) &&
             (st_pf->f4_time_sec <= (st_pf->f4_pos_dt_time_sec + st_pf->f4_accel_time)))
    {
        f4_temp0            = st_pf->f4_accel_max_speed * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_time_sec * st_pf->f4_time_sec;
        f4_temp1            = st_pf->f4_accel_max_speed * f4_temp1;
        f4_temp2            = STEPPER_MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
        f4_temp1            = -(f4_temp1 * f4_temp2);
        f4_temp2            = st_pf->f4_pos_dt_rad * st_pf->f4_time_sec;
        f4_temp2            = f4_temp2 * st_pf->f4_accel_time_inv;;
        f4_temp3            = st_pf->f4_accel_max_speed * st_pf->f4_accel_time;
        f4_temp3            = -(f4_temp3 * STEPPER_MOTOR_POSITION_PROFILE_HALF);
        f4_temp4            = st_pf->f4_pos_dt_rad * st_pf->f4_pos_dt_rad;
        f4_temp5            = STEPPER_MOTOR_POSITION_PROFILE_HALF * st_pf->f4_accel_time_inv;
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
}                                      /* End of function rm_stepper_motor_position_trapezoid */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_speed_profile_feed_forward
 * Description   : trapezoid profile for speed feed-forward
 * Arguments     : st_pf         - position profiling structure (pointer)
 * Return Value  : reference speed (feed-forward)
 **********************************************************************************************************************/
static float rm_stepper_motor_position_speed_profile_feed_forward (stepper_motor_position_profiling_t * st_pf)
{
    float f4_speed_ff_rad = 0.0F;
    float f4_temp0        = 0.0F;
    float f4_temp1        = 0.0F;

    /* Speed feed-forward profile for triangle */
    if (STEPPER_MOTOR_POSITION_CTRL_TRIANGLE == st_pf->u1_pos_ref_mode)
    {
        if (st_pf->f4_time_sec <= st_pf->f4_accel_time)
        {
            f4_speed_ff_rad = (st_pf->f4_accel_max_speed * st_pf->f4_time_sec) * st_pf->f4_accel_time_inv;
        }
        else if ((st_pf->f4_time_sec > st_pf->f4_accel_time) &&
                 (st_pf->f4_time_sec <= (STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time)))
        {
            f4_temp0        = (st_pf->f4_accel_max_speed * st_pf->f4_time_sec) * st_pf->f4_accel_time_inv;
            f4_speed_ff_rad = (STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_max_speed) - f4_temp0;
        }
        else if (st_pf->f4_time_sec > (STEPPER_MOTOR_POSITION_PROFILE_MULTIPLE_TWO * st_pf->f4_accel_time))
        {
            f4_speed_ff_rad = 0.0F;
        }
        else
        {
            /* Do nothing */
        }
    }
    /* speed feed-forward profile for trapezoidal*/
    else if (STEPPER_MOTOR_POSITION_CTRL_TRAPEZOIDAL == st_pf->u1_pos_ref_mode)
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
}                                      /* End of function rm_stepper_motor_position_speed_profile_feed_forward */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_position_profile
 * Description   : position profile (trapezoid)
 * Arguments     : p_instance_ctrl  - position control structure (pointer)
 * Return Value  : reference position
 **********************************************************************************************************************/
static float rm_stepper_motor_position_profile (stepper_motor_position_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_temp_diff        = 0.0F;
    float f4_temp0            = 0.0F;
    float f4_ref_pos_rad_calc = 0.0F;
    stepper_motor_position_profiling_t          * st_pf    = &(p_instance_ctrl->st_profiling);
    stepper_motor_position_extended_cfg_t const * p_extend =
        (stepper_motor_position_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    f4_ref_pos_rad_calc = st_pf->f4_pos_st_rad;

    /* Position control reference state - steady state */
    if (STEPPER_MOTOR_POSITION_STEADY_STATE == st_pf->u1_state_pos_pf)
    {
        /* Check difference between current position and end point */
        f4_temp_diff = st_pf->f4_pos_st_rad - st_pf->f4_pos_ed_rad;

        /* Use temp_diff instead of normal check f4_pos_st_rad != f4_pos_ed_rad */
        /* To prevent compare exact equality between 2 float value */
        if ((f4_temp_diff > 0.0F) || (f4_temp_diff < 0.0F))
        {
            /* st_pf->f4_pos_st_rad != st_pf->f4_pos_ed_rad */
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
            /* Check if accel_time x accel_max_speed >= abs(pos_dt) */
            if ((st_pf->f4_accel_time * st_pf->f4_accel_max_speed) >= f4_temp0)
            {
                /* Yes - Near set point - decrease accel value */
                st_pf->u1_pos_ref_mode    = STEPPER_MOTOR_POSITION_CTRL_TRIANGLE;
                st_pf->f4_accel_max_speed = st_pf->f4_pos_dt_rad * st_pf->f4_accel_time_inv;
            }
            else
            {
                /* No - Continue with max accel */
                st_pf->u1_pos_ref_mode    = STEPPER_MOTOR_POSITION_CTRL_TRAPEZOIDAL;
                st_pf->f4_accel_max_speed = copysignf(st_pf->f4_accel_max_speed, st_pf->f4_pos_dt_rad);
            }

            st_pf->u1_state_pos_pf = STEPPER_MOTOR_POSITION_TRANSITION_STATE;
        }
    }

    /* Position control reference state - transition state */
    if (STEPPER_MOTOR_POSITION_TRANSITION_STATE == st_pf->u1_state_pos_pf)
    {
        if (STEPPER_MOTOR_POSITION_CTRL_TRIANGLE == st_pf->u1_pos_ref_mode)
        {
            /* Profiling triangle position reference */
            f4_ref_pos_rad_calc = rm_stepper_motor_position_triangle(st_pf);
        }
        else if (STEPPER_MOTOR_POSITION_CTRL_TRAPEZOIDAL == st_pf->u1_pos_ref_mode)
        {
            /* Profiling trapezoid position reference */
            f4_ref_pos_rad_calc = rm_stepper_motor_position_trapezoid(st_pf);
        }
        else
        {
            /* Do nothing */
        }

        st_pf->f4_time_sec += p_extend->st_profiling_set.f4_timer_update_step;

        /* Reach the target position */
        /* Use temp_diff instead of normal check f4_pos_st_rad == f4_pos_ed_rad */
        /* To prevent compare exact equality between 2 float value */
        f4_temp_diff = st_pf->f4_pos_st_rad - st_pf->f4_pos_ed_rad;
        if ((f4_temp_diff > 0.0F) || (f4_temp_diff < 0.0F))
        {
        }
        else
        {
            /* st_pf->f4_pos_st_rad == st_pf->f4_pos_ed_rad */
            /* Transition Interval Time */
            if (st_pf->u2_interval_time <= st_pf->u2_interval_time_cnt)
            {
                st_pf->u2_interval_time_cnt = 0U;
                st_pf->u1_state_pos_pf      = STEPPER_MOTOR_POSITION_STEADY_STATE;
            }
            else
            {
                st_pf->u2_interval_time_cnt++;
            }

            f4_ref_pos_rad_calc = st_pf->f4_pos_st_rad;
        }
    }

    return f4_ref_pos_rad_calc;
}                                      /* End of function rm_stepper_motor_position_profile */
