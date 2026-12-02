/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_TAUJ_H
#define R_TAUJ_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup TAUJ
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_tauj_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
extern const timer_api_t g_timer_on_tauj;

/* Note for the Synchronous Operation:
 *   + Even though there are 4 channels in each TAUJ Unit,
 *     there always has to be one Slave Channel.
 *
 *   + Only even channels (channel 0, channel 2) can be set as Master Channels.
 *     Any channel other than channel 0 can be set as a Slave Channel.
 *
 *   + Only channels lower than the Master Channel can be set as Slave Channels,
 *     and multiple Slave Channels can be set for one Master Channel.
 *     Example: If channel 2 is a Master Channel, channel 3 can be set as Slave Channel.
 *
 *   + If two Master Channels are used, Slave Channels cannot cross the Master.
 *     Example: If channel 0 and channel 2 are Master Channels,
 *              channel 1 can be set as Slave Channel for channel 0, but channel 3 cannot.
 */
#define TAUJ_MAX_NUM_SLAVE_CHANNELS    (3U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Prescaler clock. */
typedef enum e_tauj_operation_clck                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_CK0 = 0U,                                                                      ///< CKO clock.
    TAUJ_CK1 = 1U,                                                                      ///< CK1 clock.
    TAUJ_CK2 = 2U,                                                                      ///< CK2 clock.
    TAUJ_CK3 = 3U,                                                                      ///< CK3 clock.
} tauj_operation_clck_t;

/** Count Clock. */
typedef enum e_tauj_count_clock                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_OPERATION_CLOCK = 0U,                                                          ///< Operation clock specified by TAUJnCMORm.TAUJnCKS[1:0].
} tauj_count_clock_t;

/** Timer function. */
typedef enum e_tauj_function                                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_FUNCTION_INTERVAL_TIMER                   = 0U,                                ///< Interval Timer Function.
    TAUJ_FUNCTION_PWM_OUTPUT                       = 1U,                                ///< PWM Output Function.
    TAUJ_FUNCTION_INPUT_INTERVAL_TIMER             = 2U,                                ///< Input Interval Timer Function.
    TAUJ_FUNCTION_INPUT_SIGNAL_WIDTH_MEASUREMENT   = 3U,                                ///< Input Signal Width Measurement Function.
    TAUJ_FUNCTION_INPUT_POSITION_DETECTION         = 4U,                                ///< Input Position Detection Function.
    TAUJ_FUNCTION_INPUT_PERIOD_COUNT_DETECTION     = 5U,                                ///< Input Period Count Detection Function.
    TAUJ_FUNCTION_INPUT_PULSE_INTERVAL_MEASUREMENT = 6U,                                ///< Input Pulse Interval Measurement Function.
    TAUJ_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_1 = 7U,                                ///< Overflow Interrupt Output Function (during TAUJnTTINm Width Measurement).
    TAUJ_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_2 = 8U,                                ///< Overflow Interrupt Output Function (during TAUJnTTINm Input Period Count Detection).
} tauj_function_t;

/** Clock source divisors. */
typedef enum e_tauj_div                                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_PCLK_DIVBY_2_POWOF_0  = 0U,                                                    ///< PCLK divided by 2^0.
    TAUJ_PCLK_DIVBY_2_POWOF_1  = 1U,                                                    ///< PCLK divided by 2^1.
    TAUJ_PCLK_DIVBY_2_POWOF_2  = 2U,                                                    ///< PCLK divided by 2^2.
    TAUJ_PCLK_DIVBY_2_POWOF_3  = 3U,                                                    ///< PCLK divided by 2^3.
    TAUJ_PCLK_DIVBY_2_POWOF_4  = 4U,                                                    ///< PCLK divided by 2^4.
    TAUJ_PCLK_DIVBY_2_POWOF_5  = 5U,                                                    ///< PCLK divided by 2^5.
    TAUJ_PCLK_DIVBY_2_POWOF_6  = 6U,                                                    ///< PCLK divided by 2^6.
    TAUJ_PCLK_DIVBY_2_POWOF_7  = 7U,                                                    ///< PCLK divided by 2^7.
    TAUJ_PCLK_DIVBY_2_POWOF_8  = 8U,                                                    ///< PCLK divided by 2^8.
    TAUJ_PCLK_DIVBY_2_POWOF_9  = 9U,                                                    ///< PCLK divided by 2^9.
    TAUJ_PCLK_DIVBY_2_POWOF_10 = 10U,                                                   ///< PCLK divided by 2^10.
    TAUJ_PCLK_DIVBY_2_POWOF_11 = 11U,                                                   ///< PCLK divided by 2^11.
    TAUJ_PCLK_DIVBY_2_POWOF_12 = 12U,                                                   ///< PCLK divided by 2^12.
    TAUJ_PCLK_DIVBY_2_POWOF_13 = 13U,                                                   ///< PCLK divided by 2^13.
    TAUJ_PCLK_DIVBY_2_POWOF_14 = 14U,                                                   ///< PCLK divided by 2^14.
    TAUJ_PCLK_DIVBY_2_POWOF_15 = 15U,                                                   ///< PCLK divided by 2^15.
} tauj_div_t;

