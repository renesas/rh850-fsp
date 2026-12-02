/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "r_lps.h"  /* PRQA S 0380 */
#include "r_lps_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "LPS" in ASCII, used to determine if the module is open */
#define LPS_OPEN            (0x4C5053U)
#define LPS_CLOSED          (0x00000000U)

/* Bit shifting */
#define LPS_BIT_SHIFT_2     (2U)
#define LPS_BIT_SHIFT_4     (4U)
#define LPS_BIT_SHIFT_7     (7U)

#define LPS_BIT_SHIFT_8     (8U)
#define LPS_BIT_SHIFT_16    (16U)
#define LPS_BIT_SHIFT_24    (24U)

/* Bit mask constants for field extraction */
#define LPS_MSK_1BITS       (0x01U)
#define LPS_MSK_2BITS       (0x03U)
#define LPS_MSK_3BITS       (0x07U)
#define LPS_MSK_8BITS       (0xFFU)    /* PRQA S 1534 # Advisory R-2.5 */
#define LPS_MSK_24BITS      (0xFFFFFFU)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void lps_hardware_initialize(lps_instance_ctrl_t * const p_instance_ctrl, lps_cfg_t const * const p_cfg);
static void r_lps_call_callback (lps_instance_ctrl_t const * p_ctrl, lps_callback_args_t * p_arg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
/* PRQA S 3449 ++ # DP_MSR_R-8.5_UC1 */
/* PRQA S 3451 ++ # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void lps_int_port_polling_end_isr(void);
/* PRQA S 3451 -- */
/* PRQA S 3449 -- */
/* PRQA S 3449 ++ # DP_MSR_R-8.5_UC1 */
/* PRQA S 3451 ++ # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void lps_int_digital_port_error_isr(void);
/* PRQA S 3451 -- */
/* PRQA S 3449 -- */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* LPS Implementation of LPS Driver  */
const lps_api_t g_lps_on_lps =   /* PRQA S 1502 # Advisory R-2.8 */
{
    .open        = R_LPS_Open,  /* PRQA S 3635 # Advisory R-17.12 */
    .start       = R_LPS_Start, /* PRQA S 3635 # Advisory R-17.12 */
    .stop        = R_LPS_Stop,  /* PRQA S 3635 # Advisory R-17.12 */
    .close       = R_LPS_Close, /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet = R_LPS_CallbackSet, /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet   = R_LPS_StatusGet,   /* PRQA S 3635 # Advisory R-17.12 */
};

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 1505 ++ # Advisory R-8.7 */ /* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * Initializes the LPS module and applies configurations. Implements @ref lps_api_t::open.
 *
 * @param[in]  p_ctrl                     Pointer to control block.
 * @param[in]  p_cfg                      Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                    Initialization was successful.
 * @retval FSP_ERR_ALREADY_OPEN           Module is already open.
 * @retval FSP_ERR_ASSERTION              A required input pointer is NULL.
 **********************************************************************************************************************/
/* PRQA S 0292 -- */
fsp_err_t R_LPS_Open (lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg)
{
    /* Get pointer to instance control structure */
    lps_instance_ctrl_t * p_instance_ctrl = (lps_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if LPS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    if (LPS_MODE_ANALOG != p_cfg->mode)
    {
        FSP_ASSERT(NULL != p_cfg->p_extend);
    }
    FSP_ERROR_RETURN(LPS_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Performs hardware initialization of the LPS */
    lps_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Set state to open */
    p_instance_ctrl->open = LPS_OPEN;

    /* Return the error code. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Close the LPS operation in Digital Input Mode and Analog Input mode.
 * Implements @ref lps_api_t::close
 *
 * @param[in]  p_ctrl                  Pointer to control block.
 *
 * @retval FSP_SUCCESS                 LPS module is initialization mode successfully.
 * @retval FSP_ERR_NOT_OPEN            Driver has not been initialized.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_LPS_Close (lps_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    lps_instance_ctrl_t * p_instance_ctrl = (lps_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if LPS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(LPS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Digital input mode is disable */
    p_instance_ctrl->p_reg->SCTLR_b.DPEN = (uint8_t) LPS_DPEN_DIGITAL_DISABLE; /* PRQA S 0662 */

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)

    /* Analog input mode is disable */
    p_instance_ctrl->p_reg->SCTLR_b.ADEN = (uint8_t) LPS_ADEN_ANALOG_DISABLE; /* PRQA S 0662 */
#endif

    /* Disable interrupts. */
    if (FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->port_polling_end_irq)
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->port_polling_end_irq);
    }

    if (FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->digital_port_error_irq)
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->digital_port_error_irq);
    }

    /* Set state to closed */
    p_instance_ctrl->open = LPS_CLOSED;

    /* Return the error code. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start the LPS operation in Digital Input Mode and Analog Input mode.
 * Implements @ref lps_api_t::start
 *
 * @param[in]  p_ctrl                  Pointer to control block.
 * @param[in]  p_cfg                   Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                 LPS module is start mode successfully.
 * @retval FSP_ERR_NOT_OPEN            Driver has not been initialized.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_LPS_Start (lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg)
{
    /* Get pointer to instance control structure */
    lps_instance_ctrl_t * p_instance_ctrl = (lps_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if LPS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(LPS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    /* Enable digital mode */
    if (LPS_MODE_DIGITAL == p_cfg->mode)
    {
        /* Digital input mode is enabled */
        p_instance_ctrl->p_reg->SCTLR_b.DPEN = (uint8_t) LPS_DPEN_DIGITAL_ENABLE;  /* PRQA S 0662 */
    }

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)
    else if (LPS_MODE_ANALOG == p_cfg->mode)
    {
        /* Analog input mode is enabled */
        p_instance_ctrl->p_reg->SCTLR_b.ADEN = (uint8_t) LPS_ADEN_ANALOG_ENABLE;  /* PRQA S 0662 */
    }
#endif

    else if (LPS_MODE_DIGITAL_AND_ANALOG == p_cfg->mode)
    {
        /* Digital input mode is enabled */
        p_instance_ctrl->p_reg->SCTLR_b.DPEN = (uint8_t) LPS_DPEN_DIGITAL_ENABLE;  /* PRQA S 0662 */

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)

        /* Analog input mode is enabled */
        p_instance_ctrl->p_reg->SCTLR_b.ADEN = (uint8_t) LPS_ADEN_ANALOG_ENABLE;  /* PRQA S 0662 */
#endif
    }

    else
    {
        /* Do nothing. */
    }    

    /* Return the error code. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop the LPS operation in Digital Input Mode and Analog Input mode.
 * Implements @ref lps_api_t::stop
 *
 * @param[in]  p_ctrl                  Pointer to control block.
 * @param[in]  p_cfg                   Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                 LPS module is stop mode successfully.
 * @retval FSP_ERR_NOT_OPEN            Driver has not been initialized.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_LPS_Stop (lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg)
{
    /* Get pointer to instance control structure */
    lps_instance_ctrl_t * p_instance_ctrl = (lps_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LPS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN(LPS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    if (LPS_MODE_DIGITAL == p_cfg->mode)
    {
        /* Digital input mode is disable */
        p_instance_ctrl->p_reg->SCTLR_b.DPEN = (uint8_t) LPS_DPEN_DIGITAL_DISABLE;  /* PRQA S 0662 */
    }

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)
    else if (LPS_MODE_ANALOG == p_cfg->mode)
    {
        /* Analog input mode is disable */
        p_instance_ctrl->p_reg->SCTLR_b.ADEN = (uint8_t) LPS_ADEN_ANALOG_DISABLE;  /* PRQA S 0662 */
    }
#endif

    else if (LPS_MODE_DIGITAL_AND_ANALOG == p_cfg->mode)
    {
        /* Digital input mode is disable */
        p_instance_ctrl->p_reg->SCTLR_b.DPEN = (uint8_t) LPS_DPEN_DIGITAL_DISABLE; /* PRQA S 0662 */

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)

        /* Analog input mode is disable */
        p_instance_ctrl->p_reg->SCTLR_b.ADEN = (uint8_t) LPS_ADEN_ANALOG_DISABLE;  /* PRQA S 0662 */
#endif
    }

    else
    {
        /* Do nothing. */
    }    

    /* Return the error code. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref lps_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback is updated successfully.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_LPS_CallbackSet (lps_ctrl_t * const          p_ctrl,
                             void (                    * p_callback)(lps_callback_args_t * p_arg),
                             void * const                p_context,
                             lps_callback_args_t * const p_callback_memory)
{
    lps_instance_ctrl_t * p_instance_ctrl = (lps_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LPS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(LPS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback = p_callback;

    p_instance_ctrl->p_context = p_context;

    p_instance_ctrl->p_callback_memory = p_callback_memory;

    /* Return the error code. */
    return FSP_SUCCESS;
}

/******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to LPS instance control block
 * @param[in]     p_arg      Pointer to argument on stack
 *
 *********************************************************************************************************************/
/* PRQA S 3673 ++ # Advisory R-8.13 */
static void r_lps_call_callback (lps_instance_ctrl_t const * p_ctrl, lps_callback_args_t * p_arg)
{
    /* Set data to identify callback to user, then call user callback. */
    lps_callback_args_t args;
    FSP_PARAMETER_NOT_USED(p_arg);

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    lps_callback_args_t * p_args = p_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->p_context = p_ctrl->p_context;
    p_ctrl->p_callback(p_args);

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }

}

/*******************************************************************************************************************//**
 * Gets the current status of the LPS.
 * Implements @ref lps_api_t::statusGet
 *
 * @param[in]  p_ctrl                  Pointer to control block.
 * @param[in]  p_status                Pointer to current status structure.
 *
 * @retval FSP_SUCCESS                 Status retrieved successfully.
 * @retval FSP_ERR_NOT_OPEN            The control block has not been opened.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_LPS_StatusGet (lps_ctrl_t const * const p_ctrl, lps_status_t * const p_status)
{
    /* Get pointer to instance control structure */
    lps_instance_ctrl_t const * p_instance_ctrl = (lps_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if LPS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(LPS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get status state */
    p_status->state = (0U == p_instance_ctrl->p_reg->SOSTR_b.SOF) ? LPS_STATE_INITIAL : LPS_STATE_IN_PROGRESS; /* PRQA S 0662 */

    /* Return the error code. */
    return FSP_SUCCESS;
}

/* PRQA S 1505 -- */
/*******************************************************************************************************************//**
 * Performs hardware initialization of the LPS.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to LPS configuration.
 **********************************************************************************************************************/
static void lps_hardware_initialize (lps_instance_ctrl_t * const p_instance_ctrl, lps_cfg_t const * const p_cfg)
{
    lps_extended_cfg_t const * p_extend = (lps_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize control structure.  */
    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->p_reg = (R_LPS_Type *) R_LPS_BASE; /* PRQA S 0306 # Advisory R-11.4 */

    uint8_t sctlr_val = 0;

    /* Clear Event Flag */
    p_instance_ctrl->p_reg->EVFR_b.DINEVF = (uint8_t) LPS_RESULT_COMPARISON_MATCH; /* PRQA S 0662 */

    /* Setting Count Value Register */
    if (LPS_MODE_DIGITAL == p_cfg->mode)
    {
        p_instance_ctrl->p_reg->CNTVAL_b.CNT0n = p_cfg->cnt_digital; /* PRQA S 0662 */
    }

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)
    else if (LPS_MODE_ANALOG == p_cfg->mode)
    {
        p_instance_ctrl->p_reg->CNTVAL_b.CNT1n = p_cfg->cnt_analog; /* PRQA S 0662 */
    }
#endif
    else if (LPS_MODE_DIGITAL_AND_ANALOG == p_cfg->mode)
    {
        p_instance_ctrl->p_reg->CNTVAL_b.CNT0n = p_cfg->cnt_digital; /* PRQA S 0662 */

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0010U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x1000U || BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0001U)
        p_instance_ctrl->p_reg->CNTVAL_b.CNT1n = p_cfg->cnt_analog; /* PRQA S 0662 */
#endif
    }

    else
    {
        /* Do nothing. */
    }    

    /* Check digital mode */
    if ((LPS_MODE_ANALOG) != (p_cfg->mode))
    {
        /* Setting LPS Control Register */
        /* TJIS is split in hardware: TJIS[1:0] are bits 3:2 and TJIS[2] is bit 7. */
        sctlr_val |= (uint8_t) (((((uint32_t) p_cfg->tjis_select) & LPS_MSK_2BITS) << LPS_BIT_SHIFT_2) |
                               ((((uint32_t) p_cfg->numdp_time) & LPS_MSK_3BITS) << LPS_BIT_SHIFT_4) |
                               (((((uint32_t) p_cfg->tjis_select) >> LPS_BIT_SHIFT_2) & LPS_MSK_1BITS) << LPS_BIT_SHIFT_7));

        p_instance_ctrl->p_reg->SCTLR = sctlr_val; /* PRQA S 0662 */

        /* Set expected value in the DPDSR0 register */
#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT != 0x0100U)
        p_instance_ctrl->p_reg->DPDSR0 = (p_extend->expected_data_value_dpin0[0]) & LPS_MSK_24BITS; /* PRQA S 0662 */
#endif

        /* Set expected value in the DPDSRM register */
        p_instance_ctrl->p_reg->DPDSRM = (p_extend->expected_data_value_dpin1_4[1]) | /* PRQA S 0662 */
                                         (p_extend->expected_data_value_dpin1_4[2] << LPS_BIT_SHIFT_8) |
                                         (p_extend->expected_data_value_dpin1_4[3] << LPS_BIT_SHIFT_16) |
                                         (p_extend->expected_data_value_dpin1_4[4] << LPS_BIT_SHIFT_24);

        /* Set expected value in the DPDSRH register */
        p_instance_ctrl->p_reg->DPDSRH = ((p_extend->expected_data_value_dpin5_7[5]) | /* PRQA S 0662 */
                                         (p_extend->expected_data_value_dpin5_7[6] <<
                                          LPS_BIT_SHIFT_8) |
                                         (p_extend->expected_data_value_dpin5_7[7] <<
                                          LPS_BIT_SHIFT_16)) & LPS_MSK_24BITS;

#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT != 0x0100U)                                          
        /* Set the port to be checked in the DPSELR0 register */
        p_instance_ctrl->p_reg->DPSELR0 = (p_extend->comparison_target_data_dpin0[0]) & LPS_MSK_24BITS; /* PRQA S 0662 */
#endif

        /* Set the port to be checked in the DPSELRM register */
        p_instance_ctrl->p_reg->DPSELRM = (p_extend->comparison_target_data_dpin1_4[1]) | /* PRQA S 0662 */
                                          (p_extend->comparison_target_data_dpin1_4[2] <<
                                           LPS_BIT_SHIFT_8) |
                                          (p_extend->comparison_target_data_dpin1_4[3] <<
                                           LPS_BIT_SHIFT_16) |
                                          (p_extend->comparison_target_data_dpin1_4[4] <<
                                           LPS_BIT_SHIFT_24);

        /* Set the port to be checked in the DPSELRH register */
        p_instance_ctrl->p_reg->DPSELRH = ((p_extend->comparison_target_data_dpin5_7[5]) | /* PRQA S 0662 */
                                          (p_extend->comparison_target_data_dpin5_7[6] <<
                                           LPS_BIT_SHIFT_8) |
                                          (p_extend->comparison_target_data_dpin5_7[7] <<
                                           LPS_BIT_SHIFT_16)) & LPS_MSK_24BITS;
#if (BSP_FEATURE_LPS_SUPPORTED_VARIANT == 0x0100U)
        p_instance_ctrl->p_reg->DPDSR0  = (p_extend->expected_data_value_dpin0[0]) & LPS_MSK_8BITS;
        p_instance_ctrl->p_reg->DPSELR0 = (p_extend->comparison_target_data_dpin0[0]) & LPS_MSK_8BITS;
#endif
    }
    else
    {
        /* Do nothing. */
    }

    /* Enable port polling end interrupts */
    if (FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->port_polling_end_irq)
    {
        R_BSP_IrqCfgEnable(p_instance_ctrl->p_cfg->port_polling_end_irq,
                           p_instance_ctrl->p_cfg->port_polling_end_ipl,
                           p_instance_ctrl);
    }

    /* Enable digital port error interrupts */
    if (FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->digital_port_error_irq)
    {
        R_BSP_IrqCfgEnable(p_instance_ctrl->p_cfg->digital_port_error_irq,
                           p_instance_ctrl->p_cfg->digital_port_error_ipl,
                           p_instance_ctrl);
    }
}

/***********************************************************************************************************************
 * Interrupt Digital port error service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void lps_int_digital_port_error_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear the IR bit after calling the user callback so that if the condition is cleared the ISR will not
     * be called again. */
    R_BSP_IrqStatusClear(irq);

    lps_instance_ctrl_t const * p_ctrl = (lps_instance_ctrl_t const *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    lps_callback_args_t args;

    if (NULL != p_ctrl)
    {
        if (NULL != p_ctrl->p_callback)
        {
            /* Call callback with provided error source and interrupt type */
            r_lps_call_callback(p_ctrl, &args);
        }
        
        if (0U != p_ctrl->p_reg->EVFR_b.DINEVF) /* PRQA S 0662 */
        {
            /* Clear Flag */
            p_ctrl->p_reg->EVFR_b.DINEVF = (uint8_t) LPS_RESULT_COMPARISON_MATCH; /* PRQA S 0662 */
        }
    }
    
    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***********************************************************************************************************************
 * Interrupt Port polling end service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void lps_int_port_polling_end_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear the IR bit after calling the user callback so that if the condition is cleared the ISR will not
     * be called again. */
    R_BSP_IrqStatusClear(irq);

    lps_instance_ctrl_t const * p_ctrl = (lps_instance_ctrl_t const *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    lps_callback_args_t args;

    if ((NULL != p_ctrl) && (NULL != p_ctrl->p_callback))
    {
        /* Call callback with provided error source and interrupt type */
        r_lps_call_callback(p_ctrl, &args);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
