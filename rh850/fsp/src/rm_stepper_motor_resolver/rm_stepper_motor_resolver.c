/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>

#include "rm_stepper_motor_resolver.h" /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "SMRS" in ASCII, used to determine if unit is open. */
#define STEPPER_MOTOR_RESOLVER_OPEN                                  (0x534D5253U)

#define STEPPER_MOTOR_RESOLVER_FLAG_CLEAR                            (0U)
#define STEPPER_MOTOR_RESOLVER_FLAG_SET                              (1U)

/* For State machine */
#define STEPPER_MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE               (3U)
#define STEPPER_MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT               (4U)

/* State machine error flags */
#define STEPPER_MOTOR_RESOLVER_STATEMACHINE_ERROR_NONE               ((uint16_t) 0x00U) /* None error flag */
#define STEPPER_MOTOR_RESOLVER_STATEMACHINE_ERROR_ACTIONEXCEPTION    ((uint16_t) 0x04U) /* The action function returns failure */

#ifndef STEPPER_MOTOR_RESOLVER_ERROR_RETURN

 #define  STEPPER_MOTOR_RESOLVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Action functions return the FSP error of the dependent module(s); FSP_SUCCESS when all succeeded */
typedef fsp_err_t stepper_motor_resolver_action_return_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* Speed control <=> Current control interface functions */
void        rm_stepper_motor_resolver_current_callback(stepper_motor_current_callback_args_t * p_args);
static void rm_stepper_motor_resolver_copy_speed_current(stepper_motor_speed_output_t  * p_output,
                                                         stepper_motor_current_input_t * p_input);
static void rm_stepper_motor_resolver_copy_current_speed(stepper_motor_current_output_t * p_output,
                                                         stepper_motor_speed_input_t    * p_input);

static void rm_stepper_motor_resolver_init_current_input(stepper_motor_current_input_t * p_input);
static void rm_stepper_motor_resolver_init_current_output(stepper_motor_current_output_t * p_output);

void        rm_stepper_motor_resolver_speed_callback(stepper_motor_speed_callback_args_t * p_args);
static void rm_stepper_motor_resolver_state_manager(stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl);

static uint16_t rm_stepper_motor_resolver_error_check(stepper_motor_resolver_instance_ctrl_t * const p_ctrl, /* PRQA S 1710 EOF # Advisory D-4.5 */
                                                      float                                          f_ia,   /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                      float                                          f_ib,
                                                      float                                          f_vdc,
                                                      float                                          f_speed);
static void rm_stepper_motor_resolver_init_speed_input(stepper_motor_speed_input_t * p_input);
static void rm_stepper_motor_resolver_init_speed_output(stepper_motor_speed_output_t * p_output);

/* Action functions */
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_active(
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl);
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_inactive(
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl);
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_reset(
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl);
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_error(
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl);
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_nowork(
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl);

static const stepper_motor_resolver_ctrl_t rm_stepper_motor_resolver_state_transition_table[ /* PRQA S 3218 EOF # Advisory R-8.9 */
    STEPPER_MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT][
    STEPPER_MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE
] =
{
/* State              0:STEPPER_MOTOR_RESOLVER_CTRL_STOP, 1:STEPPER_MOTOR_RESOLVER_CTRL_RUN, 2:STEPPER_MOTOR_RESOLVER_CTRL_ERROR */
/* Event */
/* 0:EVENT_STOP     */ {STEPPER_MOTOR_RESOLVER_CTRL_STOP,  STEPPER_MOTOR_RESOLVER_CTRL_STOP,
                        STEPPER_MOTOR_RESOLVER_CTRL_ERROR},

/* 1:EVENT_RUN      */ {STEPPER_MOTOR_RESOLVER_CTRL_RUN,   STEPPER_MOTOR_RESOLVER_CTRL_RUN,
                        STEPPER_MOTOR_RESOLVER_CTRL_ERROR},

/* 2:EVENT_ERROR    */ {STEPPER_MOTOR_RESOLVER_CTRL_ERROR, STEPPER_MOTOR_RESOLVER_CTRL_ERROR,
                        STEPPER_MOTOR_RESOLVER_CTRL_ERROR},

/* 3:EVENT_RESET    */ {STEPPER_MOTOR_RESOLVER_CTRL_STOP,  STEPPER_MOTOR_RESOLVER_CTRL_ERROR,
                        STEPPER_MOTOR_RESOLVER_CTRL_STOP},
};

typedef stepper_motor_resolver_action_return_t (* stepper_motor_resolver_action_t)(
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl);

static const stepper_motor_resolver_action_t stepper_motor_resolver_action_table[
    STEPPER_MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT][
    STEPPER_MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE] =
{
/* State                        0:STOP,                    1:RUN,                    2:ERROR */
/* Event */
/* 0:EVENT_STOP     */ {rm_stepper_motor_resolver_inactive, rm_stepper_motor_resolver_inactive, /* PRQA S 3635 EOF # Advisory R-17.12 */
                        rm_stepper_motor_resolver_nowork},

/* 1:EVENT_RUN      */ {rm_stepper_motor_resolver_active,   rm_stepper_motor_resolver_nowork,
                        rm_stepper_motor_resolver_nowork},

/* 2:EVENT_ERROR    */ {rm_stepper_motor_resolver_error,    rm_stepper_motor_resolver_error,
                        rm_stepper_motor_resolver_nowork},

/* 3:EVENT_RESET    */ {rm_stepper_motor_resolver_reset,    rm_stepper_motor_resolver_error,
                        rm_stepper_motor_resolver_reset},
};

