/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_DFE_API_H
#define R_DFE_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_ANALOG_INTERFACES
 * @defgroup DFE_API DFE Interface
 * @brief Interface for DFE.
 *
 * @section DFE_API_SUMMARY Summary
 * The DFE provides common APIs for DFE HAL drivers. Digital Filter Engine (DFE) has the functions as the following.
 * + Incorporates a 16 or 4-channel FIR and IIR digital filter unit in a DFE IP (A 64-tap FIR filter can
 *   be selected only with even-numbered channels).
 * + Filter coefficients and data are stored in the on-chip RAM.
 * + Generates a filter end interrupt request when each filter processing is end.
 * + Incorporates an accumulation circuit (for accumulation processing or decimation processing for
 *   filtered data) and a peak-hold circuit (for peak hold processing or comparison processing).
 * + Incorporates a subtraction circuit is incorporated for subtraction on output data from two channels.
 * + Incorporates a peak-hold circuit is incorporated for peak holding and comparison.
 * + With the peak-holding function, either upper peaks or lower peaks can be selected.
 * + On a single arbitrary channel, three different peak values can be detected and held during a single
 *    peak-hold process.
 * + Generates an interrupt request if the comparison calculation result is true.
 * + Inputs converted data from the on-chip A/D converter*1 and DSMIF directly to DFE.
 * + The following A/D conversion data on-chip can be selected.
 *    - ADC type: SAR-ADC, Maximum unit number: 4.
 *    – ADC type: DSADC, Maximum unit number: 10.
 *    – ADC type: Cyclic-ADC, Maximum unit number: 1.
 * + Each A/D conversion data can be controled to enable of receive data by using control register C (DFEjCTLCCHn) in each channel.
 * + Incorporates cascade function that filter processing result or subtraction result is input to another
 *   channel’s filter processing. And cascade destination can be selected following 2-types.
 *     – The other channel in same DFE unit
 *     – A channel in the other DFE unit
 * + Two types of FIFOs can be used: 8-input 8-stage buffer and 1-input 8-stage buffer.
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define DFE_ENABLE     (1U)
#define DFE_DISABLE    (0U)

/*****************************************************************************
 * Typedef definitions
 ******************************************************************************/
typedef enum e_dfe_event
{
    DFE_EVENT_OUTPUT_DATA               = 0U,
    DFE_EVENT_CONDITION_MATCH_0         = 1U,
    DFE_EVENT_CONDITION_MATCH_1         = 2U,
    DFE_EVENT_ERROR_UNIT                = 3U,
    DFE_EVENT_SUB_DATA_0                = 4U,
    DFE_EVENT_SUB_DATA_1                = 5U,
    DFE_EVENT_SUB_DATA_2                = 6U,
    DFE_EVENT_FILTER_PROCCESSING_END    = 7U,
    DFE_EVENT_BUFFER_A_CAPTURE_FINISHED = 8U,
    DFE_EVENT_BUFFER_B_CAPTURE_FINISHED = 9U,
    DFE_EVENT_ERROR_BUFFER              = 10U,
} dfe_event_t;

typedef enum e_dfe_input_status
{
    DFE_INPUT_STATUS_INVALID = 0U,
    DFE_INPUT_STATUS_VALID   = 1U,
} dfe_input_status_t;

typedef enum e_dfe_output_status
{
    DFE_OUTPUT_STATUS_INVALID = 0U,
    DFE_OUTPUT_STATUS_VALID   = 1U,
} dfe_output_status_t;

typedef struct st_dfe_get_status
{
    dfe_input_status_t  dfe_input_get;
    dfe_output_status_t dfe_output_get;
} dfe_get_status_t;

typedef struct st_dfe_interrupt_cfg
{
    IRQn_Type irq_number;
    uint8_t   irq_priority_level;
} dfe_interrupt_cfg_t;

typedef union u_dfe_floating_point
{
    uint32_t raw_value;
    float    float_value;
} dfe_floating_point_t;

/** Callback function parameter data. */
typedef struct st_dfe_callback_args
{
    /** Placeholder for user data. Set in @ref dfe_api_t::open function in @ref dfe_cfg_t. */
    void      * p_context;
    dfe_event_t event;                 ///< The event can be used to identify what caused the callback.
} dfe_callback_args_t;

/* input data */
typedef union u_dfe_data_format_type
{
    float   float_value;
    int32_t integer_value;
} dfe_data_format_type_t;

typedef struct st_dfe_intermediate_output
{
    uint8_t                guard_value;
    dfe_data_format_type_t output;
} dfe_intermediate_output_t;

/* Software input data */
typedef struct st_dfe_sw_data_input
{
    dfe_data_format_type_t DI;
    uint8_t                tag;
} dfe_sw_data_input_t;

/** User configuration structure which used in open function. */
typedef struct st_dfe_cfg
{
    /** Select a channel corresponding to the channel number of the hardware. */
    uint8_t unit;

    /** Select a channel corresponding to the channel number of the hardware. */
    uint8_t channel;

    /** Config interrupt. */
    dfe_interrupt_cfg_t output_data_condition_match_0_interrupt;
    dfe_interrupt_cfg_t error_interrupt_dfe_unit;
    dfe_interrupt_cfg_t condition_match_interrupt_1;
    dfe_interrupt_cfg_t sub_data_interrupt_0;
    dfe_interrupt_cfg_t sub_data_interrupt_1;
    dfe_interrupt_cfg_t sub_data_interrupt_2;
    dfe_interrupt_cfg_t filter_processing_end_interrupt;
    dfe_interrupt_cfg_t buffer_a_capture_finished_interrupt;
    dfe_interrupt_cfg_t buffer_b_capture_finished_interrupt;
    dfe_interrupt_cfg_t error_interrupt_dfe_fifo;

    /** Callback provided when a timer ISR occurs. Set to NULL for no CPU interrupt. */
    void (* p_callback)(dfe_callback_args_t * p_args);

    /** Placeholder for user data. Passed to the user callback in @ref dfe_callback_args_t. */
    void       * p_context;
    void const * p_extend;             ///< Extension parameter for hardware specific settings.
} dfe_cfg_t;

