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
#include "rm_stepper_motor_current.h"                       /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_stepper_motor_current_library.h"
#include "bsp_api.h"
#include "bsp_cfg.h"
#if (STEPPER_MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1)) /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
 #include "rm_stepper_motor_sense_resolver.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SMCC" in ASCII, used to determine if channel is open */
#define     STEPPER_MOTOR_CURRENT_OPEN                    (0x534D4343U)
#define     STEPPER_MOTOR_CURRENT_CLOSE                   (0U)

#define     STEPPER_MOTOR_CURRENT_FLG_CLR                 (0U)                                  /* For flag clear */
#define     STEPPER_MOTOR_CURRENT_FLG_SET                 (1U)                                  /* For flag set */

#define     STEPPER_MOTOR_CURRENT_PI                      (3.14159265358979F)                   /* PRQA S 1534 EOF # Advisory R-2.5 */
#define     STEPPER_MOTOR_CURRENT_TWOPI                   (3.14159265358979F * 2.0F)
#define     STEPPER_MOTOR_CURRENT_60_TWOPI                (60.0F / STEPPER_MOTOR_CURRENT_TWOPI) /* To translate rad/s => rpm */
#define     STEPPER_MOTOR_CURRENT_DIV_KHZ                 (0.001F)
#define     STEPPER_MOTOR_CURRENT_ANGLE_DEG_RATE_LIMIT    (0.0157F)

#ifndef STEPPER_MOTOR_CURRENT_ERROR_RETURN
 #define    STEPPER_MOTOR_CURRENT_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* A/D conversion finish interrupt routine */
/* Process from "A/D conversion" to "PWM Modulation" */
void rm_stepper_motor_current_cyclic(stepper_motor_driver_callback_args_t * p_args);

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))

/* Process to get rotor angle and speed information from angle module */
static void rm_stepper_motor_current_angle_speed_get(stepper_motor_current_instance_t const * p_instance);

/* static functions */
static void rm_stepper_motor_current_foc_cyclic(stepper_motor_current_instance_t const * p_instance);
static void rm_stepper_motor_current_control(stepper_motor_current_instance_t const * p_instance,
                                             float                                    f_ia_ad, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                             float                                    f_ib_ad,
                                             float                                    f_vdc_ad);

static void rm_stepper_motor_current_pi_param_reset(stepper_motor_current_instance_ctrl_t * const p_ctrl);

static void rm_stepper_motor_current_decoupling(stepper_motor_current_instance_ctrl_t * const   p_ctrl,
                                                float                                           f_speed_rad,
                                                const stepper_motor_current_motor_parameter_t * p_mtr);

static void rm_stepper_motor_current_voltage_limit_ab(stepper_motor_current_instance_ctrl_t * const p_ctrl);
static void rm_stepper_motor_current_voltage_limit_dq(stepper_motor_current_instance_ctrl_t * const p_ctrl);

static void rm_stepper_motor_current_transform_dq_ab_abs(const float f_angle, const float * f_dq, float * f_ab);

static float rm_stepper_motor_current_sample_delay_compensation(float f4_angle_rad,
                                                                float f4_speed_rad,
                                                                float f4_ctrl_period,
                                                                float f4_magnitude);
static void rm_stepper_motor_current_forced_voltage_output(stepper_motor_current_instance_ctrl_t * const p_ctrl,
                                                           stepper_motor_driver_instance_t const * const p_driver_instance);
static void rm_stepper_motor_current_transform_ab_dq_abs(const float f_angle, const float * f_ab, float * f_dq);

 #if (STEPPER_MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
static void rm_stepper_motor_current_angle_speed_get_resolver(stepper_motor_current_instance_t const * p_instance);
static void rm_stepper_motor_current_controller_resolver(stepper_motor_current_instance_t const * p_instance,
                                                         float                                    f_ia_ad,
                                                         float                                    f_ib_ad,
                                                         float                                    f_vdc_ad);

 #endif
#endif

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1))
static void rm_stepper_motor_current_openloop_cyclic(stepper_motor_current_instance_t const * p_instance);

#endif

static void rm_stepper_motor_current_init_current_input(stepper_motor_current_input_t * const p_input);
static void rm_stepper_motor_current_reset(stepper_motor_current_instance_ctrl_t * const p_ctrl); /* PRQA S 1710 EOF # Advisory D-4.5 */
static void rm_stepper_motor_current_init_current_output(stepper_motor_current_output_t * const p_output);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const stepper_motor_current_api_t g_stepper_motor_current_on_stepper_motor_current = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                = RM_STEPPER_MOTOR_CURRENT_Open,                            /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close               = RM_STEPPER_MOTOR_CURRENT_Close,
    .reset               = RM_STEPPER_MOTOR_CURRENT_Reset,
    .run                 = RM_STEPPER_MOTOR_CURRENT_Run,
    .parameterSet        = RM_STEPPER_MOTOR_CURRENT_ParameterSet,
    .currentReferenceSet = RM_STEPPER_MOTOR_CURRENT_CurrentReferenceSet,
    .speedPhaseSet       = RM_STEPPER_MOTOR_CURRENT_SpeedPhaseSet,
    .currentSet          = RM_STEPPER_MOTOR_CURRENT_CurrentSet,
    .parameterGet        = RM_STEPPER_MOTOR_CURRENT_ParameterGet,
    .currentGet          = RM_STEPPER_MOTOR_CURRENT_CurrentGet,
    .phaseVoltageGet     = RM_STEPPER_MOTOR_CURRENT_PhaseVoltageGet,
    .parameterUpdate     = RM_STEPPER_MOTOR_CURRENT_ParameterUpdate,
    .speedSet            = RM_STEPPER_MOTOR_CURRENT_SpeedSet,
    .stepSet             = RM_STEPPER_MOTOR_CURRENT_StepSet,
    .phaseVoltageSet     = RM_STEPPER_MOTOR_CURRENT_PhaseVoltageSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_CURRENT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Motor Current Module. Implements @ref stepper_motor_current_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor Current successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be open once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_Open (stepper_motor_current_ctrl_t * const      p_ctrl,                            /* PRQA S 1505 EOF # Advisory R-8.7 */
                                         stepper_motor_current_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_stepper_motor_driver_instance);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    stepper_motor_current_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_current_extended_cfg_t const *) p_cfg->p_extend;
 #if (STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_cfg->p_stepper_motor_angle_instance);
    FSP_ASSERT(NULL != p_extended_cfg);
 #endif