/* State machine functions */
static void      rm_stepper_motor_resolver_statemachine_reset(stepper_motor_resolver_statemachine_t * p_state_machine);
static fsp_err_t rm_stepper_motor_resolver_statemachine_event(stepper_motor_resolver_instance_ctrl_t * const p_ctrl,
                                                              stepper_motor_resolver_ctrl_event_t            u1_event);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

const stepper_motor_api_t g_stepper_motor_on_resolver = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = RM_STEPPER_MOTOR_RESOLVER_Open,
    .close           = RM_STEPPER_MOTOR_RESOLVER_Close,
    .run             = RM_STEPPER_MOTOR_RESOLVER_Run,
    .stop            = RM_STEPPER_MOTOR_RESOLVER_Stop,
    .reset           = RM_STEPPER_MOTOR_RESOLVER_Reset,
    .errorSet        = RM_STEPPER_MOTOR_RESOLVER_ErrorSet,
    .speedSet        = RM_STEPPER_MOTOR_RESOLVER_SpeedSet,
    .positionSet     = RM_STEPPER_MOTOR_RESOLVER_PositionSet,
    .statusGet       = RM_STEPPER_MOTOR_RESOLVER_StatusGet,
    .angleGet        = RM_STEPPER_MOTOR_RESOLVER_AngleGet,
    .speedGet        = RM_STEPPER_MOTOR_RESOLVER_SpeedGet,
    .errorCheck      = RM_STEPPER_MOTOR_RESOLVER_ErrorCheck,
    .waitStopFlagGet = RM_STEPPER_MOTOR_RESOLVER_WaitStopFlagGet,
    .functionSelect  = RM_STEPPER_MOTOR_RESOLVER_FunctionSelect,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_RESOLVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Configure the Stepper motor in register start mode. Implements @ref stepper_motor_api_t::open.
 *
 * This function should only be called once as Stepper motor configuration registers can only be written to once so
 * subsequent calls will have no effect.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_OPEN
 *
 * @retval FSP_SUCCESS              Stepper motor successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_Open (stepper_motor_ctrl_t * const      p_ctrl, /* PRQA S 1505 EOF # Advisory R-8.7 */
                                          stepper_motor_cfg_t const * const p_cfg)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_cfg, FSP_ERR_ASSERTION);
#endif

    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_ASSERTION);

    /* Using modules' instance check */
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_cfg->p_stepper_motor_speed_instance, FSP_ERR_ASSERTION);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_cfg->p_stepper_motor_current_instance, FSP_ERR_ASSERTION);

    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_INIT;
    p_instance_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
    p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_90DEG;

    rm_stepper_motor_resolver_init_current_input(&(p_instance_ctrl->st_current_input));
    rm_stepper_motor_resolver_init_current_output(&(p_instance_ctrl->st_current_output));

    if (NULL != p_cfg->p_stepper_motor_current_instance)
    {
        /* Open current and its dependency modules */
        err = p_cfg->p_stepper_motor_current_instance->p_api->open(p_cfg->p_stepper_motor_current_instance->p_ctrl,
                                                                   p_cfg->p_stepper_motor_current_instance->p_cfg);
    }

    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_stepper_motor_speed_instance)
        {
            err = p_cfg->p_stepper_motor_speed_instance->p_api->open(p_cfg->p_stepper_motor_speed_instance->p_ctrl,
                                                                     p_cfg->p_stepper_motor_speed_instance->p_cfg);
        }

        /* Check if speed module opened successfully yet */
        if (FSP_SUCCESS != err)
        {
            /* Speed not open, close current for safety */
            p_cfg->p_stepper_motor_current_instance->p_api->close(p_cfg->p_stepper_motor_current_instance->p_ctrl);

            return err;
        }
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->e_function = STEPPER_MOTOR_FUNCTION_SELECT_NONE;

        p_instance_ctrl->u2_error_info = (uint16_t) STEPPER_MOTOR_ERROR_NONE;

        rm_stepper_motor_resolver_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_stepper_motor_resolver_init_speed_output(&(p_instance_ctrl->st_speed_output));

        rm_stepper_motor_resolver_statemachine_reset(&(p_instance_ctrl->st_statem));

        /* Mark driver as open */
        p_instance_ctrl->open = STEPPER_MOTOR_RESOLVER_OPEN;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Stepper motor resolver control block. Implements @ref stepper_motor_api_t::close.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_Close (stepper_motor_ctrl_t * const p_ctrl)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_extend, FSP_ERR_ASSERTION);

    /* Using modules' instance check */
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance,
                                        FSP_ERR_ASSERTION);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance,
                                        FSP_ERR_ASSERTION);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Close using modules */
    if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance)
    {
        err = p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->close(
            p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance)
        {
            err = p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->close(
                p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
        }
    }

    if (FSP_SUCCESS == err)
    {
        rm_stepper_motor_resolver_init_current_input(&(p_instance_ctrl->st_current_input));
        rm_stepper_motor_resolver_init_current_output(&(p_instance_ctrl->st_current_output));

        rm_stepper_motor_resolver_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_stepper_motor_resolver_init_speed_output(&(p_instance_ctrl->st_speed_output));

        p_instance_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_INIT;
        p_instance_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
        p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
        p_instance_ctrl->e_function         = STEPPER_MOTOR_FUNCTION_SELECT_NONE;
        p_instance_ctrl->u2_error_info      = (uint16_t) STEPPER_MOTOR_ERROR_NONE;

        p_instance_ctrl->open = 0U;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_Close */

/*******************************************************************************************************************//**
 * @brief Reset Stepper motor resolver block. Implements @ref stepper_motor_api_t::reset.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_Reset (stepper_motor_ctrl_t * const p_ctrl)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif

    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset is valid only at "error" status (error info set, or state machine in error state) */
    if (((uint16_t) STEPPER_MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info) ||
        (STEPPER_MOTOR_RESOLVER_CTRL_ERROR == p_instance_ctrl->st_statem.u1_status))
    {
        err = rm_stepper_motor_resolver_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_RESOLVER_CTRL_EVENT_RESET);

        /* Keep the error state and error info if a dependent module failed to reset, so Reset can be retried */
        if (FSP_SUCCESS == err)
        {
            rm_stepper_motor_resolver_init_current_input(&(p_instance_ctrl->st_current_input));
            rm_stepper_motor_resolver_init_current_output(&(p_instance_ctrl->st_current_output));

            rm_stepper_motor_resolver_init_speed_input(&(p_instance_ctrl->st_speed_input));
            rm_stepper_motor_resolver_init_speed_output(&(p_instance_ctrl->st_speed_output));

            /* Clear run mode */
            p_instance_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_INIT;
            p_instance_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
            p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
            p_instance_ctrl->e_function         = STEPPER_MOTOR_FUNCTION_SELECT_NONE;

            /* Clear error info */
            p_instance_ctrl->u2_error_info = (uint16_t) STEPPER_MOTOR_ERROR_NONE;
        }
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_Reset */

/*******************************************************************************************************************//**
 * @brief Run Stepper motor (Start motor rotation). Implements @ref stepper_motor_api_t::run.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_Run
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_Run (stepper_motor_ctrl_t * const p_ctrl)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open)
    {
        if (STEPPER_MOTOR_FUNCTION_SELECT_NONE == p_instance_ctrl->e_function)
        {
            err = rm_stepper_motor_resolver_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_RESOLVER_CTRL_EVENT_RUN);

            /* Set run mode for stepper motor only when speed and current modules started successfully */
            if ((FSP_SUCCESS == err) && (STEPPER_MOTOR_MODE_INIT == p_instance_ctrl->u1_run_mode))
            {
                p_instance_ctrl->u1_run_mode = STEPPER_MOTOR_MODE_OFFSET_ADJUST;
            }
        }
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_Run */

/*******************************************************************************************************************//**
 * @brief Stop Stepper motor (Stop motor rotation). Implements @ref stepper_motor_api_t::stop.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_Stop
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_Stop (stepper_motor_ctrl_t * const p_ctrl)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif

    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (STEPPER_MOTOR_FUNCTION_SELECT_NONE == p_instance_ctrl->e_function)
    {
        err = rm_stepper_motor_resolver_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_RESOLVER_CTRL_EVENT_STOP);
    }

    return err;
}                                                                                                                     /* End of function RM_STEPPER_MOTOR_RESOLVER_Stop */

/*******************************************************************************************************************//**
 * @brief Set error information. Implements @ref stepper_motor_api_t::errorSet.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_ErrorSet
 *
 * @retval FSP_SUCCESS              Successfully set error information.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_ErrorSet (stepper_motor_ctrl_t * const p_ctrl, stepper_motor_error_t const error) /* PRQA S 1712 EOF # DP_MSR_R-5.1_UC1 */
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u2_error_info |= (uint16_t) error;
    err = rm_stepper_motor_resolver_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_RESOLVER_CTRL_EVENT_ERROR);

    return err;
}                                                                                                         /* End of function RM_STEPPER_MOTOR_RESOLVER_ErrorSet */

/*******************************************************************************************************************//**
 * @brief Set speed reference[rpm]. Implements @ref stepper_motor_api_t::speedSet.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_SpeedSet
 *
 * @retval FSP_SUCCESS              Successfully set speed reference.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_INVALID_ARGUMENT Input command speed is invalid.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_SpeedSet (stepper_motor_ctrl_t * const p_ctrl, float const speed_rpm) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    stepper_motor_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(p_extended_cfg->f_overspeed_limit > fabsf(speed_rpm), FSP_ERR_INVALID_ARGUMENT);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance)
    {
        err = p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->speedReferenceSet(
            p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl,
            speed_rpm);
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_SpeedSet */

/*******************************************************************************************************************//**
 * @brief Set position reference[degree] and control mode. Implements @ref stepper_motor_api_t::positionSet.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_PositionSet
 *
 * @retval FSP_SUCCESS              Successfully set position reference.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data set pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_PositionSet (stepper_motor_ctrl_t * const                      p_ctrl,
                                                 stepper_motor_speed_position_data_t const * const p_position)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_position, FSP_ERR_INVALID_ARGUMENT);
#endif

    if (STEPPER_MOTOR_FUNCTION_SELECT_NONE == p_instance_ctrl->e_function)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance)
        {
            err = p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->positionReferenceSet(
                p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl,
                p_position);
        }
        else
        {
            err = FSP_ERR_ASSERTION;
        }
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_PositionSet */

/*******************************************************************************************************************//**
 * @brief Get current control status. Implements @ref stepper_motor_api_t::statusGet.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_StatusGet
 *
 * @retval FSP_SUCCESS              Successfully got current control status.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_StatusGet (stepper_motor_ctrl_t * const p_ctrl, uint8_t * const p_status)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_status, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_status = (uint8_t) (p_instance_ctrl->st_statem.u1_status);

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_StatusGet */

