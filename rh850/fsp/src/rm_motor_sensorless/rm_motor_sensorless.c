/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include "rm_motor_sensorless.h"       /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_motor_sensorless_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_SENSORLESS_OPEN                                  (0x4D4F544U)

#define MOTOR_SENSORLESS_FLG_CLR                               (0U)
#define MOTOR_SENSORLESS_FLG_SET                               (1U) /* PRQA S 1534 EOF # Advisory R-2.5 */

/* For state machine */
#define MOTOR_SENSORLESS_STATEMACHINE_SIZE_STATE               (3U)
#define MOTOR_SENSORLESS_STATEMACHINE_SIZE_EVENT               (4U)

/* State machine error flags */
#define MOTOR_SENSORLESS_STATEMACHINE_ERROR_NONE               ((uint16_t) 0x00U) /* None error flag */
#define MOTOR_SENSORLESS_STATEMACHINE_ERROR_EVENTOUTBOUND      ((uint16_t) 0x01U) /* The event index is out of bound */
#define MOTOR_SENSORLESS_STATEMACHINE_ERROR_STATEOUTBOUND      ((uint16_t) 0x02U) /* The state index is out of bound */
#define MOTOR_SENSORLESS_STATEMACHINE_ERROR_ACTIONEXCEPTION    ((uint16_t) 0x04U) /* The action function returns failure */

#ifndef MOTOR_SENSORLESS_ERROR_RETURN
 #define  MOTOR_SENSORLESS_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#ifndef MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE
 #define MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE        (0)
#endif

#ifndef MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE
 #define MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE    (0)
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_motor_sensorless_action_return /* PRQA S 1536, 3213 # Advisory R-2.4, Advisory R-2.4 */
{
    MOTOR_SENSORLESS_ACTION_RETURN_OK    = 0U,
    MOTOR_SENSORLESS_ACTION_RETURN_ERROR = 1U
} motor_sensorless_action_return_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/* Speed control <=> Current control interface functions */
#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1)) /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
void rm_motor_sensorless_current_callback(motor_current_callback_args_t * p_args);

#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
void rm_motor_sensorless_hw_enhanced_callback(motor_hw_enhanced_callback_args_t * p_args);

#endif

void rm_motor_sensorless_speed_callback(motor_speed_callback_args_t * p_args);

static uint16_t rm_motor_sensorless_error_check(motor_sensorless_instance_ctrl_t * const p_ctrl, /* PRQA S 1710 EOF # Advisory D-4.5 */
                                                float                                    f_iu,   /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                float                                    f_iv,
                                                float                                    f_iw,
                                                float                                    f_vdc,
                                                float                                    f_speed);
static void rm_motor_sensorless_init_speed_input(motor_speed_input_t * st_input);
static void rm_motor_sensorless_init_speed_output(motor_speed_output_t * st_output);

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
static void rm_motor_sensorless_copy_speed_current(motor_speed_output_t * st_output, motor_current_input_t * st_input);
static void rm_motor_sensorless_copy_current_speed(motor_current_output_t * st_output, motor_speed_input_t * st_input);
static void rm_motor_sensorless_init_current_input(motor_current_input_t * p_input);
static void rm_motor_sensorless_init_current_output(motor_current_output_t * p_output);

#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
static void rm_motor_sensorless_copy_speed_hw_enhanced(motor_speed_output_t      * p_output,
                                                       motor_hw_enhanced_input_t * p_input);
static void rm_motor_sensorless_copy_hw_enhanced_speed(motor_hw_enhanced_output_t * p_output,
                                                       motor_speed_input_t        * p_input);
static void rm_motor_sensorless_init_hw_enhanced_input(motor_hw_enhanced_input_t * p_input);
static void rm_motor_sensorless_init_hw_enhanced_output(motor_hw_enhanced_output_t * p_output);

#endif

/* Action functions */
static motor_sensorless_action_return_t rm_motor_sensorless_active(motor_sensorless_instance_ctrl_t * const p_ctrl);
static motor_sensorless_action_return_t rm_motor_sensorless_inactive(motor_sensorless_instance_ctrl_t * const p_ctrl);
static motor_sensorless_action_return_t rm_motor_sensorless_reset(motor_sensorless_instance_ctrl_t * const p_ctrl);
static motor_sensorless_action_return_t rm_motor_sensorless_error(motor_sensorless_instance_ctrl_t * const p_ctrl);
static motor_sensorless_action_return_t rm_motor_sensorless_nowork(motor_sensorless_instance_ctrl_t * const p_ctrl);

static const motor_sensorless_ctrl_status_t motor_sensorless_state_transition_table[ /* PRQA S 3218 EOF # Advisory R-8.9 */
    MOTOR_SENSORLESS_STATEMACHINE_SIZE_EVENT][
    MOTOR_SENSORLESS_STATEMACHINE_SIZE_STATE] =
{
/* State             0:MOTOR_SENSORLESS_CTRL_STOP, 1:MOTOR_SENSORLESS_CTRL_RUN, 2:MOTOR_SENSORLESS_CTRL_ERROR */
/* Event */
/* 0:EVENT_STOP     */ {MOTOR_SENSORLESS_CTRL_STOP,  MOTOR_SENSORLESS_CTRL_STOP,
                        MOTOR_SENSORLESS_CTRL_ERROR},

/* 1:EVENT_RUN      */ {MOTOR_SENSORLESS_CTRL_RUN,   MOTOR_SENSORLESS_CTRL_RUN,
                        MOTOR_SENSORLESS_CTRL_ERROR},

/* 2:EVENT_ERROR    */ {MOTOR_SENSORLESS_CTRL_ERROR, MOTOR_SENSORLESS_CTRL_ERROR,
                        MOTOR_SENSORLESS_CTRL_ERROR},

/* 3:EVENT_RESET    */ {MOTOR_SENSORLESS_CTRL_STOP,  MOTOR_SENSORLESS_CTRL_ERROR,
                        MOTOR_SENSORLESS_CTRL_STOP},
};

