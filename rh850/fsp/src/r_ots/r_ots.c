/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_ots.h"                     /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "r_ots_cfg.h"
#include <string.h>
#include <math.h>

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "OTS" in ASCII, used to determine if channel is open. */
#define OTS_OPEN               (0x004F5453U)

/* Common macro to enable bit */
#define OTS_PRV_ENABLE_BIT     (1U)

/* Common macro to disable bit */
#define OTS_PRV_DISABLE_BIT    (0U)

#define OTS_DIAG_THRESHOLD     (0x1000U)

#define OTS_CALCULATOR_SQUARE(X)    ((X) *(X)) /* PRQA S 3472 # Advisory D-4.9 */

#define OTS_KELVIN_OFFSET      (273.15F)

#define OTS_Q15_SCALE          (32768.0F)

/*  used OTS self-diagnosis */
#define OTS_DIAG_TEMP_MIN_K    (-44.0F)
#define OTS_DIAG_TEMP_MAX_K    (162.0F)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static uint16_t ots_calculate_border_value(ots_instance_ctrl_t * p_instance_ctrl, float threshold_value); /* PRQA S 5209 # Advisory D-4.6 */
static float    ots_calculate_measurement_value(ots_instance_ctrl_t * p_instance_ctrl);                   /* PRQA S 5209 # Advisory D-4.6 */

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ots_measurement_end_isr(void);                                               /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void ots_rise_or_drop_isr(void);                                                  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void ots_error_isr(void);                                                         /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* Filled in Interface API structure for this Instance. */
const temperature_sensor_api_t g_temperature_sensor_on_ots = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open             = R_OTS_Open,                          /* PRQA S 3635 # Advisory R-17.12 */
    .close            = R_OTS_Close,                         /* PRQA S 3635 # Advisory R-17.12 */
    .measurementStart = R_OTS_MeasurementStart,              /* PRQA S 3635 # Advisory R-17.12 */
    .measurementStop  = R_OTS_MeasurementStop,               /* PRQA S 3635 # Advisory R-17.12 */
    .measurementGet   = R_OTS_MeasurementValueGet,           /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet      = R_OTS_CallbackSet,                   /* PRQA S 3635 # Advisory R-17.12 */
    .selfDiagnosis    = R_OTS_SelfDiagnosis,                 /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet        = R_OTS_StatusGet,                     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup OTS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Open the OTS driver module.
 *
 * Implements @ref temperature_sensor_api_t::open
 *
 * Open the OTS driver module and initialize the driver control block according to the passed-in
 * configuration structure.
 *
 * @retval FSP_SUCCESS                    Successful open.
 * @retval FSP_ERR_ASSERTION              An input parameter is invalid.
 * @retval FSP_ERR_ALREADY_OPEN           The control structure is already opened.
 **********************************************************************************************************************/
