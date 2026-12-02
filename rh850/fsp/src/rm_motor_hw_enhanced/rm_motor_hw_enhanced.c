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
#include "rm_motor_hw_enhanced.h"                      /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_api.h"
#include "bsp_cfg.h"

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1)) /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
 #include "r_enca_api.h"
#endif
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
 #include "rm_motor_sense_resolver.h"
#endif
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1))
 #include "rm_motor_estimate.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/*******************************************/
/* A/D conversion finish interrupt routine */
/*******************************************/
/* Process from "A/D conversion" to "PWM Moduration" */
void rm_motor_hw_enhanced_cyclic(emu3s_callback_args_t * p_args);

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
void        rm_hw_enhanced_enca_z_signal_clear(enca_callback_args_t * p_args);
static void rm_motor_hw_enhanced_angle_ofs_get_encoder(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl);
static void rm_motor_copy_hw_enhanced_encoder_angle(motor_hw_enhanced_output_t * const p_st_output,
                                                    motor_sense_encoder_input_t      * p_st_input);

#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
static void rm_motor_hw_enhanced_angle_ofs_get_resolver(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl);
static void rm_motor_copy_hw_enhanced_resolver_angle(motor_hw_enhanced_output_t * const p_st_output,
                                                     motor_sense_resolver_input_t     * p_st_input);

#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1))
static void rm_motor_hw_enhanced_sensorless_switch_openloop(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl);

#endif

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
static void rm_motor_hw_enhanced_gtm_set_uvw_duty(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl);

#endif

/* Current control process */
static void rm_motor_hw_enhanced_current_control(motor_hw_enhanced_instance_t const * p_instance);

/* Process to get rotor angle and speed information from angle module */
static void rm_motor_hw_enhanced_angle_cyclic(motor_hw_enhanced_instance_t const * p_instance);
fsp_err_t   rm_motor_hw_enhanced_current_offset_restart(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl); /* PRQA S 1710 EOF # Advisory D-4.5 */

/* static functions */
static void motor_hw_enhanced_reset(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl);
static void rm_motor_hw_enhanced_init_input(motor_hw_enhanced_input_t * p_input);
static void rm_motor_hw_enhanced_init_output(motor_hw_enhanced_output_t * p_output);
static void rm_motor_hw_enhanced_bus_voltage_get(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl,
                                                 float * const                             p_voltage_get); /* PRQA S 5209 EOF # Advisory D-4.6 */
static void rm_motor_hw_enhanced_set_uvw_duty(motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl,
                                              float                                     f_duty_u,
                                              float                                     f_duty_v,
                                              float                                     f_duty_w);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
#if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW == (1))
extern uint32_t gp_mcs0[];                                           /* PRQA S 1752, 3684 # DP_MSR_R-8.6_UC1, Advisory R-8.11 */
#endif

const motor_hw_enhanced_api_t g_motor_current_on_motor_hw_enhanced = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                 = RM_MOTOR_HW_ENHANCED_Open,               /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                = RM_MOTOR_HW_ENHANCED_Close,
    .reset                = RM_MOTOR_HW_ENHANCED_Reset,
    .run                  = RM_MOTOR_HW_ENHANCED_Run,
    .currentReferenceSet  = RM_MOTOR_HW_ENHANCED_CurrentReferenceSet,
    .speedPhaseSet        = RM_MOTOR_HW_ENHANCED_SpeedPhaseSet,
    .parameterGet         = RM_MOTOR_HW_ENHANCED_ParameterGet,
    .parameterSet         = RM_MOTOR_HW_ENHANCED_ParameterSet,
    .currentGet           = RM_MOTOR_HW_ENHANCED_CurrentGet,
    .phaseVoltageGet      = RM_MOTOR_HW_ENHANCED_PhaseVoltageGet,
    .flagCurrentOffsetGet = RM_MOTOR_HW_ENHANCED_FlagCurrentOffsetGet,
    .flagAngleOffsetGet   = RM_MOTOR_HW_ENHANCED_FlagAngleOffsetGet,
    .currentOffsetRestart = RM_MOTOR_HW_ENHANCED_CurrentOffsetRestart,
    .speedGet             = RM_MOTOR_HW_ENHANCED_SpeedGet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_HW_ENHANCED
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Motor HW Enhanced Module. Implements @ref motor_hw_enhanced_api_t::open.
 *
 * Example:
 * @snippet rm_motor_hw_enhanced_example.c RM_MOTOR_HW_ENHANCED_Open
 *
 * @retval FSP_SUCCESS              Motor hw_enhanced successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_Open (motor_hw_enhanced_ctrl_t * const      p_ctrl,                            /* PRQA S 1505 EOF # Advisory R-8.7 */
                                     motor_hw_enhanced_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_cfg->p_extend;
    emu3s_info_t st_temp_info;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

    /* Open ADCK Module */
    if (NULL != p_instance_ctrl->p_cfg->p_adc_instance)
    {
        err = p_instance_ctrl->p_cfg->p_adc_instance->p_api->open(p_instance_ctrl->p_cfg->p_adc_instance->p_ctrl,
                                                                  p_instance_ctrl->p_cfg->p_adc_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_cfg->p_adc_instance->p_api->scanCfg(p_instance_ctrl->p_cfg->p_adc_instance->p_ctrl,
                                                                         p_instance_ctrl->p_cfg->p_adc_instance
                                                                         ->p_scan_group_cfg);
        }
    }

    /* Open PIC Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_pic_instance)
        {
            err = p_instance_ctrl->p_cfg->p_pic_instance->p_api->open(p_instance_ctrl->p_cfg->p_pic_instance->p_ctrl,
                                                                      p_instance_ctrl->p_cfg->p_pic_instance->p_cfg);
        }
    }

    /* Open EMU3S Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
        {
            err = p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->open(p_instance_ctrl->p_cfg->p_emu3s_instance
                                                                        ->p_ctrl,
                                                                        p_instance_ctrl->p_cfg
                                                                        ->p_emu3s_instance->p_cfg);

            if (FSP_SUCCESS == err)
            {
                /* Get PI Gain from EMU3S module */
                err = p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->infoGet(p_instance_ctrl->p_cfg->p_emu3s_instance
                                                                               ->p_ctrl,
                                                                               &st_temp_info);
                p_instance_ctrl->st_pi_params = st_temp_info.p_pi_params;
            }
        }
    }

    /* Open motor angle */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_motor_angle_instance)
        {
            err = p_instance_ctrl->p_cfg->p_motor_angle_instance->p_api->open(
                p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl,
                p_instance_ctrl->p_cfg->p_motor_angle_instance->p_cfg);
        }
    }

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
    if ((FSP_SUCCESS == err) && (MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type) &&
        (NULL != p_instance_ctrl->p_cfg->p_motor_angle_instance))
    {
        motor_sense_encoder_instance_ctrl_t * const p_angle_instance_ctrl = /* PRQA S 3678 EOF # Advisory R-8.13 */
                                                                            (motor_sense_encoder_instance_ctrl_t *)
                                                                            p_instance_ctrl->p_cfg->
                                                                            p_motor_angle_instance->p_ctrl;

        if (NULL != p_angle_instance_ctrl)
        {
            /* Callbackset for ENCA Z pulse signal detection */
            if (NULL != p_angle_instance_ctrl->p_enca)
            {
                err = p_angle_instance_ctrl->p_enca->p_api->callbackSet(p_angle_instance_ctrl->p_enca->p_ctrl,
                                                                        rm_hw_enhanced_enca_z_signal_clear,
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

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_TSG3 == (1))
    if (FSP_SUCCESS == err)
    {
        if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_TSG3 == p_extended_cfg->u1_3_phase_type)
        {
            /* Open TSG3 Module */
            if (NULL != p_instance_ctrl->p_cfg->p_tsg3_instance)
            {
                err = p_instance_ctrl->p_cfg->p_tsg3_instance->p_api->open(
                    p_instance_ctrl->p_cfg->p_tsg3_instance->p_ctrl,
                    p_instance_ctrl->p_cfg->p_tsg3_instance->p_cfg);
            }
        }
    }
#endif

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
    if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_GTM == p_extended_cfg->u1_3_phase_type)
    {
        if (NULL != p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance)
        {
            /* Open GTM Module */
            uint8_t u2_gtm_idx = 0U;

            for (u2_gtm_idx = (uint8_t) MOTOR_HW_ENHANCED_GTM_SUBMODULE_GTM;
                 u2_gtm_idx < (uint8_t) MOTOR_HW_ENHANCED_GTM_SUBMODULE_NUMBER;
                 u2_gtm_idx++)
            {
                if ((NULL != p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]) && (FSP_SUCCESS == err))
                {
                    err = p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]->p_api
                          ->open(p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]->p_ctrl,
                                 p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]->p_cfg);
                }
            }
        }
    }

 #if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW == (1))

    /* Start TIM module */
    if ((FSP_SUCCESS == err) && (NULL != p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance))
    {
        err = p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_TIM]->p_api->start(
            p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_TIM]->p_ctrl);
    }

    /* Open MCS module */
    if (NULL != p_instance_ctrl->p_cfg->p_gtm_mcs_instance)
    {
        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_api->open(
                p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_ctrl,
                p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_cfg);
        }

        /* Load MCS program */
        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_api->programLoad(
                p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_ctrl,
                gp_mcs0,
                OFFSET_MCS0,
                SIZE_MCS0);
        }

        /* Enable 3 MCS channels */
        for (uint8_t mcs_channel = (uint8_t) GTM_MCS_CHANNEL_0;
             mcs_channel <= (uint8_t) GTM_MCS_CHANNEL_2;
             mcs_channel++)
        {
            if (FSP_SUCCESS == err)
            {
                err = p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_api
                      ->channelEnable(p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_ctrl,
                                      (gtm_mcs_channel_t) mcs_channel); /* PRQA S 4342 EOF # Advisory R-10.5 */
            }
        }
    }
 #endif