typedef motor_sensorless_action_return_t (* motor_sensorless_action_t)(motor_sensorless_instance_ctrl_t * const p_ctrl);

static const motor_sensorless_action_t motor_sensorless_action_table[MOTOR_SENSORLESS_STATEMACHINE_SIZE_EVENT][
    MOTOR_SENSORLESS_STATEMACHINE_SIZE_STATE] =
{
/* State                0:STOP,                       1:RUN,                        2:ERROR */
/* Event */
/* 0:EVENT_STOP     */ {rm_motor_sensorless_inactive, rm_motor_sensorless_inactive, /* PRQA S 3635 EOF # Advisory R-17.12 */
                        rm_motor_sensorless_nowork},

/* 1:EVENT_RUN      */ {rm_motor_sensorless_active,   rm_motor_sensorless_nowork,
                        rm_motor_sensorless_nowork},

/* 2:EVENT_ERROR    */ {rm_motor_sensorless_error,    rm_motor_sensorless_error,
                        rm_motor_sensorless_nowork},

/* 3:EVENT_RESET    */ {rm_motor_sensorless_reset,    rm_motor_sensorless_error,
                        rm_motor_sensorless_reset},
};

/* State machine functions */
static void     rm_motor_sensorless_statemachine_init(motor_sensorless_statemachine_t * p_state_machine);
static void     rm_motor_sensorless_statemachine_reset(motor_sensorless_statemachine_t * p_state_machine);
static uint32_t rm_motor_sensorless_statemachine_event(motor_sensorless_instance_ctrl_t * const p_ctrl,
                                                       motor_sensorless_ctrl_event_t            u1_event);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_api_t g_motor_on_sensorless = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = RM_MOTOR_SENSORLESS_Open,
    .close           = RM_MOTOR_SENSORLESS_Close,
    .run             = RM_MOTOR_SENSORLESS_Run,
    .stop            = RM_MOTOR_SENSORLESS_Stop,
    .reset           = RM_MOTOR_SENSORLESS_Reset,
    .errorSet        = RM_MOTOR_SENSORLESS_ErrorSet,
    .speedSet        = RM_MOTOR_SENSORLESS_SpeedSet,
    .statusGet       = RM_MOTOR_SENSORLESS_StatusGet,
    .angleGet        = RM_MOTOR_SENSORLESS_AngleGet,
    .speedGet        = RM_MOTOR_SENSORLESS_SpeedGet,
    .errorCheck      = RM_MOTOR_SENSORLESS_ErrorCheck,
    .positionSet     = RM_MOTOR_SENSORLESS_PositionSet,
    .waitStopFlagGet = RM_MOTOR_SENSORLESS_WaitStopFlagGet,
    .functionSelect  = RM_MOTOR_SENSORLESS_FunctionSelect,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSORLESS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configure the MOTOR in register start mode. Implements @ref motor_api_t::open.
 *
 * This function should only be called once as MOTOR configuration registers can only be written to once so subsequent
 * calls will have no effect.
 *
 * @retval FSP_SUCCESS              MOTOR successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_Open (motor_ctrl_t * const p_ctrl, motor_cfg_t const * const p_cfg)           /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */
#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_ASSERTION);

    /* Using modules' instance check */
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_cfg->p_motor_speed_instance, FSP_ERR_ASSERTION);
#endif

    motor_sensorless_extended_cfg_t const * p_extended_cfg = (motor_sensorless_extended_cfg_t const *) p_cfg->p_extend;
#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    MOTOR_SENSORLESS_ERROR_RETURN(((NULL != p_cfg->p_motor_current_instance) &&
                                   (MOTOR_SENSORLESS_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type)) ||
                                  ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
                                   (MOTOR_SENSORLESS_PROCCESSING_TYPE_HARDWARE_ENHANCED ==
                                    p_extended_cfg->processing_type)),
                                  FSP_ERR_ASSERTION);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    if ((NULL != p_cfg->p_motor_current_instance) &&
        (MOTOR_SENSORLESS_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type))
    {
        rm_motor_sensorless_init_current_input(&(p_instance_ctrl->st_current_input));
        rm_motor_sensorless_init_current_output(&(p_instance_ctrl->st_current_output));

        err = p_cfg->p_motor_current_instance->p_api->open(p_cfg->p_motor_current_instance->p_ctrl,
                                                           p_cfg->p_motor_current_instance->p_cfg);
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    if ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
        (MOTOR_SENSORLESS_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type))
    {
        if (FSP_SUCCESS == err)
        {
            rm_motor_sensorless_init_hw_enhanced_input(&(p_instance_ctrl->st_hw_enhanced_input));
            rm_motor_sensorless_init_hw_enhanced_output(&(p_instance_ctrl->st_hw_enhanced_output));

            err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->open(
                p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl,
                p_extended_cfg->p_motor_hw_enhanced_instance->p_cfg);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_motor_speed_instance)
        {
            err = p_cfg->p_motor_speed_instance->p_api->open(p_cfg->p_motor_speed_instance->p_ctrl,
                                                             p_cfg->p_motor_speed_instance->p_cfg);
        }
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->u2_error_info = (uint16_t) MOTOR_ERROR_NONE;

        rm_motor_sensorless_statemachine_init(&(p_instance_ctrl->st_statem));

        rm_motor_sensorless_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_motor_sensorless_init_speed_output(&(p_instance_ctrl->st_speed_output));

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_SENSORLESS_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Motor Sensorless Control block. Implements @ref motor_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_Close (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Using modules' instance check */
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance, FSP_ERR_ASSERTION);
#endif

    motor_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_extended_cfg, FSP_ERR_ASSERTION);
    MOTOR_SENSORLESS_ERROR_RETURN(((NULL != p_instance_ctrl->p_cfg->p_motor_current_instance) &&
                                   (MOTOR_SENSORLESS_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type)) ||
                                  ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
                                   (MOTOR_SENSORLESS_PROCCESSING_TYPE_HARDWARE_ENHANCED ==
                                    p_extended_cfg->processing_type)),
                                  FSP_ERR_ASSERTION);
#endif

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    if ((NULL != p_instance_ctrl->p_cfg->p_motor_current_instance) &&
        (MOTOR_SENSORLESS_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type))
    {
        err = p_instance_ctrl->p_cfg->p_motor_current_instance->p_api->close(
            p_instance_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
        rm_motor_sensorless_init_current_input(&(p_instance_ctrl->st_current_input));
        rm_motor_sensorless_init_current_output(&(p_instance_ctrl->st_current_output));
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    if ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
        (MOTOR_SENSORLESS_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type))
    {
        err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->close(
            p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl);

        rm_motor_sensorless_init_hw_enhanced_input(&(p_instance_ctrl->st_hw_enhanced_input));
        rm_motor_sensorless_init_hw_enhanced_output(&(p_instance_ctrl->st_hw_enhanced_output));
    }
#endif

    /* Close using modules */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance)
        {
            err = p_instance_ctrl->p_cfg->p_motor_speed_instance->p_api->close(
                p_instance_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);
            rm_motor_sensorless_init_speed_input(&(p_instance_ctrl->st_speed_input));
            rm_motor_sensorless_init_speed_output(&(p_instance_ctrl->st_speed_output));
        }
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = 0U;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset Motor Sensorless Control block. Implements @ref motor_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_Reset (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

    /* Reset is valid only at "error" status */
    if ((uint16_t) MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        (void) rm_motor_sensorless_statemachine_event(p_instance_ctrl, MOTOR_SENSORLESS_CTRL_EVENT_RESET);

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == 1)
        if ((NULL != p_instance_ctrl->p_cfg->p_motor_current_instance) &&
            (MOTOR_SENSORLESS_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type))
        {
            rm_motor_sensorless_init_current_input(&(p_instance_ctrl->st_current_input));
            rm_motor_sensorless_init_current_output(&(p_instance_ctrl->st_current_output));
        }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
        if ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
            (MOTOR_SENSORLESS_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type))
        {
            rm_motor_sensorless_init_hw_enhanced_input(&(p_instance_ctrl->st_hw_enhanced_input));
            rm_motor_sensorless_init_hw_enhanced_output(&(p_instance_ctrl->st_hw_enhanced_output));
        }
#endif

        rm_motor_sensorless_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_motor_sensorless_init_speed_output(&(p_instance_ctrl->st_speed_output));

        /* Clear error information */
        p_instance_ctrl->u2_error_info = (uint16_t) MOTOR_ERROR_NONE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Run Motor (Start motor rotation). Implements @ref motor_api_t::run.
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_Run (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    (void) rm_motor_sensorless_statemachine_event(p_instance_ctrl, MOTOR_SENSORLESS_CTRL_EVENT_RUN);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Stop Motor (Stop motor rotation). Implements @ref motor_api_t::stop.
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_Stop (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    (void) rm_motor_sensorless_statemachine_event(p_instance_ctrl, MOTOR_SENSORLESS_CTRL_EVENT_STOP);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set error information. Implements @ref motor_api_t::errorSet.
 *
 * @retval FSP_SUCCESS              Successfully set error information.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_ErrorSet (motor_ctrl_t * const p_ctrl, motor_error_t const error)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u2_error_info |= (uint16_t) error;
    (void) rm_motor_sensorless_statemachine_event(p_instance_ctrl, MOTOR_SENSORLESS_CTRL_EVENT_ERROR);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set speed reference[rpm]. Implements @ref motor_api_t::speedSet.
 *
 * @retval FSP_SUCCESS              Successfully set speed reference.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_SpeedSet (motor_ctrl_t * const p_ctrl, float const speed_rpm)                 /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_instance_ctrl->p_cfg->p_motor_speed_instance->p_api->speedReferenceSet(
            p_instance_ctrl->p_cfg->p_motor_speed_instance->p_ctrl,
            speed_rpm);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get current control status. Implements @ref motor_api_t::statusGet.
 *
 * @retval FSP_SUCCESS              Successfully got current control status.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_StatusGet (motor_ctrl_t * const p_ctrl, uint8_t * const p_status)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_status, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_status = (uint8_t) (p_instance_ctrl->st_statem.u1_status);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get current rotor angle. Implements @ref motor_api_t::angleGet.
 *
 * @retval FSP_SUCCESS              Successfully got current rotor angle.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_AngleGet (motor_ctrl_t * const p_ctrl, float * const p_angle_rad)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_angle_rad, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_motor_current_instance;
    motor_current_output_t temp_current_output;
    temp_current_output.f_rotor_angle = 0.0F;
    if (NULL != p_current_instance)
    {
        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);
        if (FSP_SUCCESS == err)
        {
            *p_angle_rad = temp_current_output.f_rotor_angle;
        }
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_hw_enhanced_output_t temp_hw_enhanced_output;
    temp_hw_enhanced_output.f_rotor_angle = 0.0F;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        err = p_extended->p_motor_hw_enhanced_instance->p_api->parameterGet(
            p_extended->p_motor_hw_enhanced_instance->p_ctrl,
            &temp_hw_enhanced_output);
        if (FSP_SUCCESS == err)
        {
            *p_angle_rad = temp_hw_enhanced_output.f_rotor_angle;
        }
    }
#endif

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get rotational speed. Implements @ref motor_api_t::speedGet.
 *
 * @retval FSP_SUCCESS              Successfully got rotational speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_SpeedGet (motor_ctrl_t * const p_ctrl, float * const p_speed_rpm)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_speed_rpm, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    motor_current_output_t temp_current_output;
    temp_current_output.f_speed_rpm = 0.0F;
    motor_current_instance_t const * p_current_instance = p_instance_ctrl->p_cfg->p_motor_current_instance;

    if (NULL != p_current_instance)
    {
        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);
        if (FSP_SUCCESS == err)
        {
            *p_speed_rpm = temp_current_output.f_speed_rpm;
        }
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_hw_enhanced_output_t temp_hw_enhanced_output;
    temp_hw_enhanced_output.f_speed_rpm = 0.0F;
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        err = p_extended->p_motor_hw_enhanced_instance->p_api->speedGet(
            p_extended->p_motor_hw_enhanced_instance->p_ctrl,
            &temp_hw_enhanced_output.f_speed_rpm);
        if (FSP_SUCCESS == err)
        {
            *p_speed_rpm = temp_hw_enhanced_output.f_speed_rpm;
        }
    }
