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
#include "rm_stepper_motor_speed.h"    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_stepper_motor_speed_library.h"
#include "bsp_api.h"
#include "bsp_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "SMSC" in ASCII, used to determine if unit is open. */
#define     STEPPER_MOTOR_SPEED_OPEN                     (0x534D5343U)

#define     STEPPER_MOTOR_SPEED_FLAG_CLEAR               (0U)                                /* For flag clear */
#define     STEPPER_MOTOR_SPEED_FLAG_SET                 (1U)                                /* For flag set */

#define     STEPPER_MOTOR_SPEED_MULTIPLE_2               (2.0F)
#define     STEPPER_MOTOR_SPEED_TWOPI                    (3.14159265358979F * 2.0F)
#define     STEPPER_MOTOR_SPEED_TWOPI_60                 (STEPPER_MOTOR_SPEED_TWOPI / 60.0F) /* To translate rpm => rad/s */
#define     STEPPER_MOTOR_SPEED_ROOT2                    (1.4142136F)
#define     STEPPER_MOTOR_COMMON_CFG_IA_MAX_CALC_MULT    (STEPPER_MOTOR_SPEED_ROOT2)

/* Speed reference status */
#define     STEPPER_MOTOR_SPEED_SPEED_ZERO_CONST         (0U)
#define     STEPPER_MOTOR_SPEED_POSITION_CONTROL         (1U)
#define     STEPPER_MOTOR_SPEED_SPEED_CHANGE             (2U)

/* Id reference status */
#define     STEPPER_MOTOR_SPEED_ID_UP                    (0U)
#define     STEPPER_MOTOR_SPEED_ID_CONST                 (1U)
#define     STEPPER_MOTOR_SPEED_ID_DOWN                  (2U)
#define     STEPPER_MOTOR_SPEED_ID_ZERO_CONST            (3U)
#define     STEPPER_MOTOR_SPEED_ID_FLUXWKN               (4U)
#define     STEPPER_MOTOR_SPEED_ID_OPENLOOP              (5U) /* PRQA S 1534 # Advisory R-2.5 */

/* Iq reference status */
#define     STEPPER_MOTOR_SPEED_IQ_ZERO_CONST            (0U)
#define     STEPPER_MOTOR_SPEED_IQ_SPEED_PI_OUTPUT       (1U)

#ifndef STEPPER_MOTOR_SPEED_ERROR_RETURN
 #define    STEPPER_MOTOR_SPEED_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void        rm_stepper_motor_speed_cyclic(timer_callback_args_t * p_args);
static void rm_stepper_motor_speed_reset(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl);               /* PRQA S 1710 EOF # Advisory D-4.5 */
static void rm_stepper_motor_speed_set_param_ref_speed(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                       float                                       f_ref_speed_rpm); /* PRQA S 5209 EOF # Advisory D-4.6 */
static float rm_stepper_motor_speed_speed_rate_limit(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_stepper_motor_speed_limitfabs(float f4_value, float f4_limit_value);

/* Resolver internal functions */
static float rm_stepper_motor_speed_set_id_ref_resolver(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_stepper_motor_speed_set_iq_ref_resolver(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl);
static float rm_stepper_motor_speed_set_speed_ref_resolver(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl);

static void rm_stepper_motor_speed_speed_control_resolver(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                          float                                     * p_id_ref,
                                                          float                                     * p_iq_ref);
static void rm_stepper_motor_speed_pos_offset_adjust_resolver(
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl);

static float rm_stepper_motor_speed_speed_pi(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                             float                                       f_speed_rad);
static float rm_stepper_motor_speed_pi_control(stepper_motor_speed_pi_params_t * pi_ctrl);
static void  rm_stepper_motor_speed_flux_weaken_calc(stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                     float                                     * p_id_ref,
                                                     float                                     * p_iq_ref);
static void rm_stepper_motor_speed_first_order_lpf_init(stepper_motor_speed_lpf_t * st_lpf);
static void rm_stepper_motor_speed_first_order_lpf_gain_calc(stepper_motor_speed_lpf_t * st_lpf,
                                                             float                       f_omega,
                                                             float                       f_ctrl_period);
static float rm_stepper_motor_speed_first_order_lpf(stepper_motor_speed_lpf_t * p_lpf, float f_input);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const stepper_motor_speed_api_t g_stepper_motor_speed_on_stepper_motor_speed = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                 = RM_STEPPER_MOTOR_SPEED_Open,                       /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                = RM_STEPPER_MOTOR_SPEED_Close,
    .reset                = RM_STEPPER_MOTOR_SPEED_Reset,
    .run                  = RM_STEPPER_MOTOR_SPEED_Run,
    .speedReferenceSet    = RM_STEPPER_MOTOR_SPEED_SpeedReferenceSet,
    .positionReferenceSet = RM_STEPPER_MOTOR_SPEED_PositionReferenceSet,
    .parameterSet         = RM_STEPPER_MOTOR_SPEED_ParameterSet,
    .speedControl         = RM_STEPPER_MOTOR_SPEED_SpeedControl,
    .parameterGet         = RM_STEPPER_MOTOR_SPEED_ParameterGet,
    .parameterUpdate      = RM_STEPPER_MOTOR_SPEED_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_SPEED
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open and configure the Stepper Motor Speed Module. Implements @ref stepper_motor_speed_api_t::open.
 *
 * @retval FSP_SUCCESS              Stepper Motor Speed Module successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_Open (stepper_motor_speed_ctrl_t * const      p_ctrl,                            /* PRQA S 1505 EOF # Advisory R-8.7 */
                                       stepper_motor_speed_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif
    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_cfg->p_extend;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    FSP_ASSERT(NULL != p_cfg->p_position_instance);
    FSP_ASSERT(NULL != p_cfg->p_timer_instance);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    /* Reset runtime parameters */
    rm_stepper_motor_speed_reset(p_instance_ctrl);

    p_instance_ctrl->pi_param.f_ilimit = p_extended_cfg->f_iq_limit * STEPPER_MOTOR_SPEED_ROOT2;
    p_instance_ctrl->f_rpm2rad         = (float) (p_extended_cfg->mtr_param.u2_mtr_pp) * STEPPER_MOTOR_SPEED_TWOPI_60;

    /* Speed PI parameters calculation */
    rm_stepper_motor_speed_pi_gain_calc(&(p_extended_cfg->mtr_param), &(p_extended_cfg->d_param),
                                        &(p_instance_ctrl->pi_param), p_extended_cfg->f_speed_ctrl_period);

    /* Low pass filter */
    if (STEPPER_MOTOR_SPEED_LPF_ENABLE == p_extended_cfg->u1_lpf)
    {
        rm_stepper_motor_speed_first_order_lpf_init(&(p_instance_ctrl->st_speed_lpf));
        rm_stepper_motor_speed_first_order_lpf_gain_calc(&(p_instance_ctrl->st_speed_lpf),
                                                         p_extended_cfg->f_omega_t,
                                                         p_extended_cfg->f_speed_ctrl_period);
    }

    /* Flux weakening */
    rm_stepper_motor_speed_fluxwkn_init(&(p_instance_ctrl->st_flxwkn),
                                        p_extended_cfg->f_iq_limit * STEPPER_MOTOR_SPEED_ROOT2,
                                        p_extended_cfg->f_input_vdc,
                                        &(p_extended_cfg->mtr_param));

    p_instance_ctrl->u1_enable_flux_weakning = STEPPER_MOTOR_SPEED_FLAG_CLEAR;

    /* Set used timer instance */
    if (NULL != p_cfg->p_timer_instance)
    {
        err = p_cfg->p_timer_instance->p_api->open(p_cfg->p_timer_instance->p_ctrl, p_cfg->p_timer_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err = p_cfg->p_timer_instance->p_api->start(p_cfg->p_timer_instance->p_ctrl);
        }
    }

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

    /* Set used motor position instance */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_position_instance)
        {
            p_instance_ctrl->p_position_instance = p_cfg->p_position_instance;

            err = p_cfg->p_position_instance->p_api->open(p_cfg->p_position_instance->p_ctrl,
                                                          p_cfg->p_position_instance->p_cfg);
        }
    }
#endif

    /* Mark driver as open */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = STEPPER_MOTOR_SPEED_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disable specified Stepper Motor Speed Module. Implements @ref stepper_motor_speed_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_Close (stepper_motor_speed_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_speed_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;

    p_instance_ctrl->u1_active = STEPPER_MOTOR_SPEED_FLAG_CLEAR;

    /* Close used timer instance */
    if (NULL != p_cfg->p_timer_instance)
    {
        err = p_cfg->p_timer_instance->p_api->close(p_cfg->p_timer_instance->p_ctrl);
    }

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

    /* Close used motor position instance */
    if (FSP_SUCCESS == err)
    {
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
 * @brief Reset the variables of Stepper Motor Speed Module. Implements @ref stepper_motor_speed_api_t::reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_Reset (stepper_motor_speed_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset runtime parameters */
    rm_stepper_motor_speed_reset(p_instance_ctrl);

    p_instance_ctrl->u1_enable_flux_weakning = STEPPER_MOTOR_SPEED_FLAG_CLEAR;
    rm_stepper_motor_speed_fluxwkn_reset(&(p_instance_ctrl->st_flxwkn));

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (NULL != p_instance_ctrl->p_position_instance)
    {
        err = p_instance_ctrl->p_position_instance->p_api->reset(p_instance_ctrl->p_position_instance->p_ctrl);

        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_position_instance->p_api->controlModeSet(
                p_instance_ctrl->p_position_instance->p_ctrl,
                STEPPER_MOTOR_POSITION_CTRL_MODE_CONSTANT);
        }
    }
#endif

    return err;
}

/*******************************************************************************************************************//**
 * @brief Run(Start) the Stepper Motor Speed Control. Implements @ref stepper_motor_speed_api_t::run
 *
 * @retval FSP_SUCCESS              Successfully start.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_Run (stepper_motor_speed_ctrl_t * const p_ctrl)
{
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = STEPPER_MOTOR_SPEED_FLAG_SET;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Speed Reference Data. Implements @ref stepper_motor_speed_api_t::speedReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_SpeedReferenceSet (stepper_motor_speed_ctrl_t * const p_ctrl,
                                                    float const                        speed_reference_rpm)
{
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_stepper_motor_speed_set_param_ref_speed(p_instance_ctrl, speed_reference_rpm);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Position Reference Data. Implements @ref stepper_motor_speed_api_t::positionReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input structure pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_PositionReferenceSet (stepper_motor_speed_ctrl_t * const                p_ctrl,
                                                       stepper_motor_speed_position_data_t const * const p_position_data)
{
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(NULL != p_position_data, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    stepper_motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;
#endif

    p_instance_ctrl->st_position_data = *p_position_data;

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    if (NULL != p_position)
    {
        p_position->p_api->positionReferenceSet(p_position->p_ctrl,
                                                p_instance_ctrl->st_position_data.position_reference_degree);
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Input parameters. Implements @ref stepper_motor_speed_api_t::parameterSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_ParameterSet (stepper_motor_speed_ctrl_t * const        p_ctrl,
                                               stepper_motor_speed_input_t const * const p_st_input)

{
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(NULL != p_st_input, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)
    stepper_motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;

    if (NULL != p_position)
    {
        p_position->p_api->positionSet(p_position->p_ctrl, p_st_input->f_position_rad);
    }
#endif

    p_instance_ctrl->st_input = *p_st_input;

    /* Fetch control state into instance_ctrl structure */
    p_instance_ctrl->u1_offset_adj_mode = p_instance_ctrl->st_input.u1_offset_adj_mode;
    p_instance_ctrl->u1_angle_adj_state = p_instance_ctrl->st_input.u1_angle_adj_state;
    p_instance_ctrl->u1_run_mode        = p_instance_ctrl->st_input.u1_run_mode;

    /* Angle value */
    p_instance_ctrl->f_vamax            = p_instance_ctrl->st_input.f_vamax;
    p_instance_ctrl->f_speed_rad        = p_instance_ctrl->st_input.f_speed_rad;
    p_instance_ctrl->f_rotor_elec_angle = p_instance_ctrl->st_input.f_rotor_elec_angle;
    p_instance_ctrl->f_rotor_mech_angle = p_instance_ctrl->st_input.f_rotor_mech_angle;
    p_instance_ctrl->f_position_rad     = p_instance_ctrl->st_input.f_position_rad;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates the d/q-axis current reference.
 * (Main process of Speed Control) Implements @ref stepper_motor_speed_api_t::speedControl
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_SpeedControl (stepper_motor_speed_ctrl_t * const p_ctrl)
{
#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
#endif
    float f4_idq_ref[2] = {0.0F, 0.0F};
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
#endif
    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (STEPPER_MOTOR_SPEED_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
        rm_stepper_motor_speed_speed_control_resolver(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
    }

    p_instance_ctrl->f_id_ref = f4_idq_ref[0];
    p_instance_ctrl->f_iq_ref = f4_idq_ref[1];

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get Speed Control Parameters. Implements @ref stepper_motor_speed_api_t::parameterGet
 *
 * @retval FSP_SUCCESS              Successfully the flag is gotten.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Output pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_ParameterGet (stepper_motor_speed_ctrl_t * const   p_ctrl,                       /* PRQA S 3673 EOF # Advisory R-8.13 */
                                               stepper_motor_speed_output_t * const p_st_output)
{
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(NULL != p_st_output, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_st_output->f_id_ref             = p_instance_ctrl->f_id_ref;
    p_st_output->f_iq_ref             = p_instance_ctrl->f_iq_ref;
    p_st_output->f_ref_speed_rad_ctrl = p_instance_ctrl->f_ref_speed_rad_ctrl;

    p_st_output->f4_angle_offset_mech_rad = p_instance_ctrl->f4_angle_offset_mech_rad;
    p_st_output->u1_angle_adj_state       = p_instance_ctrl->u1_angle_adj_state;
    p_st_output->u1_adj_count_full_flag   = p_instance_ctrl->u1_adj_count_full_flag;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Speed Control Calculation. Implements @ref stepper_motor_speed_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_SPEED_ParameterUpdate (stepper_motor_speed_ctrl_t * const      p_ctrl,
                                                  stepper_motor_speed_cfg_t const * const p_cfg)
{
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_speed_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    STEPPER_MOTOR_SPEED_ERROR_RETURN(STEPPER_MOTOR_SPEED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_cfg->p_extend;

#if STEPPER_MOTOR_SPEED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->f_rpm2rad = (float) (p_extended_cfg->mtr_param.u2_mtr_pp) * STEPPER_MOTOR_SPEED_TWOPI_60;

    p_instance_ctrl->pi_param.f_ilimit = p_extended_cfg->f_iq_limit * STEPPER_MOTOR_SPEED_ROOT2;
    rm_stepper_motor_speed_pi_gain_calc(&(p_extended_cfg->mtr_param), &(p_extended_cfg->d_param),
                                        &(p_instance_ctrl->pi_param), p_extended_cfg->f_speed_ctrl_period);

    if (STEPPER_MOTOR_SPEED_LPF_ENABLE == p_extended_cfg->u1_lpf)
    {
        rm_stepper_motor_speed_first_order_lpf_gain_calc(&(p_instance_ctrl->st_speed_lpf),
                                                         p_extended_cfg->f_omega_t,
                                                         p_extended_cfg->f_speed_ctrl_period);
    }

    rm_stepper_motor_speed_fluxwkn_init(&(p_instance_ctrl->st_flxwkn),
                                        p_extended_cfg->f_iq_limit * STEPPER_MOTOR_SPEED_ROOT2,
                                        p_extended_cfg->f_input_vdc,
                                        &(p_extended_cfg->mtr_param));

    p_instance_ctrl->u1_enable_flux_weakning = STEPPER_MOTOR_SPEED_FLAG_CLEAR;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_SPEED)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_cyclic
 * Description   : Cyclic process of Speed Control (Call at timer interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_speed_cyclic (timer_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_speed_instance_t const * p_instance =
        (stepper_motor_speed_instance_t const *) p_args->p_context;
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_speed_instance_ctrl_t *) p_instance->p_ctrl;
    stepper_motor_speed_callback_args_t temp_args_t;

    if (NULL != p_instance_ctrl)
    {
        /* Get speed control input data */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = STEPPER_MOTOR_SPEED_EVENT_FORWARD;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }

        /* Perform Speed Control Process */
        if (STEPPER_MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_active)
        {
            /* Set speed control input data */
            if (NULL != p_instance->p_cfg->st_input)
            {
                p_instance->p_api->parameterSet(p_instance->p_ctrl, p_instance->p_cfg->st_input);
            }

            /* main speed and position profiling control */
            p_instance->p_api->speedControl(p_instance->p_ctrl);

            /* Get speed control output data to transfer to current control */
            if (NULL != p_instance->p_cfg->st_output)
            {
                p_instance->p_api->parameterGet(p_instance->p_ctrl, p_instance->p_cfg->st_output);
            }
        }

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = STEPPER_MOTOR_SPEED_EVENT_BACKWARD;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_set_param_ref_speed
 * Description   : Sets parameter for reference speed
 * Arguments     : p_instance_ctrl     - The pointer to speed control instance
 *                 f_ref_speed_rpm     - reference speed [rpm]
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_set_param_ref_speed (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                        float                                       f_ref_speed_rpm)
{
    /* [rpm]->[rad/s] */
    p_instance_ctrl->f_ref_speed_rad = f_ref_speed_rpm * p_instance_ctrl->f_rpm2rad;
}                                      /* End of function rm_stepper_motor_speed_set_param_ref_speed */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_speed_rate_limit
 * Description   : Limits the rate of change of speed reference
 * Arguments     : p_instance_ctrl              - The pointer to speed control instance
 * Return Value  : Limited speed reference
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_speed_rate_limit (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_temp0;
    float f4_temp1;
    float f4_speed_ref_calc_rad;

    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    f4_temp0 = p_instance_ctrl->f_ref_speed_rad - p_instance_ctrl->f_ref_speed_rad_ctrl;
    f4_temp1 =
        fminf((p_extended_cfg->f_limit_speed_change) * STEPPER_MOTOR_SPEED_TWOPI_60, fabsf(f4_temp0));
    f4_speed_ref_calc_rad = p_instance_ctrl->f_ref_speed_rad_ctrl + copysignf(f4_temp1, f4_temp0);

    return f4_speed_ref_calc_rad;
}                                      /* End of function rm_stepper_motor_speed_speed_rate_limit */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_speed_pi
 * Description   : Speed PI control
 * Arguments     : p_instance_ctrl     - The pointer to speed control instance
 *                 f4_speed_rad        - The electrical speed [rad/s]
 * Return Value  : The Iq reference
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_speed_pi (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                              float                                       f_speed_rad)
{
    float f4_iq_ref_calc;

    p_instance_ctrl->pi_param.f_err = p_instance_ctrl->f_ref_speed_rad_ctrl - f_speed_rad;
    f4_iq_ref_calc = rm_stepper_motor_speed_pi_control(&(p_instance_ctrl->pi_param));

    return f4_iq_ref_calc;
}                                      /* End of function rm_stepper_motor_speed_speed_pi */

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_set_speed_ref_resolver
 * Description   : Updates the speed reference
 * Arguments     : p_instance_ctrl - The pointer to the FOC data instance
 * Return Value  : Speed reference
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_set_speed_ref_resolver (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_speed_ref_calc_rad = 0.0F;

    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    stepper_motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;

    switch (p_instance_ctrl->u1_state_speed_ref)
    {
        case STEPPER_MOTOR_SPEED_SPEED_ZERO_CONST:
        {
            /* speed must be zero while angle adjustment */

            if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN == p_instance_ctrl->u1_angle_adj_state)
            {
                /* check control loop mode */
                if (STEPPER_MOTOR_SPEED_LOOP_MODE_SPEED == p_instance_ctrl->st_position_data.e_loop_mode)
                {
                    p_instance_ctrl->u1_state_speed_ref = STEPPER_MOTOR_SPEED_SPEED_CHANGE;
                }
                else if (STEPPER_MOTOR_SPEED_LOOP_MODE_POSITION == p_instance_ctrl->st_position_data.e_loop_mode)
                {
                    p_instance_ctrl->u1_state_speed_ref = STEPPER_MOTOR_SPEED_POSITION_CONTROL;
                }
                else
                {
                    /* Do nothing */
                }
            }

            break;
        }

        case STEPPER_MOTOR_SPEED_POSITION_CONTROL:
        {
            /* check control method mode */
            if (STEPPER_MOTOR_SPEED_METHOD_PID == p_extended_cfg->u1_ctrl_method)
            {
                if (NULL != p_position)
                {
                    p_position->p_api->speedReferencePControlGet(p_position->p_ctrl, &f4_speed_ref_calc_rad);
                }
            }
            else if (STEPPER_MOTOR_SPEED_METHOD_IPD == p_extended_cfg->u1_ctrl_method)
            {
                if (NULL != p_position)
                {
                    p_position->p_api->speedReferenceIpdControlGet(p_position->p_ctrl,
                                                                   (p_extended_cfg->f_max_speed_rad) * STEPPER_MOTOR_SPEED_TWOPI_60,
                                                                   &f4_speed_ref_calc_rad);
                }
            }
            else
            {
                /* Do nothing */
            }

            /* Speed Reference Profiling mode */
            if ((STEPPER_MOTOR_SPEED_STEP_DISABLE == p_instance_ctrl->st_position_data.e_step_mode) &&
                (STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN == p_instance_ctrl->u1_angle_adj_state))
            {
                if (NULL != p_position)
                {
                    /* speed feed-forward control */
                    p_position->p_api->speedReferenceFeedforwardGet(p_position->p_ctrl, &f4_speed_ref_calc_rad);
                }
            }

            break;
        }

        case STEPPER_MOTOR_SPEED_SPEED_CHANGE:
        {
            f4_speed_ref_calc_rad = rm_stepper_motor_speed_speed_rate_limit(p_instance_ctrl);
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* speed reference limit */
    f4_speed_ref_calc_rad = rm_stepper_motor_speed_limitfabs(f4_speed_ref_calc_rad,
                                                             (p_extended_cfg->f_max_speed_rad) *
                                                             STEPPER_MOTOR_SPEED_TWOPI_60);

    /* return speed reference */
    return f4_speed_ref_calc_rad;
}

#endif

/**********************************************************************************************************************
 * Set Current Reference
 **********************************************************************************************************************/

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_set_iq_ref_resolver
 * Description   : Updates the q-axis current reference
 * Arguments     : p_instance_ctrl - The pointer to the ctrl instance
 * Return Value  : Iq reference
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_set_iq_ref_resolver (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_iq_ref_calc    = 0.0F;
    float f4_temp_speed_rad = 0.0F;

    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    stepper_motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;

    if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN == p_instance_ctrl->u1_angle_adj_state)
    {
        if (STEPPER_MOTOR_SPEED_LPF_ENABLE == p_extended_cfg->u1_lpf)
        {
            /* LPF for speed */
            p_instance_ctrl->f_speed_lpf_rad =
                rm_stepper_motor_speed_first_order_lpf(&(p_instance_ctrl->st_speed_lpf), p_instance_ctrl->f_speed_rad);
            f4_temp_speed_rad = p_instance_ctrl->f_speed_lpf_rad;
        }
        else
        {
            /* Use raw speed data */
            f4_temp_speed_rad = p_instance_ctrl->f_speed_rad;
        }

        /*** speed PI control ***/
        if (STEPPER_MOTOR_SPEED_METHOD_PID == p_extended_cfg->u1_ctrl_method)
        {
            f4_iq_ref_calc = rm_stepper_motor_speed_speed_pi(p_instance_ctrl, f4_temp_speed_rad);
        }
        else if (STEPPER_MOTOR_SPEED_METHOD_IPD == p_extended_cfg->u1_ctrl_method)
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
        f4_iq_ref_calc = rm_stepper_motor_speed_limitfabs(f4_iq_ref_calc, p_extended_cfg->f_iq_limit);
    }

    /* return iq reference */
    return f4_iq_ref_calc;
}                                      /* End of function rm_stepper_motor_speed_set_iq_ref_resolver */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_set_id_ref_resolver
 * Description   : Updates the d-axis current reference with Resolver
 * Arguments     : p_instance_ctrl - The pointer of speed control instance
 * Return Value  : Id reference
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_set_id_ref_resolver (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    float f4_id_ref_buff = 0.0F;
    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    uint32_t u4_angle_adj_wait_time = p_extended_cfg->u4_angle_adj_wait_time;

    if (STEPPER_MOTOR_SPEED_MODE_DRIVE != p_instance_ctrl->u1_run_mode)
    {
        /* Flux-weakening process should be ignored unless d-axis current command in certain state */
        p_instance_ctrl->u1_enable_flux_weakning = STEPPER_MOTOR_SPEED_FLAG_CLEAR;
    }

    switch (p_instance_ctrl->u1_state_id_ref)
    {
        case STEPPER_MOTOR_SPEED_ID_UP:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref + p_extended_cfg->ol_param.f4_ol_id_up_step;
            if (f4_id_ref_buff >= p_extended_cfg->ol_param.f4_ol_id_ref)
            {
                f4_id_ref_buff = p_extended_cfg->ol_param.f4_ol_id_ref;
                p_instance_ctrl->u1_state_id_ref = STEPPER_MOTOR_SPEED_ID_CONST;
            }

            break;
        }

        case STEPPER_MOTOR_SPEED_ID_CONST:
        {
            f4_id_ref_buff = p_instance_ctrl->f_id_ref;

            if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG == p_instance_ctrl->u1_angle_adj_state)
            {
                if (p_instance_ctrl->u4_angle_adj_wait_time_cnt >= u4_angle_adj_wait_time)
                {
                    /* Switch state to id reference down */
                    p_instance_ctrl->u1_state_id_ref = STEPPER_MOTOR_SPEED_ID_DOWN;
                }
            }
            else if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG == p_instance_ctrl->u1_angle_adj_state)
            {
                if (STEPPER_MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_adj_count_full_flag)
                {
                    /* Calibration completed, id reference down */
                    p_instance_ctrl->u1_state_id_ref = STEPPER_MOTOR_SPEED_ID_DOWN;

                    /* Reset counter for settle state */
                    p_instance_ctrl->u4_angle_adj_wait_time_cnt = 0U;

                    f4_id_ref_buff = 0.0F;
                }
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        case STEPPER_MOTOR_SPEED_ID_DOWN:
        {
            /* Repeat soft start */
            if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG == p_instance_ctrl->u1_angle_adj_state)
            {
                /* Reset id reference to zero */
                f4_id_ref_buff = 0.0F;

                p_instance_ctrl->u4_angle_adj_wait_time_cnt = 0U;
                p_instance_ctrl->u1_state_id_ref            = STEPPER_MOTOR_SPEED_ID_UP;
                p_instance_ctrl->u1_angle_adj_state         = STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG;
            }
            else if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG == p_instance_ctrl->u1_angle_adj_state)
            {
                /* Reset id reference to zero */
                f4_id_ref_buff = 0.0F;

                /* Mechanical angle offset taken, final wait time for current settle down before close loop control */
                if (p_instance_ctrl->u4_angle_adj_wait_time_cnt > p_extended_cfg->u4_angle_adj_sample_wait_calc)
                {
                    p_instance_ctrl->u4_angle_adj_wait_time_cnt = 0U;
                    p_instance_ctrl->u1_state_id_ref            = STEPPER_MOTOR_SPEED_ID_ZERO_CONST;
                    p_instance_ctrl->u1_state_iq_ref            = STEPPER_MOTOR_SPEED_IQ_SPEED_PI_OUTPUT;
                    p_instance_ctrl->u1_angle_adj_state         = STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN;
                }
                else
                {
                    p_instance_ctrl->u4_angle_adj_wait_time_cnt++;
                }
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        case STEPPER_MOTOR_SPEED_ID_ZERO_CONST:
        case STEPPER_MOTOR_SPEED_ID_FLUXWKN:
        {
            if (STEPPER_MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
            {
                /* Enables the Flux-weakening when the open-loop has completely ended */
                p_instance_ctrl->u1_enable_flux_weakning = STEPPER_MOTOR_SPEED_FLAG_SET;
                if (1U == rm_stepper_motor_speed_fluxwkn_check_bypass(&(p_instance_ctrl->st_flxwkn)))
                {
                    p_instance_ctrl->u1_state_id_ref = STEPPER_MOTOR_SPEED_ID_FLUXWKN;
                }
                else
                {
                    p_instance_ctrl->u1_state_id_ref = STEPPER_MOTOR_SPEED_ID_ZERO_CONST;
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
}                                      /* End of function rm_stepper_motor_speed_set_id_ref_resolver */

#endif

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_pi_control
 * Description   : PI control
 * Arguments     : pi_ctrl - The pointer to the PI control structure
 * Return Value  : PI control output value
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_pi_control (stepper_motor_speed_pi_params_t * pi_ctrl)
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
    f4_refi         = rm_stepper_motor_speed_limitfabs(f4_refi, f4_ilimit);
    pi_ctrl->f_refi = f4_refi;

    f4_ref = f4_refp + f4_refi;        /* PI output */

    return f4_ref;
} /* End of function rm_stepper_motor_speed_pi_control */

#if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_speed_control_resolver
 * Description   : Calculates the d/q-axis current reference for resolver
 * Arguments     : p_instance_ctrl - The pointer to the speed control structure
 *                 p_id_ref- The pointer to the d-axis control current
 *                 p_iq_ref- The pointer to the q-axis control current
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_speed_control_resolver (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                           float                                     * p_id_ref,
                                                           float                                     * p_iq_ref)
{
    float f4_idq_ref[2] = {0.0F, 0.0F};
    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    stepper_motor_position_instance_t const * p_position = p_instance_ctrl->p_position_instance;
    stepper_motor_position_ctrl_mode_t        pos_ctrl_mode;

    if (STEPPER_MOTOR_SPEED_FLAG_SET == p_instance_ctrl->st_input.u1_flag_get_iref)
    {
        switch (p_instance_ctrl->u1_run_mode)
        {
            case STEPPER_MOTOR_SPEED_MODE_OFFSET_ADJUST:
            {
                if (STEPPER_MOTOR_SPEED_OFAJ_POS_OFFSET == p_instance_ctrl->u1_offset_adj_mode)
                {
                    rm_stepper_motor_speed_pos_offset_adjust_resolver(p_instance_ctrl);
                }

                break;
            }

            case STEPPER_MOTOR_SPEED_MODE_DRIVE:
            {
                if (STEPPER_MOTOR_SPEED_STEP_ENABLE == p_instance_ctrl->st_position_data.e_step_mode)
                {
                    pos_ctrl_mode = STEPPER_MOTOR_POSITION_CTRL_MODE_STEP;
                }
                else
                {
                    pos_ctrl_mode = STEPPER_MOTOR_POSITION_CTRL_MODE_TRAPEZOID;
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

                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }

        p_instance_ctrl->f_ref_speed_rad_ctrl = rm_stepper_motor_speed_set_speed_ref_resolver(p_instance_ctrl);
        f4_idq_ref[1] = rm_stepper_motor_speed_set_iq_ref_resolver(p_instance_ctrl);
        f4_idq_ref[0] = rm_stepper_motor_speed_set_id_ref_resolver(p_instance_ctrl);

        /* Flux weakening */
        if (STEPPER_MOTOR_SPEED_FLUX_WEAKEN_ENABLE == p_extended_cfg->u1_flux_weakening)
        {
            /* This function will over-write the dq-axis current command */
            rm_stepper_motor_speed_flux_weaken_calc(p_instance_ctrl, &(f4_idq_ref[0]), &(f4_idq_ref[1]));
        }

        *p_id_ref = f4_idq_ref[0];
        *p_iq_ref = f4_idq_ref[1];
    }
}                                      /* End of function rm_stepper_motor_speed_speed_control_resolver */

#endif /* End of #if (STEPPER_MOTOR_SPEED_CFG_POSITION_SUPPORTED == 1)*/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_flux_weaken_calc
 * Description   : Calculates the d-axis current reference when flux weaken is enabled
 * Arguments     : p_instance_ctrl - The pointer to the speed control structure
 *                 p_id_ref- The pointer to the d-axis control current
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_flux_weaken_calc (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl,
                                                     float                                     * p_id_ref,
                                                     float                                     * p_iq_ref)
{
    float f4_idq_ref[2] = {0.0F, 0.0F};
    float f4_idq_ad[2]  = {0.0F, 0.0F};

    /* This function will over-write the dq-axis current command */
    f4_idq_ref[0] = *p_id_ref;
    f4_idq_ref[1] = *p_iq_ref;

    if (STEPPER_MOTOR_SPEED_FLAG_SET == p_instance_ctrl->u1_enable_flux_weakning)
    {
        rm_stepper_motor_speed_fluxwkn_set_vamax(&(p_instance_ctrl->st_flxwkn), p_instance_ctrl->f_vamax);

        if ((0.0F < p_instance_ctrl->f_speed_rad) ||
            (0.0F > p_instance_ctrl->f_speed_rad))
        {
            /* Use the static maximum current instead of dynamic measured dq current
             *  to determine the voltage margin in flux-weakening calculation */
            f4_idq_ad[0] = 0.0f;
            float f4_nominal_current = p_instance_ctrl->st_flxwkn.p_motor_parameter->f4_nominal_current_rms;

            f4_idq_ad[1] = f4_nominal_current * STEPPER_MOTOR_COMMON_CFG_IA_MAX_CALC_MULT;
            (void) rm_stepper_motor_speed_fluxwkn_run(&(p_instance_ctrl->st_flxwkn), p_instance_ctrl->f_speed_rad,
                                                      &(f4_idq_ad[0]), &(f4_idq_ref[0]));
        }

        if (f4_idq_ref[0] > 0.0F)
        {
            f4_idq_ref[0] = 0.0F;
        }
    }

    *p_id_ref = f4_idq_ref[0];
    *p_iq_ref = f4_idq_ref[1];
}                                      /* End of rm_stepper_motor_speed_flux_weaken_calc */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_pos_offset_adjust_resolver
 * Description   : Peform angle offset calculation for Resolver sensor type
 * Arguments     : p_instance_ctrl - The pointer to the speed control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_pos_offset_adjust_resolver (
    stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    stepper_motor_speed_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_speed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    uint32_t u4_angle_adj_wait_time   = p_extended_cfg->u4_angle_adj_wait_time;
    uint32_t u4_angle_adj_sample_calc = p_extended_cfg->u4_angle_adj_sample_calc;

    /* Increase adjustment counter */
    p_instance_ctrl->u4_angle_adj_wait_time_cnt++;

    switch (p_instance_ctrl->u1_angle_adj_state)
    {
        case STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG:
        {
            /* Do nothing */
            break;
        }

        case STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG:
        {
            if (STEPPER_MOTOR_SPEED_ID_CONST == p_instance_ctrl->u1_state_id_ref)
            {
                if ((p_instance_ctrl->u4_angle_adj_wait_time_cnt <
                     (u4_angle_adj_wait_time + u4_angle_adj_sample_calc)) &&
                    (p_instance_ctrl->u4_angle_adj_wait_time_cnt >= u4_angle_adj_wait_time))
                {
                    /* Sum the mechanical angle offset value in range after motor aligned using sin cos */
                    float f4_temp_offset = STEPPER_MOTOR_SPEED_TWOPI - p_instance_ctrl->f_rotor_mech_angle;

                    p_instance_ctrl->f4_angle_adj_offset_sin_sum += sinf(f4_temp_offset);
                    p_instance_ctrl->f4_angle_adj_offset_cos_sum += cosf(f4_temp_offset);
                }
                else if (p_instance_ctrl->u4_angle_adj_wait_time_cnt >=
                         (u4_angle_adj_wait_time + u4_angle_adj_sample_calc))
                {
                    /* Calculate average position of mechanical angle offset */
                    p_instance_ctrl->f4_angle_offset_mech_rad = atan2f(p_instance_ctrl->f4_angle_adj_offset_sin_sum,
                                                                       p_instance_ctrl->f4_angle_adj_offset_cos_sum);

                    /* Angle offset calibration finished - Wait for d-current to settle down */
                    p_instance_ctrl->u1_adj_count_full_flag = STEPPER_MOTOR_SPEED_FLAG_SET;
                }
                else
                {
                    /* Do nothing */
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
}                                      /* End of rm_stepper_motor_speed_pos_offset_adjust_resolver */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_reset
 * Description   : Resets Speed control module
 * Arguments     : p_instance_ctrl - The pointer to the Speed control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_reset (stepper_motor_speed_instance_ctrl_t * const p_instance_ctrl)
{
    /* State and Flag control */
    p_instance_ctrl->u1_active          = STEPPER_MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->u1_run_mode        = STEPPER_MOTOR_SPEED_MODE_INIT;
    p_instance_ctrl->u1_state_speed_ref = STEPPER_MOTOR_SPEED_SPEED_ZERO_CONST;

    p_instance_ctrl->u1_flag_get_iref = STEPPER_MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->u1_state_id_ref  = STEPPER_MOTOR_SPEED_ID_UP;
    p_instance_ctrl->u1_state_iq_ref  = STEPPER_MOTOR_SPEED_IQ_ZERO_CONST;

    p_instance_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_SPEED_OFAJ_CRNT_OFFSET;
    p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG;

    /* Offset related parameters */
    p_instance_ctrl->u4_angle_adj_wait_time_cnt  = 0U;
    p_instance_ctrl->u1_adj_count_full_flag      = STEPPER_MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->f4_angle_adj_offset_sin_sum = 0.0F;
    p_instance_ctrl->f4_angle_adj_offset_cos_sum = 0.0F;
    p_instance_ctrl->f4_angle_offset_mech_rad    = 0.0F;

    /* Current related parameters */
    p_instance_ctrl->f_id_ref = 0.0F;
    p_instance_ctrl->f_iq_ref = 0.0F;
    p_instance_ctrl->f_vamax  = 0.0F;

    /* Speed and position related parameters */
    p_instance_ctrl->f_speed_rad        = 0.0F;
    p_instance_ctrl->f_speed_lpf_rad    = 0.0F;
    p_instance_ctrl->f_rotor_elec_angle = 0.0F;
    p_instance_ctrl->f_rotor_mech_angle = 0.0F;
    p_instance_ctrl->f_position_rad     = 0.0F;

    p_instance_ctrl->f_ref_speed_rad_ctrl = 0.0F;
    p_instance_ctrl->f_ref_speed_rad      = 0.0F;

    /* Input structure reset */
    p_instance_ctrl->st_input.f_vamax            = 0.0F;
    p_instance_ctrl->st_input.f_speed_rad        = 0.0F;
    p_instance_ctrl->st_input.f_rotor_elec_angle = 0.0F;
    p_instance_ctrl->st_input.f_rotor_mech_angle = 0.0F;
    p_instance_ctrl->st_input.f_position_rad     = 0.0F;
    p_instance_ctrl->st_input.u1_run_mode        = STEPPER_MOTOR_SPEED_MODE_INIT;
    p_instance_ctrl->st_input.u1_flag_get_iref   = STEPPER_MOTOR_SPEED_FLAG_CLEAR;
    p_instance_ctrl->st_input.u1_offset_adj_mode = STEPPER_MOTOR_SPEED_OFAJ_CRNT_OFFSET;
    p_instance_ctrl->st_input.u1_angle_adj_state = STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG;

    /* Position control related parameters */
    p_instance_ctrl->st_position_data.e_loop_mode               = STEPPER_MOTOR_SPEED_LOOP_MODE_SPEED;
    p_instance_ctrl->st_position_data.e_step_mode               = STEPPER_MOTOR_SPEED_STEP_DISABLE;
    p_instance_ctrl->st_position_data.position_reference_degree = 0;

    /* Speed PI parameters */
    p_instance_ctrl->pi_param.f_err  = 0.0F;
    p_instance_ctrl->pi_param.f_refi = 0.0F;
}                                      /* End of rm_stepper_motor_speed_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_limitfabs
 * Description   : Limit with absolute value
 * Arguments     : f4_value       - Target value
 *                 f4_limit_value - Limit
 * Return Value  : Limited value
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_limitfabs (float f4_value, float f4_limit_value)
{
    float f4_temp0        = 0.0F;
    float f4_return_value = f4_value;

    f4_temp0 = fabsf(f4_value);
    if (f4_temp0 > f4_limit_value)
    {
        f4_return_value = copysignf(f4_limit_value, f4_value);
    }

    return f4_return_value;
}                                      /* End of function rm_stepper_motor_speed_limitfabs */

/***********************************************************************************************************************
 * Low Pass Filter for Speed
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_first_order_lpf_init
 * Description   : Initialize First Order LPF
 * Arguments     : st_lpf - First order LPF structure (pointer)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_first_order_lpf_init (stepper_motor_speed_lpf_t * st_lpf)
{
    st_lpf->f_pre_output = 0.0F;
    st_lpf->f_pre_input  = 0.0F;
    st_lpf->f_omega_t    = 0.0F;
    st_lpf->f_gain_ka    = 0.0F;
    st_lpf->f_gain_kb    = 0.0F;
}                                      /* End of function rm_stepper_motor_speed_first_order_lpf_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_speed_first_order_lpf_gain_calc
 * Description   : Calculate the gain of First Order LPF
 * Arguments     : st_lpf          - First order LPF structure (pointer)
 *                 f4_omega        - Natural frequency
 *                 f4_ctrl_period  - Control period
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_speed_first_order_lpf_gain_calc (stepper_motor_speed_lpf_t * st_lpf,
                                                              float                       f_omega,
                                                              float                       f_ctrl_period)
{
    st_lpf->f_omega_t = (STEPPER_MOTOR_SPEED_TWOPI * f_omega) * f_ctrl_period;
    st_lpf->f_gain_ka = (STEPPER_MOTOR_SPEED_MULTIPLE_2 - st_lpf->f_omega_t) /
                        (st_lpf->f_omega_t + STEPPER_MOTOR_SPEED_MULTIPLE_2);
    st_lpf->f_gain_kb = st_lpf->f_omega_t / (st_lpf->f_omega_t + STEPPER_MOTOR_SPEED_MULTIPLE_2);
}                                      /* End of function rm_motor_speed_first_order_lpf_gain_calc */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_speed_first_order_lpf
 * Description   : First Order LPF
 * Arguments     : p_lpf   - First order LPF structure (pointer)
 *               : f4_input - Input value
 * Return Value  : Filtered value
 **********************************************************************************************************************/
static float rm_stepper_motor_speed_first_order_lpf (stepper_motor_speed_lpf_t * p_lpf, float f_input)
{
    float f_temp0;

    f_temp0  = (p_lpf->f_gain_ka * p_lpf->f_pre_output);
    f_temp0 += (p_lpf->f_gain_kb * (f_input + p_lpf->f_pre_input));

    p_lpf->f_pre_input  = f_input;
    p_lpf->f_pre_output = f_temp0;

    return f_temp0;
}                                      /* End of function rm_stepper_motor_speed_first_order_lpf */
