/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MONITORING_INTERFACES
 * @defgroup LPS_API LPS Interface
 * @brief Interface for Low Power Sampler functions.
 *
 * @section LPS_API_Summary Summary
 * LPS check the digital input ports and analog input ports without using the CPU.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef R_LPS_API_H
#define R_LPS_API_H

/*********************************************************************************************************************
 * Includes
 ********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/*********************************************************************************************************************
 * Macro definitions
 ********************************************************************************************************************/

/*********************************************************************************************************************
 * Typedef definitions
 ********************************************************************************************************************/

/** Control block. Allocate an instance specific control block to pass into the LPS API calls. */
typedef void lps_ctrl_t;

/** LPS operating mode */
typedef enum e_lps_mode
{
    LPS_MODE_DIGITAL = 0,                            ///< Digital input mode
    LPS_MODE_ANALOG,                                 ///< Analog input mode
    LPS_MODE_DIGITAL_AND_ANALOG                      ///< Digital and Analog input mode
} lps_mode_t;

/** Sequence Start Trigger Select */
typedef enum e_lps_trigger_select_tjis
{
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ2I0 = 0,          ///< 000: INTTAUJ2I0
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ2I1,              ///< 001: INTTAUJ2I1
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ2I2,              ///< 010: INTTAUJ2I2
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ2I3,              ///< 011: INTTAUJ2I3
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ3I0,              ///< 100: INTTAUJ3I0
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ3I1,              ///< 101: INTTAUJ3I1
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ3I2,              ///< 110: INTTAUJ3I2
    LPS_TRIGGER_SELECT_TJIS_INTTAUJ3I3               ///< 111: INTTAUJ3I3
} lps_trigger_select_tjis_t;

/** Number of Times the Port Is Read. */
typedef enum e_lps_numdp_time
{
    LPS_NUMDP_TIME_1 = 0,                            ///< 000B: One time the port is read
    LPS_NUMDP_TIMES_2,                               ///< 001B: Two times the port is read
    LPS_NUMDP_TIMES_3,                               ///< 010B: Three times the port is read
    LPS_NUMDP_TIMES_4,                               ///< 011B: Four times the port is read
    LPS_NUMDP_TIMES_5,                               ///< 100B: Five times the port is read
    LPS_NUMDP_TIMES_6,                               ///< 101B: Six times the port is read
    LPS_NUMDP_TIMES_7,                               ///< 110B: Seven times the port is read
    LPS_NUMDP_TIMES_8                                ///< 111B: Eight times the port is read
} lps_numdp_time_t;

/** This register indicates the result of comparing the data sequentially captured. */
typedef enum e_lps_result_comparison
{
    LPS_RESULT_COMPARISON_MATCH = 0,                 ///< 0: The result of comparison is a match.
    LPS_RESULT_COMPARISON_MISMATCH                   ///< 1: The result of comparison is a mismatch.
} lps_result_comparison_t;

/** LPS state */
typedef enum e_lps_state
{
    LPS_STATE_INITIAL = 0,                           ///< 0: Initial state before the occurrence of the start trigger
    LPS_STATE_IN_PROGRESS                            ///< 1: LPS operation is in progress (after the start trigger occurs)
} lps_state_t;

/** Digital input mode */
typedef enum e_lps_dpen_digital
{
    LPS_DPEN_DIGITAL_DISABLE = 0,	                 ///< 0: Digital input mode is disabled
    LPS_DPEN_DIGITAL_ENABLE = 1, 	                 ///< 1: Digital input mode is enabled
} lps_dpen_digital_t;

/** Analog input mode */
typedef enum e_lps_aden_analog
{
    LPS_ADEN_ANALOG_DISABLE = 0,	                 ///< 0: Analog input mode is disabled
    LPS_ADEN_ANALOG_ENABLE = 1, 	                 ///< 1: Analog input mode is enabled
} lps_aden_analog_t;