/** Specifies the output logic. */
typedef enum e_tauj_output_logic                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_OUTPUT_POSITIVE_LOGIC = 0U,                                                    ///< Positive logic.
    TAUJ_OUTPUT_NEGATIVE_LOGIC = 1U,                                                    ///< Negative logic.
} tauj_output_logic_t;

/** Timer output setting. */
typedef enum e_tauj_output_enable                                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_OUTPUT_DISABLE = 0U,                                                           ///< Disables the independent timer output function.
    TAUJ_OUTPUT_ENABLE  = 1U,                                                           ///< Enables the independent timer output function.
} tauj_output_enable_t;

/** Type of output mode. */
typedef enum e_tauj_output_mode                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_OUTPUT_INDEPENDENT = 0U,                                                       ///< Independent channel operation.
    TAUJ_OUTPUT_SYNCHRONOUS = 1U,                                                       ///< Synchronous channel operation.
} tauj_output_mode_t;

/** Channel master or slave source. */
typedef enum e_tauj_channel_type                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_SLAVE_CHANNEL       = 0U,                                                      ///< Slave channel.
    TAUJ_MASTER_CHANNEL      = 1U,                                                      ///< Master channel.
    TAUJ_INDEPENDENT_CHANNEL = 2U,                                                      ///< Independent channel.
} tauj_channel_type_t;

/** Unit source. */
typedef enum e_tauj_unit_source                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_UNIT0 = 0U,                                                                    ///< TAUJ Unit 0.
    TAUJ_UNIT1 = 1U,                                                                    ///< TAUJ Unit 1.
    TAUJ_UNIT2 = 2U,                                                                    ///< TAUJ Unit 2.
    TAUJ_UNIT3 = 3U,                                                                    ///< TAUJ Unit 3.
} tauj_unit_source_t;

/** Channel source. */
typedef enum e_tauj_channel_source                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_CHANNEL0 = 0U,                                                                 ///< TAUJ Chanenl 0.
    TAUJ_CHANNEL1 = 1U,                                                                 ///< TAUJ Chanenl 1.
    TAUJ_CHANNEL2 = 2U,                                                                 ///< TAUJ Chanenl 2.
    TAUJ_CHANNEL3 = 3U,                                                                 ///< TAUJ Chanenl 3.
} tauj_channel_source_t;                                                                /* PRQA S 1535 # Advisory R-2.3 */

/** Specifies the configuration of an operating mode. */
typedef enum e_tauj_mode_config                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_START_INT_NOT_GENERATED = (0x0000U),                                           ///< INTTAUJnIm is not generated.
    TAUJ_START_TRIGGER_DISABLE   = (0x0000U),                                           ///< Disables detection.
    TAUJ_START_INT_GENERATED     = (0x0001U),                                           ///< INTTAUJnIm is generated.
    TAUJ_START_TRIGGER_ENABLE    = (0x0001U),                                           ///< Enables detection.
} tauj_mode_config_t;