#endif

    /* Assign driver instance pointer from p_cfg to p_instance_ctrl */
    p_instance_ctrl->p_driver_instance = p_cfg->p_stepper_motor_driver_instance;

    /* Assign angle instance pointer from p_cfg to p_instance_ctrl if supported */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Reset runtime variables in current p_instance_ctrl */
    rm_stepper_motor_current_reset(p_instance_ctrl);

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    p_instance_ctrl->st_pi_id.f_ilimit = p_extended_cfg->f_ilimit;
    p_instance_ctrl->st_pi_iq.f_ilimit = p_extended_cfg->f_ilimit;

    rm_stepper_motor_current_pi_gain_calc(p_extended_cfg->p_motor_parameter,
                                          p_extended_cfg->p_design_parameter,
                                          &(p_instance_ctrl->st_pi_id),
                                          &(p_instance_ctrl->st_pi_iq),
                                          p_extended_cfg->f_current_ctrl_period * STEPPER_MOTOR_CURRENT_DIV_KHZ);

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
    rm_stepper_motor_voltage_error_compensation_init(&(p_instance_ctrl->st_vcomp));

    /* Assign angle instance pointer from p_cfg to p_instance_ctrl if supported */
    p_instance_ctrl->p_angle_instance = p_cfg->p_stepper_motor_angle_instance;

    /* Open Motor Angle Module */
    if (NULL != p_instance_ctrl->p_angle_instance)
    {
        err = p_instance_ctrl->p_angle_instance->p_api->open(p_instance_ctrl->p_angle_instance->p_ctrl,
                                                             p_instance_ctrl->p_angle_instance->p_cfg);
    }
#endif

    if (FSP_SUCCESS == err)
    {
        /* Open Motor Driver Access Module */
        if (NULL != p_instance_ctrl->p_driver_instance)
        {
            err = p_instance_ctrl->p_driver_instance->p_api->open(p_instance_ctrl->p_driver_instance->p_ctrl,
                                                                  p_instance_ctrl->p_driver_instance->p_cfg);
        }
    }

    if (FSP_SUCCESS == err)
    {
        /* Mark Motor Current as open */
        p_instance_ctrl->open = STEPPER_MOTOR_CURRENT_OPEN;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Motor Current Module. Implements @ref stepper_motor_current_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_Close (stepper_motor_current_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    rm_stepper_motor_current_reset(p_instance_ctrl);

    /* Close motor driver access */
    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->close(p_instance_ctrl->p_driver_instance->p_ctrl);
    }

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    if (FSP_SUCCESS == err)
    {
        rm_stepper_motor_voltage_error_compensation_init(&(p_instance_ctrl->st_vcomp));

        /* Close motor angle */
        if (NULL != p_instance_ctrl->p_angle_instance)
        {
            err = p_instance_ctrl->p_angle_instance->p_api->close(p_instance_ctrl->p_angle_instance->p_ctrl);
        }
    }
#endif

    /* Mark Motor Current as close */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = STEPPER_MOTOR_CURRENT_CLOSE;
    }

    return err;
}                                                                                      /* End of function RM_STEPPER_MOTOR_CURRENT_Close */

/*******************************************************************************************************************//**
 * @brief Reset variables of Motor Current Module. Implements @ref stepper_motor_current_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_Reset (stepper_motor_current_ctrl_t * const p_ctrl) /* PRQA S 1710 EOF # Advisory D-4.5 */
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = STEPPER_MOTOR_CURRENT_FLG_CLR;

    /* Reset motor driver access */
    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->reset(p_instance_ctrl->p_driver_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        rm_stepper_motor_current_reset(p_instance_ctrl);

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
        rm_stepper_motor_voltage_error_compensation_reset(&(p_instance_ctrl->st_vcomp));

        /* Reset motor angle */
        if (NULL != p_instance_ctrl->p_angle_instance)
        {
            p_instance_ctrl->p_angle_instance->p_api->reset(p_instance_ctrl->p_angle_instance->p_ctrl);
        }
#endif
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_Reset */

/*******************************************************************************************************************//**
 * @brief Run (Start) the Current Control. Implements @ref stepper_motor_current_api_t::run
 *
 * @retval FSP_SUCCESS              Successfully run.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_Run (stepper_motor_current_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open)
    {
        p_instance_ctrl->u1_active = STEPPER_MOTOR_CURRENT_FLG_SET;
    }

    return err;
}                                                                                                    /* End of function RM_STEPPER_MOTOR_CURRENT_Run */

/*******************************************************************************************************************//**
 * @brief Set (Input) Parameter Data. Implements @ref stepper_motor_current_api_t::parameterSet
 *
 * @retval FSP_SUCCESS              Successfully parameter data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input argument error.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode (open loop control algorithm)
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_ParameterSet (stepper_motor_current_ctrl_t * const        p_ctrl, /* PRQA S 1712, 3673 EOF # Advisory D-5.1, Advisory R-8.13 */
                                                 stepper_motor_current_input_t const * const p_st_input)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_st_input, FSP_ERR_INVALID_ARGUMENT);
 #endif

    if (NULL != p_st_input)
    {
        p_instance_ctrl->st_input = *p_st_input;

        /* Fetch control state into instance control structure */
        p_instance_ctrl->u1_offset_adj_mode     = p_instance_ctrl->st_input.u1_offset_adj_mode;
        p_instance_ctrl->u1_angle_adj_state     = p_instance_ctrl->st_input.u1_angle_adj_state;
        p_instance_ctrl->u1_run_mode            = p_instance_ctrl->st_input.u1_run_mode;
        p_instance_ctrl->u1_adj_count_full_flag = p_instance_ctrl->st_input.u1_adj_count_full_flag;
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_st_input);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_ParameterSet */

