/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RDC_API_H
#define R_RDC_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_ANALOG_INTERFACES
 * @defgroup RDC_API RDC Interface
 * @brief Interface for R/D Converters.
 *
 * @section RDC_API_SUMMARY Summary
 * The R/D (resolver-to-digital) converter 3AL converts the analog value (angle information) indicating the rotor angle
 * of the resolver into a 16-bit (at maximum) digital value. In addition to the function of converting the analog angle
 * signal from the resolver into a digital angle signal, the RDC3AL provides excitation signal output function, sine and
 * cosine correction function, error detection function, self-diagnosis function and other functions
 *
 *
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events that can trigger a callback function */
typedef enum e_rdc_event
{
    RDC_EVENT_PHI_COMPARISON_0 = 0U,   ///< Phi comparison interrupt output 0
    RDC_EVENT_PHI_COMPARISON_1 = 1U,   ///< Phi comparison interrupt output 1
    RDC_EVENT_PHI_COMPARISON_2 = 2U,   ///< Phi comparison interrupt output 2
    RDC_EVENT_FAULT_DETECTION  = 3U,   ///< Fault detection interrupt
    RDC_EVENT_Z_SIGNAL         = 4U,   ///< Z signal interrupt
    RDC_EVENT_ZERO_CROSSING    = 5U,   ///< Excitation zero-crossing interrupt
    RDC_EVENT_EXCITATION_TIMER = 6U,   ///< Excitation timer interrupt
    RDC_EVENT_BIST_COMPLETE    = 7U,   ///< BIST complete interrupt signal
    RDC_EVENT_MAX              = 8U    ///< Number of RDC interrupt events
} rdc_event_t;

/** Short-period BIST */
typedef enum e_rdc_short_bist_event
{
    RDC_SHORT_BIST_EVENT_DISABLED         = 0U,  ///< Disabled
    RDC_SHORT_BIST_EVENT_ERR_SS_LOW       = 2U,  ///< Error detection BIST:  Square-sum low side
    RDC_SHORT_BIST_EVENT_ERR_SS_HIGH      = 3U,  ///< Error detection BIST:  Square-sum high side
    RDC_SHORT_BIST_EVENT_ADBIST           = 4U,  ///< ADBIST
    RDC_SHORT_BIST_EVENT_ERR_SIG          = 9U,  ///< Error detection BIST:  Resolver signal
    RDC_SHORT_BIST_EVENT_ERR_SIG_DISC_COS = 10U, ///< Error detection BIST:  Cos Resolver signal disc
    RDC_SHORT_BIST_EVENT_ERR_SIG_DISC_SIN = 11U, ///< Error detection BIST:  Sin Resolver signal disc
    RDC_SHORT_BIST_EVENT_ERR_POWER_SHORT  = 13U, ///< Error detection BIST:  Power short
    RDC_SHORT_BIST_EVENT_ERR_GROUND_SHORT = 14U, ///< Error detection BIST:  Ground short
} rdc_short_bist_event_t;

/* Long-period BIST */
typedef enum e_rdc_long_bist_event
{
    RDC_LONG_BIST_EVENT_DISABLED       = 0U,  ///< Disabled
    RDC_LONG_BIST_EVENT_ANGLE_CONV_0   = 5U,  ///< Angle conversion BIST: Target angle 0
    RDC_LONG_BIST_EVENT_ANGLE_CONV_45  = 6U,  ///< Angle conversion BIST: Target angle 45
    RDC_LONG_BIST_EVENT_ANGLE_CONV_270 = 7U,  ///< Angle conversion BIST: Target angle 270
    RDC_LONG_BIST_EVENT_ERR_CONV       = 12U, ///< Error detection BIST:  Conversion
} rdc_long_bist_event_t;

/** RDC information */
typedef struct st_rdc_info
{
    uint32_t sum_square_exc;              ///< Sum-of-Squares Excitation Amplitude
    uint16_t phi_angle;                   ///< Current angle
    uint16_t phi_angle_conversion_loop_1; ///< Angle from conversion Loop 1
    int32_t  angular_velocity;            ///< Angular velocity
    uint8_t  bist_running_flag;           ///< BIST running flag
    uint8_t  bist_result_code;            ///< BIST result code
    uint16_t sin_peak;                    ///< SINMNT peak
    uint16_t cos_peak;                    ///< COSMNT peak
    uint16_t test_bus_external_output;    ///< Test bus External Output
} rdc_info_t;