#endif

    if (FSP_SUCCESS == err)
    {
        /* Reset current offset measurement */
        (void) rm_motor_hw_enhanced_current_offset_restart(p_instance_ctrl);

        motor_hw_enhanced_reset(p_instance_ctrl);
        rm_motor_hw_enhanced_init_input(&(p_instance_ctrl->st_input));
        rm_motor_hw_enhanced_init_output(&(p_instance_ctrl->st_output));

        /* Set neutral duty cycle */
        rm_motor_hw_enhanced_set_uvw_duty(p_instance_ctrl,
                                          p_extended_cfg->f4_neutral_duty,
                                          p_extended_cfg->f4_neutral_duty,
                                          p_extended_cfg->f4_neutral_duty);

        /* Start ADCK Scan Group */
        if (NULL != p_instance_ctrl->p_cfg->p_adc_instance)
        {
            err = p_cfg->p_adc_instance->p_api->scanGroupStart(p_instance_ctrl->p_cfg->p_adc_instance->p_ctrl,
                                                               ADC_GROUP_MASK_4);
        }
    }

    /* Start EMU3S */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
        {
            err = p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->start(
                p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl);
        }
    }

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_TSG3 == (1))

    /* Start TSG3 Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_tsg3_instance)
        {
            err =
                p_instance_ctrl->p_cfg->p_tsg3_instance->p_api->start(p_instance_ctrl->p_cfg->p_tsg3_instance->p_ctrl);
        }
    }
#endif
#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance)
        {
            err =
                p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_U]->p_api
                ->
                start(
                    p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_U]->p_ctrl);
        }
    }
#endif

    /* Mark driver as open */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_HW_ENHANCED_OPEN;
    }

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Motor HW Enhanced Module. Implements @ref motor_hw_enhanced_api_t::close.
 *
 * Example:
 * @snippet rm_motor_hw_enhanced_example.c RM_MOTOR_HW_ENHANCED_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_Close (motor_hw_enhanced_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_TSG3 == (1))
    if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_TSG3 == p_extended_cfg->u1_3_phase_type)
    {
        /* Close TSG3 Module */
        if (NULL != p_instance_ctrl->p_cfg->p_tsg3_instance)
        {
            err =
                p_instance_ctrl->p_cfg->p_tsg3_instance->p_api->close(p_instance_ctrl->p_cfg->p_tsg3_instance->p_ctrl);
        }
    }
#endif

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
    if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_GTM == p_extended_cfg->u1_3_phase_type)
    {
        if (NULL != p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance)
        {
            /* Close GTM Module */
            uint8_t u2_gtm_idx = 0U;

            for (u2_gtm_idx = (uint8_t) MOTOR_HW_ENHANCED_GTM_SUBMODULE_GTM;
                 u2_gtm_idx < (uint8_t) MOTOR_HW_ENHANCED_GTM_SUBMODULE_NUMBER;
                 u2_gtm_idx++)
            {
                if ((NULL != p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]) && (FSP_SUCCESS == err))
                {
                    err = p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]->p_api
                          ->close(p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[u2_gtm_idx]->p_ctrl);
                }
            }
        }
    }

 #if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW == (1))

    /* Close MCS module */
    if ((FSP_SUCCESS == err) && (NULL != p_instance_ctrl->p_cfg->p_gtm_mcs_instance))
    {
        err = p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_api->close(
            p_instance_ctrl->p_cfg->p_gtm_mcs_instance->p_ctrl);
    }
 #endif
#endif

    /* Close PIC Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_pic_instance)
        {
            err = p_instance_ctrl->p_cfg->p_pic_instance->p_api->close(p_instance_ctrl->p_cfg->p_pic_instance->p_ctrl);
        }
    }

    /* Close EMU3S Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
        {
            err = p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->close(
                p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl);
        }
    }

    /* Close ADCK Module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_adc_instance)
        {
            err = p_instance_ctrl->p_cfg->p_adc_instance->p_api->close(p_instance_ctrl->p_cfg->p_adc_instance->p_ctrl);
        }
    }

    /* Close motor angle */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_motor_angle_instance)
        {
            err = p_instance_ctrl->p_cfg->p_motor_angle_instance->p_api->close(
                p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl);
        }
    }

    if (FSP_SUCCESS == err)
    {
        /* Reset instance data */
        motor_hw_enhanced_reset(p_instance_ctrl);
        rm_motor_hw_enhanced_init_input(&(p_instance_ctrl->st_input));
        rm_motor_hw_enhanced_init_output(&(p_instance_ctrl->st_output));

        /* Mark driver as close */
        p_instance_ctrl->open = MOTOR_HW_ENHANCED_CLOSE;
    }

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_Close */