/** DFE control block. Allocate using driver instance control structure from driver instance header file. */
typedef void dfe_ctrl_t;

/** DFE functions implemented at the HAL layer will follow this API. */
typedef struct st_dfe_api
{
    /** Initial configuration.
     * @par Implemented as
     * - @ref R_DFE_Open()
     *
     * @param[in]  p_ctrl  Pointer to control block. Must be declared by user.
     * @param[in]  p_cfg   Pointer to configuration structure.
     */
    fsp_err_t (* open)(dfe_ctrl_t * const p_ctrl, dfe_cfg_t const * const p_cfg);

    /** De-initialize DFE module and clear internal driver data.
     *
     * @param[in]  p_ctrl  Pointer to the control block for the module.
     */
    fsp_err_t (* close)(dfe_ctrl_t * const p_ctrl);

    /** Start filter processing.
     * @par Implemented as
     * - @ref R_DFE_Start()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     */
    fsp_err_t (* start)(dfe_ctrl_t * const p_ctrl);

    /** Stop filter processing.
     * @par Implemented as
     * - @ref R_DFE_Stop()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     */
    fsp_err_t (* stop)(dfe_ctrl_t * const p_ctrl);

    /** Software data input.
     * @par Implemented as
     * - @ref R_DFE_SoftwareInput()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     * @param[in]  data    Input data.
     */
    fsp_err_t (* softwareInput)(dfe_ctrl_t * const p_ctrl, dfe_sw_data_input_t data);

    /** Start software trigger.
     * @par Implemented as
     * - @ref R_DFE_StartSoftwareTrigger()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     */
    fsp_err_t (* startSoftwareTrigger)(dfe_ctrl_t * const p_ctrl);

    /** Stop software trigger.
     * @par Implemented as
     * - @ref R_DFE_StopSoftwareTrigger()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     */
    fsp_err_t (* stopSoftwareTrigger)(dfe_ctrl_t * const p_ctrl);

    /** Get output value.
     * @par Implemented as
     * - @ref R_DFE_OutputGet()
     *
     * @param[in]   p_ctrl   Control block set in @ref dfe_api_t::open.
     * @param[out]  p_output Pointer to output data.
     */
    fsp_err_t (* outputGet)(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_output);

    /** Get DFE status.
     * @par Implemented as
     * - @ref R_DFE_GetStatus()
     *
     * @param[in]   p_ctrl      Control block set in @ref dfe_api_t::open.
     * @param[out]  p_status    Pointer to status structure.
     */
    fsp_err_t (* statusGet)(dfe_ctrl_t * const p_ctrl, dfe_get_status_t * p_status);

    /** Set peak-hold initial value.
     * @par Implemented as
     * - @ref R_DFE_SetPHInitValue()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     * @param[in]  data    Initial value.
     */
    fsp_err_t (* setPHInitValue)(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t data);

    /** Set comparison value.
     * @par Implemented as
     * - @ref R_DFE_SetComparisonValue()
     *
     * @param[in]  p_ctrl  Control block set in @ref dfe_api_t::open.
     * @param[in]  data    Comparison value.
     */
    fsp_err_t (* setComparisonValue)(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t data);

    /** Get peak-hold result.
     * @par Implemented as
     * - @ref R_DFE_PHResultGet()
     *
     * @param[in]   p_ctrl        Control block set in @ref dfe_api_t::open.
     * @param[out]  p_ph_result   Pointer to peak-hold result.
     */
    fsp_err_t (* phResultGet)(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_ph_result);

    /** Get Buffer B data.
     * @par Implemented as
     * - @ref R_DFE_BufferBDataGet()
     *
     * @param[in]   p_ctrl            Control block set in @ref dfe_api_t::open.
     * @param[out]  p_bufferb_output  Pointer to Buffer B output.
     */
    fsp_err_t (* bufferBDataGet)(dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_bufferb_output);

    /** Get intermediate data.
     * @par Implemented as
     * - @ref R_DFE_IntermediateDataGet()
     *
     * @param[in]   p_ctrl                   Control block set in @ref dfe_api_t::open.
     * @param[out]  p_intermediate_output    Pointer to intermediate output.
     */
    fsp_err_t (* intermediateDataGet)(dfe_ctrl_t * const p_ctrl, dfe_intermediate_output_t * p_intermediate_output);

    /** Set callback function and context.
     * @par Implemented as
     * - @ref R_DFE_CallbackSet()
     *
     * @param[in]  p_ctrl               Control block set in @ref dfe_api_t::open.
     * @param[in]  p_callback           Pointer to callback function.
     * @param[in]  p_context            User context pointer.
     * @param[in]  p_callback_memory    Pointer to callback argument memory.
     */
    fsp_err_t (* callbackSet)(dfe_ctrl_t * const p_ctrl, void (* p_callback)(dfe_callback_args_t * p_args),
                              void * const p_context, dfe_callback_args_t * const p_callback_memory);
} dfe_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_dfe_instance
{
    dfe_ctrl_t      * p_ctrl;          ///< Pointer to the control structure for this instance
    dfe_cfg_t const * p_cfg;           ///< Pointer to the configuration structure for this instance
    dfe_api_t const * p_api;           ///< Pointer to the API structure for this instance
} dfe_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup DFE_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif
