/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup DSMIF
 * @{
 **********************************************************************************************************************/  /* PRQA S 0292 -- */
#ifndef R_DSMIF_H
#define R_DSMIF_H

#include "bsp_api.h"
#include "r_adc_api.h"
#include "r_dsmif_cfg.h"

/* PRQA S 0292 -- */

/***********************************************************************************************************************
* Includes
**********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define DSMIF_MAX_NUM_CHANNELS            (2U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* DSMIF data register */
typedef enum e_dsmif_current_data /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    DSMIF_CURRENT_DATA                 = 0, ///< DSCDRCHm: raw SINC current data
    DSMIF_OVERCURRENT_DATA             = 1, ///< DSOCDRCHm: overcurrent data
    DSMIF_OVERCURRENT_CAPTURE_DATA     = 2, ///< DSCOCDRCHm: captured overcurrent data
} dsmif_current_data_t;

/* Select if the DSMIF clock signal is an input or output. */
typedef enum e_dsmif_clock_direction
{
    DSMIF_CLOCK_DIRECTION_SLAVE  = 0,  ///< Clock signal is input (slave operation)
    DSMIF_CLOCK_DIRECTION_MASTER = 1,  ///< Clock signal is output (master operation)
} dsmif_clock_direction_t;

/** Select the clock edge for sampling DSMIF data. */
typedef enum e_dsmif_clock_edge
{
    DSMIF_CLOCK_EDGE_NEGATIVE = 0,     ///< Data is sampled on the negative edge of clock signal
    DSMIF_CLOCK_EDGE_POSITIVE = 1,     ///< Data is sampled on the positive edge of clock signal
} dsmif_clock_edge_t;

/** Select the DSMIF filter order. */
typedef enum e_dsmif_filter_order
{
    DSMIF_FILTER_ORDER_3RD = 0,        ///< Filter order setting 3rd order
    DSMIF_FILTER_ORDER_1ST = 1,        ///< Filter order setting 1st order
    DSMIF_FILTER_ORDER_2ND = 2,        ///< Filter order setting 2nd order
} dsmif_filter_order_t;

/** Select the [MSB,LSB] that are copied from the filter output into the data register.  */
typedef enum e_dsmif_data_shift
{
    DSMIF_DATA_SHIFT_23_8 = 0,         ///< Data shift setting [23:8]
    DSMIF_DATA_SHIFT_22_7 = 1,         ///< Data shift setting [22:7]
    DSMIF_DATA_SHIFT_21_6 = 2,         ///< Data shift setting [21:6]
    DSMIF_DATA_SHIFT_20_5 = 3,         ///< Data shift setting [20:5]
    DSMIF_DATA_SHIFT_19_4 = 4,         ///< Data shift setting [19:4]
    DSMIF_DATA_SHIFT_18_3 = 5,         ///< Data shift setting [18:3]
    DSMIF_DATA_SHIFT_17_2 = 6,         ///< Data shift setting [17:2]
    DSMIF_DATA_SHIFT_16_1 = 7,         ///< Data shift setting [16:1]
    DSMIF_DATA_SHIFT_15_0 = 8,         ///< Data shift setting [15:0]
    DSMIF_DATA_SHIFT_14_0 = 9,         ///< Data shift setting [14:0]
    DSMIF_DATA_SHIFT_13_0 = 10,        ///< Data shift setting [13:0]
    DSMIF_DATA_SHIFT_12_0 = 11,        ///< Data shift setting [12:0]
    DSMIF_DATA_SHIFT_11_0 = 12,        ///< Data shift setting [11:0]
    DSMIF_DATA_SHIFT_10_0 = 13,        ///< Data shift setting [10:0]
    DSMIF_DATA_SHIFT_9_0  = 14,        ///< Data shift setting [9:0]
    DSMIF_DATA_SHIFT_8_0  = 15,        ///< Data shift setting [8:0]
    DSMIF_DATA_SHIFT_7_0  = 16,        ///< Data shift setting [7:0]
    DSMIF_DATA_SHIFT_6_0  = 17,        ///< Data shift setting [6:0]
    DSMIF_DATA_SHIFT_5_0  = 18,        ///< Data shift setting [5:0]
    DSMIF_DATA_SHIFT_4_0  = 19,        ///< Data shift setting [4:0]
} dsmif_data_shift_t;

