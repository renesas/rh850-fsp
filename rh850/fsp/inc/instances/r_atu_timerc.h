/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERC_H
#define R_ATU_TIMERC_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu.h"
#include "bsp_api.h"
#include "r_atu_timerc_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Type of Operation Clock for timer C */
typedef enum e_atu_timerc_operation_clk                            /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_0 = (0x00U),               ///< Select operation clock bus line 0.
    ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_1 = (0x01U),               ///< Select operation clock bus line 1.
    ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_2 = (0x02U),               ///< Select operation clock bus line 2.
    ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_3 = (0x03U),               ///< Select operation clock bus line 3.
    ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_4 = (0x04U),               ///< Select operation clock bus line 4.
    ATU_TIMERC_OPERATION_CLOCK_BUS_LINE_5 = (0x05U),               ///< Select operation clock bus line 5.
} atu_timerc_operation_clk_t;

/** Type of Noise Cancellation Operation Clock */
typedef enum e_atu_timerc_noise_operation_clk                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_NOISE_OPERATION_CLOCK_PCLK       = (0x00U),         ///< Select PCLK as the noise canceler clock.
    ATU_TIMERC_NOISE_OPERATION_CLOCK_BUS_LINE_5 = (0x01U),         ///< Select bus line 5 as the noise canceler clock.
} atu_timerc_noise_operation_clk_t;

/** Type of Enable the noise canceling function */
typedef enum e_atu_timerc_noise_enable                             /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_NOISE_DISABLED = (0x00U),                           ///< Disable the noise canceler.
    ATU_TIMERC_NOISE_ENABLED  = (0x01U),                           ///< Enable the noise canceler.
} atu_timerc_noise_enable_t;

/** Type of Noise canceler operating mode */
typedef enum e_atu_timerc_noise_mode                               /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_PREMATURE_TRANSITION  = (0x00U),                    ///< Premature transition mode.
    ATU_TIMERC_MINIMUM_TIME_AT_LEVEL = (0x01U),                    ///< Minimum time at level mode.
    ATU_TIMERC_LEVEL_ACCUMULATION    = (0x02U),                    ///< Level accumulation mode.
} atu_timerc_noise_mode_t;

/** ATU Timer C operating function */
typedef enum e_atu_timerc_function                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_FUNCTION_INPUT_CAPTURE  = (0x00U),                  ///< Input capture mode.
    ATU_TIMERC_FUNCTION_COMPARE_MATCH  = (0x01U),                  ///< Compare match mode.
    ATU_TIMERC_FUNCTION_ONE_SHOT_PULSE = (0x02U),                  ///< One-shot pulse output mode.
} atu_timerc_function_t;

/** Type of Input capture edge detection */
typedef enum e_atu_timerc_edge_type                                /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_INPUT_EDGE_OCRCx_CMP                     = (0x00U), ///< OCRCx compare.
    ATU_TIMERC_INPUT_EDGE_OCRCx_FALLING_GRCx_RISING     = (0x01U), ///< OCRCx falling edge, GRCx rising edge.
    ATU_TIMERC_INPUT_EDGE_OCRCx_RISING_GRCx_FALLING     = (0x02U), ///< OCRCx rising edge, GRCx falling edge.
    ATU_TIMERC_INPUT_EDGE_OCRCx_CMP_GRCx_BOTH           = (0x03U), ///< OCRCx compare, GRCx both edges.
    ATU_TIMERC_INPUT_EDGE_EVENT_OCRCx_CMP               = (0x04U), ///< Event input and OCRCx compare edge.
    ATU_TIMERC_INPUT_EDGE_EVENT_OCRCx_CMP_GRCx_EVENT_1  = (0x05U), ///< Event input, OCRCx compare edge, GRCx event 1.
    ATU_TIMERC_INPUT_EDGE_EVENT_OCRCx_CMP_GRCx_EVENT_2A = (0x06U), ///< Event input, OCRCx compare edge, GRCx event 2A.
    ATU_TIMERC_INPUT_EDGE_EVENT_OCRCx_CMP_GRCx_EVENT_2B = (0x07U), ///< Event input, OCRCx compare edge, GRCx event 2B.
} atu_timerc_edge_type_t;

/** Type of Output logic selection */
typedef enum e_atu_timerc_output_logic                             /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_OUTPUT_LEVEL_MODE_1         = (0x00U),              ///< Output level mode 1.
    ATU_TIMERC_OUTPUT_LEVEL_NEGATIVE       = (0x01U),              ///< Active low output.
    ATU_TIMERC_OUTPUT_LEVEL_POSITIVE       = (0x02U),              ///< Active high output.
    ATU_TIMERC_OUTPUT_LEVEL_TOGGLE         = (0x03U),              ///< Toggle output on compare match.
    ATU_TIMERC_ONE_SHOT_OUTPUT_ACTIVE_HIGH = (0x06U),              ///< One-shot pulse active high.
    ATU_TIMERC_ONE_SHOT_OUTPUT_ACTIVE_LOW  = (0x07U),              ///< One-shot pulse active low.
} atu_timerc_output_logic_t;

/** Type of Counter upper limit enable setting */
typedef enum e_atu_timerc_counter_upper_limit                      /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_COUNTER_UPPER_LIMIT_DISABLED = (0x00U),             ///< Disable counter upper limit.
    ATU_TIMERC_COUNTER_UPPER_LIMIT_ENABLE   = (0x01U),             ///< Enable counter upper limit.
} atu_timerc_counter_upper_limit_t;

/**********************************************************************************************************************
 * Data Structures definitions
 **********************************************************************************************************************/

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timerc_instance_ctrl                /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                            // Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                           // Pointer to initial configurations.
    R_ATU_TIMER_C_Type * p_reg;                           // Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg);   // Pointer to callback.
    timer_callback_args_t * p_callback_memory;            // Pointer to pre-allocated callback argument.
    void * p_context;                                     // Pointer to context to be passed into callback function.
} atu_timerc_instance_ctrl_t;

/** Optional ATU TIMERC extension data structure. */
typedef struct st_atu_timerc_extended_cfg                 /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t subblock;                                     ///< Subblock number.
    atu_timerc_operation_clk_t       operation_clk;       ///< Timer C operation clock.
    atu_timerc_noise_operation_clk_t noise_operation_clk; ///< Noise canceler operation clock.
    atu_timerc_noise_enable_t        noise_enable;        ///< Noise canceler enable setting.
    atu_timerc_noise_mode_t          noise_mode;          ///< Noise canceler mode.
    uint16_t                  noise_period_counts;        ///< Noise canceler period count value.
    atu_timerc_function_t     atu_timerc_function;        ///< Timer C function selection.
    atu_timerc_edge_type_t    edge_type;                  ///< Input capture edge type.
    atu_timerc_output_logic_t output_logic;               ///< Output logic setting.
    uint32_t                  grc_value;                  ///< GRC compare/capture value.
    uint32_t                  ocrc_value;                 ///< OCRC compare/capture value.
    uint8_t range_compare_value1;                         ///< Range compare value 1.
    uint8_t range_compare_value2;                         ///< Range compare value 2.
    atu_timerc_counter_upper_limit_t counter_upper_limit; ///< Counter upper limit enable setting.
    uint32_t counter_upper_limit_value;                   ///< Counter upper limit value.
    bool     ocrc_interrupt_enabled;                      ///< Enable OCRC interrupt.
    bool     grc_interrupt_enabled;                       ///< Enable GRC interrupt.
    bool     overflow_interrupt_enabled;                  ///< Enable Overflow interrupt.
} atu_timerc_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_atu_timerc;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERC_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_ATU_TIMERC_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_ATU_TIMERC_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERC_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERC_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                   void (                      * p_callback)(timer_callback_args_t * args),
                                   void * const                  p_context,
                                   timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERC_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                       uint32_t const              compare_match_value,
                                       timer_compare_match_t const match_channel);
fsp_err_t R_ATU_TIMERC_ForcedCompareSet(timer_ctrl_t * const p_ctrl,
                                        bool const           forced_compare_FOCMC,
                                        bool const           forced_compare_FCMC);
fsp_err_t R_ATU_TIMERC_UpperLimitSet(timer_ctrl_t * const p_ctrl, uint32_t const upper_limit_value);
fsp_err_t R_ATU_TIMERC_PinLevelGet(timer_ctrl_t * const p_ctrl, atu_io_level_t * const p_pin_value);
fsp_err_t R_ATU_TIMERC_OneShotPolaritySet(timer_ctrl_t * const p_ctrl, atu_timerc_output_logic_t polarity);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU_TIMERC)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERC_H */
