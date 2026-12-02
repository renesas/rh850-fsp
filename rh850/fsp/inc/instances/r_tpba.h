/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_TPBA_H
#define R_TPBA_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup TPBA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_tpba_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** Maximum number of logical patterns in 16-bit pattern mode. */
#define TPBA_PATTERN_COUNT_16BIT_MAX    (64U)  /* PRQA S 1534 # Advisory R-2.5 */

/** Maximum number of logical patterns in 8-bit pattern mode. */
#define TPBA_PATTERN_COUNT_8BIT_MAX     (128U) /* PRQA S 1534 # Advisory R-2.5 */

/** Number of physical 16-bit TPBA duty buffer registers. */
#define TPBA_BUFFER_WORD_COUNT          (64U)

/** Maximum period count in 16-bit pattern mode. */
#define TPBA_PERIOD_COUNTS_16BIT_MAX    (65536U) /* PRQA S 1534 # Advisory R-2.5 */

/** Maximum period count in 8-bit pattern mode. */
#define TPBA_PERIOD_COUNTS_8BIT_MAX     (256U)   /* PRQA S 1534 # Advisory R-2.5 */

/** Maximum duty count in 16-bit pattern mode. */
#define TPBA_DUTY_COUNTS_16BIT_MAX      (65535U) /* PRQA S 1534 # Advisory R-2.5 */

/** Maximum duty count in 8-bit pattern mode. */
#define TPBA_DUTY_COUNTS_8BIT_MAX       (255U)   /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** TPBA duty-pattern storage mode. */
typedef enum e_tpba_pattern_mode                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TPBA_PATTERN_MODE_16BIT_64 = 0U,                    ///< 64 logical duty patterns, each stored as one 16-bit BUF entry.
    TPBA_PATTERN_MODE_8BIT_128 = 1U,                    ///< 128 logical duty patterns, packed as two 8-bit values per BUF entry.
} tpba_pattern_mode_t;

/** TPBA active output level. */
typedef enum e_tpba_active_level                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TPBA_ACTIVE_LEVEL_HIGH = 0U,                        ///< Active high, inactive low.
    TPBA_ACTIVE_LEVEL_LOW  = 1U,                        ///< Active low, inactive high.
} tpba_active_level_t;

/** Timing used to transfer runtime CMP0 and TOL changes to the internal reload buffer. */
typedef enum e_tpba_reload_timing                       /* PRQA S 1536 # Advisory R-2.4 */
{
    TPBA_RELOAD_TIMING_PATTERN_END = 0U,                ///< Apply CMP0 and TOL changes at pattern match (IPAT).
    TPBA_RELOAD_TIMING_PERIOD_END  = 1U,                ///< Apply CMP0 and TOL changes at period match (IPRD).
} tpba_reload_timing_t;

/** TPBA output control source. */
typedef enum e_tpba_output_control                      /* PRQA S 1536 # Advisory R-2.4 */
{
    TPBA_OUTPUT_CONTROL_SOFTWARE = 0U,                  ///< TPBAnO output level is controlled by TPBAnTO.
    TPBA_OUTPUT_CONTROL_TIMER    = 1U,                  ///< TPBAnO output level is controlled by timer operation.
} tpba_output_control_t;

/** TPBA software-controlled output level. */
typedef enum e_tpba_output_level                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TPBA_OUTPUT_LEVEL_LOW  = 0U,                        ///< Output low level.
    TPBA_OUTPUT_LEVEL_HIGH = 1U,                        ///< Output high level.
} tpba_output_level_t;

/** TPBA channel control block. DO NOT INITIALIZE. Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_tpba_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                           ///< Whether or not the instance is open.
    timer_cfg_t const * p_cfg;                          ///< Pointer to the initial configuration.
    R_TPBA_Type       * p_reg;                          ///< Pointer to TPBA unit registers.
    void (* p_callback)(timer_callback_args_t * p_arg); ///< Pointer to the callback function.
    timer_callback_args_t * p_callback_memory;          ///< Pointer to optional callback argument memory.
    void * p_context;                                   ///< Pointer to context passed to the callback.
} tpba_instance_ctrl_t;

/** Optional TPBA extension configuration. */
typedef struct st_tpba_extended_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    tpba_pattern_mode_t  pattern_mode;                  ///< Duty-pattern storage mode.
    uint16_t             pattern_count;                 ///< Number of active logical patterns, CMP1 receives this value minus one.
    uint16_t const     * p_pattern;                     ///< Pointer to unpacked logical duty-pattern values.
    tpba_active_level_t  active_level;                  ///< Active output level selected by TOL.
    bool                 output_enable;                 ///< Enable timer-controlled TPBAnO output.
    tpba_reload_timing_t reload_timing;                 ///< Runtime CMP0 and TOL reload timing selected by RDM0.

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)
    bsp_intsel_t iprd_intsel_cfg;                       ///< Interrupt selection configuration for INTTPBAnIPRD.
    bsp_intsel_t idty_intsel_cfg;                       ///< Interrupt selection configuration for INTTPBAnIDTY.
    bsp_intsel_t ipat_intsel_cfg;                       ///< Interrupt selection configuration for INTTPBAnIPAT.
#endif

    IRQn_Type duty_match_irq;                           ///< INTTPBAnIDTY interrupt vector.
    uint8_t   duty_match_ipl;                           ///< INTTPBAnIDTY interrupt priority.
    IRQn_Type pattern_match_irq;                        ///< INTTPBAnIPAT interrupt vector.
    uint8_t   pattern_match_ipl;                        ///< INTTPBAnIPAT interrupt priority.
} tpba_extended_cfg_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Timer API structure for TPBA. */
extern const timer_api_t g_timer_on_tpba;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_TPBA_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_TPBA_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TPBA_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TPBA_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TPBA_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TPBA_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TPBA_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_TPBA_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_TPBA_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                 uint32_t const              compare_match_value,
                                 timer_compare_match_t const match_channel);
fsp_err_t R_TPBA_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_TPBA_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_TPBA_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_TPBA_CallbackSet(timer_ctrl_t * const          p_api_ctrl,
                             void (                      * p_callback)(timer_callback_args_t * p_args),
                             void * const                  p_context,
                             timer_callback_args_t * const p_callback_memory);

fsp_err_t R_TPBA_PatternDutySet(timer_ctrl_t * const p_ctrl,
                                uint16_t const       pattern_index,
                                uint16_t const       duty_cycle_counts);

fsp_err_t R_TPBA_PatternCountSet(timer_ctrl_t * const p_ctrl, uint16_t const pattern_count);

fsp_err_t R_TPBA_OutputControlSet(timer_ctrl_t * const p_ctrl, tpba_output_control_t const output_control);

fsp_err_t R_TPBA_OutputLevelSet(timer_ctrl_t * const p_ctrl, tpba_output_level_t const output_level);
fsp_err_t R_TPBA_ActiveLevelSet(timer_ctrl_t * const p_ctrl, tpba_active_level_t const active_level);

/*******************************************************************************************************************//**
 * @} (end defgroup TPBA)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_TPBA_H */
