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
#include "rm_motor_speed.h"            /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_motor_speed_library.h"
#include "bsp_api.h"
#include "bsp_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_SPEED_OPEN                     (0x4D535043U)

#define     MOTOR_SPEED_FLAG_CLEAR               (0U)                        /* For flag clear */
#define     MOTOR_SPEED_FLAG_SET                 (1U)                        /* For flag set */

#define     MOTOR_SPEED_MULTIPLE_2               (2.0F)
#define     MOTOR_SPEED_TWOPI                    (3.14159265358979F * 2.0F)
#define     MOTOR_SPEED_TWOPI_60                 (MOTOR_SPEED_TWOPI / 60.0F) /* To translate rpm => rad/s */
#define     MOTOR_SPEED_DIV_8BIT                 (1.0F / 256.0F)
#define     MOTOR_SPEED_RAD_TRANS                (3.14159265359F / 180.0F)
#define     MOTOR_SPEED_ROOT3                    (1.7320508F)

#define     MOTOR_SPEED_CYCLE_SWITCH_PI_TO_OL    (5U)

/* Speed reference status */
#define     MOTOR_SPEED_SPEED_ZERO_CONST         (0U)
#define     MOTOR_SPEED_POSITION_CONTROL         (1U) /* PRQA S 1534 EOF # Advisory R-2.5 */
#define     MOTOR_SPEED_SPEED_CHANGE             (2U)

/* Id reference status */
#define     MOTOR_SPEED_ID_UP                    (0U)
#define     MOTOR_SPEED_ID_CONST                 (1U)
#define     MOTOR_SPEED_ID_DOWN                  (2U)
#define     MOTOR_SPEED_ID_ZERO_CONST            (3U)
#define     MOTOR_SPEED_ID_FLUXWKN               (4U)
#define     MOTOR_SPEED_ID_OPENLOOP              (5U)

/* Iq reference status */
#define     MOTOR_SPEED_IQ_ZERO_CONST            (0U)
#define     MOTOR_SPEED_IQ_SPEED_PI_OUTPUT       (1U)
#define     MOTOR_SPEED_IQ_AUTO_ADJ              (2U)
#define     MOTOR_SPEED_IQ_DOWN                  (3U)

#ifndef MOTOR_SPEED_ERROR_RETURN
 #define    MOTOR_SPEED_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void rm_motor_speed_cyclic(timer_callback_args_t * p_args);

static void rm_motor_speed_set_param_ref_speed(motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                               float                               f_ref_speed_rpm); /* PRQA S 5209 EOF # Advisory D-4.6 */
static float rm_motor_speed_speed_rate_limit(motor_speed_instance_ctrl_t * const p_instance_ctrl);

static float rm_motor_speed_set_iq_ref(motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_motor_speed_set_id_ref(motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_motor_speed_set_speed_ref(motor_speed_instance_ctrl_t * const p_instance_ctrl);

static float rm_motor_speed_set_iq_ref_hall(motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_motor_speed_set_id_ref_hall(motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_motor_speed_set_speed_ref_hall(motor_speed_instance_ctrl_t * const p_instance_ctrl);

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
static float rm_motor_speed_set_iq_ref_encoder(motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_motor_speed_set_speed_ref_encoder(motor_speed_instance_ctrl_t * const p_instance_ctrl);
static void  rm_motor_speed_speed_control_encoder(motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                  float                             * p_id_ref,
                                                  float                             * p_iq_ref);
static void rm_motor_speed_speed_control_resolver(motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                  float                             * p_id_ref,
                                                  float                             * p_iq_ref);

#endif
static float rm_motor_speed_speed_pi(motor_speed_instance_ctrl_t * const p_instance_ctrl, float f_speed_rad);
static float rm_motor_speed_pi_control(motor_speed_pi_params_t * pi_ctrl);
static void  rm_motor_speed_first_order_lpf_init(motor_speed_lpf_t * st_lpf);
static void  rm_motor_speed_first_order_lpf_gain_calc(motor_speed_lpf_t * st_lpf, float f_omega, float f_ctrl_period);
static void  rm_motor_speed_flux_weaken_calc(motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                             float                             * p_id_ref,
                                             float                             * p_iq_ref);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_speed_api_t g_motor_speed_on_motor_speed = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                 = RM_MOTOR_SPEED_Open,       /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                = RM_MOTOR_SPEED_Close,
    .reset                = RM_MOTOR_SPEED_Reset,
    .run                  = RM_MOTOR_SPEED_Run,
    .speedReferenceSet    = RM_MOTOR_SPEED_SpeedReferenceSet,
    .positionReferenceSet = RM_MOTOR_SPEED_PositionReferenceSet,
    .parameterSet         = RM_MOTOR_SPEED_ParameterSet,
    .speedControl         = RM_MOTOR_SPEED_SpeedControl,
    .parameterGet         = RM_MOTOR_SPEED_ParameterGet,
    .parameterUpdate      = RM_MOTOR_SPEED_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SPEED
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Motor Speed Module. Implements @ref motor_speed_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor Speed Module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_Open (motor_speed_ctrl_t * const p_ctrl, motor_speed_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif
    motor_speed_extended_cfg_t const * p_extended_cfg = (motor_speed_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);

    FSP_ERROR_RETURN(MOTOR_SPEED_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN((((MOTOR_SPEED_CONTROL_TYPE_ENCODER != p_extended_cfg->control_type) &&
                       (MOTOR_SPEED_CONTROL_TYPE_RESOLVER != p_extended_cfg->control_type)) ||
                      (NULL != p_cfg->p_position_instance)),
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN((((MOTOR_SPEED_CONTROL_TYPE_HALL != p_extended_cfg->control_type) &&
                       (MOTOR_SPEED_CONTROL_TYPE_SENSORLESS != p_extended_cfg->control_type)) ||
                      (NULL == p_cfg->p_position_instance)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->u1_active                     = MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->u1_state_speed_ref            = MOTOR_SPEED_SPEED_ZERO_CONST;
    p_instance_ctrl->st_input.u1_flag_get_iref     = MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->u1_state_id_ref               = MOTOR_SPEED_ID_UP;
    p_instance_ctrl->u1_state_iq_ref               = MOTOR_SPEED_IQ_ZERO_CONST;
    p_instance_ctrl->u1_wait_id_align              = 0U;
    p_instance_ctrl->u4_state_switch_delay_counter = 0U;

    p_instance_ctrl->f_rpm2rad = (float) (p_extended_cfg->mtr_param.u2_mtr_pp) * MOTOR_SPEED_TWOPI_60;

    p_instance_ctrl->f_id_ref             = 0.0F;
    p_instance_ctrl->f_iq_ref             = 0.0F;
    p_instance_ctrl->f_ref_speed_rad_ctrl = 0.0F;
    p_instance_ctrl->st_input.f_speed_rad = 0.0F;
    p_instance_ctrl->f_speed_lpf_rad      = 0.0F;
    p_instance_ctrl->u1_flag_down_to_ol   = MOTOR_SPEED_FLAG_CLEAR;

    p_instance_ctrl->st_position_data.e_loop_mode               = MOTOR_SPEED_LOOP_MODE_SPEED;
    p_instance_ctrl->st_position_data.e_step_mode               = MOTOR_SPEED_STEP_DISABLE;
    p_instance_ctrl->st_position_data.position_reference_degree = 0;

    p_instance_ctrl->pi_param.f_ilimit = p_extended_cfg->f_iq_limit * MOTOR_SPEED_ROOT3;
    rm_motor_speed_pi_gain_calc(&(p_extended_cfg->mtr_param),
                                &(p_extended_cfg->d_param),
                                &(p_instance_ctrl->pi_param),
                                p_extended_cfg->f_speed_ctrl_period);

    rm_motor_speed_first_order_lpf_init(&(p_instance_ctrl->st_phase_err_lpf));
    rm_motor_speed_first_order_lpf_gain_calc(&(p_instance_ctrl->st_phase_err_lpf),
                                             p_extended_cfg->d_param.f_phase_err_lpf_cut_freq,
                                             p_extended_cfg->f_speed_ctrl_period);

    rm_motor_speed_first_order_lpf_init(&(p_instance_ctrl->st_speed_lpf));
    rm_motor_speed_first_order_lpf_gain_calc(&(p_instance_ctrl->st_speed_lpf),
                                             p_extended_cfg->f_omega_t,
                                             p_extended_cfg->f_speed_ctrl_period);

    rm_motor_speed_fluxwkn_init(&(p_instance_ctrl->st_flxwkn), p_extended_cfg->f_iq_limit * MOTOR_SPEED_ROOT3, 1.0F,
                                &(p_extended_cfg->mtr_param));
    p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_CLEAR;

    rm_motor_speed_opl_damp_init(&(p_instance_ctrl->openloop_sub), p_extended_cfg->f_ol_fb_speed_limit_rate);
    rm_motor_speed_opl_damp_r_set_gain(&(p_instance_ctrl->openloop_sub),
                                       p_extended_cfg->mtr_param.u2_mtr_pp,
                                       p_extended_cfg->mtr_param.f4_mtr_m,
                                       p_extended_cfg->mtr_param.f4_mtr_j,
                                       p_extended_cfg->d_param.f_ol_damping_zeta,
                                       p_extended_cfg->d_param.f_ed_hpf_omega,
                                       p_extended_cfg->ol_param.f4_ol_id_ref,
                                       p_extended_cfg->ol_param.f4_id_down_speed_rad * MOTOR_SPEED_TWOPI_60,
                                       p_extended_cfg->f_speed_ctrl_period);

    /* Speed Observer */
    if (MOTOR_SPEED_OBSERVER_SWITCH_ENABLE == p_extended_cfg->u1_observer_swtich)
    {
        if (MOTOR_SPEED_OBSERVER_SELECT_NORMAL == p_extended_cfg->observer_select)
        {
            rm_motor_speed_observer_init(&(p_instance_ctrl->st_observer));
            rm_motor_speed_observer_gain_calc(&(p_instance_ctrl->st_observer),
                                              &(p_extended_cfg->d_param),
                                              p_extended_cfg->f_speed_ctrl_period);
        }
        else
        {
            rm_motor_speed_disturb_obs_init(&(p_instance_ctrl->st_disturbance_observer),
                                            p_extended_cfg->f_natural_frequency,
                                            p_extended_cfg->f_speed_ctrl_period,
                                            p_extended_cfg->mtr_param.f4_mtr_j);
        }
    }

    /* Set used timer instance */
    if (NULL != p_cfg->p_timer_instance)
    {
        err = p_cfg->p_timer_instance->p_api->open(p_cfg->p_timer_instance->p_ctrl, p_cfg->p_timer_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err = p_cfg->p_timer_instance->p_api->start(p_cfg->p_timer_instance->p_ctrl);
        }
    }

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (FSP_SUCCESS == err)
    {
        /* Set used motor position instance */
        if (NULL != p_cfg->p_position_instance)
        {
            p_instance_ctrl->p_position_instance = p_cfg->p_position_instance;
            err = p_cfg->p_position_instance->p_api->open(p_cfg->p_position_instance->p_ctrl,
                                                          p_cfg->p_position_instance->p_cfg);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_INIT;

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_SPEED_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Motor Speed Module. Implements @ref motor_speed_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_Close (motor_speed_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_speed_cfg_t const          * p_cfg          = p_instance_ctrl->p_cfg;
    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->u1_active = MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->e_status  = MOTOR_SPEED_CTRL_STATUS_INIT;

    if (MOTOR_SPEED_OBSERVER_SWITCH_ENABLE == p_extended_cfg->u1_observer_swtich)
    {
        if (MOTOR_SPEED_OBSERVER_SELECT_NORMAL == p_extended_cfg->observer_select)
        {
            rm_motor_speed_observer_reset(&(p_instance_ctrl->st_observer));
        }
        else
        {
            rm_motor_speed_disturb_obs_reset(&(p_instance_ctrl->st_disturbance_observer));
        }
    }

    /* Close used timer instance */
    if (NULL != p_cfg->p_timer_instance)
    {
        err = p_cfg->p_timer_instance->p_api->close(p_cfg->p_timer_instance->p_ctrl);
    }

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (FSP_SUCCESS == err)
    {
        /* Close used motor position instance */
        if (NULL != p_cfg->p_position_instance)
        {
            err = p_cfg->p_position_instance->p_api->close(p_cfg->p_position_instance->p_ctrl);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = 0U;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset the variables of Motor Speed Module. Implements @ref motor_speed_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_Reset (motor_speed_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->u1_active                 = MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->u1_state_speed_ref        = MOTOR_SPEED_SPEED_ZERO_CONST;
    p_instance_ctrl->st_input.u1_flag_get_iref = MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->u1_state_id_ref           = MOTOR_SPEED_ID_UP;
    p_instance_ctrl->u1_state_iq_ref           = MOTOR_SPEED_IQ_ZERO_CONST;

    p_instance_ctrl->f_id_ref                      = 0.0F;
    p_instance_ctrl->f_iq_ref                      = 0.0F;
    p_instance_ctrl->f_ref_speed_rad_ctrl          = 0.0F;
    p_instance_ctrl->st_input.f_speed_rad          = 0.0F;
    p_instance_ctrl->f_speed_lpf_rad               = 0.0F;
    p_instance_ctrl->u1_wait_id_align              = 0U;
    p_instance_ctrl->st_phase_err_lpf.f_pre_output = 0.0F;
    p_instance_ctrl->st_phase_err_lpf.f_pre_input  = 0.0F;
    p_instance_ctrl->u4_state_switch_delay_counter = 0U;

    p_instance_ctrl->st_speed_lpf.f_pre_output = 0.0F;
    p_instance_ctrl->st_speed_lpf.f_pre_input  = 0.0F;

    p_instance_ctrl->st_position_data.e_loop_mode               = MOTOR_SPEED_LOOP_MODE_SPEED;
    p_instance_ctrl->st_position_data.e_step_mode               = MOTOR_SPEED_STEP_DISABLE;
    p_instance_ctrl->st_position_data.position_reference_degree = 0;

    /* Reset PI parameters */
    p_instance_ctrl->pi_param.f_err  = 0.0F;
    p_instance_ctrl->pi_param.f_refi = 0.0F;

    p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_CLEAR;
    rm_motor_speed_fluxwkn_reset(&(p_instance_ctrl->st_flxwkn));

    rm_motor_speed_opl_damp_reset(&(p_instance_ctrl->openloop_sub));

    if (MOTOR_SPEED_OBSERVER_SWITCH_ENABLE == p_extended_cfg->u1_observer_swtich)
    {
        if (MOTOR_SPEED_OBSERVER_SELECT_NORMAL == p_extended_cfg->observer_select)
        {
            rm_motor_speed_observer_reset(&(p_instance_ctrl->st_observer));
        }
        else
        {
            rm_motor_speed_disturb_obs_reset(&(p_instance_ctrl->st_disturbance_observer));
        }
    }

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (NULL != p_instance_ctrl->p_position_instance)
    {
        err = p_instance_ctrl->p_position_instance->p_api->reset(p_instance_ctrl->p_position_instance->p_ctrl);

        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_position_instance->p_api->controlModeSet(
                p_instance_ctrl->p_position_instance->p_ctrl,
                MOTOR_POSITION_CTRL_MODE_CONSTANT);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_INIT;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Run(Start) the Motor Speed Control. Implements @ref motor_speed_api_t::run
 *
 * @retval FSP_SUCCESS              Successfully start.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_Run (motor_speed_ctrl_t * const p_ctrl)
{
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_SPEED_FLAG_SET;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Speed Reference Data. Implements @ref motor_speed_api_t::speedReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_SpeedReferenceSet (motor_speed_ctrl_t * const p_ctrl, float const speed_reference_rpm)
{
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_speed_set_param_ref_speed(p_instance_ctrl, speed_reference_rpm);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Reference Data. Implements @ref motor_speed_api_t::positionReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input structure pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_PositionReferenceSet (motor_speed_ctrl_t * const                p_ctrl,
                                               motor_speed_position_data_t const * const p_position_data)
{
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SPEED_ERROR_RETURN(NULL != p_position_data, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;
#endif

    p_instance_ctrl->st_position_data = *p_position_data;

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (NULL != p_position)
    {
        p_position->p_api->positionReferenceSet(p_position->p_ctrl,
                                                p_instance_ctrl->st_position_data.position_reference_degree);
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Input parameters. Implements @ref motor_speed_api_t::parameterSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_ParameterSet (motor_speed_ctrl_t * const p_ctrl, motor_speed_input_t const * const p_st_input)

{
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SPEED_ERROR_RETURN(NULL != p_st_input, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;

    if (NULL != p_position)
    {
        p_position->p_api->positionSet(p_position->p_ctrl, p_st_input->f_position_rad);
    }
#endif

    p_instance_ctrl->st_input = *p_st_input;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates the d/q-axis current reference.
 * (Main process of Speed Control) Implements @ref motor_speed_api_t::speedControl
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_SpeedControl (motor_speed_ctrl_t * const p_ctrl)
{
    float f4_temp0      = 0.0F;
    float f4_idq_ref[2] = {0.0F, 0.0F};
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (MOTOR_SPEED_CONTROL_TYPE_ENCODER == p_extended_cfg->control_type)
    {
        rm_motor_speed_speed_control_encoder(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
    }
    else if (MOTOR_SPEED_CONTROL_TYPE_RESOLVER == p_extended_cfg->control_type)
    {
        rm_motor_speed_speed_control_resolver(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
    }
    else
    {
        /* Do nothing */
    }
#endif

    /* Sensorless Process */
    if (MOTOR_SPEED_CONTROL_TYPE_SENSORLESS == p_extended_cfg->control_type)
    {
        /***** Sensor-less to open-loop *****/
        /* Filter for phase error */
        p_instance_ctrl->f_phase_err_rad_lpf =
            rm_motor_speed_first_order_lpf(&(p_instance_ctrl->st_phase_err_lpf),
                                           p_instance_ctrl->st_input.f_phase_err_rad);

        /* LPF for speed */
        p_instance_ctrl->f_speed_lpf_rad =
            rm_motor_speed_first_order_lpf(&(p_instance_ctrl->st_speed_lpf), p_instance_ctrl->st_input.f_speed_rad);

        if (MOTOR_SPEED_IQ_SPEED_PI_OUTPUT == p_instance_ctrl->u1_state_iq_ref)
        {
            /* f4_temp0 : The absolute value of speed command [rad/s] */
            f4_temp0 = fabsf(p_instance_ctrl->f_speed_lpf_rad);
            if (f4_temp0 < ((p_extended_cfg->ol_param.f4_id_up_speed_rad) * MOTOR_SPEED_TWOPI_60))
            {
                /* Start delay counter to avoid noise from speed sensing */
                p_instance_ctrl->u4_state_switch_delay_counter++;
                if (p_instance_ctrl->u4_state_switch_delay_counter > MOTOR_SPEED_CYCLE_SWITCH_PI_TO_OL)
                {
                    p_instance_ctrl->u4_state_switch_delay_counter = 0U;
                    p_instance_ctrl->u1_flag_down_to_ol            = MOTOR_SPEED_FLAG_SET;
                    p_instance_ctrl->f_ref_speed_rad_ctrl          = p_instance_ctrl->f_speed_lpf_rad;
                }
            }
            else
            {
                p_instance_ctrl->u4_state_switch_delay_counter = 0U;
            }
        }

        /***** Id, Iq, speed reference setting *****/
        if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->st_input.u1_flag_get_iref)
        {
            p_instance_ctrl->f_ref_speed_rad_ctrl = rm_motor_speed_set_speed_ref(p_instance_ctrl);
            f4_idq_ref[1] = rm_motor_speed_set_iq_ref(p_instance_ctrl);
            f4_idq_ref[0] = rm_motor_speed_set_id_ref(p_instance_ctrl);
        }

        p_instance_ctrl->u1_flag_down_to_ol = MOTOR_SPEED_FLAG_CLEAR;

        if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
        {
            /* This function will over-write the dq-axis current command */
            if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_enable_flux_weakning)
            {
                rm_motor_speed_fluxwkn_set_vamax(&(p_instance_ctrl->st_flxwkn), p_instance_ctrl->st_input.f_vamax);
                (void) rm_motor_speed_fluxwkn_run(&(p_instance_ctrl->st_flxwkn), p_instance_ctrl->f_speed_lpf_rad,
                                                  &(p_instance_ctrl->st_input.f_id), &(f4_idq_ref[0]));
            }
        }
    }
    /* Hall process */
    else if (MOTOR_SPEED_CONTROL_TYPE_HALL == p_extended_cfg->control_type)
    {
        if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->st_input.u1_flag_get_iref)
        {
            if (MOTOR_SPEED_CTRL_STATUS_INIT == p_instance_ctrl->e_status)
            {
                p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_RUN;
            }
            else
            {
                p_instance_ctrl->f_ref_speed_rad_ctrl = rm_motor_speed_set_speed_ref_hall(p_instance_ctrl);
                f4_idq_ref[1] = rm_motor_speed_set_iq_ref_hall(p_instance_ctrl);
                f4_idq_ref[0] = rm_motor_speed_set_id_ref_hall(p_instance_ctrl);
            }

            /* Flux weakening */
            if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
            {
                /* This function will over-write the dq-axis current command */
                rm_motor_speed_flux_weaken_calc(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
            }
        }
    }
    else
    {
        /* Do nothing */
    }

    p_instance_ctrl->f_id_ref = f4_idq_ref[0];
    p_instance_ctrl->f_iq_ref = f4_idq_ref[1];

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Control Parameters. Implements @ref motor_speed_api_t::parameterGet
 *
 * @retval FSP_SUCCESS              Successfully the flag is gotten.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_ParameterGet (motor_speed_ctrl_t * const p_ctrl, motor_speed_output_t * const p_st_output) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;                   /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SPEED_ERROR_RETURN(NULL != p_st_output, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_st_output->f_id_ref             = p_instance_ctrl->f_id_ref;
    p_st_output->f_iq_ref             = p_instance_ctrl->f_iq_ref;
    p_st_output->f_ref_speed_rad_ctrl = p_instance_ctrl->f_ref_speed_rad_ctrl;
    p_st_output->f_damp_comp_speed    = p_instance_ctrl->f_damp_comp_speed;

    p_st_output->u1_flag_pi = MOTOR_SPEED_FLAG_CLEAR;
    if (MOTOR_SPEED_IQ_SPEED_PI_OUTPUT == p_instance_ctrl->u1_state_iq_ref)
    {
        p_st_output->u1_flag_pi = MOTOR_SPEED_FLAG_SET;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Speed Control Calculation. Implements @ref motor_speed_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SPEED_ParameterUpdate (motor_speed_ctrl_t * const p_ctrl, motor_speed_cfg_t const * const p_cfg)
{
    motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_ctrl;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MOTOR_SPEED_ERROR_RETURN(MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_speed_extended_cfg_t const * p_extended_cfg = (motor_speed_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(0.0F <= p_extended_cfg->f_speed_ctrl_period, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(0.0F <= p_extended_cfg->f_limit_speed_change, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(0.0F <= p_extended_cfg->f_max_speed_rad, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->f_rpm2rad = (float) (p_extended_cfg->mtr_param.u2_mtr_pp) * MOTOR_SPEED_TWOPI_60;

    p_instance_ctrl->pi_param.f_ilimit = p_extended_cfg->f_iq_limit * MOTOR_SPEED_ROOT3;
    rm_motor_speed_pi_gain_calc(&(p_extended_cfg->mtr_param),
                                &(p_extended_cfg->d_param),
                                &(p_instance_ctrl->pi_param),
                                p_extended_cfg->f_speed_ctrl_period);

    rm_motor_speed_first_order_lpf_gain_calc(&(p_instance_ctrl->st_phase_err_lpf),
                                             p_extended_cfg->d_param.f_phase_err_lpf_cut_freq,
                                             p_extended_cfg->f_speed_ctrl_period);

    rm_motor_speed_first_order_lpf_gain_calc(&(p_instance_ctrl->st_speed_lpf),
                                             p_extended_cfg->f_omega_t,
                                             p_extended_cfg->f_speed_ctrl_period);

    rm_motor_speed_fluxwkn_init(&(p_instance_ctrl->st_flxwkn), p_extended_cfg->f_iq_limit * MOTOR_SPEED_ROOT3, 1.0F,
                                &(p_extended_cfg->mtr_param));
    p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_CLEAR;

    rm_motor_speed_opl_damp_init(&(p_instance_ctrl->openloop_sub), p_extended_cfg->f_ol_fb_speed_limit_rate);
    rm_motor_speed_opl_damp_r_set_gain(&(p_instance_ctrl->openloop_sub),
                                       p_extended_cfg->mtr_param.u2_mtr_pp,
                                       p_extended_cfg->mtr_param.f4_mtr_m,
                                       p_extended_cfg->mtr_param.f4_mtr_j,
                                       p_extended_cfg->d_param.f_ol_damping_zeta,
                                       p_extended_cfg->d_param.f_ed_hpf_omega,
                                       p_extended_cfg->ol_param.f4_ol_id_ref,
                                       p_extended_cfg->ol_param.f4_id_down_speed_rad * MOTOR_SPEED_TWOPI_60,
                                       p_extended_cfg->f_speed_ctrl_period);

    if (MOTOR_SPEED_OBSERVER_SWITCH_ENABLE == p_extended_cfg->u1_observer_swtich)
    {
        if (MOTOR_SPEED_OBSERVER_SELECT_NORMAL == p_extended_cfg->observer_select)
        {
            rm_motor_speed_observer_gain_calc(&(p_instance_ctrl->st_observer),
                                              &(p_extended_cfg->d_param),
                                              p_extended_cfg->f_speed_ctrl_period);
        }
        else
        {
            rm_motor_speed_disturb_obs_init(&(p_instance_ctrl->st_disturbance_observer),
                                            p_extended_cfg->f_natural_frequency,
                                            p_extended_cfg->f_speed_ctrl_period,
                                            p_extended_cfg->mtr_param.f4_mtr_j);
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SPEED)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_cyclic
 * Description   : Cyclic process of Speed Control (Call at timer interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_speed_cyclic (timer_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_speed_instance_t const * p_instance = (motor_speed_instance_t const *) p_args->p_context;
    if (NULL != p_instance)
    {
        motor_speed_instance_ctrl_t * const p_instance_ctrl = (motor_speed_instance_ctrl_t *) p_instance->p_ctrl;
        motor_speed_callback_args_t         temp_args_t;

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_SPEED_EVENT_FORWARD;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }

        /* if automatic input data is set, perform automatic set input */
        if (NULL != p_instance->p_cfg->st_input)
        {
            p_instance->p_api->parameterSet(p_instance->p_ctrl, p_instance->p_cfg->st_input);
        }

        /* Perform Speed Control Process */
        if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_active)
        {
            p_instance->p_api->speedControl(p_instance->p_ctrl);
        }

        /* if automatic output data is set, perform automatic get output */
        if (NULL != p_instance->p_cfg->st_output)
        {
            p_instance->p_api->parameterGet(p_instance->p_ctrl, p_instance->p_cfg->st_output);
        }

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_SPEED_EVENT_BACKWARD;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_param_ref_speed
 * Description   : Sets parameter for reference speed
 * Arguments     : p_instance_ctrl     - The pointer to speed control instance
 *                 f_ref_speed_rpm     - reference speed [rpm]
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_set_param_ref_speed (motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                float                               f_ref_speed_rpm)
{
    /* [rpm]->[rad/s] */
    p_instance_ctrl->f_ref_speed_rad = f_ref_speed_rpm * p_instance_ctrl->f_rpm2rad;
}                                      /* End of function rm_motor_speed_set_param_ref_speed */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_speed_rate_limit
 * Description   : Limits the rate of change of speed reference
 * Arguments     : p_instance_ctrl - The pointer to speed control instance
 * Return Value  : Limited speed reference
 **********************************************************************************************************************/
static float rm_motor_speed_speed_rate_limit (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_temp0;
    float f4_temp1;
    float f4_speed_ref_calc_rad;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    f4_temp0 = p_instance_ctrl->f_ref_speed_rad - p_instance_ctrl->f_ref_speed_rad_ctrl;
    f4_temp1 = fminf(
        (p_extended_cfg->f_limit_speed_change) * (float) (p_extended_cfg->mtr_param.u2_mtr_pp) * MOTOR_SPEED_TWOPI_60,
        fabsf(f4_temp0));
    f4_speed_ref_calc_rad = p_instance_ctrl->f_ref_speed_rad_ctrl + copysignf(f4_temp1, f4_temp0);

    return f4_speed_ref_calc_rad;
}                                      /* End of function rm_motor_speed_speed_rate_limit */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_speed_pi
 * Description   : Speed PI control
 * Arguments     : p_instance_ctrl     - The pointer to the instance control structure
 *                 f4_speed_rad        - The electrical speed [rad/s]
 * Return Value  : The Iq reference
 **********************************************************************************************************************/
static float rm_motor_speed_speed_pi (motor_speed_instance_ctrl_t * const p_instance_ctrl, float f_speed_rad)
{
    float f4_iq_ref_calc;

    p_instance_ctrl->pi_param.f_err = p_instance_ctrl->f_ref_speed_rad_ctrl - f_speed_rad;
    f4_iq_ref_calc = rm_motor_speed_pi_control(&(p_instance_ctrl->pi_param));

    return f4_iq_ref_calc;
}                                      /* End of function rm_motor_speed_speed_pi */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_speed_ref
 * Description   : Updates the speed reference
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Speed reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_speed_ref (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_speed_rad_ref_buff = 0.0F;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    switch (p_instance_ctrl->u1_state_speed_ref)
    {
        case MOTOR_SPEED_SPEED_ZERO_CONST:
        {
            f4_speed_rad_ref_buff = 0.0F;
            if ((MOTOR_SPEED_ID_CONST == p_instance_ctrl->u1_state_id_ref) ||
                (MOTOR_SPEED_ID_ZERO_CONST == p_instance_ctrl->u1_state_id_ref))
            {
                p_instance_ctrl->u1_state_speed_ref = MOTOR_SPEED_SPEED_CHANGE;
            }

            break;
        }

        case MOTOR_SPEED_SPEED_CHANGE:
        {
            f4_speed_rad_ref_buff = rm_motor_speed_speed_rate_limit(p_instance_ctrl);
            break;
        }

        default:
        {
            /* Do noting */
            break;
        }
    }

    /* Speed reference limit */
    f4_speed_rad_ref_buff = rm_motor_speed_limitfabs(f4_speed_rad_ref_buff,
                                                     (p_extended_cfg->f_max_speed_rad) * MOTOR_SPEED_TWOPI_60);

    /* Return speed reference */
    return f4_speed_rad_ref_buff;
}                                      /* End of function rm_motor_speed_set_speed_ref */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_speed_ref_hall
 * Description   : Updates the speed reference
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Speed reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_speed_ref_hall (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_speed_ref = 0.0F;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    switch (p_instance_ctrl->u1_state_speed_ref)
    {
        case MOTOR_SPEED_SPEED_ZERO_CONST:
        {
            /* Automatically change to PI control */
            p_instance_ctrl->u1_state_speed_ref = MOTOR_SPEED_SPEED_CHANGE;

            break;
        }

        case MOTOR_SPEED_SPEED_CHANGE:
        {
            f4_speed_ref = rm_motor_speed_speed_rate_limit(p_instance_ctrl);
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* speed reference limit */
    f4_speed_ref = rm_motor_speed_limitfabs(f4_speed_ref, (p_extended_cfg->f_max_speed_rad) * MOTOR_SPEED_TWOPI_60);

    /* return speed reference */
    return f4_speed_ref;
}

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_speed_ref_encoder
 * Description   : Updates the speed reference
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Speed reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_speed_ref_encoder (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_speed_ref_calc_rad = 0.0F;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;

    switch (p_instance_ctrl->u1_state_speed_ref)
    {
        case MOTOR_SPEED_SPEED_ZERO_CONST:
        {
            /* speed must be zero while encoder angle adjustment */

            if ((uint8_t) MOTOR_SPEED_CALCULATE_ANGLE_ADJUST_FIN == p_instance_ctrl->st_input.u1_adjust_status)
            {
                /* check control loop mode */
                if (MOTOR_SPEED_LOOP_MODE_SPEED == p_instance_ctrl->st_position_data.e_loop_mode)
                {
                    p_instance_ctrl->u1_state_speed_ref = MOTOR_SPEED_SPEED_CHANGE;
                }
                else if (MOTOR_SPEED_LOOP_MODE_POSITION == p_instance_ctrl->st_position_data.e_loop_mode)
                {
                    p_instance_ctrl->u1_state_speed_ref = MOTOR_SPEED_POSITION_CONTROL;
                }
                else
                {
                    /* Do nothing */
                }
            }

            break;
        }

        case MOTOR_SPEED_POSITION_CONTROL:
        {
            /* check control method mode */
            if (MOTOR_SPEED_METHOD_PI == p_extended_cfg->u1_ctrl_method)
            {
                if (NULL != p_position)
                {
                    p_position->p_api->speedReferencePControlGet(p_position->p_ctrl, &f4_speed_ref_calc_rad);
                }
            }
            else if (MOTOR_SPEED_METHOD_IPD == p_extended_cfg->u1_ctrl_method)
            {
                if (NULL != p_position)
                {
                    p_position->p_api->speedReferenceIpdControlGet(p_position->p_ctrl,
                                                                   (p_extended_cfg->f_max_speed_rad) * MOTOR_SPEED_TWOPI_60,
                                                                   &f4_speed_ref_calc_rad);
                }
            }
            else
            {
                /* Do nothing */
            }

            /* Speed Reference Profiling mode */
            if ((MOTOR_SPEED_STEP_DISABLE == p_instance_ctrl->st_position_data.e_step_mode) &&
                ((uint8_t) MOTOR_SPEED_CALCULATE_ANGLE_ADJUST_FIN == p_instance_ctrl->st_input.u1_adjust_status))
            {
                if (NULL != p_position)
                {
                    /* speed feed-forward control */
                    p_position->p_api->speedReferenceFeedforwardGet(p_position->p_ctrl, &f4_speed_ref_calc_rad);
                }
            }

            break;
        }

        case MOTOR_SPEED_SPEED_CHANGE:
        {
            f4_speed_ref_calc_rad = rm_motor_speed_speed_rate_limit(p_instance_ctrl);
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* speed reference limit */
    f4_speed_ref_calc_rad = rm_motor_speed_limitfabs(f4_speed_ref_calc_rad,
                                                     (p_extended_cfg->f_max_speed_rad) * MOTOR_SPEED_TWOPI_60);

    /* return speed reference */
    return f4_speed_ref_calc_rad;
}

#endif

/**********************************************************************************************************************
 * Set Current Reference
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_iq_ref
 * Description   : Updates the q-axis current reference
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Iq reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_iq_ref (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float   f4_iq_ref_buff = 0.0F;
    float   f4_temp0       = 0.0F;
    uint8_t u1_temp0       = MOTOR_SPEED_FLAG_CLEAR;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_flag_down_to_ol)
    {
        p_instance_ctrl->u1_state_iq_ref   = MOTOR_SPEED_IQ_DOWN;
        p_instance_ctrl->f_ol_iq_down_step = (p_extended_cfg->ol_param.f4_ol_iq_down_step_ratio) *
                                             MOTOR_SPEED_DIV_8BIT *
                                             p_instance_ctrl->f_iq_ref;
    }

    switch (p_instance_ctrl->u1_state_iq_ref)
    {
        case MOTOR_SPEED_IQ_ZERO_CONST:
        {
            /* Iq command will always be zero in this state */
            f4_iq_ref_buff = 0.0F;

            f4_temp0 = fabsf(p_instance_ctrl->f_ref_speed_rad_ctrl);

            if (MOTOR_SPEED_OPENLOOP_DAMPING_ENABLE == p_extended_cfg->u1_openloop_damping)
            {
                /* Open loop damping control*/
                p_instance_ctrl->f_damp_comp_speed =
                    rm_motor_speed_opl_damp_ctrl(&(p_instance_ctrl->openloop_sub),
                                                 p_instance_ctrl->st_input.f_ed,
                                                 p_instance_ctrl->f_ref_speed_rad_ctrl);
            }

            if (f4_temp0 >= ((p_extended_cfg->ol_param.f4_id_down_speed_rad) * MOTOR_SPEED_TWOPI_60))
            {
                /* Extend Id const state for speed to be stable */
                p_instance_ctrl->u4_state_switch_delay_counter++;
                if (p_instance_ctrl->u4_state_switch_delay_counter > p_extended_cfg->ol_param.u4_id_down_delay_time)
                {
                    p_instance_ctrl->u4_state_switch_delay_counter = 0U;

                    /* State transient to next state */
                    if (MOTOR_SPEED_LESS_SWITCH_ENABLE == p_extended_cfg->u1_less_switch)
                    {
                        p_instance_ctrl->u1_state_iq_ref      = MOTOR_SPEED_IQ_AUTO_ADJ;
                        p_instance_ctrl->f_opl_torque_current =
                            rm_motor_speed_opl2less_torque_current_calc(&p_extended_cfg->mtr_param,
                                                                        p_extended_cfg->ol_param.f4_opl2less_sw_time,
                                                                        p_extended_cfg->ol_param.f4_ol_id_ref,
                                                                        p_instance_ctrl->f_phase_err_rad_lpf);
                    }
                    else
                    {
                        p_instance_ctrl->u1_state_iq_ref = MOTOR_SPEED_IQ_SPEED_PI_OUTPUT;
                    }

                    /* Openloop Damping is active */
                    if (MOTOR_SPEED_OPENLOOP_DAMPING_ENABLE == p_extended_cfg->u1_openloop_damping)
                    {
                        /* Open-loop damping control reset */
                        rm_motor_speed_opl_damp_reset(&(p_instance_ctrl->openloop_sub));
                        p_instance_ctrl->f_damp_comp_speed = 0.0F;
                    }
                }
            }
            else
            {
                p_instance_ctrl->u4_state_switch_delay_counter = 0U;
            }

            break;
        }

        case MOTOR_SPEED_IQ_AUTO_ADJ:
        {
            /* Iq auto adjustment */
            f4_iq_ref_buff = rm_motor_speed_opl2less_iq_calc(p_instance_ctrl->st_input.f_ed,
                                                             p_instance_ctrl->st_input.f_eq,
                                                             p_instance_ctrl->f_id_ref,
                                                             p_instance_ctrl->f_opl_torque_current,
                                                             p_instance_ctrl->st_input.f_phase_err_rad);

            /* Limit Iq reference */
            f4_iq_ref_buff = rm_motor_speed_limitfabs(f4_iq_ref_buff, p_extended_cfg->f_iq_limit * MOTOR_SPEED_ROOT3);

            if (0.0F <= p_instance_ctrl->f_speed_lpf_rad)
            {
                u1_temp0 = (p_instance_ctrl->st_input.f_phase_err_rad <=
                            ((p_extended_cfg->ol_param.f4_switch_phase_err_rad) * MOTOR_SPEED_RAD_TRANS)) ?
                           1U : 0U;
            }
            else if (0.0F > p_instance_ctrl->f_speed_lpf_rad)
            {
                u1_temp0 = (p_instance_ctrl->st_input.f_phase_err_rad >=
                            (-(p_extended_cfg->ol_param.f4_switch_phase_err_rad) * MOTOR_SPEED_RAD_TRANS)) ?
                           1U : 0U;
            }
            else
            {
                /* Do nothing */
            }

            if (MOTOR_SPEED_FLAG_SET == u1_temp0)
            {
                p_instance_ctrl->u1_state_iq_ref      = MOTOR_SPEED_IQ_SPEED_PI_OUTPUT;
                p_instance_ctrl->f_init_phase_err_rad = 0.0F;

                /* Preset for suppress speed hunting */
                p_instance_ctrl->f_ref_speed_rad_ctrl = p_instance_ctrl->f_speed_lpf_rad;

                p_instance_ctrl->pi_param.f_refi = f4_iq_ref_buff;
            }

            break;
        }

        case MOTOR_SPEED_IQ_SPEED_PI_OUTPUT:
        {
            /* Speed PI control */
            f4_iq_ref_buff = rm_motor_speed_speed_pi(p_instance_ctrl, p_instance_ctrl->st_input.f_speed_rad);

            /* Iq reference limit */
            f4_iq_ref_buff = rm_motor_speed_limitfabs(f4_iq_ref_buff, p_extended_cfg->f_iq_limit * MOTOR_SPEED_ROOT3);
            break;
        }

        case MOTOR_SPEED_IQ_DOWN:
        {
            f4_iq_ref_buff = p_instance_ctrl->f_iq_ref - p_instance_ctrl->f_ol_iq_down_step;
            f4_temp0       = p_instance_ctrl->f_ol_iq_down_step * f4_iq_ref_buff; /* Check sign */
            if (f4_temp0 <= 0.0F)
            {
                f4_iq_ref_buff = 0.0F;
                p_instance_ctrl->u1_state_iq_ref = MOTOR_SPEED_IQ_ZERO_CONST;
            }

            break;
        }

        default:
        {
            /* Do noting */
            break;
        }
    }

    /* Return iq reference */
    return f4_iq_ref_buff;
}                                      /* End of function rm_motor_speed_set_iq_ref */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_id_ref
 * Description   : Updates the d-axis current reference
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Id reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_id_ref (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_temp0       = 0.0F;
    float f4_id_ref_buff = 0.0F;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_flag_down_to_ol)
    {
        p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_UP;
    }

    if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
    {
        /* Flux-weakening process should be ignored unless d-axis current command in certain state */
        p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_CLEAR;
    }

    switch (p_instance_ctrl->u1_state_id_ref)
    {
        case MOTOR_SPEED_ID_UP:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref + p_extended_cfg->ol_param.f4_ol_id_up_step;
            if (f4_id_ref_buff >= p_extended_cfg->ol_param.f4_ol_id_ref)
            {
                f4_id_ref_buff = p_extended_cfg->ol_param.f4_ol_id_ref;
                p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_CONST;
            }

            break;
        }

        case MOTOR_SPEED_ID_CONST:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref;
            f4_temp0       = fabsf(p_instance_ctrl->f_ref_speed_rad_ctrl);
            if (f4_temp0 >= ((p_extended_cfg->ol_param.f4_id_down_speed_rad) * MOTOR_SPEED_TWOPI_60))
            {
                /* Waitting for Iq state switch to Iq control state */
                if (MOTOR_SPEED_IQ_ZERO_CONST != p_instance_ctrl->u1_state_iq_ref)
                {
                    p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_DOWN;
                }
            }

            break;
        }

        case MOTOR_SPEED_ID_DOWN:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref - p_extended_cfg->ol_param.f4_ol_id_down_step;
            if (0.0F >= f4_id_ref_buff)
            {
                f4_id_ref_buff = 0.0F;
                p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_ZERO_CONST;
            }

            break;
        }

        case MOTOR_SPEED_ID_ZERO_CONST:
        case MOTOR_SPEED_ID_FLUXWKN:
        {
            f4_id_ref_buff = 0.0F;
            if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
            {
                /* Enables the Flux-weakening when the open-loop has completely ended */
                p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_SET;
                if (1U == rm_motor_speed_fluxwkn_check_bypass(&(p_instance_ctrl->st_flxwkn)))
                {
                    p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_FLUXWKN;
                }
                else
                {
                    p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_ZERO_CONST;
                }
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Return id reference */
    return f4_id_ref_buff;
}                                      /* End of function rm_motor_speed_set_id_ref */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_iq_ref_hall
 * Description   : Updates the q-axis current reference with hall sensors
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Iq reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_iq_ref_hall (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_iq_ref_calc    = 0.0F;
    float f4_temp_speed_rad = 0.0F;

    if (p_instance_ctrl->u1_state_iq_ref == MOTOR_SPEED_IQ_SPEED_PI_OUTPUT)
    {
        motor_speed_extended_cfg_t const * p_extended_cfg =
            (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

        if (MOTOR_SPEED_OBSERVER_SWITCH_ENABLE == p_extended_cfg->u1_observer_swtich)
        {
            if (MOTOR_SPEED_OBSERVER_SELECT_NORMAL == p_extended_cfg->observer_select)
            {
                f4_temp_speed_rad = rm_motor_speed_observer(&p_instance_ctrl->st_observer,
                                                            &p_extended_cfg->mtr_param,
                                                            p_instance_ctrl->f_iq_ref,
                                                            p_instance_ctrl->st_input.f_speed_rad);
            }
            else
            {
                float f4_torque_num = 0.0F;
                f4_torque_num = ((float) p_extended_cfg->mtr_param.u2_mtr_pp * p_extended_cfg->mtr_param.f4_mtr_m) *
                                p_instance_ctrl->f_iq_ref;
                f4_temp_speed_rad = rm_motor_speed_disturb_obs_run(&p_instance_ctrl->st_disturbance_observer,
                                                                   f4_torque_num,
                                                                   p_instance_ctrl->st_input.f_speed_rad);
            }
        }
        else
        {
            f4_temp_speed_rad = p_instance_ctrl->st_input.f_speed_rad;
        }

        f4_iq_ref_calc = rm_motor_speed_speed_pi(p_instance_ctrl, f4_temp_speed_rad);

        /*** iq reference limit ***/
        f4_iq_ref_calc = rm_motor_speed_limitfabs(f4_iq_ref_calc, (p_extended_cfg->f_iq_limit) * MOTOR_SPEED_ROOT3);
    }

    /* return iq reference */
    return f4_iq_ref_calc;
}                                      /* End of function rm_motor_speed_set_iq_ref_hall */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_id_ref_hall
 * Description   : Updates the d-axis current reference with hall sensors
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Id reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_id_ref_hall (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_id_ref_buff = 0.0F;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
    {
        /* Flux-weakening process should be ignored unless d-axis current command in certain state */
        p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_CLEAR;
    }

    switch (p_instance_ctrl->u1_state_id_ref)
    {
        case MOTOR_SPEED_ID_UP:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref + p_extended_cfg->ol_param.f4_ol_id_up_step;
            if (f4_id_ref_buff >= p_extended_cfg->ol_param.f4_ol_id_ref)
            {
                f4_id_ref_buff = p_extended_cfg->ol_param.f4_ol_id_ref;
                p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_CONST;
            }

            break;
        }

        case MOTOR_SPEED_ID_CONST:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref;
            p_instance_ctrl->u1_wait_id_align++;

            /* enough time to output iq */
            if (p_instance_ctrl->u1_wait_id_align >= p_extended_cfg->u1_id_align_times)
            {
                p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_DOWN;
            }

            break;
        }

        case MOTOR_SPEED_ID_DOWN:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref - p_extended_cfg->ol_param.f4_ol_id_down_step;
            if (f4_id_ref_buff <= p_extended_cfg->ol_param.f4_ol_id_down_step)
            {
                f4_id_ref_buff = 0.0F;
                p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_ZERO_CONST;
                p_instance_ctrl->u1_state_iq_ref = MOTOR_SPEED_IQ_SPEED_PI_OUTPUT;
            }

            break;
        }

        case MOTOR_SPEED_ID_ZERO_CONST:
        case MOTOR_SPEED_ID_FLUXWKN:
        {
            if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
            {
                /* Enables the Flux-weakening when the open-loop has completely ended */
                p_instance_ctrl->u1_enable_flux_weakning = MOTOR_SPEED_FLAG_SET;
                if (1U == rm_motor_speed_fluxwkn_check_bypass(&(p_instance_ctrl->st_flxwkn)))
                {
                    p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_FLUXWKN;
                }
                else
                {
                    p_instance_ctrl->u1_state_id_ref = MOTOR_SPEED_ID_ZERO_CONST;
                }
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Return id reference */
    return f4_id_ref_buff;
}                                      /* End of function rm_motor_speed_set_id_ref_hall */

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_set_iq_ref_encoder
 * Description   : Updates the q-axis current reference with Encoder
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 * Return Value  : Iq reference
 **********************************************************************************************************************/
static float rm_motor_speed_set_iq_ref_encoder (motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_iq_ref_calc    = 0.0F;
    float f4_temp_speed_rad = 0.0F;

    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;

    if ((uint8_t) MOTOR_SPEED_CALCULATE_ANGLE_ADJUST_FIN == p_instance_ctrl->st_input.u1_adjust_status)
    {
        if (MOTOR_SPEED_OBSERVER_SWITCH_ENABLE == p_extended_cfg->u1_observer_swtich)
        {
            if (MOTOR_SPEED_OBSERVER_SELECT_NORMAL == p_extended_cfg->observer_select)
            {
                f4_temp_speed_rad = rm_motor_speed_observer(&(p_instance_ctrl->st_observer),
                                                            &(p_extended_cfg->mtr_param),
                                                            p_instance_ctrl->f_iq_ref,
                                                            p_instance_ctrl->st_input.f_speed_rad);
            }
            else
            {
                float f4_torque_num = 0.0F;
                f4_torque_num = ((float) p_extended_cfg->mtr_param.u2_mtr_pp * p_extended_cfg->mtr_param.f4_mtr_m) *
                                p_instance_ctrl->f_iq_ref;
                f4_temp_speed_rad = rm_motor_speed_disturb_obs_run(&p_instance_ctrl->st_disturbance_observer,
                                                                   f4_torque_num,
                                                                   p_instance_ctrl->st_input.f_speed_rad);
            }
        }
        else
        {
            f4_temp_speed_rad = p_instance_ctrl->st_input.f_speed_rad;
        }

        /*** speed PI control ***/
        if (MOTOR_SPEED_METHOD_PI == p_extended_cfg->u1_ctrl_method)
        {
            f4_iq_ref_calc = rm_motor_speed_speed_pi(p_instance_ctrl, f4_temp_speed_rad);
        }
        else if (MOTOR_SPEED_METHOD_IPD == p_extended_cfg->u1_ctrl_method)
        {
            if (NULL != p_position)
            {
                p_position->p_api->ipdSpeedPControl(p_position->p_ctrl,
                                                    p_instance_ctrl->f_ref_speed_rad_ctrl,
                                                    f4_temp_speed_rad,
                                                    &f4_iq_ref_calc);
            }
        }
        else
        {
            /* Do nothing */
        }

        /*** iq reference limit ***/
        f4_iq_ref_calc = rm_motor_speed_limitfabs(f4_iq_ref_calc, p_extended_cfg->f_iq_limit);
    }

    /* return iq reference */
    return f4_iq_ref_calc;
}                                      /* End of function rm_motor_speed_set_iq_ref_encoder */

#endif

/***********************************************************************************************************************
 * Low Pass Filter for Speed
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_first_order_lpf_init
 * Description   : Initialize First Order LPF
 * Arguments     : st_lpf - First order LPF structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_first_order_lpf_init (motor_speed_lpf_t * st_lpf)
{
    st_lpf->f_pre_output = 0.0F;
    st_lpf->f_pre_input  = 0.0F;
    st_lpf->f_omega_t    = 0.0F;
    st_lpf->f_gain_ka    = 0.0F;
    st_lpf->f_gain_kb    = 0.0F;
}                                      /* End of function rm_motor_speed_first_order_lpf_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_first_order_lpf_gain_calc
 * Description   : Calculate the gain of First Order LPF
 * Arguments     : st_lpf          - First order LPF structure (pointer)
 *                 f4_omega        - Natural frequency
 *                 f4_ctrl_period  - Control period
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_first_order_lpf_gain_calc (motor_speed_lpf_t * st_lpf, float f_omega, float f_ctrl_period)
{
    st_lpf->f_omega_t = (MOTOR_SPEED_TWOPI * f_omega) * f_ctrl_period;
    st_lpf->f_gain_ka = (MOTOR_SPEED_MULTIPLE_2 - st_lpf->f_omega_t) /
                        (st_lpf->f_omega_t + MOTOR_SPEED_MULTIPLE_2);
    st_lpf->f_gain_kb = st_lpf->f_omega_t / (st_lpf->f_omega_t + MOTOR_SPEED_MULTIPLE_2);
}                                      /* End of function rm_motor_speed_first_order_lpf_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_pi_control
 * Description   : PI control
 * Arguments     : pi_ctrl - The pointer to the PI control structure
 * Return Value  : PI control output value
 **********************************************************************************************************************/
static float rm_motor_speed_pi_control (motor_speed_pi_params_t * pi_ctrl)
{
    float f4_err;
    float f4_kp;
    float f4_ki;
    float f4_refp;
    float f4_refi;
    float f4_ref;
    float f4_ilimit;

    f4_err    = pi_ctrl->f_err;
    f4_kp     = pi_ctrl->f_kp;
    f4_ki     = pi_ctrl->f_ki;
    f4_refi   = pi_ctrl->f_refi;
    f4_ilimit = pi_ctrl->f_ilimit;

    f4_refp  = f4_err * f4_kp;         /* Proportional part */
    f4_refi += (f4_err * f4_ki);       /* Integral part */

    /*** Integral part limit ***/
    f4_refi         = rm_motor_speed_limitfabs(f4_refi, f4_ilimit);
    pi_ctrl->f_refi = f4_refi;

    f4_ref = f4_refp + f4_refi;        /* PI output */

    return f4_ref;
} /* End of function rm_motor_speed_pi_control */

#if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_speed_control_encoder
 * Description   : Calculates the d/q-axis current reference.
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 *                 p_id_ref- The pointer to the d-axis control current
 *                 p_iq_ref- The pointer to the q-axis control current
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_speed_control_encoder (motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                  float                             * p_id_ref,
                                                  float                             * p_iq_ref)
{
    float f4_idq_ref[2] = {0.0F, 0.0F};
    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;
    motor_position_ctrl_mode_t        pos_ctrl_mode;

    /* Encoder Process */
    /***** Id, Iq, speed reference setting *****/
    /* After current offset measurement done */
    if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->st_input.u1_flag_get_iref)
    {
        if (MOTOR_SPEED_CTRL_STATUS_INIT == p_instance_ctrl->e_status)
        {
            p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_BOOT;
        }
        else
        {
            if (MOTOR_SPEED_CTRL_STATUS_RUN == p_instance_ctrl->e_status)
            {
                if (MOTOR_SPEED_STEP_ENABLE == p_instance_ctrl->st_position_data.e_step_mode)
                {
                    pos_ctrl_mode = MOTOR_POSITION_CTRL_MODE_STEP;
                }
                else
                {
                    pos_ctrl_mode = MOTOR_POSITION_CTRL_MODE_TRAPEZOID;
                }

                if (NULL != p_position)
                {
                    p_position->p_api->controlModeSet(p_position->p_ctrl, pos_ctrl_mode);
                }

                /* Position Control */
                if (NULL != p_position)
                {
                    p_position->p_api->positionControl(p_position->p_ctrl);
                }
            }

            /* in open-loop: no effect */
            /* when complete current offset measurement: change to MOTOR_SPEED_SPEED_CHANGE*/
            p_instance_ctrl->f_ref_speed_rad_ctrl = rm_motor_speed_set_speed_ref_encoder(p_instance_ctrl);

            /* in open-loop: no effect */
            /* when complete current offset mea: calc speed control */
            f4_idq_ref[1] = rm_motor_speed_set_iq_ref_encoder(p_instance_ctrl);
            f4_idq_ref[0] = 0.0F;

            if ((uint8_t) MOTOR_SPEED_CALCULATE_ANGLE_ADJUST_FIN == p_instance_ctrl->st_input.u1_adjust_status)
            {
                if (p_instance_ctrl->st_input.f_speed_rad < MOTOR_SPEED_STOP_JUDGE_SPEED)
                {
                    p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_RUN;
                }
            }
        }

        /* Flux weakening */
        if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
        {
            /* This function will over-write the dq-axis current command */
            rm_motor_speed_flux_weaken_calc(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
        }
    }

    *p_id_ref = f4_idq_ref[0];
    *p_iq_ref = f4_idq_ref[1];
}                                      /* End of function rm_motor_speed_speed_control_encoder */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_speed_control_resolver
 * Description   : Calculates the d/q-axis current reference.
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 *                 p_id_ref- The pointer to the d-axis control current
 *                 p_iq_ref- The pointer to the q-axis control current
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_speed_control_resolver (motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                   float                             * p_id_ref,
                                                   float                             * p_iq_ref)
{
    float f4_idq_ref[2] = {0.0F, 0.0F};
    motor_speed_extended_cfg_t const * p_extended_cfg =
        (motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;
    motor_position_ctrl_mode_t        pos_ctrl_mode;

    if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->st_input.u1_flag_get_iref)
    {
        if (MOTOR_SPEED_CTRL_STATUS_INIT == p_instance_ctrl->e_status)
        {
            p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_BOOT;
        }
        else
        {
            if (MOTOR_SPEED_CTRL_STATUS_RUN == p_instance_ctrl->e_status)
            {
                if (MOTOR_SPEED_STEP_ENABLE == p_instance_ctrl->st_position_data.e_step_mode)
                {
                    pos_ctrl_mode = MOTOR_POSITION_CTRL_MODE_STEP;
                }
                else
                {
                    pos_ctrl_mode = MOTOR_POSITION_CTRL_MODE_TRAPEZOID;
                }

                if (NULL != p_position)
                {
                    p_position->p_api->controlModeSet(p_position->p_ctrl, pos_ctrl_mode);
                }

                /* Position Control */
                if (NULL != p_position)
                {
                    p_position->p_api->positionControl(p_position->p_ctrl);
                }
            }

            p_instance_ctrl->f_ref_speed_rad_ctrl = rm_motor_speed_set_speed_ref_encoder(p_instance_ctrl);
            f4_idq_ref[1] = rm_motor_speed_set_iq_ref_encoder(p_instance_ctrl);
            f4_idq_ref[0] = 0.0F;

            if ((uint8_t) MOTOR_SPEED_CALCULATE_ANGLE_ADJUST_FIN == p_instance_ctrl->st_input.u1_adjust_status)
            {
                if (p_instance_ctrl->st_input.f_speed_rad < MOTOR_SPEED_STOP_JUDGE_SPEED)
                {
                    p_instance_ctrl->e_status = MOTOR_SPEED_CTRL_STATUS_RUN;
                }
            }
        }

        /* Flux weakening */
        if (MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
        {
            /* This function will over-write the dq-axis current command */
            rm_motor_speed_flux_weaken_calc(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
        }
    }

    *p_id_ref = f4_idq_ref[0];
    *p_iq_ref = f4_idq_ref[1];
}                                      /* End of function rm_motor_speed_speed_control_resolver */

#endif /* End of #if (MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)*/

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_flux_weaken_calc
 * Description   : Calculates the d-axis current reference when flux weaken is enabled
 * Arguments     : p_instance_ctrl - The pointer to the instance control structure
 *                 p_id_ref- The pointer to the d-axis control current
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_speed_flux_weaken_calc (motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                             float                             * p_id_ref,
                                             float                             * p_iq_ref)
{
    float f4_idq_ref[2] = {0.0F, 0.0F};

    /* This function will over-write the dq-axis current command */
    f4_idq_ref[0] = *p_id_ref;
    f4_idq_ref[1] = *p_iq_ref;

    if (MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_enable_flux_weakning)
    {
        rm_motor_speed_fluxwkn_set_vamax(&(p_instance_ctrl->st_flxwkn), p_instance_ctrl->st_input.f_vamax);

        if ((0.0F < p_instance_ctrl->st_input.f_speed_rad) ||
            (0.0F > p_instance_ctrl->st_input.f_speed_rad))
        {
            (void) rm_motor_speed_fluxwkn_run(&(p_instance_ctrl->st_flxwkn), p_instance_ctrl->st_input.f_speed_rad,
                                              &(p_instance_ctrl->st_input.f_id), &(f4_idq_ref[0]));
        }

        if (f4_idq_ref[0] > 0.0F)
        {
            f4_idq_ref[0] = 0.0F;
        }
    }

    *p_id_ref = f4_idq_ref[0];
    *p_iq_ref = f4_idq_ref[1];
}                                      /* End of rm_motor_speed_flux_weaken_calc */
