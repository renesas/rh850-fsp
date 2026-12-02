/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>

#include "rm_motor_resolver.h"         /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_RESOLVER_OPEN                                  ((uint32_t) 0x4D545253U)

#define MOTOR_RESOLVER_FLAG_CLEAR                            (0U)
#define MOTOR_RESOLVER_FLAG_SET                              (1U) /* PRQA S 1534 # Advisory R-2.5 */

/* For Statemachine */
#define MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE               (3U)
#define MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT               (4U)

/* State machine error flags */
#define MOTOR_RESOLVER_STATEMACHINE_ERROR_NONE               ((uint16_t) 0x00U) /* None error flag */
#define MOTOR_RESOLVER_STATEMACHINE_ERROR_EVENTOUTBOUND      ((uint16_t) 0x01U) /* The event index is out of bound */
#define MOTOR_RESOLVER_STATEMACHINE_ERROR_STATEOUTBOUND      ((uint16_t) 0x02U) /* The state index is out of bound */
#define MOTOR_RESOLVER_STATEMACHINE_ERROR_ACTIONEXCEPTION    ((uint16_t) 0x04U) /* The action function returns failure */

#ifndef MOTOR_RESOLVER_ERROR_RETURN
 #define  MOTOR_RESOLVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN(((a)), ((err)))
#endif

#ifndef MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE
 #define MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE        (0)
#endif

#ifndef MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE
 #define MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE    (0)
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum e_motor_resolver_action_return /* PRQA S 1536, 3213 # Advisory R-2.4, Advisory R-2.4 */
{
    MOTOR_RESOLVER_ACTION_RETURN_OK    = 0U,
    MOTOR_RESOLVER_ACTION_RETURN_ERROR = 1U
} motor_resolver_action_return_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)

/* Speed control <=> Current control interface functions */
void        rm_motor_resolver_current_callback(motor_current_callback_args_t * p_args);
static void rm_motor_resolver_copy_speed_current(motor_speed_output_t * p_output, motor_current_input_t * p_input);
static void rm_motor_resolver_copy_current_speed(motor_current_output_t * p_output, motor_speed_input_t * p_input);
static void rm_motor_resolver_init_current_input(motor_current_input_t * p_input);
static void rm_motor_resolver_init_current_output(motor_current_output_t * p_output);
static void rm_motor_resolver_speed_current_callback(motor_instance_t const * p_instance, motor_speed_event_t event);

#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)

/* Speed control <=> HW Enhanced control interface functions */
void        rm_motor_resolver_hw_enhanced_callback(motor_hw_enhanced_callback_args_t * p_args);
static void rm_motor_resolver_copy_speed_hw_enhanced(motor_speed_output_t      * p_output,
                                                     motor_hw_enhanced_input_t * p_input);
static void rm_motor_resolver_copy_hw_enhanced_speed(motor_hw_enhanced_output_t * p_output,
                                                     motor_speed_input_t        * p_input);
static void rm_motor_resolver_init_hw_enhanced_input(motor_hw_enhanced_input_t * p_input);
static void rm_motor_resolver_init_hw_enhanced_output(motor_hw_enhanced_output_t * p_output);
static void rm_motor_resolver_speed_hw_enhanced_callback(motor_instance_t const * p_instance,
                                                         motor_speed_event_t      event);

#endif

void rm_motor_resolver_speed_callback(motor_speed_callback_args_t * p_args);

static uint16_t rm_motor_resolver_error_check(motor_resolver_instance_ctrl_t * const p_ctrl, /* PRQA S 1710 EOF # Advisory D-4.5 */
                                              float                                  f_iu,   /* PRQA S 5209 EOF # Advisory D-4.6 */
                                              float                                  f_iv,
                                              float                                  f_iw,
                                              float                                  f_vdc,
                                              float                                  f_speed);

static void rm_motor_resolver_init_speed_input(motor_speed_input_t * p_input);
static void rm_motor_resolver_init_speed_output(motor_speed_output_t * p_output);

/* Action functions */
static motor_resolver_action_return_t rm_motor_resolver_active(motor_resolver_instance_ctrl_t * const p_ctrl);
static motor_resolver_action_return_t rm_motor_resolver_inactive(motor_resolver_instance_ctrl_t * const p_ctrl);
static motor_resolver_action_return_t rm_motor_resolver_reset(motor_resolver_instance_ctrl_t * const p_ctrl);
static motor_resolver_action_return_t rm_motor_resolver_error(motor_resolver_instance_ctrl_t * const p_ctrl);
static motor_resolver_action_return_t rm_motor_resolver_nowork(motor_resolver_instance_ctrl_t * const p_ctrl);

static const motor_resolver_ctrl_t motor_resolver_state_transition_table[MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT][ /* PRQA S 3218 # Advisory R-8.9 */
    MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE
] =
{
/* State              0:MOTOR_RESOLVER_CTRL_STOP, 1:MOTOR_RESOLVER_CTRL_RUN, 2:MOTOR_RESOLVER_CTRL_ERROR */
/* Event */
/* 0:EVENT_STOP     */ {MOTOR_RESOLVER_CTRL_STOP,  MOTOR_RESOLVER_CTRL_STOP,
                        MOTOR_RESOLVER_CTRL_ERROR},

/* 1:EVENT_RUN      */ {MOTOR_RESOLVER_CTRL_RUN,   MOTOR_RESOLVER_CTRL_RUN,
                        MOTOR_RESOLVER_CTRL_ERROR},

/* 2:EVENT_ERROR    */ {MOTOR_RESOLVER_CTRL_ERROR, MOTOR_RESOLVER_CTRL_ERROR,
                        MOTOR_RESOLVER_CTRL_ERROR},

/* 3:EVENT_RESET    */ {MOTOR_RESOLVER_CTRL_STOP,  MOTOR_RESOLVER_CTRL_ERROR,
                        MOTOR_RESOLVER_CTRL_STOP},
};