/* Register and Bit for Error Status */
typedef union u_rdc_register_status
{
    uint32_t reg;                       /* Error Output register */
    struct
    {
        uint32_t s4_ground_short   : 1; ///< Bit 0
        uint32_t s3_ground_short   : 1; ///< Bit 1
        uint32_t s2_ground_short   : 1; ///< Bit 2
        uint32_t s1_ground_short   : 1; ///< Bit 3
        uint32_t com_ground_short  : 1; ///< Bit 4
        uint32_t rso_ground_short  : 1; ///< Bit 5
        uint32_t                   : 2; ///< Bit Reserved
        uint32_t s4_power_short    : 1; ///< Bit 8
        uint32_t s3_power_short    : 1; ///< Bit 9
        uint32_t s2_power_short    : 1; ///< Bit 10
        uint32_t s1_power_short    : 1; ///< Bit 11
        uint32_t com_power_short   : 1; ///< Bit 12
        uint32_t rso_power_short   : 1; ///< Bit 13
        uint32_t                   : 2; ///< Bit Reserved
        uint32_t error_conversion  : 1; ///< Bit 16
        uint32_t error_two_path    : 1; ///< Bit 17
        uint32_t error_square_sum  : 1; ///< Bit 18
        uint32_t                   : 1; ///< Bit Reserved
        uint32_t sine_disconnect   : 1; ///< Bit 20
        uint32_t cosine_disconnect : 1; ///< Bit 21
        uint32_t error_signal      : 1; ///< Bit 22
        uint32_t                   : 1; ///< Bit Reserved
        uint32_t error_hold        : 1; ///< Bit 24
        uint32_t                   : 3; ///< Bit Reserved
        uint32_t error_flag        : 1; ///< Bit 28
        uint32_t                   : 2; ///< Bit Reserved
        uint32_t vgflg             : 1; ///< Bit 31
    } bit;                              /* Error Output bit */
} rdc_register_status_t;

/* Error status */
typedef struct st_rdc_error_status
{
    rdc_register_status_t err;         /* Error */
    rdc_register_status_t err_hold;    /* Error Hold */
} rdc_error_status_t;

/** RDC Velocity and Angle */
typedef struct st_rdc_result_data
{
    float    velocity;                 ///< R/D angular velocity
    uint16_t angle_conversion;         ///< R/D angle conversion
    float    angle_degree;             ///< R/D angle (degree)
} rdc_result_data_t;

/** Callback function parameter data */
typedef struct st_rdc_callback_args
{
    /** Placeholder for user data.  Set in @ref rdc_api_t::open function in @ref rdc_cfg_t. */
    void const * p_context;            ///< Context provided to user during callback
    rdc_event_t  event;                ///< The event can be used to identify what caused the callback.
} rdc_callback_args_t;

/** R/D conversion resolutions */
typedef enum e_rdc_conversion_resolutions
{
    RDC_CONVERSION_RESOLUTION_10_BIT = 10U, ///< RDC resolution 10 bit
    RDC_CONVERSION_RESOLUTION_11_BIT = 11U, ///< RDC resolution 11 bit
    RDC_CONVERSION_RESOLUTION_12_BIT = 12U, ///< RDC resolution 12 bit
    RDC_CONVERSION_RESOLUTION_13_BIT = 13U, ///< RDC resolution 13 bit
    RDC_CONVERSION_RESOLUTION_14_BIT = 14U, ///< RDC resolution 14 bit
    RDC_CONVERSION_RESOLUTION_16_BIT = 16U, ///< RDC resolution 16 bit
} rdc_conversion_resolutions_t;

/** RDC interrupt configuration */
typedef struct st_rdc_interrupt_cfg
{
    uint8_t   ipl;                     ///< Interrupt priority
    IRQn_Type irq;                     ///< Interrupt vector number
} rdc_interrupt_cfg_t;