#endif

    return err;
}

/*******************************************************************************************************************//**
 * @brief Check the occurrence of Error. Implements @ref motor_api_t::errorCheck.
 *
 * @retval FSP_SUCCESS              Successfully error checked process.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_ErrorCheck (motor_ctrl_t * const p_ctrl, uint16_t * const p_error)
{
    fsp_err_t err = FSP_ERR_ASSERTION;
    motor_sensorless_instance_ctrl_t * const p_instance_ctrl = (motor_sensorless_instance_ctrl_t *) p_ctrl;

#if MOTOR_SENSORLESS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_SENSORLESS_ERROR_RETURN(MOTOR_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_SENSORLESS_ERROR_RETURN(NULL != p_error, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_motor_current_instance;
    motor_current_output_t     temp_current_output;
    motor_driver_current_get_t temp_crnt_get;
    temp_crnt_get.vdc = 0.0F;
    float temp_iu = 0.0F;
    float temp_iv = 0.0F;
    float temp_iw = 0.0F;

    if (NULL != p_current_instance)
    {
        motor_driver_instance_t const * p_driver_instance =
            p_instance_ctrl->p_cfg->p_motor_current_instance->p_cfg->p_motor_driver_instance;
        motor_current_instance_ctrl_t * const p_current_instance_ctrl =
            (motor_current_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_current_instance->p_ctrl;
        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);
        if (FSP_SUCCESS == err)
        {
            if (NULL != p_driver_instance)
            {
                err = p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_crnt_get);
                if (MOTOR_SENSORLESS_FLG_SET == p_current_instance_ctrl->u1_flag_crnt_offset)
                {
                    temp_iu = temp_crnt_get.iu;
                    temp_iw = temp_crnt_get.iw;
                    temp_iv = -(temp_iu + temp_iw);
                }

                p_instance_ctrl->u2_error_info |=
                    rm_motor_sensorless_error_check(p_instance_ctrl,
                                                    temp_iu,
                                                    temp_iv,
                                                    temp_iw,
                                                    temp_crnt_get.vdc,
                                                    temp_current_output.f_speed_rpm);
                *p_error = p_instance_ctrl->u2_error_info;
            }
        }
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_hw_enhanced_output_t temp_hw_enhanced_output;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        err = p_extended->p_motor_hw_enhanced_instance->p_api->parameterGet(
            p_extended->p_motor_hw_enhanced_instance->p_ctrl,
            &temp_hw_enhanced_output);
        if (FSP_SUCCESS == err)
        {
            p_instance_ctrl->u2_error_info |=
                rm_motor_sensorless_error_check(p_instance_ctrl,
                                                temp_hw_enhanced_output.f_iu,
                                                temp_hw_enhanced_output.f_iv,
                                                temp_hw_enhanced_output.f_iw,
                                                temp_hw_enhanced_output.f_vbus,
                                                temp_hw_enhanced_output.f_speed_rpm);

            *p_error = p_instance_ctrl->u2_error_info;
        }
    }
#endif

    if (FSP_ERR_ASSERTION == err)
    {
        (void) rm_motor_sensorless_statemachine_event(p_instance_ctrl, MOTOR_SENSORLESS_CTRL_EVENT_STOP);
    }
    else if ((uint16_t) MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        (void) rm_motor_sensorless_statemachine_event(p_instance_ctrl, MOTOR_SENSORLESS_CTRL_EVENT_ERROR);
    }
    else
    {
        /* Do nothing */
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set position reference. Implements @ref motor_api_t::positionSet.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_PositionSet (motor_ctrl_t * const                      p_ctrl,
                                           motor_speed_position_data_t const * const p_position)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_position);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref motor_api_t::waitStopFlagGet.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_WaitStopFlagGet (motor_ctrl_t * const p_ctrl, motor_wait_stop_flag_t * const p_flag)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_flag);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Select function. Implements @ref motor_api_t::functionSelect.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSORLESS_FunctionSelect (motor_ctrl_t * const p_ctrl, motor_function_select_t const function)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(function);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSORLESS)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private functions
 **********************************************************************************************************************/