/** Select filter enable for DSMIFnFERm. */
typedef enum e_dsmif_filter
{
    DSMIF_FILTER_DISABLE         = 0,  ///< Disable
    DSMIF_FILTER_ENABLE          = 1,  ///< Enable
} dsmif_filter_t;

/** Select filter status for DSMIFnFERm. */
typedef enum e_dsmif_filter_st
{
    DSMIF_FILTER_STATUS_NOT_OPERATING = 0,  ///< Filter not operating
    DSMIF_FILTER_STATUS_OPERATING     = 1,  ///< Filter operating
} dsmif_filter_st_t; /* PRQA S 1535 # Advisory R-2.3 */

/** Select enable comparator for DSMIFnCCFG. */
typedef enum e_dsmif_comparator
{
    DSMIF_COMPARATION_DISABLE    = 0,  ///< Disable
    DSMIF_COMPARATION_ENABLE     = 1,  ///< Enable
} dsmif_comparator_t;

/** Select the comparator config register for DSMIFnCCFG.  */
typedef enum e_dsmif_comparator_cfg
{
    DSMIF_COMPARATOR_CONFIG_0  = 0,    ///< Counter disable
    DSMIF_COMPARATOR_CONFIG_1  = 1,    ///< Clear the threshold over counter if the CTHV setting is continuously 1 time in range
    DSMIF_COMPARATOR_CONFIG_2  = 2,    ///< Clear the threshold over counter if the CTHV setting is continuously 2 time in range
    DSMIF_COMPARATOR_CONFIG_3  = 3,    ///< Clear the threshold over counter if the CTHV setting is continuously 3 time in range
    DSMIF_COMPARATOR_CONFIG_4  = 4,    ///< Clear the threshold over counter if the CTHV setting is continuously 4 time in range
    DSMIF_COMPARATOR_CONFIG_5  = 5,    ///< Clear the threshold over counter if the CTHV setting is continuously 5 time in range
    DSMIF_COMPARATOR_CONFIG_6  = 6,    ///< Clear the threshold over counter if the CTHV setting is continuously 6 time in range
    DSMIF_COMPARATOR_CONFIG_7  = 7,    ///< Clear the threshold over counter if the CTHV setting is continuously 7 time in range
    DSMIF_COMPARATOR_CONFIG_8  = 8,    ///< Clear the threshold over counter if the CTHV setting is continuously 8 time in range
    DSMIF_COMPARATOR_CONFIG_9  = 9,    ///< Clear the threshold over counter if the CTHV setting is continuously 9 time in range
    DSMIF_COMPARATOR_CONFIG_10 = 10,   ///< Clear the threshold over counter if the CTHV setting is continuously 10 time in range
    DSMIF_COMPARATOR_CONFIG_11 = 11,   ///< Clear the threshold over counter if the CTHV setting is continuously 11 time in range
    DSMIF_COMPARATOR_CONFIG_12 = 12,   ///< Clear the threshold over counter if the CTHV setting is continuously 12 time in range
    DSMIF_COMPARATOR_CONFIG_13 = 13,   ///< Clear the threshold over counter if the CTHV setting is continuously 13 time in range
    DSMIF_COMPARATOR_CONFIG_14 = 14,   ///< Clear the threshold over counter if the CTHV setting is continuously 14 time in range
    DSMIF_COMPARATOR_CONFIG_15 = 15,   ///< Clear the threshold over counter if the CTHV setting is continuously 15 time in range
} dsmif_comparator_cfg_t;

