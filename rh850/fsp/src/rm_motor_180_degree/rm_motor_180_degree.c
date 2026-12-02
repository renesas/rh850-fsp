/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include "rm_motor_180_degree.h"                                             /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_180_DEGREE_OPEN                                  (0x4D313830U) /* "M180" in ASCII */
#define MOTOR_180_DEGREE_CLOSE                                 (0U)

/* For State machine */
#define MOTOR_180_DEGREE_STATEMACHINE_SIZE_STATE               (3U)
#define MOTOR_180_DEGREE_STATEMACHINE_SIZE_EVENT               (4U)

/* State machine error flags */
#define MOTOR_180_DEGREE_STATEMACHINE_ERROR_NONE               (0x00U) /* None error flag */
#define MOTOR_180_DEGREE_STATEMACHINE_ERROR_EVENTOUTBOUND      (0x01U) /* The event index is out of bound */
#define MOTOR_180_DEGREE_STATEMACHINE_ERROR_STATEOUTBOUND      (0x02U) /* The state index is out of bound */
#define MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION    (0x04U) /* The action function returns failure */

#ifndef MOTOR_180_DEGREE_ERROR_RETURN

 #define  MOTOR_180_DEGREE_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef uint8_t (* motor_180_degree_action_t)(motor_180_degree_instance_ctrl_t * p_ctrl);

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static uint16_t rm_motor_180_degree_error_detect(motor_180_degree_instance_ctrl_t * p_ctrl,
                                                 float                              f_iu, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                 float                              f_iv,
                                                 float                              f_iw,
                                                 float                              f_vdc,
                                                 float                              f_speed);

/* Action functions */
static uint8_t rm_motor_180_degree_active(motor_180_degree_instance_ctrl_t * p_ctrl);
static uint8_t rm_motor_180_degree_inactive(motor_180_degree_instance_ctrl_t * p_ctrl);
static uint8_t rm_motor_180_degree_ctrl_reset(motor_180_degree_instance_ctrl_t * p_ctrl);
static uint8_t rm_motor_180_degree_error(motor_180_degree_instance_ctrl_t * p_ctrl);
static uint8_t rm_motor_180_degree_nowork(motor_180_degree_instance_ctrl_t * p_ctrl);

/* State machine functions */
static void     rm_motor_180_degree_statemachine_init(motor_180_degree_statemachine_t * p_state_machine);
static void     rm_motor_180_degree_statemachine_reset(motor_180_degree_statemachine_t * p_state_machine);
static uint16_t rm_motor_180_degree_statemachine_event(motor_180_degree_instance_ctrl_t * p_ctrl,
                                                       motor_180_degree_ctrl_event_t      u1_event);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
static const motor_180_degree_ctrl_status_t motor_180_degree_state_transition_table[ /* PRQA S 3218 # Advisory R-8.9 */
    MOTOR_180_DEGREE_STATEMACHINE_SIZE_EVENT]
[MOTOR_180_DEGREE_STATEMACHINE_SIZE_STATE] =
{
    /* State:
     * 0: MOTOR_180_DEGREE_CTRL_STATUS_STOP,
     * 1: MOTOR_180_DEGREE_CTRL_STATUS_RUN,
     * 2: MOTOR_180_DEGREE_CTRL_STATUS_ERROR
     */

    /* Event */
    /* 0: EVENT_STOP  */ {MOTOR_180_DEGREE_CTRL_STATUS_STOP,  MOTOR_180_DEGREE_CTRL_STATUS_STOP,
                          MOTOR_180_DEGREE_CTRL_STATUS_ERROR},

    /* 1: EVENT_RUN   */ {MOTOR_180_DEGREE_CTRL_STATUS_RUN,   MOTOR_180_DEGREE_CTRL_STATUS_RUN,
                          MOTOR_180_DEGREE_CTRL_STATUS_ERROR},

    /* 2: EVENT_ERROR */ {MOTOR_180_DEGREE_CTRL_STATUS_ERROR, MOTOR_180_DEGREE_CTRL_STATUS_ERROR,
                          MOTOR_180_DEGREE_CTRL_STATUS_ERROR},

    /* 3: EVENT_RESET */ {MOTOR_180_DEGREE_CTRL_STATUS_STOP,  MOTOR_180_DEGREE_CTRL_STATUS_ERROR,
                          MOTOR_180_DEGREE_CTRL_STATUS_STOP},
};

