/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>

#include "rm_stepper_motor_open_loop.h" /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SMOL" in ASCII, used to determine if channel is open */
#define STEPPER_MOTOR_OPEN_LOOP_OPEN                                  (0x534D4F4CU)
#define STEPPER_MOTOR_OPEN_LOOP_CLOSE                                 (0U)

#define STEPPER_MOTOR_OPEN_LOOP_FLAG_SET                              (1U)

/* For Statemachine */
#define STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_STATE               (3U)
#define STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_EVENT               (4U)

/* State machine error flags */
#define STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_NONE               ((uint16_t) 0x00U) /* None error flag */
#define STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_EVENTOUTBOUND      ((uint16_t) 0x01U) /* The event index is out of bound */
#define STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_STATEOUTBOUND      ((uint16_t) 0x02U) /* The state index is out of bound */
#define STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_ACTIONEXCEPTION    ((uint16_t) 0x04U) /* The action function returns failure */

#ifndef STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN

 #define  STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_stepper_motor_open_loop_action_return /* PRQA S 1536, 3213 # Advisory R-2.4, Advisory R-2.4 */
{
    STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK    = 0U,
    STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_ERROR = 1U
} stepper_motor_open_loop_action_return_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* Callback function */
void rm_stepper_motor_open_loop_current_callback(stepper_motor_current_callback_args_t * p_args);

/* Error check function */
static uint16_t rm_stepper_motor_open_loop_error_check(stepper_motor_open_loop_instance_ctrl_t * const p_ctrl, /* PRQA S 1710 EOF # Advisory D-4.5 */
                                                       float                                           f_ia,   /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                       float                                           f_ib,
                                                       float                                           f_vdc);

/* Action functions */
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_active(
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl);
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_inactive(
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl);
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_reset(
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl);
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_error(
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl);
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_nowork(
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl);

static const stepper_motor_open_loop_ctrl_state_t
    stepper_motor_open_loop_state_transition_table[STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_EVENT][ /* PRQA S 3218 # Advisory R-8.9 */
    STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_STATE
] =
{
/* State         0:STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP, 1:STEPPER_MOTOR_OPEN_LOOP_CTRL_RUN, 2:STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR */
/* Event */
/* 0:EVENT_STOP */  {STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP,  STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP,
                     STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR},

/* 1:EVENT_RUN  */  {STEPPER_MOTOR_OPEN_LOOP_CTRL_RUN,   STEPPER_MOTOR_OPEN_LOOP_CTRL_RUN,
                     STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR},

/* 2:EVENT_ERROR */ {STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR, STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR,
                     STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR},

/* 3:EVENT_RESET */ {STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP,  STEPPER_MOTOR_OPEN_LOOP_CTRL_ERROR,
                     STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP},
};

typedef stepper_motor_open_loop_action_return_t (* stepper_motor_open_loop_action_t)(
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl);

static const stepper_motor_open_loop_action_t stepper_motor_open_loop_action_table[ /* PRQA S 3218 # Advisory R-8.9 */
    STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_EVENT][
    STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_STATE] =
{
/* State                        0:STOP,                    1:RUN,                    2:ERROR */
/* Event */
/* 0:EVENT_STOP     */ {rm_stepper_motor_open_loop_inactive, rm_stepper_motor_open_loop_inactive, /* PRQA S 3635 EOF # Advisory R-17.12 */
                        rm_stepper_motor_open_loop_nowork},

/* 1:EVENT_RUN      */ {rm_stepper_motor_open_loop_active,   rm_stepper_motor_open_loop_nowork,
                        rm_stepper_motor_open_loop_nowork},

/* 2:EVENT_ERROR    */ {rm_stepper_motor_open_loop_error,    rm_stepper_motor_open_loop_error,
                        rm_stepper_motor_open_loop_nowork},

/* 3:EVENT_RESET    */ {rm_stepper_motor_open_loop_reset,    rm_stepper_motor_open_loop_error,
                        rm_stepper_motor_open_loop_reset},
};