/*******************************************************************************************************************//**
 * @brief Set Current Reference Data. Implements @ref stepper_motor_current_api_t::currentReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully current reference data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_CurrentReferenceSet (stepper_motor_current_ctrl_t * const p_ctrl,
                                                        float const                          id_reference,
                                                        float const                          iq_reference)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    p_instance_ctrl->f_id_ref = id_reference;
    p_instance_ctrl->f_iq_ref = iq_reference;

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(id_reference);
    FSP_PARAMETER_NOT_USED(iq_reference);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_CurrentReferenceSet */

/*******************************************************************************************************************//**
 * @brief Set Current Speed & rotor phase Data. Implements @ref stepper_motor_current_api_t::speedPhaseSet
 *
 * @retval FSP_SUCCESS              Successfully current speed & rotor phase data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_SpeedPhaseSet (stepper_motor_current_ctrl_t * const p_ctrl,
                                                  float const                          speed,
                                                  float const                          phase)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    p_instance_ctrl->f_speed_rad   = speed;
    p_instance_ctrl->f_rotor_angle = phase;

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(speed);
    FSP_PARAMETER_NOT_USED(phase);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_SpeedPhaseSet */

/*******************************************************************************************************************//**
 * @brief Set d/q-axis Current & Voltage Data. Implements @ref stepper_motor_current_api_t::currentSet
 *
 * @retval FSP_SUCCESS              Successfully d/q-axis current & voltage data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_CurrentSet (stepper_motor_current_ctrl_t * const                p_ctrl,
                                               stepper_motor_current_input_current_t const * const p_st_current,
                                               stepper_motor_current_input_voltage_t const * const p_st_voltage)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_st_current, FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_st_voltage, FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(p_st_voltage->vdc > 0.0F, FSP_ERR_INVALID_ARGUMENT);
#endif

    if ((NULL != p_st_current) && (NULL != p_st_voltage))
    {
        p_instance_ctrl->f_ia_ad  = p_st_current->ia;
        p_instance_ctrl->f_ib_ad  = p_st_current->ib;
        p_instance_ctrl->f_vdc_ad = p_st_voltage->vdc;

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
        p_instance_ctrl->f_v_amp_max = p_st_voltage->va_max;
#endif
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_CurrentSet */

/*******************************************************************************************************************//**
 * @brief Get Output Parameters. Implements @ref stepper_motor_current_api_t::parameterGet
 *
 * @retval FSP_SUCCESS              Successful output parameters get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_ParameterGet (stepper_motor_current_ctrl_t * const   p_ctrl,
                                                 stepper_motor_current_output_t * const p_st_output)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_st_output, FSP_ERR_INVALID_ARGUMENT);
 #endif

    stepper_motor_current_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
 #endif
    if (NULL != p_st_output)
    {
        if (STEPPER_MOTOR_CURRENT_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
        {
            p_st_output->f_vamax            = p_instance_ctrl->f_v_amp_max;
            p_st_output->f_speed_rad        = p_instance_ctrl->f_speed_rad;
            p_st_output->f_rotor_elec_angle = p_instance_ctrl->f_rotor_angle;
            p_st_output->f_rotor_mech_angle = p_instance_ctrl->f_rotor_mech_angle;
            p_st_output->f_position_rad     = p_instance_ctrl->f_position_rad;

            p_st_output->u1_flag_get_iref = p_instance_ctrl->u1_flag_crnt_offset;

            p_st_output->f_speed_rpm = p_instance_ctrl->f_speed_rad /
                                       (float) p_extended_cfg->p_motor_parameter->u2_mtr_pp *
                                       STEPPER_MOTOR_CURRENT_60_TWOPI;

            p_st_output->u1_angle_adj_state = p_instance_ctrl->u1_angle_adj_state;
            p_st_output->u1_offset_adj_mode = p_instance_ctrl->u1_offset_adj_mode;
        }
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_st_output);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_ParameterGet */

/*******************************************************************************************************************//**
 * @brief Get d/q-axis Current. Implements @ref stepper_motor_current_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful d/q-axis current data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_CurrentGet (stepper_motor_current_ctrl_t * const p_ctrl,
                                               float * const                        p_id,
                                               float * const                        p_iq)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_id, FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_iq, FSP_ERR_INVALID_ARGUMENT);
 #endif

    rm_stepper_motor_current_transform_ab_dq_abs(p_instance_ctrl->f_rotor_angle, &(p_instance_ctrl->f_ia_ad),
                                                 &(p_instance_ctrl->f_id_ad));

    *p_id = p_instance_ctrl->f_id_ad;
    *p_iq = p_instance_ctrl->f_iq_ad;

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_id);
    FSP_PARAMETER_NOT_USED(p_iq);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_CurrentGet */