/** DSMIF Channel overcurrent status. */
typedef enum e_dsmif_overcurrent_status
{
    DSMIF_OVERCURRENT_STATUS_CH0_LOWER_LIMIT = 1U << 0U,  ///< Channel 0 overcurrent lower limit detection flag
    DSMIF_OVERCURRENT_STATUS_CH1_LOWER_LIMIT = 1U << 1U,  ///< Channel 1 overcurrent lower limit detection flag
    DSMIF_OVERCURRENT_STATUS_CH0_UPPER_LIMIT = 1U << 4U,  ///< Channel 0 overcurrent upper limit exceeded flag
    DSMIF_OVERCURRENT_STATUS_CH1_UPPER_LIMIT = 1U << 5U,  ///< Channel 1 overcurrent upper limit exceeded flag
} dsmif_overcurrent_status_t;

/** Select extended sampling mode for DSMIFnCFGm. */
typedef enum e_dsmif_extended_sampling_mode
{
    DSMIF_EXTENDED_SAMPLING_MODE_NORMAL  = 0,  ///< Normal mode
    DSMIF_EXTENDED_SAMPLING_MODE_DDR     = 1,  ///< DDR mode
} dsmif_extended_sampling_mode_t;

/** Select port inversion for DSMIFnCFGm. */
typedef enum e_dsmif_input_inversion_mode
{
    DSMIF_INPUT_INVERSION_MODE_NORMAL    = 0,  ///< Normal mode
    DSMIF_INPUT_INVERSION_MODE_INVERSION = 1,  ///< Inversion mode
} dsmif_input_inversion_mode_t;

/** Select extended port for DSMIFnCFGm. */
typedef enum e_dsmif_port_sel
{
    DSMIF_PORT_SEL_0        = 0,  ///< Port group 0 select
    DSMIF_PORT_SEL_1        = 1,  ///< Port group 1 select
} dsmif_port_sel_t;

/** Select test data injection for DSMIFnCFGm. */
typedef enum e_dsmif_test_data_injection
{
    DSMIF_TEST_DATA_INJECTION_NORMAL    = 0,  ///< Normal mode
    DSMIF_TEST_DATA_INJECTION_ENABLE    = 1,  ///< Inversion mode
} dsmif_test_data_injection_t;

/** Select extended port for DSMIFnCFGm. */
typedef enum e_dsmif_request_ouput_sel
{
    DSMIF_REQUEST_OUPUT_SEL_BOTH_GENERATE                   = 0,  ///< Both (DFE request and Interrupt) generate
    DSMIF_REQUEST_OUPUT_SEL_INTERRUPT_GENERATE              = 1,  ///< DFE request masked. Interrupt generates
    DSMIF_REQUEST_OUPUT_SEL_INTERRUPT_MASKED                = 2,  ///< DFE request generate. Interrupt masked
    DSMIF_REQUEST_OUPUT_SEL_REQUEST_AND_INTERRUPT_MASKED    = 3,  ///< DFE request and interrupt masked
} dsmif_request_ouput_sel_t;

/** Select filter 1 bypass for DSMIFnCFGm. */
typedef enum e_dsmif_filter_1_bypass
{
    DSMIF_FILTER_1_BYPASS_ENABLE    = 0,  ///< Filter 1 enable
    DSMIF_FILTER_1_BYPASS_DISABLE   = 1,  ///< Filter 1 disable and bypass
} dsmif_filter_1_bypass_t;

/** Select filter 0 bypass for DSMIFnCFGm. */
typedef enum e_dsmif_filter_0_bypass
{
    DSMIF_FILTER_0_BYPASS_ENABLE    = 0,  ///< Filter 0 enable
    DSMIF_FILTER_0_BYPASS_DISABLE   = 1,  ///< Filter 0 disable and bypass
} dsmif_filter_0_bypass_t;