/*****  For status transition *****/

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_active
 * Description   : Activates the motor control system and enables PWM output
 * Arguments     : p_ctrl  - Pointer to Sensorless Motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static motor_sensorless_action_return_t rm_motor_sensorless_active (motor_sensorless_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_action_return_t ret = MOTOR_SENSORLESS_ACTION_RETURN_OK;
    if (NULL != p_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_motor_speed_instance->p_api->run(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);
    }

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
    {
        err = p_ctrl->p_cfg->p_motor_current_instance->p_api->run(p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        err = p_extended->p_motor_hw_enhanced_instance->p_api->run(p_extended->p_motor_hw_enhanced_instance->p_ctrl);
    }
#endif

    if (err != FSP_SUCCESS)
    {
        ret = MOTOR_SENSORLESS_ACTION_RETURN_ERROR;
    }

    return ret;
}                                      /* End of function rm_motor_sensorless_active */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_inactive
 * Description   : Deactivates the motor control system and disables PWM output
 * Arguments     : p_ctrl  - Pointer to Sensorless Motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static motor_sensorless_action_return_t rm_motor_sensorless_inactive (motor_sensorless_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensorless_action_return_t ret = MOTOR_SENSORLESS_ACTION_RETURN_OK;
    if (NULL != p_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_motor_speed_instance->p_api->reset(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);
    }

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
    {
        err = p_ctrl->p_cfg->p_motor_current_instance->p_api->reset(p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        err = p_extended->p_motor_hw_enhanced_instance->p_api->reset(p_extended->p_motor_hw_enhanced_instance->p_ctrl);
    }
#endif

    if (err != FSP_SUCCESS)
    {
        ret = MOTOR_SENSORLESS_ACTION_RETURN_ERROR;
    }

    return ret;
}                                      /* End of function rm_motor_sensorless_inactive */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_nowork
 * Description   : The empty dummy function used to fill the blank in action table
 * Arguments     : p_ctrl  - Pointer to Sensorless Motor control structure
 * Return Value  : Always success (0)
 **********************************************************************************************************************/
static motor_sensorless_action_return_t rm_motor_sensorless_nowork (motor_sensorless_instance_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return MOTOR_SENSORLESS_ACTION_RETURN_OK;
}                                      /* End of function rm_motor_sensorless_nowork */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_reset
 * Description   : Resets the configurations to default and clear error flags
 * Arguments     : p_ctrl  - Pointer to Sensorless Motor control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static motor_sensorless_action_return_t rm_motor_sensorless_reset (motor_sensorless_instance_ctrl_t * const p_ctrl)
{
    if (NULL != p_ctrl->p_cfg->p_motor_speed_instance)
    {
        p_ctrl->p_cfg->p_motor_speed_instance->p_api->reset(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);
    }

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
    {
        p_ctrl->p_cfg->p_motor_current_instance->p_api->reset(p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        p_extended->p_motor_hw_enhanced_instance->p_api->reset(p_extended->p_motor_hw_enhanced_instance->p_ctrl);
    }
#endif

    return MOTOR_SENSORLESS_ACTION_RETURN_OK;
}                                      /* End of function rm_motor_sensorless_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_error
 * Description   : Executes the post-processing (include stopping the PWM output) when an error has been detected
 * Arguments     : p_ctrl  - Pointer to Sensorless Motor control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static motor_sensorless_action_return_t rm_motor_sensorless_error (motor_sensorless_instance_ctrl_t * const p_ctrl)
{
    if (NULL != p_ctrl->p_cfg->p_motor_speed_instance)
    {
        p_ctrl->p_cfg->p_motor_speed_instance->p_api->reset(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);
    }

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))
    if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
    {
        p_ctrl->p_cfg->p_motor_current_instance->p_api->reset(p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
    }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
    motor_sensorless_extended_cfg_t const * p_extended =
        (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    if (NULL != p_extended->p_motor_hw_enhanced_instance)
    {
        p_extended->p_motor_hw_enhanced_instance->p_api->reset(p_extended->p_motor_hw_enhanced_instance->p_ctrl);
    }
#endif

    return MOTOR_SENSORLESS_ACTION_RETURN_OK;
}                                      /* End of function mtr_act_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_statemachine_init
 * Description   : Initializes state machine for motor drive system
 * Arguments     : p_state_machine   - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_statemachine_init (motor_sensorless_statemachine_t * p_state_machine)
{
    rm_motor_sensorless_statemachine_reset(p_state_machine);
}                                      /* End of function rm_motor_sensorless_statemachine_init */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_statemachine_reset
 * Description   : Resets state machine
 * Arguments     : p_state_machine   - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_statemachine_reset (motor_sensorless_statemachine_t * p_state_machine)
{
    p_state_machine->u1_status       = MOTOR_SENSORLESS_CTRL_STOP;
    p_state_machine->u1_status_next  = MOTOR_SENSORLESS_CTRL_STOP;
    p_state_machine->u2_error_status = (uint16_t) MOTOR_SENSORLESS_STATEMACHINE_ERROR_NONE;
}                                      /* End of function rm_motor_sensorless_statemachine_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_statemachine_event
 * Description   : Performs state transition and execute corresponding action when
 *                 specified event happen
 * Arguments     : p_ctrl  - the pointer to the structure of motor sensorless control
 *                 u1_event          - the event index to be executed
 *                   MOTOR_SENSORLESS_CTRL_EVENT_STOP    Stop the motor drive system
 *                   MOTOR_SENSORLESS_CTRL_EVENT_RUN     Activate the motor drive system
 *                   MOTOR_SENSORLESS_CTRL_EVENT_ERROR   Throw an error and stop driving
 *                   MOTOR_SENSORLESS_CTRL_EVENT_RESET   Reset the configurations of motor drive system
 * Return Value  : The error flags of the state machine
 *                   BIT0: Event index is out of bound, please check the u1_event
 *                   BIT1: State index is out of bound
 *                   BIT2: Action error (value other than 0 returned from action)
 **********************************************************************************************************************/
static uint32_t rm_motor_sensorless_statemachine_event (motor_sensorless_instance_ctrl_t * const p_ctrl,
                                                        motor_sensorless_ctrl_event_t            u1_event)
{
    motor_sensorless_action_t        func_action;
    motor_sensorless_action_return_t action_ret;
    motor_sensorless_ctrl_event_t    u1_event_val = u1_event;
    p_ctrl->st_statem.u2_error_status = (uint16_t) MOTOR_SENSORLESS_STATEMACHINE_ERROR_NONE;

    /* Check if accessing state transition table out of bound */
    if (MOTOR_SENSORLESS_STATEMACHINE_SIZE_EVENT <= (uint8_t) u1_event_val)
    {
        /* Event is out of bound */
        u1_event_val = MOTOR_SENSORLESS_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) MOTOR_SENSORLESS_STATEMACHINE_ERROR_EVENTOUTBOUND);
    }

    if (MOTOR_SENSORLESS_STATEMACHINE_SIZE_STATE <= (uint8_t) p_ctrl->st_statem.u1_status)
    {
        /* State is out of bound */
        u1_event_val                      = MOTOR_SENSORLESS_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.u1_status       = MOTOR_SENSORLESS_CTRL_STOP;
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) MOTOR_SENSORLESS_STATEMACHINE_ERROR_STATEOUTBOUND);
    }

    /*
     * u1_current_event : Event happening
     * u1_status        : Current status
     * u1_status_next   : Status after action executed
     */
    p_ctrl->st_statem.u1_current_event = u1_event_val;
    p_ctrl->st_statem.u1_status_next   =
        (motor_sensorless_ctrl_status_t) (motor_sensorless_state_transition_table[u1_event_val][p_ctrl->st_statem.
                                                                                                u1_status]);

    /* Get action function from action table and execute action */
    func_action = motor_sensorless_action_table[u1_event_val][p_ctrl->st_statem.u1_status];
    action_ret  = func_action(p_ctrl);

    /* If return value is not zero, set the action exception flag */
    if (action_ret != MOTOR_SENSORLESS_ACTION_RETURN_OK)
    {
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) MOTOR_SENSORLESS_STATEMACHINE_ERROR_ACTIONEXCEPTION);
    }

    p_ctrl->st_statem.u1_status = p_ctrl->st_statem.u1_status_next;

    return (uint32_t) p_ctrl->st_statem.u2_error_status;
}                                      /* End of function rm_motor_sensorless_statemachine_event */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_check_over_speed_error
 * Description   : Checks over-speed error
 * Arguments     : f4_speed - The electrical speed
 *                 f4_speed_limit - The speed threshold of the over-speed error, should be a positive value
 * Return Value  : The over-speed error flag
 **********************************************************************************************************************/