/*******************************************************************************************************************//**
 * @brief Reset variables of Motor HW Enhanced Module. Implements @ref motor_hw_enhanced_api_t::reset.
 *
 * Example:
 * @snippet rm_motor_hw_enhanced_example.c RM_MOTOR_HW_ENHANCED_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_Reset (motor_hw_enhanced_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

    /* Set neutral duty cycle */
    rm_motor_hw_enhanced_set_uvw_duty(p_instance_ctrl,
                                      p_extended_cfg->f4_neutral_duty,
                                      p_extended_cfg->f4_neutral_duty,
                                      p_extended_cfg->f4_neutral_duty);

    if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
    {
        err = p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->pwmSwDataTransfer(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
        if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_GTM == p_extended_cfg->u1_3_phase_type)
        {
            rm_motor_hw_enhanced_gtm_set_uvw_duty(p_instance_ctrl);
        }
#endif

        /* Reset current offset measurement */
        (void) rm_motor_hw_enhanced_current_offset_restart(p_instance_ctrl);

        /* After neutralize current, inactivate module hw enhanced */
        p_instance_ctrl->u1_active = MOTOR_HW_ENHANCED_FLG_CLR;

        /* Reset motor angle */
        if (NULL != p_instance_ctrl->p_cfg->p_motor_angle_instance)
        {
            err = p_instance_ctrl->p_cfg->p_motor_angle_instance->p_api->reset(p_instance_ctrl->p_cfg
                                                                               ->p_motor_angle_instance->p_ctrl);
        }
    }

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
    if ((FSP_SUCCESS == err) && (MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type) &&
        (NULL != p_instance_ctrl->p_cfg->p_motor_angle_instance))
    {
        motor_sense_encoder_instance_ctrl_t * const p_angle_instance_ctrl =
            (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;

        /* Callback set for ENCA */
        if (NULL != p_angle_instance_ctrl)
        {
            if (NULL != p_angle_instance_ctrl->p_enca)
            {
                err = p_angle_instance_ctrl->p_enca->p_api->callbackSet(p_angle_instance_ctrl->p_enca->p_ctrl,
                                                                        rm_hw_enhanced_enca_z_signal_clear,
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
        /* Reset hw enhanced data struct */
        motor_hw_enhanced_reset(p_instance_ctrl);
        rm_motor_hw_enhanced_init_input(&(p_instance_ctrl->st_input));
        rm_motor_hw_enhanced_init_output(&(p_instance_ctrl->st_output));
    }

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_Reset */

/*******************************************************************************************************************//**
 * @brief Run(Start) the HW Enhanced Control. Implements @ref motor_hw_enhanced_api_t::run
 *
 * Example:
 * @snippet rm_motor_hw_enhanced_example.c RM_MOTOR_HW_ENHANCED_Run
 *
 * @retval FSP_SUCCESS              Successfully run.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_Run (motor_hw_enhanced_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_HW_ENHANCED_FLG_SET;

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_Run */

/*******************************************************************************************************************//**
 * @brief Set HW Enhanced Reference Data. Implements @ref motor_hw_enhanced_api_t::currentReferenceSet
 *
 * Example:
 * @snippet rm_motor_hw_enhanced_example.c RM_MOTOR_HW_ENHANCED_CurrentReferenceSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_CurrentReferenceSet (motor_hw_enhanced_ctrl_t * const p_ctrl,
                                                    float const                      id_reference,
                                                    float const                      iq_reference)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_id_ref = id_reference;
    p_instance_ctrl->f_iq_ref = iq_reference;

    /* Send Id_ref/Iq_ref to EMU3S */
    if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
    {
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->piCurrentRefSet(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            p_instance_ctrl->f_id_ref,
            p_instance_ctrl->f_iq_ref);
    }

    return err;
}                                                                                          /* End of function RM_MOTOR_HW_ENHANCED_CurrentReferenceSet */

/*******************************************************************************************************************//**
 * @brief Get d/q-axis and Get Iu/Iw/Iu HW Enhanced. Implements @ref motor_hw_enhanced_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_CurrentGet (motor_hw_enhanced_ctrl_t * const        p_ctrl, /* PRQA S 3673 EOF # Advisory R-8.13 */
                                           motor_hw_enhanced_current_get_t * const p_st_current)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;
    emu3s_current_get_t temp_emu3s_crnt_get;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_st_current, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Get iu, iv, iw, id, iq current value from EMU3S module */
    if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
    {
        err = p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->inputCurrentGet(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            &temp_emu3s_crnt_get);

        p_st_current->f_iu_ad = temp_emu3s_crnt_get.f_iu_ad;
        p_st_current->f_iv_ad = temp_emu3s_crnt_get.f_iv_ad;
        p_st_current->f_iw_ad = temp_emu3s_crnt_get.f_iw_ad;
        p_st_current->f_id_ad = temp_emu3s_crnt_get.f_id_ad;
        p_st_current->f_iq_ad = temp_emu3s_crnt_get.f_iq_ad;
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_CurrentGet */

/*******************************************************************************************************************//**
 * @brief Restart the current offset detection. Implements @ref motor_hw_enhanced_api_t::currentOffsetRestart
 *
 * @retval FSP_SUCCESS              Successfully restarted.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_CurrentOffsetRestart (motor_hw_enhanced_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    err = rm_motor_hw_enhanced_current_offset_restart(p_instance_ctrl);

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_CurrentOffsetRestart */

/*******************************************************************************************************************//**
 * @brief Get Output Parameters. Implements @ref motor_hw_enhanced_api_t::parameterGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_ParameterGet (motor_hw_enhanced_ctrl_t * const   p_ctrl,
                                             motor_hw_enhanced_output_t * const p_st_output)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_st_output, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif
    motor_angle_instance_t const * p_angle = p_instance_ctrl->p_cfg->p_motor_angle_instance;

    emu3s_instance_t const * p_emu3s = p_instance_ctrl->p_cfg->p_emu3s_instance;
    emu3s_info_t             emu3s_temp_info;
    emu3s_current_get_t      p_temp_current;

    if ((NULL != p_emu3s) && (NULL != p_angle))
    {
        p_emu3s->p_api->infoGet(p_emu3s->p_ctrl, &emu3s_temp_info);

        p_emu3s->p_api->inputCurrentGet(p_emu3s->p_ctrl, &p_temp_current);

        p_st_output->f_iu = p_temp_current.f_iu_ad;
        p_st_output->f_iv = p_temp_current.f_iv_ad;
        p_st_output->f_iw = p_temp_current.f_iw_ad;
        p_st_output->f_id = p_temp_current.f_id_ad;
        p_st_output->f_iq = p_temp_current.f_iq_ad;

        p_st_output->f_vbus = p_instance_ctrl->f_vdc_ad;

        /* Get from angle module before by angleSpeedGet, estimatedComponentGet */
        p_st_output->f_speed_rad = p_instance_ctrl->f_speed_rad;
        p_st_output->f_speed_rpm = p_instance_ctrl->f_speed_rad / (float) p_extended_cfg->p_motor_parameter->u2_mtr_pp *
                                   MOTOR_HW_ENHANCED_60_TWOPI;
        p_st_output->f_rotor_angle  = p_instance_ctrl->f_rotor_angle;
        p_st_output->f_position_rad = p_instance_ctrl->f_position_rad;

        p_st_output->f_phase_err_rad = p_instance_ctrl->f_phase_err;

        /* This flag set by RM_MOTOR_HW_ENHANCED_FlagCurrentOffsetGet */
        p_st_output->u1_flag_get_iref = p_instance_ctrl->u1_flag_crnt_offset;

        if (MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type)
        {
            p_st_output->e_adjust_status      = p_instance_ctrl->e_adjust_status;
            p_st_output->u1_adjust_count_full = p_instance_ctrl->u1_adjust_count_full;
            p_st_output->u2_mech_offset       = p_instance_ctrl->u2_mech_offset;
        }
        else if (MOTOR_HW_ENHANCED_CONTROL_TYPE_SENSORLESS == p_extended_cfg->u1_control_type)
        {
            p_st_output->f_ed = p_instance_ctrl->f_ed;
            p_st_output->f_eq = p_instance_ctrl->f_eq;
        }
        else if (MOTOR_HW_ENHANCED_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
        {
            p_st_output->e_adjust_status      = p_instance_ctrl->e_adjust_status;
            p_st_output->u1_adjust_count_full = p_instance_ctrl->u1_adjust_count_full;
            p_st_output->u2_mech_offset       = p_instance_ctrl->u2_mech_offset;
        }
        else
        {
            /* Do nothing */
        }
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_ParameterGet */

/*******************************************************************************************************************//**
 * @brief Set (Input) Parameter Data. Implements @ref motor_hw_enhanced_api_t::parameterSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input argument error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_ParameterSet (motor_hw_enhanced_ctrl_t * const        p_ctrl,
                                             motor_hw_enhanced_input_t const * const p_st_input)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_st_input, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->st_input = *p_st_input;

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_ParameterSet */

/*******************************************************************************************************************//**
 * @brief Gets the set phase voltage. Implements @ref motor_hw_enhanced_api_t::phaseVoltageGet
 *
 * @retval FSP_SUCCESS              Successful data calculation.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_PhaseVoltageGet (motor_hw_enhanced_ctrl_t * const        p_ctrl,
                                                motor_hw_enhanced_voltage_get_t * const p_voltage)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_voltage, FSP_ERR_INVALID_ARGUMENT);
#endif
    emu3s_info_t emu3s_temp_info;

    if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
    {
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->infoGet(p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
                                                                 &emu3s_temp_info);
        p_voltage->u_voltage    = emu3s_temp_info.u_voltage;
        p_voltage->v_voltage    = emu3s_temp_info.v_voltage;
        p_voltage->w_voltage    = emu3s_temp_info.w_voltage;
        p_voltage->vd_reference = emu3s_temp_info.vd_reference;
        p_voltage->vq_reference = emu3s_temp_info.vq_reference;
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_PhaseVoltageGet */

/*******************************************************************************************************************//**
 * @brief Set Speed & rotor phase Data. Implements @ref motor_hw_enhanced_api_t::speedPhaseSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_SpeedPhaseSet (motor_hw_enhanced_ctrl_t * const p_ctrl,
                                              float const                      speed,
                                              float const                      phase)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_speed_rad   = speed;
    p_instance_ctrl->f_rotor_angle = phase;

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_SpeedPhaseSet */

/*******************************************************************************************************************//**
 * @brief Get Output Parameters. Implements @ref motor_hw_enhanced_api_t::speedGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_SpeedGet (motor_hw_enhanced_ctrl_t * const p_ctrl, float * const p_speed_rpm)
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;
    fsp_err_t err = FSP_SUCCESS;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_speed_rpm, FSP_ERR_INVALID_ARGUMENT);
#endif
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif
    *p_speed_rpm = p_instance_ctrl->f_speed_rad / (float) p_extended_cfg->p_motor_parameter->u2_mtr_pp *
                   MOTOR_HW_ENHANCED_60_TWOPI;

    return err;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_SpeedGet */

/*******************************************************************************************************************//**
 * @brief Get the flag of finish current offset detection. Implements @ref motor_hw_enhanced_api_t::flagCurrentOffsetGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_FlagCurrentOffsetGet (motor_hw_enhanced_ctrl_t * const p_ctrl,
                                                     uint8_t * const                  p_flag_offset)
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_flag_offset, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif
    uint16_t            u2_temp_current_offset_count = 0U;
    uint16_t            u2_skip_sample_count         = 0U;
    emu3s_current_get_t temp_current;
    int16_t             s2_offset_iu = 0;
    int16_t             s2_offset_iv = 0;
    int16_t             s2_offset_iw = 0;

    /* Measure current A/D offset */
    if (MOTOR_HW_ENHANCED_FLG_CLR == p_instance_ctrl->u1_flag_offset_calc)
    {
        /* Reset Kp_d0, Kp_q0 */
        p_instance_ctrl->st_pi_params->d_axis_kp0 = 0.0F;
        p_instance_ctrl->st_pi_params->q_axis_kp0 = 0.0F;
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->piUpdateGainAndLimits(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            p_instance_ctrl->st_pi_params);

        /* Output neutral PWM */
        rm_motor_hw_enhanced_set_uvw_duty(p_instance_ctrl,
                                          p_extended_cfg->f4_neutral_duty,
                                          p_extended_cfg->f4_neutral_duty,
                                          p_extended_cfg->f4_neutral_duty);
        u2_skip_sample_count         = p_extended_cfg->u2_skip_sample_count;
        u2_temp_current_offset_count = p_extended_cfg->u2_current_offset_calc_count + u2_skip_sample_count;

        /* Get current of Input IP from EMU3S */
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->inputCurrentGet(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            &temp_current);

        if (p_instance_ctrl->u2_offset_calc_times < u2_skip_sample_count)
        {
            /* Skip initial samples */
            p_instance_ctrl->u2_offset_calc_times++;
        }
        else if (p_instance_ctrl->u2_offset_calc_times < u2_temp_current_offset_count)
        {
            /* Accumulate samples */
            p_instance_ctrl->f_sum_iu_ad += temp_current.f_iu_ad * MOTOR_HW_ENHANCED_MULT_1000;
            p_instance_ctrl->f_sum_iv_ad += temp_current.f_iv_ad * MOTOR_HW_ENHANCED_MULT_1000;
            p_instance_ctrl->f_sum_iw_ad += temp_current.f_iw_ad * MOTOR_HW_ENHANCED_MULT_1000;

            p_instance_ctrl->u2_offset_calc_times++;
        }
        else
        {
            /* Calculate offset */
            u2_temp_current_offset_count = p_extended_cfg->u2_current_offset_calc_count;
            p_instance_ctrl->f_offset_iu =
                p_instance_ctrl->f_sum_iu_ad / (float) u2_temp_current_offset_count;
            p_instance_ctrl->f_offset_iv =
                p_instance_ctrl->f_sum_iv_ad / (float) u2_temp_current_offset_count;
            p_instance_ctrl->f_offset_iw =
                p_instance_ctrl->f_sum_iw_ad / (float) u2_temp_current_offset_count;

            p_instance_ctrl->u1_flag_offset_calc = MOTOR_HW_ENHANCED_FLG_SET;

            s2_offset_iu = (int16_t) p_instance_ctrl->f_offset_iu;
            s2_offset_iv = (int16_t) p_instance_ctrl->f_offset_iv;
            s2_offset_iw = (int16_t) p_instance_ctrl->f_offset_iw;

            /* Set current offset to emu3s */
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->inputCurrentOffsetSet(
                p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
                s2_offset_iu,
                s2_offset_iv,
                s2_offset_iw);
        }
    }

    *p_flag_offset = p_instance_ctrl->u1_flag_offset_calc;

    return FSP_SUCCESS;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_FlagCurrentOffsetGet */

/*******************************************************************************************************************//**
 * @brief Get the flag of finish angle offset detection. Implements @ref motor_hw_enhanced_api_t::flagAngleOffsetGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_HW_ENHANCED_FlagAngleOffsetGet (motor_hw_enhanced_ctrl_t * const p_ctrl,
                                                   uint8_t * const                  p_flag_offset)
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl;

#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_HW_ENHANCED_ERROR_RETURN(MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_HW_ENHANCED_ERROR_RETURN(NULL != p_flag_offset, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_HW_ENHANCED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif
    if (MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type)
    {
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
        rm_motor_hw_enhanced_angle_ofs_get_encoder(p_instance_ctrl);
#endif
    }
    else if (MOTOR_HW_ENHANCED_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
        rm_motor_hw_enhanced_angle_ofs_get_resolver(p_instance_ctrl);
#endif
    }
    else
    {
        /* Do nothing */
    }

    *p_flag_offset = p_instance_ctrl->u1_flag_angle_offset_calc;

    return FSP_SUCCESS;
}                                      /* End of function RM_MOTOR_HW_ENHANCED_FlagAngleOffsetGet */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_HW_ENHANCED)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_resolver_cyclic
 * Description   : Wrapper Cyclic Process of Resolver Control by HW Enhanced Control
 * Arguments     : p_ctrl - The pointer to hw_enhanced control
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_hw_enhanced_resolver_cyclic (motor_hw_enhanced_instance_t const * p_ctrl) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl  = (motor_hw_enhanced_instance_ctrl_t *) p_ctrl->p_ctrl;
    motor_angle_instance_t const            * p_angle_instance = p_instance_ctrl->p_cfg->p_motor_angle_instance;

    p_angle_instance->p_api->cyclicProcess(p_angle_instance->p_ctrl);
}                                                                 /* End of function rm_motor_hw_enhanced_resolver_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_cyclic
 * Description   : Cyclic Process of HW Enhanced Control (Performed at ADC Finish Interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_hw_enhanced_cyclic (emu3s_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_hw_enhanced_instance_t const * p_instance =
        (motor_hw_enhanced_instance_t const *) p_args->p_context;
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl =
        (motor_hw_enhanced_instance_ctrl_t *) p_instance->p_ctrl;
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_hw_enhanced_callback_args_t temp_args_t;
    motor_hw_enhanced_current_get_t   temp_hw_enhanced_crnt_get;
    emu3s_event_t interrupt_event     = p_args->interrupt_event; /* PRQA S 0759 EOF # Advisory R-19.2 */
    uint8_t       u2_error_check_flag = 0U;

    /* Get A/D converted data with measured offset (Phase current & main line voltage) */
    if (interrupt_event.bits.ad_trough_complete == (unsigned int) INT_GENERATED)
    {
        p_instance->p_api->currentGet(p_instance_ctrl, &temp_hw_enhanced_crnt_get);
        rm_motor_hw_enhanced_bus_voltage_get(p_instance_ctrl, &(p_instance_ctrl->f_vdc_ad));

        p_instance_ctrl->f_iu_ad = temp_hw_enhanced_crnt_get.f_iu_ad;
        p_instance_ctrl->f_iv_ad = temp_hw_enhanced_crnt_get.f_iv_ad;
        p_instance_ctrl->f_iw_ad = temp_hw_enhanced_crnt_get.f_iw_ad;
        p_instance_ctrl->f_id_ad = temp_hw_enhanced_crnt_get.f_id_ad;
        p_instance_ctrl->f_iq_ad = temp_hw_enhanced_crnt_get.f_iq_ad;

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1))
        motor_hw_enhanced_voltage_get_t temp_hw_enhanced_voltage_get;
        p_instance->p_api->phaseVoltageGet(p_instance->p_ctrl, &temp_hw_enhanced_voltage_get);
        p_instance_ctrl->f_vd_ref = temp_hw_enhanced_voltage_get.vd_reference;
        p_instance_ctrl->f_vq_ref = temp_hw_enhanced_voltage_get.vq_reference;
