/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_CLOCK_MONITOR_API_H
#define R_CLOCK_MONITOR_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MONITORING_INTERFACES
 * @defgroup CLOCK_MONITOR_API Clock Monitor Interface
 * @brief Interface for Clock Monitor functions.
 *
 * @section CLOCK_MONITOR_API_Summary Summary
 * The Clock Monitor interface for the Clock Monitor peripheral functionality, including verifying whether the frequency
 * of a clock is within the specified range.
 *
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Configuration parameters. */
typedef struct st_clock_monitor_cfg
{
    /** Placeholder for user data.  Passed to the user callback in wdt_callback_args_t. */
    void const * p_context;            ///< Pointer to the user-provided context
    void const * p_extend;             ///< Placeholder for user extension.
} clock_monitor_cfg_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 */
typedef void clock_monitor_ctrl_t;

/** Functions implemented at the HAL layer will follow this API. */
typedef struct st_clock_monitor_api
{
    /** Initial configuration.
     * @param[in]  p_ctrl       Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]  p_cfg        Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(clock_monitor_ctrl_t * const p_ctrl, clock_monitor_cfg_t const * const p_cfg);

    /** Enables clock monitor channel.
     * @param[in]   p_ctrl     Control block set in @ref clock_monitor_api_t::open call for this channel.
     */
    fsp_err_t (* enable)(clock_monitor_ctrl_t * const p_ctrl);

    /** Reset each channel.
     * @param[in]   p_ctrl     Control block set in @ref clock_monitor_api_t::open call for this channel.
     */
    fsp_err_t (* reset)(clock_monitor_ctrl_t * const p_ctrl);

    /** Self-diagnosis of the clock monitor.
     * @param[in]   p_ctrl     Control block set in @ref clock_monitor_api_t::open call for this channel.
     */
    fsp_err_t (* selfTest)(clock_monitor_ctrl_t * const p_ctrl);

    /** Allows driver to be reconfigured and may reduce power consumption.
     * @param[in]   p_ctrl     Control block set in @ref clock_monitor_api_t::open call for this channel.
     */
    fsp_err_t (* close)(clock_monitor_ctrl_t * const p_ctrl);
} clock_monitor_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_clock_monitor_instance
{
    clock_monitor_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    clock_monitor_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    clock_monitor_api_t const * p_api;  ///< Pointer to the API structure for this instance
} clock_monitor_instance_t;

/** @} (end defgroup CLOCK_MONITOR_API) */
/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_CLOCK_MONITOR_API_H */