typedef motor_resolver_action_return_t (* motor_resolver_action_t)(motor_resolver_instance_ctrl_t * const p_ctrl);

static const motor_resolver_action_t motor_resolver_action_table[MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT][ /* PRQA S 3218 # Advisory R-8.9 */
    MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE] =
{
/* State                        0:STOP,                    1:RUN,                    2:ERROR */
/* Event */
/* 0:EVENT_STOP     */ {rm_motor_resolver_inactive, rm_motor_resolver_inactive, /* PRQA S 3635 EOF # Advisory R-17.12 */
                        rm_motor_resolver_nowork},

/* 1:EVENT_RUN      */ {rm_motor_resolver_active,   rm_motor_resolver_nowork,
                        rm_motor_resolver_nowork},

/* 2:EVENT_ERROR    */ {rm_motor_resolver_error,    rm_motor_resolver_error,
                        rm_motor_resolver_nowork},

/* 3:EVENT_RESET    */ {rm_motor_resolver_reset,    rm_motor_resolver_error,
                        rm_motor_resolver_reset},
};

/* Statemachine functions */
static void     rm_motor_resolver_statemachine_reset(motor_resolver_statemachine_t * p_state_machine);
static uint32_t rm_motor_resolver_statemachine_event(motor_resolver_instance_ctrl_t * const p_ctrl,
                                                     motor_resolver_ctrl_event_t            u1_event);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

const motor_api_t g_motor_on_resolver = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = RM_MOTOR_RESOLVER_Open,
    .close           = RM_MOTOR_RESOLVER_Close,
    .run             = RM_MOTOR_RESOLVER_Run,
    .stop            = RM_MOTOR_RESOLVER_Stop,
    .reset           = RM_MOTOR_RESOLVER_Reset,
    .errorSet        = RM_MOTOR_RESOLVER_ErrorSet,
    .speedSet        = RM_MOTOR_RESOLVER_SpeedSet,
    .positionSet     = RM_MOTOR_RESOLVER_PositionSet,
    .statusGet       = RM_MOTOR_RESOLVER_StatusGet,
    .angleGet        = RM_MOTOR_RESOLVER_AngleGet,
    .speedGet        = RM_MOTOR_RESOLVER_SpeedGet,
    .errorCheck      = RM_MOTOR_RESOLVER_ErrorCheck,
    .waitStopFlagGet = RM_MOTOR_RESOLVER_WaitStopFlagGet,
    .functionSelect  = RM_MOTOR_RESOLVER_FunctionSelect,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_RESOLVER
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
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_OPEN
 *
 * @retval FSP_SUCCESS              MOTOR successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_Open (motor_ctrl_t * const p_ctrl, motor_cfg_t const * const p_cfg)         /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */
#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_ASSERTION);

    /* Using modules' instance check */
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_cfg->p_motor_speed_instance, FSP_ERR_ASSERTION);
#endif
    motor_resolver_extended_cfg_t const * p_extended_cfg = (motor_resolver_extended_cfg_t const *) p_cfg->p_extend;
#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    MOTOR_RESOLVER_ERROR_RETURN(((NULL != p_cfg->p_motor_current_instance) &&
                                 (MOTOR_RESOLVER_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type)) ||
                                ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
                                 (MOTOR_RESOLVER_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type)),
                                FSP_ERR_ASSERTION);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    if ((NULL != p_cfg->p_motor_current_instance) &&
        (MOTOR_RESOLVER_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type))
    {
        rm_motor_resolver_init_current_input(&(p_instance_ctrl->st_current_input));
        rm_motor_resolver_init_current_output(&(p_instance_ctrl->st_current_output));
        err = p_cfg->p_motor_current_instance->p_api->open(p_cfg->p_motor_current_instance->p_ctrl,
                                                           p_cfg->p_motor_current_instance->p_cfg);
    }
#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    if ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
        (MOTOR_RESOLVER_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type))
    {
        if (FSP_SUCCESS == err)
        {
            rm_motor_resolver_init_hw_enhanced_input(&(p_instance_ctrl->st_hw_enhanced_input));
            rm_motor_resolver_init_hw_enhanced_output(&(p_instance_ctrl->st_hw_enhanced_output));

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

        rm_motor_resolver_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_motor_resolver_init_speed_output(&(p_instance_ctrl->st_speed_output));

        rm_motor_resolver_statemachine_reset(&(p_instance_ctrl->st_statem));

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_RESOLVER_OPEN;
    }

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_Open */

/*******************************************************************************************************************//**
 * @brief Disables specified Motor resolver Control block. Implements @ref motor_api_t::close.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_Close (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Using modules' instance check */
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance, FSP_ERR_ASSERTION);
#endif
    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    MOTOR_RESOLVER_ERROR_RETURN(((NULL != p_instance_ctrl->p_cfg->p_motor_current_instance) &&
                                 (MOTOR_RESOLVER_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type)) ||
                                ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
                                 (MOTOR_RESOLVER_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type)),
                                FSP_ERR_ASSERTION);
#endif

    /* Close using modules */
    if (NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_instance_ctrl->p_cfg->p_motor_speed_instance->p_api->close(
            p_instance_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);
    }

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    if ((NULL != p_instance_ctrl->p_cfg->p_motor_current_instance) &&
        (MOTOR_RESOLVER_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type))
    {
        if (FSP_SUCCESS == err)
        {
            err = p_instance_ctrl->p_cfg->p_motor_current_instance->p_api->close(
                p_instance_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
        }

        if (FSP_SUCCESS == err)
        {
            rm_motor_resolver_init_current_input(&(p_instance_ctrl->st_current_input));
            rm_motor_resolver_init_current_output(&(p_instance_ctrl->st_current_output));
        }
    }
#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    if ((NULL != p_extended_cfg->p_motor_hw_enhanced_instance) &&
        (MOTOR_RESOLVER_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type))
    {
        if (FSP_SUCCESS == err)
        {
            err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->close(
                p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl);
        }

        if (FSP_SUCCESS == err)
        {
            rm_motor_resolver_init_hw_enhanced_input(&(p_instance_ctrl->st_hw_enhanced_input));
            rm_motor_resolver_init_hw_enhanced_output(&(p_instance_ctrl->st_hw_enhanced_output));
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        rm_motor_resolver_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_motor_resolver_init_speed_output(&(p_instance_ctrl->st_speed_output));
        p_instance_ctrl->open = 0U;
    }

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_Close */

/*******************************************************************************************************************//**
 * @brief Reset Motor Resolver Control block. Implements @ref motor_api_t::reset.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_Reset (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

    /* Reset is valid only at "error" status */
    if ((uint16_t) MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        (void) rm_motor_resolver_statemachine_event(p_instance_ctrl, MOTOR_RESOLVER_CTRL_EVENT_RESET);
#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
        if (MOTOR_RESOLVER_PROCCESSING_TYPE_CURRENT == p_extended_cfg->processing_type)
        {
            rm_motor_resolver_init_current_input(&(p_instance_ctrl->st_current_input));
            rm_motor_resolver_init_current_output(&(p_instance_ctrl->st_current_output));
        }
#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
        if (MOTOR_RESOLVER_PROCCESSING_TYPE_HARDWARE_ENHANCED == p_extended_cfg->processing_type)
        {
            rm_motor_resolver_init_hw_enhanced_input(&(p_instance_ctrl->st_hw_enhanced_input));
            rm_motor_resolver_init_hw_enhanced_output(&(p_instance_ctrl->st_hw_enhanced_output));
        }
#endif
        rm_motor_resolver_init_speed_input(&(p_instance_ctrl->st_speed_input));
        rm_motor_resolver_init_speed_output(&(p_instance_ctrl->st_speed_output));

        /* Clear error info */
        p_instance_ctrl->u2_error_info = (uint16_t) MOTOR_ERROR_NONE;
    }

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_Reset */

/*******************************************************************************************************************//**
 * @brief Run Motor (Start motor rotation). Implements @ref motor_api_t::run.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_Run
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_Run (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    (void) rm_motor_resolver_statemachine_event(p_instance_ctrl, MOTOR_RESOLVER_CTRL_EVENT_RUN);

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_Run */

/*******************************************************************************************************************//**
 * @brief Stop Motor (Stop motor rotation). Implements @ref motor_api_t::stop.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_Stop
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_Stop (motor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    (void) rm_motor_resolver_statemachine_event(p_instance_ctrl, MOTOR_RESOLVER_CTRL_EVENT_STOP);

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_Stop */

/*******************************************************************************************************************//**
 * @brief Set error information. Implements @ref motor_api_t::errorSet.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_ErrorSet
 *
 * @retval FSP_SUCCESS              Successfully set error information.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_ErrorSet (motor_ctrl_t * const p_ctrl, motor_error_t const error)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u2_error_info |= (uint16_t) error;
    (void) rm_motor_resolver_statemachine_event(p_instance_ctrl, MOTOR_RESOLVER_CTRL_EVENT_ERROR);

    return err;
}                                                                                                       /* End of function RM_MOTOR_RESOLVER_ErrorSet */

/*******************************************************************************************************************//**
 * @brief Set speed reference[rpm]. Implements @ref motor_api_t::speedSet.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_SpeedSet
 *
 * @retval FSP_SUCCESS              Successfully set speed reference.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_SpeedSet (motor_ctrl_t * const p_ctrl, float const speed_rpm)               /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_instance_ctrl->p_cfg->p_motor_speed_instance->p_api->speedReferenceSet(
            p_instance_ctrl->p_cfg->p_motor_speed_instance->p_ctrl,
            speed_rpm);
    }

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_SpeedSet */

/*******************************************************************************************************************//**
 * @brief Set position reference[degree]. Implements @ref motor_api_t::positionSet.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_PositionSet
 *
 * @retval FSP_SUCCESS              Successfully set position reference.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data set pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_PositionSet (motor_ctrl_t * const                      p_ctrl,
                                         motor_speed_position_data_t const * const p_position)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_position, FSP_ERR_INVALID_ARGUMENT);
#endif

    if (NULL != p_instance_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_instance_ctrl->p_cfg->p_motor_speed_instance->p_api->positionReferenceSet(
            p_instance_ctrl->p_cfg->p_motor_speed_instance->p_ctrl,
            p_position);
    }

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_PositionSet */

/*******************************************************************************************************************//**
 * @brief Get current control status. Implements @ref motor_api_t::statusGet.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_StatusGet
 *
 * @retval FSP_SUCCESS              Successfully got current control status..
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_StatusGet (motor_ctrl_t * const p_ctrl, uint8_t * const p_status)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_status, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_status = (uint8_t) (p_instance_ctrl->st_statem.u1_status);

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_StatusGet */

/*******************************************************************************************************************//**
 * @brief Get current rotor angle. Implements @ref motor_api_t::angleGet.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_AngleGet
 *
 * @retval FSP_SUCCESS              Successfully got current rotor angle.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_AngleGet (motor_ctrl_t * const p_ctrl, float * const p_angle_rad)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;
#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_angle_rad, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    motor_current_output_t temp_current_output;
    temp_current_output.f_rotor_angle = 0.0F;
    motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_motor_current_instance;

    if (NULL != p_current_instance)
    {
        err          = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);
        *p_angle_rad = temp_current_output.f_rotor_angle;
    }
#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    motor_hw_enhanced_output_t temp_hw_enhanced_output;
    temp_hw_enhanced_output.f_rotor_angle = 0.0F;

    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
 #endif
    if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
    {
        err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->parameterGet(
            p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl,
            &temp_hw_enhanced_output);
        *p_angle_rad = temp_hw_enhanced_output.f_rotor_angle;
    }
#endif

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_AngleGet */

/*******************************************************************************************************************//**
 * @brief Get rotational speed. Implements @ref motor_api_t::speedGet.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_SpeedGet
 *
 * @retval FSP_SUCCESS              Successfully got rotational speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_SpeedGet (motor_ctrl_t * const p_ctrl, float * const p_speed_rpm)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_speed_rpm, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    motor_current_output_t temp_current_output;
    temp_current_output.f_speed_rpm = 0.0F;
    motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_motor_current_instance;

    if (NULL != p_current_instance)
    {
        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);

        *p_speed_rpm = temp_current_output.f_speed_rpm;
    }
#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    motor_hw_enhanced_output_t temp_hw_enhanced_output;
    temp_hw_enhanced_output.f_speed_rpm = 0.0F;

    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
 #endif
    if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
    {
        err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->speedGet(
            p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl,
            &temp_hw_enhanced_output.f_speed_rpm);
    }
    *p_speed_rpm = temp_hw_enhanced_output.f_speed_rpm;
#endif

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_SpeedGet */

/*******************************************************************************************************************//**
 * @brief Check the occurrence of Error. Implements @ref motor_api_t::errorCheck.
 *
 * Example:
 * @snippet rm_motor_resolver_example.c RM_MOTOR_RESOLVER_ErrorCheck
 *
 * @retval FSP_SUCCESS              Successfully error checked process.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Data received pointer is invalid.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_ErrorCheck (motor_ctrl_t * const p_ctrl, uint16_t * const p_error)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_instance_ctrl_t * const p_instance_ctrl = (motor_resolver_instance_ctrl_t *) p_ctrl;

#if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_RESOLVER_ERROR_RETURN(MOTOR_RESOLVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_RESOLVER_ERROR_RETURN(NULL != p_error, FSP_ERR_INVALID_ARGUMENT);
#endif

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    motor_current_output_t temp_current_output;
    float temp_iu = 0.0F;
    float temp_iv = 0.0F;
    float temp_iw = 0.0F;
    motor_driver_current_get_t temp_crnt_get;
    temp_crnt_get.vdc = 0.0F;
    motor_current_instance_t const * p_current_instance =
        p_instance_ctrl->p_cfg->p_motor_current_instance;

    if (NULL != p_current_instance)
    {
        motor_driver_instance_t const * p_driver_instance =
            p_instance_ctrl->p_cfg->p_motor_current_instance->p_cfg->p_motor_driver_instance;

        motor_current_instance_ctrl_t * const p_current_instance_ctrl =
            (motor_current_instance_ctrl_t *) p_instance_ctrl->p_cfg->p_motor_current_instance->p_ctrl;

        err = p_current_instance->p_api->parameterGet(p_current_instance->p_ctrl, &temp_current_output);

        if (FSP_SUCCESS == err)
        {
            err = p_driver_instance->p_api->currentGet(p_driver_instance->p_ctrl, &temp_crnt_get);
        }

        if (FSP_SUCCESS == err)
        {
            if (MOTOR_RESOLVER_FLAG_SET == p_current_instance_ctrl->u1_flag_crnt_offset)
            {
                temp_iu = temp_crnt_get.iu;
                temp_iw = temp_crnt_get.iw;
                temp_iv = -(temp_iu + temp_iw);
            }

            p_instance_ctrl->u2_error_info |=
                rm_motor_resolver_error_check(p_instance_ctrl,
                                              temp_iu,
                                              temp_iv,
                                              temp_iw,
                                              temp_crnt_get.vdc,
                                              temp_current_output.f_speed_rpm);

            *p_error = p_instance_ctrl->u2_error_info;
        }
    }
#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_hw_enhanced_output_t temp_hw_enhanced_output;
 #if MOTOR_RESOLVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
 #endif
    if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
    {
        err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->parameterGet(
            p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl,
            &temp_hw_enhanced_output);
        if (FSP_SUCCESS == err)
        {
            p_instance_ctrl->u2_error_info |=
                rm_motor_resolver_error_check(p_instance_ctrl,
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
        (void) rm_motor_resolver_statemachine_event(p_instance_ctrl, MOTOR_RESOLVER_CTRL_EVENT_STOP);
    }
    else if ((uint16_t) MOTOR_ERROR_NONE != p_instance_ctrl->u2_error_info)
    {
        (void) rm_motor_resolver_statemachine_event(p_instance_ctrl, MOTOR_RESOLVER_CTRL_EVENT_ERROR);
    }
    else
    {
        /* Do nothing */
    }

    return err;
}                                      /* End of function RM_MOTOR_RESOLVER_ErrorCheck */

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref motor_api_t::waitStopFlagGet.
 *
 * Example:
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_WaitStopFlagGet (motor_ctrl_t * const p_ctrl, motor_wait_stop_flag_t * const p_flag)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_flag);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_RESOLVER_WaitStopFlagGet */

/*******************************************************************************************************************//**
 * @brief Select using function. Implements @ref motor_api_t::functionSelect.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_FunctionSelect (motor_ctrl_t * const p_ctrl, motor_function_select_t const function)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(function);

    return FSP_ERR_UNSUPPORTED;
}                                                                              /* End of function RM_MOTOR_RESOLVER_FunctionSelect */

/*******************************************************************************************************************//**
 * @brief Start inertia estimation function.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_InertiaEstimateStart (motor_ctrl_t * const p_ctrl) /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_RESOLVER_InertiaEstimateStart */

/*******************************************************************************************************************//**
 * @brief Stop(Cancel) inertia estimation function.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_InertiaEstimateStop (motor_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_RESOLVER_InertiaEstimateStop */

/*******************************************************************************************************************//**
 * @brief Start return origin function.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_ReturnOriginStart (motor_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_RESOLVER_ReturnOriginStart */

/*******************************************************************************************************************//**
 * @brief Stop(Cancel) return origin function.
 *
 * @retval FSP_ERR_UNSUPPORTED      Unsupported.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_RESOLVER_ReturnOriginStop (motor_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function RM_MOTOR_RESOLVER_ReturnOriginStop */

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_RESOLVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/
#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_copy_speed_current
 * Description   : Copy speed output data to current input data (Copy Speed -> Current)
 * Arguments     : p_output - Pointer to the structure of Speed Control output
 *                 p_input  - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_copy_speed_current (motor_speed_output_t * p_output, motor_current_input_t * p_input)
{
    p_input->f_id_ref             = p_output->f_id_ref;
    p_input->f_iq_ref             = p_output->f_iq_ref;
    p_input->f_ref_speed_rad_ctrl = p_output->f_ref_speed_rad_ctrl;
    p_input->f_damp_comp_speed    = p_output->f_damp_comp_speed;
    p_input->u1_flag_pi           = p_output->u1_flag_pi;
}                                      /* End of function rm_motor_resolver_copy_speed_current */

#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_copy_speed_hw_enhanced
 * Description   : Copy speed output data to hw enhanced input data (Copy Speed -> hw enhanced)
 * Arguments     : p_output - Pointer to the structure of Speed Control output
 *                 p_input  - Pointer to the structure of hw enhanced Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_copy_speed_hw_enhanced (motor_speed_output_t      * p_output,
                                                      motor_hw_enhanced_input_t * p_input)
{
    p_input->f_id_ref             = p_output->f_id_ref;
    p_input->f_iq_ref             = p_output->f_iq_ref;
    p_input->f_ref_speed_rad_ctrl = p_output->f_ref_speed_rad_ctrl;
    p_input->f_damp_comp_speed    = p_output->f_damp_comp_speed;
    p_input->u1_flag_pi           = p_output->u1_flag_pi;
}                                      /* End of function rm_motor_resolver_copy_speed_hw_enhanced */

#endif

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_copy_current_speed
 * Description   : Copy current output data to speed input data (Copy Current -> Speed)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 *                 p_input  - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_copy_current_speed (motor_current_output_t * p_output, motor_speed_input_t * p_input)
{
    p_input->f_id             = p_output->f_id;
    p_input->f_iq             = p_output->f_iq;
    p_input->f_vamax          = p_output->f_vamax;
    p_input->f_speed_rad      = p_output->f_speed_rad;
    p_input->f_ed             = p_output->f_ed;
    p_input->f_eq             = p_output->f_eq;
    p_input->f_phase_err_rad  = p_output->f_phase_err_rad;
    p_input->u1_flag_get_iref = p_output->u1_flag_get_iref;

    p_input->f_position_rad       = p_output->f_position_rad;
    p_input->u1_adjust_status     = (uint8_t) p_output->u1_adjust_status;
    p_input->u1_adjust_count_full = p_output->u1_adjust_count_full;
}                                      /* End of function rm_motor_resolver_copy_current_speed */

#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_copy_hw_enhanced_speed
 * Description   : Copy hw_enhanced output data to speed input data (Copy hw enhanced -> Speed)
 * Arguments     : p_output - Pointer to the structure of hw enhanced Control output
 *                 p_input  - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_copy_hw_enhanced_speed (motor_hw_enhanced_output_t * p_output,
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
}                                      /* End of function rm_motor_resolver_copy_hw_enhanced_speed */

#endif

/* For status transition */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_active
 * Description   : Activates the motor control system and enables PWM output
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static motor_resolver_action_return_t rm_motor_resolver_active (motor_resolver_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_action_return_t ret = MOTOR_RESOLVER_ACTION_RETURN_OK;
    if (NULL != p_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_motor_speed_instance->p_api->run(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);

        if (FSP_SUCCESS == err)
        {
#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
            if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
            {
                err = p_ctrl->p_cfg->p_motor_current_instance->p_api->run(
                    p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
            }
#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
            motor_resolver_extended_cfg_t const * p_extended_cfg =
                (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
            if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
            {
                err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->run(
                    p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl);
            }
#endif
        }
    }

    if (err != FSP_SUCCESS)
    {
        ret = MOTOR_RESOLVER_ACTION_RETURN_ERROR;
    }

    return ret;
}                                      /* End of function rm_motor_resolver_active */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_inactive
 * Description   : Deactivates the motor control system and disables PWM output
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : error information
 **********************************************************************************************************************/
static motor_resolver_action_return_t rm_motor_resolver_inactive (motor_resolver_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_resolver_action_return_t ret = MOTOR_RESOLVER_ACTION_RETURN_OK;
    if (NULL != p_ctrl->p_cfg->p_motor_speed_instance)
    {
        err = p_ctrl->p_cfg->p_motor_speed_instance->p_api->reset(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);

        if (FSP_SUCCESS == err)
        {
#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
            if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
            {
                err = p_ctrl->p_cfg->p_motor_current_instance->p_api->reset(
                    p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
            }
#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
            motor_resolver_extended_cfg_t const * p_extended_cfg =
                (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
            if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
            {
                err = p_extended_cfg->p_motor_hw_enhanced_instance->p_api->reset(
                    p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl);
            }
#endif
        }
    }

    if (err != FSP_SUCCESS)
    {
        ret = MOTOR_RESOLVER_ACTION_RETURN_ERROR;
    }

    return ret;
}                                      /* End of function rm_motor_resolver_inactive */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_nowork
 * Description   : The empty dummy function used to fill the blank in action table
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : Always success (0)
 **********************************************************************************************************************/
static motor_resolver_action_return_t rm_motor_resolver_nowork (motor_resolver_instance_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return MOTOR_RESOLVER_ACTION_RETURN_OK;
}                                      /* End of function rm_motor_resolver_nowork */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_reset
 * Description   : Resets the configurations to default and clear error flags
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static motor_resolver_action_return_t rm_motor_resolver_reset (motor_resolver_instance_ctrl_t * const p_ctrl)
{
    p_ctrl->p_cfg->p_motor_speed_instance->p_api->reset(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
    {
        p_ctrl->p_cfg->p_motor_current_instance->p_api->reset(p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
    }
#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
    {
        p_extended_cfg->p_motor_hw_enhanced_instance->p_api->reset(p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl);
    }
#endif

    return MOTOR_RESOLVER_ACTION_RETURN_OK;
}                                      /* End of function rm_motor_resolver_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_error
 * Description   : Executes the post-processing (include stopping the PWM output) when an error has been detected
 * Arguments     : p_ctrl  - Pointer to Resolver Motor control structure
 * Return Value  : The result of action, Always success(0)
 **********************************************************************************************************************/
static motor_resolver_action_return_t rm_motor_resolver_error (motor_resolver_instance_ctrl_t * const p_ctrl)
{
    p_ctrl->p_cfg->p_motor_speed_instance->p_api->reset(p_ctrl->p_cfg->p_motor_speed_instance->p_ctrl);

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
    if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
    {
        p_ctrl->p_cfg->p_motor_current_instance->p_api->reset(p_ctrl->p_cfg->p_motor_current_instance->p_ctrl);
    }
#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
    {
        p_extended_cfg->p_motor_hw_enhanced_instance->p_api->reset(p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl);
    }
#endif

    return MOTOR_RESOLVER_ACTION_RETURN_OK;
}                                      /* End of function rm_motor_resolver_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_statemachine_reset
 * Description   : Resets state machine
 * Arguments     : p_state_machine   - the pointer to the state machine data structure
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_statemachine_reset (motor_resolver_statemachine_t * p_state_machine)
{
    p_state_machine->u1_status       = MOTOR_RESOLVER_CTRL_STOP;
    p_state_machine->u1_status_next  = MOTOR_RESOLVER_CTRL_STOP;
    p_state_machine->u2_error_status = (uint16_t) MOTOR_RESOLVER_STATEMACHINE_ERROR_NONE;
}                                      /* End of function rm_motor_resolver_statemachine_reset */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_statemachine_event
 * Description   : Performs state transition and execute corresponding action when
 *                 specified event happen
 * Arguments     : p_ctrl  - the pointer to the structure of motor senserless control
 *                 u1_event          - the event index to be executed
 *                   MOTOR_RESOLVER_CTRL_EVENT_STOP    Stop the motor drive system
 *                   MOTOR_RESOLVER_CTRL_EVENT_RUN     Activate the motor drive system
 *                   MOTOR_RESOLVER_CTRL_EVENT_ERROR   Throw an error and stop driving
 *                   MOTOR_RESOLVER_CTRL_EVENT_RESET   Reset the configurations of motor drive system
 * Return Value  : None
 **********************************************************************************************************************/
static uint32_t rm_motor_resolver_statemachine_event (motor_resolver_instance_ctrl_t * const p_ctrl,
                                                      motor_resolver_ctrl_event_t            u1_event)
{
    motor_resolver_action_t        func_action;
    motor_resolver_action_return_t action_ret;
    motor_resolver_ctrl_event_t    u1_event_val = u1_event;
    p_ctrl->st_statem.u2_error_status = (uint16_t) MOTOR_RESOLVER_STATEMACHINE_ERROR_NONE;

    /* Check if accessing state transition table out of bound */
    if (MOTOR_RESOLVER_STATEMACHINE_SIZE_EVENT <= (uint8_t) u1_event_val)
    {
        /* Event is out of bound */
        u1_event_val = MOTOR_RESOLVER_CTRL_EVENT_ERROR; /* PRQA S 1338 EOF # Advisory R-17.8 */
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) MOTOR_RESOLVER_STATEMACHINE_ERROR_EVENTOUTBOUND);
    }

    if (MOTOR_RESOLVER_STATEMACHINE_SIZE_STATE <= (uint8_t) p_ctrl->st_statem.u1_status)
    {
        /* State is out of bound */
        u1_event_val                      = MOTOR_RESOLVER_CTRL_EVENT_ERROR;
        p_ctrl->st_statem.u1_status       = MOTOR_RESOLVER_CTRL_STOP;
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) MOTOR_RESOLVER_STATEMACHINE_ERROR_STATEOUTBOUND);
    }

    /*
     * u1_current_event : Event happening
     * u1_status        : Current status
     * u1_status_next   : Status after action executed
     */
    p_ctrl->st_statem.u1_current_event = u1_event_val;
    p_ctrl->st_statem.u1_status_next   =
        (motor_resolver_state_transition_table[u1_event_val][p_ctrl->st_statem.u1_status]); /* PRQA S 4342 # Advisory R-10.5 */

    /* Get action function from action table and execute action */
    func_action = motor_resolver_action_table[u1_event_val][p_ctrl->st_statem.u1_status];
    action_ret  = func_action(p_ctrl);

    /* If return value is not zero, set the action exception flag */
    if (action_ret != MOTOR_RESOLVER_ACTION_RETURN_OK)
    {
        p_ctrl->st_statem.u2_error_status =
            (uint16_t) ((uint32_t) p_ctrl->st_statem.u2_error_status |
                        (uint32_t) MOTOR_RESOLVER_STATEMACHINE_ERROR_ACTIONEXCEPTION);
    }

    p_ctrl->st_statem.u1_status = p_ctrl->st_statem.u1_status_next;

    return (uint32_t) p_ctrl->st_statem.u2_error_status;
}                                      /* End of function rm_motor_resolver_statemachine_event */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_check_over_speed_error
 * Description   : Checks over-speed error
 * Arguments     : f4_speed - The electrical speed
 *                 f4_speed_limit - The speed
 * Return Value  : The over-speed error flag
 **********************************************************************************************************************/
static inline uint16_t rm_motor_resolver_check_over_speed_error (float f4_speed, float f4_speed_limit)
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
}                                      /* End of function rm_motor_resolver_check_over_speed_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_check_over_voltage_error
 * Description   : Checks over-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *                f4_overvoltage_limit - The threshold voltage[V] of over-voltage error
 * Return Value  : The flag of over-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_resolver_check_over_voltage_error (float f4_vdc, float f4_overvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    if (f4_vdc > f4_overvoltage_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_OVER_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_resolver_check_over_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_check_low_voltage_error
 * Description   : Checks low-voltage error
 * Arguments     : f4_vdc - The actual Vdc value [V]
 *                f4_lowvoltage_limit - The threshold voltage[V] of low-voltage error
 * Return Value  : The flag of low-voltage error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_resolver_check_low_voltage_error (float f4_vdc, float f4_lowvoltage_limit)
{
    uint16_t u2_temp0;

    u2_temp0 = (uint16_t) MOTOR_ERROR_NONE;

    if (f4_vdc < f4_lowvoltage_limit)
    {
        u2_temp0 = (uint16_t) MOTOR_ERROR_LOW_VOLTAGE;
    }

    return u2_temp0;
}                                      /* End of function rm_motor_resolver_check_low_voltage_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_check_over_current_error
 * Description   : Checks over-current error
 * Arguments     : f4_iu - The actual U-phase current value [A]
 *                f4_iv - The actual V-phase current value [A]
 *                f4_iw - The actual W-phase current value [A]
 *                f4_oc_limit - The threshold current[A] of over-current error
 * Return Value  : The flag of over-current error
 **********************************************************************************************************************/
static inline uint16_t rm_motor_resolver_check_over_current_error (float f4_iu,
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
}                                      /* End of function rm_motor_resolver_check_over_current_error */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_error_check
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to Resolver Motor Control Structure
 *               : f_iu  - U Phase current
 *               : f_iv  - V Phase current
 *               : f_iw  - W Phase current
 *               : f_vdc - Main Line Voltage
 *               : f_speed - Motor Rotational Speed [rpm]
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_motor_resolver_error_check (motor_resolver_instance_ctrl_t * const p_ctrl,
                                               float                                  f_iu,
                                               float                                  f_iv,
                                               float                                  f_iw,
                                               float                                  f_vdc,
                                               float                                  f_speed)
{
    uint16_t u2_error_flags = 0U;
    motor_resolver_extended_cfg_t const * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    /* Over current error check */
    u2_error_flags |= rm_motor_resolver_check_over_current_error(f_iu, f_iv, f_iw, p_extended_cfg->f_overcurrent_limit);

    /* Over voltage error check */
    u2_error_flags |= rm_motor_resolver_check_over_voltage_error(f_vdc, p_extended_cfg->f_overvoltage_limit);

    /* Low voltage error check */
    u2_error_flags |= rm_motor_resolver_check_low_voltage_error(f_vdc, p_extended_cfg->f_lowvoltage_limit);

    /* Over speed error check */
    u2_error_flags |= rm_motor_resolver_check_over_speed_error(f_speed, p_extended_cfg->f_overspeed_limit);

    return u2_error_flags;
}                                      /* End of function rm_motor_resolver_error_check */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_init_speed_input
 * Description   : Initialize speed control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Speed Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_init_speed_input (motor_speed_input_t * p_input)
{
    p_input->f_id            = 0.0F;
    p_input->f_iq            = 0.0F;
    p_input->f_vamax         = 0.0F;
    p_input->f_speed_rad     = 0.0F;
    p_input->f_ed            = 0.0F;
    p_input->f_eq            = 0.0F;
    p_input->f_phase_err_rad = 0.0F;

    p_input->u1_flag_get_iref = MOTOR_RESOLVER_FLAG_CLEAR;

    p_input->u1_adjust_status     = (uint8_t) MOTOR_SPEED_CALCULATE_ANGLE_ADJUST_90DEG;
    p_input->u1_adjust_count_full = 0U;
}                                      /* End of function rm_motor_resolver_init_speed_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_init_speed_output
 * Description   : Initialize speed control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Speed Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_init_speed_output (motor_speed_output_t * p_output)
{
    p_output->f_id_ref             = 0.0F;
    p_output->f_iq_ref             = 0.0F;
    p_output->f_ref_speed_rad_ctrl = 0.0F;
    p_output->f_damp_comp_speed    = 0.0F;

    p_output->u1_flag_pi = MOTOR_RESOLVER_FLAG_CLEAR;
}                                      /* End of function rm_motor_resolver_init_speed_output */

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_init_current_input
 * Description   : Initialize current control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Current Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_init_current_input (motor_current_input_t * p_input)
{
    p_input->f_id_ref = 0.0F;
    p_input->f_iq_ref = 0.0F;

    p_input->f_ref_speed_rad_ctrl = 0.0F;
    p_input->f_damp_comp_speed    = 0.0F;

    p_input->u1_flag_pi = MOTOR_RESOLVER_FLAG_CLEAR;
}                                      /* End of function rm_motor_resolver_init_current_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_init_current_output
 * Description   : Initialize current control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Current Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_init_current_output (motor_current_output_t * p_output)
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

    p_output->u1_flag_get_iref = MOTOR_RESOLVER_FLAG_CLEAR;

 #ifdef BSP_OVERRIDE_MOTOR_CURRENT_OUTPUT_T
    p_output->f4_angle_offset = 0.0F;
 #endif

    /* Resolver interface */
    p_output->u1_adjust_status     = MOTOR_RESOLVER_FLAG_CLEAR;
    p_output->u1_adjust_count_full = 0U;
    p_output->u1_adjust_mode       = 0U;
}                                      /* End of function rm_motor_resolver_init_current_output */

#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_init_hw_enhanced_input
 * Description   : Initialize hw enhanced control input data(structure)
 * Arguments     : p_input - Pointer to the structure of Hw Enhanced Control input
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_init_hw_enhanced_input (motor_hw_enhanced_input_t * p_input)
{
    p_input->f_id_ref = 0.0F;
    p_input->f_iq_ref = 0.0F;

    p_input->f_ref_speed_rad_ctrl = 0.0F;
    p_input->f_damp_comp_speed    = 0.0F;

    p_input->u1_flag_pi = MOTOR_RESOLVER_FLAG_CLEAR;
}                                      /* End of function rm_motor_resolver_init_hw_enhanced_input */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_init_hw_enhanced_output
 * Description   : Initialize hw enhanced control output data(structure)
 * Arguments     : p_output - Pointer to the structure of Hw Enhanced Control output
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_init_hw_enhanced_output (motor_hw_enhanced_output_t * p_output)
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
}                                      /* End of function rm_motor_resolver_init_hw_enhanced_output */

#endif

/* Callback function */

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_current_callback
 * Description   : Set speed control output data(structure) into current control
 * Arguments     : p_args - current control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_resolver_current_callback (motor_current_callback_args_t * p_args)
{
    motor_instance_t const               * p_instance = (motor_instance_t const *) p_args->p_context;
    motor_resolver_instance_ctrl_t * const p_ctrl     = (motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;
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
            rm_motor_resolver_copy_speed_current(&(p_ctrl->st_speed_output), &(p_ctrl->st_current_input));
            p_ctrl->p_cfg->p_motor_current_instance->p_api->parameterSet(
                p_ctrl->p_cfg->p_motor_current_instance->p_ctrl,
                &(p_ctrl->st_current_input));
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
}                                      /* End of function rm_motor_resolver_current_callback */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_speed_current_callback
 * Description   : Speed Control Callback function when resolver use current layer (Perform at timer cyclic interrupt)
 * Arguments     : p_args - speed control interface argument
 *               : event  - speed callback event
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_speed_current_callback (motor_instance_t const * p_instance, motor_speed_event_t event)
{
    motor_callback_args_t temp_args_t;
    motor_resolver_instance_ctrl_t * const p_ctrl = (motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;

    switch (event)
    {
        case MOTOR_SPEED_EVENT_FORWARD:
        {
            if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
            {
                /* Get speed control input data from current control */
                p_ctrl->p_cfg->p_motor_current_instance->p_api->parameterGet(
                    p_ctrl->p_cfg->p_motor_current_instance->p_ctrl,
                    &(p_ctrl->st_current_output));
                rm_motor_resolver_copy_current_speed(&(p_ctrl->st_current_output), &(p_ctrl->st_speed_input));
            }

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

        case MOTOR_SPEED_EVENT_RESOLVER_CYCLIC:
        {
            if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
            {
                rm_motor_current_resolver_cyclic(p_ctrl->p_cfg->p_motor_current_instance);
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_resolver_speed_current_callback */

#endif
#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_hw_enhanced_callback
 * Description   : Set speed control output data(structure) into hw_enhanced control
 * Arguments     : p_args - hw_enhanced control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_resolver_hw_enhanced_callback (motor_hw_enhanced_callback_args_t * p_args)
{
    motor_instance_t const * p_instance = (motor_instance_t const *) p_args->p_context;
    if (NULL != p_instance)
    {
        motor_resolver_instance_ctrl_t * const p_ctrl = (motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;
        motor_callback_args_t                 temp_args_t;
        motor_resolver_extended_cfg_t const * p_extended_cfg =
            (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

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
                rm_motor_resolver_copy_speed_hw_enhanced(&(p_ctrl->st_speed_output), &(p_ctrl->st_hw_enhanced_input));
                p_extended_cfg->p_motor_hw_enhanced_instance->p_api->parameterSet(
                    p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl,
                    &(p_ctrl->st_hw_enhanced_input));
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
}                                      /* End of function rm_motor_resolver_hw_enhanced_callback */

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_speed_hw_enhanced_callback
 * Description   : Speed Control Callback function when resolver use hw enhanced layer (Perform at timer cyclic interrupt)
 * Arguments     : p_args - speed control interface argument
 *               : event  - speed callback event
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_resolver_speed_hw_enhanced_callback (motor_instance_t const * p_instance,
                                                          motor_speed_event_t      event)
{
    motor_callback_args_t temp_args_t;
    motor_resolver_instance_ctrl_t * const p_ctrl         = (motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;
    motor_resolver_extended_cfg_t const  * p_extended_cfg =
        (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    switch (event)
    {
        case MOTOR_SPEED_EVENT_FORWARD:
        {
            if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
            {
                /* Get speed control input data from hw_enhanced control */
                p_extended_cfg->p_motor_hw_enhanced_instance->p_api->parameterGet(
                    p_extended_cfg->p_motor_hw_enhanced_instance->p_ctrl,
                    &(p_ctrl->st_hw_enhanced_output));
                rm_motor_resolver_copy_hw_enhanced_speed(&(p_ctrl->st_hw_enhanced_output), &(p_ctrl->st_speed_input));
            }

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
}                                      /* End of function rm_motor_resolver_speed_hw_enhanced_callback */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_resolver_speed_callback
 * Description   : Speed Control Callback function (Perform at timer cyclic interrupt)
 * Arguments     : p_args - speed control interface argument
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_resolver_speed_callback (motor_speed_callback_args_t * p_args)
{
    motor_instance_t const * p_instance = (motor_instance_t const *) p_args->p_context;
    motor_speed_event_t      event      = p_args->event;

    if (NULL != p_instance)
    {
        motor_resolver_instance_ctrl_t * const p_ctrl = (motor_resolver_instance_ctrl_t *) p_instance->p_ctrl;

#if (MOTOR_RESOLVER_CFG_CURRENT_SUPPORT_ENABLE == 1)
        if (NULL != p_ctrl->p_cfg->p_motor_current_instance)
        {
            rm_motor_resolver_speed_current_callback(p_instance, event);
        }
#endif

#if (MOTOR_RESOLVER_CFG_HW_ENHANCED_SUPPORT_ENABLE == 1)
        motor_resolver_extended_cfg_t const * p_extended_cfg =
            (motor_resolver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
        if (NULL != p_extended_cfg->p_motor_hw_enhanced_instance)
        {
            rm_motor_resolver_speed_hw_enhanced_callback(p_instance, event);
        }
#endif
    }
}                                      /* End of function rm_motor_resolver_speed_callback */