/*******************************************************************************************************************//**
 * @brief Get current rotor angle. Implements @ref stepper_motor_api_t::angleGet.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_AngleGet
 *
 * @retval FSP_SUCCESS              Successfully got current rotor angle.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_AngleGet (stepper_motor_ctrl_t * const p_ctrl, float * const p_angle_rad)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_angle_rad, FSP_ERR_INVALID_ARGUMENT);
#endif

    stepper_motor_current_output_t temp_current_output;
    temp_current_output.f_position_rad = 0.0F;
    stepper_motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_stepper_motor_current_instance;

    if (NULL != p_current_instance)
    {
        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);
        if (FSP_SUCCESS == err)
        {
            *p_angle_rad = temp_current_output.f_position_rad;
        }
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_AngleGet */

/*******************************************************************************************************************//**
 * @brief Get rotational speed. Implements @ref stepper_motor_api_t::speedGet.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_SpeedGet
 *
 * @retval FSP_SUCCESS              Successfully got rotational speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_SpeedGet (stepper_motor_ctrl_t * const p_ctrl, float * const p_speed_rpm)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_speed_rpm, FSP_ERR_INVALID_ARGUMENT);
#endif

    stepper_motor_current_output_t temp_current_output;
    temp_current_output.f_speed_rpm = 0.0F;
    stepper_motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_stepper_motor_current_instance;

    if (NULL != p_current_instance)
    {
        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);

        *p_speed_rpm = temp_current_output.f_speed_rpm;
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_SpeedGet */

/*******************************************************************************************************************//**
 * @brief Check the occurrence of Error. Implements @ref stepper_motor_api_t::errorCheck.
 *
 * Example:
 * @snippet rm_stepper_motor_resolver_example.c RM_STEPPER_MOTOR_RESOLVER_ErrorCheck
 *
 * @retval FSP_SUCCESS              Successfully error checked process.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_ErrorCheck (stepper_motor_ctrl_t * const p_ctrl, uint16_t * const p_error)
{
#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_ctrl, FSP_ERR_ASSERTION);
#endif
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_resolver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(STEPPER_MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_RESOLVER_ERROR_RETURN(NULL != p_error, FSP_ERR_INVALID_ARGUMENT);
#endif

    stepper_motor_current_output_t temp_current_output;
    float temp_ia = 0.0F;
    float temp_ib = 0.0F;

    stepper_motor_driver_current_get_t temp_crnt_get;
    temp_crnt_get.vdc = 0.0F;
    stepper_motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_stepper_motor_current_instance;

    if (NULL != p_current_instance)
    {
        stepper_motor_driver_instance_t const * p_driver_instance =
            p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_cfg->p_stepper_motor_driver_instance;

        stepper_motor_current_instance_ctrl_t * const p_current_instance_ctrl =
            (stepper_motor_current_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl;

        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);

        if (FSP_SUCCESS == err)
        {
            err = p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_crnt_get);
        }

        if (FSP_SUCCESS == err)
        {
            if (STEPPER_MOTOR_RESOLVER_FLAG_SET == p_current_instance_ctrl->u1_flag_crnt_offset)
            {
                temp_ia = temp_crnt_get.ia;
                temp_ib = temp_crnt_get.ib;
            }

            p_instance_ctrl->u2_error_info |=
                rm_stepper_motor_resolver_error_check(p_instance_ctrl,
                                                      temp_ia,
                                                      temp_ib,
                                                      temp_crnt_get.vdc,
                                                      temp_current_output.f_speed_rpm);

            *p_error = p_instance_ctrl->u2_error_info;
        }
    }
    else
    {
        err = FSP_ERR_ASSERTION;
    }

    fsp_err_t event_err = FSP_SUCCESS;

    if (FSP_ERR_ASSERTION == err)
    {
        event_err =
            rm_stepper_motor_resolver_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_RESOLVER_CTRL_EVENT_STOP);
    }
    else if ((uint16_t) STEPPER_MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        event_err = rm_stepper_motor_resolver_statemachine_event(p_instance_ctrl,
                                                                 STEPPER_MOTOR_RESOLVER_CTRL_EVENT_ERROR);
    }
    else
    {
        /* Do nothing */
    }

    if (FSP_SUCCESS == err)
    {
        err = event_err;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_ErrorCheck */

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref stepper_motor_api_t::waitStopFlagGet.
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_WaitStopFlagGet (stepper_motor_ctrl_t * const           p_ctrl,
                                                     stepper_motor_wait_stop_flag_t * const p_flag)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_flag);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_WaitStopFlagGet */

/*******************************************************************************************************************//**
 * @brief Select using function. Implements @ref stepper_motor_api_t::functionSelect.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_RESOLVER_FunctionSelect (stepper_motor_ctrl_t * const          p_ctrl,
                                                    stepper_motor_function_select_t const function)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(function);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_RESOLVER_FunctionSelect */

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_RESOLVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_copy_speed_current
 * Description   : Copy speed output data to current input data (Copy Speed -> Current)
 * Arguments     : p_output - Pointer to the structure of Speed Control output
 *                 p_input  - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_copy_speed_current (stepper_motor_speed_output_t  * p_output,
                                                          stepper_motor_current_input_t * p_input)
{
    p_input->f_id_ref = p_output->f_id_ref;
    p_input->f_iq_ref = p_output->f_iq_ref;
}                                      /* End of function rm_stepper_motor_resolver_copy_speed_current */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_copy_current_speed
 * Description   : Copy current output data to speed input data (Copy Current -> Speed)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 *                 p_input  - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_copy_current_speed (stepper_motor_current_output_t * p_output,
                                                          stepper_motor_speed_input_t    * p_input)
{
    p_input->f_vamax            = p_output->f_vamax;
    p_input->f_speed_rad        = p_output->f_speed_rad;
    p_input->u1_flag_get_iref   = p_output->u1_flag_get_iref;
    p_input->f_position_rad     = p_output->f_position_rad;
    p_input->f_rotor_mech_angle = p_output->f_rotor_mech_angle;
}                                      /* End of function rm_stepper_motor_resolver_copy_current_speed */

