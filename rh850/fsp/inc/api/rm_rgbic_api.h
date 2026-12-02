/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @defgroup RGBIC_API Led Controller Interface
 * @ingroup RENESAS_RGBIC_INTERFACES
 * @brief Interface for RGBIC functions.
 *
 * @section RGBIC_API_Summary Summary
 * The RGBIC interface controls the brightness and LEDs in the system.
 * @{
 **********************************************************************************************************************/
#ifndef RM_RGBIC_API_H
#define RM_RGBIC_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"
#include "r_i2c_master_api.h"
#include "r_timer_api.h"
#include "r_ioport_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** RGBIC On/Off block */
typedef enum e_rgbic_mode_status
{
    RGBIC_SET_TO_ZERO = 0U,            ///< Not use function
    RGBIC_SET_TO_ONE  = 1U             ///< Use function
} rgbic_mode_status_t;

/** Function Enable block */
#ifndef RGBIC_OVERRIDE_FUNCTION_ENABLE
typedef enum e_rgbic_function_enable
{
    RGBIC_FUNCTION_SLEEP             = (1U << 0U), ///< Sleep function
    RGBIC_FUNCTION_AUTO_VOLTAGE_MODE = (1U << 2U), ///< Auto voltage function
    RGBIC_FUNCTION_ADC               = (1U << 4U), ///< ADC function
    RGBIC_FUNCTION_PFM               = (1U << 5U)  ///< PFM function
} rgbic_function_enable_t;
#endif

/** Led Index block */
#ifndef RGBIC_OVERRIDE_LED_INDEX
typedef enum e_rgbic_led_index
{
    RGBIC_LED1      = (0U),            ///< Led 1
    RGBIC_LED2      = (1U),            ///< Led 2
    RGBIC_LED3      = (2U),            ///< Led 3
    RGBIC_LED4      = (3U),            ///< Led 4
    RGBIC_LED5      = (4U),            ///< Led 5
    RGBIC_LED_RESET = (5U)             ///< Reset
} rgbic_led_index_t;
#endif

/** RGBIC control block.  Allocate an instance specific control block to pass into the RGBIC API calls.*/
typedef void rgbic_ctrl_t;

/** RGBIC Configuration block */
typedef struct st_rgbic_cfg
{
    i2c_master_instance_t const * i2c_master_instance_control; ///< Transfer I2C instance.
    timer_instance_t const      * p_timer;                     ///< Timer instance.
    ioport_instance_t const     * ioport_instance_control;     ///< GPIO Port instance.

    /* Implementation-specific configuration */
    void const * p_extend;                                     ///< Any configuration data needed by the hardware
} rgbic_cfg_t;

/** Functions implemented at the HAL layer will follow these APIs. */
typedef struct st_rgbic_api
{
    /** Initialize the RGBIC module.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     * @param[in]       p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* open)(rgbic_ctrl_t * const p_ctrl, rgbic_cfg_t const * const p_cfg);

    /** Initialize the LEDx set up for the RGBIC module.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     * @param[in]       p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* ledCfg)(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, bsp_io_port_pin_t pin);

    /** Close the RGBIC module.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     * @param[in]       p_cfg        Pointer to configuration structure.
     */
    fsp_err_t (* close)(rgbic_ctrl_t * const p_ctrl);

    /**  Performs a write to the I2C device.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* write)(rgbic_ctrl_t * const p_ctrl, uint8_t * const p_src, uint32_t const bytes);

    /**  Performs a read to the I2C device.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* read)(rgbic_ctrl_t * const p_ctrl, uint8_t * const p_address, uint8_t * const p_dest);

    /**  Performs a set value for optical reference.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* setLEDxOpticalReference)(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index,
                                          uint16_t opt_ref_value);

    /**  Performs a get value for optical reference.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* getLEDxOpticalReference)(rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index);

    /**  Performs a setting for function enable.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* setOnOffFunction)(rgbic_ctrl_t * const p_ctrl, rgbic_function_enable_t function,
                                   rgbic_mode_status_t status);

    /**  Performs a reading for function enable.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* getOnOffFunction)(rgbic_ctrl_t * const p_ctrl, uint8_t * p_value);

    /**  Performs a set value for voltage target.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* setLEDxOutputVoltage)(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index, uint16_t dac_value);

    /**  Performs a reading value for voltage target.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* getLEDxOutputVoltage)(rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index);

    /**  Performs a set value for current target.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* setLEDxCurrent)(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led_index, uint16_t dac_value);

    /**  Performs a reading value for current target.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* getLEDxCurrent)(rgbic_ctrl_t * const p_ctrl, uint16_t * p_value, rgbic_led_index_t led_index);

    /**  Performs a set specific target color for specific LEDx.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* setColor)(rgbic_ctrl_t * const p_ctrl, rgbic_led_index_t led, uint16_t duty);

    /**  Performs a set headroom value.
     *
     * @param[in, out]  p_ctrl       Pointer to control structure.
     */
    fsp_err_t (* setDynamicHeadroom)(rgbic_ctrl_t * const p_ctrl, uint8_t step_value);
} rgbic_api_t;

/** RGBIC Instance Block */
typedef struct st_rgbic_instance_t
{
    rgbic_ctrl_t      * p_ctrl;        ///< Pointer to the control structure for this instance
    rgbic_cfg_t const * p_cfg;         ///< Pointer to the configuration structure for this instance
    rgbic_api_t const * p_api;         ///< Pointer to the API structure for this instance
} rgbic_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

/*******************************************************************************************************************//**
 * @} (end defgroup RGBIC_API)
 **********************************************************************************************************************/

#endif                                 /* RM_RGBIC_API_H */
