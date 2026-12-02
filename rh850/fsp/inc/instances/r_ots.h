/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_OTS_H
#define R_OTS_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup OTS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_temperature_sensor_api.h"
#include "r_ots_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define OTS_NUM_OF_THRESHOLD    (6U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Temperature threshold types used for configuration. */
typedef enum e_ots_threshold                       /* PRQA S 1536 # Advisory R-2.4 */
{
    OTS_THRESHOLD_HIGH_TEMPERATURE_A_RISING = 0,   ///< Upper threshold for High Temperature A.
    OTS_THRESHOLD_HIGH_TEMPERATURE_A_FALLING,      ///< Lower threshold for High Temperature A.
    OTS_THRESHOLD_HIGH_TEMPERATURE_B_RISING,       ///< Upper threshold for High Temperature B.
    OTS_THRESHOLD_HIGH_TEMPERATURE_B_FALLING,      ///< Lower threshold for High Temperature B.
    OTS_THRESHOLD_LOW_TEMPERATURE_A_RISING,        ///< Upper threshold for Low Temperature A.
    OTS_THRESHOLD_LOW_TEMPERATURE_A_FALLING,       ///< Lower threshold for Low Temperature A.
} ots_threshold_t;                                 /* PRQA S 1535 # Advisory R-2.3 */

/** OTS configuration extension. This extension is required. */
typedef struct st_ots_extended_cfg                 /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t   tsn_error;                           ///< Enable temperature sensor error interrupt.
    uint8_t   diagnosis_enable;                    ///< Enable temperature diagnosis function.
    uint8_t   rise_drop_isr_enable;                ///< Enable temperature rise/drop interrupt.
    uint8_t   alarm_error_enable;                  ///< Enable abnormal temperature alarm output.
    IRQn_Type measurement_end_irq;                 ///< Measurement end IRQ number.
    IRQn_Type tsn_error_irq;                       ///< Temperature sensor error IRQ number.
    IRQn_Type temperature_rise_drop_irq;           ///< Temperature rise/drop IRQ number.
    uint8_t   measurement_end_ipl;                 ///< Measurement end interrupt priority.
    uint8_t   tsn_error_ipl;                       ///< Temperature sensor error interrupt priority.
    uint8_t   temperature_rise_drop_ipl;           ///< Temperature rise/drop interrupt priority.

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    float temperature_diff_limit;                  ///< Temperature difference limmiting in degrees Celsius.
    float threshold_celsius[OTS_NUM_OF_THRESHOLD]; ///< Temperature thresholds in degrees Celsius.

    /* PRQA S 5209 -- */
} ots_extended_cfg_t;

/** Driver instance control structure. */
typedef struct st_ots_instance_ctrl                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;
    const temperature_sensor_cfg_t * p_cfg;                           ///< Pointer to initial configurations
    R_OTS0_Type * p_reg;                                              ///< Base register for this channel
    void (* p_callback)(temperature_sensor_callback_args_t * p_args); ///< Pointer to callback
    temperature_sensor_callback_args_t * p_callback_memory;           ///< Pointer to optional callback argument memory
    void * p_context;                                                 ///< Pointer to context to be passed into callback function
} ots_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const temperature_sensor_api_t g_temperature_sensor_on_ots;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_OTS_Open(temperature_sensor_ctrl_t * const p_ctrl, temperature_sensor_cfg_t const * const p_cfg);
fsp_err_t R_OTS_Close(temperature_sensor_ctrl_t * const p_ctrl);
fsp_err_t R_OTS_MeasurementStart(temperature_sensor_ctrl_t * const p_ctrl);
fsp_err_t R_OTS_MeasurementStop(temperature_sensor_ctrl_t * const p_ctrl);
fsp_err_t R_OTS_MeasurementValueGet(temperature_sensor_ctrl_t * const p_ctrl,
                                    temperature_sensor_result_t     * p_result_celsius);
fsp_err_t R_OTS_StatusGet(temperature_sensor_ctrl_t * const p_ctrl, temperature_sensor_status_t * p_status);
fsp_err_t R_OTS_SelfDiagnosis(temperature_sensor_ctrl_t * const   p_ctrl,
                              temperature_sensor_adc_input_mode_t adc_input_mode);
fsp_err_t R_OTS_CallbackSet(temperature_sensor_ctrl_t * const          p_api_ctrl,
                            void (                                   * p_callback)(
                                temperature_sensor_callback_args_t   * p_args),
                            void * const                               p_context,
                            temperature_sensor_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end addtogroup OTS)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