/* For status transition */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_active
 * Description   : Activates the motor control system and enables PWM output
 * Arguments     : p_ctrl  - Pointer to Stepper Motor Resolver control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_active (
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->run(
            p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl);
    }

    if ((NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance) && (FSP_SUCCESS == err))
    {
        err = p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->run(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    return err;
}                                      /* End of function rm_stepper_motor_resolver_active */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_inactive
 * Description   : Deactivates the motor control system and disables PWM output
 * Arguments     : p_ctrl  - Pointer to Stepper Motor Resolver control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_inactive (
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl);
    }

    if ((NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance) && (FSP_SUCCESS == err))
    {
        err = p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    p_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_INIT;
    p_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
    p_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
    p_ctrl->e_function         = STEPPER_MOTOR_FUNCTION_SELECT_NONE;

    return err;
}                                      /* End of function rm_stepper_motor_resolver_inactive */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_nowork
 * Description   : The empty dummy function used to fill the blank in action table
 * Arguments     : p_ctrl  - Pointer to Stepper Motor Resolver control structure
 * Return Value  : Always success (0)
 **********************************************************************************************************************/
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_nowork (
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_SUCCESS;
}                                      /* End of function rm_stepper_motor_resolver_nowork */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_reset
 * Description   : Resets the configurations to default and clear error flags
 * Arguments     : p_ctrl  - Pointer to Stepper Motor Resolver control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_reset (
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err         = FSP_SUCCESS;
    fsp_err_t current_err = FSP_SUCCESS;

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl);
    }

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        current_err = p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        err = current_err;
    }

    /* Reset control parameters */
    p_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_INIT;
    p_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
    p_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
    p_ctrl->e_function         = STEPPER_MOTOR_FUNCTION_SELECT_NONE;
    p_ctrl->u2_error_info      = (uint16_t) STEPPER_MOTOR_ERROR_NONE;

    return err;
}                                      /* End of function rm_stepper_motor_resolver_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_error
 * Description   : Executes the post-processing (include stopping the PWM output) when an error has been detected
 * Arguments     : p_ctrl  - Pointer to Stepper Motor Resolver control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static stepper_motor_resolver_action_return_t rm_stepper_motor_resolver_error (
    stepper_motor_resolver_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err         = FSP_SUCCESS;
    fsp_err_t current_err = FSP_SUCCESS;

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl);
    }

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        current_err = p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        err = current_err;
    }

    /* Reset control parameters */
    p_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_INIT;
    p_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
    p_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
    p_ctrl->e_function         = STEPPER_MOTOR_FUNCTION_SELECT_NONE;

    return err;
}                                      /* End of function rm_stepper_motor_resolver_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_statemachine_reset
 * Description   : Resets state machine
 * Arguments     : p_state_machine - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_statemachine_reset (stepper_motor_resolver_statemachine_t * p_state_machine)
{
    p_state_machine->u1_status       = STEPPER_MOTOR_RESOLVER_CTRL_STOP;
    p_state_machine->u1_status_next  = STEPPER_MOTOR_RESOLVER_CTRL_STOP;
    p_state_machine->u2_error_status = (uint16_t) STEPPER_MOTOR_RESOLVER_STATEMACHINE_ERROR_NONE;
}                                      /* End of function rm_stepper_motor_resolver_statemachine_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_statemachine_event
 * Description   : Performs state transition and execute corresponding action when
 *                 specified event happen
 * Arguments     : p_ctrl  - the pointer to the structure of Stepper motor resolver control
 *                 u1_event                                - the event index to be executed
 *                 STEPPER_MOTOR_RESOLVER_CTRL_EVENT_STOP    Stop the motor drive system
 *                 STEPPER_MOTOR_RESOLVER_CTRL_EVENT_RUN     Activate the motor drive system
 *                 STEPPER_MOTOR_RESOLVER_CTRL_EVENT_ERROR   Throw an error and stop driving
 *                 STEPPER_MOTOR_RESOLVER_CTRL_EVENT_RESET   Reset the configurations of motor drive system
 * Return Value  : FSP_SUCCESS if the action succeeded, otherwise the error returned by the dependent module action.
 *                 On action failure the state machine always moves to STEPPER_MOTOR_RESOLVER_CTRL_ERROR and the
 *                 action exception flag is set in u2_error_status.
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_resolver_statemachine_event (stepper_motor_resolver_instance_ctrl_t * const p_ctrl,
                                                               stepper_motor_resolver_ctrl_event_t            u1_event)
{
    stepper_motor_resolver_action_t func_action;
    fsp_err_t action_err;
    stepper_motor_resolver_ctrl_event_t u1_event_val = u1_event;
    p_ctrl->st_statem.u2_error_status = (uint16_t) STEPPER_MOTOR_RESOLVER_STATEMACHINE_ERROR_NONE;

    /*
     * u1_current_event : Event happening
     * u1_status        : Current status
     * u1_status_next   : Status after action executed
     */
    p_ctrl->st_statem.u1_current_event = u1_event_val;
    p_ctrl->st_statem.u1_status_next   =
        (rm_stepper_motor_resolver_state_transition_table[u1_event_val][p_ctrl->st_statem.u1_status]);

    /* Get action function from action table and execute action */
    func_action = stepper_motor_resolver_action_table[u1_event_val][p_ctrl->st_statem.u1_status];
    action_err  = func_action(p_ctrl);

    if (FSP_SUCCESS != action_err)
    {
        /* Set the action exception flag and move to error state: dependent modules may be in an unknown state */
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) STEPPER_MOTOR_RESOLVER_STATEMACHINE_ERROR_ACTIONEXCEPTION);
        p_ctrl->st_statem.u1_status_next = STEPPER_MOTOR_RESOLVER_CTRL_ERROR;
    }

    p_ctrl->st_statem.u1_status = p_ctrl->st_statem.u1_status_next;

    return action_err;
}                                      /* End of function rm_stepper_motor_resolver_statemachine_event */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_check_over_speed_error
 * Description   : Checks over-speed error
 * Arguments     : f4_speed - The mechanical speed (rpm)
 *               : f4_speed_limit - The speed threshold
 * Return Value  : The over-speed error flag
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_resolver_check_over_speed_error (float f4_speed, float f4_speed_limit)
{
    float    f4_temp0;
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_NONE;

    f4_temp0 = fabsf(f4_speed);
    if (f4_temp0 > f4_speed_limit)
    {
        u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_OVER_SPEED;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_resolver_check_over_speed_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_check_over_voltage_error
 * Description   : Checks over-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *               : f4_overvoltage_limit - The threshold voltage[V] of over-voltage error
 * Return Value  : The flag of over-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_resolver_check_over_voltage_error (float f4_vdc, float f4_overvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_NONE;

    if (f4_vdc > f4_overvoltage_limit)
    {
        u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_OVER_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_resolver_check_over_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_check_low_voltage_error
 * Description   : Checks low-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *               : f4_lowvoltage_limit - The threshold voltage[V] of low-voltage error
 * Return Value  : The flag of low-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_resolver_check_low_voltage_error (float f4_vdc, float f4_lowvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_NONE;

    if (f4_vdc < f4_lowvoltage_limit)
    {
        u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_LOW_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_resolver_check_low_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_check_over_current_error
 * Description   : Checks over-current error
 * Arguments     : f_ia  - Alpha axis current [A]
 *               : f_ib  - Beta axis current [A]
 *               : f4_oc_limit - The threshold current[A] of over-current error
 * Return Value  : The flag of over-current error
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_resolver_check_over_current_error (float f_ia, float f_ib, float f4_oc_limit)
{
    float    f4_temp0 = 0.0F;
    uint16_t u2_temp0 = 0U;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_NONE; /* Initialize */

    f4_temp0 = fabsf(f_ia);
    if (f4_temp0 > f4_oc_limit)
    {
        u2_temp0 = 1U;
    }

    f4_temp0 = fabsf(f_ib);
    if (f4_temp0 > f4_oc_limit)
    {
        u2_temp0 = 1U;
    }

    if (1U == u2_temp0)
    {
        u2_temp0 = (uint16_t) STEPPER_MOTOR_ERROR_OVER_CURRENT_SW;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_resolver_check_over_current_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_error_check
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to Resolver Stepper Motor Control Structure
 *               : f_ia  - Alpha axis current
 *               : f_ib  - Beta axis current
 *               : f_vdc - Main Line Voltage
 *               : f_speed - Motor Rotational Speed [rpm]
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_stepper_motor_resolver_error_check (stepper_motor_resolver_instance_ctrl_t * const p_ctrl,
                                                       float                                          f_ia,
                                                       float                                          f_ib,
                                                       float                                          f_vdc,
                                                       float                                          f_speed)
{
    uint16_t u2_error_flags = 0U;
    stepper_motor_resolver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    /* Over current error check */
    u2_error_flags |=
        rm_stepper_motor_resolver_check_over_current_error(f_ia, f_ib, p_extended_cfg->f_overcurrent_limit);

    /* Over voltage error check */
    u2_error_flags |= rm_stepper_motor_resolver_check_over_voltage_error(f_vdc, p_extended_cfg->f_overvoltage_limit);

    /* Low voltage error check */
    u2_error_flags |= rm_stepper_motor_resolver_check_low_voltage_error(f_vdc, p_extended_cfg->f_lowvoltage_limit);

    /* Over speed error check */
    u2_error_flags |= rm_stepper_motor_resolver_check_over_speed_error(f_speed, p_extended_cfg->f_overspeed_limit);

    return u2_error_flags;
}                                      /* End of function rm_stepper_motor_resolver_error_check */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_init_speed_input
 * Description   : Initialize speed control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_init_speed_input (stepper_motor_speed_input_t * p_input)
{
    p_input->f_vamax            = 0.0F;
    p_input->f_speed_rad        = 0.0F;
    p_input->f_rotor_elec_angle = 0.0F;
    p_input->f_rotor_mech_angle = 0.0F;
    p_input->f_position_rad     = 0.0F;

    p_input->u1_run_mode        = STEPPER_MOTOR_SPEED_MODE_INIT;
    p_input->u1_flag_get_iref   = STEPPER_MOTOR_RESOLVER_FLAG_CLEAR;
    p_input->u1_angle_adj_state = STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG;
    p_input->u1_offset_adj_mode = STEPPER_MOTOR_SPEED_OFAJ_CRNT_OFFSET;
}                                      /* End of function rm_stepper_motor_resolver_init_speed_input */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_init_speed_output
 * Description   : Initialize speed control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Speed Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_init_speed_output (stepper_motor_speed_output_t * p_output)
{
    p_output->f_id_ref             = 0.0F;
    p_output->f_iq_ref             = 0.0F;
    p_output->f_ref_speed_rad_ctrl = 0.0F;

    p_output->u1_adj_count_full_flag = STEPPER_MOTOR_RESOLVER_FLAG_CLEAR;

    p_output->u1_angle_adj_state       = STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG;
    p_output->f4_angle_offset_mech_rad = 0.0F;
}                                      /* End of function rm_stepper_motor_resolver_init_speed_output */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_init_current_input
 * Description   : Initialize current control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_init_current_input (stepper_motor_current_input_t * p_input)
{
    p_input->u1_run_mode        = STEPPER_MOTOR_CURRENT_MODE_INIT;
    p_input->u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;
    p_input->u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET;
    p_input->f_id_ref           = 0.0F;
    p_input->f_iq_ref           = 0.0F;

    p_input->u1_adj_count_full_flag = STEPPER_MOTOR_RESOLVER_FLAG_CLEAR;
}                                      /* End of function rm_stepper_motor_resolver_init_current_input */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_init_current_output
 * Description   : Initialize current control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_init_current_output (stepper_motor_current_output_t * p_output)
{
    p_output->f_vamax            = 0.0F;
    p_output->f_speed_rad        = 0.0F;
    p_output->f_speed_rpm        = 0.0F;
    p_output->f_rotor_elec_angle = 0.0F;
    p_output->f_rotor_mech_angle = 0.0F;
    p_output->f_position_rad     = 0.0F;

    p_output->u1_flag_get_iref   = STEPPER_MOTOR_RESOLVER_FLAG_CLEAR;
    p_output->u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;
    p_output->u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET;
}                                                                                                /* End of function rm_stepper_motor_resolver_init_current_output */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_current_callback
 * Description   : Set speed control output data(structure) into current control
 * Arguments     : p_args - current control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_resolver_current_callback (stepper_motor_current_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_instance_t const * p_instance = (stepper_motor_instance_t const *) p_args->p_context;
    stepper_motor_callback_args_t    temp_args_t;

    if (NULL != p_instance)
    {
        stepper_motor_resolver_instance_ctrl_t * const p_ctrl =
            (stepper_motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;

        switch (p_args->event)
        {
            case STEPPER_MOTOR_CURRENT_EVENT_FORWARD:
            {
                /* Check and sync up state across modules */
                rm_stepper_motor_resolver_state_manager(p_ctrl);

                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_CALLBACK_EVENT_CURRENT_FORWARD;
                    temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                    (p_ctrl->p_cfg->p_callback)(&temp_args_t);
                }

                break;
            }

            case STEPPER_MOTOR_CURRENT_EVENT_DATA_SET:
            {
                rm_stepper_motor_resolver_copy_speed_current(&(p_ctrl->st_speed_output), &(p_ctrl->st_current_input));
                if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
                {
                    p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->parameterSet(
                        p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
                        &(p_ctrl->st_current_input));
                }

                break;
            }

            case STEPPER_MOTOR_CURRENT_EVENT_BACKWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_CALLBACK_EVENT_CURRENT_BACKWARD;
                    temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                    (p_ctrl->p_cfg->p_callback)(&temp_args_t);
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
}                                                                                            /* End of function rm_stepper_motor_resolver_current_callback */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_speed_callback
 * Description   : Speed Control Callback function (Perform at timer cyclic interrupt)
 * Arguments     : p_args - speed control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_resolver_speed_callback (stepper_motor_speed_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_instance_t const * p_instance = (stepper_motor_instance_t const *) p_args->p_context;
    stepper_motor_callback_args_t    temp_args_t;

    if (NULL != p_instance)
    {
        stepper_motor_resolver_instance_ctrl_t * const p_ctrl =
            (stepper_motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;

        switch (p_args->event)
        {
            case STEPPER_MOTOR_SPEED_EVENT_FORWARD:
            {
                stepper_motor_speed_instance_ctrl_t * const p_speed_instance_ctrl =
                    (stepper_motor_speed_instance_ctrl_t *) p_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl;

                if ((NULL != p_speed_instance_ctrl) &&
                    (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance))
                {
                    if (STEPPER_MOTOR_RESOLVER_FLAG_SET == p_speed_instance_ctrl->u1_active)
                    {
                        /* Get speed control input data from current control */
                        p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->parameterGet(
                            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
                            &(p_ctrl->st_current_output));
                        rm_stepper_motor_resolver_copy_current_speed(&(p_ctrl->st_current_output),
                                                                     &(p_ctrl->st_speed_input));
                    }
                }

                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_CALLBACK_EVENT_SPEED_FORWARD;
                    temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                    (p_ctrl->p_cfg->p_callback)(&temp_args_t);
                }

                break;
            }

            case STEPPER_MOTOR_SPEED_EVENT_BACKWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_CALLBACK_EVENT_SPEED_BACKWARD;
                    temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                    (p_ctrl->p_cfg->p_callback)(&temp_args_t);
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
}                                      /* End of function rm_stepper_motor_resolver_speed_callback */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_resolver_state_manager
 * Description   : Main state control for stepper motor calibration and control operation.
 * Arguments     : p_instance_ctrl - Pointer to Resolver Motor Control Structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_resolver_state_manager (stepper_motor_resolver_instance_ctrl_t * const p_instance_ctrl)
{
    /* Get output data of current */
    p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->parameterGet(
        p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
        &(p_instance_ctrl->st_current_output));

    /* Get output data of speed */
    p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->parameterGet(
        p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl,
        &(p_instance_ctrl->st_speed_output));

    float angle_offset = p_instance_ctrl->st_speed_output.f4_angle_offset_mech_rad;
    stepper_motor_current_instance_ctrl_t * const p_current_ctrl =
        (stepper_motor_current_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl;
    stepper_motor_angle_instance_t const * p_angle_instance =
        p_current_ctrl->p_cfg->p_stepper_motor_angle_instance;

    switch (p_instance_ctrl->u1_run_mode)
    {
        case STEPPER_MOTOR_MODE_INIT:
        {
            /* Reset state */
            p_instance_ctrl->u1_angle_adj_state                  = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
            p_instance_ctrl->st_speed_input.u1_angle_adj_state   = STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG;
            p_instance_ctrl->st_current_input.u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;

            p_instance_ctrl->u1_offset_adj_mode                  = STEPPER_MOTOR_OFAJ_CRNT_OFFSET;
            p_instance_ctrl->st_speed_input.u1_offset_adj_mode   = STEPPER_MOTOR_SPEED_OFAJ_CRNT_OFFSET;
            p_instance_ctrl->st_current_input.u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_CRNT_OFFSET;
            break;
        }

        case STEPPER_MOTOR_MODE_OFFSET_ADJUST:
        {
            p_instance_ctrl->st_speed_input.u1_run_mode   = STEPPER_MOTOR_SPEED_MODE_OFFSET_ADJUST;
            p_instance_ctrl->st_current_input.u1_run_mode = STEPPER_MOTOR_CURRENT_MODE_OFFSET_ADJUST;

            /* Angle offset done */
            if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN == p_instance_ctrl->st_speed_output.u1_angle_adj_state)
            {
                p_angle_instance->p_api->angleOffsetStateSet(p_angle_instance->p_ctrl,
                                                             angle_offset,
                                                             (uint8_t) STEPPER_MOTOR_ANGLE_ADJ_FIN);

                p_instance_ctrl->u1_run_mode        = STEPPER_MOTOR_MODE_DRIVE;
                p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_FIN;
            }
            else if (STEPPER_MOTOR_RESOLVER_FLAG_SET == p_instance_ctrl->st_speed_output.u1_adj_count_full_flag)
            {
                if (STEPPER_MOTOR_RESOLVER_FLAG_SET != p_instance_ctrl->st_current_input.u1_adj_count_full_flag)
                {
                    /* Offset mechanical angle value is ready */
                    p_instance_ctrl->st_current_input.u1_adj_count_full_flag = STEPPER_MOTOR_RESOLVER_FLAG_SET;

                    /* Dispatch angle offset value to Angle module */
                    p_angle_instance->p_api->angleOffsetStateSet(p_angle_instance->p_ctrl,
                                                                 angle_offset,
                                                                 (uint8_t) STEPPER_MOTOR_ANGLE_ADJ_0DEG);

                    /* Reset parameter if use filter */
                    p_angle_instance->p_api->resetFilter(p_angle_instance->p_ctrl);
                }
            }
            /* Wait for speed module to conduct angle calibration */
            else if (STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG == p_instance_ctrl->st_speed_output.u1_angle_adj_state)
            {
                p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_0DEG;
                p_instance_ctrl->st_current_input.u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_0DEG;
                p_instance_ctrl->st_speed_input.u1_angle_adj_state   = STEPPER_MOTOR_SPEED_ANGLE_ADJ_0DEG;
            }
            /* Current offset is done, transit to angle offset calibration */
            else if (STEPPER_MOTOR_RESOLVER_FLAG_SET == p_instance_ctrl->st_current_output.u1_flag_get_iref)
            {
                p_instance_ctrl->u1_offset_adj_mode                  = STEPPER_MOTOR_OFAJ_POS_OFFSET;
                p_instance_ctrl->st_speed_input.u1_offset_adj_mode   = STEPPER_MOTOR_SPEED_OFAJ_POS_OFFSET;
                p_instance_ctrl->st_current_input.u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_POS_OFFSET;

                p_instance_ctrl->u1_angle_adj_state                  = STEPPER_MOTOR_ANGLE_ADJ_90DEG;
                p_instance_ctrl->st_speed_input.u1_angle_adj_state   = STEPPER_MOTOR_SPEED_ANGLE_ADJ_90DEG;
                p_instance_ctrl->st_current_input.u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_90DEG;
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        case STEPPER_MOTOR_MODE_DRIVE:
        {
            p_instance_ctrl->u1_angle_adj_state = STEPPER_MOTOR_ANGLE_ADJ_FIN;
            p_instance_ctrl->u1_offset_adj_mode = STEPPER_MOTOR_OFAJ_FIN;

            p_instance_ctrl->st_speed_input.u1_run_mode        = STEPPER_MOTOR_SPEED_MODE_DRIVE;
            p_instance_ctrl->st_speed_input.u1_angle_adj_state = STEPPER_MOTOR_SPEED_ANGLE_ADJ_FIN;
            p_instance_ctrl->st_speed_input.u1_offset_adj_mode = STEPPER_MOTOR_SPEED_OFAJ_FIN;

            p_instance_ctrl->st_current_input.u1_run_mode        = STEPPER_MOTOR_CURRENT_MODE_DRIVE;
            p_instance_ctrl->st_current_input.u1_angle_adj_state = STEPPER_MOTOR_CURRENT_ANGLE_ADJ_FIN;
            p_instance_ctrl->st_current_input.u1_offset_adj_mode = STEPPER_MOTOR_CURRENT_OFAJ_FIN;

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Fetch latest state for module */
    p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->parameterSet(
        p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
        &(p_instance_ctrl->st_current_input));

    /* Get output data of speed */
    p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_api->parameterSet(
        p_instance_ctrl->p_cfg->p_stepper_motor_speed_instance->p_ctrl,
        &(p_instance_ctrl->st_speed_input));
}                                      /* End of function rm_stepper_motor_resolver_state_manager */
