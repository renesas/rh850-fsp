/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_FCMP_H
#define R_FCMP_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup FCMP
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_fcmp_cfg.h"
#include "r_fcmp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "FCMP" in ASCII, used to determine if channel is open. */
#define FCMP_OPEN         (0x46434D50U)
#define FCMP_CLOSE        (0x00000000U)

#define FCMP_FALSE        (0U)         /* PRQA S 1534 */
#define FCMP_TRUE         (1U)         /* PRQA S 1534 */

#define FCMP_CHANNEL_0    (0U)
#define FCMP_CHANNEL_1    (1U)
#define FCMP_CHANNEL_2    (2U)
#define FCMP_CHANNEL_3    (3U)
#define FCMP_CHANNEL_4    (4U)
#define FCMP_CHANNEL_5    (5U)
#define FCMP_CHANNEL_6    (6U)
#define FCMP_CHANNEL_7    (7U)
#define FCMP_CHANNEL_8    (8U)
#define FCMP_CHANNEL_9    (9U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Analog Input */
typedef enum e_fcmp_analog_input       /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    FCMP_ANALOG_INPUT_NON_SELECT = 0,  ///< non select
    FCMP_ANALOG_INPUT_CH0_SELECT = 1,  ///< ch0 select
    FCMP_ANALOG_INPUT_CH1_SELECT = 2,  ///< ch1 select (Only FCMP0 and FCMP1 are valid)
} fcmp_analog_input_t;

/** Compare operation mode */
typedef enum e_fcmp_compare_mode
{
    FCMP_COMPARE_MODE_1 = 0,           ///< Compare with threshold of 2 levels (Upper limit / Lower limit)
    FCMP_COMPARE_MODE_2 = 1,           ///< Compare with threshold of 1 level (indicated by SLVAL bit of FCMPnDACCFG0)
} fcmp_compare_mode_t;

/** Pull-Down for the reference/input of comparator of comparator in self-diagnosis mode */
typedef enum e_fcmp_pulldown_reference
{
    FCMP_PULLDOWN_REFERENCE_NO_OPERATION = 0, ///< Do not enable pull-down for the reference of comparator in self-diagnosis mode
    FCMP_PULLDOWN_REFERENCE_PULL_DOWN    = 1, ///< Enable pull-down for the reference of comparator in self-diagnosis mode
} fcmp_pulldown_reference_t;

/** Pull-Up for the reference/input of comparator of comparator in self-diagnosis mode */
typedef enum e_fcmp_pullup_reference
{
    FCMP_PULLUP_REFERENCE_NO_OPERATION = 0, ///< Do not enable pull-up for the reference of comparator in self-diagnosis mode
    FCMP_PULLUP_REFERENCE_PULL_UP      = 1, ///< Enable pull-up for the reference of comparator in self-diagnosis mode
} fcmp_pullup_reference_t;

/** Pull up or Pull Down for IO self-diagnosis.*/
typedef enum e_fcmp_io_init
{
    FCMP_IO_INIT_PULL_DOWN = 0,        ///< Select pull-down for IO self-diagnosis.
    FCMP_IO_INIT_PULL_UP   = 1,        ///< Select pull-up for IO self-diagnosis.
} fcmp_io_init_t;

typedef struct st_fcmp_config_trigger
{
    bool ext_start_trg;                ///< External trigger input enable for channe m (m=0 to 9)
    bool sys_start_reg;                ///< Synchronous compare start request for the channel m (m=0 to 9)
} fcmp_config_trigger_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref fcmp_api_t::open is called. */
typedef struct st_fcmp_instance_ctrl
{
    uint32_t           open;                           ///< Whether or not channel is open.
    const fcmp_cfg_t * p_cfg;                          ///< Pointer to initial configurations.
    R_FCMPn_Type     * p_reg_channel;                  ///< Base register for this channel.
    R_FCMPC_Type     * p_reg_common;                   ///< Base register for channel common register

    void (* p_callback)(fcmp_callback_args_t * p_arg); ///< Pointer to callback.
    fcmp_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    void                 * p_context;                  ///< Pointer to context to be passed into callback function.
} fcmp_instance_ctrl_t;

/** Optional FCMP extension data structure. */
typedef struct st_fcmp_extended_cfg
{
    bool empty_error;                     ///< Empty error interrupt output enable bit
    bool parity_error;                    ///< Parity error interrupt output enable bit.
    bool id_error;                        ///< ID Error interrupt output enable bit.
    bool ilhen;                           ///< Comparator result interrupt detection condition setting bit.
    bool illen;                           ///< Comparator result interrupt detection condition setting bit.
    bool ithlen;                          ///< Comparator result interrupt detection condition setting bit.
    bool itlhen;                          ///< Comparator result interrupt detection condition setting bit.
    bool intmd;                           ///< Interrupt output mask control setting linked with interrupt flag.
    bool inten;                           ///< Comparator result interrupt output enable bit.
    bool dac_data_update_interrupt;       ///< DAC Data update interrupt output enable bit.
    bool actuator_current_control;        ///< This bit enables or disables the actuator current control signal output.

    uint8_t                   cmpwait;    ///< These bits select the time to wait for the DAC settling time from DAC Data update timing.
    bool                      self_diagnosis_mode;
    fcmp_analog_input_t       analog_input;
    fcmp_compare_mode_t       compare_mode;
    fcmp_pulldown_reference_t cmprpldn;   ///< This bit controls the Pull-Down for the reference of comparator in self-diagnosis mode.
    fcmp_pullup_reference_t   cmprplup;   ///< This bit controls the Pull-Up for the reference of comparator in self-diagnosis mode.
    fcmp_pulldown_reference_t cmpipldn;   ///< This bit controls the Pull-Down for the input of comparator in self-diagnosis mode.
    fcmp_pullup_reference_t   cmpiplup;   ///< This bit controls the Pull-Up for the input of comparator in self-diagnosis mode.
    fcmp_io_init_t            io_init;    ///< This bit control Pull up or Pull Down for IO self-diagnosis

    fcmp_dac_data_update_t dac_data_update;

    fcmp_config_trigger_t config_trigger; ///< Config compare start type
} fcmp_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const fcmp_api_t g_fcmp_on_fcmp;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_FCMP_Open(fcmp_ctrl_t * const p_ctrl, fcmp_cfg_t const * const p_cfg);
fsp_err_t R_FCMP_Close(fcmp_ctrl_t * const p_ctrl);
fsp_err_t R_FCMP_Start(fcmp_ctrl_t * const p_ctrl);
fsp_err_t R_FCMP_Stop(fcmp_ctrl_t * const p_ctrl);
fsp_err_t R_FCMP_ClearFlagInterrupt(fcmp_ctrl_t * const p_ctrl);
fsp_err_t R_FCMP_ClearStatusError(fcmp_ctrl_t * const p_ctrl);
fsp_err_t R_FCMP_StatusGet(fcmp_ctrl_t * const p_ctrl, fcmp_status_t * const p_status);
fsp_err_t R_FCMP_CallbackSet(fcmp_ctrl_t * const          p_api_ctrl,
                             void (                     * p_callback)(fcmp_callback_args_t * p_args),
                             void * const                 p_context,
                             fcmp_callback_args_t * const p_callback_memory);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end addtogroup FCMP)
 **********************************************************************************************************************/

#endif                                 /* R_FCMP_H */