/** Select filter 1 decimation for DSMIFnCFGm. */
typedef enum e_dsmif_filter_1_decimation
{
    DSMIF_FILTER_1_DECIMATION_NO    = 0,  ///< No decimation
    DSMIF_FILTER_1_DECIMATION_2_1   = 1,  ///< Filter 1 output decimation is 2:1
} dsmif_filter_1_decimation_t;

/** Select filter 0 decimation for DSMIFnCFGm. */
typedef enum e_dsmif_filter_0_decimation
{
    DSMIF_FILTER_0_DECIMATION_NO    = 0,  ///< No decimation
    DSMIF_FILTER_0_DECIMATION_2_1   = 1,  ///< Filter 0 output decimation is 2:1
} dsmif_filter_0_decimation_t;

/** Select compare error interrupt for DSMIFnCIEN. */
typedef enum e_dsmif_compare_error_int
{
    DSMIF_COMPARE_ERROR_INT_DISABLE    = 0,  ///< Disable
    DSMIF_COMPARE_ERROR_INT_ENABLE     = 1,  ///< Enable
} dsmif_compare_error_int_t;

/** Select timing error 0 interrupt for DSMIFnCIEN. */
typedef enum e_dsmif_timming_error0_int
{
    DSMIF_TIMING_ERROR0_INT_DISABLE    = 0,  ///< Disable
    DSMIF_TIMING_ERROR0_INT_ENABLE     = 1,  ///< Enable
} dsmif_timming_error0_int_t;

/** Select timing error 0 interrupt for DSMIFnCIEN. */
typedef enum e_dsmif_timming_error1_int
{
    DSMIF_TIMING_ERROR1_INT_DISABLE    = 0,  ///< Disable
    DSMIF_TIMING_ERROR1_INT_ENABLE     = 1,  ///< Enable
} dsmif_timming_error1_int_t;

/** Comparator config for DSMIFnCCFG. */
/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/* PRQA S 0750 ++ # Advisory R-19.2 */
typedef union u_dsmif_com_cfg
{ 
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    uint32_t comcfg; ///< Raw comcfg register value
    /* PRQA S 1710 -- */
    struct
    {
        dsmif_comparator_t      comparator : 1;  ///< Enable comparator function
        uint32_t                           : 7;
        dsmif_comparator_cfg_t  nrc        : 4;  ///< Normal recovery counter
        dsmif_comparator_cfg_t  toc        : 4;  ///< Threshold over counter
        uint32_t     cthv                  : 16; ///< Comparator differential threshold value
    } comcfg_b;
} dsmif_com_cfg_t;
/* PRQA S 0750 -- */
/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/** Comparator Interrupt. */
/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/* PRQA S 0750 ++ # Advisory R-19.2 */
typedef union u_dsmif_com_int
{ 
    uint32_t comint; ///< Raw comint register value
    struct
    {
        dsmif_compare_error_int_t   compa  : 1; ///< Timing error
        dsmif_timming_error0_int_t  compa0 : 1; ///< Timing error 0
        dsmif_timming_error1_int_t  compa1 : 1; ///< Timing error 1
        uint32_t                           : 29;
    } comint_b;
} dsmif_com_int_t;
/* PRQA S 0750 -- */
/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/** filter enable register channel for DSMIFnFERm and DSMIFnTAGm. */
typedef struct st_dsmif_filter_channel
{
    dsmif_filter_t    filen;       ///< Enable or disable the channel filter.
    uint32_t   dfetag;             ///< DFE tag associated with this channel output.
    uint32_t   input_offset;       ///< Input offset applied before filtering.     
} dsmif_filter_channel_t;