static const motor_180_degree_action_t motor_180_degree_action_table[MOTOR_180_DEGREE_STATEMACHINE_SIZE_EVENT] /* PRQA S 3218 # Advisory R-8.9 */
[MOTOR_180_DEGREE_STATEMACHINE_SIZE_STATE] =
{
/* State                        0:STOP,                    1:RUN,                    2:ERROR */
/* Event */
/* 0:EVENT_STOP     */ {&rm_motor_180_degree_inactive,   &rm_motor_180_degree_inactive,
                        &rm_motor_180_degree_nowork},

/* 1:EVENT_RUN      */ {&rm_motor_180_degree_active,     &rm_motor_180_degree_nowork,
                        &rm_motor_180_degree_nowork},

/* 2:EVENT_ERROR    */ {&rm_motor_180_degree_error,      &rm_motor_180_degree_error,
                        &rm_motor_180_degree_nowork},

/* 3:EVENT_RESET    */ {&rm_motor_180_degree_ctrl_reset, &rm_motor_180_degree_error,
                        &rm_motor_180_degree_ctrl_reset},

/* Note: RUN reset action is defensive/table-completeness. */
};

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_api_t g_motor_on_motor_180_degree = /* PRQA S 1514 # Advisory R-8.7 & Advisory R-8.9 */
{
    .open            = &RM_MOTOR_180_DEGREE_Open,
    .close           = &RM_MOTOR_180_DEGREE_Close,
    .run             = &RM_MOTOR_180_DEGREE_Run,
    .stop            = &RM_MOTOR_180_DEGREE_Stop,
    .reset           = &RM_MOTOR_180_DEGREE_Reset,
    .errorSet        = &RM_MOTOR_180_DEGREE_ErrorSet,
    .speedSet        = &RM_MOTOR_180_DEGREE_SpeedSet,
    .positionSet     = &RM_MOTOR_180_DEGREE_PositionSet,
    .statusGet       = &RM_MOTOR_180_DEGREE_StatusGet,
    .angleGet        = &RM_MOTOR_180_DEGREE_AngleGet,
    .speedGet        = &RM_MOTOR_180_DEGREE_SpeedGet,
    .waitStopFlagGet = &RM_MOTOR_180_DEGREE_WaitStopFlagGet,
    .errorCheck      = &RM_MOTOR_180_DEGREE_ErrorCheck,
    .functionSelect  = &RM_MOTOR_180_DEGREE_FunctionSelect,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_DEGREE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Open the 180-degree motor control instance. Implements @ref motor_api_t::open.
 *
 * @note This function should only be called once. When parameter checking is enabled, subsequent calls
 * return FSP_ERR_ALREADY_OPEN.
 *
 * @retval FSP_SUCCESS              Successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer or invalid configuration.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_Open (motor_ctrl_t * const p_ctrl, motor_cfg_t const * const p_cfg)     /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_180_degree_extended_cfg_t const * p_extended_cfg = (motor_180_degree_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->p_cfg = p_cfg;

    /* Start 180 control module */
    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        /* Propagate control open failure - do not mark degree as open
         * if the underlying control module failed to initialise. */
        err = p_extended_cfg->p_motor_180_control_instance->p_api->open(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl,
            p_extended_cfg->p_motor_180_control_instance->p_cfg);
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->u2_error_info = (uint16_t) MOTOR_ERROR_NONE;

        rm_motor_180_degree_statemachine_init(&(p_instance_ctrl->st_statem));

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_180_DEGREE_OPEN;
    }
    else
    {
        (void) g_motor_on_motor_180_degree.close(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Close the 180-degree motor control instance. Implements @ref motor_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_Close (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* close using modules */
    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        /* Capture control->close() return. Previously it was discarded and
         * the module was always marked closed, even if the sub-module failed to shut down. */
        err = p_extended_cfg->p_motor_180_control_instance->p_api->close(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl);
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_180_DEGREE_CLOSE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset the 180-degree motor control instance. Implements @ref motor_api_t::reset.
 *
 * @note Reset operation is only performed when the internal error flags are set.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_Reset (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset is valid only at "ERROR" status */
    if ((uint16_t) MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        /* Propagate state machine action error */
        if (MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION ==
            (rm_motor_180_degree_statemachine_event(p_instance_ctrl, MOTOR_180_DEGREE_CTRL_EVENT_RESET) &
             MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION))
        {
            err = FSP_ERR_INVALID_MODE;
        }
        else
        {
            /* Only clear error flags when the reset action succeeded.
             * Clearing on failure would silently discard the error state, causing
             * subsequent ErrorCheck() to see MOTOR_ERROR_NONE and never re-trigger
             * the error path, leaving the motor in an inconsistent state. */
            p_instance_ctrl->u2_error_info = (uint16_t) MOTOR_ERROR_NONE;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Run motor (Start motor rotation). Implements @ref motor_api_t::run.
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_Run (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Capture and propagate state machine action error */
    if (MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION ==
        (rm_motor_180_degree_statemachine_event(p_instance_ctrl, MOTOR_180_DEGREE_CTRL_EVENT_RUN) &
         MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION))
    {
        err = FSP_ERR_INVALID_MODE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_api_t::stop.
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_Stop (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Propagate state machine action error */
    if (MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION ==
        (rm_motor_180_degree_statemachine_event(p_instance_ctrl, MOTOR_180_DEGREE_CTRL_EVENT_STOP) &
         MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION))
    {
        err = FSP_ERR_INVALID_MODE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set error information. Implements @ref motor_api_t::errorSet.
 *
 * @retval FSP_SUCCESS              Successfully set error information.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_ErrorSet (motor_ctrl_t * const p_ctrl, motor_error_t const error)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u2_error_info |= (uint16_t) error;

    /* Propagate state machine action error */
    if (MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION ==
        (rm_motor_180_degree_statemachine_event(p_instance_ctrl, MOTOR_180_DEGREE_CTRL_EVENT_ERROR) &
         MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION))
    {
        err = FSP_ERR_INVALID_MODE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set speed reference[rpm]. Implements @ref motor_api_t::speedSet.
 *
 * @retval FSP_SUCCESS              Successfully set speed reference.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error forwarded from the underlying 180-degree motor control instance.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_SpeedSet (motor_ctrl_t * const p_ctrl, float const speed_rpm)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->f_speed_rpm = speed_rpm;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        err = p_extended_cfg->p_motor_180_control_instance->p_api->speedSet(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl,
            speed_rpm);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get current control status. Implements @ref motor_api_t::statusGet.
 *
 * @retval FSP_SUCCESS              Successfully got current control status.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_POINTER  Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_StatusGet (motor_ctrl_t * const p_ctrl, uint8_t * const p_status)       /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_180_DEGREE_ERROR_RETURN(p_status != NULL, FSP_ERR_INVALID_POINTER);
#endif

    *p_status = (uint8_t) p_instance_ctrl->st_statem.status;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get rotational speed. Implements @ref motor_api_t::speedGet.
 *
 * @retval FSP_SUCCESS              Successfully got rotational speed.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_POINTER  Data received pointer is invalid.
 *
 * @note Also returns any error forwarded from the underlying 180-degree motor control instance.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_SpeedGet (motor_ctrl_t * const p_ctrl, float * const p_speed_rpm)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_180_DEGREE_ERROR_RETURN(p_speed_rpm != NULL, FSP_ERR_INVALID_POINTER);
#endif

    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        err = p_extended_cfg->p_motor_180_control_instance->p_api->speedGet(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl,
            p_speed_rpm);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref motor_api_t::waitStopFlagGet.
 *
 * @retval FSP_SUCCESS              Successfully got wait stop flag.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_POINTER  Data received pointer is invalid.
 *
 * @note Also returns any error forwarded from the underlying 180-degree motor control instance.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_WaitStopFlagGet (motor_ctrl_t * const           p_ctrl,
                                               motor_wait_stop_flag_t * const p_flag_wait_stop)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_180_DEGREE_ERROR_RETURN(p_flag_wait_stop != NULL, FSP_ERR_INVALID_POINTER);
#endif

    motor_180_control_wait_stop_flag_t temp_flag;

    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        err = p_extended_cfg->p_motor_180_control_instance->p_api->waitStopFlagGet(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl,
            &temp_flag);

        if (temp_flag == MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR)
        {
            *p_flag_wait_stop = MOTOR_WAIT_STOP_FLAG_CLEAR;
        }
        else
        {
            *p_flag_wait_stop = MOTOR_WAIT_STOP_FLAG_SET;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Check the occurrence of error. Implements @ref motor_api_t::errorCheck.
 *
 * @retval FSP_SUCCESS              Successfully error checked process.
 * @retval FSP_ERR_ASSERTION        p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_POINTER  Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_ErrorCheck (motor_ctrl_t * const p_ctrl, uint16_t * const p_error)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_instance_ctrl_t * p_instance_ctrl = (motor_180_degree_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DEGREE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DEGREE_ERROR_RETURN(MOTOR_180_DEGREE_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_180_DEGREE_ERROR_RETURN(p_error != NULL, FSP_ERR_INVALID_POINTER);
#endif

    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    float f4_temp_speed = 0.0F;
    motor_180_driver_current_status_t temp_crnt_status;

    temp_crnt_status.iu  = 0.0F;
    temp_crnt_status.iv  = 0.0F;
    temp_crnt_status.iw  = 0.0F;
    temp_crnt_status.vdc = 0.0F;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        p_extended_cfg->p_motor_180_control_instance->p_api->speedGet(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl,
            &f4_temp_speed);

        p_extended_cfg->p_motor_180_control_instance->p_api->currentGet(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl,
            &temp_crnt_status);
    }

    p_instance_ctrl->u2_error_info |= rm_motor_180_degree_error_detect(p_instance_ctrl,
                                                                       temp_crnt_status.iu,
                                                                       temp_crnt_status.iv,
                                                                       temp_crnt_status.iw,
                                                                       temp_crnt_status.vdc,
                                                                       f4_temp_speed);

    *p_error = p_instance_ctrl->u2_error_info;

    if ((uint16_t) MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        /* Capture statemachine return and propagate ACTIONEXCEPTION */
        if (MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION ==
            (rm_motor_180_degree_statemachine_event(p_instance_ctrl, MOTOR_180_DEGREE_CTRL_EVENT_ERROR) &
             MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION))
        {
            err = FSP_ERR_INVALID_MODE;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set position reference. Implements @ref motor_api_t::positionSet.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_PositionSet (motor_ctrl_t * const                      p_ctrl,
                                           motor_speed_position_data_t const * const p_position)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_position);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Get angle reference. Implements @ref motor_api_t::angleGet.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_AngleGet (motor_ctrl_t * const p_ctrl, float * const p_angle_rad)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_angle_rad);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Select using function. Implements @ref motor_api_t::functionSelect.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DEGREE_FunctionSelect (motor_ctrl_t * const p_ctrl, motor_function_select_t const function)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(function);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_DEGREE)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/* For Status Transition **********************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_active
 * Description   : Activates the motor control system and enables PWM output
 * Arguments     : p_ctrl - Pointer to motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static uint8_t rm_motor_180_degree_active (motor_180_degree_instance_ctrl_t * p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        err = p_extended_cfg->p_motor_180_control_instance->p_api->run(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl);
    }

    return (uint8_t) err;
}                                      /* End of function rm_motor_180_degree_active() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_inactive
 * Description   : Deactivates the motor control system and disables PWM output
 * Arguments     : p_ctrl - Pointer to motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static uint8_t rm_motor_180_degree_inactive (motor_180_degree_instance_ctrl_t * p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        err = p_extended_cfg->p_motor_180_control_instance->p_api->stop(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl);
    }

    return (uint8_t) err;
}                                      /* End of function rm_motor_180_degree_inactive() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_nowork
 * Description   : The empty dummy function used to fill the blank in action table
 * Arguments     : p_ctrl  - Pointer to motor control structure
 * Return Value  : Always success (0)
 **********************************************************************************************************************/
static uint8_t rm_motor_180_degree_nowork (motor_180_degree_instance_ctrl_t * p_ctrl)
{
    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        /* Do nothing because it is a dummy function */
    }

    return 0;
}                                      /* End of function rm_motor_180_degree_nowork() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_ctrl_reset
 * Description   : Resets the configurations to default and clear error flags
 * Arguments     : p_ctrl - Pointer to motor control structure
 * Return Value  : The result of action, always success (0)
 **********************************************************************************************************************/
static uint8_t rm_motor_180_degree_ctrl_reset (motor_180_degree_instance_ctrl_t * p_ctrl)
{
    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        p_extended_cfg->p_motor_180_control_instance->p_api->reset(p_extended_cfg->p_motor_180_control_instance->p_ctrl);
    }

    return 0;
}                                      /* End of function rm_motor_180_degree_ctrl_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_error
 * Description   : Executes the post-processing (include stopping the PWM output) when an error has been detected
 * Arguments     : p_ctrl - Pointer to motor control structure
 * Return Value  : The result of action, always success (0)
 **********************************************************************************************************************/
static uint8_t rm_motor_180_degree_error (motor_180_degree_instance_ctrl_t * p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_control_instance)
    {
        /* stop() re-arms flag_wait_stop so the motor is guaranteed to have spun
         * down before the next BOOT attempt (INIT->BOOT requires wait_stop==CLEAR) */
        err = p_extended_cfg->p_motor_180_control_instance->p_api->stop(
            p_extended_cfg->p_motor_180_control_instance->p_ctrl);
    }

    return (uint8_t) err;
}                                      /* End of function rm_motor_180_degree_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_statemachine_init
 * Description   : Initializes state machine for motor drive system
 * Arguments     : p_state_machine - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_degree_statemachine_init (motor_180_degree_statemachine_t * p_state_machine)
{
    rm_motor_180_degree_statemachine_reset(p_state_machine);
}                                      /* End of function rm_motor_180_degree_statemachine_init() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_statemachine_reset
 * Description   : Resets state machine
 * Arguments     : p_state_machine - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_degree_statemachine_reset (motor_180_degree_statemachine_t * p_state_machine)
{
    p_state_machine->status          = MOTOR_180_DEGREE_CTRL_STATUS_STOP;
    p_state_machine->status_next     = MOTOR_180_DEGREE_CTRL_STATUS_STOP;
    p_state_machine->u2_error_status = MOTOR_180_DEGREE_STATEMACHINE_ERROR_NONE;
}                                      /* End of function rm_motor_180_degree_statemachine_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_statemachine_event
 * Description   : Performs state transition and execute corresponding action when specified event happen
 * Arguments     : p_ctrl  - the pointer to the structure of motor control
 *                 u1_event          - the event index to be executed
 *                   MOTOR_180_DEGREE_CTRL_EVENT_STOP    Stop the motor drive system
 *                   MOTOR_180_DEGREE_CTRL_EVENT_RUN     Activate the motor drive system
 *                   MOTOR_180_DEGREE_CTRL_EVENT_ERROR   Throw an error and stop driving
 *                   MOTOR_180_DEGREE_CTRL_EVENT_RESET   Reset the configurations of motor drive system
 * Return Value  : The error flags of the state machine
 *                   BIT0: Event index is out of bound, please check the u1_event
 *                   BIT1: State index is out of bound
 *                   BIT2: Action error (value other than 0 returned from action)
 **********************************************************************************************************************/
static uint16_t rm_motor_180_degree_statemachine_event (motor_180_degree_instance_ctrl_t * p_ctrl,
                                                        motor_180_degree_ctrl_event_t      u1_event)
{
    motor_180_degree_action_t func_action;
    uint8_t action_ret;
    motor_180_degree_ctrl_event_t u1_event_current = u1_event;

    p_ctrl->st_statem.u2_error_status = MOTOR_180_DEGREE_STATEMACHINE_ERROR_NONE;

    /* Check if accessing state transition table out of bound */
    if (MOTOR_180_DEGREE_STATEMACHINE_SIZE_EVENT <= (uint32_t) u1_event_current)
    {
        /* Event is out of bound */
        u1_event_current = MOTOR_180_DEGREE_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.u2_error_status |= MOTOR_180_DEGREE_STATEMACHINE_ERROR_EVENTOUTBOUND;
    }

    if (MOTOR_180_DEGREE_STATEMACHINE_SIZE_STATE <= (uint32_t) p_ctrl->st_statem.status)
    {
        /* State is out of bound */
        u1_event_current                   = MOTOR_180_DEGREE_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.status           = MOTOR_180_DEGREE_CTRL_STATUS_STOP;
        p_ctrl->st_statem.u2_error_status |= MOTOR_180_DEGREE_STATEMACHINE_ERROR_STATEOUTBOUND;
    }

    /*
     * current_event : Event happening
     * status        : Current status
     * status_next   : Status after action executed
     */
    p_ctrl->st_statem.current_event = u1_event_current;
    p_ctrl->st_statem.status_next   =
        motor_180_degree_state_transition_table[u1_event_current][p_ctrl->st_statem.status];

    /* Get action function from action table and execute action */
    func_action = motor_180_degree_action_table[u1_event_current][p_ctrl->st_statem.status];
    action_ret  = func_action(p_ctrl);

    /* If return value is not zero, set the action exception flag */
    if (action_ret != 0U)
    {
        p_ctrl->st_statem.u2_error_status |= MOTOR_180_DEGREE_STATEMACHINE_ERROR_ACTIONEXCEPTION;
    }

    p_ctrl->st_statem.status = p_ctrl->st_statem.status_next;

    return p_ctrl->st_statem.u2_error_status;
}                                      /* End of function rm_motor_180_degree_statemachine_event() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_check_over_speed_error
 * Description   : Checks overspeed error
 * Arguments     : f4_speed - The electrical speed
 *               : f4_speed_limit - The speed threshold of the overspeed error, should be a positive value
 * Return Value  : The overspeed error flag
 **********************************************************************************************************************/
static inline uint16_t rm_motor_180_degree_check_over_speed_error (float f4_speed, float f4_speed_limit)
{
    float    f4_temp0;
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    f4_temp0 = fabsf(f4_speed);
    if (f4_temp0 > f4_speed_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_OVER_SPEED;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_180_degree_check_over_speed_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_check_over_voltage_error
 * Description   : Checks over-voltage error
 * Arguments     : f4_vdc - The actual VDC value [V]
 *               : f4_overvoltage_limit - The threshold voltage[V] of over-voltage error
 * Return Value  : The flag of over-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_180_degree_check_over_voltage_error (float f4_vdc, float f4_overvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    if (f4_vdc > f4_overvoltage_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_OVER_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_180_degree_check_over_voltage_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_check_low_voltage_error
 * Description   : Checks low-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *               : f4_lowvoltage_limit - The threshold voltage[V] of low-voltage error
 * Return Value  : The flag of low-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_180_degree_check_low_voltage_error (float f4_vdc, float f4_lowvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    if (f4_vdc < f4_lowvoltage_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_LOW_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_180_degree_check_low_voltage_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_check_over_current_error
 * Description   : Checks over-current error
 * Arguments     : f4_iu - The actual U-phase current value [A]
 *               : f4_iv - The actual V-phase current value [A]
 *               : f4_iw - The actual W-phase current value [A]
 *               : f4_oc_limit - The threshold current[A] of over-current error
 * Return Value  : The flag of over-current error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_180_degree_check_over_current_error (float f4_iu,
                                                                     float f4_iv,
                                                                     float f4_iw,
                                                                     float f4_oc_limit)
{
    float    f4_temp0 = 0.0F;
    uint16_t u2_temp0 = 0U;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    f4_temp0 = fabsf(f4_iu);
    if (f4_temp0 > f4_oc_limit)
    {
        u2_temp0 = 1U;
    }

    f4_temp0 = fabsf(f4_iv);
    if (f4_temp0 > f4_oc_limit)
    {
        u2_temp0 = 1U;
    }

    f4_temp0 = fabsf(f4_iw);
    if (f4_temp0 > f4_oc_limit)
    {
        u2_temp0 = 1U;
    }

    if (1U == u2_temp0)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_OVER_CURRENT_SW;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_180_degree_check_over_current_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_error_detect
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to motor control structure
 *               : f_iu  - U Phase current
 *               : f_iv  - V Phase current
 *               : f_iw  - W Phase current
 *               : f_vdc - Main line voltage
 *               : f_speed - Motor rotational speed [rpm]
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_motor_180_degree_error_detect (motor_180_degree_instance_ctrl_t * p_ctrl,
                                                  float                              f_iu,
                                                  float                              f_iv,
                                                  float                              f_iw,
                                                  float                              f_vdc,
                                                  float                              f_speed)
{
    uint16_t u2_error_flags = 0U;
    motor_180_control_timeout_error_flag_t u1_temp_to_error_flag;
    motor_180_control_pattern_error_flag_t u1_temp_ptn_error_flag;
    motor_180_control_voltage_ref_t        u1_voltage_ref;

    motor_180_degree_extended_cfg_t const * p_extended_cfg =
        (motor_180_degree_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    motor_180_control_instance_t const * p_motor_180_control_instance = p_extended_cfg->p_motor_180_control_instance;

    /* Over current error check */
    u2_error_flags |=
        rm_motor_180_degree_check_over_current_error(f_iu, f_iv, f_iw, p_extended_cfg->f_overcurrent_limit);

    /* Over voltage error check */
    u2_error_flags |= rm_motor_180_degree_check_over_voltage_error(f_vdc, p_extended_cfg->f_overvoltage_limit);

    /* Low voltage error check */
    u2_error_flags |= rm_motor_180_degree_check_low_voltage_error(f_vdc, p_extended_cfg->f_lowvoltage_limit);

    if (NULL != p_motor_180_control_instance)
    {
        /* Over speed error check */
        p_motor_180_control_instance->p_api->voltageRefGet(p_motor_180_control_instance->p_ctrl, &u1_voltage_ref);
        if (u1_voltage_ref == MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT)
        {
            u2_error_flags |= rm_motor_180_degree_check_over_speed_error(f_speed, p_extended_cfg->f_overspeed_limit);
        }

        /* Timeout error check (undetected zero-cross) */
        p_motor_180_control_instance->p_api->timeoutErrorFlagGet(p_motor_180_control_instance->p_ctrl,
                                                                 &u1_temp_to_error_flag);

        if (MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_SET == u1_temp_to_error_flag)
        {
            if (MOTOR_180_CONTROL_METHOD_SENSORLESS == p_extended_cfg->control_method)
            {
                u2_error_flags |= (uint16_t) MOTOR_ERROR_BEMF_TIMEOUT;
            }
            else
            {
                u2_error_flags |= (uint16_t) MOTOR_ERROR_HALL_TIMEOUT;
            }
        }

        /* BEMF/Hall pattern error check */
        p_motor_180_control_instance->p_api->patternErrorFlagGet(p_motor_180_control_instance->p_ctrl,
                                                                 &u1_temp_ptn_error_flag);

        if (MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_SET == u1_temp_ptn_error_flag)
        {
            if (MOTOR_180_CONTROL_METHOD_SENSORLESS == p_extended_cfg->control_method)
            {
                u2_error_flags |= (uint16_t) MOTOR_ERROR_BEMF_PATTERN;
            }
            else
            {
                u2_error_flags |= (uint16_t) MOTOR_ERROR_HALL_PATTERN;
            }
        }
    }

    return u2_error_flags;
}                                                                                          /* End of function rm_motor_180_degree_error_detect() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_degree_180_control_callback
 * Description   : 180 control callback function (Perform at timer cyclic interrupt)
 * Arguments     : p_args - speed control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_degree_180_control_callback (motor_180_control_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_instance_t                 * p_instance = (motor_instance_t *) p_args->p_context;
    motor_180_degree_instance_ctrl_t * p_ctrl     = (motor_180_degree_instance_ctrl_t *) p_instance->p_ctrl;
    motor_callback_args_t              temp_args_t;

    switch (p_args->event)
    {
        case MOTOR_180_CONTROL_EVENT_ADC_FORWARD:
        {
            /* Invoke the callback function if it is set */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_ADC_FORWARD;
                temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                (p_ctrl->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_180_CONTROL_EVENT_ADC_BACKWARD:
        {
            /* Invoke the callback function if it is set */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_ADC_BACKWARD;
                temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                (p_ctrl->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_180_CONTROL_EVENT_CYCLE_FORWARD:
        {
            /* Invoke the callback function if it is set */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_CYCLE_FORWARD;
                temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                (p_ctrl->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_180_CONTROL_EVENT_CYCLE_BACKWARD:
        {
            /* Invoke the callback function if it is set */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_CYCLE_BACKWARD;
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
}                                      /* End of function rm_motor_180_degree_180_control_callback() */
