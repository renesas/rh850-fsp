/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_ENCA_H
#define R_ENCA_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ENCA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_enca_cfg.h"
#include "r_enca_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "ENCA" in ASCII, used to determine if channel is open. */
#define ENCA_OPEN         (0x454E4341U)
#define ENCA_CLOSE        (0x00000000U)

#define ENCA_FALSE        (0U)
#define ENCA_TRUE         (1U)

#define ENCA_CCR0         (0U)
#define ENCA_CCR1         (1U)

#define ENCA_OVF_FLAG     (0U)
#define ENCA_UDF_FLAG     (1U)

#define ENCA_CHANNEL_0    (0U)
#define ENCA_CHANNEL_1    (1U)         /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Input level detection for encoder inputs. */
typedef enum e_enca_level_detection    /* PRQA S 1536 # Advisory R-2.4 */
{
    ENCA_LEVEL_DETECTION_LOW  = 0U,    ///< Low level detection.
    ENCA_LEVEL_DETECTION_HIGH = 1U,    ///< High level detection.
} enca_level_detection_t;

/** Input edge detection for encoder inputs. */
typedef enum e_enca_edge_detection     /* PRQA S 1536 # Advisory R-2.4 */
{
    ENCA_EDGE_DETECTION_NONE    = 0U,  ///< No edge detection.
    ENCA_EDGE_DETECTION_RISING  = 1U,  ///< Rising edge detection.
    ENCA_EDGE_DETECTION_FALLING = 2U,  ///< Falling edge detection.
    ENCA_EDGE_DETECTION_BOTH    = 3U,  ///< Both edges detection.
} enca_edge_detection_t;

/** ENCA counter operation mode. */
typedef enum e_enca_counter_mode       /* PRQA S 1536 # Advisory R-2.4 */
{
    ENCA_COUNTER_MODE_0 = 0U,          ///< Mode 0 when ENCAnUDS[1:0] = 00.
    ENCA_COUNTER_MODE_1 = 1U,          ///< Mode 1 when ENCAnUDS[1:0] = 01.
    ENCA_COUNTER_MODE_2 = 2U,          ///< Mode 2 when ENCAnUDS[1:0] = 10.
    ENCA_COUNTER_MODE_3 = 3U,          ///< Mode 3 when ENCAnUDS[1:0] = 11.
} enca_counter_mode_t;

/** ENCA clear operation mode. */
typedef enum e_enca_clear_mode         /* PRQA S 1536 # Advisory R-2.4 */
{
    ENCA_CLEAR_MODE_0      = 0U,       ///< Clear mode 0 when ENCAnSCE = 0.
    ENCA_CLEAR_MODE_1      = 1U,       ///< Clear mode 1 when ENCAnSCE = 1.
    ENCA_CLEAR_MODE_UNUSED = 2U,       ///< Clear control is disabled.
} enca_clear_mode_t;

/** ENCAnCCRn register function. */
typedef enum e_enca_reg_function       /* PRQA S 1536 # Advisory R-2.4 */
{
    ENCA_FUNC_COMPARE = 0U,            ///< ENCAnCCRn is used as compare register.
    ENCA_FUNC_CAPTURE = 1U,            ///< ENCAnCCRn is used as capture register.
    ENCA_FUNC_UNUSED  = 2U,            ///< ENCAnCCRn function is unused.
} enca_reg_function_t;

/* Commonize ENCA peripheral. */
#if (1U == BSP_FEATURE_R_ENCA0_TYPE_USED)
typedef R_ENCA0_Type R_ENCAn_Type;
#else
typedef R_ENCA1_Type R_ENCAn_Type;
#endif

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref enca_api_t::open is called. */
typedef struct st_enca_instance_ctrl                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t           open;                           ///< Whether or not channel is open.
    const enca_cfg_t * p_cfg;                          ///< Pointer to initial configurations.
    R_ENCAn_Type     * p_reg;                          ///< Base register for this channel.

    void (* p_callback)(enca_callback_args_t * p_arg); ///< Pointer to callback.
    enca_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    void                 * p_context;                  ///< Pointer to context to be passed into callback function.
} enca_instance_ctrl_t;

