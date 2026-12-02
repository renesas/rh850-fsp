/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ATU_TIMERC_PWM_H
#define R_ATU_TIMERC_PWM_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_C_PWM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_atu_timerc_pwm_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define ATU_TIMERC_PWM_PRV_TSCRC_CLEAR_ALL    (0x0F1FU)

/** Maximum number of clock counts supported by the 32-bit counter. */
#define ATU_TIMERC_PWM_MAX_CLOCK_COUNTS       (UINT32_MAX)                                              /* PRQA S 1534 # Advisory R-2.5 */

/** Maximum compare value supported by ATU Timer C PWM. */
#define ATU_TIMERC_PWM_MAX_COMPARE_VALUE      (UINT32_MAX)                                              /* PRQA S 1534 # Advisory R-2.5 */

/** Check whether the compare value is within the valid 32-bit range. */
#define ATU_TIMERC_PWM_IS_VALID_COMPARE_VALUE(value)    ((value) <= (ATU_TIMERC_PWM_MAX_COMPARE_VALUE)) /* PRQA S 1534 # Advisory R-2.5 */

/* Valid channel count for ATU Timer C PWM configuration. */
#define ATU_TIMERC_PWM_MAX_CHANNEL_NUM           (3U)

/* Maximum number of slave channels supported by the PWM configuration. */
#define ATU_TIMERC_PWM_MAX_NUM_SLAVE_CHANNELS    (ATU_TIMERC_PWM_MAX_CHANNEL_NUM)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Type of Operation clock selection for ATU Timer C */
typedef enum e_atu_timerc_pwm_operation_clk              /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_0 = (0x00U), ///< Select operation clock bus line 0.
    ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_1 = (0x01U), ///< Select operation clock bus line 1.
    ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_2 = (0x02U), ///< Select operation clock bus line 2.
    ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_3 = (0x03U), ///< Select operation clock bus line 3.
    ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_4 = (0x04U), ///< Select operation clock bus line 4.
    ATU_TIMERC_PWM_OPERATION_CLOCK_BUS_LINE_5 = (0x05U), ///< Select operation clock bus line 5.
} atu_timerc_pwm_operation_clk_t;

/** Type of Output logic selection */
typedef enum e_atu_timerc_pwm_output_logic               /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_PWM_OUTPUT_LEVEL_NEGATIVE = (0x01U),      ///< Active low output.
    ATU_TIMERC_PWM_OUTPUT_LEVEL_POSITIVE = (0x02U),      ///< Active high output.
} atu_timerc_pwm_output_logic_t;

/** Input/Output pins, used to select which duty cycle to update in R_ATU_TIMERC_PWM_DutyCycleSet(). */
typedef enum e_atu_timerc_pwm_io_pin                     /* PRQA S 1536 # Advisory R-2.4 */
{
    ATU_TIMERC_PWM_IO_PIN_CHANNEL_1 = 1,                 ///< I/O pin of channel 1
    ATU_TIMERC_PWM_IO_PIN_CHANNEL_2 = 2,                 ///< I/O pin of channel 2
    ATU_TIMERC_PWM_IO_PIN_CHANNEL_3 = 3,                 ///< I/O pin of channel 3
} atu_timerc_pwm_io_pin_t;                               /* PRQA S 1535 # Advisory R-2.3 */

/**********************************************************************************************************************
 * Data Structures definitions
 **********************************************************************************************************************/

/** ATU Timer C PWM per channel configuration. */
typedef struct st_atu_timerc_pwm_channel_cfg                                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t channel;                                                                                  ///< Slave channel number.
    atu_timerc_pwm_output_logic_t output_logic;                                                       ///< Output logic setting.
    uint32_t grc_value;                                                                               ///< GRC compare value.
} atu_timerc_pwm_channel_cfg_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_atu_timerc_pwm_instance_ctrl                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t             open;                                                                        // Whether or not channel is open.
    const timer_cfg_t  * p_cfg;                                                                       // Pointer to initial configurations.
    R_ATU_TIMER_C_Type * p_reg;                                                                       // Base register for this channel.
    void (* p_callback)(timer_callback_args_t * p_arg);                                               // Pointer to callback.
    timer_callback_args_t * p_callback_memory;                                                        // Pointer to pre-allocated callback argument.
    void * p_context;                                                                                 // Pointer to context to be passed into callback function.
} atu_timerc_pwm_instance_ctrl_t;

/** Optional ATU TIMERC extension data structure. */
typedef struct st_atu_timerc_pwm_extended_cfg                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t subblock;                                                                                 ///< Subblock number.
    atu_timerc_pwm_operation_clk_t operation_clk;                                                     ///< Operation clock selection.
    bool atu_timerc_pwm_enable;                                                                       ///< Enable PWM operation.
    atu_timerc_pwm_output_logic_t output_logic;                                                       ///< Output logic setting.
    uint32_t grc_value;                                                                               ///< GRC compare value.
    atu_timerc_pwm_channel_cfg_t const * p_slave_channel_cfgs[ATU_TIMERC_PWM_MAX_NUM_SLAVE_CHANNELS]; ///< Slave channel configuration table.
} atu_timerc_extended_pwm_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_atu_timerc_pwm;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERC_PWM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_ATU_TIMERC_PWM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PWM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PWM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PWM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PWM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PWM_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_ATU_TIMERC_PWM_DutyCycleSet(timer_ctrl_t * const p_ctrl,
                                        uint32_t const       duty_cycle_counts,
                                        uint32_t const       pin);
fsp_err_t R_ATU_TIMERC_PWM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_ATU_TIMERC_PWM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_ATU_TIMERC_PWM_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                                       void (                      * p_callback)(timer_callback_args_t * args),
                                       void * const                  p_context,
                                       timer_callback_args_t * const p_callback_memory);
fsp_err_t R_ATU_TIMERC_PWM_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_ATU_TIMERC_PWM_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                           uint32_t const              compare_match_value,
                                           timer_compare_match_t const match_channel);

/*******************************************************************************************************************//**
 * @} (end defgroup ATU_C_PWM)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_ATU_TIMERC_PWM_H */