fsp_err_t R_OTS_Open (temperature_sensor_ctrl_t * const p_ctrl, temperature_sensor_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl;                                   /* PRQA S 0316 # Advisory R-11.5 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    ots_extended_cfg_t const * p_extend = (ots_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Verify the control block has not already been initialized. */
    FSP_ERROR_RETURN(OTS_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#else
    ots_extended_cfg_t const * p_extend = (ots_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    volatile uint32_t * p_border_registers;
    uint8_t             sel_registers = 0U;
    uint8_t             otcr_reg;

    /* Set callback and context pointers, if configured */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    p_instance_ctrl->p_reg = (R_OTS0_Type *) R_OTS0;                              /* PRQA S 0306 # Advisory R-11.4 */

    p_instance_ctrl->p_cfg = p_cfg;

    p_border_registers = (volatile uint32_t *) (&p_instance_ctrl->p_reg->HTBRAU); /* PRQA S 0310, 0662, 3305 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-11.3_UC1 */

    /* Setting the temperature measurement mode.*/
    otcr_reg = (uint8_t) p_cfg->temperature_sensor_mode;

    /* Setting the Temperature Sensor Error.*/
    otcr_reg |= (p_extend->tsn_error << R_OTS0_OTCR_OTEE_Pos);

    /* Setting the Diagnosis.*/
    otcr_reg |= (p_extend->diagnosis_enable << R_OTS0_OTCR_SDE_Pos);

    /* Setting the Temperature Rise/Drop Interrupt */
    otcr_reg |= (p_extend->rise_drop_isr_enable << R_OTS0_OTCR_OTULIE_Pos);

    /* Setting the Temperature Alarm Error Enable */
    otcr_reg |= (p_extend->alarm_error_enable << R_OTS0_OTCR_OTABEE_Pos);

    p_instance_ctrl->p_reg->OTCR = otcr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting the Temperature Difference Limiting */
    p_instance_ctrl->p_reg->TDLR =           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                   (ots_calculate_border_value(p_instance_ctrl, p_extend->temperature_diff_limit) -
                                    ots_calculate_border_value(p_instance_ctrl, 0.0F));

    /* Setting the High/Low-Temperature Border */
    for (uint32_t threshold = (uint32_t) OTS_THRESHOLD_HIGH_TEMPERATURE_A_RISING;
         threshold < (uint32_t) OTS_NUM_OF_THRESHOLD;
         threshold++)
    {
        p_border_registers[sel_registers] =
            ots_calculate_border_value(p_instance_ctrl, p_extend->threshold_celsius[threshold]);
        sel_registers++;
    }

    /* Setting the temperature measurement end interrupt */
    if (BSP_IRQ_DISABLED != p_extend->measurement_end_ipl)
    {
        R_BSP_IrqCfgEnable(p_extend->measurement_end_irq, p_extend->measurement_end_ipl, p_instance_ctrl);
    }

    /* Setting the temperature rise or drop interrupt */
    if (BSP_IRQ_DISABLED != p_extend->tsn_error_ipl)
    {
        R_BSP_IrqCfgEnable(p_extend->tsn_error_irq, p_extend->tsn_error_ipl, p_instance_ctrl);
    }

    /* Setting the temperature sensor error interrupt */
    if (BSP_IRQ_DISABLED != p_extend->temperature_rise_drop_ipl)
    {
        R_BSP_IrqCfgEnable(p_extend->temperature_rise_drop_irq, p_extend->temperature_rise_drop_ipl, p_instance_ctrl);
    }

    /* Mark driver as open by initializing "OTS" in its ASCII equivalent. */
    p_instance_ctrl->open = OTS_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start measurement the OTS module driver.
 *
 * Implements @ref temperature_sensor_api_t::measurementStart
 *
 * @retval FSP_SUCCESS             The measurement was started successfully.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 * @retval FSP_ERR_IN_USE          Measurement has started.
 *
 **********************************************************************************************************************/
fsp_err_t R_OTS_MeasurementStart (temperature_sensor_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t             err             = FSP_SUCCESS;
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(OTS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (OTS_PRV_DISABLE_BIT == p_instance_ctrl->p_reg->OTFR_b.OTACT) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Starting temperature */
        p_instance_ctrl->p_reg->OTSTCR = OTS_PRV_ENABLE_BIT;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Return error to notify that temperature measurement started */
        err = FSP_ERR_IN_USE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Stop measurement the OTS module driver.
 *
 * Implements @ref temperature_sensor_api_t::measurementStop
 *
 * @retval FSP_SUCCESS             The measurement was stopped successfully.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 *
 **********************************************************************************************************************/
fsp_err_t R_OTS_MeasurementStop (temperature_sensor_ctrl_t * const p_ctrl)  /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(OTS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stopping temperature */
    p_instance_ctrl->p_reg->OTENDCR = OTS_PRV_ENABLE_BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Return the current measurement value.
 *
 * Implements @ref temperature_sensor_api_t::measurementGet
 *
 * @retval FSP_SUCCESS             The measurement value was obtained successfully.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 *
 **********************************************************************************************************************/
fsp_err_t R_OTS_MeasurementValueGet (temperature_sensor_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                     temperature_sensor_result_t     * p_result_celsius)
{
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_result_celsius);
    FSP_ERROR_RETURN(OTS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Based on the temperature data register, return the calculated measurement value */
    *p_result_celsius = ots_calculate_measurement_value(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implement
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            An input parameter is invalid.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_OTS_CallbackSet (temperature_sensor_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                             void (                                   * p_callback)(
                                 temperature_sensor_callback_args_t   * p_args),
                             void * const                               p_context,
                             temperature_sensor_callback_args_t * const p_callback_memory)
{
    /* Load module control from application */
    ots_instance_ctrl_t * p_ctrl = (ots_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(OTS_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_callback);
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get status the OTS module driver.
 *
 * Implements @ref temperature_sensor_api_t::statusGet
 *
 * @retval FSP_SUCCESS             The status was obtained successful.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 *
 **********************************************************************************************************************/
fsp_err_t R_OTS_StatusGet (temperature_sensor_ctrl_t * const p_ctrl, temperature_sensor_status_t * p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl;                                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(OTS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the temperature sensor state*/
    p_status->state = (temperature_sensor_state_t) p_instance_ctrl->p_reg->OTFR_b.OTACT;  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get the temperature status*/
    p_status->level = (temperature_sensor_level_t) p_instance_ctrl->p_reg->OTSTR_b.TSTAT; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Self Diagnosis the OTS module driver.
 *
 * Implements @ref temperature_sensor_api_t::selfDiagnosis
 *
 * @retval FSP_SUCCESS                      The seft diagnosis was successful.
 * @retval FSP_ERR_ASSERTION                An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN                 The driver is not opened.
 * @retval FSP_ERR_OTS_DIAG_MONITOR_FAIL    OTS diagnostic monitor fail.
 * @retval FSP_ERR_ABORTED                  The diagnosis is unsuccessful. Temperature measurement is starting.
 *
 **********************************************************************************************************************/
fsp_err_t R_OTS_SelfDiagnosis (temperature_sensor_ctrl_t * const   p_ctrl,  /* PRQA S 1505 # Advisory R-8.7 */
                               temperature_sensor_adc_input_mode_t adc_input_mode)
{
    fsp_err_t             err             = FSP_SUCCESS;
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(OTS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    ots_extended_cfg_t const * p_extend = (ots_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    float measurement_value = 0.0F;                                                                      /* PRQA S 5209 # Advisory D-4.6 */

    /* Check whether the measurement stop API has been called before invoking the self-diagnosis API. */
    FSP_ERROR_RETURN((uint8_t) TEMPERATURE_SENSOR_STATE_IDLE == p_instance_ctrl->p_reg->OTFR_b.OTACT,    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                     FSP_ERR_ABORTED);
    if (BSP_IRQ_DISABLED != p_extend->measurement_end_ipl)
    {
        /* Disable measurement end interrupt */
        R_BSP_IrqDisable(p_extend->measurement_end_irq);
        R_FSP_IsrContextSet(p_extend->measurement_end_irq, NULL);
    }

    /* Setting the Self-Diagnosis Control */
    p_instance_ctrl->p_reg->SDIAGCTL = (uint8_t) adc_input_mode;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Starting temperature */
    p_instance_ctrl->p_reg->OTSTCR = OTS_PRV_ENABLE_BIT;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for stabilization of the OTD results. */
    while (OTS_PRV_ENABLE_BIT != p_instance_ctrl->p_reg->OTFR_b.OTF) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Waiting temperature measurement end flag*/
    }

    if (TEMPERATURE_SENSOR_ADC_INPUT_MODE_PULLDOWN == adc_input_mode)
    {
        if (OTS_DIAG_THRESHOLD <= p_instance_ctrl->p_reg->OTDR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            err = FSP_ERR_OTS_DIAG_MONITOR_FAIL;
        }
    }
    else if (TEMPERATURE_SENSOR_ADC_INPUT_MODE_PULLUP == adc_input_mode)
    {
        if (OTS_DIAG_THRESHOLD > p_instance_ctrl->p_reg->OTDR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            err = FSP_ERR_OTS_DIAG_MONITOR_FAIL;
        }
    }
    else
    {
        /* Get the current measurement value */
        measurement_value = ots_calculate_measurement_value(p_instance_ctrl);

        if ((OTS_DIAG_TEMP_MIN_K > measurement_value) ||
            (OTS_DIAG_TEMP_MAX_K < measurement_value))
        {
            err = FSP_ERR_OTS_DIAG_MONITOR_FAIL;
        }
    }

    if (TEMPERATURE_SENSOR_ADC_INPUT_MODE_NORMAL != adc_input_mode)
    {
        /* Setting the Self-Diagnosis Control is Normal */
        p_instance_ctrl->p_reg->SDIAGCTL = (uint8_t) TEMPERATURE_SENSOR_ADC_INPUT_MODE_NORMAL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Stopping temperature */
    p_instance_ctrl->p_reg->OTENDCR = OTS_PRV_ENABLE_BIT;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear temperature measurement end flag */
    p_instance_ctrl->p_reg->OTFCR_b.OTFC = OTS_PRV_ENABLE_BIT;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Setting the temperature measurement end interrupt */
    if (BSP_IRQ_DISABLED != p_extend->measurement_end_ipl)
    {
        R_BSP_IrqCfgEnable(p_extend->measurement_end_irq, p_extend->measurement_end_ipl, p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Close the OTS module driver.
 *
 * Implements @ref temperature_sensor_api_t::close
 *
 * @retval FSP_SUCCESS             The close API was successful.
 * @retval FSP_ERR_ASSERTION       An input parameter is invalid.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_OTS_Close (temperature_sensor_ctrl_t * const p_ctrl)            /* PRQA S 1505 # Advisory R-8.7 */
{
    ots_instance_ctrl_t * p_instance_ctrl = (ots_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if OTS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(OTS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    ots_extended_cfg_t const * p_extend = (ots_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting the Temperature Measurement End */
    p_instance_ctrl->p_reg->OTENDCR = OTS_PRV_ENABLE_BIT;                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->OTFCR   = ((OTS_PRV_ENABLE_BIT << R_OTS0_OTFCR_SDERC_Pos) |                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       (OTS_PRV_ENABLE_BIT << R_OTS0_OTFCR_OTFC_Pos));
    if (BSP_IRQ_DISABLED != p_extend->measurement_end_ipl)
    {
        /* Disable measurement end interrupt */
        R_BSP_IrqDisable(p_extend->measurement_end_irq);
        R_FSP_IsrContextSet(p_extend->measurement_end_irq, NULL);
    }

    if (BSP_IRQ_DISABLED != p_extend->temperature_rise_drop_ipl)
    {
        /* Disable rise/drop interrupt */
        R_BSP_IrqDisable(p_extend->temperature_rise_drop_irq);
        R_FSP_IsrContextSet(p_extend->temperature_rise_drop_irq, NULL);
    }

    if (BSP_IRQ_DISABLED != p_extend->tsn_error_ipl)
    {
        /* Disable temperature sensor error interrupt */
        R_BSP_IrqDisable(p_extend->tsn_error_irq);
        R_FSP_IsrContextSet(p_extend->tsn_error_irq, NULL);
    }

    /* Mark driver as closed */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup OTS)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calculate border value.
 *
 * @param[in]     p_instance_ctrl     Pointer to dtsc instance control block
 * @param[in]     threshold_value     Threshold value
 **********************************************************************************************************************/
static uint16_t ots_calculate_border_value (ots_instance_ctrl_t * p_instance_ctrl, float threshold_value) /* PRQA S 3673, 5209 # Advisory R-8.13, Advisory D-4.6 */
{
    uint16_t raw_value;
    float    coefficients_a = (float) p_instance_ctrl->p_reg->COEFFRA / 16.0F;                            /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */
    float    coefficients_b = (float) p_instance_ctrl->p_reg->COEFFRB / 16.0F;                            /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */
    float    coefficients_c = (float) p_instance_ctrl->p_reg->COEFFRC / 16.0F;                            /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */

    /* Refer section 14.3.9 to calculated high/low temperature border */
    float sqrtf_value = sqrtf((OTS_CALCULATOR_SQUARE(coefficients_b)) -                                   /* PRQA S 3469, 5209 # Advisory D-4.9, Advisory D-4.6 */
                              (4.0F * coefficients_a * (coefficients_c - threshold_value - OTS_KELVIN_OFFSET)));

    float border_value = ((-coefficients_b + sqrtf_value) / (coefficients_a * 2.0F)) * OTS_Q15_SCALE;     /* PRQA S 5209 # Advisory D-4.6 */

    raw_value = (uint16_t) border_value;

    return raw_value;
}

/*******************************************************************************************************************//**
 * Calculate measurement value.
 *
 * @param[in]     p_instance_ctrl     Pointer to ots instance control block
 **********************************************************************************************************************/
static float ots_calculate_measurement_value (ots_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673, 5209 # Advisory R-8.13, Advisory D-4.6 */
{
    float measurement_value;                                                         /* PRQA S 5209 # Advisory D-4.6 */
    float coefficients_a = (float) p_instance_ctrl->p_reg->COEFFRA / 16.0F;          /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */
    float coefficients_b = (float) p_instance_ctrl->p_reg->COEFFRB / 16.0F;          /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */
    float coefficients_c = (float) p_instance_ctrl->p_reg->COEFFRC / 16.0F;          /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */
    float raw_value      = (float) p_instance_ctrl->p_reg->OTDR / OTS_Q15_SCALE;     /* PRQA S 0662, 5209 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory D-4.6 */

    measurement_value = ((coefficients_a * (OTS_CALCULATOR_SQUARE(raw_value))) +     /* PRQA S 3469 # Advisory D-4.9 */
                         (coefficients_b * raw_value) +
                         coefficients_c - OTS_KELVIN_OFFSET);

    return measurement_value;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_instance_ctrl     Pointer to ots instance control block
 * @param[in]     event      Event code
 **********************************************************************************************************************/
static void r_ots_callback (ots_instance_ctrl_t * p_instance_ctrl, temperature_sensor_event_t event) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Initialization */
    temperature_sensor_callback_args_t args;

    temperature_sensor_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;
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

    p_args->event     = event;
    p_args->p_context = p_instance_ctrl->p_context;

    if (NULL != p_instance_ctrl->p_callback)
    {
        p_instance_ctrl->p_callback(p_args);
    }

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * OTS measurement end isr
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ots_measurement_end_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Recover ISR context saved in open. */
    ots_instance_ctrl_t      * p_instance_ctrl = (ots_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    temperature_sensor_event_t event           = TEMPERATURE_SENSOR_EVENT_MEASUREMENT_END;

    /* Clear the Temperature Measurement End Flag flag when this bit enabled. */
    if (OTS_PRV_ENABLE_BIT == p_instance_ctrl->p_reg->OTFR_b.OTF)                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->OTFCR = (uint8_t) R_OTS0_OTFCR_OTFC_Msk;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Call user callback */
    r_ots_callback(p_instance_ctrl, event);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * OTS temperature rise or drop isr
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ots_rise_or_drop_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Recover ISR context saved in open. */
    ots_instance_ctrl_t      * p_instance_ctrl = (ots_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    temperature_sensor_event_t event           = TEMPERATURE_SENSOR_EVENT_RISE_OR_DROP;

    /* Call user callback */
    r_ots_callback(p_instance_ctrl, event);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * OTS temperature sensor isr
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void ots_error_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Recover ISR context saved in open. */
    ots_instance_ctrl_t      * p_instance_ctrl = (ots_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    temperature_sensor_event_t event           = TEMPERATURE_SENSOR_EVENT_SENSOR_ERROR;

    /* Clear the Diagnosis Error flag when this bit enabled. */
    if (OTS_PRV_ENABLE_BIT == p_instance_ctrl->p_reg->OTFR_b.SDER)                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->OTFCR = (uint8_t) R_OTS0_OTFCR_SDERC_Msk;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Call user callback */
    r_ots_callback(p_instance_ctrl, event);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