/** LPS status */
typedef struct st_lps_status
{
    lps_state_t state;                               ///< Current timer state (running or stopped)
} lps_status_t;

/** Callback function parameter data */
typedef struct st_lps_callback_args
{
    void const * p_context;                          ///< Context provided to user during callback.
} lps_callback_args_t;

/** LPS configuration structure */
typedef struct st_lps_cfg
{
    lps_mode_t mode;                                               ///< Mode selection: Digital or Analog

    lps_numdp_time_t numdp_time;                                   ///< LPS Numdp time.

    lps_trigger_select_tjis_t tjis_select;                         ///< LPS Tauj select.

    uint16_t cnt_analog;                                           ///< Setting count value analog

    uint16_t cnt_digital;                                          ///< Setting count value digital

    /** Configuration for LPS Event processing. */
    void (* p_callback)(lps_callback_args_t * p_args);             ///< Pointer to callback function.

    void const * p_context;                                        ///< User defined context passed into callback function.

    /** Pointer to LPS peripheral specific configuration. */
    void const * p_extend;                                         ///< LPS hardware dependent configuration.

    /** LPS generic configuration. */
    IRQn_Type port_polling_end_irq;                                ///< Port polling end interrupt vector
    uint8_t   port_polling_end_ipl;                                ///< Port polling end interrupt priority
    IRQn_Type digital_port_error_irq;                              ///< Digital port error interrupt vector
    uint8_t   digital_port_error_ipl;                              ///< Digital port error interrupt priority

} lps_cfg_t;

/** LPS API structure. General timer functions implemented at the HAL layer follow this API. */
typedef struct st_lps_api
{
    /** Initial the LPS operation in Digital Input Mode and Analog Input mode.
     * @par Implemented as
     * - @ref R_LPS_Open()
     *
     * @param[in]   p_ctrl      Pointer to control block. Must be declared by user. Elements set here.
     * @param[in]   p_cfg       Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg);

    /** Start the LPS operation in Digital Input Mode and Analog Input mode.
     * @par Implemented as
     * - @ref R_LPS_Start()
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* start)(lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg);

    /** Stop the LPS operation in Digital Input Mode and Analog Input mode.
     * @par Implemented as
     * - @ref R_LPS_Stop()
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* stop)(lps_ctrl_t * const p_ctrl, lps_cfg_t const * const p_cfg);

    /** Close the LPS operation in Digital Input Mode and Analog Input mode.
     * @par Implemented as
     * - @ref R_LPS_Close()
     *
     * @param[in]   p_ctrl     Pointer to the control block for the module
     */
    fsp_err_t (* close)(lps_ctrl_t * const p_ctrl);

    /**
     * Specify callback function and optional context pointer and working memory pointer.
     * @par Implemented as
     * - @ref R_LPS_CallbackSet()
     *
     * @param[in]   p_ctrl                   Pointer to the LPS control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(lps_ctrl_t * const p_ctrl, void (* p_callback)(lps_callback_args_t * p_arg),
                              void * const p_context, lps_callback_args_t * const p_callback_memory);

    /** Get the current LPS status.
     * @par Implemented as
     * - @ref R_LPS_StatusGet()
     *
     * @param[in]  p_ctrl        Pointer to control structure.
     * @param[out] p_status      Pointer to status structure to populate.
     */
    fsp_err_t (* statusGet) (lps_ctrl_t const * const p_ctrl, lps_status_t * const p_status);
} lps_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_lps_instance
{
    lps_ctrl_t      * p_ctrl;          ///< Pointer to the control structure for this instance.
    lps_cfg_t const * p_cfg;           ///< Pointer to the configuration structure for this instance.
    lps_api_t const * p_api;           ///< Pointer to the API structure for this instance.
} lps_instance_t;

/*****************************************************************************************************************//**
 * @} (end defgroup LPS_API)
 ********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                  /* R_LPS_API_H */