/** Config register channel for DSMIFnCFGm. */
typedef struct st_dsmif_cfg
{
    dsmif_filter_0_bypass_t        filter_0_bypass;        ///< Filter 0 bypass selection.
    dsmif_filter_1_bypass_t        filter_1_bypass;        ///< Filter 1 bypass selection.
    dsmif_request_ouput_sel_t      request_output_sel;     ///< DFE request and interrupt output selection.
    dsmif_test_data_injection_t    test_data_injection;    ///< Test-data injection selection.
    dsmif_filter_0_decimation_t    filter_0_decimation;    ///< Filter 0 decimation selection.
    dsmif_filter_1_decimation_t    filter_1_decimation;    ///< Filter 1 decimation selection.
    dsmif_port_sel_t               port_sel;               ///< Extended input-port selection.
    dsmif_input_inversion_mode_t   input_version_mode;     ///< Input polarity inversion selection.
    dsmif_extended_sampling_mode_t extended_sampling_mode; ///< Normal or DDR sampling mode selection.
} dsmif_cfg_t;

/** Filter configuration */
typedef struct st_dsmif_filter_cfg
{
    dsmif_filter_order_t filter_order;     ///< Sinc filter order (1st, 2nd, or 3rd)
    dsmif_data_shift_t   data_shift;       ///< Data shift setting
    uint8_t              decimation_count; ///< Decimation count [0,255]
} dsmif_filter_cfg_t;

/** Channel error configuration:
 *  - Overcurrent upper/lower limit error detection
 */
typedef struct st_dsmif_error_detection_cfg
{ 
    union
    { /* PRQA S 0750 # Advisory R-19.2 */
        uint32_t overcurrent_detection_enable;  ///< Overcurrent enable mask

        struct
        {
            uint32_t lower_limit_enable : 1;    ///< Overcurrent detection lower limit enable
            uint32_t upper_limit_enable : 1;    ///< Overcurrent detection upper limit enable
            uint32_t                    : 30;   ///< Reserved
        } overcurrent_detection_enable_b;
    } overcurrent_detection_enable_cfg;

    uint32_t overcurrent_lower_limit[2];        ///< Overcurrent lower limit settings
    uint32_t overcurrent_upper_limit[2];        ///< Overcurrent upper limit settings
    dsmif_filter_cfg_t overcurrent_filter_cfg;  ///< Sinc filter configuration for overcurrent detection.
} dsmif_error_detection_cfg_t;

/** Channel clock configuration */
typedef struct st_dsmif_clock_cfg
{
    dsmif_clock_direction_t direction;    ///< A/D conversion clock master/slave switching
    dsmif_clock_edge_t      edge;         ///< Sampling edge selection
    uint32_t                divider;      ///< A/D conversion clock division ratio
} dsmif_clock_cfg_t;

/** Error status. */
typedef struct st_dsmif_error_status
{
    dsmif_overcurrent_status_t  channel_overcurrent_status;  ///< Channel Overcurrent state
} dsmif_error_status_t;

/** Channel interrupt configuration. */
typedef struct st_dsmif_interrupt_cfg
{
    IRQn_Type error_irq;                  ///< Channel capture data interrupt request.
    uint8_t   error_ipl;                  ///< Channel capture data interrupt priority.
    IRQn_Type data_update_irq;            ///< Channel current data update interrupt request
    uint8_t   data_update_ipl;            ///< Channel current data update interrupt priority
} dsmif_interrupt_cfg_t;

/** Channel configuration. */
typedef struct st_dsmif_channel_cfg
{
    dsmif_clock_cfg_t     clock_cfg;      ///< Channel clock configuration
    dsmif_filter_cfg_t    filter_cfg;     ///< Channel sinc filter configuration
    dsmif_interrupt_cfg_t irq_cfg;        ///< Channel interrupt configuration
#if DSMIF_CFG_FILTER_SUPPORT
    dsmif_cfg_t  dsmop_filter_cfg;        ///< Channel for DSMOP function
    dsmif_filter_channel_t filter_channel;///< Channel filter
#endif
#if DSMIF_CFG_ERROR_DETECTION_SUPPORT
    dsmif_error_detection_cfg_t error_detection_cfg; ///< Channel error detection configuration
#endif
} dsmif_channel_cfg_t;

