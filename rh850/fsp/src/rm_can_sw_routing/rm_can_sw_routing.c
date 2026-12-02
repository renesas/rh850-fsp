/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_can_sw_routing.h"                                                            /* PRQA S 0380, 1710 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 , Advisory D-4.5 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     CAN_SW_ROUTING_OPEN    (0x43525357U)                                          // "CRSW" in ASCII

#define     CAN_SW_ROUTING_GETBIT(reg)    (SCH1R(reg)) /* PRQA S 3472 # Advisory D-4.9 */ // Get bit 1 position of register

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_can_sw_routing_close_all(can_sw_routing_instance_ctrl_t const * p_ctrl, uint32_t num_driver);

static void rm_can_sw_routing_handle_can_other(can_callback_args_t const * p_can_args);
static void rm_can_sw_routing_handle_can_tx(can_callback_args_t const * p_can_args);
static void rm_can_sw_routing_handle_can_rx(can_callback_args_t const * p_can_args);

static void rm_can_sw_routing_call_callback(can_sw_routing_instance_ctrl_t const * p_ctrl,
                                            can_routing_callback_args_t          * p_args);

void rm_can_sw_routing_can_callback(can_callback_args_t * p_arg);

__STATIC_INLINE can_sw_routing_entry_t * rm_can_sw_routing_get_can_table(can_sw_routing_instance_ctrl_t const * p_ctrl,
                                                                         uint32_t                               driver,
                                                                         can_frame_t const                    * p_frame);
static inline void rm_can_sw_routing_convert_frame(can_sw_routing_entry_t const * p_can_table,
                                                   can_frame_t                  * p_can_tx_frame);

static inline void rm_can_sw_routing_transmit_frame(can_sw_routing_instance_ctrl_t const * p_ctrl,
                                                    can_buffer_t                           target_buffer,
                                                    uint32_t                               target_driver);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

