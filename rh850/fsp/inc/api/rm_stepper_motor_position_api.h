/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup STEPPER_MOTOR_POSITION_API Stepper Motor position Interface
 * @brief Interface for Stepper motor position functions.
 *
 * @section STEPPER_MOTOR_POSITION_API_Summary Summary
 * The Stepper Motor position interface for getting the speed references.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_POSITION_API_H
#define RM_STEPPER_MOTOR_POSITION_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define STEPPER_MOTOR_POSITION_API_VERSION_MAJOR    (1U)
#define STEPPER_MOTOR_POSITION_API_VERSION_MINOR    (0U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Position Control Mode */
typedef enum  e_stepper_motor_position_ctrl_mode
{
    STEPPER_MOTOR_POSITION_CTRL_MODE_CONSTANT = 0, ///< Constant position control mode
    STEPPER_MOTOR_POSITION_CTRL_MODE_TRAPEZOID,    ///< Trapezoidal position control mode
    STEPPER_MOTOR_POSITION_CTRL_MODE_STEP,         ///< Step position control mode
} stepper_motor_position_ctrl_mode_t;

/** Position information */
typedef struct st_stepper_motor_position_info
{
    uint8_t u1_state_position_profile; ///< Position control profile state
    int16_t s2_position_degree;        ///< Position data [degree]
} stepper_motor_position_info_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls.
 */
typedef void stepper_motor_position_ctrl_t;

/** Configuration parameters. */
typedef struct st_stepper_motor_position_cfg
{
    void       * p_context;            ///< Placeholder for user data.
    void const * p_extend;
} stepper_motor_position_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_stepper_motor_position_api
{
    /** Initialize the Stepper Motor Position Module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(stepper_motor_position_ctrl_t * const p_ctrl, stepper_motor_position_cfg_t const * const p_cfg);

    /** Close (Finish) the Stepper Motor Position Module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(stepper_motor_position_ctrl_t * const p_ctrl);

    /** Reset(Stop) the Stepper Motor Position Module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(stepper_motor_position_ctrl_t * const p_ctrl);

    /** Get Position data.
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[out] p_position       Pointer to get position data
     */
    fsp_err_t (* positionGet)(stepper_motor_position_ctrl_t * const p_ctrl, int16_t * const p_position);

    /** Set Position data from Stepper Motor Angle module.
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  position_rad     Position data [radian]
     */
    fsp_err_t (* positionSet)(stepper_motor_position_ctrl_t * const p_ctrl, float const position_rad);

    /** Set (Input) Position reference into the Stepper Motor Position Module.
     *
     * @param[in]  p_ctrl                 Pointer to control structure.
     * @param[in]  position_reference_deg  Position reference [degree]
     */
    fsp_err_t (* positionReferenceSet)(stepper_motor_position_ctrl_t * const p_ctrl,
                                       int16_t const                         position_reference_deg);

    /** Set (Input) Position Control Mode.
     *
     * @param[in]  p_ctrl   Pointer to control structure.
     * @param[in]  mode     Position Control Mode
     */
    fsp_err_t (* controlModeSet)(stepper_motor_position_ctrl_t * const    p_ctrl,
                                 stepper_motor_position_ctrl_mode_t const mode);

    /** Calculate internal position reference
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* positionControl)(stepper_motor_position_ctrl_t * const p_ctrl);

    /** Calculate iq reference
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  ref_speed_rad    Speed Reference [rad/sec]
     * @param[in]  speed_rad        Current Speed [rad/sec]
     * @param[out] p_iq_ref         Pointer to get iq reference
     */
    fsp_err_t (* ipdSpeedPControl)(stepper_motor_position_ctrl_t * const p_ctrl, float const ref_speed_rad,
                                   float const speed_rad, float * const p_iq_ref);

    /** Get Speed Reference by P Control
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[out] p_speed_ref      Pointer to get speed reference
     */
    fsp_err_t (* speedReferencePControlGet)(stepper_motor_position_ctrl_t * const p_ctrl, float * const p_speed_ref);

    /** Get Speed Reference by IPD Control
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[in]  max_speed_rad    Maximum speed
     * @param[out] p_speed_ref      Pointer to get speed reference
     */
    fsp_err_t (* speedReferenceIpdControlGet)(stepper_motor_position_ctrl_t * const p_ctrl, float const max_speed_rad,
                                              float * const p_speed_ref);

    /** Get Speed Reference by Speed Feedforward
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[out] p_speed_ref      Pointer to get speed reference
     */
    fsp_err_t (* speedReferenceFeedforwardGet)(stepper_motor_position_ctrl_t * const p_ctrl, float * const p_speed_ref);

    /** Get Position information.
     *
     * @param[in]  p_ctrl           Pointer to control structure.
     * @param[out] p_info           Pointer to get information
     */
    fsp_err_t (* infoGet)(stepper_motor_position_ctrl_t * const p_ctrl, stepper_motor_position_info_t * const p_info);

    /** Update Parameters for the calculation in the Stepper Motor Position Module.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters.
     */
    fsp_err_t (* parameterUpdate)(stepper_motor_position_ctrl_t * const      p_ctrl,
                                  stepper_motor_position_cfg_t const * const p_cfg);
} stepper_motor_position_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_stepper_motor_position_instance
{
    stepper_motor_position_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    stepper_motor_position_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    stepper_motor_position_api_t const * p_api;  ///< Pointer to the API structure for this instance
} stepper_motor_position_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_POSITION_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_POSITION_API_H */