static inline uint16_t rm_motor_sensorless_check_over_speed_error (float f4_speed, float f4_speed_limit)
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
}                                      /* End of function rm_motor_sensorless_check_over_speed_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_check_over_voltage_error
 * Description   : Checks over-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *                f4_overvoltage_limit - The threshold voltage[V] of over-voltage error
 * Return Value  : The flag of over-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_sensorless_check_over_voltage_error (float f4_vdc, float f4_overvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    if (f4_vdc > f4_overvoltage_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_OVER_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_sensorless_check_over_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_check_low_voltage_error
 * Description   : Checks low-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *                f4_lowvoltage_limit - The threshold voltage[V] of low-voltage error
 * Return Value  : The flag of low-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_sensorless_check_low_voltage_error (float f4_vdc, float f4_lowvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    if (f4_vdc < f4_lowvoltage_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_LOW_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_sensorless_check_low_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_check_over_current_error
 * Description   : Checks over-current error
 * Arguments     : f4_iu - The actual U-phase current value [A]
 *                f4_iv - The actual V-phase current value [A]
 *                f4_iw - The actual W-phase current value [A]
 *                f4_oc_limit - The threshold current[A] of over-current error
 * Return Value  : The flag of over-current error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_sensorless_check_over_current_error (float f4_iu,
                                                                     float f4_iv,
                                                                     float f4_iw,
                                                                     float f4_oc_limit)
{
    float    f4_temp0 = 0.0F;
    uint16_t u2_temp0 = 0U;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE; /* Initialize */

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
}                                      /* End of function rm_motor_sensorless_check_over_current_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_error_check
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to Sensorless Motor Control Structure
 *               : f_iu  - U Phase current
 *               : f_iv  - V Phase current
 *               : f_iw  - W Phase current
 *               : f_vdc - Main Line Voltage
 *               : f_speed - Motor Rotational Speed [rpm]
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_motor_sensorless_error_check (motor_sensorless_instance_ctrl_t * const p_ctrl,
                                                 float                                    f_iu,
                                                 float                                    f_iv,
                                                 float                                    f_iw,
                                                 float                                    f_vdc,
                                                 float                                    f_speed)
{
    uint16_t u2_error_flags = 0U;
    motor_sensorless_extended_cfg_t const * p_extended_cfg =
        (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    /* Over current error check */
    u2_error_flags |=
        rm_motor_sensorless_check_over_current_error(f_iu, f_iv, f_iw, p_extended_cfg->f_overcurrent_limit);

    /* Over voltage error check */
    u2_error_flags |= rm_motor_sensorless_check_over_voltage_error(f_vdc, p_extended_cfg->f_overvoltage_limit);

    /* Low voltage error check */
    u2_error_flags |= rm_motor_sensorless_check_low_voltage_error(f_vdc, p_extended_cfg->f_lowvoltage_limit);

    /* Over speed error check */
    u2_error_flags |= rm_motor_sensorless_check_over_speed_error(f_speed, p_extended_cfg->f_overspeed_limit);

    return u2_error_flags;
}                                      /* End of function rm_motor_sensorless_error_check */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_init_speed_input
 * Description   : Initialize speed control input data(structure)
 * Arguments     : st_input - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_init_speed_input (motor_speed_input_t * st_input)
{
    st_input->f_id            = 0.0F;
    st_input->f_iq            = 0.0F;
    st_input->f_vamax         = 0.0F;
    st_input->f_speed_rad     = 0.0F;
    st_input->f_ed            = 0.0F;
    st_input->f_eq            = 0.0F;
    st_input->f_phase_err_rad = 0.0F;

    st_input->u1_flag_get_iref = MOTOR_SENSORLESS_FLG_CLR;
}                                      /* End of function rm_motor_sensorless_init_speed_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_init_speed_output
 * Description   : Initialize speed control output data(structure)
 * Arguments     : st_output - Pointer to the structure of Speed Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_init_speed_output (motor_speed_output_t * st_output)
{
    st_output->f_id_ref             = 0.0F;
    st_output->f_iq_ref             = 0.0F;
    st_output->f_ref_speed_rad_ctrl = 0.0F;
    st_output->f_damp_comp_speed    = 0.0F;

    st_output->u1_flag_pi = MOTOR_SENSORLESS_FLG_CLR;
}                                      /* End of function rm_motor_sensorless_init_speed_output */