const can_routing_api_t g_can_routing_on_can_sw_routing = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open           = RM_CAN_SW_ROUTING_Open,             /* PRQA S 3635 # Advisory R-17.12 */
    .close          = RM_CAN_SW_ROUTING_Close,            /* PRQA S 3635 # Advisory R-17.12 */
    .write          = RM_CAN_SW_ROUTING_Write,            /* PRQA S 3635 # Advisory R-17.12 */
    .read           = RM_CAN_SW_ROUTING_Read,             /* PRQA S 3635 # Advisory R-17.12 */
    .modeTransition = RM_CAN_SW_ROUTING_ModeTransition,   /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet        = RM_CAN_SW_ROUTING_InfoGet,          /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet    = RM_CAN_SW_ROUTING_CallbackSet,      /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CAN_SW_ROUTING
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the CAN Software Routing module. Implements @ref can_routing_api_t::open.
 *
 * @retval FSP_SUCCESS                  CAN Software Routing Driver successfully configured.
 * @retval FSP_ERR_ASSERTION            Null pointer or return result not success
 * @retval FSP_ERR_ALREADY_OPEN         Module is already open
 * @retval FSP_ERR_INVALID_ARGUMENT     Rule of driver out of range.
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_Open (can_routing_ctrl_t * const p_api_ctrl, can_routing_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    can_sw_routing_instance_ctrl_t      * p_ctrl = (can_sw_routing_instance_ctrl_t *) p_api_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */
    can_sw_routing_extended_cfg_t const * p_extend;

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_cfg);
    FSP_ASSERT(p_cfg->p_extend);
    p_extend = (can_sw_routing_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Check dependency driver */
    FSP_ASSERT(p_extend->pp_can);
    FSP_ASSERT(p_extend->p_can_tx_frame);
    FSP_ASSERT(p_extend->p_can_rx_frame);

    /* Check routing table */
    FSP_ASSERT(p_extend->p_can_table);

    for (uint8_t can_index = 0; can_index < CAN_SW_ROUTING_MAX_DRIVER; can_index++)
    {
        const can_instance_t * p_can = p_extend->pp_can[can_index];
        if (NULL != p_can)
        {
            FSP_ASSERT(p_extend->p_can_table->numbers_of_rule[can_index] <= CAN_SW_ROUTING_MAX_RULE);
        }
    }

    /* Check driver is opened */
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
#else
    p_extend = (can_sw_routing_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Save pointer to configuration struct */
    p_ctrl->p_cfg       = p_cfg;
    p_ctrl->p_can_table = p_extend->p_can_table;

    p_ctrl->pp_can = p_extend->pp_can;

    /* Reset CAN transmit buffer */
    p_ctrl->p_can_tx_frame = p_extend->p_can_tx_frame;
    (void) memset(p_ctrl->p_can_tx_frame, 0, sizeof(can_frame_t));

    /* Reset CAN receive buffer */
    p_ctrl->p_can_rx_frame = p_extend->p_can_rx_frame;
    (void) memset(p_ctrl->p_can_rx_frame, 0, sizeof(can_frame_t));

    /* Start CAN module */
    for (uint8_t can_index = 0; can_index < CAN_SW_ROUTING_MAX_DRIVER; can_index++)
    {
        const can_instance_t * p_can = p_ctrl->pp_can[can_index];
        if (NULL != p_can)
        {
            err = p_can->p_api->open(p_can->p_ctrl, p_can->p_cfg);

            if (FSP_SUCCESS == err)
            {
                /* Register callback function */
                p_ctrl->can_context[can_index].p_ctrl       = p_ctrl;
                p_ctrl->can_context[can_index].driver_index = can_index;

                err =
                    p_can->p_api->callbackSet(p_can->p_ctrl,
                                              (void (*)(can_callback_args_t * p_args)) & rm_can_sw_routing_can_callback,
                                              &p_ctrl->can_context[can_index],
                                              NULL);
                if (FSP_SUCCESS != err)
                {
                    /* This driver is opened but cannot be used for routing */
                    (void) p_can->p_api->close(p_can->p_ctrl);
                }
            }

            if (FSP_SUCCESS != err)
            {
                /* Close only the drivers opened before this one */
                rm_can_sw_routing_close_all(p_ctrl, can_index);

                return err;
            }
        }
    }

    /* Set callback and context pointers, if configured */
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Mark driver as open */
    p_ctrl->open = CAN_SW_ROUTING_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables CAN Routing. Implements @ref can_routing_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer or return result not success
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_Close (can_routing_ctrl_t * const p_api_ctrl)                    /* PRQA S 1505 # Advisory R-8.7 */
{
    can_sw_routing_instance_ctrl_t * p_ctrl = (can_sw_routing_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Close all CAN instances */
    rm_can_sw_routing_close_all(p_ctrl, CAN_SW_ROUTING_MAX_DRIVER);                          /* PRQA S 1257 # DP_MSR_R-10.3_UC1 */

    /* Reset open flag */
    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write data to the selected CAN drivers Implements @ref can_routing_api_t::write.
 *
 * @retval FSP_SUCCESS                  Write frame to selected drivers successfully.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 * @retval FSP_ERR_WRITE_FAILED         One or more driver that cannot write.
 * @retval FSP_ERR_INVALID_ARGUMENT     One or more selected driver  not available.
 *
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_Write (can_routing_ctrl_t * const p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                   can_routing_mask_t         driver_mask,
                                   uint32_t                   buffer_number,
                                   can_frame_t * const        p_frame)
{
    fsp_err_t err = FSP_SUCCESS;
    can_sw_routing_instance_ctrl_t const * p_ctrl = (can_sw_routing_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_frame);
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(0U != driver_mask, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
#endif

    uint32_t driver_to_send = (uint32_t) driver_mask;
    while (driver_to_send != 0U)
    {
        /* Get the selected CAN driver */
        uint8_t driver = (uint8_t) ((uint32_t) CAN_SW_ROUTING_GETBIT(driver_to_send) - 1U); /* PRQA S 3469 # Advisory D-4.9 */
        if (driver < CAN_SW_ROUTING_MAX_DRIVER)
        {
            /*Check null before use driver*/
            if (NULL != p_ctrl->pp_can[driver])
            {
                /* Call CAN Write to send message if driver is expected to send */
                err = p_ctrl->pp_can[driver]->p_api->write(p_ctrl->pp_can[driver]->p_ctrl,
                                                           (can_buffer_t) buffer_number, /* PRQA S 4342 # Advisory R-10.5 */
                                                           p_frame);
                FSP_ERROR_RETURN(FSP_SUCCESS == err, FSP_ERR_WRITE_FAILED);              /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
            }

            /* Clear send request of the driver */
            driver_to_send &= ~((uint32_t) 1U << driver);
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Read data from the selected CAN driver Implements @ref can_routing_api_t::read.
 *
 * @retval FSP_SUCCESS                              Read frame from selected driver successfully.
 * @retval FSP_ERR_ASSERTION                        Null pointer.
 * @retval FSP_ERR_NOT_OPEN                         Module is not open.
 * @retval FSP_ERR_CAN_DATA_UNAVAILABLE             The selected driver that cannot read.
 * @retval FSP_ERR_INVALID_ARGUMENT                 The selected driver not available.
 *
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_Read (can_routing_ctrl_t * const p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                  can_routing_mask_t         driver,
                                  uint32_t                   buffer_number,
                                  can_frame_t * const        p_frame)
{
    fsp_err_t err = FSP_SUCCESS;
    can_sw_routing_instance_ctrl_t const * p_ctrl = (can_sw_routing_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t driver_num = (uint32_t) CAN_SW_ROUTING_GETBIT(driver) - 1U;                                 /* PRQA S 3469 # Advisory D-4.9 */

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_frame);
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(0 != driver, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */

    FSP_ERROR_RETURN(driver_num < CAN_SW_ROUTING_MAX_DRIVER, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_ctrl->pp_can[driver_num] != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Call CAN Read to get message */
    err = p_ctrl->pp_can[driver_num]->p_api->read(p_ctrl->pp_can[driver_num]->p_ctrl,
                                                  (can_buffer_t) buffer_number, /* PRQA S 4342 # Advisory R-10.5 */
                                                  p_frame);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, FSP_ERR_CAN_DATA_UNAVAILABLE);         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * @brief Mode transition to the selected CAN drivers Implements @ref can_routing_api_t::modeTransition.
 *
 * @retval FSP_SUCCESS                          Mode transition successfully.
 * @retval FSP_ERR_ASSERTION                    Null pointer.
 * @retval FSP_ERR_NOT_OPEN                     Module is not open.
 * @retval FSP_ERR_CAN_MODE_SWITCH_FAILED       One or more selected driver that cannot switch mode.
 * @retval FSP_ERR_INVALID_ARGUMENT             One or more selected driver is not available.
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_ModeTransition (can_routing_ctrl_t * const p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                            can_routing_mask_t         driver_mask,
                                            can_operation_mode_t       operation_mode,
                                            can_test_mode_t            test_mode)
{
    can_sw_routing_instance_ctrl_t const * p_ctrl = (can_sw_routing_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(driver_mask != 0U);                                                                       /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    for (uint32_t driver = 0; driver < CAN_SW_ROUTING_MAX_DRIVER; driver++)
    {
        if (0U != ((uint32_t) driver_mask & ((uint32_t) 1U << driver)))
        {
            FSP_ERROR_RETURN(p_ctrl->pp_can[driver] != NULL, FSP_ERR_INVALID_ARGUMENT);
        }
    }
#endif

    fsp_err_t err = FSP_SUCCESS;
    uint32_t  driver_to_transition = (uint32_t) driver_mask;
    uint32_t  driver               = 0;
    while (driver_to_transition != 0U)
    {
        /* Get the selected CAN driver */
        driver = (uint32_t) CAN_SW_ROUTING_GETBIT(driver_to_transition) - 1U; /* PRQA S 3469 # Advisory D-4.9 */

        if ((driver < CAN_SW_ROUTING_MAX_DRIVER) && (NULL != p_ctrl->pp_can[driver]))
        {
            /* Call mode transition */
            err =
                p_ctrl->pp_can[driver]->p_api->modeTransition(p_ctrl->pp_can[driver]->p_ctrl, operation_mode,
                                                              test_mode);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, FSP_ERR_CAN_MODE_SWITCH_FAILED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

            /* Clear transition request of the driver */
            driver_to_transition &= ~((uint32_t) 1U << driver);
        }
        else
        {
            /* All drivers have transitioned */
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get CAN Routing status. Implements @ref can_routing_api_t::infoGet.
 *
 * @retval FSP_SUCCESS              Get CAN info successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/

fsp_err_t RM_CAN_SW_ROUTING_InfoGet (can_routing_ctrl_t * const p_api_ctrl, can_routing_info_t * const p_info) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;
    can_sw_routing_instance_ctrl_t const * p_ctrl = (can_sw_routing_instance_ctrl_t const *) p_api_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_info);
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    can_info_t can_info;

    (void) memset(p_info, 0, sizeof(can_routing_info_t));
    for (uint8_t driver = 0; driver < CAN_SW_ROUTING_MAX_DRIVER; driver++)
    {
        /* Get Info status of all driver */
        const can_instance_t * p_can = p_ctrl->pp_can[driver];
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

fsp_err_t RM_CAN_SW_ROUTING_CallbackSet (can_routing_ctrl_t * const          p_api_ctrl,                                 /* PRQA S 1505 # Advisory R-8.7 */
                                         void (                            * p_callback)(can_routing_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                         void * const                        p_context,
                                         can_routing_callback_args_t * const p_callback_memory)
{
    can_sw_routing_instance_ctrl_t * p_ctrl = (can_sw_routing_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0316 # Advisory R-11.5 */

#if CAN_SW_ROUTING_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_callback);                                                                                              /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ERROR_RETURN(CAN_SW_ROUTING_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup CAN_SW_ROUTING)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Close all CAN instances.
 *
 * @param[in]     p_ctrl     Pointer to CAN instance control block.
 * @param[in]     num_driver Number of drivers to close.
 **********************************************************************************************************************/
static void rm_can_sw_routing_close_all (can_sw_routing_instance_ctrl_t const * p_ctrl, uint32_t num_driver)
{
    for (uint32_t can_index = 0; can_index < num_driver; can_index++)
    {
        const can_instance_t * p_can = p_ctrl->pp_can[can_index];
        if (NULL != p_can)
        {
            p_can->p_api->close(p_can->p_ctrl);
        }
    }
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to CAN instance control block.
 * @param[in]     p_args     Pointer to arguments on stack.
 **********************************************************************************************************************/
static void rm_can_sw_routing_call_callback (can_sw_routing_instance_ctrl_t const * p_ctrl,
                                             can_routing_callback_args_t          * p_args)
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
 * CAN Callback function, This function is called from CANFD Driver.
 *
 * @param[in]     p_arg     Pointer to arguments on stack.
 **********************************************************************************************************************/

void rm_can_sw_routing_can_callback (can_callback_args_t * p_arg) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    if (CAN_EVENT_RX_COMPLETE == p_arg->event)
    {
        /* Handle CAN RX complete event */
        rm_can_sw_routing_handle_can_rx(p_arg);
    }
    else if ((CAN_EVENT_TX_COMPLETE == p_arg->event) || (CAN_EVENT_TX_QUEUE_EMPTY == p_arg->event) ||
             (CAN_EVENT_TX_FIFO_EMPTY == p_arg->event))
    {
        /* Handle CAN TX complete event */
        rm_can_sw_routing_handle_can_tx(p_arg);
    }
    else
    {
        /* Handle other event */
        rm_can_sw_routing_handle_can_other(p_arg);
    }
}

/*******************************************************************************************************************//**
 * Handle CAN other events
 *
 * @param[in]     p_can_args     Pointer to can callback arguments.
 **********************************************************************************************************************/
static void rm_can_sw_routing_handle_can_other (can_callback_args_t const * p_can_args)
{
    can_sw_routing_can_context_t const   * p_can_context = (can_sw_routing_can_context_t const *) p_can_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    can_sw_routing_instance_ctrl_t const * p_ctrl        =
        (can_sw_routing_instance_ctrl_t const *) p_can_context->p_ctrl;                                                  /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t driver_src = p_can_context->driver_index;

    if (p_ctrl->p_callback != NULL)
    {
        can_routing_callback_args_t args = {0};

        args.event     = p_can_args->event;
        args.driver    = driver_src;
        args.error     = p_can_args->error;
        args.p_context = p_ctrl->p_context;

        /* Call user callback */
        rm_can_sw_routing_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Handle CAN TX complete events
 *
 * @param[in]     p_can_args     Pointer to can callback arguments.
 **********************************************************************************************************************/
static void rm_can_sw_routing_handle_can_tx (can_callback_args_t const * p_can_args)
{
    can_sw_routing_can_context_t const   * p_can_context = (can_sw_routing_can_context_t const *) p_can_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    can_sw_routing_instance_ctrl_t const * p_ctrl        =
        (can_sw_routing_instance_ctrl_t const *) p_can_context->p_ctrl;                                                  /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t driver_src = p_can_context->driver_index;

    if (p_ctrl->p_callback != NULL)
    {
        can_routing_callback_args_t args = {0};

        /* Notify event to user */
        args.event = p_can_args->event;

        args.error     = p_can_args->error;
        args.p_context = p_ctrl->p_context;
        args.driver    = driver_src;
        args.buffer    = p_can_args->buffer; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call user callback */
        rm_can_sw_routing_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Handle CAN RX complete events
 *
 * @param[in]     p_can_args     Pointer to can callback arguments.
 **********************************************************************************************************************/
static void rm_can_sw_routing_handle_can_rx (can_callback_args_t const * p_can_args)
{
    /* Get control context */
    can_sw_routing_can_context_t const   * p_can_context = (can_sw_routing_can_context_t const *) p_can_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    can_sw_routing_instance_ctrl_t const * p_ctrl        =
        (can_sw_routing_instance_ctrl_t const *) p_can_context->p_ctrl;                                                  /* PRQA S 0316 # Advisory R-11.5 */
    can_instance_t const * p_can         = p_ctrl->pp_can[p_can_context->driver_index];
    fsp_err_t              err           = FSP_SUCCESS;
    can_buffer_t           target_buffer = CAN_BUFFER_TX_SINGLE_0;
    uint32_t               target_driver = 0U;

    can_frame_t               * p_can_tx_frame = (can_frame_t *) p_ctrl->p_can_tx_frame;
    can_frame_t               * p_can_rx_frame = (can_frame_t *) p_ctrl->p_can_rx_frame;
    can_routing_callback_args_t args           = {0};
    uint32_t driver_src = p_can_context->driver_index;

    args.p_context = p_ctrl->p_context;

    if (p_ctrl->p_callback != NULL)
    {
        /* Notify event to user */
        args.event  = CAN_EVENT_RX_COMPLETE;
        args.driver = driver_src;
        args.buffer = p_can_args->buffer; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call user callback */
        rm_can_sw_routing_call_callback(p_ctrl, &args);
    }

    while (err == FSP_SUCCESS)
    {
        /*Read frame of received message*/
        err = p_can->p_api->read(p_can->p_ctrl, p_can_args->buffer, p_can_rx_frame); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (err != FSP_SUCCESS)
        {
            return;
        }

        /* Get matching rule */
        can_sw_routing_entry_t const * p_can_table =
            rm_can_sw_routing_get_can_table(p_ctrl, driver_src, p_can_rx_frame);

        if (p_can_table != NULL)
        {
            /* Set frame information */
            p_can_tx_frame->id               = p_can_rx_frame->id;
            p_can_tx_frame->data_length_code = p_can_rx_frame->data_length_code;
            p_can_tx_frame->id_mode          = p_can_rx_frame->id_mode;

            /*Convert frame to target routing frame*/
            rm_can_sw_routing_convert_frame(p_can_table, p_can_tx_frame);

            /* Copy data frame */
            (void) memcpy(p_can_tx_frame->data, p_can_rx_frame->data, p_can_rx_frame->data_length_code);

            /* CAN driver to send */
            target_driver = p_can_table->target_driver;
            target_buffer = p_can_table->target_buffer;

            /* Transmit CAN Data */
            while (target_driver != 0U)
            {
                /* Get the selected CAN driver */
                uint8_t can_driver = (uint8_t) ((uint32_t) CAN_SW_ROUTING_GETBIT(target_driver) - 1U); /* PRQA S 3469 # Advisory D-4.9 */

                rm_can_sw_routing_transmit_frame(p_ctrl, target_buffer, can_driver);

                /* Clear send request of the drivers */
                target_driver &= ~((uint32_t) 1U << can_driver);
            }
        }
    }
}

/*******************************************************************************************************************//**
 * Search ID that match CAN Routing table
 *
 * @param[in]     p_ctrl                Pointer to CAN Routing instance control block.
 * @param[in]     p_frame               Pointer frame routing information.
 * @param[in]     driver                Driver source for routing.
 **********************************************************************************************************************/
static inline can_sw_routing_entry_t * rm_can_sw_routing_get_can_table (can_sw_routing_instance_ctrl_t const * p_ctrl,
                                                                        uint32_t                               driver,
                                                                        can_frame_t const                    * p_frame)
{
    uint32_t id_masked        = 0;
    uint32_t idswtbl_masked   = 0;
    uint32_t ide_masked       = 0;
    uint32_t ideswtbl_masked  = 0;
    uint32_t type_masked      = 0;
    uint32_t typeswtbl_masked = 0;

    /* Get table to routing */
    can_sw_routing_entry_t * p_driver_routing_table = (p_ctrl->p_can_table->pp_routing_table[driver]);

    for (uint8_t table_index = 0; table_index < p_ctrl->p_can_table->numbers_of_rule[driver]; table_index++)
    {
        can_sw_routing_entry_t * p_entry = &p_driver_routing_table[table_index];

        /* Mask id to compare */
        if (p_entry->id_mode_mask != 0U)
        {
            id_masked      = p_frame->id & p_entry->id_mask;
            idswtbl_masked = p_entry->id & p_entry->id_mask;
        }
        else
        {
            /* Check id of frame is standard or extended */
            if (CAN_ID_MODE_STANDARD != p_frame->id_mode)
            {
                /* Mask id extended to compare */
                id_masked      = p_frame->id & CAN_SW_ROUTING_ID_EXTENDED_MASK & p_entry->id_mask;
                idswtbl_masked = p_entry->id & CAN_SW_ROUTING_ID_EXTENDED_MASK & p_entry->id_mask;
            }
            else
            {
                /* Mask id standard to compare */
                id_masked      = p_frame->id & CAN_SW_ROUTING_ID_STANDARD_MASK & p_entry->id_mask;
                idswtbl_masked = p_entry->id & CAN_SW_ROUTING_ID_STANDARD_MASK & p_entry->id_mask;
            }
        }

        /* Mask ide and type message to compare */
        ide_masked       = (uint32_t) p_frame->id_mode & p_entry->id_mode_mask;
        ideswtbl_masked  = (uint32_t) p_entry->id_mode & p_entry->id_mode_mask;
        type_masked      = (uint32_t) p_frame->type & p_entry->type_mask;
        typeswtbl_masked = (uint32_t) p_entry->type & p_entry->type_mask;

        /* Check the similarity of received frame and expected frame for routing */
        if ((id_masked == idswtbl_masked) &&
            (ide_masked == ideswtbl_masked) &&
            (type_masked == typeswtbl_masked))
        {
            return p_entry;
        }
    }

    return NULL;
}

/*******************************************************************************************************************//**
 * Convert the current frame to target routing frame
 *
 * @param[in]     p_can_table                   Pointer to CAN Routing table.
 * @param[in]     p_can_tx_frame                Pointer to CAN transmit frame.
 **********************************************************************************************************************/
static inline void rm_can_sw_routing_convert_frame (can_sw_routing_entry_t const * p_can_table,
                                                    can_frame_t                  * p_can_tx_frame)
{
    /*Convert to CANFD frame without BRS*/
    if (CAN_SW_ROUTING_CAN_FORMAT_FD == p_can_table->frame_format)
    {
        p_can_tx_frame->format  = CAN_FRAME_FORMAT_FD;
        p_can_tx_frame->options = CAN_FRAME_OPTIONS_NONE;

        /*Calculate data length with max length is 64 for CANFD */
        p_can_tx_frame->data_length_code =
            (p_can_tx_frame->data_length_code > 64U) ? (uint16_t) 64U : p_can_tx_frame->data_length_code;
    }
    /*Convert to CANFD frame with BRS*/
    else if (CAN_SW_ROUTING_CAN_FORMAT_FD_BRS == p_can_table->frame_format)
    {
        p_can_tx_frame->options = CAN_FRAME_OPTIONS_BRS;
        p_can_tx_frame->format  = CAN_FRAME_FORMAT_FD;

        /*Calculate data length with max length is 64 for CANFD */
        p_can_tx_frame->data_length_code =
            (p_can_tx_frame->data_length_code > 64U) ? (uint16_t) 64U : p_can_tx_frame->data_length_code;
    }
    /*Convert to CANXL frame*/
    else if (CAN_SW_ROUTING_CAN_FORMAT_XL == p_can_table->frame_format)
    {
        p_can_tx_frame->format       = CAN_FRAME_FORMAT_XL;
        p_can_tx_frame->options      = CAN_FRAME_OPTIONS_NONE;
        p_can_tx_frame->vcid         = p_can_table->vcid;
        p_can_tx_frame->sdt          = p_can_table->sdt;
        p_can_tx_frame->accept_field = p_can_table->accept_field;
    }
    /*Convert to CANXL frame with SEC option*/
    else if (CAN_SW_ROUTING_CAN_FORMAT_XL_SEC == p_can_table->frame_format)
    {
        p_can_tx_frame->format       = CAN_FRAME_FORMAT_XL;
        p_can_tx_frame->options      = CAN_FRAME_OPTIONS_SEC;
        p_can_tx_frame->vcid         = p_can_table->vcid;
        p_can_tx_frame->sdt          = p_can_table->sdt;
        p_can_tx_frame->accept_field = p_can_table->accept_field;
    }
    /*Convert to Classical CAN frame*/
    else
    {
        p_can_tx_frame->options = CAN_FRAME_OPTIONS_NONE;

        /*Calculate data length with max length is 8 for CANC */
        p_can_tx_frame->data_length_code =
            (p_can_tx_frame->data_length_code > 8U) ? (uint16_t) 8U : p_can_tx_frame->data_length_code;
    }
}

/*******************************************************************************************************************//**
 * Transmit the current frame to the target driver
 *
 * @param[in]     p_ctrl                Pointer to CAN instance control block.
 * @param[in]     target_buffer         Target buffer to route to expected driver.
 * @param[in]     target_driver         Target driver for routing.
 **********************************************************************************************************************/
static inline void rm_can_sw_routing_transmit_frame (can_sw_routing_instance_ctrl_t const * p_ctrl,
                                                     can_buffer_t                           target_buffer,
                                                     uint32_t                               target_driver)
{
    can_instance_t const * p_can_target;

    /* Transmit data */
    p_can_target = p_ctrl->pp_can[target_driver];

    /* Send CAN frame */
    p_can_target->p_api->write(p_can_target->p_ctrl, target_buffer, p_ctrl->p_can_tx_frame);
}
