/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_POSITION_SENSOR_INTERFACES
 * @defgroup POSITION_SENSOR_API Position Sensor Interface
 * @brief Interface for POSITION_SENSOR functions.
 *
 *
 * @section POSITION_SENSOR_API_Summary Summary
 * The POSITION_SENSOR interface for control and position data acquisition.
 * @{
 **********************************************************************************************************************/
#ifndef RM_POSITION_SENSOR_API_H
#define RM_POSITION_SENSOR_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_i2c_master_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
#ifndef BSP_OVERRIDE_POSITION_SENSOR_OUTPUT_CFG_T

/** Enumeration for setting output configuration of position sensor. */
typedef enum e_position_sensor_output_cfg
{
    POSITION_SENSOR_OUTPUT_CFG_AOUT = 0, ///< Analog out
    POSITION_SENSOR_OUTPUT_CFG_PWM  = 1, ///< PWM output
    POSITION_SENSOR_OUTPUT_CFG_SENT = 2, ///< SENT
    POSITION_SENSOR_OUTPUT_CFG_I2C  = 3  ///< I2C
} position_sensor_output_cfg_t;
#endif

/** SENSOR_CONTROL configuration block */
typedef struct e_position_sensor_cfg
{
    /* Transfer API support */
    i2c_master_instance_t const * p_transfer; ///< Transfer instance for transmission.

    /* Implementation specific configuration */
    void const * p_extend;                    ///< Any configuration data needed by the hardware

    /* Common configuration for sensor */
    position_sensor_output_cfg_t position_sensor_output_cfg;
} position_sensor_cfg_t;

/** POSITION_SENSOR control block. Allocate an instance specific control block to pass into the POSITION_SENSOR API calls.*/
typedef void position_sensor_ctrl_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_position_sensor_api
{
    /** Initialize the POSITION_SENSOR module.
     *
     * @param[in, out]  p_api_ctrl       Pointer to control structure.
     * @param[in]       p_cfg            Pointer to configuration structure.
     */
    fsp_err_t (* open)(position_sensor_ctrl_t * const p_api_ctrl, position_sensor_cfg_t const * const p_cfg);

    /** Close the POSITION_SENSOR module.
     *
     * @param[in, out]  p_api_ctrl       Pointer to control structure.
     */
    fsp_err_t (* close)(position_sensor_ctrl_t * const p_api_ctrl);

    /**  Performs a write to the I2C device.
     *
     * @param[in, out]  p_api_ctrl       Pointer to control structure.
     * @param[in]       p_src            Pointer to source.
     * @param[in]       bytes            Number of bytes.
     * @param[in]       restart          If true, issue a repeated-start after the transfer is completed.
     */
    fsp_err_t (* write)(position_sensor_ctrl_t * const p_api_ctrl, const uint8_t * const p_src, uint32_t const bytes,
                        bool const restart);

    /**  Performs a read to the I2C device.
     *
     * @param[in, out]  p_api_ctrl       Pointer to control structure.
     * @param[out]      p_reg            Pointer to the location to store register.
     * @param[in]       p_src            Pointer to source.
     */
    fsp_err_t (* read)(position_sensor_ctrl_t * const p_api_ctrl, uint8_t * const p_reg, const uint8_t * const p_src);

    /** Setting NVM Configuration
     *
     * @param[in, out]  p_api_ctrl       Pointer to control structure.
     */
    fsp_err_t (* nvmCfgSet)(position_sensor_ctrl_t * const p_api_ctrl);

    /** Read Position Sensor
     *
     * @param[in, out]  p_api_ctrl       Pointer to control structure.
     * @param[in, out]  p_angle          Pointer to angle data.
     * @param[in, out]  p_angle_gain     Pointer to angle gain data.
     */
    fsp_err_t (* positionRead)(position_sensor_ctrl_t * const p_api_ctrl, uint16_t * p_angle, uint16_t * p_angle_gain);

    /** Setting Zero Position
     *
     * @param[in, out]  p_api_ctrl        Pointer to control structure.
     */
    fsp_err_t (* zeroPositionSet)(position_sensor_ctrl_t * const p_api_ctrl);

    /** Setting Linearization
     *
     * @param[in, out]  p_ctrl            Pointer to control structure.
     * @param[in, out]  p_sensor_x        Pointer to linearization sensor data x.
     * @param[in, out]  p_sensor_y        Pointer to linearization sensor data y.
     */
    fsp_err_t (* linearizationSet)(position_sensor_ctrl_t * const p_api_ctrl, uint16_t * p_sensor_x,
                                   uint16_t * p_sensor_y);
} position_sensor_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_position_sensor_instance
{
    position_sensor_cfg_t const  * p_cfg;  ///< Pointer to the configuration structure
    position_sensor_ctrl_t const * p_ctrl; ///< Pointer to the control structure for this instance
    position_sensor_api_t const  * p_api;  ///< Pointer to the API structure for this instance
} position_sensor_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup POSITION_SENSOR_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_POSITION_SENSOR_API_H */
