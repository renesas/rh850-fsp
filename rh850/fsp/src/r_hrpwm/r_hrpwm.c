/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_hrpwm.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "HRPW" in ASCII, used to determine if channel is open. */
#define HRPWM_OPEN    (0x48525057U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
static fsp_err_t r_hrpwm_open_param_checking(hrpwm_instance_ctrl_t * p_instance_ctrl, timer_cfg_t const * const p_cfg);

#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** HRPWM Implementation of General Timer Driver  */
const timer_api_t g_timer_on_hrpwm =   /* PRQA S 1502 # Advisory R-2.8 */
{
    .open      = R_HRPWM_Open,         /* PRQA S 3635 EOF # Advisory R-17.12 */
    .start     = R_HRPWM_Start,
    .reset     = R_HRPWM_Reset,
    .statusGet = R_HRPWM_StatusGet,
    .close     = R_HRPWM_Close
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup HRPWM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Initializes the HRPWM module instance.
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization was successful.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_HRPWM_Open has already been called for this p_ctrl.
 * @retval FSP_ERR_IP_CHANNEL_NOT_PRESENT  Requested channel number is not available on HRPWM.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316 EOF # Advisory R-11.5 */

    const hrpwm_extended_cfg_t * p_ext;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 EOF # DP_MSR_R-20.7_UC1 */
    fsp_err_t err = r_hrpwm_open_param_checking(p_instance_ctrl, p_cfg);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
#endif

    p_ext = (const hrpwm_extended_cfg_t *) p_cfg->p_extend;

    p_instance_ctrl->p_reg = (R_HRPWM0_Type *) R_HRPWM0; /* PRQA S 0306 # Advisory R-11.4*/

    p_instance_ctrl->p_cfg = p_cfg;

    /* Set HRPnDLYCTR.DLYRST = 1 and HRPnDLYCTR.DLLEN = 1 (to reset HRPWM) */
    p_instance_ctrl->p_reg->HRPnDLYCTR_b.DLYRST = 1U; /* PRQA S 0662 EOF # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_instance_ctrl->p_reg->HRPnDLYCTR_b.DLLEN = 1U;

    /* Wait for the DLL lock-in time elapsed - DLL Lockup time (OFF->ON), Maximum 30us */
    R_BSP_SoftwareDelay(30, BSP_DELAY_UNITS_MICROSECONDS);

    /* Enabling the PWM delay circuit - Set HRPnDLYEN.DLYEN = 1 */
    if (HRPWM_PWM_CIRCUIT_CHANNEL_ENABLE == p_ext->pwm_circuit_channel)
    {
        p_instance_ctrl->p_reg->HRPnDLYEN |= (uint16_t) (p_ext->output_channel);
    }

    /* Set context pointers */
    p_instance_ctrl->p_context = p_cfg->p_context;

    p_instance_ctrl->open = HRPWM_OPEN;

    /* All done.  */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Starts HRPWM.
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 HRPWM started successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl is null.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_Start (timer_ctrl_t * const p_ctrl)                           /* PRQA S 3673 EOF # Rule-8.13 */
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Rule-8.13 */

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Start HRPWM */
    p_instance_ctrl->p_reg->HRPnDLYCTR_b.DLYRST = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Retrieves the current state and counter value stores them in p_status.
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Read Output Delay Value Update Flag Register. */
    p_status->counter = p_instance_ctrl->p_reg->HRPnDLYRSF;

    /* DLL Enable */
    p_status->state = (timer_state_t) p_instance_ctrl->p_reg->HRPnDLYCTR_b.DLLEN; /* PRQA S 4342 # Advisory R-10.5 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stops counter, disables interrupts, disables output pins, and clears internal driver data.
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                 Timer closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_Close (timer_ctrl_t * const p_ctrl)
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    uint16_t hrpndlyen = p_instance_ctrl->p_reg->HRPnDLYEN;

    /* Disable the PWM delay circuit */
    p_instance_ctrl->p_reg->HRPnDLYEN &= (~hrpndlyen);

    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief HRPWM Reset.
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                 Timer reset.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_Reset (timer_ctrl_t * const p_ctrl)
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif
    p_instance_ctrl->p_reg->HRPnDLYCTR_b.DLYRST = 1U;

    p_instance_ctrl->p_reg->HRPnDLYCTR_b.DLLEN = 1U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Output Delay Value Update Flag Clearing - HRPWM.
 *
 * @retval FSP_SUCCESS                 Output Delay Value Update Flag Clearing Success.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT    Channel number is out of range (must be in the range 0 to 11).
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_ClearRsf (timer_ctrl_t * const p_ctrl) /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    const hrpwm_extended_cfg_t * p_ext = (const hrpwm_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    uint32_t            reg_index      = (uint32_t) p_ext->output_delay_register;
    volatile uint32_t * p_rsfclr       = (volatile uint32_t *) &(p_instance_ctrl->p_reg->HRPnRSFCLR);

    fsp_err_t err = FSP_SUCCESS;

    uint32_t bit_pos = (uint32_t) (reg_index * 2U);
    uint32_t mask    = 0U;

    switch (p_ext->output_delay)
    {
        case HRPWM_OUTPUT_DELAY_RISING:
        {
            mask      = ((uint32_t) 1U << bit_pos);
            *p_rsfclr = mask;
            break;
        }

        case HRPWM_OUTPUT_DELAY_FALLING:
        {
            mask      = ((uint32_t) 1U << (bit_pos + 1U));
            *p_rsfclr = mask;
            break;
        }

        case HRPWM_OUTPUT_DELAY_BOTH:
        {
            mask      = ((uint32_t) 3U << bit_pos);
            *p_rsfclr = mask;
            break;
        }

        default:
        {
            err = FSP_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief PWM Delay Value Setting - HRPWM.
 *
 * @retval FSP_SUCCESS                 PWM Delay Value Setting Success.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL or Invalid Output Delay.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_PwmDelayValueSetting (timer_ctrl_t * const p_ctrl)
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    const hrpwm_extended_cfg_t * p_ext = (const hrpwm_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (HRPWM_OUTPUT_DELAY_RISING == p_ext->output_delay)
    {
        switch (p_ext->output_delay_register)
        {
            case HRPWM_OUTPUT_DELAY_REGISTER1:
            {
                p_instance_ctrl->p_reg->HRPnDLYR1 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER2:
            {
                p_instance_ctrl->p_reg->HRPnDLYR2 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER3:
            {
                p_instance_ctrl->p_reg->HRPnDLYR3 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER4:
            {
                p_instance_ctrl->p_reg->HRPnDLYR4 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER5:
            {
                p_instance_ctrl->p_reg->HRPnDLYR5 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER6:
            {
                p_instance_ctrl->p_reg->HRPnDLYR6 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER7:
            {
                p_instance_ctrl->p_reg->HRPnDLYR7 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER8:
            {
                p_instance_ctrl->p_reg->HRPnDLYR8 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER9:
            {
                p_instance_ctrl->p_reg->HRPnDLYR9 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER10:
            {
                p_instance_ctrl->p_reg->HRPnDLYR10 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER11:
            {
                p_instance_ctrl->p_reg->HRPnDLYR11 = (uint8_t) p_ext->rising_output_delay;
                break;
            }

            default:
            {
                p_instance_ctrl->p_reg->HRPnDLYR0 = (uint8_t) p_ext->rising_output_delay;
                break;
            }
        }
    }
    else if (HRPWM_OUTPUT_DELAY_FALLING == p_ext->output_delay)
    {
        switch (p_ext->output_delay_register)
        {
            case HRPWM_OUTPUT_DELAY_REGISTER1:
            {
                p_instance_ctrl->p_reg->HRPnDLYF1 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER2:
            {
                p_instance_ctrl->p_reg->HRPnDLYF2 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER3:
            {
                p_instance_ctrl->p_reg->HRPnDLYF3 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER4:
            {
                p_instance_ctrl->p_reg->HRPnDLYF4 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER5:
            {
                p_instance_ctrl->p_reg->HRPnDLYF5 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER6:
            {
                p_instance_ctrl->p_reg->HRPnDLYF6 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER7:
            {
                p_instance_ctrl->p_reg->HRPnDLYF7 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER8:
            {
                p_instance_ctrl->p_reg->HRPnDLYF8 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER9:
            {
                p_instance_ctrl->p_reg->HRPnDLYF9 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER10:
            {
                p_instance_ctrl->p_reg->HRPnDLYF10 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER11:
            {
                p_instance_ctrl->p_reg->HRPnDLYF11 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            default:
            {
                p_instance_ctrl->p_reg->HRPnDLYF0 = (uint8_t) p_ext->falling_output_delay;
                break;
            }
        }
    }
    else if (HRPWM_OUTPUT_DELAY_BOTH == p_ext->output_delay)
    {
        switch (p_ext->output_delay_register)
        {
            case HRPWM_OUTPUT_DELAY_REGISTER1:
            {
                p_instance_ctrl->p_reg->HRPnDLYR1 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF1 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER2:
            {
                p_instance_ctrl->p_reg->HRPnDLYR2 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF2 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER3:
            {
                p_instance_ctrl->p_reg->HRPnDLYR3 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF3 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER4:
            {
                p_instance_ctrl->p_reg->HRPnDLYR4 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF4 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER5:
            {
                p_instance_ctrl->p_reg->HRPnDLYR5 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF5 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER6:
            {
                p_instance_ctrl->p_reg->HRPnDLYR6 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF6 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER7:
            {
                p_instance_ctrl->p_reg->HRPnDLYR7 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF7 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER8:
            {
                p_instance_ctrl->p_reg->HRPnDLYR8 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF8 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER9:
            {
                p_instance_ctrl->p_reg->HRPnDLYR9 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF9 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER10:
            {
                p_instance_ctrl->p_reg->HRPnDLYR10 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF10 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER11:
            {
                p_instance_ctrl->p_reg->HRPnDLYR11 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF11 = (uint8_t) p_ext->falling_output_delay;
                break;
            }

            default:
            {
                p_instance_ctrl->p_reg->HRPnDLYR0 = (uint8_t) p_ext->rising_output_delay;
                p_instance_ctrl->p_reg->HRPnDLYF0 = (uint8_t) p_ext->falling_output_delay;
                break;
            }
        }
    }
    else
    {
        return FSP_ERR_ASSERTION;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configuration Over Current Detection - HRPWM.
 *
 * @retval FSP_SUCCESS                 Configuration Over Current Detection.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_HRPWM_ConfigOverCurrentDetection (timer_ctrl_t * const p_ctrl)
{
    hrpwm_instance_ctrl_t * p_instance_ctrl = (hrpwm_instance_ctrl_t *) p_ctrl;

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((HRPWM_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif
    const hrpwm_extended_cfg_t * p_ext = (const hrpwm_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (HRPWM_HIGH_LOW_FIX_VALUE_CONTROL_ENABLE == p_ext->high_low_fix_value_control)
    {
        switch (p_ext->output_delay_register)
        {
            case HRPWM_OUTPUT_DELAY_REGISTER1:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN1 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX1   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER2:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN2 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX2   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER3:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN3 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX3   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER4:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN4 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX4   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER5:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN5 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX5   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER6:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN6 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX6   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER7:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN7 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX7   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER8:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN8 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX8   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER9:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN9 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX9   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER10:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN10 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX10   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            case HRPWM_OUTPUT_DELAY_REGISTER11:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN11 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX11   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }

            default:
            {
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIXEN0 = 1U;
                p_instance_ctrl->p_reg->HRPnHLFIXCTR_b.HLFIX0   = (uint8_t) p_ext->high_low_fix_value;
                break;
            }
        }
    }

    return FSP_SUCCESS;
}

/** @} (end addtogroup HRPWM) */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

#if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)

/*******************************************************************************************************************//**
 * Parameter checking for R_HRPWM_Open.
 *
 * @param[in] p_instance_ctrl          Pointer to instance control structure.
 * @param[in] p_cfg                    Configuration structure for this instance
 *
 * @retval FSP_SUCCESS                 Initialization was successful.
 * @retval FSP_ERR_ASSERTION           A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        R_HRPWM_Open has already been called for this p_ctrl.
 * @retval FSP_ERR_IP_CHANNEL_NOT_PRESENT  Requested channel number is not available on HRPWM.
 **********************************************************************************************************************/
static fsp_err_t r_hrpwm_open_param_checking (hrpwm_instance_ctrl_t * p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
 #if (HRPWM_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_cfg);
    FSP_ERROR_RETURN((HRPWM_OPEN != (p_instance_ctrl->open)), FSP_ERR_ALREADY_OPEN);
 #endif
    FSP_ERROR_RETURN((0U != ((1U << (uint32_t) (p_cfg->channel)) & BSP_FEATURE_HRPWM_VALID_CHANNEL_MASK)),
                     FSP_ERR_IP_CHANNEL_NOT_PRESENT);

    return FSP_SUCCESS;
}

#endif                                 /* HRPWM_CFG_PARAM_CHECKING_ENABLE */