/** Type of valid edge detection. */
typedef enum e_tauj_edge_type                                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_INPUT_EDGE_UNUSED            = (0x04U),                                        ///< Unused edge detection.
    TAUJ_INPUT_EDGE_FALLING           = (0x00U),                                        ///< Falling edge.
    TAUJ_INPUT_EDGE_RISING            = (0x01U),                                        ///< Rising edge.
    TAUJ_INPUT_EDGE_BOTH_MEASURE_LOW  = (0x02U),                                        ///< Both edges (selects low width measurement).
    TAUJ_INPUT_EDGE_BOTH_MEASURE_HIGH = (0x03U)                                         ///< Both edges (selects high width measurement).
} tauj_edge_type_t;

/** Specifies the timing for updating capture register and overflow flag. */
typedef enum e_tauj_overflow_timing                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_OVERFLOW_TIMING_UNUSED           = 4U,                                         ///< Not used.
    TAUJ_OVERFLOW_AUTO_CLEAR              = 0U,                                         ///< TAUJnOVF is set by TAUJnTTINm valid edge.
    TAUJ_OVERFLOW_MANUAL_CLEAR            = 1U,                                         ///< TAUJnOVF is set by TAUJnCLOV.
    TAUJ_OVERFLOW_COUNT_STOP              = 2U,                                         ///< Counter update, TAUJnOVF is not set.
    TAUJ_OVERFLOW_COUNT_STOP_MANUAL_CLEAR = 3U,                                         ///< Counter update, TAUJnOVF is set by TAUJnCLOV.
} tauj_overflow_timing_t;

/** Specifies an operating mode. */
typedef enum e_tauj_operating_mode                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_INTERVAL_TIMER_MODE         = (0x0000U),                                       ///< Interval timer mode.
    TAUJ_CAPTURE_MODE                = (0x0004U),                                       ///< Capture mode.
    TAUJ_ONE_COUNT_MODE              = (0x0008U),                                       ///< One-count mode.
    TAUJ_CAPTURE_ONE_COUNT_MODE      = (0x000CU),                                       ///< Capture and one-count mode.
    TAUJ_COUNT_CAPTURE_MODE          = (0x0016U),                                       ///< Count capture mode.
    TAUJ_GATE_COUNT_MODE             = (0x0018U),                                       ///< Gate count mode.
    TAUJ_CAPTURE_AND_GATE_COUNT_MODE = (0x001AU)                                        ///< Capture and gate count mode.
} tauj_operating_mode_t;

/** External start trigger type. */
typedef enum e_tauj_trigger_type                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_START_TRIGGER_SOFTWARE        = 0U,                                            ///< Software trigger.
    TAUJ_START_TRIGGER_VALID_EDGE      = 1U,                                            ///< Valid edge of TAUJnTTINm input signal.
    TAUJ_START_STOP_TRIGGER_VALID_EDGE = 2U,                                            ///< Valid edge used as a start/stop trigger.
    TAUJ_START_TRIGGER_MASTER_INT      = 4U,                                            ///< INTTAUJnIm of master channel.
} tauj_trigger_type_t;

/** Input/Output pins, used to select which duty cycle to update in R_TAUJ_DutyCycleSet(). */
typedef enum e_tauj_io_pin                                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_IO_PIN_TAUJTTOUT = 0U,                                                         ///< TAUJTTOUT.
} tauj_io_pin_t;                                                                        /* PRQA S 1535 # Advisory R-2.3 */