/*******************************************************************************************************************//**
 * @brief Gets the set phase voltage. Implements @ref stepper_motor_current_api_t::phaseVoltageGet
 *
 * @retval FSP_SUCCESS              Successful phase voltage get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_PhaseVoltageGet (stepper_motor_current_ctrl_t * const        p_ctrl,
                                                    stepper_motor_current_get_voltage_t * const p_voltage)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    float     f4_iab_ref[2] = {0.0F, 0.0F};
    fsp_err_t err           = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_voltage, FSP_ERR_INVALID_ARGUMENT);
 #endif

    stepper_motor_current_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Update dynamic PI current control integral limit value base on Va_max */
    /* Va_max = ((Max duty - Min duty) - 2 * Voltage_error_ratio)) * V_Bus */
    float f4_target_ilimit = fminf(p_extended_cfg->f_ilimit, p_instance_ctrl->f_v_amp_max);

    p_instance_ctrl->st_pi_id.f_ilimit = f4_target_ilimit;
    p_instance_ctrl->st_pi_iq.f_ilimit = f4_target_ilimit;

    /* Feedback control (Current) */
    rm_stepper_motor_current_pi_calculation(p_instance_ctrl);

    /* Decoupling control */
    rm_stepper_motor_current_decoupling(p_instance_ctrl, p_instance_ctrl->f_speed_rad,
                                        p_extended_cfg->p_motor_parameter);

    /* Limit voltage vector */
    rm_stepper_motor_current_voltage_limit_dq(p_instance_ctrl);
    p_voltage->vd_reference = p_instance_ctrl->f_vd_ref;
    p_voltage->vq_reference = p_instance_ctrl->f_vq_ref;

    /* Angle update by sample delay compensation */
    if ((STEPPER_MOTOR_CURRENT_SAMPLE_DELAY_COMPENSATION_ENABLE == p_extended_cfg->u1_sample_delay_comp_enable) &&
        (p_instance_ctrl->u1_run_mode == STEPPER_MOTOR_CURRENT_MODE_DRIVE))
    {
        p_instance_ctrl->f_rotor_angle =
            rm_stepper_motor_current_sample_delay_compensation(p_instance_ctrl->f_rotor_angle,
                                                               p_instance_ctrl->f_speed_rad,
                                                               p_extended_cfg->f_current_ctrl_period * STEPPER_MOTOR_CURRENT_DIV_KHZ,
                                                               p_extended_cfg->f_period_magnitude_value);
    }

    /* Inverse Park Transformation */
    /* Coordinate transformation (dq->ab) */        /* PRQA S 2053 EOF # Advisory D-4.4 */
    rm_stepper_motor_current_transform_dq_ab_abs(p_instance_ctrl->f_rotor_angle, &(p_instance_ctrl->f_vd_ref),
                                                 &(p_instance_ctrl->f_v_ref_a));

    /* Voltage error compensation */
    rm_stepper_motor_current_transform_dq_ab_abs(p_instance_ctrl->f_rotor_angle, &(p_instance_ctrl->f_id_ref),
                                                 &(f4_iab_ref[0]));

    rm_stepper_motor_voltage_error_compensation_main(&(p_instance_ctrl->st_vcomp), &(p_instance_ctrl->f_v_ref_a),
                                                     &(f4_iab_ref[0]), p_instance_ctrl->f_vdc_ad);

    /* Limit voltage vector (ab) */
    rm_stepper_motor_current_voltage_limit_ab(p_instance_ctrl);

    p_voltage->va_reference = p_instance_ctrl->f_v_ref_a;
    p_voltage->vb_reference = p_instance_ctrl->f_v_ref_b;

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_voltage);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_PhaseVoltageGet */

/*******************************************************************************************************************//**
 * @brief Update the parameters of Current Control. Implements @ref stepper_motor_current_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully current parameters data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_ParameterUpdate (stepper_motor_current_ctrl_t * const      p_ctrl,
                                                    stepper_motor_current_cfg_t const * const p_cfg)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(NULL != p_cfg, FSP_ERR_INVALID_ARGUMENT);
 #endif
    stepper_motor_current_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_current_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->st_pi_id.f_ilimit = p_extended_cfg->f_ilimit;
    p_instance_ctrl->st_pi_iq.f_ilimit = p_extended_cfg->f_ilimit;

    rm_stepper_motor_current_pi_gain_calc(p_extended_cfg->p_motor_parameter,
                                          p_extended_cfg->p_design_parameter,
                                          &(p_instance_ctrl->st_pi_id),
                                          &(p_instance_ctrl->st_pi_iq),
                                          p_extended_cfg->f_current_ctrl_period * STEPPER_MOTOR_CURRENT_DIV_KHZ);

    rm_stepper_motor_voltage_error_compensation_init(&(p_instance_ctrl->st_vcomp));

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_cfg);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_ParameterUpdate */

/*******************************************************************************************************************//**
 * @brief Set speed value. Implements @ref stepper_motor_current_api_t::speedSet
 *
 * @retval FSP_SUCCESS              Successfully set speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_SpeedSet (stepper_motor_current_ctrl_t * const p_ctrl, float const speed_rpm)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err =
            p_instance_ctrl->p_driver_instance->p_api->speedSet(p_instance_ctrl->p_driver_instance->p_ctrl, speed_rpm);
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(speed_rpm);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_SpeedSet */

/*******************************************************************************************************************//**
 * @brief Set the number of steps to move. Implements @ref stepper_motor_current_api_t::stepSet
 *
 * @retval FSP_SUCCESS              Successfully step set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_StepSet (stepper_motor_current_ctrl_t * const p_ctrl, uint32_t step_num)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->stepSet(p_instance_ctrl->p_driver_instance->p_ctrl, step_num);
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(step_num);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_StepSet */