/** DSMIF configuration extension. This extension is required and must be provided in dsmif_cfg_t::p_extend. */
typedef struct st_dsmif_extended_cfg
{
    dsmif_com_cfg_t com_cfg;                                             ///< Comparator configuration
    dsmif_com_int_t com_int;                                             ///< DSMIFnCIEN
    dsmif_com_int_t     com_int_mask;                                    ///< DSMIFnCIMK
    dsmif_com_int_t     com_error_mask;                                  ///< DSMIFnCERM
    uint32_t        compare_monitor;                                     ///< Comparator monitor
    uint32_t                    channel_mask;                            ///< Channel bitmask
    dsmif_channel_cfg_t const * p_channel_cfgs[DSMIF_MAX_NUM_CHANNELS];  ///< Configuration for each channel, set to NULL if unused
} dsmif_extended_cfg_t;

/** DSMIF instance control block. DO NOT INITIALIZE. */
typedef struct st_dsmif_instance_ctrl
{
    R_DSMIF0_Type   * p_reg;                              ///< Base register for this unit
    adc_cfg_t const * p_cfg;                              ///< Pointer to the configuration passed to Open.
    uint32_t          open;                               ///< Indicates whether the open() API has been successfully called.

/* PRQA S 3108 ++ # DP_MSR_R-3.1_UC1 */
/* PRQA S 1336 ++ # Rule-8.2 */    
    void (* p_callback)(adc_callback_args_t * p_args);    ///< Pointer to callback that is called when an dsmif_event_t occurs.
    adc_callback_args_t * p_callback_memory;              ///< Pointer to non-secure memory that can be used to pass arguments to a callback in non-secure memory.
/* PRQA S 1336 -- */
/* PRQA S 3108 -- */
    /* Pointer to context to be passed into callback function */
    void * p_context;
} dsmif_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const adc_api_t g_adc_on_dsmif;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_Open(adc_ctrl_t * p_ctrl, adc_cfg_t const * const p_cfg);
fsp_err_t R_DSMIF_ScanCfg(adc_ctrl_t * p_ctrl, void const * const p_extend);
fsp_err_t R_DSMIF_ScanStart(adc_ctrl_t * p_ctrl);
fsp_err_t R_DSMIF_ScanGroupStart(adc_ctrl_t * p_ctrl, adc_group_mask_t group_mask);
fsp_err_t R_DSMIF_ScanStop(adc_ctrl_t * p_ctrl);
fsp_err_t R_DSMIF_ScanStatusGet(adc_ctrl_t * p_ctrl, adc_status_t * p_status);
/* PRQA S 1710 ++ # Advisory D-4.5 */
fsp_err_t R_DSMIF_Read(adc_ctrl_t * p_ctrl, adc_channel_t const reg_id, uint16_t * const p_data); 
/* PRQA S 1710 -- */
fsp_err_t R_DSMIF_Read32(adc_ctrl_t * p_ctrl, adc_channel_t const reg_id, uint32_t * const p_data); 
fsp_err_t R_DSMIF_Calibrate(adc_ctrl_t * p_ctrl, void const * p_extend);
fsp_err_t R_DSMIF_OffsetSet(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, int32_t const offset);
fsp_err_t R_DSMIF_CallbackSet(adc_ctrl_t * const          p_ctrl,
                              void (                    * p_callback)(adc_callback_args_t * p_args), /* PRQA S 1536 -- */
                              void * const                p_context,
                              adc_callback_args_t * const p_callback_memory);
fsp_err_t R_DSMIF_Close(adc_ctrl_t * p_ctrl);
fsp_err_t R_DSMIF_InfoGet(adc_ctrl_t * const p_ctrl, adc_info_t * const p_adc_info);

fsp_err_t R_DSMIF_ErrorDetectionEnable(adc_ctrl_t * p_ctrl);
fsp_err_t R_DSMIF_ErrorStatusGet(adc_ctrl_t * p_ctrl, dsmif_error_status_t * p_error_status);

/*******************************************************************************************************************//**
 * @} (end defgroup DSMIF)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif

