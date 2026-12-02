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
#include "rm_motor_current.h"                       /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_motor_current_library.h"
#include "bsp_api.h"
#include "bsp_cfg.h"
#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1)) /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
 #include "rm_motor_sense_resolver.h"
#endif
#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
 #include "r_enca_api.h"
 #include "rm_motor_sense_encoder.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#ifndef MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
 #define MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE    (0)
#endif

/* "MCPC" in ASCII, used to determine if channel is open */
#define     MOTOR_CURRENT_OPEN                      (0X4D435043U)
#define     MOTOR_CURRENT_CLOSE                     (0U)

#define     MOTOR_CURRENT_FLG_CLR                   (0U)                          /* For flag clear */
#define     MOTOR_CURRENT_FLG_SET                   (1U)                          /* For flag set */

#define     MOTOR_CURRENT_PI                        (3.14159265358979F)
#define     MOTOR_CURRENT_TWOPI                     (MOTOR_CURRENT_PI * 2.0F)
#define     MOTOR_CURRENT_60_TWOPI                  (60.0F / MOTOR_CURRENT_TWOPI) /* To translate rad/s => rpm */
#define     MOTOR_CURRENT_SQRT_2                    (1.41421356F)                 /* Sqrt(2) */
#define     MOTOR_CURRENT_SQRT_3                    (1.7320508F)                  /* Sqrt(3) */
#define     MOTOR_CURRENT_DIV_KHZ                   (0.001F)
#define     MOTOR_CURRENT_FLOAT_EPSILON             (1.0e-6F)

#ifndef MOTOR_CURRENT_ERROR_RETURN
 #define    MOTOR_CURRENT_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* A/D conversion finish interrupt routine */
/* Process from "A/D conversion" to "PWM Modulation" */
void rm_motor_current_cyclic(motor_driver_callback_args_t const * p_args);

/* Process to get rotor angle and speed information from angle module */
static void rm_motor_current_angle_cyclic(motor_current_instance_t const * p_instance);

/* static functions */
static void rm_motor_current_current_control_close_loop(motor_current_instance_t const * p_instance,
                                                        float                            f_iu_ad, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                        float                            f_iv_ad,
                                                        float                            f_iw_ad,
                                                        float                            f_vdc_ad);

static void  rm_motor_current_reset(motor_current_instance_ctrl_t * const p_ctrl); /* PRQA S 1710 # Advisory D-4.5 */
static void  rm_motor_current_init_input(motor_current_input_t * p_input);
static void  rm_motor_current_init_output(motor_current_output_t * p_output);
static float rm_motor_current_limit_abs(float f4_value, float f4_limit_value);
static void  rm_motor_current_pi_calculation(motor_current_instance_ctrl_t * const p_ctrl);
static float rm_motor_current_pi_control(motor_current_pi_params_t * pi_ctrl);
static void  rm_motor_current_decoupling(motor_current_instance_ctrl_t * const   p_ctrl,
                                         float                                   f_speed_rad,
                                         const motor_current_motor_parameter_t * p_mtr);
static void rm_motor_current_voltage_limit_dq(motor_current_instance_ctrl_t * const p_ctrl);
static void rm_motor_current_voltage_limit_uvw(motor_current_instance_ctrl_t * const p_ctrl);
static void rm_motor_current_anti_windup_backcalc(motor_current_pi_params_t * pi_ctrl,
                                                  float                       f4_v_ff,
                                                  float                       f4_v_comp_ff,
                                                  float                       f4_v_before_lim,
                                                  float                       f4_v_after_lim);
static void rm_motor_current_transform_uvw_dq_abs(const float f_angle, const float * f_uvw, float * f_dq);
static void rm_motor_current_transform_dq_uvw_abs(const float f_angle, const float * f_dq, float * f_uvw);

static float rm_motor_current_sample_delay_compensation(float f4_angle_rad,
                                                        float f4_speed_rad,
                                                        float f4_ctrl_period,
                                                        float f4_magnitude);

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1) || MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
static void rm_motor_current_forced_voltage_output(motor_current_instance_ctrl_t * const p_ctrl,
                                                   motor_driver_instance_t const * const p_driver_instance);

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
static void rm_motor_current_angle_cyclic_resolver(motor_current_instance_t const * p_instance);

static void rm_motor_current_resolver_switch_state(motor_current_instance_t const * p_instance,
                                                   float                            f_iu_ad,
                                                   float                            f_iv_ad,
                                                   float                            f_iw_ad,
                                                   float                            f_vdc_ad);

static void rm_motor_copy_current_angle_resolver(motor_current_output_t       * p_st_output,
                                                 motor_sense_resolver_input_t * p_st_input);
static void rm_motor_current_angle_ofs_get_resolver(motor_current_instance_ctrl_t * const p_instance_ctrl);

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_SENSORLESS == (1) || MOTOR_CURRENT_CFG_SENSOR_TYPE_HALL == (1))
static void rm_motor_current_common_switch_state(motor_current_instance_t const * p_instance,
                                                 float                            f_iu_ad,
                                                 float                            f_iv_ad,
                                                 float                            f_iw_ad,
                                                 float                            f_vdc_ad);

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_SENSORLESS == (1))
static void rm_motor_current_angle_cyclic_sensorless(motor_current_instance_t const * p_instance);

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_HALL == (1))
static void rm_motor_current_angle_cyclic_hall(motor_current_instance_t const * p_instance);

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
static void rm_motor_current_angle_cyclic_encoder(motor_current_instance_t const * p_instance);

static void rm_motor_current_encoder_switch_state(motor_current_instance_t const * p_instance,
                                                  float                            f_iu_ad,
                                                  float                            f_iv_ad,
                                                  float                            f_iw_ad,
                                                  float                            f_vdc_ad);

static void rm_motor_copy_current_angle_encoder(motor_current_output_t      * p_st_output,
                                                motor_sense_encoder_input_t * p_st_input);
static void rm_motor_current_angle_ofs_get_encoder(motor_current_instance_ctrl_t * const p_instance_ctrl);
void        rm_motor_current_enca_z_signal_clear(enca_callback_args_t * p_args);

static int32_t  rm_motor_current_encoder_delta_calc(uint16_t u2_sample, uint16_t u2_ref, uint16_t u2_cpr);
static int32_t  rm_motor_current_encoder_average_calc(int32_t s4_sum, uint16_t u2_count);
static uint16_t rm_motor_current_encoder_wrap_0_cpr(int32_t s4_count, uint16_t u2_cpr);
static void     rm_motor_current_encoder_z_search_timeout(motor_current_instance_ctrl_t * const p_instance_ctrl);

#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

const motor_current_api_t g_motor_current_on_motor_current = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                = RM_MOTOR_CURRENT_Open,            /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close               = RM_MOTOR_CURRENT_Close,
    .reset               = RM_MOTOR_CURRENT_Reset,
    .run                 = RM_MOTOR_CURRENT_Run,
    .parameterSet        = RM_MOTOR_CURRENT_ParameterSet,
    .currentReferenceSet = RM_MOTOR_CURRENT_CurrentReferenceSet,
    .speedPhaseSet       = RM_MOTOR_CURRENT_SpeedPhaseSet,
    .currentSet          = RM_MOTOR_CURRENT_CurrentSet,
    .parameterGet        = RM_MOTOR_CURRENT_ParameterGet,
    .currentGet          = RM_MOTOR_CURRENT_CurrentGet,
    .phaseVoltageGet     = RM_MOTOR_CURRENT_PhaseVoltageGet,
    .parameterUpdate     = RM_MOTOR_CURRENT_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_CURRENT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Motor Current Module. Implements @ref motor_current_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor Current successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_Open (motor_current_ctrl_t * const p_ctrl, motor_current_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    FSP_ASSERT((NULL) != (p_cfg));
    FSP_ERROR_RETURN(MOTOR_CURRENT_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_current_extended_cfg_t const * p_extended_cfg = (motor_current_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->p_driver_instance = p_cfg->p_motor_driver_instance;
    p_instance_ctrl->p_angle_instance  = p_cfg->p_motor_angle_instance;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_extended_cfg));
    FSP_ASSERT((NULL) != (p_instance_ctrl->p_driver_instance));
    FSP_ASSERT((NULL) != (p_instance_ctrl->p_angle_instance));
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    rm_motor_current_reset(p_instance_ctrl);
    rm_motor_current_init_input(&(p_instance_ctrl->st_input));
    rm_motor_current_init_output(&(p_instance_ctrl->st_output));

    p_instance_ctrl->st_pi_id.f_ilimit = p_extended_cfg->f_ilimit;
    p_instance_ctrl->st_pi_iq.f_ilimit = p_extended_cfg->f_ilimit;

    rm_motor_current_pi_gain_calc(p_extended_cfg->p_motor_parameter,
                                  p_extended_cfg->p_design_parameter,
                                  &(p_instance_ctrl->st_pi_id),
                                  &(p_instance_ctrl->st_pi_iq),
                                  p_extended_cfg->f_current_ctrl_period * MOTOR_CURRENT_DIV_KHZ);

    p_instance_ctrl->st_vcomp.f_comp_v[0]             = p_extended_cfg->f_comp_v[0];
    p_instance_ctrl->st_vcomp.f_comp_v[1]             = p_extended_cfg->f_comp_v[1];
    p_instance_ctrl->st_vcomp.f_comp_v[2]             = p_extended_cfg->f_comp_v[2];
    p_instance_ctrl->st_vcomp.f_comp_v[3]             = p_extended_cfg->f_comp_v[3];
    p_instance_ctrl->st_vcomp.f_comp_v[4]             = p_extended_cfg->f_comp_v[4];
    p_instance_ctrl->st_vcomp.f_comp_i[0]             = p_extended_cfg->f_comp_i[0];
    p_instance_ctrl->st_vcomp.f_comp_i[1]             = p_extended_cfg->f_comp_i[1];
    p_instance_ctrl->st_vcomp.f_comp_i[2]             = p_extended_cfg->f_comp_i[2];
    p_instance_ctrl->st_vcomp.f_comp_i[3]             = p_extended_cfg->f_comp_i[3];
    p_instance_ctrl->st_vcomp.f_comp_i[4]             = p_extended_cfg->f_comp_i[4];
    p_instance_ctrl->st_vcomp.u1_volt_err_comp_enable = p_extended_cfg->vcomp_enable;
    rm_motor_voltage_error_compensation_init(&(p_instance_ctrl->st_vcomp));

    /* Open Motor Driver Access Module */
    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->open(p_instance_ctrl->p_driver_instance->p_ctrl,
                                                              p_instance_ctrl->p_driver_instance->p_cfg);
    }

    /* Open Motor Angle Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_angle_instance)
        {
            err = p_instance_ctrl->p_angle_instance->p_api->open(p_instance_ctrl->p_angle_instance->p_ctrl,
                                                                 p_instance_ctrl->p_angle_instance->p_cfg);
        }
    }

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
    if ((FSP_SUCCESS == err) && (MOTOR_CURRENT_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type))
    {
        if (NULL != p_instance_ctrl->p_angle_instance->p_ctrl)
        {
            motor_sense_encoder_instance_ctrl_t * const p_angle_instance_ctrl =
                (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_angle_instance->p_ctrl;

            /* Callbackset for ENCA Z pulse signal detection */
            if (NULL != p_angle_instance_ctrl->p_enca)
            {
                err = p_angle_instance_ctrl->p_enca->p_api->callbackSet(p_angle_instance_ctrl->p_enca->p_ctrl,
                                                                        rm_motor_current_enca_z_signal_clear,
                                                                        p_instance_ctrl,
                                                                        NULL);
                if (FSP_SUCCESS == err)
                {
                    err = p_angle_instance_ctrl->p_enca->p_api->start(p_angle_instance_ctrl->p_enca->p_ctrl);
                }
            }
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        /* Mark Motor Current as open */
        p_instance_ctrl->open = MOTOR_CURRENT_OPEN;
    }

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Motor Current Module. Implements @ref motor_current_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_Close (motor_current_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_current_reset(p_instance_ctrl);
    rm_motor_current_init_input(&(p_instance_ctrl->st_input));
    rm_motor_current_init_output(&(p_instance_ctrl->st_output));

    rm_motor_voltage_error_compensation_init(&(p_instance_ctrl->st_vcomp));

    /* Close motor driver access */
    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->close(p_instance_ctrl->p_driver_instance->p_ctrl);
    }

    /* Close motor angle */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_angle_instance)
        {
            err = p_instance_ctrl->p_angle_instance->p_api->close(p_instance_ctrl->p_angle_instance->p_ctrl);
        }
    }

    /* Mark Motor Current as close */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_CURRENT_CLOSE;
    }

    return err;
}                                                                      /* End of function RM_MOTOR_CURRENT_Close */