#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_copy_speed_current
 * Description   : Copy speed output data to current input data
 * Arguments     : st_output - Pointer to the structure of Speed Control output
 *                 st_input  - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_copy_speed_current (motor_speed_output_t * st_output, motor_current_input_t * st_input)
{
    st_input->f_id_ref             = st_output->f_id_ref;
    st_input->f_iq_ref             = st_output->f_iq_ref;
    st_input->f_ref_speed_rad_ctrl = st_output->f_ref_speed_rad_ctrl;
    st_input->f_damp_comp_speed    = st_output->f_damp_comp_speed;
    st_input->u1_flag_pi           = st_output->u1_flag_pi;
}                                      /* End of function rm_motor_sensorless_copy_speed_current */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_copy_current_speed
 * Description   : Copy current output data to speed input data
 * Arguments     : st_output - Pointer to the structure of Current Control output
 *                 st_input  - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_copy_current_speed (motor_current_output_t * st_output, motor_speed_input_t * st_input)
{
    st_input->f_id             = st_output->f_id;
    st_input->f_iq             = st_output->f_iq;
    st_input->f_vamax          = st_output->f_vamax;
    st_input->f_speed_rad      = st_output->f_speed_rad;
    st_input->f_ed             = st_output->f_ed;
    st_input->f_eq             = st_output->f_eq;
    st_input->f_phase_err_rad  = st_output->f_phase_err_rad;
    st_input->u1_flag_get_iref = st_output->u1_flag_get_iref;
}                                      /* End of function rm_motor_sensorless_copy_current_speed */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_init_current_input
 * Description   : Initialize current control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_init_current_input (motor_current_input_t * p_input)
{
    p_input->f_id_ref = 0.0F;
    p_input->f_iq_ref = 0.0F;

    p_input->f_ref_speed_rad_ctrl = 0.0F;
    p_input->f_damp_comp_speed    = 0.0F;

    p_input->u1_flag_pi = MOTOR_SENSORLESS_FLG_CLR;
}                                      /* End of function rm_motor_sensorless_init_current_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_init_current_output
 * Description   : Initialize current control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_init_current_output (motor_current_output_t * p_output)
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

    p_output->u1_flag_get_iref = MOTOR_SENSORLESS_FLG_CLR;

 #ifdef BSP_OVERRIDE_MOTOR_CURRENT_OUTPUT_T
    p_output->f4_angle_offset = 0.0F;
 #endif

    /* Sensorless interface */
    p_output->u1_adjust_status     = (uint8_t) MOTOR_SENSORLESS_FLG_CLR;
    p_output->u1_adjust_count_full = 0U;
    p_output->u1_adjust_mode       = 0U;
}                                      /* End of function rm_motor_sensorless_init_current_output */

/*****  Callback function *****/

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_current_callback
 * Description   : Set speed control output data(structure) into current control
 * Arguments     : p_args - current control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_sensorless_current_callback (motor_current_callback_args_t * p_args) /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
{
    motor_instance_t const                 * p_instance = (motor_instance_t const *) p_args->p_context;
    motor_sensorless_instance_ctrl_t * const p_ctrl     = (motor_sensorless_instance_ctrl_t *) p_instance->p_ctrl;
    motor_callback_args_t temp_args_t;

    switch (p_args->event)
    {
        case MOTOR_CURRENT_EVENT_FORWARD:
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_CURRENT_FORWARD;
                temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                (p_ctrl->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_CURRENT_EVENT_DATA_SET:
        {
            rm_motor_sensorless_copy_speed_current(&(p_ctrl->st_speed_output), &(p_ctrl->st_current_input));
            if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
            {
                p_ctrl->p_cfg->p_motor_current_instance->p_api->parameterSet(
                    p_ctrl->p_cfg->p_motor_current_instance->p_ctrl,
                    &(p_ctrl->st_current_input));
            }

            break;
        }

        case MOTOR_CURRENT_EVENT_BACKWARD:
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_CURRENT_BACKWARD;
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
}                                      /* End of function rm_motor_sensorless_current_callback */

#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_copy_speed_hw_enhanced
 * Description   : Copy speed output data to hw enhanced input data (Copy Speed -> hw enhanced)
 * Arguments     : p_output - Pointer to the structure of Speed Control output
 *                 p_input  - Pointer to the structure of hw enhanced Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_copy_speed_hw_enhanced (motor_speed_output_t      * p_output,
                                                        motor_hw_enhanced_input_t * p_input)
{
    p_input->f_id_ref             = p_output->f_id_ref;
    p_input->f_iq_ref             = p_output->f_iq_ref;
    p_input->f_ref_speed_rad_ctrl = p_output->f_ref_speed_rad_ctrl;
    p_input->f_damp_comp_speed    = p_output->f_damp_comp_speed;
    p_input->u1_flag_pi           = p_output->u1_flag_pi;
}                                      /* End of function rm_motor_sensorless_copy_speed_hw_enhanced */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_copy_hw_enhanced_speed
 * Description   : Copy hw_enhanced output data to speed input data (Copy hw enhanced -> Speed)
 * Arguments     : p_output - Pointer to the structure of hw enhanced Control output
 *                 p_input  - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_copy_hw_enhanced_speed (motor_hw_enhanced_output_t * p_output,
                                                        motor_speed_input_t        * p_input)
{
    p_input->f_id             = p_output->f_id;
    p_input->f_iq             = p_output->f_iq;
    p_input->f_speed_rad      = p_output->f_speed_rad;
    p_input->f_ed             = p_output->f_ed;
    p_input->f_eq             = p_output->f_eq;
    p_input->f_phase_err_rad  = p_output->f_phase_err_rad;
    p_input->u1_flag_get_iref = p_output->u1_flag_get_iref;

    p_input->f_position_rad       = p_output->f_position_rad;
    p_input->u1_adjust_status     = (uint8_t) p_output->e_adjust_status;
    p_input->u1_adjust_count_full = p_output->u1_adjust_count_full;
}                                      /* End of function rm_motor_sensorless_copy_hw_enhanced_speed */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_init_hw_enhanced_input
 * Description   : Initialize hw enhanced control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Hw Enhanced Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_init_hw_enhanced_input (motor_hw_enhanced_input_t * p_input)
{
    p_input->f_id_ref = 0.0F;
    p_input->f_iq_ref = 0.0F;

    p_input->f_ref_speed_rad_ctrl = 0.0F;
    p_input->f_damp_comp_speed    = 0.0F;

    p_input->u1_flag_pi = MOTOR_SENSORLESS_FLG_CLR;
}                                      /* End of function rm_motor_sensorless_init_hw_enhanced_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_init_hw_enhanced_output
 * Description   : Initialize hw enhanced control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Hw Enhanced Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_sensorless_init_hw_enhanced_output (motor_hw_enhanced_output_t * p_output)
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
}                                      /* End of function rm_motor_sensorless_init_hw_enhanced_output */

/*****  Callback function *****/

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_hw_enhanced_callback
 * Description   : Set speed control output data(structure) into current control
 * Arguments     : p_args - current control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_sensorless_hw_enhanced_callback (motor_hw_enhanced_callback_args_t * p_args)
{
    motor_instance_t const * p_instance = (motor_instance_t const *) p_args->p_context;
    if (NULL != p_instance)
    {
        motor_sensorless_instance_ctrl_t * const p_ctrl = (motor_sensorless_instance_ctrl_t *) p_instance->p_ctrl;
        motor_callback_args_t temp_args_t;
        motor_sensorless_extended_cfg_t const * p_extended =
            (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
        switch (p_args->event)
        {
            case MOTOR_HW_ENHANCED_EVENT_FORWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = MOTOR_CALLBACK_EVENT_HW_ENHANCED_FORWARD;
                    temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                    (p_ctrl->p_cfg->p_callback)(&temp_args_t);
                }

                break;
            }

            case MOTOR_HW_ENHANCED_EVENT_DATA_SET:
            {
                rm_motor_sensorless_copy_speed_hw_enhanced(&(p_ctrl->st_speed_output), &(p_ctrl->st_hw_enhanced_input));
                if (NULL != p_extended->p_motor_hw_enhanced_instance)
                {
                    p_extended->p_motor_hw_enhanced_instance->p_api->parameterSet(
                        p_extended->p_motor_hw_enhanced_instance->p_ctrl,
                        &(p_ctrl->st_hw_enhanced_input));
                }

                break;
            }

            case MOTOR_HW_ENHANCED_EVENT_BACKWARD:
            {
                /* Invoke the callback function if it is set. */
                if (NULL != p_ctrl->p_cfg->p_callback)
                {
                    temp_args_t.event     = MOTOR_CALLBACK_EVENT_HW_ENHANCED_BACKWARD;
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
}                                      /* End of function rm_motor_sensorless_hw_enhanced_callback */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_sensorless_speed_callback
 * Description   : Speed Control Callback function (Perform at timer cyclic interrupt)
 * Arguments     : p_args - speed control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_sensorless_speed_callback (motor_speed_callback_args_t * p_args)
{
    motor_instance_t const                 * p_instance = (motor_instance_t const *) p_args->p_context;
    motor_sensorless_instance_ctrl_t * const p_ctrl     = (motor_sensorless_instance_ctrl_t *) p_instance->p_ctrl;
    motor_callback_args_t temp_args_t;

    switch (p_args->event)
    {
        case MOTOR_SPEED_EVENT_FORWARD:
        {
#if (MOTOR_SENSORLESS_CFG_CURRENT_SUPPORT_ENABLE == (1))

            /* Get speed control input data from current control */
            if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
            {
                p_ctrl->p_cfg->p_motor_current_instance->p_api->parameterGet(
                    p_ctrl->p_cfg->p_motor_current_instance->p_ctrl,
                    &(p_ctrl->st_current_output));
                rm_motor_sensorless_copy_current_speed(&(p_ctrl->st_current_output), &(p_ctrl->st_speed_input));
            }
#endif

#if (MOTOR_SENSORLESS_CFG_HW_ENHANCED_SUPPORT_ENABLE == (1))
            motor_sensorless_extended_cfg_t const * p_extended =
                (motor_sensorless_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

            /* Get speed control input data from hw_enhanced control */
            if (NULL != p_extended->p_motor_hw_enhanced_instance)
            {
                p_extended->p_motor_hw_enhanced_instance->p_api->parameterGet(
                    p_extended->p_motor_hw_enhanced_instance->p_ctrl,
                    &(p_ctrl->st_hw_enhanced_output));
                rm_motor_sensorless_copy_hw_enhanced_speed(&(p_ctrl->st_hw_enhanced_output), &(p_ctrl->st_speed_input));
            }
#endif

            /* Invoke the callback function if it is set. */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_SPEED_FORWARD;
                temp_args_t.p_context = p_ctrl->p_cfg->p_context;
                (p_ctrl->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_SPEED_EVENT_BACKWARD:
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_ctrl->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_CALLBACK_EVENT_SPEED_BACKWARD;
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
}                                      /* End of function rm_motor_sensorless_speed_callback */
