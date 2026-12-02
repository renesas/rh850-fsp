/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_CLMA_H
#define R_CLMA_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_clma_cfg.h"
#include "bsp_api.h"
#include "r_clock_monitor_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CLMA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Channel source for Clock Monitor */
typedef enum e_clma_channel            /* PRQA S 1536 # Advisory R-2.4 */
{
    CLMA_CHANNEL_0  = 0,               ///< Select channel 0
    CLMA_CHANNEL_1  = 1,               ///< Select channel 1
    CLMA_CHANNEL_2  = 2,               ///< Select channel 2
    CLMA_CHANNEL_3  = 3,               ///< Select channel 3
    CLMA_CHANNEL_4  = 4,               ///< Select channel 4
    CLMA_CHANNEL_5  = 5,               ///< Select channel 5
    CLMA_CHANNEL_6  = 6,               ///< Select channel 6
    CLMA_CHANNEL_7  = 7,               ///< Select channel 7
    CLMA_CHANNEL_8  = 8,               ///< Select channel 8
    CLMA_CHANNEL_9  = 9,               ///< Select channel 9
    CLMA_CHANNEL_10 = 10,              ///< Select channel 10
    CLMA_CHANNEL_11 = 11,              ///< Select channel 11
    CLMA_CHANNEL_12 = 12,              ///< Select channel 12
    CLMA_CHANNEL_13 = 13,              ///< Select channel 13
    CLMA_CHANNEL_14 = 14,              ///< Select channel 14
    CLMA_CHANNEL_15 = 15,              ///< Select channel 15
    CLMA_CHANNEL_16 = 16,              ///< Select channel 16
    CLMA_CHANNEL_17 = 17,              ///< Select channel 17
} clma_channel_t;

/** Result of Self Test */
typedef enum e_clma_self_test_status   /* PRQA S 1536 # Advisory R-2.4 */
{
    CLMA_SELF_TEST_STATUS_FAIL = 0,    ///< Clock Monitor did not detect failure
    CLMA_SELF_TEST_STATUS_PASS = 1,    ///< Clock Monitor selftest passed
} clma_self_test_status_t;

/** Configuration parameters for a CLMA channel. */
/* PRQA S 5209 ++ # Advisory R-4.6 */
typedef struct st_clma_channel_config  /* PRQA S 1536 # Advisory R-2.4 */
{
    double   monitored_tolerance;      ///< Allowed frequency tolerance (%) of the monitored clock
    double   sampling_tolerance;       ///< Allowed frequency tolerance (%) of the sampling clock
    uint32_t sampling_frequency;       ///< Frequency (Hz) of the sampling clock used for monitoring
    uint32_t monitored_frequency;      ///< Frequency (Hz) of the clock being monitored
} clma_channel_config_t;

/* PRQA S 5209 -- */
/** Frequency Monitoring Thresholds. */
typedef struct st_clma_limits                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t lower_limit;                       ///< Minimum acceptable frequency count
    uint16_t higher_limit;                      ///< Maximum acceptable frequency count
} clma_limits_t;

/** CLMA private control block. DO NOT MODIFY. Initialization occurs when R_CLMA_Open() is called. */
typedef struct st_clma_instance_ctrl            /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                              ///< Indicates whether the open() API has been successfully called.
    clock_monitor_cfg_t const * p_cfg;          ///< Pointer to the configuration block.
    void const                * p_context;      ///< Placeholder for user data
    R_CLMA0_Type              * p_reg;          ///< Base register for this channel
    clma_channel_config_t       channel_config; ///< Configuration for the channel
} clma_instance_ctrl_t;

/** CLMA extended configuration */
typedef struct st_clma_extended_cfg             /* PRQA S 1536 # Advisory R-2.4 */
{
    clma_channel_t channel;                     ///< Channel of Clock Monitor module
} clma_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const clock_monitor_api_t g_clock_monitor_on_clma;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_CLMA_Open(clock_monitor_ctrl_t * const p_ctrl, clock_monitor_cfg_t const * const p_cfg);
fsp_err_t R_CLMA_Enable(clock_monitor_ctrl_t * const p_ctrl);
fsp_err_t R_CLMA_Reset(clock_monitor_ctrl_t * const p_ctrl);
fsp_err_t R_CLMA_SelfTest(clock_monitor_ctrl_t * const p_ctrl);
fsp_err_t R_CLMA_Close(clock_monitor_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup CLMA)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_CLMA_H */
