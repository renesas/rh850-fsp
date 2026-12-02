/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_canfd_hw_routing.h"                                                                              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     CANFD_HW_ROUTING_OPEN              (0x43464452U)                                                  // "CFDR" in ASCII
#define     CANFD_HW_ROUTING_GETBIT(reg)    ((uint32_t) SCH1R((reg)) - 1U) /* PRQA S 3472 # Advisory D-4.9 */ // Get bit 1 position of register

#define CANFD_HW_ROUTING_GET_MAX_UNIT_CANFD    ((BSP_FEATURE_CANFD_NUM_CHANNELS >> 3) + 1U)                   /* PRQA S 1534 # Advisory R-2.5 */

#define     CANFD_HW_ROUTING_ERROR_CLOSE_RETURN(a, err) \
    {                                                   \
        if ((a))                                        \
        {                                               \
            (void) 0;                  /* Do nothing */ \
        }                                               \
        else                                            \
        {                                               \
            canfd_hw_routing_close_all(p_ctrl);         \
            FSP_ERROR_RETURN(0, err);                   \
        }                                               \
    }

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void canfd_hw_routing_close_all(canfd_hw_routing_instance_ctrl_t * p_ctrl);

void canfd_hw_routing_can_callback(can_callback_args_t * p_arg);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
const can_routing_api_t g_can_routing_on_canfd_hw_routing = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open           = &RM_CANFD_HW_ROUTING_Open,
    .close          = &RM_CANFD_HW_ROUTING_Close,
    .write          = &RM_CANFD_HW_ROUTING_Write,
    .read           = &RM_CANFD_HW_ROUTING_Read,
    .modeTransition = &RM_CANFD_HW_ROUTING_ModeTransition,
    .infoGet        = &RM_CANFD_HW_ROUTING_InfoGet,
    .callbackSet    = &RM_CANFD_HW_ROUTING_CallbackSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CANFD_HW_ROUTING
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the CANFD Hardware Routing module. Implements @ref can_routing_api_t::open.
 *
 * @retval FSP_SUCCESS                  CANFD Hardware Routing Driver successfully configured.
 * @retval FSP_ERR_ASSERTION            Null pointer or return result not success
 * @retval FSP_ERR_ALREADY_OPEN         Module is already open
 * @retval FSP_ERR_ABORTED              Routing is only supported with the same unit CANFD
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_Open (can_routing_ctrl_t * const p_api_ctrl, can_routing_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    canfd_hw_routing_instance_ctrl_t      * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
    canfd_hw_routing_extended_cfg_t const * p_extend;
    can_instance_t * p_can;                                                                                       /* PRQA S 3678 # Advisory R-8.13 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE                                                                    /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    canfd_extended_cfg_t const * p_can_extend;
    uint8_t unit_driver_canfd = (uint8_t) CANFD_HW_ROUTING_GET_MAX_UNIT_CANFD;

    FSP_ASSERT(p_ctrl);                                                                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(p_cfg);
    FSP_ERROR_RETURN((CANFD_HW_ROUTING_OPEN != p_ctrl->open), FSP_ERR_ALREADY_OPEN);
    FSP_ASSERT(p_cfg->p_extend);

    p_ctrl->p_cfg = p_cfg;
    p_extend      = (canfd_hw_routing_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    (void) memcpy(p_ctrl->p_can, p_extend->p_can, sizeof(p_ctrl->p_can));      /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */

    for (uint8_t driver = 0; driver < CANFD_HW_ROUTING_MAX_DRIVER; driver++)
    {
        p_can = p_ctrl->p_can[driver];
        if (NULL != p_can)
        {
            p_can_extend = (canfd_extended_cfg_t const *) p_can->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
            if (CANFD_HW_ROUTING_GET_MAX_UNIT_CANFD == unit_driver_canfd)
            {
                unit_driver_canfd = p_can_extend->p_global_cfg->unit;
            }
            else
            {
                FSP_ERROR_RETURN((unit_driver_canfd == p_can_extend->p_global_cfg->unit), FSP_ERR_ABORTED);
            }
        }
    }

#else

    /* Save pointer to configuration struct */
    p_ctrl->p_cfg = p_cfg;
    p_extend      = (canfd_hw_routing_extended_cfg_t const *) p_cfg->p_extend;

    (void) memcpy(p_ctrl->p_can, p_extend->p_can, sizeof(p_ctrl->p_can));
#endif

    /* Start CAN module */
    for (uint8_t driver = 0; driver < CANFD_HW_ROUTING_MAX_DRIVER; driver++)
    {
        p_can = p_ctrl->p_can[driver];
        if (NULL != p_can)
        {
            err = p_can->p_api->open(p_can->p_ctrl, p_can->p_cfg);
            CANFD_HW_ROUTING_ERROR_CLOSE_RETURN(FSP_SUCCESS == err, err);                                      /* PRQA S 2742 # DP_MSR_R-14.3_UC1 */

            err = p_can->p_api->callbackSet(p_can->p_ctrl,
                                            (void (*)(can_callback_args_t *)) & canfd_hw_routing_can_callback, /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                            p_ctrl,
                                            NULL);
            CANFD_HW_ROUTING_ERROR_CLOSE_RETURN(FSP_SUCCESS == err, err);                                      /* PRQA S 2742 # DP_MSR_R-14.3_UC1 */
        }
    }

    /* Set callback and context pointers, if configured */
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Mark driver as open */
    p_ctrl->open = CANFD_HW_ROUTING_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables CANFD Routing. Implements @ref can_routing_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer or return result not success
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_Close (can_routing_ctrl_t * const p_api_ctrl)                      /* PRQA S 1505 # Advisory R-8.7 */
{
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CANFD_HW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    canfd_hw_routing_close_all(p_ctrl);

    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write data to the selected CANFD drivers. Implements @ref can_routing_api_t::write.
 *
 * @retval FSP_SUCCESS                  Write frame to selected drivers successfully.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 * @retval FSP_ERR_WRITE_FAILED         One or more driver that cannot write.
 * @retval FSP_ERR_INVALID_ARGUMENT     One or more selected drivers are not available.
 *
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_Write (can_routing_ctrl_t * const p_api_ctrl, /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
                                     can_routing_mask_t         driver_mask,
                                     uint32_t                   buffer_number,
                                     can_frame_t * const        p_frame)
{
    fsp_err_t err = FSP_SUCCESS;
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_frame);
    FSP_ERROR_RETURN(CANFD_HW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(0U != (uint32_t) driver_mask, FSP_ERR_INVALID_ARGUMENT);

    for (uint32_t driver = 0; driver < CANFD_HW_ROUTING_MAX_DRIVER; driver++)
    {
        if (((uint32_t) driver_mask & (1UL << driver)) != 0U)
        {
            FSP_ERROR_RETURN(p_ctrl->p_can[driver] != NULL, FSP_ERR_INVALID_ARGUMENT);
        }
    }
#endif

    uint32_t driver_to_send = driver_mask;                                  /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    while (driver_to_send != 0U)
    {
        /* Get the selected CANFD driver */
        uint8_t driver = (uint8_t) CANFD_HW_ROUTING_GETBIT(driver_to_send); /* PRQA S 3469 # Advisory D-4.9 */
        if (driver < CANFD_HW_ROUTING_MAX_DRIVER)
        {
            /* Call write */
            err = p_ctrl->p_can[driver]->p_api->write(p_ctrl->p_can[driver]->p_ctrl,
                                                      (can_buffer_t) buffer_number, /* PRQA S 4342 # Advisory R-10.5 */
                                                      p_frame);
            FSP_ERROR_RETURN((FSP_SUCCESS == err), FSP_ERR_WRITE_FAILED);

            /* Clear send request of the driver */
            driver_to_send &= ~((uint32_t) (1UL << driver));
        }
        else
        {
            /* All supported drivers are sent */
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Read data from the selected CANFD driver. Implements @ref can_routing_api_t::read.
 *
 * @retval FSP_SUCCESS                              Read frame from selected driver successfully.
 * @retval FSP_ERR_ASSERTION                        Null pointer.
 * @retval FSP_ERR_NOT_OPEN                         Module is not open.
 * @retval FSP_ERR_CAN_DATA_UNAVAILABLE             The selected driver that cannot read.
 * @retval FSP_ERR_INVALID_ARGUMENT                 The selected driver is not available.
 *
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_Read (can_routing_ctrl_t * const p_api_ctrl, /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
                                    can_routing_mask_t         driver,
                                    uint32_t                   buffer_number,
                                    can_frame_t * const        p_frame)
{
    fsp_err_t err = FSP_SUCCESS;
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */
    uint32_t driver_num = CANFD_HW_ROUTING_GETBIT(driver);                                       /* PRQA S 3469 # Advisory D-4.9 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_frame);
    FSP_ERROR_RETURN(CANFD_HW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(0U != (uint32_t) driver, FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(driver_num < CANFD_HW_ROUTING_MAX_DRIVER, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_ctrl->p_can[driver_num] != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    err = p_ctrl->p_can[driver_num]->p_api->read(p_ctrl->p_can[driver_num]->p_ctrl,
                                                 (can_buffer_t) buffer_number, /* PRQA S 4342 # Advisory R-10.5 */
                                                 p_frame);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), FSP_ERR_CAN_DATA_UNAVAILABLE);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Mode transition to the selected CANFD drivers. Implements @ref can_routing_api_t::modeTransition.
 *
 * @retval FSP_SUCCESS                          Mode transition successfully.
 * @retval FSP_ERR_ASSERTION                    Null pointer.
 * @retval FSP_ERR_NOT_OPEN                     Module is not open.
 * @retval FSP_ERR_CAN_MODE_SWITCH_FAILED       One or more selected driver that cannot switch mode.
 * @retval FSP_ERR_INVALID_ARGUMENT             One or more selected driver is not available.
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_ModeTransition (can_routing_ctrl_t * const p_api_ctrl, /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
                                              can_routing_mask_t         driver_mask,
                                              can_operation_mode_t       operation_mode,
                                              can_test_mode_t            test_mode)
{
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(driver_mask);                                                                     /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ERROR_RETURN(CANFD_HW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    for (uint32_t driver = 0; driver < CANFD_HW_ROUTING_MAX_DRIVER; driver++)
    {
        const uint32_t driver_bit = (uint32_t) (1UL << driver);
        if ((((uint32_t) driver_mask & driver_bit) != 0U) &&
            ((uint16_t) driver_mask == (uint16_t) CAN_ROUTING_MASK_ALL))
        {
            FSP_ERROR_RETURN(p_ctrl->p_can[driver] != NULL, FSP_ERR_INVALID_ARGUMENT);
        }
    }
#endif

    fsp_err_t err = FSP_SUCCESS;
    uint32_t  driver_to_transition = driver_mask; /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    uint32_t  driver               = 0U;
    while (driver_to_transition != 0U)
    {
        /* Get the selected CANFD driver */
        driver = CANFD_HW_ROUTING_GETBIT(driver_to_transition); /* PRQA S 3469 # Advisory D-4.9 */

        if ((driver < CANFD_HW_ROUTING_MAX_DRIVER) && (p_ctrl->p_can[driver] != NULL))
        {
            /* Call mode transition */
            err =
                p_ctrl->p_can[driver]->p_api->modeTransition(p_ctrl->p_can[driver]->p_ctrl, operation_mode, test_mode);
            FSP_ERROR_RETURN((FSP_SUCCESS == err), FSP_ERR_CAN_MODE_SWITCH_FAILED);

            /* Clear transition request of the driver */
            driver_to_transition &= ~((uint32_t) (1UL << driver));
        }
        else
        {
            /* All drivers have transitioned */
            break;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get CANFD routing status. Implements @ref can_routing_api_t::infoGet.
 *
 * @retval FSP_SUCCESS              Get CANFD info successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_InfoGet (can_routing_ctrl_t * const p_api_ctrl, can_routing_info_t * const p_info) /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_info);
    FSP_ERROR_RETURN(CANFD_HW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    can_info_t can_info;

    (void) memset(p_info, 0, sizeof(can_routing_info_t));
    for (uint8_t driver = 0; driver < CANFD_HW_ROUTING_MAX_DRIVER; driver++)
    {
        /* Get Info status of all drivers */
        can_instance_t * p_can = p_ctrl->p_can[driver]; /* PRQA S 3678 # Advisory R-8.13 */
        if (NULL != p_can)
        {
            err = p_can->p_api->infoGet(p_can->p_ctrl, &can_info);
            if (FSP_SUCCESS == err)
            {
                p_info->error_code[driver]           = can_info.error_code;
                p_info->error_count_receive[driver]  = can_info.error_count_receive;
                p_info->error_count_transmit[driver] = can_info.error_count_transmit;
                p_info->status[driver]               = can_info.status;
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref can_routing_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t RM_CANFD_HW_ROUTING_CallbackSet (can_routing_ctrl_t * const p_api_ctrl,                /* PRQA S 1505 # Advisory R-8.7 */
                                           void (* p_callback)(can_routing_callback_args_t *),   /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                           void * const                        p_context,
                                           can_routing_callback_args_t * const p_callback_memory)
{
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CANFD_HW_ROUTING_CFG_PARAM_CHECKING_ENABLE                                                   /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_callback);                                                                      /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ERROR_RETURN(CANFD_HW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup CANFD_HW_ROUTING)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

void canfd_hw_routing_close_all (canfd_hw_routing_instance_ctrl_t * p_ctrl) /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
{
    for (uint8_t driver_idx = 0; driver_idx < CANFD_HW_ROUTING_MAX_DRIVER; driver_idx++)
    {
        can_instance_t * p_can = p_ctrl->p_can[driver_idx];                 /* PRQA S 3678 # Advisory R-8.13 */
        if (p_can != NULL)
        {
            p_can->p_api->close(p_can->p_ctrl);
        }
    }
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to CAN instance control block
 * @param[in]     p_args     Pointer to arguments on stack
 **********************************************************************************************************************/
static void r_canfd_hw_routing_call_callback (canfd_hw_routing_instance_ctrl_t * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                              can_routing_callback_args_t      * p_args)
{
    can_routing_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. */
    can_routing_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;
    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args_memory);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * CANFD callback function. This function is called from CANFD Driver
 *
 * @param[in]     p_arg     Pointer to arguments on stack
 **********************************************************************************************************************/
void canfd_hw_routing_can_callback (can_callback_args_t * p_arg)                                       /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
{
    canfd_hw_routing_instance_ctrl_t * p_ctrl = (canfd_hw_routing_instance_ctrl_t *) p_arg->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    can_routing_callback_args_t        args   = {0};
    args.buffer    = p_arg->buffer;                                                                    /* PRQA S 0662 # DP_MSR_R-1.2_UC1 & DP_MSR_D-1.1_UC1 */
    args.event     = p_arg->event;
    args.driver    = p_arg->channel;
    args.p_context = p_ctrl->p_context;
    if (p_ctrl->p_callback != NULL)
    {
        r_canfd_hw_routing_call_callback(p_ctrl, &args);
    }
}