/*******************************************************************************************************************//**
 * @brief Set phase voltage output. Implements @ref stepper_motor_current_api_t::phaseVoltageSet
 *
 * @retval FSP_SUCCESS              Successfully step set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_CURRENT_PhaseVoltageSet (stepper_motor_current_ctrl_t * const p_ctrl,
                                                    float                                a_voltage,
                                                    float                                b_voltage)
{
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1))
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_current_instance_ctrl_t *) p_ctrl;

 #if STEPPER_MOTOR_CURRENT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_CURRENT_ERROR_RETURN(STEPPER_MOTOR_CURRENT_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    if (NULL != p_instance_ctrl->p_driver_instance)
    {
        err = p_instance_ctrl->p_driver_instance->p_api->phaseVoltageSet(p_instance_ctrl->p_driver_instance->p_ctrl,
                                                                         a_voltage,
                                                                         b_voltage);
    }

    return err;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(a_voltage);
    FSP_PARAMETER_NOT_USED(b_voltage);

    return FSP_ERR_UNSUPPORTED;
#endif
}                                      /* End of function RM_STEPPER_MOTOR_CURRENT_PhaseVoltageSet */

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_CURRENT)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_cyclic
 * Description   : Cyclic Process of Current Control (Performed at ADC Finish Interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_current_cyclic (stepper_motor_driver_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_current_instance_t const * p_instance = (stepper_motor_current_instance_t const *) p_args->p_context;
    stepper_motor_current_callback_args_t    temp_args_t;

    if (NULL != p_instance)
    {
        switch (p_args->event)
        {
            case STEPPER_MOTOR_DRIVER_EVENT_FORWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_instance->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_CURRENT_EVENT_FORWARD;
                    temp_args_t.p_context = p_instance->p_cfg->p_context;
                    (p_instance->p_cfg->p_callback)(&temp_args_t);
                }

                break;
            }

            /* Current Control Timing */
            case STEPPER_MOTOR_DRIVER_EVENT_CURRENT:
            {
#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1))
                rm_stepper_motor_current_openloop_cyclic(p_instance);
#endif

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
                rm_stepper_motor_current_foc_cyclic(p_instance);
#endif
                break;
            }

            case STEPPER_MOTOR_DRIVER_EVENT_BACKWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_instance->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_CURRENT_EVENT_BACKWARD;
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
    }
}                                      /* End of function rm_stepper_motor_current_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_reset
 * Description   : Resets FOC current control module
 * Arguments     : p_ctrl - The pointer to the FOC current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_reset (stepper_motor_current_instance_ctrl_t * const p_ctrl)
{
    p_ctrl->u1_active   = STEPPER_MOTOR_CURRENT_FLG_CLR;
    p_ctrl->u1_run_mode = STEPPER_MOTOR_CURRENT_MODE_INIT;

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))
    rm_stepper_motor_current_pi_param_reset(p_ctrl);
#endif

    /* Reset old measured values */
    p_ctrl->f_ia_ad     = 0.0F;
    p_ctrl->f_ib_ad     = 0.0F;
    p_ctrl->f_id_ad     = 0.0F;
    p_ctrl->f_iq_ad     = 0.0F;
    p_ctrl->f_vdc_ad    = 0.0F;
    p_ctrl->f_v_amp_max = 0.0F;

    p_ctrl->f_speed_rad        = 0.0F;
    p_ctrl->f_rotor_angle      = 0.0F;
    p_ctrl->f_position_rad     = 0.0F;
    p_ctrl->f_rotor_mech_angle = 0.0F;

    rm_stepper_motor_current_init_current_input(&(p_ctrl->st_input));
    rm_stepper_motor_current_init_current_output(&(p_ctrl->st_output));

    /* Reset calibration state */
    p_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET;
    p_ctrl->u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;

    /* Reset related flag */
    p_ctrl->u1_flag_crnt_offset    = STEPPER_MOTOR_CURRENT_FLG_CLR;
    p_ctrl->u1_adj_count_full_flag = STEPPER_MOTOR_CURRENT_FLG_CLR;
}                                      /* End of function rm_stepper_motor_current_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_init_current_input
 * Description   : Initialize current control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_init_current_input (stepper_motor_current_input_t * const p_input)
{
    p_input->u1_run_mode            = STEPPER_MOTOR_CURRENT_MODE_INIT;
    p_input->u1_angle_adj_state     = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;
    p_input->u1_offset_adj_mode     = STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET;
    p_input->f_id_ref               = 0.0F;
    p_input->f_iq_ref               = 0.0F;
    p_input->u1_adj_count_full_flag = STEPPER_MOTOR_CURRENT_FLG_CLR;
}                                      /* End of function rm_stepper_motor_current_init_current_input */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_init_current_output
 * Description   : Initialize current control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_init_current_output (stepper_motor_current_output_t * const p_output)
{
    p_output->f_vamax            = 0.0F;
    p_output->f_speed_rad        = 0.0F;
    p_output->f_speed_rpm        = 0.0F;
    p_output->f_rotor_elec_angle = 0.0F;
    p_output->f_rotor_mech_angle = 0.0F;
    p_output->f_position_rad     = 0.0F;

    p_output->u1_flag_get_iref   = STEPPER_MOTOR_CURRENT_FLG_CLR;
    p_output->u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;
    p_output->u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET;
}                                      /* End of function rm_stepper_motor_current_init_current_output */

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_openloop_cyclic
 * Description   : Cyclic Process of Current Control with openloop (Performed at ADC Finish Interrupt)
 * Arguments     : p_ctrl - The pointer to the current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_openloop_cyclic (stepper_motor_current_instance_t const * p_instance)
{
    float f_ia_ad  = 0.0F;
    float f_ib_ad  = 0.0F;
    float f_vdc_ad = 0.0F;

    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    stepper_motor_driver_instance_t const * p_driver_instance = p_instance_ctrl->p_driver_instance;
    stepper_motor_driver_current_get_t      temp_drv_crnt_get;

    stepper_motor_current_input_current_t temp_input_current;
    stepper_motor_current_input_voltage_t temp_input_voltage;

    /* Get A/D converted data */
    p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_drv_crnt_get);
    f_ia_ad  = temp_drv_crnt_get.ia;
    f_ib_ad  = temp_drv_crnt_get.ib;
    f_vdc_ad = temp_drv_crnt_get.vdc;

    temp_input_current.ia  = f_ia_ad;
    temp_input_current.ib  = f_ib_ad;
    temp_input_voltage.vdc = f_vdc_ad;
    p_instance->p_api->currentSet(p_instance_ctrl, &temp_input_current, &temp_input_voltage);

    /* Get offset current */
    if (STEPPER_MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
    {
        if (p_instance_ctrl->u1_flag_crnt_offset == STEPPER_MOTOR_CURRENT_FLG_CLR)
        {
            if (NULL != p_driver_instance)
            {
                /* Measure current offset values */
                p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                               &(p_instance_ctrl->u1_flag_crnt_offset));
            }
        }
    }
}                                      /* End of function rm_stepper_motor_current_openloop_cyclic */

#endif                                 /* End of #if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_OPEN_LOOP == (1)) */

#if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_transform_ab_dq_abs
 * Description   : Coordinate transform alpha beta to dq (Park transform)
 * Arguments     : f_angle  - rotor angle (electrical)
 *                 f_ab     - the pointer to the [Alpha, Beta] array in [Alpha, Beta] format
 *                 f_dq     - where to store the [d,q] formatted array on dq coordinates
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_transform_ab_dq_abs (const float f_angle, const float * f_ab, float * f_dq)
{
    float f4_cos = cosf(f_angle);
    float f4_sin = sinf(f_angle);

    f_dq[0] = (f4_cos * f_ab[0]) + (f4_sin * f_ab[1]);
    f_dq[1] = -(f4_sin * f_ab[0]) + (f4_cos * f_ab[1]);
}                                      /* End of function rm_stepper_motor_current_transform_ab_dq_abs */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_foc_cyclic
 * Description   : Cyclic Process of Current Control with FOC (Performed at ADC Finish Interrupt)
 * Arguments     : p_ctrl - The pointer to the FOC current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_foc_cyclic (stepper_motor_current_instance_t const * p_instance)
{
    float f_ia_ad  = 0.0F;
    float f_ib_ad  = 0.0F;
    float f_vdc_ad = 0.0F;

    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    stepper_motor_driver_instance_t const      * p_driver_instance = p_instance_ctrl->p_driver_instance;
    stepper_motor_driver_current_get_t           temp_drv_crnt_get;
    stepper_motor_current_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_current_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    stepper_motor_angle_instance_t const * p_angle = p_instance_ctrl->p_angle_instance;

    /* Calculate angle and speed value */
    p_angle->p_api->internalCalculate(p_angle->p_ctrl);

    /* Get A/D converted data */
    p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_drv_crnt_get);
    f_ia_ad  = temp_drv_crnt_get.ia;
    f_ib_ad  = temp_drv_crnt_get.ib;
    f_vdc_ad = temp_drv_crnt_get.vdc;
    p_instance_ctrl->f_v_amp_max = temp_drv_crnt_get.va_max;

    /* Get angle and speed */
    rm_stepper_motor_current_angle_speed_get(p_instance);
 #if (STEPPER_MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
    if (STEPPER_MOTOR_CURRENT_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
        rm_stepper_motor_current_controller_resolver(p_instance, f_ia_ad, f_ib_ad, f_vdc_ad);
    }
 #endif
}                                      /* End of function rm_stepper_motor_current_foc_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_angle_speed_get
 * Description   : Angle/Speed Process in Cyclic Process of Current Control
 * Arguments     : p_instance - The pointer to current control module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_angle_speed_get (stepper_motor_current_instance_t const * p_instance)
{
    stepper_motor_current_instance_ctrl_t * const p_ctrl = (stepper_motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    stepper_motor_current_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_current_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

 #if (STEPPER_MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))
    if (STEPPER_MOTOR_CURRENT_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
        rm_stepper_motor_current_angle_speed_get_resolver(p_instance);
    }
 #endif
}                                      /* End of function rm_stepper_motor_current_angle_speed_get */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_control
 * Description   : Current control process in close loop of Current Control
 * Arguments     : p_instance - The pointer to current control module instance
 *                 f_ia_ad - Alpha axis current value
 *                 f_ib_ad - Beta axis current value
 *                 f_vdc_ad - Bus voltage value
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_control (stepper_motor_current_instance_t const * p_instance,
                                              float                                    f_ia_ad,
                                              float                                    f_ib_ad,
                                              float                                    f_vdc_ad)
{
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    stepper_motor_driver_instance_t const * p_driver_instance = p_instance_ctrl->p_driver_instance;
    stepper_motor_current_callback_args_t   temp_args_t;

    float f_ref[2] = {0.0F, 0.0F};

    stepper_motor_current_input_current_t temp_input_current;
    stepper_motor_current_input_voltage_t temp_input_voltage;
    stepper_motor_current_get_voltage_t   temp_get_voltage;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance->p_cfg->p_callback)
    {
        temp_args_t.event     = STEPPER_MOTOR_CURRENT_EVENT_DATA_SET;
        temp_args_t.p_context = p_instance->p_cfg->p_context;
        (p_instance->p_cfg->p_callback)(&temp_args_t);
    }

    /* Coordinate transformation (ab->dq) */
    temp_input_current.ia     = f_ia_ad;
    temp_input_current.ib     = f_ib_ad;
    temp_input_voltage.vdc    = f_vdc_ad;
    temp_input_voltage.va_max = p_instance_ctrl->f_v_amp_max;

    /* Park Transformation */
    p_instance->p_api->currentSet(p_instance_ctrl, &temp_input_current, &temp_input_voltage);
    p_instance->p_api->currentGet(p_instance_ctrl, &(p_instance_ctrl->f_id_ad), &(p_instance_ctrl->f_iq_ad));

    if ((STEPPER_MOTOR_CURRENT_ANGLE_ADJ_0DEG == p_instance_ctrl->u1_angle_adj_state) &&
        (p_instance_ctrl->u1_adj_count_full_flag == STEPPER_MOTOR_CURRENT_FLG_SET))
    {
        /* Idle state, output neutral duty cycle for current to settle down */
        rm_stepper_motor_current_pi_param_reset(p_instance_ctrl);

        rm_stepper_motor_current_forced_voltage_output(p_instance_ctrl, p_instance_ctrl->p_driver_instance);
    }
    else
    {
        /* Current control */
        p_instance->p_api->currentReferenceSet(p_instance_ctrl,
                                               p_instance_ctrl->st_input.f_id_ref,
                                               p_instance_ctrl->st_input.f_iq_ref);

        p_instance->p_api->phaseVoltageGet(p_instance_ctrl, &temp_get_voltage);

        f_ref[0] = temp_get_voltage.va_reference;
        f_ref[1] = temp_get_voltage.vb_reference;

        /* Space vector modulation */
        p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl, f_ref[0], f_ref[1]);
    }
}                                      /* End of function rm_stepper_motor_current_control */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_pi_param_reset
 * Description   : Resets current control parameters
 * Arguments     : p_ctrl - The pointer to the FOC current control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_pi_param_reset (stepper_motor_current_instance_ctrl_t * const p_ctrl)
{
    /* Reset d-axis PI controller */
    p_ctrl->st_pi_id.f_err  = 0.0F;
    p_ctrl->st_pi_id.f_refi = 0.0F;

    /* Reset q-axis PI controller */
    p_ctrl->st_pi_iq.f_err  = 0.0F;
    p_ctrl->st_pi_iq.f_refi = 0.0F;

    /* Reset reference value */
    p_ctrl->st_input.f_id_ref = 0.0F;
    p_ctrl->st_input.f_iq_ref = 0.0F;

    p_ctrl->f_id_ref = 0.0F;
    p_ctrl->f_iq_ref = 0.0F;

    p_ctrl->f_vd_ref = 0.0F;
    p_ctrl->f_vq_ref = 0.0F;

    p_ctrl->f_v_ref_a = 0.0F;
    p_ctrl->f_v_ref_b = 0.0F;
}                                      /* End of function rm_stepper_motor_current_pi_param_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_decoupling
 * Description   : Decoupling control, cancels the interference voltage due to the magnet and inductance
 * Arguments     : p_ctrl       - The pointer to the FOC current control instance
 *                 f_speed_rad  - The electrical speed [rad/s]
 *                 p_mtr        - The pointer to the motor parameter data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_decoupling (stepper_motor_current_instance_ctrl_t * const   p_ctrl,
                                                 float                                           f_speed_rad,
                                                 const stepper_motor_current_motor_parameter_t * p_mtr)
{
    float f4_temp0;
    float f4_temp1;
    float f4_id;
    float f4_iq;

    f4_id = p_ctrl->f_id_ref;
    f4_iq = p_ctrl->f_iq_ref;

    f4_temp0 = p_mtr->f4_mtr_lq * f4_iq;             /* Lq * Iq */
    f4_temp0 = (-f_speed_rad) * f4_temp0;            /* Speed * Lq * Iq */
    f4_temp0 = f4_temp0 + (p_mtr->f4_mtr_r * f4_id); /* + R * Id */

    f4_temp1 = p_mtr->f4_mtr_ld * f4_id;             /* Ld * id */
    f4_temp1 = f4_temp1 + p_mtr->f4_mtr_m;           /* Ld * Id + Flux */
    f4_temp1 = f_speed_rad * f4_temp1;               /* Speed * (Ld * id + Flux) */
    f4_temp1 = f4_temp1 + (p_mtr->f4_mtr_r * f4_iq); /* + R * Iq */

    p_ctrl->f_vd_ref += f4_temp0;                    /* Vd = Vd - Speed * Lq * Iq + R * Id */
    p_ctrl->f_vq_ref += f4_temp1;                    /* Vq = Vq + Speed * (Ld * id + Flux) + R * Iq */
}                                                    /* End of function rm_stepper_motor_current_decoupling */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_voltage_limit_dq
 * Description   : Limit voltage vector, d-axis voltage has higher priority than q-axis voltage
 * Arguments     : p_ctrl - The pointer to the FOC current control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_voltage_limit_dq (stepper_motor_current_instance_ctrl_t * const p_ctrl)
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
        p_ctrl->f_vq_ref = rm_stepper_motor_current_limit_abs(p_ctrl->f_vq_ref, f4_vq_lim);
    }
}                                      /* End of function rm_stepper_motor_current_voltage_limit_dq */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_voltage_limit_ab
 * Description   : Limit voltage vector for ab-axis
 * Arguments     : p_ctrl - The pointer to the FOC current control structure
 * Return Value  : None
 ***********************************************************************************************************************/
static void rm_stepper_motor_current_voltage_limit_ab (stepper_motor_current_instance_ctrl_t * const p_ctrl)
{
    float f4_va        = p_ctrl->f_v_ref_a;
    float f4_vb        = p_ctrl->f_v_ref_b;
    float f4_va_max    = p_ctrl->f_v_amp_max;
    float f4_mag_sq    = (f4_va * f4_va) + (f4_vb * f4_vb);
    float f4_va_max_sq = f4_va_max * f4_va_max;

    /* Check if saturation is happening yet */
    if (f4_mag_sq > f4_va_max_sq)
    {
        /* Scale voltage vectors */
        float f4_mag         = sqrtf(f4_mag_sq);
        float f4_scale_ratio = f4_va_max / f4_mag;

        f4_va *= f4_scale_ratio;
        f4_vb *= f4_scale_ratio;
    }

    p_ctrl->f_v_ref_a = f4_va;
    p_ctrl->f_v_ref_b = f4_vb;
}                                      /* End of function rm_stepper_motor_current_voltage_limit_ab */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_transform_dq_ab_abs
 * Description   : Coordinate transform dq to alpha beta coordinate (Inverse Park transform)
 * Arguments     : angle     - rotor angle (electrical)
 *                 f_dq      - the pointer to the dq-axis value array in [D,Q] format
 *                 f_ab      - where to store the [Alpha, Beta] formatted quantities array
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_transform_dq_ab_abs (const float f_angle, const float * f_dq, float * f_ab)
{
    float f4_cos = cosf(f_angle);
    float f4_sin = sinf(f_angle);

    f_ab[0] = (f4_cos * f_dq[0]) - (f4_sin * f_dq[1]);
    f_ab[1] = (f4_sin * f_dq[0]) + (f4_cos * f_dq[1]);
}                                      /* End of function rm_stepper_motor_current_transform_dq_ab_abs */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_current_sample_delay_compensation
 * Description  : current control sampling delay compensation
 * Arguments    : f4_angle_rad   - motor angle (electrical) [rad]
 *              : f4_speed_rad   - motor speed (electrical) [rad/s]
 *              : f4_ctrl_period - motor current control period
 *              : f4_magnitude   - period magnification value for sampling delay compensation
 * Return Value : motor angle (electrical) [rad/s]
 **********************************************************************************************************************/
