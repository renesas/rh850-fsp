/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_MOTOR_INTERFACES
 * @defgroup STEPPER_MOTOR_ANGLE_API Stepper Motor angle Interface
 * @brief Interface for Stepper motor angle and speed calculation functions.
 *
 * @section STEPPER_MOTOR_ANGLE_API_Summary Summary
 * The Stepper Motor angle interface calculates the rotor angle and rotational speed from other data.
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef RM_STEPPER_MOTOR_ANGLE_API_H
#define RM_STEPPER_MOTOR_ANGLE_API_H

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

/** Stepper Motor angle offset adjustment state */
typedef enum e_stepper_motor_angle_angle_adj_state
{
    STEPPER_MOTOR_ANGLE_ANGLE_ADJ_90DEG = 0U, ///< Angle offset calibration in 90 degree state
    STEPPER_MOTOR_ANGLE_ANGLE_ADJ_0DEG  = 1U, ///< Angle offset calibration in 0 degree state
    STEPPER_MOTOR_ANGLE_ANGLE_ADJ_FIN   = 2U  ///< Angle offset calibration is done
} stepper_motor_angle_angle_adj_state_t;

/** Stepper Motor Angle Control block.  Allocate an instance specific control block to pass into the API calls. */
typedef void stepper_motor_angle_ctrl_t;

/** Configuration parameters. */
typedef struct st_stepper_motor_angle_cfg
{
    void       * p_context;            ///< User defined callback context
    void const * p_extend;             ///< Pointer to extension configuration
} stepper_motor_angle_cfg_t;

/** Interface structure **/
/** Stepper Motor angle adjustment info */
typedef struct st_stepper_motor_angle_info
{
    uint8_t u1_adjust_status;          ///< Angle adjustment status
    uint8_t u1_adjust_mode;            ///< Angle adjustment mode
} stepper_motor_angle_info_t;

/** Functions implemented as application interface will follow these APIs. */
typedef struct st_stepper_motor_angle_api
{
    /** Initialize the Stepper Motor Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(stepper_motor_angle_ctrl_t * const p_ctrl, stepper_motor_angle_cfg_t const * const p_cfg);

    /** Close (Finish) the Stepper Motor Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(stepper_motor_angle_ctrl_t * const p_ctrl);

    /** Reset the Stepper Motor Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* reset)(stepper_motor_angle_ctrl_t * const p_ctrl);

    /** Calculate internal parameters of angle process.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* internalCalculate)(stepper_motor_angle_ctrl_t * const p_ctrl);

    /** Get rotor angle and rotational speed from the Motor_Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_angle      Memory address to get rotor angle data
     * @param[out] p_speed      Memory address to get rotational speed data
     * @param[out] p_phase_err  Memory address to get phase(angle) error data
     */
    fsp_err_t (* angleSpeedGet)(stepper_motor_angle_ctrl_t * const p_ctrl, float * const p_angle, float * const p_speed,
                                float * const p_phase_err);

    /** Cyclic Process.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* cyclicProcess)(stepper_motor_angle_ctrl_t * const p_ctrl);

    /** Get Sensor Calculate Information.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[out] p_info       Memory address to get angle internal information
     */
    fsp_err_t (* infoGet)(stepper_motor_angle_ctrl_t * const p_ctrl, stepper_motor_angle_info_t * const p_info);

    /** Update Parameters for the calculation in the Stepper Motor Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  p_cfg        Pointer to configuration structure include update parameters.
     */
    fsp_err_t (* parameterUpdate)(stepper_motor_angle_ctrl_t * const p_ctrl, stepper_motor_angle_cfg_t const * p_cfg);

    /** Reset Parameters of PLL Filter in the Stepper Motor Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* resetFilter)(stepper_motor_angle_ctrl_t * const p_ctrl);

    /** Set Angle Offset and Angle Offset Calibration State in the Stepper Motor Angle.
     *
     * @param[in]  p_ctrl       Pointer to control structure.
     * @param[in]  angle_offset Mechanical angle offset value.
     * @param[in]  state        Angle offset calibration state.
     */
    fsp_err_t (* angleOffsetStateSet)(stepper_motor_angle_ctrl_t * const p_ctrl, float angle_offset, uint8_t state);
} stepper_motor_angle_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_stepper_motor_angle_instance
{
    stepper_motor_angle_ctrl_t      * p_ctrl; ///< Pointer to the control structure for this instance
    stepper_motor_angle_cfg_t const * p_cfg;  ///< Pointer to the configuration structure for this instance
    stepper_motor_angle_api_t const * p_api;  ///< Pointer to the API structure for this instance
} stepper_motor_angle_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_ANGLE_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_STEPPER_MOTOR_ANGLE_API_H */