#endif

        if (MOTOR_HW_ENHANCED_OPEN == p_instance_ctrl->open)
        {
            /* Error check timing for Sensorless sensor type */
            if ((MOTOR_HW_ENHANCED_CONTROL_TYPE_SENSORLESS == p_extended_cfg->u1_control_type) &&
                (MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_crnt_offset))
            {
                u2_error_check_flag = 1U;
            }

            /* Error check timing for Encoder and Resolver sensor type */
            if ((MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type) ||
                (MOTOR_HW_ENHANCED_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type))
            {
                if ((MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_crnt_offset) &&
                    (MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_pos_offset))
                {
                    u2_error_check_flag = 1U;
                }
            }

            if (1U == u2_error_check_flag)
            {
                /* Error check */
                if (NULL != p_instance->p_cfg->p_callback)
                {
                    temp_args_t.event     = MOTOR_HW_ENHANCED_EVENT_FORWARD;
                    temp_args_t.p_context = p_instance->p_cfg->p_context;
                    (p_instance->p_cfg->p_callback)(&temp_args_t);
                }
            }

            /* Current Control Timing */
            rm_motor_hw_enhanced_current_control(p_instance);

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))
 #if (MOTOR_HW_ENHANCED_CFG_CMP_LOAD_MODE_HW == (0))
            if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_GTM == p_extended_cfg->u1_3_phase_type)
            {
                /* Update duty cycle count output for GTM channels */
                rm_motor_hw_enhanced_gtm_set_uvw_duty(p_instance_ctrl);
            }
 #endif
#endif

            if (NULL != p_instance->p_cfg->p_callback)
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_instance->p_cfg->p_callback)
                {
                    temp_args_t.event     = MOTOR_HW_ENHANCED_EVENT_BACKWARD;
                    temp_args_t.p_context = p_instance->p_cfg->p_context;
                    (p_instance->p_cfg->p_callback)(&temp_args_t);
                }
            }
        }
    }
}                                      /* End of function rm_motor_hw_enhanced_cyclic */

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_copy_hw_enhanced_encoder_angle
 * Description   : Angle/Speed Process in Cyclic Process of HW Enhanced Control for encoder sensor
 * Arguments     : p_ctrl - The pointer to hw_enhanced control module control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_copy_hw_enhanced_encoder_angle (motor_hw_enhanced_output_t * const p_st_output,
                                                     motor_sense_encoder_input_t      * p_st_input)
{
    p_st_input->e_adjust_status      = (motor_sense_encoder_angle_adjust_t) p_st_output->e_adjust_status; /* PRQA S 4322 EOF # Advisory R-10.5 */
    p_st_input->u1_adjust_count_full = p_st_output->u1_adjust_count_full;
    p_st_input->u2_enc_mech_offset   = p_st_output->u2_mech_offset;
}                                                                                                         /* End of function rm_motor_copy_hw_enhanced_encoder_angle */

#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_copy_hw_enhanced_resolver_angle
 * Description   : Angle/Speed Process in Cyclic Process of HW Enhanced Control for resolver sensor
 * Arguments     : p_ctrl - The pointer to hw_enhanced control module control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_copy_hw_enhanced_resolver_angle (motor_hw_enhanced_output_t * const p_st_output,
                                                      motor_sense_resolver_input_t     * p_st_input)
{
    p_st_input->e_adjust_status         = (motor_sense_resolver_angle_adjust_t) p_st_output->e_adjust_status;
    p_st_input->u1_adjust_count_full    = p_st_output->u1_adjust_count_full;
    p_st_input->u2_resolver_mech_offset = p_st_output->u2_mech_offset;
}                                      /* End of function rm_motor_copy_hw_enhanced_resolver_angle */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_angle_cyclic
 * Description   : Angle/Speed Process in Cyclic Process of HW Enhanced Control
 * Arguments     : p_instance - The pointer to the motor hardware enhanced module instance structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_angle_cyclic (motor_hw_enhanced_instance_t const * p_instance)
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl =
        (motor_hw_enhanced_instance_ctrl_t *) p_instance->p_ctrl;
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_angle_instance_t const * p_angle = p_instance_ctrl->p_cfg->p_motor_angle_instance;
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1) || MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
    emu3s_instance_t const * p_emu3s_instance =
        (emu3s_instance_t const *) p_instance_ctrl->p_cfg->p_emu3s_instance;
#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1))
    if (MOTOR_HW_ENHANCED_CONTROL_TYPE_SENSORLESS == p_extended_cfg->u1_control_type)
    {
        motor_estimate_instance_ctrl_t * const p_estimate_angle_ctrl =
            (motor_estimate_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;

        motor_angle_current_t           temp_current;
        motor_angle_voltage_reference_t temp_vol_ref;

        temp_current.id = p_instance_ctrl->f_id_ad;
        temp_current.iq = p_instance_ctrl->f_iq_ad;
        temp_vol_ref.vd = p_instance_ctrl->f_vd_ref;
        temp_vol_ref.vq = p_instance_ctrl->f_vq_ref;

        p_angle->p_api->flagPiCtrlSet(p_angle->p_ctrl, p_instance_ctrl->st_input.u1_flag_pi);
        p_angle->p_api->speedSet(p_angle->p_ctrl,
                                 p_instance_ctrl->st_input.f_ref_speed_rad_ctrl,
                                 p_instance_ctrl->st_input.f_damp_comp_speed);
        p_angle->p_api->currentSet(p_angle->p_ctrl, &temp_current, &temp_vol_ref);
        p_angle->p_api->angleSpeedGet(p_angle->p_ctrl,
                                      &(p_instance_ctrl->f_rotor_angle),
                                      &(p_instance_ctrl->f_speed_rad),
                                      &(p_instance_ctrl->f_phase_err));
        p_angle->p_api->estimatedComponentGet(p_angle->p_ctrl, &(p_instance_ctrl->f_ed), &(p_instance_ctrl->f_eq));

        /* Set angle from estimate into EMU3S */
        p_emu3s_instance->p_api->inputSwAngleSet(p_emu3s_instance->p_ctrl,
                                                 MOTOR_HW_ENHANCED_RAD_TO_DEGREE(p_instance_ctrl->f_rotor_angle)); /* PRQA S 3469 # Advisory D-4.9 */

        if ((MOTOR_HW_ENHANCED_FLG_SET == p_estimate_angle_ctrl->u1_flg_pi_ctrl) &&
            (MOTOR_HW_ENHANCED_FLG_CLR == p_estimate_angle_ctrl->u1_flg_pll_start))
        {
            /* Close loop sensorless active - speed value is valid to use for decoupling */
            p_emu3s_instance->p_api->pwmDecplModeSet(p_emu3s_instance->p_ctrl, EMU3S_DECOUPLING_CONTROL_ENABLE);

            p_emu3s_instance->p_api->pwmSwAngularSpeedSet(p_emu3s_instance->p_ctrl, p_instance_ctrl->f_speed_rad);
        }
        else
        {
            p_emu3s_instance->p_api->pwmDecplModeSet(p_emu3s_instance->p_ctrl, EMU3S_DECOUPLING_CONTROL_DISABLE);
        }
    }
#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
    if (MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type)
    {
        motor_sense_encoder_instance_ctrl_t * const p_encoder_angle_ctrl =
            (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;

        /* Read ENCA status */
        enca_status_t           st_enca_status;
        enca_instance_t const * p_enca = p_encoder_angle_ctrl->p_enca;
        if (NULL != p_enca)
        {
            p_enca->p_api->statusGet(p_enca->p_ctrl, &st_enca_status);
        }

        float f4_encd_ratio = p_extended_cfg->st_encd_params.f_encd_ratio;

        /* If the angle calibration process just finish but close-loop not started yet */
        if ((MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_pos_offset) &&
            (MOTOR_HW_ENHANCED_PHASE_ANGLE_OFFSET_MEASUREMENT == p_instance_ctrl->u1_motor_state))
        {
            /* Transfer the calculated offset for encoder */
            p_instance->p_api->parameterGet(p_instance_ctrl, &(p_instance_ctrl->st_output));
            rm_motor_copy_hw_enhanced_encoder_angle(&(p_instance_ctrl->st_output), &(p_encoder_angle_ctrl->st_input));

            /* Notify angle module of completion of open-loop */
            p_angle->p_api->cyclicProcess(p_angle->p_ctrl);
        }
        else
        {
            /* Update mechanical angle counter into EMU3S from ENCA part */
            if (f4_encd_ratio > 1.0F)
            {
                /* Scale ENCA CNT to fit 12 bit counter in Angle Generation IP */
                float f4_scaled_angle = (float) st_enca_status.counter / f4_encd_ratio;
                p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->angGenRslvSWAngleSet(
                    p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
                    (uint16_t) f4_scaled_angle);
            }
            else
            {
                /* Scale to full counter via lower EMU3S layer */
                p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->angGenRslvSWAngleSet(
                    p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
                    st_enca_status.counter);
            }

            /* For close-loop process */
            /* Position & speed calculation */
            p_angle->p_api->internalCalculate(p_angle->p_ctrl);

            /* Speed & angle detection */
            p_angle->p_api->angleSpeedGet(p_angle->p_ctrl, &(p_instance_ctrl->f_rotor_angle),
                                          &(p_instance_ctrl->f_speed_rad), &(p_instance_ctrl->f_position_rad));

            /* Inject Angle Velocity Software Input */
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->pwmSwAngularSpeedSet(
                p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
                p_instance_ctrl->f_speed_rad);
        }
    }
#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
    if (MOTOR_HW_ENHANCED_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type)
    {
        motor_sense_resolver_instance_ctrl_t * const p_resolver_angle_ctrl =
            (motor_sense_resolver_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;
        uint16_t u2_mtr_pp         = p_extended_cfg->p_motor_parameter->u2_mtr_pp;
        float    f4_temp_speed_get = 0.0F;
        emu3s_angle_gen_data_get_t angle_val;
        int16_t s2_delta_angle_cnt = 0;
        float   f4_delta_angle_rad = 0.0F;

        /* If the angle calibration process just finish but close-loop not started yet */
        if ((MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_pos_offset) &&
            (MOTOR_HW_ENHANCED_PHASE_ANGLE_OFFSET_MEASUREMENT == p_instance_ctrl->u1_motor_state))
        {
            /* Transfer the calculated offset for resolver */
            p_instance->p_api->parameterGet(p_instance_ctrl, &(p_instance_ctrl->st_output));
            rm_motor_copy_hw_enhanced_resolver_angle(&(p_instance_ctrl->st_output), &(p_resolver_angle_ctrl->st_input));

            /* Notify angle module of completion of open-loop */
            p_angle->p_api->cyclicProcess(p_angle->p_ctrl);
        }
        else if (MOTOR_HW_ENHANCED_PHASE_CLOSE_LOOP == p_instance_ctrl->u1_motor_state)
        {
            /* Position & speed calculation */
            /* Assign previous angle */
            p_instance_ctrl->f_rotor_mech_pre_angle = p_instance_ctrl->f_rotor_mech_angle;
            p_instance_ctrl->f_rotor_angle_pre_cnt  = p_instance_ctrl->f_rotor_angle_cnt;

            /* Get mechanical angular speed and electrical angle from EMU3S module */
            p_emu3s_instance->p_api->pwmAngularSpeedGet(p_emu3s_instance->p_ctrl, &f4_temp_speed_get);
            p_instance_ctrl->f_speed_rad = (float) u2_mtr_pp * f4_temp_speed_get;

            p_emu3s_instance->p_api->angleGenDataGet(p_emu3s_instance->p_ctrl, &angle_val);
            p_instance_ctrl->f_rotor_angle = angle_val.elec_angle_rad;

            /* Accumulate angle for multiple turn */
            p_instance_ctrl->f_rotor_angle_cnt = (float) angle_val.mech_angle_cnt;
            s2_delta_angle_cnt                 = (int16_t) p_instance_ctrl->f_rotor_angle_cnt -
                                                 (int16_t) p_instance_ctrl->f_rotor_angle_pre_cnt;

            if (s2_delta_angle_cnt > (int16_t) (MOTOR_HW_ENHANCED_12_BIT / 2.0F))
            {
                s2_delta_angle_cnt -= (int16_t) MOTOR_HW_ENHANCED_12_BIT;
            }
            else if (s2_delta_angle_cnt < (int16_t) (-(MOTOR_HW_ENHANCED_12_BIT / 2.0F)))
            {
                s2_delta_angle_cnt += (int16_t) MOTOR_HW_ENHANCED_12_BIT;
            }
            else
            {
                /* Do nothing */
            }

            f4_delta_angle_rad = (float) s2_delta_angle_cnt * MOTOR_HW_ENHANCED_12BIT_CNT_TO_RAD;

            /* Lower boundary to avoid noise feedback ~ 0.5 angle resolution */
            if (fabs(f4_delta_angle_rad) < MOTOR_HW_ENHANCED_ANGLE_RAD_RESOLUTION)
            {
                f4_delta_angle_rad = 0.0F;
            }

            /* Accumulated angle for position control with multiple turn */
            p_instance_ctrl->f_position_rad += f4_delta_angle_rad;
        }
        else
        {
            /* Do nothing */
        }
    }
#endif
}                                      /* End of function rm_motor_hw_enhanced_angle_cyclic */

/***********************************************************************************************************************
 * Function Name : motor_hw_enhanced_reset
 * Description   : Reset FOC HW Enhanced control module
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void motor_hw_enhanced_reset (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl)
{
    p_instance_ctrl->u1_active              = MOTOR_HW_ENHANCED_FLG_CLR;
    p_instance_ctrl->f_id_ref               = 0.0F;
    p_instance_ctrl->f_iq_ref               = 0.0F;
    p_instance_ctrl->f_iu_ad                = 0.0F;
    p_instance_ctrl->f_iv_ad                = 0.0F;
    p_instance_ctrl->f_iw_ad                = 0.0F;
    p_instance_ctrl->f_id_ad                = 0.0F;
    p_instance_ctrl->f_iq_ad                = 0.0F;
    p_instance_ctrl->f_vd_ref               = 0.0F;
    p_instance_ctrl->f_vq_ref               = 0.0F;
    p_instance_ctrl->f_vdc_ad               = 0.0F;
    p_instance_ctrl->f_speed_rad            = 0.0F;
    p_instance_ctrl->f_rotor_mech_angle     = 0.0F;
    p_instance_ctrl->f_rotor_mech_pre_angle = 0.0F;
    p_instance_ctrl->f_rotor_angle_cnt      = 0.0F;
    p_instance_ctrl->f_rotor_angle_pre_cnt  = 0.0F;
    p_instance_ctrl->f_rotor_angle          = 0.0F;

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))
    p_instance_ctrl->u1_flag_z_position = MOTOR_HW_ENHANCED_FLG_CLR;
#endif
    p_instance_ctrl->u2_mech_offset = 0U;

    p_instance_ctrl->u1_flag_crnt_offset = MOTOR_HW_ENHANCED_FLG_CLR;
    p_instance_ctrl->u1_flag_pos_offset  = MOTOR_HW_ENHANCED_FLG_CLR;

    p_instance_ctrl->u1_motor_state            = MOTOR_HW_ENHANCED_PHASE_AD_OFFSET_MEASUREMENT;
    p_instance_ctrl->e_adjust_status           = MOTOR_HW_ENHANCED_ANGLE_ADJUST_90_DEGREE;
    p_instance_ctrl->u2_angle_offset_times     = 0U;
    p_instance_ctrl->f_position_rad            = 0.0F;
    p_instance_ctrl->u2_offset_calc_times      = 0U;
    p_instance_ctrl->f_offset_iu               = 0.0F;
    p_instance_ctrl->f_offset_iv               = 0.0F;
    p_instance_ctrl->f_offset_iw               = 0.0F;
    p_instance_ctrl->f_sum_iu_ad               = 0.0F;
    p_instance_ctrl->f_sum_iv_ad               = 0.0F;
    p_instance_ctrl->f_sum_iw_ad               = 0.0F;
    p_instance_ctrl->f_elec_angle              = 0.0F;
    p_instance_ctrl->u1_flag_angle_offset_calc = 0U;
    p_instance_ctrl->u1_adjust_count_full      = 0U;
}                                      /* End of function motor_hw_enhanced_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_init_input
 * Description   : Initialize HW Enhanced control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Hw Enhanced Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_init_input (motor_hw_enhanced_input_t * p_input)
{
    p_input->f_id_ref = 0.0F;
    p_input->f_iq_ref = 0.0F;

    p_input->f_ref_speed_rad_ctrl = 0.0F;
    p_input->f_damp_comp_speed    = 0.0F;

    p_input->u1_flag_pi = MOTOR_HW_ENHANCED_FLG_CLR;
}                                      /* End of function rm_motor_hw_enhanced_init_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_init_output
 * Description   : Initialize HW Enhanced control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Hw Enhanced Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_init_output (motor_hw_enhanced_output_t * p_output)
{
    p_output->f_iu   = 0.0F;
    p_output->f_iv   = 0.0F;
    p_output->f_iw   = 0.0F;
    p_output->f_id   = 0.0F;
    p_output->f_iq   = 0.0F;
    p_output->f_vbus = 0.0F;

    p_output->f_speed_rad    = 0.0F;
    p_output->f_speed_rpm    = 0.0F;
    p_output->f_rotor_angle  = 0.0F;
    p_output->f_position_rad = 0.0F;

    p_output->f_ed            = 0.0F;
    p_output->f_eq            = 0.0F;
    p_output->f_phase_err_rad = 0.0F;

    p_output->u1_flag_get_iref     = 0U;
    p_output->e_adjust_status      = MOTOR_HW_ENHANCED_ANGLE_ADJUST_90_DEGREE;
    p_output->u1_adjust_count_full = 0U;
    p_output->u2_mech_offset       = 0U;
}                                      /* End of function rm_motor_hw_enhanced_init_output */

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_set_uvw_duty
 * Description   : PWM duty setting
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 *                 f_duty_u - The duty cycle of Phase-U (0.0 - 1.0)
 *                 f_duty_v - The duty cycle of Phase-V (0.0 - 1.0)
 *                 f_duty_w - The duty cycle of Phase-W (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_set_uvw_duty (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl,
                                               float                                     f_duty_u,
                                               float                                     f_duty_v,
                                               float                                     f_duty_w)
{
    if (NULL != p_instance_ctrl->p_cfg->p_emu3s_instance)
    {
        /* Change PWM_IP output to TSG3 to Output carrier/PWM comparison value input by software */
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->pwmOutputModeSet(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            EMU3S_COMPARISION_VALUE_BY_SOFTWARE_INPUT);

        /* Set neutral duty */
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->pwmSwDutyCycleSet(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            f_duty_u,
            f_duty_v,
            f_duty_w);

        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->pwmSwDataTransfer(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl);

        /* Change current reference to 0 */
        p_instance_ctrl->p_cfg->p_emu3s_instance->p_api->piCurrentRefSet(
            p_instance_ctrl->p_cfg->p_emu3s_instance->p_ctrl,
            0.0F,
            0.0F);
    }
}                                      /* End of function rm_motor_hw_enhanced_set_uvw_duty */

#if (MOTOR_HW_ENHANCED_CFG_TIMER_TYPE_GTM == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_gtm_set_uvw_duty
 * Description   : Transfer PWM compare value from EMU3S into GTM channels
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 *
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_gtm_set_uvw_duty (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl)
{
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    emu3s_instance_t const     * p_emu3s_instance     = p_instance_ctrl->p_cfg->p_emu3s_instance;
    emu3s_extended_cfg_t const * p_emu3s_extended_cfg =
        (emu3s_extended_cfg_t const *) p_emu3s_instance->p_cfg->p_extend;

    timer_instance_t const * p_gtm_atom_instance =
        p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_U];

    emu3s_info_t st_temp_info;
    uint32_t     duty_count_u = 0;
    uint32_t     duty_count_v = 0;
    uint32_t     duty_count_w = 0;

    if (MOTOR_HW_ENHANCED_3_PHASE_TYPE_GTM == p_extended_cfg->u1_3_phase_type)
    {
        if ((NULL != p_gtm_atom_instance) && (NULL != p_emu3s_instance))
        {
            p_emu3s_instance->p_api->infoGet(p_emu3s_instance->p_ctrl, &st_temp_info);

            if (EMU3S_COMPARISION_VALUE_BY_SOFTWARE_INPUT == st_temp_info.compare_output_mode)
            {
                /* Read compare values by software input */
                duty_count_u = st_temp_info.u_duty_count_sw;
                duty_count_v = st_temp_info.v_duty_count_sw;
                duty_count_w = st_temp_info.w_duty_count_sw;
            }
            else
            {
                /* Read compare values by PWM IP result */
                duty_count_u = st_temp_info.u_duty_count_hw;
                duty_count_v = st_temp_info.v_duty_count_hw;
                duty_count_w = st_temp_info.w_duty_count_hw;
            }

            /* Covert to duty raw counts for GTM ATOM */
            duty_count_u = ((duty_count_u * p_gtm_atom_instance->p_cfg->period_counts) /
                            p_emu3s_extended_cfg->carrier_cycle_count);
            duty_count_v = ((duty_count_v * p_gtm_atom_instance->p_cfg->period_counts) /
                            p_emu3s_extended_cfg->carrier_cycle_count);
            duty_count_w = ((duty_count_w * p_gtm_atom_instance->p_cfg->period_counts) /
                            p_emu3s_extended_cfg->carrier_cycle_count);

            /* Update duty cycle */
            p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_U]->p_api
            ->dutyCycleSet(p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[
                               MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_U]
                           ->p_ctrl,
                           (uint32_t) duty_count_u,
                           0U);

            p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_V]->p_api
            ->dutyCycleSet(p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[
                               MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_V]
                           ->p_ctrl,
                           (uint32_t) duty_count_v,
                           0U);

            p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_W]->p_api
            ->dutyCycleSet(p_instance_ctrl->p_cfg->pp_gtm_three_phase_instance[
                               MOTOR_HW_ENHANCED_GTM_SUBMODULE_ATOM_PHASE_W]
                           ->p_ctrl,
                           (uint32_t) duty_count_w,
                           0U);
        }
    }
}                                      /* End of function rm_motor_hw_enhanced_gtm_set_uvw_duty */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_bus_voltage_get
 * Description   : Get Vdc
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 *               : p_vdc_get - The pointer to store value of Vdc
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_bus_voltage_get (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl,
                                                  float * const                             p_voltage_get)
{
    uint16_t u2_addata = 0U;
    motor_hw_enhanced_cfg_t const          * p_cfg        = p_instance_ctrl->p_cfg;
    motor_hw_enhanced_extended_cfg_t const * p_extend_cfg = (motor_hw_enhanced_extended_cfg_t const *) p_cfg->p_extend;
    adc_instance_t const * p_adc_instance                 = p_cfg->p_adc_instance;

    /* Get Vdc value from ADC channel */
    if (NULL != p_adc_instance)
    {
        p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->vdc_ad_ch, &u2_addata);

        /* Vdc conversion */
        *p_voltage_get = (float) u2_addata * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                         p_extend_cfg->f_ad_voltage_conversion;
    }
}                                      /* End of function rm_motor_hw_enhanced_bus_voltage_get */

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))

/***********************************************************************************************************************
 * Function Name : rm_hw_en_enca_z_signal_clear
 * Description   : callback function when ENCA reach the Z pulse
 * Arguments     : p_args - The pointer to arguments of ENCA interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_hw_enhanced_enca_z_signal_clear (enca_callback_args_t * p_args)
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl =
        (motor_hw_enhanced_instance_ctrl_t *) (void *) p_args->p_context;
    emu3s_instance_t const * p_emu3s_instance = p_instance_ctrl->p_cfg->p_emu3s_instance;
    motor_sense_encoder_instance_ctrl_t * const p_angle_instance_ctrl =
        (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;
    if ((ENCA_EVENT_CLEAR == p_args->event) &&
        (MOTOR_HW_ENHANCED_PHASE_ANGLE_OFFSET_MEASUREMENT == p_instance_ctrl->u1_motor_state))
    {
        /* User's code when Z phase in ENCA detected */
        /* Z position detected - Raise flag */
        p_instance_ctrl->u2_angle_offset_times = 0U;
        p_instance_ctrl->u1_flag_z_position    = MOTOR_HW_ENHANCED_FLG_SET;

        /* Reset virtual angle injected to EMU3S */
        p_instance_ctrl->f_elec_angle = 0.0F;
        p_emu3s_instance->p_api->inputSwAngleSet(p_emu3s_instance->p_ctrl, p_instance_ctrl->f_elec_angle);
        p_emu3s_instance->p_api->pwmSwElecAngleSet(p_emu3s_instance->p_ctrl, 0U);
        p_emu3s_instance->p_api->piSwVdVqSet(p_emu3s_instance->p_ctrl, 0.0F, 0.0F);

        /* Disable Z position detect isr */
        R_BSP_IrqDisable((IRQn_Type) p_angle_instance_ctrl->p_enca->p_cfg->iec_irq);
    }
}                                      /* End of function rm_hw_enhanced_enca_z_signal_clear */

#endif

/***********************************************************************************************************************//**
 * Function Name : rm_motor_hw_enhanced_current_offset_restart
 * Description   : Reset current offset values
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 * @retval FSP_SUCCESS              Motor hw_enhanced successfully reset current offset value.
 **********************************************************************************************************************/
fsp_err_t rm_motor_hw_enhanced_current_offset_restart (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t                err              = FSP_SUCCESS;
    emu3s_instance_t const * p_emu3s_instance = p_instance_ctrl->p_cfg->p_emu3s_instance;

    p_instance_ctrl->u1_flag_offset_calc  = MOTOR_HW_ENHANCED_FLG_CLR;
    p_instance_ctrl->u2_offset_calc_times = 0U;
    p_instance_ctrl->f_sum_iu_ad          = 0.0F;
    p_instance_ctrl->f_sum_iv_ad          = 0.0F;
    p_instance_ctrl->f_sum_iw_ad          = 0.0F;

    /* Reset old offset value */
    if (NULL != p_emu3s_instance)
    {
        err = p_emu3s_instance->p_api->inputCurrentOffsetSet(p_emu3s_instance->p_ctrl, 0, 0, 0);
        if (FSP_SUCCESS == err)
        {
            /* Reset I Gain value for ADC Offset measure */
            err = p_emu3s_instance->p_api->inputCurrentConvGainSet(p_emu3s_instance->p_ctrl, 1.0F);
        }
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function rm_motor_hw_enhanced_current_offset_restart */

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_angle_ofs_get_encoder
 * Description   : Get the flag of finish angle offset detection for using Encoder sensor
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_angle_ofs_get_encoder (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl)
{
    uint32_t u2_temp_angle_offset_count = 0U;
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    emu3s_instance_t const * p_emu3s_instance                = p_instance_ctrl->p_cfg->p_emu3s_instance;
    motor_sense_encoder_instance_ctrl_t * const p_angle_ctrl =
        (motor_sense_encoder_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_angle_instance->p_ctrl;
    enca_instance_t const * p_enca = p_angle_ctrl->p_enca;
    enca_status_t           temp_enca_status;
    uint16_t                u2_elec_angle_offset = 0U;
    float    f4_elec_angle_offset                = 0.0F;
    float    f4_encd_ratio   = p_extended_cfg->st_encd_params.f_encd_ratio;
    uint16_t u2_mtr_pp       = p_extended_cfg->p_motor_parameter->u2_mtr_pp;
    uint16_t u2_encd_cpr     = p_extended_cfg->st_encd_params.u2_encd_cpr;
    uint16_t u2_encd_max_cnt = p_extended_cfg->st_encd_params.u2_encd_max_cnt;

    float current_gain = 0.0F;

    u2_temp_angle_offset_count = p_extended_cfg->u2_angle_offset_calc_count;

    /* Angle alignment */
    if (MOTOR_HW_ENHANCED_FLG_CLR == p_instance_ctrl->u1_flag_angle_offset_calc)
    {
        if (MOTOR_HW_ENHANCED_FLG_CLR == p_instance_ctrl->u1_flag_z_position)
        {
            /* Detect the Z pulse of ENCODER
             * Vd_ref = const, Vq_ref = 0, EMU3nRESTHSFT = Theta_e = 2*pi*t
             * Kp, Ki = Kd0 = 0;
             * EMU3nPICTR_b.FSUMIQ = .FSUMID = 0 ->  Uses the EMU3nSUMID register value
             * EMU3nSUMID = Vd_ref; EMU3nSUMIQ = Vq_ref;
             *
             *//* Set Vd_ref = const, Vq_ref = 0 */
            p_emu3s_instance->p_api->piSwVdVqSet(p_emu3s_instance->p_ctrl, p_extended_cfg->f4_ol_vd_ref, 0.0F);

            /* Virtual angle create */
            p_instance_ctrl->f_elec_angle = p_extended_cfg->f4_ol_angle_up_step * MOTOR_HW_ENHANCED_PI *
                                            (float) p_instance_ctrl->u2_angle_offset_times;

            /* Align in range of 2pi */
            if (MOTOR_HW_ENHANCED_TWOPI < p_instance_ctrl->f_elec_angle)
            {
                p_instance_ctrl->u2_angle_offset_times = 0U;
                p_instance_ctrl->f_elec_angle          = 0.0F;
            }

            /* Output virtual electrical angle to EMU3S */
            p_emu3s_instance->p_api->inputSwAngleSet(p_emu3s_instance->p_ctrl,
                                                     MOTOR_HW_ENHANCED_RAD_TO_DEGREE(p_instance_ctrl->f_elec_angle)); /* PRQA S 3469 # Advisory D-4.9 */
            p_instance_ctrl->u2_angle_offset_times++;
        }
        else
        {
            /* Vd_ref = const, Vq_ref = 0, EMU3nRESTHSFT = Theta_e = 0
             * Kp, Ki = Kd0 = 0;
             * EMU3nPICTR_b.FSUMIQ = .FSUMID = 0 ->  Uses the EMU3nSUMID register value
             * EMU3nSUMID = Vd_ref; EMU3nSUMIQ = Vq_ref;
             *
             *//* Raise flag *//* Output virtual electrical angle to EMU3S */
            p_emu3s_instance->p_api->inputSwAngleSet(p_emu3s_instance->p_ctrl, 0.0F);

            /* Vd_ref -> Ramp up and Vq_ref = 0 */
            p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_up_step *
                                        (float) p_instance_ctrl->u2_angle_offset_times;

            if (p_extended_cfg->f4_ol_vd_ref_max < p_instance_ctrl->f_vd_ref)
            {
                p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_ref_max;
            }

            /* Set Vd_ref, Vq_ref = 0 to EMU3S */
            p_emu3s_instance->p_api->piSwVdVqSet(p_emu3s_instance->p_ctrl, p_instance_ctrl->f_vd_ref, 0.0F);

            if (u2_temp_angle_offset_count <= p_instance_ctrl->u2_angle_offset_times)
            {
                /* Zero position detected */
                p_instance_ctrl->u1_adjust_count_full = 1U;

                /* Current position is zero position of PMSM */
                p_enca->p_api->statusGet(p_enca->p_ctrl, &temp_enca_status);

                p_instance_ctrl->u2_mech_offset = u2_encd_cpr - temp_enca_status.counter;

                /* Insert offset into EMU3nEARD register */
                if (f4_encd_ratio < 1.0F)
                {
                    f4_elec_angle_offset = ((float) u2_encd_max_cnt * (float) u2_mtr_pp *
                                            ((float) u2_encd_cpr - (float) temp_enca_status.counter)) /
                                           (float) u2_encd_cpr;
                }
                else
                {
                    f4_elec_angle_offset =
                        ((float) u2_mtr_pp * ((float) u2_encd_cpr - (float) temp_enca_status.counter)) /
                        f4_encd_ratio;
                }

                u2_elec_angle_offset = (uint16_t) f4_elec_angle_offset;

                p_emu3s_instance->p_api->inputElecAngleOffsetSet(p_emu3s_instance->p_ctrl, u2_elec_angle_offset);

                /* Set I_Gain for Input IP */
                if (HW_ENHANCED_UVW_CURRENT_GAIN_AUTO == p_extended_cfg->u1_current_uvw_coef_type)
                {
                    /* I_gain = V_ref / [(adc_range-1) *r_shunt *csa_gain] */
                    float f4_adc_range_max  = p_extended_cfg->f_ad_resolution - 1.0F;
                    float f4_shunt_resistor = p_extended_cfg->p_motor_parameter->f4_mtr_shunt;
                    float f4_csa_gain       = (float) p_extended_cfg->p_motor_parameter->u1_csa_gain;

                    current_gain = (p_extended_cfg->f_ad_vref * EMU3S_MULT_1000) /
                                   (f4_adc_range_max * f4_shunt_resistor * f4_csa_gain);
                }
                else
                {
                    current_gain = p_extended_cfg->current_conversion_gain;
                }

                p_emu3s_instance->p_api->inputCurrentConvGainSet(p_emu3s_instance->p_ctrl, current_gain);

                /* Load ENCA CNT into Mechanical Angle Software input register before change */
                if (f4_encd_ratio > 1.0F)
                {
                    /* Scale ENCA CNT to fit 12 bit counter in Angle Generation IP */
                    float f4_scaled_angle = (float) temp_enca_status.counter / f4_encd_ratio;

                    p_emu3s_instance->p_api->angGenRslvSWAngleSet(p_emu3s_instance->p_ctrl, (uint16_t) f4_scaled_angle);
                }
                else
                {
                    /* Scale to full counter via lower EMU3S layer */
                    p_emu3s_instance->p_api->angGenRslvSWAngleSet(p_emu3s_instance->p_ctrl, temp_enca_status.counter);
                }

                /* Decoupling control */
                p_emu3s_instance->p_api->pwmDecplModeSet(p_emu3s_instance->p_ctrl, EMU3S_DECOUPLING_CONTROL_ENABLE);

                /* Insert Kpd0, Kpq0 for PI control IP */
                p_instance_ctrl->st_pi_params->d_axis_kp0 = 1.0F;
                p_instance_ctrl->st_pi_params->q_axis_kp0 = 1.0F;
                p_emu3s_instance->p_api->piUpdateGainAndLimits(p_emu3s_instance->p_ctrl, p_instance_ctrl->st_pi_params);

                /* Switching PI integral value to PI IP */
                p_emu3s_instance->p_api->piVdVqModeSet(p_emu3s_instance->p_ctrl,
                                                       EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP,
                                                       EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP);

                /* Change angle for Input IP and PWM IP into Angle Generation IP input */
                /* Electrical angle input selection for Input IP -  Uses the electrical angle input buffer (EMU3nTHTEIBUF)*/
                p_emu3s_instance->p_api->inputAngleDataSelect(p_emu3s_instance->p_ctrl,
                                                              EMU3S_ELECTRICAL_ANGLE_DATA_ANGLE_GEN_IP);

                /* Change angle for Input IP and PWM IP to use EMU3nTHTESFT  */
                p_emu3s_instance->p_api->pwmElecAngleSelect(p_emu3s_instance->p_ctrl,
                                                            EMU3S_PWM_IP_ELEC_ANGLE_FROM_INPUT_IP);

                /* Calibration process for angle offset is done */
                p_instance_ctrl->u1_flag_angle_offset_calc = MOTOR_HW_ENHANCED_FLG_SET;

                p_instance_ctrl->e_adjust_status = MOTOR_HW_ENHANCED_ANGLE_ADJUST_FINISH;
            }
            else
            {
                p_instance_ctrl->u2_angle_offset_times++;
            }
        }
    }
}                                      /* End of function rm_motor_hw_enhanced_angle_ofs_get_encoder */

#endif
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_angle_ofs_get_resolver
 * Description   : Get the flag of finish angle offset detection for using resolver sensor
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance control structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_angle_ofs_get_resolver (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl)
{
    emu3s_angle_gen_data_get_t p_angle_get;
    uint32_t u2_temp_angle_offset_count = 0U;
    uint16_t u2_input_angle_cnt_raw     = 0U;
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    emu3s_instance_t const * p_emu3s_instance = p_instance_ctrl->p_cfg->p_emu3s_instance;

    float current_gain = 0.0F;
    u2_temp_angle_offset_count = p_extended_cfg->u2_angle_offset_calc_count;

    if (NULL != p_emu3s_instance)
    {
        /* Angle alignment */
        if (MOTOR_HW_ENHANCED_FLG_CLR == p_instance_ctrl->u1_flag_angle_offset_calc)
        {
            /* Vd_ref -> Ramp up and Vq_ref = 0 */
            p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_up_step *
                                        (float) p_instance_ctrl->u2_angle_offset_times;

            if (p_extended_cfg->f4_ol_vd_ref_max < p_instance_ctrl->f_vd_ref)
            {
                p_instance_ctrl->f_vd_ref = p_extended_cfg->f4_ol_vd_ref_max;
            }

            /* Set Vd_ref, Vq_ref = 0 to EMU3S */
            p_emu3s_instance->p_api->piSwVdVqSet(p_emu3s_instance->p_ctrl, p_instance_ctrl->f_vd_ref, 0.0F);

            /* Output virtual electrical angle to EMU3S */
            p_emu3s_instance->p_api->inputSwAngleSet(p_emu3s_instance->p_ctrl, 0.0F);

            if (u2_temp_angle_offset_count <= p_instance_ctrl->u2_angle_offset_times)
            {
                /* Zero position detected */
                p_instance_ctrl->u1_adjust_count_full = 1U;

                /* Current position is zero position of PMSM */
                p_emu3s_instance->p_api->angleGenDataGet(p_emu3s_instance->p_ctrl, &p_angle_get);

                uint16_t u2_ad_resolution = (uint16_t) p_extended_cfg->f_ad_resolution;
                u2_input_angle_cnt_raw = u2_ad_resolution - p_angle_get.input_angle_cnt_raw;

                /* Set resolver angle offset value */
                p_emu3s_instance->p_api->angGenRslvAngleOffsetSet(p_emu3s_instance->p_ctrl,
                                                                  (int16_t) u2_input_angle_cnt_raw);
                p_instance_ctrl->u2_mech_offset = u2_input_angle_cnt_raw;

                /* Set I_Gain for Input IP */
                if (HW_ENHANCED_UVW_CURRENT_GAIN_AUTO == p_extended_cfg->u1_current_uvw_coef_type)
                {
                    /* I_gain = V_adc_ref / [(adc_range-1) * R_shunt * csa_gain] */
                    float f4_adc_range_max  = p_extended_cfg->f_ad_resolution - 1.0F;
                    float f4_shunt_resistor = p_extended_cfg->p_motor_parameter->f4_mtr_shunt;
                    float f4_csa_gain       = (float) p_extended_cfg->p_motor_parameter->u1_csa_gain;

                    current_gain = (p_extended_cfg->f_ad_vref * EMU3S_MULT_1000) /
                                   (f4_adc_range_max * f4_shunt_resistor * f4_csa_gain);
                }
                else
                {
                    current_gain = p_extended_cfg->current_conversion_gain;
                }

                p_emu3s_instance->p_api->inputCurrentConvGainSet(p_emu3s_instance->p_ctrl, current_gain);

                /* Decoupling control */
                p_emu3s_instance->p_api->pwmDecplModeSet(p_emu3s_instance->p_ctrl, EMU3S_DECOUPLING_CONTROL_ENABLE);

                /* Insert Kpd0, Kpq0 for PI control IP */
                p_instance_ctrl->st_pi_params->d_axis_kp0 = 1.0F;
                p_instance_ctrl->st_pi_params->q_axis_kp0 = 1.0F;
                p_emu3s_instance->p_api->piUpdateGainAndLimits(p_emu3s_instance->p_ctrl, p_instance_ctrl->st_pi_params);

                /* Switching PI integral value to PI IP */
                p_emu3s_instance->p_api->piVdVqModeSet(p_emu3s_instance->p_ctrl,
                                                       EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP,
                                                       EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP);

                /* Change angle for Input IP and PWM IP into Angle Generation IP input */
                /* Electrical angle input selection for Input IP -  Uses the electrical angle input buffer (EMU3nTHTEIBUF)*/
                p_emu3s_instance->p_api->inputAngleDataSelect(p_emu3s_instance->p_ctrl,
                                                              EMU3S_ELECTRICAL_ANGLE_DATA_ANGLE_GEN_IP);

                /* Change angle for Input IP and PWM IP to use EMU3nTHTESFT  */
                p_emu3s_instance->p_api->pwmElecAngleSelect(p_emu3s_instance->p_ctrl,
                                                            EMU3S_PWM_IP_ELEC_ANGLE_FROM_INPUT_IP);

                /* Calibration process for angle offset is done */
                p_instance_ctrl->u1_flag_angle_offset_calc = MOTOR_HW_ENHANCED_FLG_SET;

                p_instance_ctrl->e_adjust_status = MOTOR_HW_ENHANCED_ANGLE_ADJUST_FINISH;
            }
            else
            {
                p_instance_ctrl->u2_angle_offset_times++;
            }
        }
    }
}                                      /* End of function rm_motor_hw_enhanced_angle_ofs_get_resolver */

#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_sensorless_switch_openloop
 * Description   : Change configuration for openloop state of hw_enhanced Control
 * Arguments     : p_instance_ctrl - The pointer to the motor hardware enhanced module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_sensorless_switch_openloop (motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl)
{
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    emu3s_instance_t const * p_emu3s_instance = p_instance_ctrl->p_cfg->p_emu3s_instance;

    float current_gain = 0.0F;

    /* Move to d-axis current ramping open-loop state */
    p_instance_ctrl->u1_motor_state = MOTOR_HW_ENHANCED_PHASE_CLOSE_LOOP;

    if (NULL != p_emu3s_instance)
    {
        /* Set I_Gain for Input IP */
        if (HW_ENHANCED_UVW_CURRENT_GAIN_AUTO == p_extended_cfg->u1_current_uvw_coef_type)
        {
            /* I_gain = V_adc_ref / [(adc_range-1) * R_shunt * csa_gain] */
            float f4_adc_range_max  = p_extended_cfg->f_ad_resolution - 1.0F;
            float f4_shunt_resistor = p_extended_cfg->p_motor_parameter->f4_mtr_shunt;
            float f4_csa_gain       = (float) p_extended_cfg->p_motor_parameter->u1_csa_gain;

            current_gain = (p_extended_cfg->f_ad_vref * EMU3S_MULT_1000) /
                           (f4_adc_range_max * f4_shunt_resistor * f4_csa_gain);
        }
        else
        {
            current_gain = p_extended_cfg->current_conversion_gain;
        }

        p_emu3s_instance->p_api->inputCurrentConvGainSet(p_emu3s_instance->p_ctrl, current_gain);

        /* Insert Kpd0, Kpq0 for PI control IP */
        p_instance_ctrl->st_pi_params->d_axis_kp0 = 1.0F;
        p_instance_ctrl->st_pi_params->q_axis_kp0 = 1.0F;
        p_emu3s_instance->p_api->piUpdateGainAndLimits(p_emu3s_instance->p_ctrl, p_instance_ctrl->st_pi_params);

        /* Switching PI integral value to PI IP */
        p_emu3s_instance->p_api->piVdVqModeSet(p_emu3s_instance->p_ctrl,
                                               EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP,
                                               EMU3S_INTEGRAL_VALUE_FROM_PI_CONTROL_IP);

        p_emu3s_instance->p_api->angleGenDataSelect(p_emu3s_instance->p_ctrl, EMU3S_ANGLE_INFO_SELECT_SOFTWARE_INPUT);

        /* Change angle for Input IP and PWM IP into Electrical Angle Input IP */
        /* Electrical angle input selection for Input IP -  Uses the electrical angle input buffer (EMU3nTHTEIBUF)*/
        p_emu3s_instance->p_api->inputAngleDataSelect(p_emu3s_instance->p_ctrl,
                                                      EMU3S_ELECTRICAL_ANGLE_DATA_SOFTWARE_INPUT);

        /* Change angle for PWM IP to use Electrical angle by Input IP */
        p_emu3s_instance->p_api->pwmElecAngleSelect(p_emu3s_instance->p_ctrl, EMU3S_PWM_IP_ELEC_ANGLE_FROM_INPUT_IP);

        /* Selects the output to the TSG3 */
        p_emu3s_instance->p_api->pwmOutputModeSet(p_emu3s_instance->p_ctrl, EMU3S_COMPARISION_VALUE_BY_PWM_IP);
    }
}                                      /* End of function rm_motor_hw_enhanced_sensorless_switch_openloop */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_hw_enhanced_current_control
 * Description   : Current control for hw_enhanced cyclic
 * Arguments     : p_instance - The pointer to the motor hardware enhanced module instance structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_hw_enhanced_current_control (motor_hw_enhanced_instance_t const * p_instance)
{
    motor_hw_enhanced_instance_ctrl_t * const p_instance_ctrl =
        (motor_hw_enhanced_instance_ctrl_t *) p_instance->p_ctrl;
    motor_hw_enhanced_extended_cfg_t const * p_extended_cfg =
        (motor_hw_enhanced_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_hw_enhanced_callback_args_t temp_args_t;

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1) || MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
    emu3s_instance_t const * p_emu3s_instance =
        (emu3s_instance_t const *) p_instance_ctrl->p_cfg->p_emu3s_instance;
#endif

    if (MOTOR_HW_ENHANCED_PHASE_AD_OFFSET_MEASUREMENT == p_instance_ctrl->u1_motor_state)
    {
        /* Active Current Control */
        if (MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_active)
        {
            /* Measure current offset values */
            p_instance->p_api->flagCurrentOffsetGet(p_instance_ctrl, &(p_instance_ctrl->u1_flag_crnt_offset));

            /* After current offset was measured */
            if (MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_crnt_offset)
            {
#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_SENSORLESS == (1))
                if (MOTOR_HW_ENHANCED_CONTROL_TYPE_SENSORLESS == p_extended_cfg->u1_control_type)
                {
                    rm_motor_hw_enhanced_sensorless_switch_openloop(p_instance_ctrl);
                }
#endif

#if (MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_ENCODER == (1) || MOTOR_HW_ENHANCED_CFG_SENSOR_TYPE_RESOLVER == (1))
                if ((MOTOR_HW_ENHANCED_CONTROL_TYPE_ENCODER == p_extended_cfg->u1_control_type) ||
                    (MOTOR_HW_ENHANCED_CONTROL_TYPE_RESOLVER == p_extended_cfg->u1_control_type))
                {
                    /* Move to calibrate angle offset step */
                    p_instance_ctrl->u1_motor_state = MOTOR_HW_ENHANCED_PHASE_ANGLE_OFFSET_MEASUREMENT;

                    /* Change Vd_ref and Vq_ref to select from SW input value */
                    p_emu3s_instance->p_api->piVdVqModeSet(p_emu3s_instance->p_ctrl,
                                                           EMU3S_INTEGRAL_VALUE_FROM_SOFTWARE_INPUT,
                                                           EMU3S_INTEGRAL_VALUE_FROM_SOFTWARE_INPUT);

                    p_emu3s_instance->p_api->inputAngleDataSelect(p_emu3s_instance->p_ctrl,
                                                                  EMU3S_ELECTRICAL_ANGLE_DATA_SOFTWARE_INPUT);

                    p_emu3s_instance->p_api->pwmElecAngleSelect(p_emu3s_instance->p_ctrl,
                                                                EMU3S_PWM_IP_ELEC_ANGLE_FROM_INPUT_IP);

                    /* Selects the output to the TSG3 */
                    p_emu3s_instance->p_api->pwmOutputModeSet(p_emu3s_instance->p_ctrl,
                                                              EMU3S_COMPARISION_VALUE_BY_PWM_IP);
                }
#endif
            }
        }
    }
    else if (MOTOR_HW_ENHANCED_PHASE_ANGLE_OFFSET_MEASUREMENT == p_instance_ctrl->u1_motor_state)
    {
        if (MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_active)
        {
            /* Measure angle offset values */
            p_instance->p_api->flagAngleOffsetGet(p_instance_ctrl, &(p_instance_ctrl->u1_flag_pos_offset));

            /* After angle offset was measured */
            /* Angle alignment */
            if (MOTOR_HW_ENHANCED_FLG_SET == p_instance_ctrl->u1_flag_pos_offset)
            {
                /* Notify module of the open-loop finish */
                rm_motor_hw_enhanced_angle_cyclic(p_instance);

                /* Angle offset for rotor position detection is done */
                p_instance_ctrl->u1_motor_state = MOTOR_HW_ENHANCED_PHASE_CLOSE_LOOP;
            }
        }
    }
    else if (MOTOR_HW_ENHANCED_PHASE_CLOSE_LOOP == p_instance_ctrl->u1_motor_state)
    {
        /* Get id_ref, iq_ref from speed control loop to inject to current loop */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_HW_ENHANCED_EVENT_DATA_SET;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }

        /* Angle & speed sense process */
        rm_motor_hw_enhanced_angle_cyclic(p_instance);

        p_instance->p_api->currentReferenceSet(p_instance_ctrl,
                                               p_instance_ctrl->st_input.f_id_ref,
                                               p_instance_ctrl->st_input.f_iq_ref);
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_hw_enhanced_current_control */