/** User configuration structure, used in open function */
typedef struct st_rdc_cfg
{
    uint8_t unit;                            ///< RDC unit to be used
    rdc_conversion_resolutions_t resolution; ///< Resolution to be used

    /** RDC interrupt configuration. */
    rdc_interrupt_cfg_t * p_interrupt_cfg;

    /** Callback invoked when an RDC interrupt occurs. Set to NULL for no CPU interrupt. */
    void (* p_callback)(rdc_callback_args_t * p_args);

    /** User-defined context passed to the callback in @ref rdc_callback_args_t. */
    void const * p_context;

    /** Hardware-specific configuration. */
    void const * p_extend;
} rdc_cfg_t;

/** RDC control block. Allocate using driver instance control structure from driver instance header file. */
typedef void rdc_ctrl_t;

/** RDC functions implemented at the HAL layer will follow this API. */
typedef struct st_rdc_api
{
    /** RDC Initialize Configuration
     *
     * @pre Configure RDC function.
     * @param[in]  p_ctrl  Pointer to control handle structure
     * @param[in]  p_cfg   Pointer to configuration structure
     */
    fsp_err_t (* open)(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg);

    /** RDC Enable Hardware Operation
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     * @param[in]  p_cfg    Pointer to configuration structure
     */
    fsp_err_t (* start)(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg);

    /** RDC Position Speed Calculation
     *
     * @param[in]  p_ctrl                   Pointer to control handle structure
     * @param[in]  p_cfg                    Pointer to configuration structure
     * @param[in]  p_conversion_data        Pointer to variable to load converted value
     */
    fsp_err_t (* posSpdCalc)(rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg,
                             rdc_result_data_t * const p_conversion_data);

    /** RDC Error Status Get
     *
     * @param[in]  p_ctrl                   Pointer to control handle structure
     * @param[in]  p_error_status           Pointer to RDC error status
     */
    fsp_err_t (* errorGet)(rdc_ctrl_t * const p_ctrl, rdc_error_status_t * const p_error_status);

    /** RDC Information Get
     *
     * @param[in]  p_ctrl                   Pointer to control handle structure
     * @param[in]  p_info                   Pointer to RDC information
     */
    fsp_err_t (* infoGet)(rdc_ctrl_t * const p_ctrl, rdc_info_t * const p_info);

    /** RDC Self Diagnosis
     *
     * @param[in]  p_ctrl                   Pointer to control handle structure
     * @param[in]  bist_event               RDC Self Diagnosis Short-period Event
     */
    fsp_err_t (* selfDiagnosis)(rdc_ctrl_t * const p_ctrl, rdc_short_bist_event_t bist_event);

    /** Start calibrating Sine/Cosine Gain and Common Offset
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* sinCosCalibration)(rdc_ctrl_t * const p_ctrl);

    /** RDC Capture Counnt Read
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* captureCountRead)(rdc_ctrl_t * const p_ctrl);

    /** RDC Parameter Get
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* parameterGet)(rdc_ctrl_t * const p_ctrl);

    /** RDC Parameter Update
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* parameterUpdate)(rdc_ctrl_t * const p_ctrl);

    /** RDC Compensation Parameter Update
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* compensationParameterUpdate)(rdc_ctrl_t * const p_ctrl);

    /** Stop RDC
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* stop)(rdc_ctrl_t * const p_ctrl);

    /** Close RDC
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* close)(rdc_ctrl_t * const p_ctrl);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Control block set in @ref rdc_api_t::open call.
     * @param[in]   p_callback               Callback function to register
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(rdc_ctrl_t * const p_ctrl, void (* p_callback)(rdc_callback_args_t * p_args),
                              void const * const p_context, rdc_callback_args_t * const p_callback_memory);

    /** Reset RDC
     *
     * @param[in]  p_ctrl   Pointer to control handle structure
     */
    fsp_err_t (* reset)(rdc_ctrl_t * const p_ctrl);
} rdc_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_rdc_instance
{
    rdc_ctrl_t      * p_ctrl;          ///< Pointer to the control structure for this instance
    rdc_cfg_t const * p_cfg;           ///< Pointer to the configuration structure for this instance
    rdc_api_t const * p_api;           ///< Pointer to the API structure for this instance
} rdc_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup RDC_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_RDC_API_H */