/* State machine functions */
static void     rm_stepper_motor_open_loop_statemachine_reset(stepper_motor_open_loop_statemachine_t * p_state_machine);
static uint32_t rm_stepper_motor_open_loop_statemachine_event(stepper_motor_open_loop_instance_ctrl_t * const p_ctrl,
                                                              stepper_motor_open_loop_ctrl_event_t            u1_event);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const stepper_motor_open_loop_api_t g_stepper_motor_open_loop_on_stepper_motor = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = RM_STEPPER_MOTOR_OPEN_LOOP_Open,
    .close           = RM_STEPPER_MOTOR_OPEN_LOOP_Close,
    .run             = RM_STEPPER_MOTOR_OPEN_LOOP_Run,
    .stop            = RM_STEPPER_MOTOR_OPEN_LOOP_Stop,
    .reset           = RM_STEPPER_MOTOR_OPEN_LOOP_Reset,
    .errorSet        = RM_STEPPER_MOTOR_OPEN_LOOP_ErrorSet,
    .phaseVoltageSet = RM_STEPPER_MOTOR_OPEN_LOOP_PhaseVoltageSet,
    .stepSet         = RM_STEPPER_MOTOR_OPEN_LOOP_StepSet,
    .speedSet        = RM_STEPPER_MOTOR_OPEN_LOOP_SpeedSet,
    .statusGet       = RM_STEPPER_MOTOR_OPEN_LOOP_StatusGet,
    .angleGet        = RM_STEPPER_MOTOR_OPEN_LOOP_AngleGet,
    .speedGet        = RM_STEPPER_MOTOR_OPEN_LOOP_SpeedGet,
    .errorCheck      = RM_STEPPER_MOTOR_OPEN_LOOP_ErrorCheck,
    .waitStopFlagGet = RM_STEPPER_MOTOR_OPEN_LOOP_WaitStopFlagGet,
    .functionSelect  = RM_STEPPER_MOTOR_OPEN_LOOP_FunctionSelect,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_OPEN_LOOP
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configure the MOTOR in register start mode. Implements @ref stepper_motor_open_loop_api_t::open.
 *
 * This function should only be called once as MOTOR configuration registers can only be written to once so subsequent
 * calls will have no effect.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_OPEN
 *
 * @retval FSP_SUCCESS              MOTOR successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Open (stepper_motor_open_loop_ctrl_t * const      p_ctrl, /* PRQA S 1505 EOF # Advisory R-8.7 */
                                           stepper_motor_open_loop_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);

    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_ASSERTION);

    /* Using modules' instance check */
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(NULL != p_cfg->p_stepper_motor_current_instance, FSP_ERR_ASSERTION);

    stepper_motor_open_loop_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_open_loop_extended_cfg_t const *) p_cfg->p_extend;

    FSP_ASSERT(NULL != p_extended_cfg);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(p_extended_cfg->f_overcurrent_limit >= 0.0F, FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(p_extended_cfg->f_overvoltage_limit >= 0.0F, FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(p_extended_cfg->f_overspeed_limit >= 0.0F, FSP_ERR_INVALID_ARGUMENT);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(p_extended_cfg->f_lowvoltage_limit >= 0.0F, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    if (NULL != p_cfg->p_stepper_motor_current_instance)
    {
        err = p_cfg->p_stepper_motor_current_instance->p_api->open(p_cfg->p_stepper_motor_current_instance->p_ctrl,
                                                                   p_cfg->p_stepper_motor_current_instance->p_cfg);
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->e_function = STEPPER_MOTOR_OPEN_LOOP_FUNCTION_SELECT_NONE;

        p_instance_ctrl->u2_error_info = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE;

        rm_stepper_motor_open_loop_statemachine_reset(&(p_instance_ctrl->st_statem));

        /* Mark driver as open */
        p_instance_ctrl->open = STEPPER_MOTOR_OPEN_LOOP_OPEN;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Motor open_loop Control block. Implements @ref stepper_motor_open_loop_api_t::close.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Close (stepper_motor_open_loop_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Using modules' instance check */
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance,
                                         FSP_ERR_ASSERTION);
#endif

    /* Close using modules */
    if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        err = p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->close(
            p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = STEPPER_MOTOR_OPEN_LOOP_CLOSE;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_Close */

/*******************************************************************************************************************//**
 * @brief Reset Motor Resolver Control block. Implements @ref stepper_motor_open_loop_api_t::reset.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Reset (stepper_motor_open_loop_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset is valid only at "error" status */
    if ((uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        (void) rm_stepper_motor_open_loop_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_RESET);

        /* Clear error info */
        p_instance_ctrl->u2_error_info = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE;
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_Reset */

/*******************************************************************************************************************//**
 * @brief Run Motor (Start motor rotation). Implements @ref stepper_motor_open_loop_api_t::run.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_Run
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Run (stepper_motor_open_loop_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (STEPPER_MOTOR_OPEN_LOOP_FUNCTION_SELECT_NONE == p_instance_ctrl->e_function)
    {
        (void) rm_stepper_motor_open_loop_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_RUN);
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_Run */

/*******************************************************************************************************************//**
 * @brief Stop Motor (Stop motor rotation). Implements @ref stepper_motor_open_loop_api_t::stop.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_Stop
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_Stop (stepper_motor_open_loop_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (STEPPER_MOTOR_OPEN_LOOP_FUNCTION_SELECT_NONE == p_instance_ctrl->e_function)
    {
        (void) rm_stepper_motor_open_loop_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_STOP);
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_Stop */

/*******************************************************************************************************************//**
 * @brief Set error information. Implements @ref stepper_motor_open_loop_api_t::errorSet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_ErrorSet
 *
 * @retval FSP_SUCCESS              Successfully set error information.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_ErrorSet (stepper_motor_open_loop_ctrl_t * const p_ctrl,
                                               stepper_motor_open_loop_error_t const  error)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u2_error_info |= (uint16_t) error;
    (void) rm_stepper_motor_open_loop_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_ERROR);

    return err;
}                                                                                                    /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_ErrorSet */

/*******************************************************************************************************************//**
 * @brief Set phase voltage output. Implements @ref stepper_motor_open_loop_api_t::phaseVoltageSet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_PhaseVoltageSet
 *
 * @retval FSP_SUCCESS              Successfully set voltage.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_PhaseVoltageSet (stepper_motor_open_loop_ctrl_t * const p_ctrl, /* PRQA S 3673 EOF # Advisory R-8.13 */
                                                      float                                  a_voltage,
                                                      float                                  b_voltage)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl = /* PRQA S 3678 EOF # Advisory R-8.13 */
                                                                      (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        err = p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->phaseVoltageSet(
            p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
            a_voltage,
            b_voltage);
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_PhaseVoltageSet */

/*******************************************************************************************************************//**
 * @brief Set the number of steps to move. Implements @ref stepper_motor_open_loop_api_t::stepSet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_StepSet
 *
 * @retval FSP_SUCCESS              Successfully set steps to move.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_StepSet (stepper_motor_open_loop_ctrl_t * const p_ctrl, uint32_t step_num)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        err = p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->stepSet(
            p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
            step_num);
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_StepSet */

/*******************************************************************************************************************//**
 * @brief Set motor speed [rpm]. Implements @ref stepper_motor_open_loop_api_t::speedSet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_SpeedSet
 *
 * @retval FSP_SUCCESS              Successfully set speed reference.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_SpeedSet (stepper_motor_open_loop_ctrl_t * const p_ctrl, float const speed_rpm)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    stepper_motor_open_loop_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_open_loop_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(fabsf(speed_rpm) < p_extended_cfg->f_overspeed_limit,
                                         FSP_ERR_INVALID_ARGUMENT);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        err = p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->speedSet(
            p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl,
            speed_rpm);
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_SpeedSet */

/*******************************************************************************************************************//**
 * @brief Get current control status. Implements @ref stepper_motor_open_loop_api_t::statusGet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_StatusGet
 *
 * @retval FSP_SUCCESS              Successfully got current control status..
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid..
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_StatusGet (stepper_motor_open_loop_ctrl_t * const p_ctrl, uint8_t * const p_status)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(NULL != p_status, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_status = (uint8_t) (p_instance_ctrl->st_statem.u1_status);

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_StatusGet */

/*******************************************************************************************************************//**
 * @brief Get current rotor angle. Implements @ref stepper_motor_open_loop_api_t::angleGet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_AngleGet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_AngleGet (stepper_motor_open_loop_ctrl_t * const p_ctrl, float * const p_angle_rad)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_angle_rad);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_AngleGet */

/*******************************************************************************************************************//**
 * @brief Get rotational speed. Implements @ref stepper_motor_open_loop_api_t::speedGet.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_SpeedGet
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_SpeedGet (stepper_motor_open_loop_ctrl_t * const p_ctrl, float * const p_speed_rpm)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_speed_rpm);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_SpeedGet */

/*******************************************************************************************************************//**
 * @brief Check the occurrence of Error. Implements @ref stepper_motor_open_loop_api_t::errorCheck.
 *
 * Example:
 *  rm_stepper_motor_open_loop_example.c RM_STEPPER_MOTOR_OPEN_LOOP_ErrorCheck
 *
 * @retval FSP_SUCCESS              Successfully error checked process.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid..
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_ErrorCheck (stepper_motor_open_loop_ctrl_t * const p_ctrl,
                                                 uint16_t * const                       p_error)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_open_loop_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_OPEN_LOOP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(STEPPER_MOTOR_OPEN_LOOP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_OPEN_LOOP_ERROR_RETURN(NULL != p_error, FSP_ERR_INVALID_ARGUMENT);
#endif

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
            (stepper_motor_current_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_stepper_motor_current_instance->
            p_ctrl;

        if (FSP_SUCCESS == err)
        {
            err = p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_crnt_get);
        }

        if (FSP_SUCCESS == err)
        {
            if (STEPPER_MOTOR_OPEN_LOOP_FLAG_SET == p_current_instance_ctrl->u1_flag_crnt_offset)
            {
                temp_ia = temp_crnt_get.ia;
                temp_ib = temp_crnt_get.ib;
            }

            p_instance_ctrl->u2_error_info |=
                rm_stepper_motor_open_loop_error_check(p_instance_ctrl, temp_ia, temp_ib, temp_crnt_get.vdc);

            *p_error = p_instance_ctrl->u2_error_info;
        }
    }

    if (FSP_ERR_ASSERTION == err)
    {
        (void) rm_stepper_motor_open_loop_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_STOP);
    }
    else if ((uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        (void) rm_stepper_motor_open_loop_statemachine_event(p_instance_ctrl, STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_ERROR);
    }
    else
    {
        /* Do nothing */
    }

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_ErrorCheck */

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref stepper_motor_open_loop_api_t::waitStopFlagGet.
 *
 * Example:
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_WaitStopFlagGet (stepper_motor_open_loop_ctrl_t * const           p_ctrl,
                                                      stepper_motor_open_loop_wait_stop_flag_t * const p_flag)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_flag);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_WaitStopFlagGet */

/*******************************************************************************************************************//**
 * @brief Select using function. Implements @ref stepper_motor_open_loop_api_t::functionSelect.
 *
 * @retval FSP_ERR_UNSUPPORTED      The setting is not supported.
 *
 * @note
 *
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_OPEN_LOOP_FunctionSelect (stepper_motor_open_loop_ctrl_t * const          p_ctrl,
                                                     stepper_motor_open_loop_function_select_t const function)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(function);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_STEPPER_MOTOR_OPEN_LOOP_FunctionSelect */

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_OPEN_LOOP)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/* For status transition */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_active
 * Description   : Activates the motor control system and enables PWM output
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_active (
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_action_return_t ret = STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK;

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        err = p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->run(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    if (FSP_SUCCESS != err)
    {
        ret = STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_ERROR;
    }

    return ret;
}                                      /* End of function rm_stepper_motor_open_loop_active() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_inactive
 * Description   : Deactivates the motor control system and disables PWM output
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_inactive (
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_open_loop_action_return_t ret = STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK;

    if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        err = p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    if (FSP_SUCCESS != err)
    {
        ret = STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_ERROR;
    }

    return ret;
}                                      /* End of function rm_stepper_motor_open_loop_inactive() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_nowork
 * Description   : The empty dummy function used to fill the blank in action table
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : Always success (0)
 **********************************************************************************************************************/
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_nowork (
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK;
}                                      /* End of function rm_stepper_motor_open_loop_nowork() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_reset
 * Description   : Resets the configurations to default and clear error flags
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_reset (
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl)
{
    if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    return STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK;
}                                      /* End of function rm_stepper_motor_open_loop_reset() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_error
 * Description   : Executes the post-processing (include stopping the PWM output) when an error has been detected
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static stepper_motor_open_loop_action_return_t rm_stepper_motor_open_loop_error (
    stepper_motor_open_loop_instance_ctrl_t * const p_ctrl)
{
    if (NULL != p_ctrl->p_cfg->p_stepper_motor_current_instance)
    {
        p_ctrl->p_cfg->p_stepper_motor_current_instance->p_api->reset(
            p_ctrl->p_cfg->p_stepper_motor_current_instance->p_ctrl);
    }

    return STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK;
}                                      /* End of function rm_stepper_motor_open_loop_error() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_statemachine_reset
 * Description   : Resets state machine
 * Arguments     : p_state_machine   - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_open_loop_statemachine_reset (stepper_motor_open_loop_statemachine_t * p_state_machine)
{
    p_state_machine->u1_status       = STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP;
    p_state_machine->u1_status_next  = STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP;
    p_state_machine->u2_error_status = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_NONE;
}                                      /* End of function rm_stepper_motor_open_loop_statemachine_reset */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_statemachine_event
 * Description   : Performs state transition and execute corresponding action when
 *                 specified event happen
 * Arguments     : p_ctrl  - the pointer to the structure of motor senserless control
 *                 u1_event          - the event index to be executed
 *                   STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_STOP    Stop the motor drive system
 *                   STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_RUN     Activate the motor drive system
 *                   STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_ERROR   Throw an error and stop driving
 *                   STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_RESET   Reset the configurations of motor drive system
 * Return Value  : The error flags of the state machine
 *                   BIT0: Event index is out of bound, please check the u1_event
 *                   BIT1: State index is out of bound
 *                   BIT2: Action error (value other than 0 returned from action)
 **********************************************************************************************************************/
static uint32_t rm_stepper_motor_open_loop_statemachine_event (stepper_motor_open_loop_instance_ctrl_t * const p_ctrl,
                                                               stepper_motor_open_loop_ctrl_event_t            u1_event)
{
    stepper_motor_open_loop_action_t        func_action;
    stepper_motor_open_loop_action_return_t action_ret;
    stepper_motor_open_loop_ctrl_event_t    u1_event_val = u1_event;
    p_ctrl->st_statem.u2_error_status = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_NONE;

    /* Check if accessing state transition table out of bound */
    if (STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_EVENT <= (uint8_t) u1_event_val)
    {
        /* Event is out of bound */
        u1_event_val = STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_EVENTOUTBOUND);
    }

    if (STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_SIZE_STATE <= (uint8_t) p_ctrl->st_statem.u1_status)
    {
        /* State is out of bound */
        u1_event_val                      = STEPPER_MOTOR_OPEN_LOOP_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.u1_status       = STEPPER_MOTOR_OPEN_LOOP_CTRL_STOP;
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_STATEOUTBOUND);
    }

    /*
     * u1_current_event : Event happening
     * u1_status        : Current status
     * u1_status_next   : Status after action executed
     */
    p_ctrl->st_statem.u1_current_event = u1_event_val;
    p_ctrl->st_statem.u1_status_next   =
        (stepper_motor_open_loop_state_transition_table[u1_event_val][p_ctrl->st_statem.u1_status]);

    /* Get action function from action table and execute action */
    func_action = stepper_motor_open_loop_action_table[u1_event_val][p_ctrl->st_statem.u1_status];
    action_ret  = func_action(p_ctrl);

    /* If return value is not zero, set the action exception flag */
    if (action_ret != STEPPER_MOTOR_OPEN_LOOP_ACTION_RETURN_OK)
    {
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) STEPPER_MOTOR_OPEN_LOOP_STATEMACHINE_ERROR_ACTIONEXCEPTION);
    }

    p_ctrl->st_statem.u1_status = p_ctrl->st_statem.u1_status_next;

    return (uint32_t) p_ctrl->st_statem.u2_error_status;
}                                      /* End of function rm_stepper_motor_open_loop_statemachine_event */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_check_over_voltage_error
 * Description   : Checks over-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *                f4_overvoltage_limit - The threshold voltage[V] of over-voltage error
 * Return Value  : The flag of over-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_open_loop_check_over_voltage_error (float f4_vdc, float f4_overvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE;

    if (f4_vdc > f4_overvoltage_limit)
    {
        u2_temp0 = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_OVER_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_open_loop_check_over_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_check_low_voltage_error
 * Description   : Checks low-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *                f4_lowvoltage_limit - The threshold voltage[V] of low-voltage error
 * Return Value  : The flag of low-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_open_loop_check_low_voltage_error (float f4_vdc, float f4_lowvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE;

    if (f4_vdc < f4_lowvoltage_limit)
    {
        u2_temp0 = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_LOW_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_open_loop_check_low_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_check_over_current_error
 * Description   : Checks over-current error
 * Arguments     : f_ia  - Alpha axis current [A]
 *               : f_ib  - Beta axis current [A]
 *               : f4_oc_limit - The threshold current[A] of over-current error
 * Return Value  : The flag of over-current error
 **********************************************************************************************************************/
static inline uint16_t rm_stepper_motor_open_loop_check_over_current_error (float f_ia, float f_ib, float f4_oc_limit)
{
    float    f4_temp0 = 0.0F;
    uint16_t u2_temp0 = 0U;

    u2_temp0 = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_NONE; /* Initialize */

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
        u2_temp0 = (uint16_t) STEPPER_MOTOR_OPEN_LOOP_ERROR_OVER_CURRENT_SW;
    }

    return u2_temp0;
}                                      /* End of function rm_stepper_motor_open_loop_check_over_current_error */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_error_check
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to Resolver Motor Control Structure
 *               : f_ia  - Alpha axis current
 *               : f_ib  - Beta axis current
 *               : f_vdc - Main Line Voltage
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_stepper_motor_open_loop_error_check (stepper_motor_open_loop_instance_ctrl_t * const p_ctrl,
                                                        float                                           f_ia,
                                                        float                                           f_ib,
                                                        float                                           f_vdc)
{
    uint16_t u2_error_flags = 0U;
    stepper_motor_open_loop_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_open_loop_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    /* Over current error check */
    u2_error_flags |=
        rm_stepper_motor_open_loop_check_over_current_error(f_ia, f_ib, p_extended_cfg->f_overcurrent_limit);

    /* Over voltage error check */
    u2_error_flags |= rm_stepper_motor_open_loop_check_over_voltage_error(f_vdc, p_extended_cfg->f_overvoltage_limit);

    /* Low voltage error check */
    u2_error_flags |= rm_stepper_motor_open_loop_check_low_voltage_error(f_vdc, p_extended_cfg->f_lowvoltage_limit);

    return u2_error_flags;
}                                                                                                 /* End of function rm_stepper_motor_open_loop_error_check */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_open_loop_current_callback
 * Description   : Cyclic process for open loop control
 * Arguments     : p_args - current control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_open_loop_current_callback (stepper_motor_current_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_open_loop_instance_t const * p_instance =
        (stepper_motor_open_loop_instance_t const *) p_args->p_context;

    if (NULL != p_instance)
    {
        stepper_motor_open_loop_instance_ctrl_t * const p_ctrl =
            (stepper_motor_open_loop_instance_ctrl_t *) p_instance->p_ctrl;
        stepper_motor_open_loop_callback_args_t temp_args_t;

        switch (p_args->event)
        {
            case STEPPER_MOTOR_CURRENT_EVENT_FORWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_OPEN_LOOP_CALLBACK_EVENT_CURRENT_FORWARD;
                    temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                    (p_ctrl->p_cfg->p_callback)(&temp_args_t);
                }

                break;
            }

            case STEPPER_MOTOR_CURRENT_EVENT_DATA_SET:
            {
                break;
            }

            case STEPPER_MOTOR_CURRENT_EVENT_BACKWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = STEPPER_MOTOR_OPEN_LOOP_CALLBACK_EVENT_CURRENT_BACKWARD;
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
}                                      /* End of function rm_stepper_motor_open_loop_current_callback() */