/** TAUJ3TTINm Input Signal Selection Register (SELB_TAUJ3I). */
typedef enum e_tauj_selb_tauj3i                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Select of TAUJ3TTIN2 input signal (SELB_TAUJ3I0, SELB_TAUJ3I2). */
    TAUJ_SELB_TAUJ3I_CHANNEL2_TAUJ3I2   = (0x00U),                                      ///< Port TAUJ3I2.
    TAUJ_SELB_TAUJ3I_CHANNEL2_RTCA0OUT  = (0x01U),                                      ///< Timer Input-RTCA0OUT.
    TAUJ_SELB_TAUJ3I_CHANNEL2_TAUJ0OUT0 = (0x05U),                                      ///< Timer Input-TAUJ0TTOUT0.

    /* Select of TAUJ3TTIN3 input signal (SELB_TAUJ3I1, SELB_TAUJ3I3). */
    TAUJ_SELB_TAUJ3I_CHANNEL3_TAUJ3I3   = (0x00U),                                      ///< Port TAUJ3I3.
    TAUJ_SELB_TAUJ3I_CHANNEL3_RTCA0OUT  = (0x02U),                                      ///< Timer Input-RTCA0OUT.
    TAUJ_SELB_TAUJ3I_CHANNEL3_TAUJ0OUT0 = (0x0AU),                                      ///< Timer Input-TAUJ0TTOUT0.

    /* SELB_TAUJ3I Input Signal Selection not used. */
    TAUJ_SELB_TAUJ3I_NOT_USED = (0xFFU),                                                ///< SELB_TAUJ3I not used.
} tauj_selb_tauj3i_t;

/** TAUJ2TTINm Input Signal Selection Register (SELB_TAUJ2I). */
typedef enum e_tauj_selb_tauj2i                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Select of TAUJ2TTIN2 input signal (SELB_TAUJ2I0). */
    TAUJ_SELB_TAUJ2I_CHANNEL2_TAUJ2I2   = (0x00U),                                      ///< Port TAUJ2I2.
    TAUJ_SELB_TAUJ2I_CHANNEL2_TAUJ1OUT0 = (0x01U),                                      ///< TAUJ1TTOUT0.

    /* Select of TAUJ2TTIN3 input signal (SELB_TAUJ2I1). */
    TAUJ_SELB_TAUJ2I_CHANNEL3_TAUJ2I3   = (0x00U),                                      ///< Port TAUJ2I3.
    TAUJ_SELB_TAUJ2I_CHANNEL3_TAUJ1OUT0 = (0x02U),                                      ///< TAUJ1TTOUT0.

    /* SELB_TAUJ2I Input Signal Selection not used. */
    TAUJ_SELB_TAUJ2I_NOT_USED = (0xFFU),                                                ///< SELB_TAUJ2I not used.
} tauj_selb_tauj2i_t;

/** Using TAUJ2 to monitor the input signals of TAUJ0 or TAUJ1 timer (Through PIMONSEL register setting). */
typedef enum e_tauj_monitoring_selection                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Select of Input Pins to be Monitored by the PIMONSEL register. */
    TAUJ_MONITORING_SELECTION_PORT_TAUJ2 = (0x00U),                                     ///< Port TAUJ2       (From Port TAUJ2I0 to Port TAUJ2I3).
    TAUJ_MONITORING_SELECTION_TAUJ0      = (0x01U),                                     ///< Monitoring TAUJ0 (From TAUJ0 ch0    to TAUJ0 ch3).
    TAUJ_MONITORING_SELECTION_TAUJ1      = (0x02U),                                     ///< Monitoring TAUJ1 (From TAUJ1 ch0    to TAUJ1 ch3).

    /* Timer Input Monitor Function is not used. */
    TAUJ_MONITORING_SELECTION_NOT_USED = (0xFFU),                                       ///< TAUJ2 monitoring is not used.
} tauj_monitoring_selection_t;

/** Enables/disables Simultaneous Rewrite of the data register. */
typedef enum e_tauj_simultaneous_rewrite                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    TAUJ_SIMULTANEOUS_REWRITE_DISABLE = 0,                                              ///< Disable simultaneous rewrite of the data register.
    TAUJ_SIMULTANEOUS_REWRITE_ENABLE  = 1,                                              ///< Enable simultaneous rewrite of the data register.
} tauj_simultaneous_rewrite_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_tauj_instance_ctrl                                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                                                           ///< Whether or not channel is open.
    const timer_cfg_t * p_cfg;                                                          ///< Pointer to initial configurations.
    uint8_t             channels_mask;                                                  ///< Masked value of all Master and Slave channels used.
    uint8_t             master_channel_mask;                                            ///< Masked value of Master channel used.
    uint8_t             slave_channels_mask;                                            ///< Masked value of Slave channels used.
    uint8_t             output_mask;                                                    ///< Masked value of all output channels used in Synchronous Operation.