/*******************************************************************************************************************//**
 * @brief Reset variables of Motor Current Module. Implements @ref motor_current_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_Reset (motor_current_ctrl_t * const p_ctrl) /* PRQA S 1710 # Advisory D-4.5 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_CURRENT_FLG_CLR;

    /* Reset motor driver access */
    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->reset(p_instance_ctrl->p_driver_instance->p_ctrl);
    }

    rm_motor_current_reset(p_instance_ctrl);
    rm_motor_current_init_input(&(p_instance_ctrl->st_input));
    rm_motor_current_init_output(&(p_instance_ctrl->st_output));

    rm_motor_voltage_error_compensation_reset(&(p_instance_ctrl->st_vcomp));

    /* Reset motor angle */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_angle_instance)
        {
            err = p_instance_ctrl->p_angle_instance->p_api->reset(p_instance_ctrl->p_angle_instance->p_ctrl);
        }
    }

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if ((FSP_SUCCESS == err) && (MOTOR_CURRENT_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type))
    {
        if (NULL != p_instance_ctrl->p_angle_instance->p_ctrl)
        {
            motor_sense_encoder_instance_ctrl_t * const p_angle_instance_ctrl =
                (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_angle_instance->p_ctrl;

            /* Callbackset for ENCA Z pulse signal detection */
            if (NULL != p_angle_instance_ctrl->p_enca)
            {
                err = p_angle_instance_ctrl->p_enca->p_api->callbackSet(p_angle_instance_ctrl->p_enca->p_ctrl,
                                                                        rm_motor_current_enca_z_signal_clear,
                                                                        p_instance_ctrl,
                                                                        NULL);
                if (FSP_SUCCESS == err)
                {
                    err = p_angle_instance_ctrl->p_enca->p_api->start(p_angle_instance_ctrl->p_enca->p_ctrl);
                }
            }
        }
    }
#endif

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_Reset */

/*******************************************************************************************************************//**
 * @brief Run (Start) the Current Control. Implements @ref motor_current_api_t::run
 *
 * @retval FSP_SUCCESS              Successfully run.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_Run (motor_current_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_CURRENT_FLG_SET;

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_Run */

/*******************************************************************************************************************//**
 * @brief Set (Input) Parameter Data. Implements @ref motor_current_api_t::parameterSet
 *
 * @retval FSP_SUCCESS              Successfully parameter data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input argument error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_ParameterSet (motor_current_ctrl_t * const        p_ctrl,
                                         motor_current_input_t const * const p_st_input)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_CURRENT_ERROR_RETURN(NULL != p_st_input, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->st_input = *p_st_input;

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_ParameterSet */

/*******************************************************************************************************************//**
 * @brief Set Current Reference Data. Implements @ref motor_current_api_t::currentReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully current reference data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_CurrentReferenceSet (motor_current_ctrl_t * const p_ctrl,
                                                float const                  id_reference,
                                                float const                  iq_reference)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_id_ref = id_reference;
    p_instance_ctrl->f_iq_ref = iq_reference;

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_CurrentReferenceSet */

/*******************************************************************************************************************//**
 * @brief Set Current Speed & rotor phase Data. Implements @ref motor_current_api_t::speedPhaseSet
 *
 * @retval FSP_SUCCESS              Successfully current speed & rotor phase data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_SpeedPhaseSet (motor_current_ctrl_t * const p_ctrl, float const speed, float const phase)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_speed_rad   = speed;
    p_instance_ctrl->f_rotor_angle = phase;

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_SpeedPhaseSet */

/*******************************************************************************************************************//**
 * @brief Set d/q-axis Current & Voltage Data. Implements @ref motor_current_api_t::currentSet
 *
 * @retval FSP_SUCCESS              Successfully d/q-axis current & voltage data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_CurrentSet (motor_current_ctrl_t * const                p_ctrl,
                                       motor_current_input_current_t const * const p_st_current,
                                       motor_current_input_voltage_t const * const p_st_voltage)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    FSP_ASSERT((NULL) != (p_st_current));
    FSP_ASSERT((NULL) != (p_st_voltage));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_CURRENT_ERROR_RETURN(p_st_voltage->vdc >= 0.0F, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->f_iu_ad     = p_st_current->iu;
    p_instance_ctrl->f_iv_ad     = p_st_current->iv;
    p_instance_ctrl->f_iw_ad     = p_st_current->iw;
    p_instance_ctrl->f_vdc_ad    = p_st_voltage->vdc;
    p_instance_ctrl->f_v_amp_max = p_st_voltage->va_max;

    return err;
}                                                                                                     /* End of function RM_MOTOR_CURRENT_CurrentSet */

/*******************************************************************************************************************//**
 * @brief Get Output Parameters. Implements @ref motor_current_api_t::parameterGet
 *
 * @retval FSP_SUCCESS              Successful output parameters get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_ParameterGet (motor_current_ctrl_t * const   p_ctrl,                       /* PRQA S 3673 # Advisory R-8.13 */
                                         motor_current_output_t * const p_st_output)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_CURRENT_ERROR_RETURN(NULL != p_st_output, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_st_output->f_id        = p_instance_ctrl->f_id_ad;
    p_st_output->f_iq        = p_instance_ctrl->f_iq_ad;
    p_st_output->f_vamax     = p_instance_ctrl->f_v_amp_max;
    p_st_output->f_speed_rad = p_instance_ctrl->f_speed_rad;
    p_st_output->f_speed_rpm = p_instance_ctrl->f_speed_rad / (float) p_extended_cfg->p_motor_parameter->u2_mtr_pp *
                               MOTOR_CURRENT_60_TWOPI;
    p_st_output->f_rotor_angle    = p_instance_ctrl->f_rotor_angle;
    p_st_output->f_position_rad   = p_instance_ctrl->f_position_rad;
    p_st_output->f_ed             = p_instance_ctrl->f_ed;
    p_st_output->f_eq             = p_instance_ctrl->f_eq;
    p_st_output->f_phase_err_rad  = p_instance_ctrl->f_phase_err;
    p_st_output->u1_flag_get_iref = p_instance_ctrl->u1_flag_crnt_offset;

    if (MOTOR_CURRENT_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type)
    {
        p_st_output->u1_adjust_status     = (uint8_t) p_instance_ctrl->e_adjust_status;
        p_st_output->u1_adjust_count_full = p_instance_ctrl->u1_adjust_count_full;
#ifdef BSP_OVERRIDE_MOTOR_CURRENT_OUTPUT_T
        p_st_output->u2_angle_count_offset = p_instance_ctrl->u2_mech_offset;
#endif
    }
    else if (MOTOR_CURRENT_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
        p_st_output->u1_adjust_status     = (uint8_t) p_instance_ctrl->e_adjust_status;
        p_st_output->u1_adjust_count_full = p_instance_ctrl->u1_adjust_count_full;
#ifdef BSP_OVERRIDE_MOTOR_CURRENT_OUTPUT_T
        p_st_output->f4_angle_offset = p_instance_ctrl->f_mech_angle_offset_rad;
#endif
    }
    else
    {
        /* Do nothing */
    }

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_ParameterGet */

/*******************************************************************************************************************//**
 * @brief Get d/q-axis Current. Implements @ref motor_current_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful d/q-axis current data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_CurrentGet (motor_current_ctrl_t * const p_ctrl, float * const p_id, float * const p_iq)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;
#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_CURRENT_ERROR_RETURN(NULL != p_id, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_CURRENT_ERROR_RETURN(NULL != p_iq, FSP_ERR_INVALID_ARGUMENT);
#endif

    rm_motor_current_transform_uvw_dq_abs(p_instance_ctrl->f_rotor_angle, &(p_instance_ctrl->f_iu_ad),
                                          &(p_instance_ctrl->f_id_ad));

    *p_id = p_instance_ctrl->f_id_ad;
    *p_iq = p_instance_ctrl->f_iq_ad;

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_CurrentGet */

/*******************************************************************************************************************//**
 * @brief Gets the set phase voltage. Implements @ref motor_current_api_t::phaseVoltageGet
 *
 * @retval FSP_SUCCESS              Successful phase voltage get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_PhaseVoltageGet (motor_current_ctrl_t * const        p_ctrl,
                                            motor_current_get_voltage_t * const p_voltage)
{
    float     f4_iuvw_ref[3] = {0.0F, 0.0F, 0.0F};
    fsp_err_t err            = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_CURRENT_ERROR_RETURN(NULL != p_voltage, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Secondary safety bound for the integral term (back-calc clamp), capped by Va_max headroom */
    float f4_target_ilimit = fminf(p_extended_cfg->f_ilimit, p_instance_ctrl->f_v_amp_max);
    p_instance_ctrl->st_pi_id.f_ilimit = f4_target_ilimit;
    p_instance_ctrl->st_pi_iq.f_ilimit = f4_target_ilimit;

    /* PI control - integrator free-running, no internal clamp (anti-windup handled downstream) */
    rm_motor_current_pi_calculation(p_instance_ctrl);

    float f4_vd_before_decoupling = p_instance_ctrl->f_vd_ref;
    float f4_vq_before_decoupling = p_instance_ctrl->f_vq_ref;

    /* Decoupling control - adds cross-coupling feedforward */
    rm_motor_current_decoupling(p_instance_ctrl, p_instance_ctrl->f_speed_rad, p_extended_cfg->p_motor_parameter);

    /* Decoupling feedforward delta - used later by back-calc (target formula only) */
    float f4_vd_ff = p_instance_ctrl->f_vd_ref - f4_vd_before_decoupling;
    float f4_vq_ff = p_instance_ctrl->f_vq_ref - f4_vq_before_decoupling;

    /* Snapshot PI + decoupling output, BEFORE dq voltage limiting - back-calc reference point */
    float f4_vd_before_lim = p_instance_ctrl->f_vd_ref;
    float f4_vq_before_lim = p_instance_ctrl->f_vq_ref;

    /* Circular, d-axis-priority voltage clamp to Va_max */
    rm_motor_current_voltage_limit_dq(p_instance_ctrl);

    /* Rotor angle update - same angle reused below for both the compensation and final transform */
    if (MOTOR_CURRENT_SAMPLE_DELAY_COMPENSATION_ENABLE == p_extended_cfg->u1_sample_delay_comp_enable)
    {
        p_instance_ctrl->f_rotor_angle =
            rm_motor_current_sample_delay_compensation(p_instance_ctrl->f_rotor_angle,
                                                       p_instance_ctrl->f_speed_rad,
                                                       p_extended_cfg->f_current_ctrl_period * MOTOR_CURRENT_DIV_KHZ,
                                                       p_extended_cfg->f_period_magnitude_value);
    }

    /* Compute voltage error compensation (uvw), NOT yet applied to the output */
    rm_motor_current_transform_dq_uvw_abs(p_instance_ctrl->f_rotor_angle,
                                          &(p_instance_ctrl->f_id_ref),
                                          &(f4_iuvw_ref[0]));

    rm_motor_voltage_error_compensation_calc(&(p_instance_ctrl->st_vcomp), &(f4_iuvw_ref[0]),
                                             p_instance_ctrl->f_vdc_ad);

    /* Map compensation to dq - same convention as Va_max, so it can be compared/added directly */
    float f4_comp_dq[2];
    rm_motor_current_transform_uvw_dq_abs(p_instance_ctrl->f_rotor_angle,
                                          p_instance_ctrl->st_vcomp.f_volt_comp_array,
                                          f4_comp_dq);

    /* Headroom-scaling: shrink compensation only, never the fundamental, if headroom is tight */
    float f4_fund_mag = sqrtf((p_instance_ctrl->f_vd_ref * p_instance_ctrl->f_vd_ref) +
                              (p_instance_ctrl->f_vq_ref * p_instance_ctrl->f_vq_ref));
    float f4_comp_mag = sqrtf((f4_comp_dq[0] * f4_comp_dq[0]) + (f4_comp_dq[1] * f4_comp_dq[1]));
    float f4_headroom = p_instance_ctrl->f_v_amp_max - f4_fund_mag;
    if (f4_headroom < 0.0F)
    {
        f4_headroom = 0.0F;
    }

    float f4_comp_scale = 1.0F;
    if (f4_comp_mag > f4_headroom)
    {
        if (f4_comp_mag > 0.0F)
        {
            f4_comp_scale = f4_headroom / f4_comp_mag;
        }
        else
        {
            f4_comp_scale = 0.0F;
        }
    }

    float f4_final_dq[2];
    f4_final_dq[0] = p_instance_ctrl->f_vd_ref + (f4_comp_dq[0] * f4_comp_scale);
    f4_final_dq[1] = p_instance_ctrl->f_vq_ref + (f4_comp_dq[1] * f4_comp_scale);

    /* Back-calculation anti-windup, d and q axes independently */
    rm_motor_current_anti_windup_backcalc(&(p_instance_ctrl->st_pi_id),
                                          f4_vd_ff + (f4_comp_dq[0] * f4_comp_scale), /* total feedforward */
                                          f4_comp_dq[0] * f4_comp_scale,              /* compensation only */
                                          f4_vd_before_lim,
                                          f4_final_dq[0]);
    rm_motor_current_anti_windup_backcalc(&(p_instance_ctrl->st_pi_iq),
                                          f4_vq_ff + (f4_comp_dq[1] * f4_comp_scale), /* total feedforward */
                                          f4_comp_dq[1] * f4_comp_scale,              /* compensation only */
                                          f4_vq_before_lim,
                                          f4_final_dq[1]);

    p_voltage->vd_reference = f4_final_dq[0];
    p_voltage->vq_reference = f4_final_dq[1];

    /* Single final dq->uvw transform, using the finalized (fundamental + compensation) command */
    rm_motor_current_transform_dq_uvw_abs(p_instance_ctrl->f_rotor_angle, f4_final_dq, &(p_instance_ctrl->f_refu));

    /* Defense-in-depth safety net - corrected Clarke-convention scaling, rarely triggers */
    rm_motor_current_voltage_limit_uvw(p_instance_ctrl);

    p_voltage->u_voltage = p_instance_ctrl->f_refu;
    p_voltage->v_voltage = p_instance_ctrl->f_refv;
    p_voltage->w_voltage = p_instance_ctrl->f_refw;

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_PhaseVoltageGet */

/*******************************************************************************************************************//**
 * @brief Update the parameters of Current Control. Implements @ref motor_current_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully current parameters data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_CURRENT_ParameterUpdate (motor_current_ctrl_t * const      p_ctrl,
                                            motor_current_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_ctrl;

#if MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_CURRENT_ERROR_RETURN(MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT((NULL) != (p_cfg));
#endif

    motor_current_extended_cfg_t const * p_extended_cfg = (motor_current_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->st_pi_id.f_ilimit = p_extended_cfg->f_ilimit;
    p_instance_ctrl->st_pi_iq.f_ilimit = p_extended_cfg->f_ilimit;

    rm_motor_current_pi_gain_calc(p_extended_cfg->p_motor_parameter,
                                  p_extended_cfg->p_design_parameter,
                                  &(p_instance_ctrl->st_pi_id),
                                  &(p_instance_ctrl->st_pi_iq),
                                  p_extended_cfg->f_current_ctrl_period * MOTOR_CURRENT_DIV_KHZ);

    rm_motor_voltage_error_compensation_init(&(p_instance_ctrl->st_vcomp));

    return err;
}                                      /* End of function RM_MOTOR_CURRENT_ParameterUpdate */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_CURRENT)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_current_encoder_cyclic
 * Description   : Wrapper Cyclic Process of Encoder Control by Current Control
 * Arguments     : p_ctrl - The pointer to current control
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_current_encoder_cyclic (motor_current_instance_t const * p_ctrl) /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
{
    motor_current_instance_ctrl_t * const p_instance_ctrl  = (motor_current_instance_ctrl_t *) p_ctrl->p_ctrl;
    motor_angle_instance_t const        * p_angle_instance = p_instance_ctrl->p_angle_instance;

    p_angle_instance->p_api->cyclicProcess(p_angle_instance->p_ctrl);
}                                      /* End of function rm_motor_current_encoder_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_resolver_cyclic
 * Description   : Wrapper Cyclic Process of Resolver Control by Current Control
 * Arguments     : p_ctrl - The pointer to current control
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_current_resolver_cyclic (motor_current_instance_t const * p_ctrl)
{
    motor_current_instance_ctrl_t * const p_instance_ctrl  = (motor_current_instance_ctrl_t *) p_ctrl->p_ctrl;
    motor_angle_instance_t const        * p_angle_instance = p_instance_ctrl->p_angle_instance;

    p_angle_instance->p_api->cyclicProcess(p_angle_instance->p_ctrl);
}                                      /* End of function rm_motor_current_resolver_cyclic */

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_copy_current_angle_resolver
 * Description   : Angle/Speed Process in Cyclic Process of Current Control
 * Arguments     : p_st_input - The pointer to current control output parameters structure
 *                 p_st_output - The pointer to sense resolver input parameters structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_copy_current_angle_resolver (motor_current_output_t       * p_st_output,
                                                  motor_sense_resolver_input_t * p_st_input)
{
    p_st_input->e_adjust_status      = (motor_sense_resolver_angle_adjust_t) p_st_output->u1_adjust_status;
    p_st_input->u1_adjust_count_full = p_st_output->u1_adjust_count_full;
 #ifdef BSP_OVERRIDE_MOTOR_CURRENT_OUTPUT_T
    p_st_input->f4_resolver_angle_offset = p_st_output->f4_angle_offset;
 #endif
}                                      /* End of function rm_motor_copy_current_angle_resolver */

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_copy_current_angle_encoder
 * Description   : Angle/Speed Process in Cyclic Process of Current Control
 * Arguments     : p_st_input - The pointer to current control output parameters structure
 *                 p_st_output - The pointer to sense encoder input parameters structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_copy_current_angle_encoder (motor_current_output_t      * p_st_output,
                                                 motor_sense_encoder_input_t * p_st_input)
{
    p_st_input->e_adjust_status      = (motor_sense_encoder_angle_adjust_t) p_st_output->u1_adjust_status;
    p_st_input->u1_adjust_count_full = p_st_output->u1_adjust_count_full;
 #ifdef BSP_OVERRIDE_MOTOR_CURRENT_OUTPUT_T
    p_st_input->u2_enc_mech_offset = p_st_output->u2_angle_count_offset;
 #endif
}                                      /* End of function rm_motor_copy_current_angle_encoder */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_current_cyclic
 * Description   : Cyclic Process of Current Control (Performed at ADC Finish Interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_current_cyclic (motor_driver_callback_args_t const * p_args)
{
    float f_iu_ad  = 0.0F;
    float f_iv_ad  = 0.0F;
    float f_iw_ad  = 0.0F;
    float f_vdc_ad = 0.0F;

    motor_current_instance_t const      * p_instance      = (motor_current_instance_t const *) p_args->p_context;
    motor_current_instance_ctrl_t * const p_instance_ctrl = (motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    motor_current_extended_cfg_t const  * p_extended_cfg  =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_current_callback_args_t temp_args_t;

    motor_driver_instance_t const * p_driver_instance = p_instance_ctrl->p_driver_instance;
    motor_driver_current_get_t      temp_drv_crnt_get;

    switch (p_args->event)
    {
        case MOTOR_DRIVER_EVENT_FORWARD:
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CURRENT_EVENT_FORWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        /* Current Control Timing */
        case MOTOR_DRIVER_EVENT_CURRENT:
        {
            /* Get A/D converted data */
            p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_drv_crnt_get);
            f_iu_ad  = temp_drv_crnt_get.iu;
            f_iw_ad  = temp_drv_crnt_get.iw;
            f_vdc_ad = temp_drv_crnt_get.vdc;
            p_instance_ctrl->f_v_amp_max = temp_drv_crnt_get.va_max;

            if (MOTOR_CURRENT_SHUNT_TYPE_2_SHUNT == p_extended_cfg->shunt)
            {
                f_iv_ad = -(f_iu_ad + f_iw_ad);
            }
            else
            {
                f_iv_ad = temp_drv_crnt_get.iv;
            }

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
            if (MOTOR_CURRENT_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
            {
                rm_motor_current_resolver_switch_state(p_instance, f_iu_ad, f_iv_ad, f_iw_ad, f_vdc_ad);
            }
#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
            if (MOTOR_CURRENT_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type)
            {
                rm_motor_current_encoder_switch_state(p_instance, f_iu_ad, f_iv_ad, f_iw_ad, f_vdc_ad);
            }
#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_SENSORLESS == (1) || MOTOR_CURRENT_CFG_SENSOR_TYPE_HALL == (1))
            if ((MOTOR_CURRENT_CONTROL_TYPE_SENSORLESS == p_extended_cfg->u1_control_type) ||
                (MOTOR_CURRENT_CONTROL_TYPE_HALL == p_extended_cfg->u1_control_type))
            {
                rm_motor_current_common_switch_state(p_instance, f_iu_ad, f_iv_ad, f_iw_ad, f_vdc_ad);
            }
#endif
            break;
        }

        case MOTOR_DRIVER_EVENT_BACKWARD:
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CURRENT_EVENT_BACKWARD;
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
}                                      /* End of function rm_motor_current_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_cyclic
 * Description   : Angle/Speed Process in Cyclic Process of Current Control
 * Arguments     : p_instance - The pointer to current control module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_cyclic (motor_current_instance_t const * p_instance)
{
    motor_current_instance_ctrl_t * const p_ctrl = (motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_SENSORLESS == (1))
    if (MOTOR_CURRENT_CONTROL_TYPE_SENSORLESS == p_extended_cfg->u1_control_type)
    {
        rm_motor_current_angle_cyclic_sensorless(p_instance);
    }
#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
    if (MOTOR_CURRENT_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type)
    {
        rm_motor_current_angle_cyclic_encoder(p_instance);
    }
#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_HALL == (1))
    if (MOTOR_CURRENT_CONTROL_TYPE_HALL == p_extended_cfg->u1_control_type)
    {
        rm_motor_current_angle_cyclic_hall(p_instance);
    }
#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
    if (MOTOR_CURRENT_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
        rm_motor_current_angle_cyclic_resolver(p_instance);
    }
#endif
}                                      /* End of function rm_motor_current_angle_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_current_control_close_loop
 * Description   : Current control process in close loop of Current Control
 * Arguments     : p_instance - The pointer to current control module instance
 *                 f_iu_ad - U-phase current value
 *                 f_iv_ad - V-phase current value
 *                 f_iw_ad - W-phase current value
 *                 f_vdc_ad - Bus voltage value
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_current_control_close_loop (motor_current_instance_t const * p_instance,
                                                         float                            f_iu_ad,
                                                         float                            f_iv_ad,
                                                         float                            f_iw_ad,
                                                         float                            f_vdc_ad)
{
    motor_current_instance_ctrl_t * const p_instance_ctrl   = (motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    motor_driver_instance_t const       * p_driver_instance = p_instance_ctrl->p_driver_instance;
    motor_current_callback_args_t         temp_args_t;

    float f_ref[3] = {0.0F, 0.0F, 0.0F};

    motor_current_input_current_t temp_input_current;
    motor_current_input_voltage_t temp_input_voltage;
    motor_current_get_voltage_t   temp_get_voltage;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_CURRENT_EVENT_DATA_SET;
        temp_args_t.p_context = p_instance->p_cfg->p_context;
        (p_instance->p_cfg->p_callback)(&temp_args_t);
    }

    /* Coordinate transformation (UVW to dq) */
    temp_input_current.iu     = f_iu_ad;
    temp_input_current.iv     = f_iv_ad;
    temp_input_current.iw     = f_iw_ad;
    temp_input_voltage.vdc    = f_vdc_ad;
    temp_input_voltage.va_max = p_instance_ctrl->f_v_amp_max;

    p_instance->p_api->currentSet(p_instance_ctrl, &temp_input_current, &temp_input_voltage);

    p_instance->p_api->currentGet(p_instance_ctrl, &(p_instance_ctrl->f_id_ad), &(p_instance_ctrl->f_iq_ad));

    /* Angle & speed process */
    rm_motor_current_angle_cyclic(p_instance);

    /* Current control */
    p_instance->p_api->currentReferenceSet(p_instance_ctrl,
                                           p_instance_ctrl->st_input.f_id_ref,
                                           p_instance_ctrl->st_input.f_iq_ref);

    p_instance->p_api->phaseVoltageGet(p_instance_ctrl, &temp_get_voltage);

    f_ref[0] = temp_get_voltage.u_voltage;
    f_ref[1] = temp_get_voltage.v_voltage;
    f_ref[2] = temp_get_voltage.w_voltage;

    /* Space vector modulation */
    p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl, f_ref[0], f_ref[1], f_ref[2]);
}                                                                                 /* End of function rm_motor_current_current_control_close_loop */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_reset
 * Description   : Resets FOC current control module
 * Arguments     : p_ctrl - The pointer to the FOC current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_reset (motor_current_instance_ctrl_t * const p_ctrl) /* PRQA S 1710 # Advisory D-4.5 */
{
    p_ctrl->u1_active     = MOTOR_CURRENT_FLG_CLR;
    p_ctrl->f_vd_ref      = 0.0F;
    p_ctrl->f_vq_ref      = 0.0F;
    p_ctrl->f_id_ref      = 0.0F;
    p_ctrl->f_iq_ref      = 0.0F;
    p_ctrl->f_id_ad       = 0.0F;
    p_ctrl->f_iq_ad       = 0.0F;
    p_ctrl->f_vdc_ad      = 0.0F;
    p_ctrl->f_speed_rad   = 0.0F;
    p_ctrl->f_rotor_angle = 0.0F;
    p_ctrl->f_refu        = 0.0F;
    p_ctrl->f_refv        = 0.0F;
    p_ctrl->f_refw        = 0.0F;

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))
    p_ctrl->u1_flag_z_position             = MOTOR_CURRENT_FLG_CLR;
    p_ctrl->u1_angle_offset_sample_started = MOTOR_CURRENT_FLG_CLR;
    p_ctrl->u2_angle_offset_sample_count   = 0U;
    p_ctrl->u2_angle_offset_ref_counter    = 0U;
    p_ctrl->s4_angle_offset_delta_sum      = 0;
    p_ctrl->u4_angle_z_search_count        = 0U;
    p_ctrl->u1_angle_z_timeout_error       = MOTOR_CURRENT_FLG_CLR;
#endif
    p_ctrl->u2_mech_offset = 0U;

    p_ctrl->st_pi_id.f_err  = 0.0F;
    p_ctrl->st_pi_iq.f_err  = 0.0F;
    p_ctrl->st_pi_id.f_refi = 0.0F;
    p_ctrl->st_pi_iq.f_refi = 0.0F;

    p_ctrl->u1_flag_crnt_offset = MOTOR_CURRENT_FLG_CLR;
    p_ctrl->u1_flag_pos_offset  = MOTOR_CURRENT_FLG_CLR;

    p_ctrl->u1_motor_state          = MOTOR_CURRENT_CONTROL_STATE_AD_OFFSET_MEASUREMENT;
    p_ctrl->e_adjust_status         = MOTOR_CURRENT_ANGLE_ADJUST_90_DEGREE;
    p_ctrl->u4_angle_offset_times   = 0U;
    p_ctrl->f_position_rad          = 0.0F;
    p_ctrl->u1_adjust_count_full    = 0U;
    p_ctrl->f_mech_angle_offset_rad = 0.0F;
}                                      /* End of function rm_motor_current_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_init_input
 * Description   : Initialize Current control input data (structure)
 * Arguments     : p_input - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_init_input (motor_current_input_t * p_input)
{
    p_input->f_id_ref = 0.0F;
    p_input->f_iq_ref = 0.0F;

    p_input->f_ref_speed_rad_ctrl = 0.0F;
    p_input->f_damp_comp_speed    = 0.0F;

    p_input->u1_flag_pi = MOTOR_CURRENT_FLG_CLR;
}                                      /* End of function rm_motor_current_init_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_init_output
 * Description   : Initialize Current control output data (structure)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_init_output (motor_current_output_t * p_output)
{
    p_output->f_id           = 0.0F;
    p_output->f_iq           = 0.0F;
    p_output->f_vamax        = 0.0F;
    p_output->f_speed_rad    = 0.0F;
    p_output->f_speed_rpm    = 0.0F;
    p_output->f_rotor_angle  = 0.0F;
    p_output->f_position_rad = 0.0F;

    p_output->f_ed            = 0.0F;
    p_output->f_eq            = 0.0F;
    p_output->f_phase_err_rad = 0.0F;

    p_output->u1_flag_get_iref = 0U;

    p_output->u1_adjust_status     = (uint8_t) MOTOR_CURRENT_ANGLE_ADJUST_90_DEGREE;
    p_output->u1_adjust_count_full = 0U;
    p_output->u1_adjust_mode       = 0U;
}                                      /* End of function rm_motor_current_init_output */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_limit_abs
 * Description   : Limit with absolute value
 * Arguments     : f4_value       - Target value
 *                 f4_limit_value - Limit
 * Return Value  : Limited value
 **********************************************************************************************************************/
static float rm_motor_current_limit_abs (float f4_value, float f4_limit_value)
{
    float f4_temp0   = 0.0F;
    float f4_ret_val = f4_value;

    f4_temp0 = fabsf(f4_value);
    if (f4_temp0 > f4_limit_value)
    {
        f4_ret_val = copysignf(f4_limit_value, f4_value);
    }

    return f4_ret_val;
}                                      /* End of function rm_motor_current_limit_abs */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_pi_calculation
 * Description   : Current PI control
 *                 Calculates the output voltage vector from current vector command and actual current vector
 * Arguments     : p_ctrl - The pointer to the FOC current control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_pi_calculation (motor_current_instance_ctrl_t * const p_ctrl)
{
    /* The d-axis */
    p_ctrl->st_pi_id.f_err = p_ctrl->f_id_ref - p_ctrl->f_id_ad;
    p_ctrl->f_vd_ref       = rm_motor_current_pi_control(&(p_ctrl->st_pi_id));

    /* The q-axis */
    p_ctrl->st_pi_iq.f_err = p_ctrl->f_iq_ref - p_ctrl->f_iq_ad;
    p_ctrl->f_vq_ref       = rm_motor_current_pi_control(&(p_ctrl->st_pi_iq));
}                                      /* End of function rm_motor_current_pi_calculation */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_pi_control
 * Description   : PI control
 * Arguments     : pi_ctrl - The pointer to the PI control structure
 * Return Value  : PI control output value
 **********************************************************************************************************************/
static float rm_motor_current_pi_control (motor_current_pi_params_t * pi_ctrl)
{
    float f4_err;
    float f4_kp;
    float f4_ki;
    float f4_refp;
    float f4_refi;
    float f4_ref;

    f4_err  = pi_ctrl->f_err;
    f4_kp   = pi_ctrl->f_kp;
    f4_ki   = pi_ctrl->f_ki;
    f4_refi = pi_ctrl->f_refi;

    f4_refp  = f4_err * f4_kp;         /* Proportional part */
    f4_refi += (f4_err * f4_ki);       /* Integral part */

    pi_ctrl->f_refi = f4_refi;

    f4_ref = f4_refp + f4_refi;        /* PI output */

    return f4_ref;
}                                      /* End of function rm_motor_current_pi_control */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_decoupling
 * Description   : Decoupling control, cancels the interference voltage due to the magnet and inductance
 * Arguments     : p_ctrl       - The pointer to the FOC current control instance
 *                 f_speed_rad  - The electrical speed [rad/s]
 *                 p_mtr        - The pointer to the motor parameter data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_decoupling (motor_current_instance_ctrl_t * const   p_ctrl,
                                         float                                   f_speed_rad,
                                         const motor_current_motor_parameter_t * p_mtr)
{
    float f4_temp0 = 0.0F;

    f4_temp0          = p_mtr->f4_mtr_lq * p_ctrl->f_iq_ad; /* Lq x Iq */
    f4_temp0          = f_speed_rad * f4_temp0;             /* Speed x Lq x Iq */
    p_ctrl->f_vd_ref -= f4_temp0;                           /* Vd - Speed x Lq x Iq */

    f4_temp0          = p_mtr->f4_mtr_ld * p_ctrl->f_id_ad; /* Ld x id */
    f4_temp0          = f4_temp0 + p_mtr->f4_mtr_m;         /* Ld x Id + Flux */
    f4_temp0          = f_speed_rad * f4_temp0;             /* Speed x (Ld x id + Flux) */
    p_ctrl->f_vq_ref += f4_temp0;                           /* Vq + Speed x (Ld x id + Flux) */
}                                                           /* End of function rm_motor_current_decoupling */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_voltage_limit_dq
 * Description   : Limit voltage vector, d-axis voltage has higher priority than q-axis voltage
 * Arguments     : p_ctrl - The pointer to the FOC current control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_voltage_limit_dq (motor_current_instance_ctrl_t * const p_ctrl)
{
    float f4_vq_lim = 0.0F;
    float f4_vd_ref = 0.0F;
    float f4_va_max = 0.0F;

    f4_vd_ref = p_ctrl->f_vd_ref;
    f4_va_max = p_ctrl->f_v_amp_max;

    /* The d-axis voltage has high priority than the q-axis */
    /* If absolute value of D-axis voltage exceeds maximum voltage, limit it to the maximum voltage */
    if (f4_vd_ref > f4_va_max)
    {
        p_ctrl->f_vd_ref = f4_va_max;
        p_ctrl->f_vq_ref = 0.0F;
    }
    else if (f4_vd_ref < -f4_va_max)
    {
        p_ctrl->f_vd_ref = -f4_va_max;
        p_ctrl->f_vq_ref = 0.0F;
    }
    else
    {
        f4_vq_lim        = sqrtf((f4_va_max * f4_va_max) - (f4_vd_ref * f4_vd_ref));
        p_ctrl->f_vq_ref = rm_motor_current_limit_abs(p_ctrl->f_vq_ref, f4_vq_lim);
    }
}                                      /* End of function rm_motor_current_voltage_limit_dq */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_voltage_limit_uvw
 * Description   : Defense-in-depth safety clamp on the final uvw voltage vector magnitude.
 * Note          : The (2/3) factor on f4_mag_sq is NOT a "Clarke-convention fix" derived from
 *                 chaining correction factors - it is the factor that makes this uvw-domain
 *                 magnitude check numerically equal to (Vd^2 + Vq^2) in the dq domain, which is
 *                 the same domain f_v_amp_max is defined and compared against in
 *                 rm_motor_current_voltage_limit_dq(). Do not change this factor without re-verifying that
 *                 equivalence directly against rm_motor_current_transform_dq_uvw_abs()'s actual convention.
 *                 Do not re-derive it from generic Clarke-transform theory.
 **********************************************************************************************************************/
static void rm_motor_current_voltage_limit_uvw (motor_current_instance_ctrl_t * const p_ctrl)
{
    float f4_v_alpha = p_ctrl->f_refu - (0.5F * (p_ctrl->f_refv + p_ctrl->f_refw));
    float f4_v_beta  = (MOTOR_CURRENT_SQRT_3 / 2.0F) * (p_ctrl->f_refv - p_ctrl->f_refw);

    /* (2/3) makes this equal Vd^2+Vq^2 exactly for this codebase's transform convention -
     * see function header. This is an empirically-verified equivalence, not a textbook
     * Clarke-scaling constant - do not "correct" it to match generic amplitude-invariant
     * Clarke formulas. */
    float f4_mag_sq = ((f4_v_alpha * f4_v_alpha) + (f4_v_beta * f4_v_beta)) * (2.0F / 3.0F);

    float f4_limit    = p_ctrl->f_v_amp_max;
    float f4_limit_sq = f4_limit * f4_limit;

    if (f4_mag_sq > f4_limit_sq)
    {
        float f4_mag   = sqrtf(f4_mag_sq);
        float f4_scale = f4_limit / f4_mag;
        p_ctrl->f_refu *= f4_scale;
        p_ctrl->f_refv *= f4_scale;
        p_ctrl->f_refw *= f4_scale;
    }
}                                      /* End of function rm_motor_current_voltage_limit_uvw */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_anti_windup_backcalc
 * Description   : Back-calculation anti-windup - recalculates the integral term to stay consistent
 *                 with the actual (clamped) output, preventing windup during voltage saturation.
 *                 No-op if nothing was actually clamped this cycle.
 * Arguments     : pi_ctrl         - PI control structure of the axis (d or q)
 *                 f4_v_ff         - Total feedforward this cycle (decoupling + compensation) - used
 *                                   to isolate the pure integral term when recalculating
 *                 f4_v_comp_ff    - Compensation feedforward only - used to rebuild the non-clamped
 *                                   "ideal" value (decoupling is already included in f4_v_before_lim,
 *                                   so it must not be added again here)
 *                 f4_v_before_lim - PI + decoupling output, snapshotted before dq voltage limiting
 *                 f4_v_after_lim  - Final output after dq limit and compensation are applied
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_anti_windup_backcalc (motor_current_pi_params_t * pi_ctrl,
                                                   float                       f4_v_ff,
                                                   float                       f4_v_comp_ff,
                                                   float                       f4_v_before_lim,
                                                   float                       f4_v_after_lim)
{
    /* Ideal (non-clamped) value = before_lim (already has decoupling) + compensation only */
    float f4_v_ideal = f4_v_before_lim + f4_v_comp_ff;

    if (fabsf(f4_v_after_lim - f4_v_ideal) > MOTOR_CURRENT_FLOAT_EPSILON)
    {
        /* Recalculate integral so Kp*e + I + total feedforward matches the actual output */
        float f4_target = f4_v_after_lim - f4_v_ff;
        pi_ctrl->f_refi = f4_target - (pi_ctrl->f_kp * pi_ctrl->f_err);
        pi_ctrl->f_refi = rm_motor_current_limit_abs(pi_ctrl->f_refi, pi_ctrl->f_ilimit);
    }
}                                      /* End of function rm_motor_current_anti_windup_backcalc */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_transform_uvw_dq_abs
 * Description   : Coordinate transform UVW to dq (absolute transform)
 * Arguments     : f_angle  - rotor angle
 *                 f_uvw    - the pointer to the UVW-phase array in [U,V,W] format
 *                 f_dq     - where to store the [d,q] formatted array on dq coordinates
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_transform_uvw_dq_abs (const float f_angle, const float * f_uvw, float * f_dq)
{
    float f4_temp0   = 0.0F;
    float f4_temp1   = 0.0F;
    float f4_temp2   = 0.0F;
    float f4_temp3   = 0.0F;
    float f4_u       = f_uvw[0];
    float f4_v_sub_w = f_uvw[1] - f_uvw[2];
    float f4_cos     = cosf(f_angle);
    float f4_sin     = sinf(f_angle);

    f4_temp0 = f4_cos * (1.0F / MOTOR_CURRENT_SQRT_2);
    f4_temp1 = f4_sin * (1.0F / MOTOR_CURRENT_SQRT_2);
    f4_temp2 = MOTOR_CURRENT_SQRT_3 * f4_temp0;
    f4_temp3 = MOTOR_CURRENT_SQRT_3 * f4_temp1;
    f_dq[0]  = (f4_temp2 * f4_u) + (f4_temp1 * f4_v_sub_w);
    f_dq[1]  = ((-f4_temp3) * f4_u) + (f4_temp0 * f4_v_sub_w);
}                                      /* End of function rm_motor_current_transform_uvw_dq_abs */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_transform_dq_uvw_abs
 * Description   : Coordinate transform dq to UVW 3-phase (absolute transform)
 * Arguments     : angle     - rotor angle
 *                 f_dq     - the pointer to the dq-axis value array in [D,Q] format
 *                 f_uvw    - where to store the [U,V,W] formatted 3-phase quantities array
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_transform_dq_uvw_abs (const float f_angle, const float * f_dq, float * f_uvw)
{
    float f4_cos_div_sqrt3 = 0.0F;
    float f4_sin_div_sqrt3 = 0.0F;
    float f4_output_d      = 0.0F;
    float f4_output_q      = 0.0F;
    float f4_input_d       = f_dq[0];
    float f4_input_q       = f_dq[1];
    float f4_cos           = cosf(f_angle);
    float f4_sin           = sinf(f_angle);

    f4_cos_div_sqrt3 = f4_cos * (1.0F / MOTOR_CURRENT_SQRT_3);
    f4_sin_div_sqrt3 = f4_sin * (1.0F / MOTOR_CURRENT_SQRT_3);

    f_uvw[0] = MOTOR_CURRENT_SQRT_2 * ((f4_cos_div_sqrt3 * f4_input_d) - (f4_sin_div_sqrt3 * f4_input_q));

    f4_output_d = ((-f4_cos_div_sqrt3) + f4_sin) * f4_input_d;
    f4_output_q = (f4_sin_div_sqrt3 + f4_cos) * f4_input_q;
    f_uvw[1]    = (f4_output_d + f4_output_q) * (1.0F / MOTOR_CURRENT_SQRT_2);

    f4_output_d = ((-f4_cos_div_sqrt3) - f4_sin) * f4_input_d;
    f4_output_q = (f4_sin_div_sqrt3 - f4_cos) * f4_input_q;
    f_uvw[2]    = (f4_output_d + f4_output_q) * (1.0F / MOTOR_CURRENT_SQRT_2);
}                                      /* End of function rm_motor_current_transform_dq_uvw_abs */

/***********************************************************************************************************************
 * Function Name: rm_motor_current_sample_delay_compensation
 * Description  : current control sampling delay compensation
 * Arguments    : f4_angle_rad   - motor angle (electrical) [rad]
 *              : f4_speed_rad   - motor speed (electrical) [rad/s]
 *              : f4_ctrl_period - motor current control period
 *              : f4_magnitude   - period magnification value for sampling delay compensation
 * Return Value : motor angle (electrical) [rad/s]
 **********************************************************************************************************************/
static float rm_motor_current_sample_delay_compensation (float f4_angle_rad,
                                                         float f4_speed_rad,
                                                         float f4_ctrl_period,
                                                         float f4_magnitude)
{
    float f4_comp_angle_rad = 0.0F;

    f4_comp_angle_rad = f4_speed_rad * f4_ctrl_period * f4_magnitude;
    f4_comp_angle_rad = f4_angle_rad + f4_comp_angle_rad;

    /* Limit angle value of one rotation */
    if (f4_comp_angle_rad >= MOTOR_CURRENT_TWOPI)
    {
        f4_comp_angle_rad -= MOTOR_CURRENT_TWOPI;
    }
    else if (f4_comp_angle_rad < 0.0F)
    {
        f4_comp_angle_rad += MOTOR_CURRENT_TWOPI;
    }
    else
    {
        /* Do nothing */
    }

    return f4_comp_angle_rad;
}                                      /* End of function rm_motor_current_sample_delay_compensation */

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1) || MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_current_forced_voltage_output
 * Description   : Forced alignment vector every cycle angle calibration
 * Arguments     : p_ctrl - The pointer to the FOC current control instance
 *               : p_driver_instance - The pointer to the driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_forced_voltage_output (motor_current_instance_ctrl_t * const p_ctrl,
                                                    motor_driver_instance_t const * const p_driver_instance)
{
    float f_dq[2];
    float f_uvw[3];

    /* Forced dq references */
    f_dq[0] = p_ctrl->f_vd_ref;
    f_dq[1] = p_ctrl->f_vq_ref;

    /* dq to uvw using forced electrical angle */
    rm_motor_current_transform_dq_uvw_abs(p_ctrl->f_rotor_angle, &f_dq[0], &f_uvw[0]);

    /* Send phase references to driver */
    p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl, f_uvw[0], f_uvw[1], f_uvw[2]);
}                                      /* End of function rm_motor_current_forced_voltage_output */

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_ofs_get_resolver
 * Description   : Get the flag of finish angle offset detection for using resolver sensor
 * Arguments     : p_instance_ctrl - The pointer to the FOC current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_ofs_get_resolver (motor_current_instance_ctrl_t * const p_instance_ctrl)
{
    uint32_t u4_temp_angle_offset_count = 0U;

    float f_mech_angle_rad   = 0.0F;
    float f_elec_angle_dummy = 0.0F;
    float f_elec_speed_dummy = 0.0F;

    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_angle_instance_t const * p_angle = p_instance_ctrl->p_angle_instance;

    u4_temp_angle_offset_count = p_extended_cfg->u4_angle_offset_calc_count;

    /* Angle alignment */
    if (MOTOR_CURRENT_FLG_CLR == p_instance_ctrl->u1_flag_pos_offset)
    {
        /* Ramp Vd_ref, Vq_ref = 0 */
        p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_up_step * (float) p_instance_ctrl->u4_angle_offset_times;

        if (p_instance_ctrl->f_vd_ref > p_extended_cfg->f4_ol_vd_ref_max)
        {
            p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_ref_max;
        }

        p_instance_ctrl->f_vq_ref = 0.0F;

        /* Force electrical angle to 0 */
        p_instance_ctrl->f_rotor_angle = 0.0F;

        /* Wait rotor align */
        if (u4_temp_angle_offset_count <= p_instance_ctrl->u4_angle_offset_times)
        {
            /* Rotor aligned */
            p_instance_ctrl->u1_adjust_count_full = 1U;

            /* Mechanical angle offset */
            p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &f_elec_angle_dummy, &f_elec_speed_dummy, &f_mech_angle_rad);
            p_instance_ctrl->f_mech_angle_offset_rad = MOTOR_CURRENT_TWOPI - f_mech_angle_rad;

            /* Set flag adjust finished */
            p_instance_ctrl->u1_flag_pos_offset = MOTOR_CURRENT_FLG_SET;
            p_instance_ctrl->e_adjust_status    = MOTOR_CURRENT_ANGLE_ADJUST_FINISH;
        }
        else
        {
            p_instance_ctrl->u4_angle_offset_times++;
        }
    }
}                                      /* End of function rm_motor_current_angle_ofs_get_resolver */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_resolver_switch_state
 * Description   : Switch control state of resolver sensor in current callback
 * Arguments     : p_instance - The pointer to current module instance
 *                 f_iu_ad - U phase current value
 *                 f_iv_ad - V phase current value
 *                 f_iw_ad - W phase current value
 *                 f_vdc_ad - Bus voltage value
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_resolver_switch_state (motor_current_instance_t const * p_instance,
                                                    float                            f_iu_ad,
                                                    float                            f_iv_ad,
                                                    float                            f_iw_ad,
                                                    float                            f_vdc_ad)
{
    motor_current_instance_ctrl_t * const p_instance_ctrl   = (motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    motor_driver_instance_t const       * p_driver_instance = p_instance_ctrl->p_driver_instance;

    switch (p_instance_ctrl->u1_motor_state)
    {
        case MOTOR_CURRENT_CONTROL_STATE_AD_OFFSET_MEASUREMENT:
        {
            /* Active Current Control */
            if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
            {
                /* Measure current offset values */
                p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                               &(p_instance_ctrl->u1_flag_crnt_offset));
                if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_crnt_offset)
                {
                    p_instance_ctrl->u1_motor_state = MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT;
                }
            }

            break;
        }

        case MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT:
        {
            if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
            {
                rm_motor_current_angle_ofs_get_resolver(p_instance_ctrl);

                /* Apply forced alignment vector every cycle angle calibration */
                rm_motor_current_forced_voltage_output(p_instance_ctrl, p_driver_instance);

                /* Done calibration process */
                if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_pos_offset)
                {
                    rm_motor_current_angle_cyclic(p_instance);

                    p_instance_ctrl->u1_motor_state = MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP;
                }
            }

            break;
        }

        case MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP:
        {
            /* Close loop current control function */
            rm_motor_current_current_control_close_loop(p_instance, f_iu_ad, f_iv_ad, f_iw_ad, f_vdc_ad);
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_current_resolver_switch_state */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_cyclic_resolver
 * Description   : Obtain rotor position and speed information for motor control
 * Arguments     : p_instance - The pointer to current module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_cyclic_resolver (motor_current_instance_t const * p_instance)
{
    motor_current_instance_ctrl_t * const p_ctrl =
        (motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    motor_angle_instance_t const * p_angle = p_ctrl->p_angle_instance;

    motor_sense_resolver_instance_ctrl_t * const p_rslv_angle_ctrl =
        (motor_sense_resolver_instance_ctrl_t *) p_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;

    if (MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT == p_ctrl->u1_motor_state)
    {
        /* Reset force Vd reference */
        p_ctrl->f_vd_ref = 0.0F;

        /* Transfer the calculated offset for resolver */
        p_instance->p_api->parameterGet(p_ctrl, &(p_ctrl->st_output));
        rm_motor_copy_current_angle_resolver(&(p_ctrl->st_output),
                                             (motor_sense_resolver_input_t *) &(p_rslv_angle_ctrl->st_input));

        /* Notify angle module of completion of open-loop */
        p_angle->p_api->cyclicProcess(p_angle->p_ctrl);
    }
    else if (MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP == p_ctrl->u1_motor_state)
    {
        /* Speed & Angle detection */
        p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_ctrl->f_rotor_angle), &(p_ctrl->f_speed_rad),
                                      &(p_ctrl->f_position_rad));
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_current_angle_cyclic_resolver */

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_SENSORLESS == (1) || MOTOR_CURRENT_CFG_SENSOR_TYPE_HALL == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_current_common_switch_state
 * Description   : Switch control state for Sensorless and Hall sensor in current callback
 * Arguments     : p_instance - The pointer to current module instance
 *                 f_iu_ad - U phase current value
 *                 f_iv_ad - V phase current value
 *                 f_iw_ad - W phase current value
 *                 f_vdc_ad - Bus voltage value
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_common_switch_state (motor_current_instance_t const * p_instance,
                                                  float                            f_iu_ad,
                                                  float                            f_iv_ad,
                                                  float                            f_iw_ad,
                                                  float                            f_vdc_ad)
{
    motor_current_instance_ctrl_t * const p_instance_ctrl   = (motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    motor_driver_instance_t const       * p_driver_instance = p_instance_ctrl->p_driver_instance;

    /* Active Current Control */
    if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
    {
        /* Measure current offset values */
        p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                       &(p_instance_ctrl->u1_flag_crnt_offset));

        /* After current offset was measured */
        if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_crnt_offset)
        {
            /* Close loop current control function */
            rm_motor_current_current_control_close_loop(p_instance, f_iu_ad, f_iv_ad, f_iw_ad, f_vdc_ad);
        }
    }
}                                      /* End of function rm_motor_current_common_switch_state */

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_SENSORLESS == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_cyclic_sensorless
 * Description   : Obtain rotor position and speed information for motor control
 * Arguments     : p_instance - The pointer to current module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_cyclic_sensorless (motor_current_instance_t const * p_instance)
{
    motor_current_instance_ctrl_t * const p_ctrl =
        (motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    motor_angle_instance_t const * p_angle = p_ctrl->p_angle_instance;

    motor_angle_current_t           temp_current;
    motor_angle_voltage_reference_t temp_vol_ref;

    temp_current.id = p_ctrl->f_id_ad;
    temp_current.iq = p_ctrl->f_iq_ad;
    temp_vol_ref.vd = p_ctrl->f_vd_ref;
    temp_vol_ref.vq = p_ctrl->f_vq_ref;

    p_angle->p_api->flagPiCtrlSet(p_angle->p_ctrl, p_ctrl->st_input.u1_flag_pi);
    p_angle->p_api->speedSet(p_angle->p_ctrl, p_ctrl->st_input.f_ref_speed_rad_ctrl,
                             p_ctrl->st_input.f_damp_comp_speed);
    p_angle->p_api->currentSet(p_angle->p_ctrl, &temp_current, &temp_vol_ref);
    p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_ctrl->f_rotor_angle), &(p_ctrl->f_speed_rad),
                                  &(p_ctrl->f_phase_err));
    p_angle->p_api->estimatedComponentGet(p_angle->p_ctrl, &(p_ctrl->f_ed), &(p_ctrl->f_eq));
}                                      /* End of function rm_motor_current_angle_cyclic_sensorless */

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_HALL == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_cyclic_hall
 * Description   : Obtain rotor position and speed information for motor control
 * Arguments     : p_instance - The pointer to current module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_cyclic_hall (motor_current_instance_t const * p_instance)
{
    motor_current_instance_ctrl_t * const p_ctrl =
        (motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    motor_angle_instance_t const * p_angle = p_ctrl->p_angle_instance;
    if (MOTOR_CURRENT_FLG_SET == p_ctrl->st_input.u1_flag_pi)
    {
        p_angle->p_api->flagPiCtrlSet(p_angle->p_ctrl, p_ctrl->st_input.u1_flag_pi);
    }

    p_angle->p_api->speedSet(p_angle->p_ctrl, p_ctrl->st_input.f_ref_speed_rad_ctrl,
                             p_ctrl->st_input.f_damp_comp_speed);

    /* Speed & angle detection */
    p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_ctrl->f_rotor_angle), &(p_ctrl->f_speed_rad),
                                  &(p_ctrl->f_phase_err));
}                                      /* End of function rm_motor_current_angle_cyclic_hall */

#endif

#if (MOTOR_CURRENT_CFG_SENSOR_TYPE_ENCODER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_current_encoder_switch_state
 * Description   : Switch control state of encoder sensor in current callback
 * Arguments     : p_instance - The pointer to current module instance
 *                 f_iu_ad - U phase current value
 *                 f_iv_ad - V phase current value
 *                 f_iw_ad - W phase current value
 *                 f_vdc_ad - Bus voltage value
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_encoder_switch_state (motor_current_instance_t const * p_instance,
                                                   float                            f_iu_ad,
                                                   float                            f_iv_ad,
                                                   float                            f_iw_ad,
                                                   float                            f_vdc_ad)
{
    motor_current_instance_ctrl_t * const p_instance_ctrl   = (motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    motor_driver_instance_t const       * p_driver_instance = p_instance_ctrl->p_driver_instance;

    switch (p_instance_ctrl->u1_motor_state)
    {
        case MOTOR_CURRENT_CONTROL_STATE_AD_OFFSET_MEASUREMENT:
        {
            /* Active Current Control */
            if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
            {
                /* Measure current offset values */
                p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                               &(p_instance_ctrl->u1_flag_crnt_offset));
                if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_crnt_offset)
                {
                    p_instance_ctrl->u1_motor_state = MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT;
                }
            }

            break;
        }

        case MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT:
        {
            if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
            {
                rm_motor_current_encoder_z_search_timeout(p_instance_ctrl);

                if (MOTOR_CURRENT_CONTROL_STATE_ERROR != p_instance_ctrl->u1_motor_state)
                {
                    rm_motor_current_angle_ofs_get_encoder(p_instance_ctrl);

                    /* Apply forced alignment vector every cycle angle calibration */
                    rm_motor_current_forced_voltage_output(p_instance_ctrl, p_driver_instance);

                    /* Done calibration process */
                    if (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_pos_offset)
                    {
                        rm_motor_current_angle_cyclic(p_instance);

                        p_instance_ctrl->u1_motor_state = MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP;
                    }
                }
            }

            break;
        }

        case MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP:
        {
            /* Close loop current control function */
            rm_motor_current_current_control_close_loop(p_instance, f_iu_ad, f_iv_ad, f_iw_ad, f_vdc_ad);
            break;
        }

        case MOTOR_CURRENT_CONTROL_STATE_ERROR:
        {
            p_instance_ctrl->f_vd_ref      = 0.0F;
            p_instance_ctrl->f_vq_ref      = 0.0F;
            p_instance_ctrl->f_rotor_angle = 0.0F;

            rm_motor_current_forced_voltage_output(p_instance_ctrl, p_driver_instance);
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_current_encoder_switch_state */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_ofs_get_encoder
 * Description   : Get the flag of finish angle offset detection for using resolver sensor
 * Arguments     : p_instance_ctrl - The pointer to the FOC current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_ofs_get_encoder (motor_current_instance_ctrl_t * const p_instance_ctrl)
{
    uint32_t u4_temp_angle_offset_count = 0U;

    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_sense_encoder_instance_ctrl_t * const p_angle_ctrl =
        (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;

    enca_instance_t const * p_enca = (enca_instance_t const *) p_angle_ctrl->p_enca;
    enca_status_t           temp_enca_status;

    uint16_t u2_encd_cpr = p_extended_cfg->st_encd_params.u2_encd_cpr;

    uint16_t u2_sample_num = p_extended_cfg->st_encd_params.u2_encd_offset_smpl_num;

    u4_temp_angle_offset_count = p_extended_cfg->u4_angle_offset_calc_count;

    if (MOTOR_CURRENT_FLG_CLR == p_instance_ctrl->u1_flag_pos_offset)
    {
        if (MOTOR_CURRENT_FLG_CLR == p_instance_ctrl->u1_flag_z_position)
        {
            p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_ref;
            p_instance_ctrl->f_vq_ref = 0.0F;

            p_instance_ctrl->f_rotor_angle = p_extended_cfg->f4_ol_angle_up_step * MOTOR_CURRENT_PI *
                                             (float) p_instance_ctrl->u4_angle_offset_times;

            if (MOTOR_CURRENT_TWOPI < p_instance_ctrl->f_rotor_angle)
            {
                p_instance_ctrl->u4_angle_offset_times = 0U;
                p_instance_ctrl->f_rotor_angle         = 0.0F;
            }

            p_instance_ctrl->u4_angle_offset_times++;
        }
        else
        {
            /* Ramp Vd_ref, Vq_ref = 0 */
            p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_up_step *
                                        (float) p_instance_ctrl->u4_angle_offset_times;

            if (p_instance_ctrl->f_vd_ref > p_extended_cfg->f4_ol_vd_ref_max)
            {
                p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_ref_max;
            }

            p_instance_ctrl->f_vq_ref = 0.0F;

            /* Force electrical angle to 0 */
            p_instance_ctrl->f_rotor_angle = 0.0F;

            /* Wait rotor align */
            if (u4_temp_angle_offset_count <= p_instance_ctrl->u4_angle_offset_times)
            {
                /* Rotor aligned */
                p_instance_ctrl->u1_adjust_count_full = 1U;

                /* Get encoder counter */
                p_enca->p_api->statusGet(p_enca->p_ctrl, &temp_enca_status);

                if (MOTOR_CURRENT_FLG_CLR == p_instance_ctrl->u1_angle_offset_sample_started)
                {
                    p_instance_ctrl->u2_angle_offset_ref_counter    = temp_enca_status.counter;
                    p_instance_ctrl->s4_angle_offset_delta_sum      = 0;
                    p_instance_ctrl->u2_angle_offset_sample_count   = 1U;
                    p_instance_ctrl->u1_angle_offset_sample_started = MOTOR_CURRENT_FLG_SET;
                }
                else
                {
                    int32_t s4_delta;
                    s4_delta = rm_motor_current_encoder_delta_calc(temp_enca_status.counter,
                                                                   p_instance_ctrl->u2_angle_offset_ref_counter,
                                                                   u2_encd_cpr);
                    p_instance_ctrl->s4_angle_offset_delta_sum += s4_delta;
                    p_instance_ctrl->u2_angle_offset_sample_count++;
                }

                if (u2_sample_num <= p_instance_ctrl->u2_angle_offset_sample_count)
                {
                    int32_t  s4_avg_delta;
                    int32_t  s4_avg_counter;
                    uint16_t u2_avg_counter;

                    s4_avg_delta = rm_motor_current_encoder_average_calc(p_instance_ctrl->s4_angle_offset_delta_sum,
                                                                         p_instance_ctrl->u2_angle_offset_sample_count);

                    s4_avg_counter = (int32_t) p_instance_ctrl->u2_angle_offset_ref_counter + s4_avg_delta;

                    u2_avg_counter = rm_motor_current_encoder_wrap_0_cpr(s4_avg_counter, u2_encd_cpr);

                    if (0U == u2_avg_counter)
                    {
                        p_instance_ctrl->u2_mech_offset = 0U;
                    }
                    else
                    {
                        p_instance_ctrl->u2_mech_offset = u2_encd_cpr - u2_avg_counter;
                    }

                    /* Set flag adjust finished */
                    p_instance_ctrl->u1_flag_pos_offset = MOTOR_CURRENT_FLG_SET;
                    p_instance_ctrl->e_adjust_status    = MOTOR_CURRENT_ANGLE_ADJUST_FINISH;
                }
            }
            else
            {
                p_instance_ctrl->u4_angle_offset_times++;
            }
        }
    }
}                                      /* End of function rm_motor_current_angle_ofs_get_encoder */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_angle_cyclic_encoder
 * Description   : Obtain rotor position and speed information for motor control
 * Arguments     : p_instance - The pointer to current module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_angle_cyclic_encoder (motor_current_instance_t const * p_instance)
{
    motor_current_instance_ctrl_t * const p_ctrl =
        (motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    motor_angle_instance_t const * p_angle = p_ctrl->p_angle_instance;

    motor_sense_encoder_instance_ctrl_t * const p_encd_angle_ctrl =
        (motor_sense_encoder_instance_ctrl_t *) p_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;

    if (MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT == p_ctrl->u1_motor_state)
    {
        /* Reset force Vd reference */
        p_ctrl->f_vd_ref = 0.0F;

        /* Transfer the calculated offset for encoder */
        p_instance->p_api->parameterGet(p_ctrl, &(p_ctrl->st_output));

        rm_motor_copy_current_angle_encoder(&(p_ctrl->st_output),
                                            (motor_sense_encoder_input_t *) &(p_encd_angle_ctrl->st_input));

        /* Notify angle module of completion of open-loop */
        p_angle->p_api->cyclicProcess(p_angle->p_ctrl);
    }
    else if (MOTOR_CURRENT_CONTROL_STATE_CLOSE_LOOP == p_ctrl->u1_motor_state)
    {
        /* Position & speed calculation */
        p_angle->p_api->internalCalculate(p_angle->p_ctrl);

        /* Speed & angle detection */
        p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_ctrl->f_rotor_angle), &(p_ctrl->f_speed_rad),
                                      &(p_ctrl->f_position_rad));
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_current_angle_cyclic_encoder */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_encoder_delta_calc
 * Description   : Calculate delta between counter sample and reference counter.
 * Arguments     : u2_sample - Current counter sample.
 *               : u2_ref - Reference counter value.
 *               : u2_cpr - Encoder counts per revolution.
 * Return Value  : s4_delta - Signed delta from ref to sample
 **********************************************************************************************************************/
static int32_t rm_motor_current_encoder_delta_calc (uint16_t u2_sample, uint16_t u2_ref, uint16_t u2_cpr)
{
    int32_t s4_delta = (int32_t) u2_sample - (int32_t) u2_ref;

    if (s4_delta > ((int32_t) u2_cpr / 2))
    {
        s4_delta -= (int32_t) u2_cpr;
    }
    else if (s4_delta < -((int32_t) u2_cpr / 2))
    {
        s4_delta += (int32_t) u2_cpr;
    }
    else
    {
        /* Do nothing */
    }

    return s4_delta;
}                                      /* End of function rm_motor_current_encoder_delta_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_encoder_average_calc
 * Description   : Calculate the rounded average value
 * Arguments     : s4_sum - Sum of values
 *               : u2_count - Number of values included in the sum
 * Return Value  : s4_average - Rounded average value
 **********************************************************************************************************************/
static int32_t rm_motor_current_encoder_average_calc (int32_t s4_sum, uint16_t u2_count)
{
    int32_t s4_average;

    if (0 <= s4_sum)
    {
        s4_average = (s4_sum + ((int32_t) u2_count / 2)) / (int32_t) u2_count;
    }
    else
    {
        s4_average = (s4_sum - ((int32_t) u2_count / 2)) / (int32_t) u2_count;
    }

    return s4_average;
}                                      /* End of function rm_motor_current_encoder_average_calc */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_encoder_wrap_0_cpr
 * Description   : Normalize counter value into the valid count range.
 * Arguments     : s4_count - Counter value to be normalized
 *               : u2_cpr - Encoder counts per revolution.
 * Return Value  : s4_count - Counter value to be normalized
 **********************************************************************************************************************/
static uint16_t rm_motor_current_encoder_wrap_0_cpr (int32_t s4_count, uint16_t u2_cpr)
{
    while (s4_count < 0)
    {
        s4_count += (int32_t) u2_cpr;
    }

    while (s4_count >= (int32_t) u2_cpr)
    {
        s4_count -= (int32_t) u2_cpr;
    }

    return (uint16_t) s4_count;
}                                      /* End of function rm_motor_current_encoder_wrap_0_cpr */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_enca_z_signal_clear
 * Description   : callback function when ENCA reach the Z pulse
 * Arguments     : p_args - The pointer to arguments of ENCA interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_current_enca_z_signal_clear (enca_callback_args_t * p_args)
{
    motor_current_instance_ctrl_t * const p_instance_ctrl =
        (motor_current_instance_ctrl_t *) p_args->p_context;
    motor_sense_encoder_instance_ctrl_t * const p_angle_instance_ctrl =
        (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;
    if ((ENCA_EVENT_CLEAR == p_args->event) &&
        (MOTOR_CURRENT_CONTROL_STATE_ANGLE_OFFSET_MEASUREMENT == p_instance_ctrl->u1_motor_state))
    {
        /* Z position detected - Raise flag */
        p_instance_ctrl->u1_flag_z_position    = MOTOR_CURRENT_FLG_SET;
        p_instance_ctrl->u4_angle_offset_times = 0U;

        /* Force electrical angle to 0 */
        p_instance_ctrl->f_rotor_angle = 0.0F;

        /* Vd_ref = 0, Vq_ref = 0, Stop Open-loop */
        p_instance_ctrl->f_vd_ref = 0.0F;
        p_instance_ctrl->f_vq_ref = 0.0F;

        /* Disable Z position detect isr */
        R_BSP_IrqDisable((IRQn_Type) p_angle_instance_ctrl->p_enca->p_cfg->iec_irq);
    }
}                                      /* End of function rm_motor_current_enca_z_signal_clear */

/***********************************************************************************************************************
 * Function Name : rm_motor_current_encoder_z_search_timeout
 * Description   : Check for encoder Z search timeout
 * Arguments     : p_instance_ctrl - Pointer to control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_current_encoder_z_search_timeout (motor_current_instance_ctrl_t * const p_instance_ctrl)
{
    motor_current_extended_cfg_t const * p_extended_cfg =
        (motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    uint32_t u4_z_search_timeout_count = p_extended_cfg->st_encd_params.u4_encd_z_timeout_count;

    if ((MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_z_position) ||
        (MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_flag_pos_offset))
    {
        p_instance_ctrl->u4_angle_z_search_count = 0U;
    }
    else
    {
        if (u4_z_search_timeout_count > p_instance_ctrl->u4_angle_z_search_count)
        {
            p_instance_ctrl->u4_angle_z_search_count++;
        }

        if (u4_z_search_timeout_count <= p_instance_ctrl->u4_angle_z_search_count)
        {
            p_instance_ctrl->u1_angle_z_timeout_error = MOTOR_CURRENT_FLG_SET;
            p_instance_ctrl->u1_motor_state           = MOTOR_CURRENT_CONTROL_STATE_ERROR;
        }
    }
}                                      /* End of function rm_motor_current_encoder_z_search_timeout */

#endif