/** Optional ENCA extension data structure. */
typedef struct st_enca_extended_cfg                    /* PRQA S 1536 # Advisory R-2.4 */
{
    enca_counter_mode_t   counter_mode;                ///< Select counter operation mode of ENCA.
    enca_edge_detection_t counter_edge;                ///< Select valid input edge for ENCAnE0, ENCAnE1.
    uint16_t              counter_init_value;          ///< Set the counter initial value.

    enca_clear_mode_t      clear_mode;                 ///< Select clear operation mode of ENCA.
    enca_edge_detection_t  clear_edge;                 ///< Select valid clear input edge for ENCAnEC.
    enca_level_detection_t clear_level_input_z;        ///< Select valid clear input level for ENCAnEC.
    enca_level_detection_t clear_level_input_b;        ///< Select valid clear input level for ENCAnE1.
    enca_level_detection_t clear_level_input_a;        ///< Select valid clear input level for ENCAnE0.

    enca_reg_function_t   capcom_0_func;               ///< Select function operation for the ENCAnCCR0.
    uint16_t              capcom_0_match_value;        ///< Set the value to be compared with the timer counter value.
    bool                  capcom_0_match_clear;        ///< Enable/Disable clear operation upon compare match of ENCAnCCR0.
    bool                  capcom_0_underflow_load;     ///< Enable/Disable the loading counter function upon underflow.
    enca_edge_detection_t capcom_0_capture_edge;       ///< Select valid input edge for ENCAnTTIN0.

    enca_reg_function_t   capcom_1_func;               ///< Select function operation for the ENCAnCCR1.
    uint16_t              capcom_1_match_value;        ///< Set the value to be compared with the timer counter value.
    bool                  capcom_1_match_clear;        ///< Enable/Disable clear operation upon compare match of ENCAnCCR1.
    bool                  capcom_1_mask_func;          ///< Enable/Disable the compare 1 match interrupt mask function.
    bool                  capcom_1_mask_func_cancel;   ///< Enable/Disable the trigger for cancelling masking of compare 1 match interrupt.
    bool                  capcom_1_capture_by_clear;   ///< Enable/Disable using clear control as the capture trigger to ENCAnCCR1.
    enca_edge_detection_t capcom_1_capture_edge;       ///< Select valid input edge for ENCAnTTIN1.

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ == 1U)
    bsp_intsel_t iov_intsel_cfg;                       ///< Interrupt Number Selection for Overflow Interrupt.
    bsp_intsel_t cc0_intsel_cfg;                       ///< Interrupt Number Selection for Capture/Compare Match Interrupt 0.
    bsp_intsel_t cc1_intsel_cfg;                       ///< Interrupt Number Selection for Capture/Compare Match Interrupt 1.
    bsp_intsel_t iud_intsel_cfg;                       ///< Interrupt Number Selection for Underflow Interrupt.
    bsp_intsel_t iec_intsel_cfg;                       ///< Interrupt Number Selection for Encoder Clear Interrupt.
#endif
} enca_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const enca_api_t g_enca_on_enca;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_ENCA_Open(enca_ctrl_t * const p_ctrl, enca_cfg_t const * const p_cfg);
fsp_err_t R_ENCA_Close(enca_ctrl_t * const p_ctrl);
fsp_err_t R_ENCA_Start(enca_ctrl_t * const p_ctrl);
fsp_err_t R_ENCA_Stop(enca_ctrl_t * const p_ctrl);
fsp_err_t R_ENCA_Reset(enca_ctrl_t * const p_ctrl);
fsp_err_t R_ENCA_StatusGet(enca_ctrl_t * const p_ctrl, enca_status_t * const p_status);
fsp_err_t R_ENCA_CounterSet(enca_ctrl_t * const p_ctrl, uint16_t counter);
fsp_err_t R_ENCA_CompareMatchSet(enca_ctrl_t * const p_ctrl,
                                 uint16_t const      compare_match_value,
                                 uint8_t const       match_register);
fsp_err_t R_ENCA_CallbackSet(enca_ctrl_t * const          p_api_ctrl,
                             void (                     * p_callback)(enca_callback_args_t * p_args),
                             void * const                 p_context,
                             enca_callback_args_t * const p_callback_memory);
fsp_err_t R_ENCA_InputEdgeCaptureSelect(enca_ctrl_t * const         p_ctrl,
                                        enca_edge_detection_t const input_edge_select,
                                        uint8_t const               match_register);
fsp_err_t R_ENCA_Clear(enca_ctrl_t * const p_ctrl, uint8_t const clear_flag);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end addtogroup ENCA)
 **********************************************************************************************************************/

#endif                                 /* R_ENCA_H */