static float rm_stepper_motor_current_sample_delay_compensation (float f4_angle_rad,
                                                                 float f4_speed_rad,
                                                                 float f4_ctrl_period,
                                                                 float f4_magnitude)
{
    float f4_comp_angle_rad = 0.0F;

    f4_comp_angle_rad = f4_speed_rad * f4_ctrl_period * f4_magnitude;
    f4_comp_angle_rad = f4_angle_rad + f4_comp_angle_rad;

    /* Limit angle value of one rotation */
    if (f4_comp_angle_rad >= STEPPER_MOTOR_CURRENT_TWOPI)
    {
        f4_comp_angle_rad -= STEPPER_MOTOR_CURRENT_TWOPI;
    }
    else if (f4_comp_angle_rad < 0.0F)
    {
        f4_comp_angle_rad += STEPPER_MOTOR_CURRENT_TWOPI;
    }
    else
    {
        /* Do nothing */
    }

    return f4_comp_angle_rad;
}                                      /* End of function rm_stepper_motor_current_sample_delay_compensation */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_forced_voltage_output
 * Description   : Forced dq-axus voltage command value down to lower layer.
 * Arguments     : p_ctrl - The pointer to current module instance
 *                 p_driver_instance - The pointer to driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_forced_voltage_output (stepper_motor_current_instance_ctrl_t * const p_ctrl,
                                                            stepper_motor_driver_instance_t const * const p_driver_instance)
{
    float f_dq[2];
    float f_ab[2];

    /* Forced dq references */
    f_dq[0] = p_ctrl->f_vd_ref;
    f_dq[1] = p_ctrl->f_vq_ref;

    /* dq -> ab axis using forced electrical angle */
    rm_stepper_motor_current_transform_dq_ab_abs(p_ctrl->f_rotor_angle, &f_dq[0], &f_ab[0]);

    /* Send phase references to driver */
    p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl, f_ab[0], f_ab[1]);
}                                      /* End of function rm_stepper_motor_current_forced_voltage_output */

 #if (STEPPER_MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_controller_resolver
 * Description   : Switch control state of resolver sensor in current callback
 * Arguments     : p_instance - The pointer to current module instance
 *                 f_ia_ad - Alpha axis current value
 *                 f_ib_ad - Beta axis current value
 *                 f_vdc_ad - Bus voltage value
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_controller_resolver (stepper_motor_current_instance_t const * p_instance,
                                                          float                                    f_ia_ad,
                                                          float                                    f_ib_ad,
                                                          float                                    f_vdc_ad)
{
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_current_instance_ctrl_t *) p_instance->p_ctrl;
    stepper_motor_driver_instance_t const * p_driver_instance = p_instance_ctrl->p_driver_instance;

    /* Active Current Control */
    if (STEPPER_MOTOR_CURRENT_FLG_SET == p_instance_ctrl->u1_active)
    {
        if ((p_instance_ctrl->u1_run_mode == STEPPER_MOTOR_CURRENT_MODE_OFFSET_ADJUST) &&
            (p_instance_ctrl->u1_offset_adj_mode == STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET))
        {
            if (NULL != p_driver_instance)
            {
                /* Measure current offset values */
                p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                               &(p_instance_ctrl->u1_flag_crnt_offset));
            }
        }
        else
        {
            /* Main process for i_ref, i_fb to generate v_ref */
            rm_stepper_motor_current_control(p_instance, f_ia_ad, f_ib_ad, f_vdc_ad);
        }
    }
}                                      /* End of function rm_stepper_motor_current_controller_resolver */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_current_angle_speed_get_resolver
 * Description   : Obtain rotor position and speed information for motor control
 * Arguments     : p_instance - The pointer to current module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_current_angle_speed_get_resolver (stepper_motor_current_instance_t const * p_instance)
{
    stepper_motor_current_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_current_instance_ctrl_t *) p_instance->p_ctrl;

    stepper_motor_angle_instance_t const * p_angle = p_instance_ctrl->p_angle_instance;

    float f_dummy_elec_angle = 0.0F;
    float f_dummy_elec_speed = 0.0F;

    switch (p_instance_ctrl->u1_run_mode)
    {
        case STEPPER_MOTOR_CURRENT_MODE_OFFSET_ADJUST:
        {
            if (STEPPER_MOTOR_CURRENT_OFAJ_POS_OFFSET == p_instance_ctrl->u1_offset_adj_mode)
            {
                if (STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG == p_instance_ctrl->u1_angle_adj_state)
                {
                    p_instance_ctrl->f_rotor_angle = STEPPER_MOTOR_CURRENT_PI * 0.5F;
                    p_instance_ctrl->f_speed_rad   = 0.0F;
                }
                else if ((STEPPER_MOTOR_CURRENT_ANGLE_ADJ_0DEG == p_instance_ctrl->u1_angle_adj_state) &&
                         (p_instance_ctrl->u1_adj_count_full_flag == STEPPER_MOTOR_CURRENT_FLG_CLR))
                {
                    /* Keep electrical angle and speed equal zero in this state */
                    p_instance_ctrl->f_rotor_angle -= STEPPER_MOTOR_CURRENT_ANGLE_DEG_RATE_LIMIT;
                    if (0.0F > p_instance_ctrl->f_rotor_angle)
                    {
                        p_instance_ctrl->f_rotor_angle = 0.0F;
                    }

                    p_instance_ctrl->f_speed_rad = 0.0F;

                    /* But need to read real mechanical angle for offset angle calculation */
                    if (NULL != p_angle)
                    {
                        p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(f_dummy_elec_angle), &(f_dummy_elec_speed),
                                                      &(p_instance_ctrl->f_rotor_mech_angle));
                    }
                }
                else if ((STEPPER_MOTOR_CURRENT_ANGLE_ADJ_0DEG == p_instance_ctrl->u1_angle_adj_state) &&
                         (p_instance_ctrl->u1_adj_count_full_flag == STEPPER_MOTOR_CURRENT_FLG_SET))
                {
                    if (NULL != p_angle)
                    {
                        /* Received mechanical offset angle value - output real angle */
                        p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_instance_ctrl->f_rotor_angle),
                                                      &(f_dummy_elec_speed), &(p_instance_ctrl->f_position_rad));

                        /* Reset wrapped mechanical angle - unused at this point */
                        p_instance_ctrl->f_rotor_mech_angle = 0.0F;
                    }
                }
                else
                {
                    /* Do nothing */
                }
            }

            break;
        }

        case STEPPER_MOTOR_CURRENT_MODE_DRIVE:
        {
            /* Actual Feedback Speed & Angle detection */
            if (NULL != p_angle)
            {
                p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_instance_ctrl->f_rotor_angle),
                                              &(p_instance_ctrl->f_speed_rad), &(p_instance_ctrl->f_position_rad));
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_stepper_motor_current_angle_speed_get_resolver */

 #endif                                /* End of #if (STEPPER_MOTOR_CURRENT_CFG_SENSOR_TYPE_RESOLVER == (1)) */
#endif                                 /* End of #if (STEPPER_MOTOR_CURRENT_CFG_ALGORITHM_FOC == (1))*/