#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE) || (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V1_AVAILABLE)
    R_TAUJ0_Type * p_reg;                                                               ///< Base register for this channel.
#else
    R_TAUJ2_Type * p_reg;                                                               ///< Base register for this channel.
#endif
    void (* p_callback)(timer_callback_args_t * p_args);                                ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                                          ///< Pointer to optional callback argument memory.
    void * p_context;                                                                   ///< Pointer to context to be passed into callback function.
} tauj_instance_ctrl_t;

/** Optional TAUJ extension data structure. */
typedef struct st_tauj_extended_cfg                                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    tauj_function_t             tauj_func;                                              ///< Select TAUJ function.
    tauj_operation_clck_t       operation_clk;                                          ///< The PCLK prescaler -> bit[15,14].
    tauj_count_clock_t          count_clk;                                              ///< Selection of Count Clock.
    tauj_div_t                  clk_div;                                                ///< Clock division -> TAUJnTPS register.
    uint16_t                    baudrate;                                               ///< Baud rate setting -> TAUJnBRS register (CK3).
    tauj_selb_tauj2i_t          tauj2ttin2_setting;                                     ///< TAUJ2TTIN2 Input Signal Selection.
    tauj_selb_tauj2i_t          tauj2ttin3_setting;                                     ///< TAUJ2TTIN3 Input Signal Selection.
    tauj_selb_tauj3i_t          tauj3ttin2_setting;                                     ///< TAUJ3TTIN2 Input Signal Selection.
    tauj_selb_tauj3i_t          tauj3ttin3_setting;                                     ///< TAUJ3TTIN3 Input Signal Selection.
    tauj_monitoring_selection_t tauj2_monitoring_setting;                               ///< TAUJ2 Monitoring Selection.
    tauj_channel_type_t         channel_type;                                           ///< Channel of master or slave.
    tauj_unit_source_t          unit_source;                                            ///< Unit source.
    tauj_simultaneous_rewrite_t simultaneous_rewrite;                                   ///< Enable/Disable simultaneous rewrite data register.
    tauj_output_enable_t        output_enable;                                          ///< Enables/disables the independent channel output mode.
    tauj_output_mode_t          output_mode;                                            ///< Specifies an output mode.
    tauj_output_logic_t         output_logic;                                           ///< Specifies the output logic.
    tauj_operating_mode_t       operating_mode;                                         ///< Specifies an operating mode.
    tauj_mode_config_t          mode_config;                                            ///< Specifies the configuration of an operating mode.
    tauj_trigger_type_t         trigger_type;                                           ///< Selection of external start trigger.
    tauj_edge_type_t            edge_type;                                              ///< Selection of input edge detection.
    tauj_overflow_timing_t      overflow_timing;                                        ///< Specifies the timing for updating capture register and overflow flag.
    timer_instance_t const    * p_slave_channel_instances[TAUJ_MAX_NUM_SLAVE_CHANNELS]; ///< Configuration for each Slave Channel, at least 1 Slave Channel is required.
} tauj_extended_cfg_t;

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_TAUJ_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_TAUJ_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_TAUJ_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_TAUJ_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_TAUJ_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                             void (                      * p_callback)(timer_callback_args_t * p_args),
                             void * const                  p_context,
                             timer_callback_args_t * const p_callback_memory);
fsp_err_t R_TAUJ_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_TAUJ2InputSelectionSet(timer_ctrl_t * const p_ctrl, tauj_selb_tauj2i_t const tauj2_input_selection);
fsp_err_t R_TAUJ_TAUJ3InputSelectionSet(timer_ctrl_t * const p_ctrl, tauj_selb_tauj3i_t const tauj3_input_selection);
fsp_err_t R_TAUJ_TAUJ2InputMonitorSet(timer_ctrl_t * const              p_ctrl,
                                      tauj_monitoring_selection_t const tauj2_input_monitor);
fsp_err_t R_TAUJ_Clear(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TAUJ_InputEdgeSet(timer_ctrl_t * const p_ctrl, tauj_edge_type_t const input_edge);

/*******************************************************************************************************************//**
 * @} (end defgroup TAUJ)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_TAUJ_H */
