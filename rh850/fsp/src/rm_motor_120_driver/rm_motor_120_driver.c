/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include <stdint.h>
#include "rm_motor_120_driver.h"                                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_120_DRIVER_OPEN                      (0x4D543144U) /* "MT1D" in ASCII */
#define MOTOR_120_DRIVER_CLOSE                     (0U)

#define MOTOR_120_DRIVER_DEV_HALF                  (0.5F)        /* 1/2 */

#define MOTOR_120_DRIVER_KHZ_TRANS                 (1000U)       /* x1000 */

#define MOTOR_120_DRIVER_IO_PORT_MASK              ((uint32_t) BSP_IO_PORT_GROUP_MASK | \
                                                    (uint32_t) BSP_IO_PORT_TYPE_MASK |  \
                                                    (uint32_t) BSP_IO_PORT_PWE_MASK)

#define MOTOR_120_DRIVER_GENERAL_IO_PORT_L         ((uint32_t) IOPORT_CFG_PORT_DIRECTION_OUTPUT | \
                                                    (uint32_t) IOPORT_CFG_PORT_OUTPUT_LOW)
#define MOTOR_120_DRIVER_GENERAL_IO_PORT_H         ((uint32_t) IOPORT_CFG_PORT_DIRECTION_OUTPUT | \
                                                    (uint32_t) IOPORT_CFG_PORT_OUTPUT_HIGH)

#define MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE    ((uint32_t) IOPORT_CFG_PORT_DIRECTION_INPUT)

#define MOTOR_120_DRIVER_OUTPUT_PATTERN_NUM        (6U)

#ifndef MOTOR_120_DRIVER_ERROR_RETURN

 #define    MOTOR_120_DRIVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/* Excution time of API scanStatusGet */
#define MOTOR_120_DRIVER_ADC_SCAN_CYCLE           (130U)

/* Number CPU cycles of if condition, calculation and ADC scanStatusGet */
#define MOTOR_120_DRIVER_TIMEOUT_COUNTER_CYCLE    (6U + MOTOR_120_DRIVER_ADC_SCAN_CYCLE)

/* ADC scan timeout after 5 PWM periods */
#define MOTOR_120_DRIVER_ADC_TIMEOUT_PERIODS      (5U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Migrate ADCK and ADCJ to be generic ADC that Motor 120 Driver uses */
#if (1U == BSP_FEATURE_ADCJ_HWIP_SUPPORT)
typedef adcj_sg_status_t motor_120_driver_adc_sg_status_t;
typedef adcj_sg_cfg_t    motor_120_driver_adc_sg_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCJ_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3472 # Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCJ_ScanGroupStop(__VA_ARGS__)      /* PRQA S 3472 # Advisory D-4.9 */

 #define ADC_NUMBER_OF_SG            (ADCJ_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCJ_SG_TRIGGER_METHOD_SW)
#endif
#if (1U == BSP_FEATURE_ADCK_HWIP_SUPPORT)
typedef adck_sg_status_t motor_120_driver_adc_sg_status_t;
typedef adck_sg_cfg_t    motor_120_driver_adc_sg_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCK_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3472 # Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCK_ScanGroupStop(__VA_ARGS__)      /* PRQA S 3472 # Advisory D-4.9 */

 #define ADC_NUMBER_OF_SG            (ADCK_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCK_SG_TRIGGER_METHOD_SW)
#endif

/** The status of scan group in ADC */
#define ADC_SG_STATUS_ACTIVE         ((motor_120_driver_adc_sg_status_t) 1U) ///< Scan group is in active state

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void rm_motor_120_driver_cyclic(adc_callback_args_t * p_args);

static void rm_motor_120_driver_reset(motor_120_driver_instance_ctrl_t * p_ctrl); /* PRQA S 1710 EOF # Advisory D-4.5 */
static void rm_motor_120_driver_output_pwm(motor_120_driver_instance_ctrl_t * p_ctrl);
static void rm_motor_120_driver_ctrl_start(motor_120_driver_instance_ctrl_t * p_ctrl);
static void rm_motor_120_driver_ctrl_stop(motor_120_driver_instance_ctrl_t * p_ctrl);

static void rm_motor_120_driver_current_get(motor_120_driver_instance_ctrl_t * p_ctrl);

#if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT
static void     rm_motor_120_driver_pin_cfg(bsp_io_port_pin_t pin, uint32_t cfg);
static uint32_t rm_motor_120_driver_get_peripheral_cfg(bsp_io_port_pin_t pin);

#endif
void        rm_motor_120_driver_adc_trigger(timer_callback_args_t * p_args);
static bool rm_motor_120_driver_adc_sw_trigger_method_check(motor_120_driver_adc_sg_cfg_t const * p_adc_sg_cfg);

/* Modulation functions */
static void rm_motor_120_driver_mod_set_max_duty(motor_120_driver_modulation_t * p_mod, float f4_max_duty); /* PRQA S 5209 EOF # Advisory D-4.6 */
static void rm_motor_120_driver_mod_set_min_duty(motor_120_driver_modulation_t * p_mod, float f4_min_duty);

static void rm_motor_120_driver_set_uvw_duty(motor_120_driver_instance_ctrl_t * p_ctrl,
                                             float                              f_duty_u,
                                             float                              f_duty_v,
                                             float                              f_duty_w);

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
static fsp_err_t rm_motor_120_driver_taud3p_open(motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                                 motor_120_driver_cfg_t const * const p_cfg);

#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
static fsp_err_t rm_motor_120_driver_gtm_open(motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                              motor_120_driver_cfg_t const * const p_cfg);

#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
static fsp_err_t rm_motor_120_driver_tsg3_open(motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                               motor_120_driver_cfg_t const * const p_cfg);

static fsp_err_t rm_motor_120_driver_tsg3_operation_mode_update(motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                                                motor_120_driver_cfg_t const * const p_cfg,
                                                                tsg3_operation_mode_t                mode);
static uint8_t rm_motor_120_driver_tsg3_get_current_hall_pattern(motor_120_driver_instance_ctrl_t * p_instance_ctrl);

#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
#if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT

static const uint32_t motor_120_driver_io_port_peri_cfg[][2] = /* PRQA S 3218 # Advisory R-8.9 */
{
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
  #if (176 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P02_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P02_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P02_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O1 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O2 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O3 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O4 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_8,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O5 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_9,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O6 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #endif

  #if (0U == BSP_FEATURE_MOTOR_TAUD_THREE_PHASE_SUPPORT)

    /* No things */
  #else

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

   #if (516 == BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_11,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_12,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_13,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_12,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_13,
     ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #endif
  #endif

    /* TSG31O1 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O2 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O3 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O4 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O5 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O6 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #elif (0x0010U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P12_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P12_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P12_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P12_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P12_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P12_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT1 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #if (292 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P14_PIN_11,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P14_PIN_12,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P14_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P14_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P14_PIN_9,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P14_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #endif

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_9,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_8,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O10 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O11 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_9,
     ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O12 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_8,
     ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O13 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O14 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O15 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #elif (0x0100U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
  #if (0U == BSP_FEATURE_MOTOR_TAUD_THREE_PHASE_SUPPORT)
  #else

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P34_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P33_PIN_15,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P33_PIN_8,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P33_PIN_11,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P33_PIN_12,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P33_PIN_13,
     ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_15,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_11,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_14,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P34_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_8,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #if (292 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAUD2O10 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O11 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_11,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O12 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_12,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O13 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_13,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O14 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_14,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O15 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_15,
     ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #endif
  #endif

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #elif (0x1000U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P06_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P20_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P06_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P06_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT12 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P06_PIN_8,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P06_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT12 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P20_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P06_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT12 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P06_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P20_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P20_PIN_12,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P24_PIN_10,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P20_PIN_13,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P02_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P21_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P02_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P21_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

  #if (100 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P10_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P24_PIN_13,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P10_PIN_3,
     ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P17_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT9 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P10_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P10_PIN_5,
     ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P10_PIN_6,
     ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P10_PIN_7,
     ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    /* TAUD1O11 */
    /* TAUD1O12 */
    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P04_PIN_4,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    /* TAUD1O15 */
  #endif

  #if (144 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P03_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P08_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P04_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P04_PIN_0,
     ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P08_PIN_1,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P08_PIN_2,
     ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
      (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #endif

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #else
  #error "Unsupported MCU group for rm_motor_120_driver"
 #endif
};

#endif

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_120_driver_api_t g_motor_120_driver_on_motor_120_driver = /* PRQA S 1514 EOF # Advisory R-8.7 & Advisory R-8.9 */
{
    .open                 = RM_MOTOR_120_DRIVER_Open,                 /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                = RM_MOTOR_120_DRIVER_Close,
    .run                  = RM_MOTOR_120_DRIVER_Run,
    .stop                 = RM_MOTOR_120_DRIVER_Stop,
    .reset                = RM_MOTOR_120_DRIVER_Reset,
    .phaseVoltageSet      = RM_MOTOR_120_DRIVER_PhaseVoltageSet,
    .phasePatternSet      = RM_MOTOR_120_DRIVER_PhasePatternSet,
    .currentGet           = RM_MOTOR_120_DRIVER_CurrentGet,
    .currentOffsetCalc    = RM_MOTOR_120_DRIVER_CurrentOffsetCalc,
    .flagCurrentOffsetGet = RM_MOTOR_120_DRIVER_FlagCurrentOffsetGet,
    .parameterUpdate      = RM_MOTOR_120_DRIVER_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_120_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the motor 120 driver module. Implements @ref motor_120_driver_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor 120 driver successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 * @retval FSP_ERR_IN_USE           ADC Scan Group has been in used already.
 * @retval FSP_ERR_TIMEOUT          ADC Scan Group status did not become idle.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_Open (motor_120_driver_ctrl_t * const p_ctrl, motor_120_driver_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                                /* PRQA S 3432 EOF # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_120_driver_extended_cfg_t const * p_extended_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;

    fsp_err_t err = FSP_SUCCESS;
    p_instance_ctrl->p_cfg = p_cfg;

    float f_temp = ((float) p_extended_cfg->u4_pwm_timer_freq * (float) MOTOR_120_DRIVER_KHZ_TRANS /
                    (float) p_extended_cfg->u4_pwm_carrier_freq * MOTOR_120_DRIVER_DEV_HALF);
    p_instance_ctrl->u4_carrier_base = (uint32_t) f_temp;

    p_instance_ctrl->u4_deadtime_count = p_extended_cfg->u4_deadtime;
    p_instance_ctrl->st_modulation     = p_extended_cfg->mod_param;

    rm_motor_120_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_max_duty);
    rm_motor_120_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_min_duty);

    /* Initialize the PIC module */
    if (NULL != p_extended_cfg->p_pic_instance)
    {
        err = p_extended_cfg->p_pic_instance->p_api->open(p_extended_cfg->p_pic_instance->p_ctrl,
                                                          p_extended_cfg->p_pic_instance->p_cfg);
    }

    /* Open Three Phase output module */
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    if (FSP_SUCCESS == err)
    {
        err = rm_motor_120_driver_taud3p_open(p_instance_ctrl, p_cfg);
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    if (FSP_SUCCESS == err)
    {
        err = rm_motor_120_driver_tsg3_open(p_instance_ctrl, p_cfg);
    }
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    if (FSP_SUCCESS == err)
    {
        err = rm_motor_120_driver_gtm_open(p_instance_ctrl, p_cfg);
    }
#endif

    /* Start ADC module */
    if ((NULL != p_extended_cfg->p_adc_instance) && (FSP_SUCCESS == err))
    {
        adc_status_t status = {.state = ADC_STATE_SCAN_IN_PROGRESS};

        /* Get system clock */
        uint64_t system_clock = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_CPU);

        /* Convert system clock Hz to MHz */
        system_clock = system_clock / (MOTOR_120_DRIVER_KHZ_TRANS * MOTOR_120_DRIVER_KHZ_TRANS);

        /* Calculate total cycle of ADC timeout */
        f_temp = (((float) MOTOR_120_DRIVER_KHZ_TRANS / (float) p_extended_cfg->u4_pwm_carrier_freq) *
                  (float) system_clock) * (float) MOTOR_120_DRIVER_ADC_TIMEOUT_PERIODS;
        uint32_t adc_scan_timeout = (uint32_t) f_temp;

        err = p_extended_cfg->p_adc_instance->p_api->open(p_extended_cfg->p_adc_instance->p_ctrl,
                                                          p_extended_cfg->p_adc_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err = p_extended_cfg->p_adc_instance->p_api->scanCfg(p_extended_cfg->p_adc_instance->p_ctrl,
                                                                 p_extended_cfg->p_adc_instance->p_scan_group_cfg);
        }

        if (FSP_SUCCESS == err)
        {
            err = p_extended_cfg->p_adc_instance->p_api->scanGroupStart(p_extended_cfg->p_adc_instance->p_ctrl,
                                                                        p_extended_cfg->adc_group);
        }

        while (ADC_STATE_IDLE != status.state)
        {
            if (FSP_SUCCESS != err)
            {
                break;
            }

            err = p_extended_cfg->p_adc_instance->p_api->scanStatusGet(p_extended_cfg->p_adc_instance->p_ctrl, &status);

            adc_scan_timeout -= MOTOR_120_DRIVER_TIMEOUT_COUNTER_CYCLE;

            if (MOTOR_120_DRIVER_TIMEOUT_COUNTER_CYCLE > adc_scan_timeout)
            {
                /* Close all opened drivers */
                (void) RM_MOTOR_120_DRIVER_Close(p_ctrl);

                /* Return timeout error */
                return FSP_ERR_TIMEOUT;
            }
        }
    }

    if (FSP_SUCCESS == err)
    {
        rm_motor_120_driver_reset(p_instance_ctrl);

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_120_DRIVER_OPEN;
    }
    else
    {
        /* Close all modules if any module open fail */
        (void) g_motor_120_driver_on_motor_120_driver.close(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified motor 120 driver module. Implements @ref motor_120_driver_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_Close (motor_120_driver_ctrl_t * const p_ctrl)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_120_driver_cfg_t const          * p_cfg          = (motor_120_driver_cfg_t const *) p_instance_ctrl->p_cfg;
    motor_120_driver_extended_cfg_t const * p_extended_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;

    fsp_err_t err = FSP_SUCCESS;

    rm_motor_120_driver_reset(p_instance_ctrl);

    /* Close ADC module */
    if (NULL != p_extended_cfg->p_adc_instance)
    {
        err = p_extended_cfg->p_adc_instance->p_api->close(p_extended_cfg->p_adc_instance->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }

    /* Close Timer three phase module */
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    if (NULL != p_extended_cfg->p_taud_three_phase_instance)
    {
        err = p_extended_cfg->p_taud_three_phase_instance->p_api->close(
            p_extended_cfg->p_taud_three_phase_instance->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    if (NULL != p_extended_cfg->p_tsg3_three_phase_instance)
    {
        err = p_extended_cfg->p_tsg3_three_phase_instance->p_api->close(
            p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance; /* PRQA S 3678 EOF # Advisory R-8.13 */
    uint8_t gtm_submodule;

    if (NULL != p_gtm_instance)
    {
        for (gtm_submodule = (uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_GTM;
             gtm_submodule < (uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_NUMBER;
             gtm_submodule++)
        {
            if (NULL != p_gtm_instance[gtm_submodule])
            {
                err = p_gtm_instance[gtm_submodule]->p_api->close(p_gtm_instance[gtm_submodule]->p_ctrl);
                if (FSP_SUCCESS != err)
                {
                    return err;
                }
            }
        }
    }
#endif

    /* Close the PIC module */
    if (NULL != p_extended_cfg->p_pic_instance)
    {
        err = p_extended_cfg->p_pic_instance->p_api->close(p_extended_cfg->p_pic_instance->p_ctrl);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }

    p_instance_ctrl->open = MOTOR_120_DRIVER_CLOSE;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Run motor (Start motor rotation). Implements @ref motor_120_driver_api_t::run.
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_Run (motor_120_driver_ctrl_t * const p_ctrl)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_120_DRIVER_STATUS_ACTIVE;

    rm_motor_120_driver_ctrl_start(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_120_driver_api_t::stop.
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_Stop (motor_120_driver_ctrl_t * const p_ctrl)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_120_DRIVER_STATUS_INACTIVE;

    p_instance_ctrl->f_iu_ad  = 0.0F;
    p_instance_ctrl->f_iw_ad  = 0.0F;
    p_instance_ctrl->f_vdc_ad = 0.0F;
    p_instance_ctrl->f_refu   = 0.0F;
    p_instance_ctrl->f_refv   = 0.0F;
    p_instance_ctrl->f_refw   = 0.0F;
    p_instance_ctrl->f_vu_ad  = 0.0F;
    p_instance_ctrl->f_vv_ad  = 0.0F;
    p_instance_ctrl->f_vw_ad  = 0.0F;

    rm_motor_120_driver_ctrl_stop(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of motor 120 driver module. Implements @ref motor_120_driver_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_Reset (motor_120_driver_ctrl_t * const p_ctrl)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_refu = p_instance_ctrl->st_modulation.f4_neutral_duty;
    p_instance_ctrl->f_refv = p_instance_ctrl->st_modulation.f4_neutral_duty;
    p_instance_ctrl->f_refw = p_instance_ctrl->st_modulation.f4_neutral_duty;

    rm_motor_120_driver_reset(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set phase voltage data to calculate PWM duty. Implements @ref motor_120_driver_api_t::phaseVoltageSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_PhaseVoltageSet (motor_120_driver_ctrl_t * const p_ctrl,
                                               float const                     u_voltage,
                                               float const                     v_voltage,
                                               float const                     w_voltage)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_refu = u_voltage;
    p_instance_ctrl->f_refv = v_voltage;
    p_instance_ctrl->f_refw = w_voltage;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set phase voltage pattern. Implements @ref motor_120_driver_api_t::phasePatternSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input pattern is out of range.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_PhasePatternSet (motor_120_driver_ctrl_t * const        p_ctrl,
                                               motor_120_driver_phase_pattern_t const pattern) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    float f_temp;

#if !((1 == MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P) || \
    (1 == MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3) ||     \
    ((1 == MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM) &&     \
    (1 == GTM_ATOM_ADTM_INSTANCE_USED)))
    FSP_PARAMETER_NOT_USED(pattern);
#endif

#if (1 == MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3) || ((1 == MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM) && \
    (1 == GTM_ATOM_ADTM_INSTANCE_USED))

    /* Table of output pattern setting corresponding to input pattern */
    static const uint8_t motor_120_driver_output_pattern_index[MOTOR_120_DRIVER_OUTPUT_PATTERN_NUM + 1U] =
    {
        [MOTOR_120_DRIVER_PHASE_PATTERN_ERROR]        = 0U,
        [MOTOR_120_DRIVER_PHASE_PATTERN_UP_PWM_VN_ON] = 5U,
        [MOTOR_120_DRIVER_PHASE_PATTERN_UP_PWM_WN_ON] = 4U,
        [MOTOR_120_DRIVER_PHASE_PATTERN_VP_PWM_WN_ON] = 6U,
        [MOTOR_120_DRIVER_PHASE_PATTERN_VP_PWM_UN_ON] = 2U,
        [MOTOR_120_DRIVER_PHASE_PATTERN_WP_PWM_UN_ON] = 3U,
        [MOTOR_120_DRIVER_PHASE_PATTERN_WP_PWM_VN_ON] = 1U,
    };
    uint8_t output_pattern_index = (uint8_t) pattern;

    /* Minus offset of reverse pattern in e_motor_120_driver_phase_pattern */
    if (MOTOR_120_DRIVER_OUTPUT_PATTERN_NUM < output_pattern_index)
    {
        output_pattern_index = (uint8_t) pattern - MOTOR_120_DRIVER_OUTPUT_PATTERN_NUM;
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    three_phase_instance_t const * p_three_phase = p_extended_cfg->p_taud_three_phase_instance;            /* PRQA S 0317 # Advisory R-11.5 */
    if (NULL != p_three_phase)
    {
        three_phase_cfg_t const               * p_three_phase_cfg           = p_three_phase->p_cfg;
        taud_three_phase_extended_cfg_t const * p_taud_three_phase_extended = p_three_phase_cfg->p_extend; /* PRQA S 0317 # Advisory R-11.5 */

        timer_instance_t const * p_u_phase_taud  = p_taud_three_phase_extended->p_taud_slave_pwm[0];
        timer_instance_t const * p_ub_phase_taud = p_taud_three_phase_extended->p_taud_slave_pwm[1];
        timer_instance_t const * p_v_phase_taud  = p_taud_three_phase_extended->p_taud_slave_pwm[2];
        timer_instance_t const * p_vb_phase_taud = p_taud_three_phase_extended->p_taud_slave_pwm[3];
        timer_instance_t const * p_w_phase_taud  = p_taud_three_phase_extended->p_taud_slave_pwm[4];
        timer_instance_t const * p_wb_phase_taud = p_taud_three_phase_extended->p_taud_slave_pwm[5];

        three_phase_duty_cycle_t temp_duty;
        float temp_carrier_set;

        if ((NULL != p_u_phase_taud) && (NULL != p_ub_phase_taud) && (NULL != p_v_phase_taud) &&
            (NULL != p_vb_phase_taud) && (NULL != p_w_phase_taud) && (NULL != p_wb_phase_taud))
        {
            if (p_extended_cfg->motor_120_type == MOTOR_120_DRIVER_TYPE_HALL)
            {
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
            }

            /* Set pwm duty */
            f_temp =
                ((p_instance_ctrl->f_refu * (float) p_instance_ctrl->u4_carrier_base) / p_instance_ctrl->f_vdc_ad) +
                (float) p_instance_ctrl->u4_deadtime_count;
            temp_duty.duty[0] = (uint32_t) f_temp;
            temp_duty.duty[1] = temp_duty.duty[0];
            temp_duty.duty[2] = temp_duty.duty[0];

            /* Set register */
            /* PWM output arm setting */
            if (((pattern >= MOTOR_120_DRIVER_PHASE_PATTERN_UP_PWM_VN_ON) &&
                 (pattern <= MOTOR_120_DRIVER_PHASE_PATTERN_WP_PWM_VN_ON)) ||
                ((pattern >= MOTOR_120_DRIVER_PHASE_PATTERN_U_PWM_VN_ON) &&
                 (pattern <= MOTOR_120_DRIVER_PHASE_PATTERN_W_PWM_VN_ON)))
            {
                /* Convert to duty percent (%) for TAUD three-phase */
                f_temp            = ((float) temp_duty.duty[0] / (float) p_instance_ctrl->u4_carrier_base) * 100.0F;
                temp_duty.duty[0] = (uint32_t) f_temp;
                temp_duty.duty[1] = temp_duty.duty[0];
                temp_duty.duty[2] = temp_duty.duty[0];

                p_three_phase->p_api->dutyCycleSet(p_three_phase->p_ctrl, &temp_duty);
            }
            else if (((pattern >= MOTOR_120_DRIVER_PHASE_PATTERN_UP_ON_VN_PWM) &&
                      (pattern <= MOTOR_120_DRIVER_PHASE_PATTERN_WP_ON_VN_PWM)) ||
                     ((pattern >= MOTOR_120_DRIVER_PHASE_PATTERN_UP_ON_V_PWM) &&
                      (pattern <= MOTOR_120_DRIVER_PHASE_PATTERN_WP_ON_V_PWM)))
            {
                temp_carrier_set = (float) p_instance_ctrl->u4_carrier_base +
                                   (float) p_instance_ctrl->u4_deadtime_count;

                /* Convert to duty percent (%) for TAUD three-phase */
                f_temp = ((temp_carrier_set - (float) temp_duty.duty[0]) / (float) p_instance_ctrl->u4_carrier_base) *
                         100.0F;
                temp_duty.duty[0] = (uint32_t) f_temp;
                temp_duty.duty[1] = temp_duty.duty[0];
                temp_duty.duty[2] = temp_duty.duty[0];

                p_three_phase->p_api->dutyCycleSet(p_three_phase->p_ctrl, &temp_duty);
            }
            else
            {
                /* Do nothing */
            }

            /* Set pattern */
            switch (pattern)
            {
                /* Non-complementary synchronous pattern */
                case MOTOR_120_DRIVER_PHASE_PATTERN_VP_ON_WN_PWM:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_WP_PWM_VN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_WP_ON_UN_PWM:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_UP_PWM_WN_ON:
                {
                    /* Up = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_UP_ON_VN_PWM:
                {
                    /* Up = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_VP_PWM_UN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_UP_PWM_VN_ON:
                {
                    /* Up = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_VP_ON_UN_PWM:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);

                    /* Vp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_VP_PWM_WN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_WP_ON_VN_PWM:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);

                    /* Wp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_WP_PWM_UN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_UP_ON_WN_PWM:
                {
                    /* Up = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    break;
                }

                /* Complementary synchronous pattern */
                case MOTOR_120_DRIVER_PHASE_PATTERN_VP_ON_W_PWM:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);

                    /* Wn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_W_PWM_VN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);

                    /* Wn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_WP_ON_U_PWM:
                {
                    /* Up = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);

                    /* Un = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_U_PWM_WN_ON:
                {
                    /* Up = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);

                    /* Un = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_UP_ON_V_PWM:
                {
                    /* Up = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);

                    /* Vn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_V_PWM_UN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);

                    /* Vn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_U_PWM_VN_ON:
                {
                    /* Up = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);

                    /* Un = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_VP_ON_U_PWM:
                {
                    /* Up = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);

                    /* Un = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);

                    /* Vp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_V_PWM_WN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);

                    /* Vn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);

                    /* Wp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wn = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_WP_ON_V_PWM:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);

                    /* Vn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);

                    /* Wp = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Wn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_W_PWM_UN_ON:
                {
                    /* Up = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Un = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);

                    /* Wn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    break;
                }

                case MOTOR_120_DRIVER_PHASE_PATTERN_UP_ON_W_PWM:
                {
                    /* Up = "H" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_H);

                    /* Un = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vp = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Vn = "L" general I/O port */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_L);

                    /* Wp = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);

                    /* Wn = "L" I/O port for peripheral functions */
                    rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    break;
                }

                /* Default case is intentionally combined */
                case MOTOR_120_DRIVER_PHASE_PATTERN_ERROR:
                default:
                {
                    /* Do nothing */
                    break;
                }
            }

            /* Reset PWM counter */
            p_three_phase->p_api->reset(p_three_phase->p_ctrl);

            if (p_extended_cfg->motor_120_type == MOTOR_120_DRIVER_TYPE_HALL)
            {
                p_three_phase->p_api->start(p_three_phase->p_ctrl);
            }
        }
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_three_phase = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_three_phase)
    {
        /* Get TSG3 instance control to check electric direction */
        tsg3_instance_ctrl_t const * p_tsg3_ctrl =
            (tsg3_instance_ctrl_t const *) p_tsg3_three_phase->p_ctrl;
        timer_cfg_t const         * p_tsg3_cfg = (timer_cfg_t const *) p_tsg3_ctrl->p_cfg;
        tsg3_extended_cfg_t const * p_tsg3_ext =
            (tsg3_extended_cfg_t const *) p_tsg3_cfg->p_extend;
        tsg3_software_output_pattern_t tsg3_pattern = TSG3_SOFTWARE_OUTPUT_PATTERN_000;
        uint8_t electric_current_direction          = (uint8_t) p_tsg3_ext->output_electric_current_direction;
        uint8_t pattern_order = (uint8_t) p_tsg3_ext->pattern_output_order;

        /* Check if input pattern is outout range after minus offset of reverse pattern */
        if (MOTOR_120_DRIVER_OUTPUT_PATTERN_NUM < output_pattern_index)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        /* Check mode 120-DC */
        if (TSG3_OPERATION_MODE_120_DC != p_tsg3_ext->operation_mode)
        {
            (void) rm_motor_120_driver_tsg3_operation_mode_update(p_instance_ctrl,
                                                                  p_instance_ctrl->p_cfg,
                                                                  TSG3_OPERATION_MODE_120_DC);
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
            if ((0U != p_instance_ctrl->u4_up_peripheral_cfg) && (0U != p_extended_cfg->port_up))
            {
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);
                rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
            }
 #endif
        }

        /* Set PWM duty cycle via TSG3 compare match registers */
        if (p_instance_ctrl->f_vdc_ad > 0.0F)
        {
            f_temp = (p_instance_ctrl->f_refu / p_instance_ctrl->f_vdc_ad) * (float) p_tsg3_ext->period_counts;
            uint32_t duty_count = (uint32_t) f_temp;

            /* Clamp to valid 120-DC compare register range: 0 <= CMPmE <= CMP0E + 1 */
            if (duty_count > (p_tsg3_ext->period_counts + 1U))
            {
                duty_count = p_tsg3_ext->period_counts + 1U;
            }

            /* Check if Complementary or Non-Complementary waveform is used */
            if (0x0U == (uint16_t) p_extended_cfg->compare_register_used_2)
            {
                /* If it is Non-Complementary, set compare value directly */
                p_tsg3_three_phase->p_api->compareMatchSet(p_tsg3_three_phase->p_ctrl,
                                                           duty_count,
                                                           p_extended_cfg->compare_register_used_1);
            }
            else
            {
                /* If it is Complementary, store duty value and handle in rm_motor_120_driver_cyclic */
                p_instance_ctrl->u4_duty_buffer = duty_count;
            }
        }

        /* Set direction of output pattern */
        if (MOTOR_120_DRIVER_ROTATION_DIRECTION_CCW == p_instance_ctrl->u1_direction)
        {
            /* Reverse pattern order, applied for software pattern output set */
            pattern_order ^= 1U;

            /* Reverse electric_current_direction, applied for hall pattern output trigger */
            electric_current_direction ^= 1U;
        }
        else
        {
            /* Keep electric_current_direction unchanged, applied for Hall pattern output trigger */
            /* Keep pattern order unchanged, applied for software pattern output set */
        }

        /* Depending on pattern output trigger enable or not, rotate direction could be changed by pattern order or */
        /* electric current direction                                                                               */
        if (MOTOR_120_DRIVER_TYPE_HALL == p_extended_cfg->motor_120_type)
        {
            (void) R_TSG3_ElectricCurrentDirectionSet(p_tsg3_three_phase->p_ctrl,
                                                      (tsg3_output_electric_current_direction_t) electric_current_direction); /* PRQA S 4342 # Advisory R-10.5 */
        }
        else
        {
            (void) R_TSG3_PatternOutputOrderSet(p_tsg3_three_phase->p_ctrl,
                                                (tsg3_pattern_output_order_t) pattern_order); /* PRQA S 4342 # Advisory R-10.5 */
        }

        if (MOTOR_120_DRIVER_TYPE_HALL == p_extended_cfg->motor_120_type)
        {
            /* Hardware uses input Hall pattern trigger */
        }
        else
        {
            /* Set output pattern regarding to software input pattern */
            tsg3_pattern = (tsg3_software_output_pattern_t) motor_120_driver_output_pattern_index[output_pattern_index]; /* PRQA S 4342 # Advisory R-10.5 */

            /* Software set output pattern */
            (void) R_TSG3_OutputPatternSet(p_tsg3_three_phase->p_ctrl, tsg3_pattern);
        }
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;
    uint8_t gtm_submodule;

    if (NULL != p_gtm_instance)
    {
        /* Check NULL instances */
        for (gtm_submodule = (uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_GTM;
             gtm_submodule < (uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_NUMBER;
             gtm_submodule++)
        {
            /* In case using hall sensor, ATOM sub-module is not used */
            if (MOTOR_120_DRIVER_TYPE_HALL == p_extended_cfg->motor_120_type)
            {
                if ((uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U <= gtm_submodule)
                {
                    break;
                }
            }

            if (NULL == p_gtm_instance[gtm_submodule])
            {
                return FSP_ERR_INVALID_POINTER;
            }
        }

        gtm_spe_instance_ctrl_t * p_spe_ctrl =
            (gtm_spe_instance_ctrl_t *) p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl;
        gtm_spe_info_t spe_info;

        uint32_t init_pattern_fw = 0U;
        uint32_t init_pattern_bw = 0U;
        uint32_t pattern_index;
        uint32_t temp_pattern;
        uint8_t  init_flag = 0U;

 #if GTM_ATOM_ADTM_INSTANCE_USED
        uint8_t temp_level_set;

        if (MOTOR_120_DRIVER_TYPE_HALL == p_extended_cfg->motor_120_type)
        {
            /* Hardware uses input Hall pattern trigger */
        }
        else
        {
            /* Check if input pattern is outout range after minus offset of reverse pattern */
            if (MOTOR_120_DRIVER_OUTPUT_PATTERN_NUM < output_pattern_index)
            {
                return FSP_ERR_INVALID_ARGUMENT;
            }

            gtm_atom_extended_cfg_t * p_atom_u_extend =
                (gtm_atom_extended_cfg_t *) p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->p_extend; /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
            gtm_atom_extended_cfg_t * p_atom_v_extend =
                (gtm_atom_extended_cfg_t *) p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_cfg->p_extend; /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
            gtm_atom_extended_cfg_t * p_atom_w_extend =
                (gtm_atom_extended_cfg_t *) p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_cfg->p_extend; /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */

            /* Decode input pattern and set level to corrresponding ATOM channel, reverse signal if it is CCW direction */
            temp_level_set =
                ((motor_120_driver_output_pattern_index[output_pattern_index] >> 2U) &
                 0x01U) ^ ((uint8_t) p_instance_ctrl->u1_direction);
            p_atom_u_extend->gtm_atom_output_signal_level = (gtm_atom_output_signal_level_t) temp_level_set; /* PRQA S 4342 # Advisory R-10.5 */

            temp_level_set =
                ((motor_120_driver_output_pattern_index[output_pattern_index] >> 1U) &
                 0x01U) ^ ((uint8_t) p_instance_ctrl->u1_direction);
            p_atom_v_extend->gtm_atom_output_signal_level = (gtm_atom_output_signal_level_t) temp_level_set; /* PRQA S 4342 # Advisory R-10.5 */

            temp_level_set =
                ((motor_120_driver_output_pattern_index[output_pattern_index] >> 0U) &
                 0x01U) ^ ((uint8_t) p_instance_ctrl->u1_direction);
            p_atom_w_extend->gtm_atom_output_signal_level = (gtm_atom_output_signal_level_t) temp_level_set; /* PRQA S 4342 # Advisory R-10.5 */

            /* Apply new pattern value to TIM */
            p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_api->start(p_gtm_instance[
                                                                                          MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_ctrl);
            p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_api->start(p_gtm_instance[
                                                                                          MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_ctrl);
            p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_api->start(p_gtm_instance[
                                                                                          MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_ctrl);
        }
 #endif

        /* Set PWM duty cycle to PWM source channel */
        if (p_instance_ctrl->f_vdc_ad > 0.0F)
        {
            f_temp = p_instance_ctrl->f_refu / p_instance_ctrl->f_vdc_ad;

            rm_motor_120_driver_set_uvw_duty(p_instance_ctrl, f_temp, 0.0F, 0.0F);
        }

        /* Get current pattern and current SPE Output */
        (void) R_GTM_SPE_CommonInfoGet(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl, &spe_info);

        /* Set direction of output pattern */
        if (MOTOR_120_DRIVER_ROTATION_DIRECTION_CCW == p_instance_ctrl->u1_direction)
        {
            if ((uint32_t) GTM_SPE_CTRL_CMD_BWD_PATPTR != spe_info.ctrl_cmd)
            {
                (void) R_GTM_SPE_Control_Command(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                                 GTM_SPE_CTRL_CMD_BWD_PATPTR);
                init_flag = 1U;
            }
        }
        else
        {
            if ((uint32_t) GTM_SPE_CTRL_CMD_PATPTR != spe_info.ctrl_cmd)
            {
                (void) R_GTM_SPE_Control_Command(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                                 GTM_SPE_CTRL_CMD_PATPTR);
                init_flag = 1U;
            }
        }

        /* Store current and previous pattern */
        p_instance_ctrl->u1_previous_pattern = p_instance_ctrl->u1_current_pattern;
        p_instance_ctrl->u1_current_pattern  = ((uint8_t) spe_info.new_input_pattern & 0xFFU);

        /* Initializing SPE sub-module */
        if (1U == init_flag)
        {
            /* Search init output pattern corresponding to current hall pattern */
            for (pattern_index = 0U; pattern_index < 6U; pattern_index++)
            {
                temp_pattern = ((p_spe_ctrl->p_spe_cls_reg->SPE_PAT >> (4U * pattern_index)) >> 1U) & 0x7U; /* PRQA S 0662 EOF # DP_MSR_R-1.2_UC1 & DP_MSR_D-1.1_UC1 */

                if (p_instance_ctrl->u1_current_pattern == temp_pattern)
                {
                    /* Init forward pattern regarding to current pattern */
                    init_pattern_fw = pattern_index;

                    /* Init backward pattern */
                    if (3U > pattern_index)
                    {
                        init_pattern_bw = pattern_index + 3U;
                    }
                    else
                    {
                        init_pattern_bw = pattern_index - 3U;
                    }

                    break;
                }
            }

            (void) R_GTM_SPE_Pattern_Init_Update(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                                 0U,
                                                 0U,
                                                 init_pattern_fw,
                                                 init_pattern_bw);

            /* Trigger output control by hall pattern */
            (void) R_GTM_SPE_Trigger_Update(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                            GTM_SPE_UPDATE_TRIGGER_ENABLE);
        }
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get calculated phase current, Vdc & Va_max data. Implements @ref motor_120_driver_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_CurrentGet (motor_120_driver_ctrl_t * const           p_ctrl,
                                          motor_120_driver_current_status_t * const p_current_status)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_120_DRIVER_ERROR_RETURN(p_current_status != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_current_status->iu  = p_instance_ctrl->f_iu_ad - p_instance_ctrl->f_offset_iu;
    p_current_status->iw  = p_instance_ctrl->f_iw_ad - p_instance_ctrl->f_offset_iw;
    p_current_status->iv  = -(p_current_status->iu + p_current_status->iw);
    p_current_status->vdc = p_instance_ctrl->f_vdc_ad;

    if (MOTOR_120_DRIVER_STATUS_ACTIVE == p_instance_ctrl->u1_active)
    {
        p_current_status->vu = p_instance_ctrl->f_vu_ad - p_instance_ctrl->f_offset_vu;
        p_current_status->vv = p_instance_ctrl->f_vv_ad - p_instance_ctrl->f_offset_vv;
        p_current_status->vw = p_instance_ctrl->f_vw_ad - p_instance_ctrl->f_offset_vw;
    }
    else
    {
        p_current_status->vu = p_instance_ctrl->f_vu_ad - p_instance_ctrl->f_offset_off_vu;
        p_current_status->vv = p_instance_ctrl->f_vv_ad - p_instance_ctrl->f_offset_off_vv;
        p_current_status->vw = p_instance_ctrl->f_vw_ad - p_instance_ctrl->f_offset_off_vw;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Current offset detection. Implements @ref motor_120_driver_api_t::currentOffsetCalc
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_CurrentOffsetCalc (motor_120_driver_ctrl_t * const p_ctrl)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Measure current A/D offset */
    uint32_t u4_temp_offset_count = p_extended_cfg->u4_offset_calc_count;

    if (MOTOR_120_DRIVER_FLAG_OFFSET_CALC_CLEAR == p_instance_ctrl->u1_flag_offset_calc)
    {
        /* Output neutral PWM */
        rm_motor_120_driver_set_uvw_duty(p_instance_ctrl,
                                         p_instance_ctrl->st_modulation.f4_neutral_duty,
                                         p_instance_ctrl->st_modulation.f4_neutral_duty,
                                         p_instance_ctrl->st_modulation.f4_neutral_duty);

        rm_motor_120_driver_output_pwm(p_instance_ctrl);

        if (p_instance_ctrl->u4_offset_calc_times < u4_temp_offset_count)
        {
            p_instance_ctrl->f_sum_iu_ad += p_instance_ctrl->f_iu_ad;
            p_instance_ctrl->f_sum_iw_ad += p_instance_ctrl->f_iw_ad;

            p_instance_ctrl->f_sum_vu_ad += p_instance_ctrl->f_vu_ad;
            p_instance_ctrl->f_sum_vv_ad += p_instance_ctrl->f_vv_ad;
            p_instance_ctrl->f_sum_vw_ad += p_instance_ctrl->f_vw_ad;

            p_instance_ctrl->u4_offset_calc_times++;
        }
        else
        {
            p_instance_ctrl->f_offset_iu = p_instance_ctrl->f_sum_iu_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_iw = p_instance_ctrl->f_sum_iw_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_sum_iu_ad = 0.0F;
            p_instance_ctrl->f_sum_iw_ad = 0.0F;

            p_instance_ctrl->f_offset_off_vu = p_instance_ctrl->f_sum_vu_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_off_vv = p_instance_ctrl->f_sum_vv_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_off_vw = p_instance_ctrl->f_sum_vw_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_sum_vu_ad     = 0.0F;
            p_instance_ctrl->f_sum_vv_ad     = 0.0F;
            p_instance_ctrl->f_sum_vw_ad     = 0.0F;

            p_instance_ctrl->u4_offset_calc_times = 0U;

            if (MOTOR_120_DRIVER_TYPE_SENSORLESS == p_extended_cfg->motor_120_type)
            {
                p_instance_ctrl->u1_flag_offset_calc = MOTOR_120_DRIVER_FLAG_OFFSET_CALC_OFF_FINISH;
                rm_motor_120_driver_ctrl_start(p_instance_ctrl);
            }
            else
            {
                p_instance_ctrl->u1_flag_offset_calc = MOTOR_120_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH;
                rm_motor_120_driver_ctrl_stop(p_instance_ctrl);
            }
        }
    }
    else if (MOTOR_120_DRIVER_FLAG_OFFSET_CALC_OFF_FINISH == p_instance_ctrl->u1_flag_offset_calc)
    {
        if (p_instance_ctrl->u4_offset_calc_times < u4_temp_offset_count)
        {
            p_instance_ctrl->f_sum_vu_ad += p_instance_ctrl->f_vu_ad;
            p_instance_ctrl->f_sum_vv_ad += p_instance_ctrl->f_vv_ad;
            p_instance_ctrl->f_sum_vw_ad += p_instance_ctrl->f_vw_ad;

            p_instance_ctrl->u4_offset_calc_times++;
        }
        else
        {
            p_instance_ctrl->u1_flag_offset_calc = MOTOR_120_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH;

            p_instance_ctrl->f_offset_vu = p_instance_ctrl->f_sum_vu_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_vv = p_instance_ctrl->f_sum_vv_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_vw = p_instance_ctrl->f_sum_vw_ad / (float) u4_temp_offset_count;

            if (p_extended_cfg->motor_120_type == MOTOR_120_DRIVER_TYPE_SENSORLESS)
            {
                rm_motor_120_driver_ctrl_stop(p_instance_ctrl);
            }
        }
    }
    else
    {
        /* Do nothing */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get the flag of finish current offset detection. Implements @ref motor_120_driver_api_t::flagCurrentOffsetGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_FlagCurrentOffsetGet (motor_120_driver_ctrl_t * const             p_ctrl,
                                                    motor_120_driver_flag_offset_calc_t * const p_flag_offset)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_120_DRIVER_ERROR_RETURN(p_flag_offset != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_flag_offset = p_instance_ctrl->u1_flag_offset_calc;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of 120 driver module. Implements @ref motor_120_driver_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120_DRIVER_ParameterUpdate (motor_120_driver_ctrl_t * const      p_ctrl,
                                               motor_120_driver_cfg_t const * const p_cfg)
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    MOTOR_120_DRIVER_ERROR_RETURN(MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_120_driver_extended_cfg_t const * p_extended_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_120_DRIVER_CFG_PARAM_CHECKING_ENABLE
    MOTOR_120_DRIVER_ERROR_RETURN(p_extended_cfg->u4_pwm_carrier_freq > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120_DRIVER_ERROR_RETURN(p_extended_cfg->f_ad_resolution > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120_DRIVER_ERROR_RETURN(p_extended_cfg->u4_deadtime > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120_DRIVER_ERROR_RETURN(p_extended_cfg->u4_pwm_timer_freq > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120_DRIVER_ERROR_RETURN(p_extended_cfg->u4_offset_calc_count > 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    float temp = (float) p_extended_cfg->u4_pwm_timer_freq * (float) MOTOR_120_DRIVER_KHZ_TRANS /
                 (float) p_extended_cfg->u4_pwm_carrier_freq * MOTOR_120_DRIVER_DEV_HALF;

    p_instance_ctrl->u4_carrier_base   = (uint32_t) temp;
    p_instance_ctrl->u4_deadtime_count = p_extended_cfg->u4_deadtime;

    p_instance_ctrl->st_modulation = p_extended_cfg->mod_param;
    rm_motor_120_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_max_duty);
    rm_motor_120_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_min_duty);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_120_DRIVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_reset (motor_120_driver_instance_ctrl_t * p_ctrl)
{
    rm_motor_120_driver_ctrl_stop(p_ctrl);

    p_ctrl->u1_active = MOTOR_120_DRIVER_STATUS_INACTIVE;

    p_ctrl->f_iu_ad  = 0.0F;
    p_ctrl->f_iw_ad  = 0.0F;
    p_ctrl->f_vdc_ad = 0.0F;
    p_ctrl->f_refu   = 0.0F;
    p_ctrl->f_refv   = 0.0F;
    p_ctrl->f_refw   = 0.0F;
    p_ctrl->f_vu_ad  = 0.0F;
    p_ctrl->f_vv_ad  = 0.0F;
    p_ctrl->f_vw_ad  = 0.0F;

    p_ctrl->u1_flag_offset_calc  = MOTOR_120_DRIVER_FLAG_OFFSET_CALC_CLEAR;
    p_ctrl->u4_offset_calc_times = 0U;
    p_ctrl->f_offset_iu          = 0.0F;
    p_ctrl->f_offset_iw          = 0.0F;
    p_ctrl->f_sum_iu_ad          = 0.0F;
    p_ctrl->f_sum_iw_ad          = 0.0F;
    p_ctrl->f_offset_vu          = 0.0F;
    p_ctrl->f_offset_vv          = 0.0F;
    p_ctrl->f_offset_vw          = 0.0F;
    p_ctrl->f_offset_off_vu      = 0.0F;
    p_ctrl->f_offset_off_vv      = 0.0F;
    p_ctrl->f_offset_off_vw      = 0.0F;
    p_ctrl->f_sum_vu_ad          = 0.0F;
    p_ctrl->f_sum_vv_ad          = 0.0F;
    p_ctrl->f_sum_vw_ad          = 0.0F;

    p_ctrl->u4_duty_buffer      = 0U;
    p_ctrl->u1_flag_switch      = 0U;
    p_ctrl->u1_previous_pattern = 0U;
    p_ctrl->u1_current_pattern  = 0U;
    p_ctrl->u1_direction        = MOTOR_120_DRIVER_ROTATION_DIRECTION_CW;
}                                      /* End of function rm_motor_120_driver_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_output_pwm
 * Description   : PWM output start as Peripheral function for motor control
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_output_pwm (motor_120_driver_instance_ctrl_t * p_ctrl)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_instance)
    {
        if ((NULL != p_extended_cfg->p_tsg3_three_phase_instance) &&
            (TSG3_OPERATION_MODE_HT_PWM != p_extended_cfg->tsg3_cpy_extended_cfg->operation_mode))
        {
            (void) rm_motor_120_driver_tsg3_operation_mode_update(p_ctrl, p_ctrl->p_cfg, TSG3_OPERATION_MODE_HT_PWM);
        }

 #if (0x0001U != BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
        p_tsg3_instance->p_api->enable(p_tsg3_instance->p_ctrl);
 #endif
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;

    if (NULL != p_gtm_instance)
    {
        /* Setting SPE Output to be Triangle PWM */
        (void) R_GTM_SPE_Control_Command(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                         GTM_SPE_CTRL_CMD_OUT_PAT7);
        (void) R_GTM_SPE_Trigger_Update(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                        GTM_SPE_UPDATE_TRIGGER_ENABLE);
    }
#endif

#if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT
    if ((0U != (uint32_t) p_ctrl->u4_up_peripheral_cfg) && (0U != (uint32_t) p_extended_cfg->port_up))
    {
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, p_ctrl->u4_up_peripheral_cfg);
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, p_ctrl->u4_un_peripheral_cfg);
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, p_ctrl->u4_vp_peripheral_cfg);
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, p_ctrl->u4_vn_peripheral_cfg);
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, p_ctrl->u4_wp_peripheral_cfg);
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, p_ctrl->u4_wn_peripheral_cfg);
    }
#endif
}                                      /* End of function rm_motor_120_driver_output_pwm() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_ctrl_start
 * Description   : PWM output enable as GPIO active configuration for motor control start
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_ctrl_start (motor_120_driver_instance_ctrl_t * p_ctrl)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    if ((NULL != p_extended_cfg->p_tsg3_three_phase_instance) &&
        (TSG3_OPERATION_MODE_HT_PWM == p_extended_cfg->tsg3_cpy_extended_cfg->operation_mode))
    {
        rm_motor_120_driver_set_uvw_duty(p_ctrl, 0.0F, 0.0F, 0.0F);
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;

    if (NULL != p_gtm_instance)
    {
        /* Setting SPE Output with initialize PWM level */
        (void) R_GTM_SPE_Control_Command(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                         GTM_SPE_CTRL_CMD_OUT_PAT6);
        (void) R_GTM_SPE_Trigger_Update(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                        GTM_SPE_UPDATE_TRIGGER_ENABLE);
    }
#endif

#if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT
    if ((0U != (uint32_t) p_ctrl->u4_up_peripheral_cfg) && (0U != (uint32_t) p_extended_cfg->port_up))
    {
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_GENERAL_IO_PORT_L); /* Up = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_GENERAL_IO_PORT_H); /* Un = "H" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L); /* Vp = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H); /* Vn = "H" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_GENERAL_IO_PORT_L); /* Wp = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_GENERAL_IO_PORT_H); /* Wn = "H" */
    }
#endif
}                                                                                                 /* End of function rm_motor_120_driver_ctrl_start() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_ctrl_stop
 * Description   : PWM output disable as GPIO low level configuration for motor control stop
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_ctrl_stop (motor_120_driver_instance_ctrl_t * p_ctrl)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_instance)
    {
        if (TSG3_OPERATION_MODE_HT_PWM != p_extended_cfg->tsg3_cpy_extended_cfg->operation_mode)
        {
            (void) rm_motor_120_driver_tsg3_operation_mode_update(p_ctrl, p_ctrl->p_cfg, TSG3_OPERATION_MODE_HT_PWM);
        }

 #if (0x0001U != BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
        p_tsg3_instance->p_api->disable(p_tsg3_instance->p_ctrl);
 #endif
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;

    if (NULL != p_gtm_instance)
    {
        /* Set all Output pins to Low */
        (void) R_GTM_SPE_Control_Command(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                         GTM_SPE_CTRL_CMD_OUT_PAT6);
        (void) R_GTM_SPE_Trigger_Update(p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl,
                                        GTM_SPE_UPDATE_TRIGGER_ENABLE);
    }
#endif

#if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT
    if ((0U != (uint32_t) p_ctrl->u4_up_peripheral_cfg) && (0U != (uint32_t) p_extended_cfg->port_up))
    {
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Up = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Un = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Vp = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Vn = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Wp = "L" */
        rm_motor_120_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Wn = "L" */
    }
#endif
}                                                                                                      /* End of function rm_motor_120_driver_ctrl_stop() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_set_uvw_duty
 * Description   : PWM duty setting
 * Arguments     : p_instance - Pointer to motor 120 driver instance
 *                 f_duty_u - The duty cycle of Phase-U (0.0 - 1.0)
 *                 f_duty_v - The duty cycle of Phase-V (0.0 - 1.0)
 *                 f_duty_w - The duty cycle of Phase-W (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_set_uvw_duty (motor_120_driver_instance_ctrl_t * p_ctrl,
                                              float                              f_duty_u,
                                              float                              f_duty_v,
                                              float                              f_duty_w)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    uint32_t u4_count_u = 0U;
    uint32_t u4_count_v = 0U;
    uint32_t u4_count_w = 0U;
    float    f_temp_duty;

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM
    FSP_PARAMETER_NOT_USED(f_duty_u);
    FSP_PARAMETER_NOT_USED(f_duty_v);
    FSP_PARAMETER_NOT_USED(f_duty_w);
    FSP_PARAMETER_NOT_USED(u4_count_v);
    FSP_PARAMETER_NOT_USED(u4_count_w);

    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;

    if (NULL != p_gtm_instance)
    {
        timer_cfg_t const * p_gtm_tom_cfg_up =
            (timer_cfg_t const *) p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U]->p_cfg;
        uint32_t deadtime = p_ctrl->u4_deadtime_count;

        f_temp_duty = (2.0F * (float) p_gtm_tom_cfg_up->period_counts) * (1.0F - f_duty_u);
        u4_count_u  = (uint32_t) f_temp_duty;

        if ((2U * p_gtm_tom_cfg_up->period_counts) < u4_count_u)
        {
            u4_count_u = (2U * p_gtm_tom_cfg_up->period_counts) - deadtime - 1U;
        }

        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U]->p_api->dutyCycleSet(p_gtm_instance[
                                                                                            MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U]->p_ctrl,
                                                                                        u4_count_u + deadtime,
                                                                                        0U);

        if (u4_count_u < deadtime)
        {
            u4_count_u = deadtime;
        }

        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_UN]->p_api->dutyCycleSet(p_gtm_instance[
                                                                                             MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_UN]->p_ctrl,
                                                                                         u4_count_u - deadtime,
                                                                                         0U);
    }
#endif

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_three_phase = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_three_phase)
    {
        tsg3_extended_cfg_t const * p_tsg3_extend = (tsg3_extended_cfg_t const *) p_tsg3_three_phase->p_cfg->p_extend;
        uint32_t u4_temp_period = p_tsg3_extend->period_counts + (uint32_t) p_tsg3_extend->deadtime_forward +
                                  (uint32_t) p_tsg3_extend->deadtime_reverse;

        /* Covert to duty raw counts for TSG3 three-phase */
        f_temp_duty = (1.0F - f_duty_u) * (float) u4_temp_period;
        u4_count_u  = (uint32_t) f_temp_duty;

        f_temp_duty = (1.0F - f_duty_v) * (float) u4_temp_period;
        u4_count_v  = (uint32_t) f_temp_duty;

        f_temp_duty = (1.0F - f_duty_w) * (float) u4_temp_period;
        u4_count_w  = (uint32_t) f_temp_duty;

        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_count_v, (uint32_t) TSG3_PWM_PHASE_V);
        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_count_w, (uint32_t) TSG3_PWM_PHASE_W);
        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_count_u, (uint32_t) TSG3_PWM_PHASE_U);
    }
#endif
#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    three_phase_instance_t const * p_three_phase = p_extended_cfg->p_taud_three_phase_instance;

    if (NULL != p_three_phase)
    {
        three_phase_duty_cycle_t temp_duty;

        float f_temp_base  = (float) p_ctrl->u4_carrier_base;
        float f_temp_deadt = (float) p_ctrl->u4_deadtime_count;

        /* Convert to duty percent (%) for TAUD three-phase */
        f_temp_duty = (((f_temp_base * (1.0F - f_duty_u)) + (f_temp_deadt * MOTOR_120_DRIVER_DEV_HALF)) / f_temp_base) *
                      100.0F;
        u4_count_u = (uint32_t) f_temp_duty;

        f_temp_duty = (((f_temp_base * (1.0F - f_duty_v)) + (f_temp_deadt * MOTOR_120_DRIVER_DEV_HALF)) / f_temp_base) *
                      100.0F;
        u4_count_v = (uint32_t) f_temp_duty;

        f_temp_duty = (((f_temp_base * (1.0F - f_duty_w)) + (f_temp_deadt * MOTOR_120_DRIVER_DEV_HALF)) / f_temp_base) *
                      100.0F;
        u4_count_w = (uint32_t) f_temp_duty;

        temp_duty.duty[0] = u4_count_u;
        temp_duty.duty[1] = u4_count_v;
        temp_duty.duty[2] = u4_count_w;

        p_three_phase->p_api->dutyCycleSet(p_three_phase->p_ctrl, &temp_duty);
    }
#endif
}                                      /* End of function rm_motor_120_driver_set_uvw_duty() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_current_get
 * Description   : Get Iu/Iw & Vdc process
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_current_get (motor_120_driver_instance_ctrl_t * p_ctrl)
{
    motor_120_driver_cfg_t const          * p_cfg        = p_ctrl->p_cfg;
    motor_120_driver_extended_cfg_t const * p_extend_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;

    uint16_t u2_addata[6] = {0U, 0U, 0U, 0U, 0U, 0U};
    float    f_addata[2]  = {0.0F, 0.0F};

    /* Read A/D converted data */
    if (NULL != p_extend_cfg->p_adc_instance)
    {
        p_extend_cfg->p_adc_instance->p_api->read(p_extend_cfg->p_adc_instance->p_ctrl,
                                                  p_extend_cfg->iu_ad_ch,
                                                  &u2_addata[0]);
        p_extend_cfg->p_adc_instance->p_api->read(p_extend_cfg->p_adc_instance->p_ctrl,
                                                  p_extend_cfg->iw_ad_ch,
                                                  &u2_addata[1]);
        p_extend_cfg->p_adc_instance->p_api->read(p_extend_cfg->p_adc_instance->p_ctrl,
                                                  p_extend_cfg->vdc_ad_ch,
                                                  &u2_addata[2]);
        p_extend_cfg->p_adc_instance->p_api->read(p_extend_cfg->p_adc_instance->p_ctrl,
                                                  p_extend_cfg->vu_ad_ch,
                                                  &u2_addata[3]);
        p_extend_cfg->p_adc_instance->p_api->read(p_extend_cfg->p_adc_instance->p_ctrl,
                                                  p_extend_cfg->vv_ad_ch,
                                                  &u2_addata[4]);
        p_extend_cfg->p_adc_instance->p_api->read(p_extend_cfg->p_adc_instance->p_ctrl,
                                                  p_extend_cfg->vw_ad_ch,
                                                  &u2_addata[5]);
    }

    f_addata[0] = (float) u2_addata[0];
    f_addata[1] = (float) u2_addata[1];
    f_addata[0] = f_addata[0] - p_extend_cfg->f_ad_current_offset;
    f_addata[1] = f_addata[1] - p_extend_cfg->f_ad_current_offset;

    p_ctrl->f_iu_ad = -(f_addata[0]) * (p_extend_cfg->f_current_range / p_extend_cfg->f_ad_resolution);
    p_ctrl->f_iw_ad = -(f_addata[1]) * (p_extend_cfg->f_current_range / p_extend_cfg->f_ad_resolution);

    p_ctrl->f_vdc_ad = (float) u2_addata[2] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                       p_extend_cfg->f_ad_voltage_conversion;

    p_ctrl->f_vu_ad = (float) u2_addata[3] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                      p_extend_cfg->f_ad_voltage_conversion;
    p_ctrl->f_vv_ad = (float) u2_addata[4] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                      p_extend_cfg->f_ad_voltage_conversion;
    p_ctrl->f_vw_ad = (float) u2_addata[5] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                      p_extend_cfg->f_ad_voltage_conversion;
}                                      /* End of function rm_motor_120_driver_current_get() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_mod_set_max_duty
 * Description   : Sets the maximum duty cycle
 * Arguments     : p_mod - Pointer to the modulation data structure
 *                 f4_max_duty - Maximum duty cycle to set
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_mod_set_max_duty (motor_120_driver_modulation_t * p_mod, float f4_max_duty)
{
    if ((NULL != p_mod) && ((f4_max_duty > 0.0F) && (f4_max_duty <= 1.0F)))
    {
        p_mod->f4_max_duty     = f4_max_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * MOTOR_120_DRIVER_DEV_HALF;
    }
}                                      /* End of function rm_motor_120_driver_mod_set_max_duty() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_mod_set_min_duty
 * Description   : Sets the minimum duty cycle
 * Arguments     : p_mod - Pointer to the modulation data structure
 *                 f4_min_duty - Minimum duty cycle to set
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_mod_set_min_duty (motor_120_driver_modulation_t * p_mod, float f4_min_duty)
{
    if ((NULL != p_mod) && (f4_min_duty > 0.0F))
    {
        p_mod->f4_min_duty     = f4_min_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * MOTOR_120_DRIVER_DEV_HALF;
    }
}                                      /* End of function rm_motor_120_driver_mod_set_min_duty() */

#if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_pin_cfg
 * Description   : Configure a pin
 * Arguments     : pin - The pin
 *                 cfg - Configuration for the pin (PCRm_n register setting)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120_driver_pin_cfg (bsp_io_port_pin_t pin, uint32_t cfg)
{
    uint32_t port = (uint32_t) pin & MOTOR_120_DRIVER_IO_PORT_MASK;

    R_BSP_PinAccessEnable();
    R_BSP_PortWriteEnable((bsp_io_port_t) port);  /* PRQA S 4342 # Advisory R-10.5 */

    R_BSP_PinCfg(pin, cfg);

    R_BSP_PortWriteDisable((bsp_io_port_t) port); /* PRQA S 4342 # Advisory R-10.5 */
    R_BSP_PinAccessDisable();
}                                                 /* End of function rm_motor_120_driver_pin_cfg() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_get_peripheral_cfg
 * Description   : Get peripheral configuration for specific pin from lookup table
 * Arguments     : pin - The pin to look up
 * Return Value  : Peripheral configuration value, or 0 if pin not found (indicates configuration error)
 **********************************************************************************************************************/
static uint32_t rm_motor_120_driver_get_peripheral_cfg (bsp_io_port_pin_t pin)
{
    uint32_t peripheral_cfg = 0U;
    uint32_t index          = 0U;

    /* Search for matching pin in the configuration table */
    while ((motor_120_driver_io_port_peri_cfg[index][0] != 0U) ||
           (motor_120_driver_io_port_peri_cfg[index][1] != MOTOR_120_DRIVER_IO_PORT_OUTPUT_DISABLE))
    {
        if ((bsp_io_port_pin_t) motor_120_driver_io_port_peri_cfg[index][0] == pin) /* PRQA S 4342 # Advisory R-10.5 */
        {
            peripheral_cfg = motor_120_driver_io_port_peri_cfg[index][1];
            break;
        }

        index++;
    }

    return peripheral_cfg;
}                                      /* End of function rm_motor_120_driver_get_peripheral_cfg() */

#endif                                 /* End of #if MOTOR_120_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_adc_sw_trigger_method_check
 * Description   : Checking if ADC is triggered by software.
 * Arguments     : p_adc_sg_cfg - The pointer to scan groups of ADC
 * Return Value  : ADC software trigger information.
 **********************************************************************************************************************/
static bool rm_motor_120_driver_adc_sw_trigger_method_check (motor_120_driver_adc_sg_cfg_t const * p_adc_sg_cfg)
{
    uint32_t scan_group;

    /* Check if trigger ADC by hardware or software */
    for (scan_group = 0; scan_group < ADC_NUMBER_OF_SG; scan_group++)
    {
        if (NULL != p_adc_sg_cfg->p_sg_cfg[scan_group])
        {
            if (ADC_SG_TRIGGER_METHOD_SW == p_adc_sg_cfg->p_sg_cfg[scan_group]->trigger_method)
            {
                return true;
            }
        }
    }

    return false;
}

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_taud3p_open
 * Description   : Open operation of TAUD3P module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : error propagated from the underlying driver instances.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_120_driver_taud3p_open (motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                                  motor_120_driver_cfg_t const * const p_cfg)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;
    adc_instance_t const                * p_adc_inst       = p_extended_cfg->p_adc_instance;
    motor_120_driver_adc_sg_cfg_t const * p_adc_sg_cfg     =
        (motor_120_driver_adc_sg_cfg_t const *) p_adc_inst->p_scan_group_cfg;

    three_phase_instance_t const * p_three_phase = p_extended_cfg->p_taud_three_phase_instance;

    fsp_err_t err = FSP_SUCCESS;

    /* TAUD three phase module */
    if (NULL != p_three_phase)
    {
        taud_three_phase_extended_cfg_t const * p_taud_three_phase_extended = p_three_phase->p_cfg->p_extend; /* PRQA S 0317 # Advisory R-11.5 */

        /* Call Open API of TAUD Three Phase */
        err = p_three_phase->p_api->open(p_three_phase->p_ctrl, p_three_phase->p_cfg);

        if (FSP_SUCCESS != err)
        {
            return err;
        }

        /* Get motor pin peripheral configuration from table */
        p_instance_ctrl->u4_up_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_up);
        p_instance_ctrl->u4_un_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_un);
        p_instance_ctrl->u4_vp_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_vp);
        p_instance_ctrl->u4_vn_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_vn);
        p_instance_ctrl->u4_wp_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_wp);
        p_instance_ctrl->u4_wn_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_wn);

        /* Return an error if a configured motor output pin has no peripheral mapping. */
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_up) ||
                                      (0U != p_instance_ctrl->u4_up_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_un) ||
                                      (0U != p_instance_ctrl->u4_un_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vp) ||
                                      (0U != p_instance_ctrl->u4_vp_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vn) ||
                                      (0U != p_instance_ctrl->u4_vn_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wp) ||
                                      (0U != p_instance_ctrl->u4_wp_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wn) ||
                                      (0U != p_instance_ctrl->u4_wn_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);

        if (NULL != p_extended_cfg->p_adc_instance)
        {
            /* Check if trigger ADC by hardware or software */
            bool adc_sw_trigger_method_check = rm_motor_120_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

            if (adc_sw_trigger_method_check)
            {
                /* Set callback function for peak/trough interrupt if trigger ADC by software */
                p_taud_three_phase_extended->p_tapa_taud->p_api->callbackSet(
                    p_taud_three_phase_extended->p_tapa_taud->p_ctrl,
                    rm_motor_120_driver_adc_trigger,
                    p_instance_ctrl,
                    &(p_instance_ctrl->timer_callback_args));
            }
        }

        /* Call Start API of Three Phase output module */
        p_three_phase->p_api->start(p_three_phase->p_ctrl);
    }

    return err;
}                                      /* End of function rm_motor_120_driver_taud3p_open() */

#endif                                 /* End of #if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P */

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_gtm_open
 * Description   : Open operation of GTM module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : error propagated from the underlying driver instances.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_120_driver_gtm_open (motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                               motor_120_driver_cfg_t const * const p_cfg)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;
    motor_120_driver_adc_sg_cfg_t const   * p_adc_sg_cfg   =
        (motor_120_driver_adc_sg_cfg_t const *) p_extended_cfg->p_adc_instance->p_scan_group_cfg;
    timer_instance_t const ** p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;
    uint8_t gtm_submodule;

    fsp_err_t err = FSP_SUCCESS;

    if (NULL != p_gtm_instance)
    {
        for (gtm_submodule = (uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_GTM;
             gtm_submodule < (uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_NUMBER;
             gtm_submodule++)
        {
            if (NULL != p_gtm_instance[gtm_submodule])
            {
                err =
                    p_gtm_instance[gtm_submodule]->p_api->open(p_gtm_instance[gtm_submodule]->p_ctrl,
                                                               p_gtm_instance[gtm_submodule]->p_cfg);

                if (FSP_SUCCESS != err)
                {
                    return err;
                }

                /* Used TOM channel phase U to trigger ADC by software */
                if ((NULL != p_extended_cfg->p_adc_instance) &&
                    ((uint8_t) MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U == gtm_submodule))
                {
                    /* Check if trigger ADC by hardware or software */
                    bool adc_sw_trigger_method_check = rm_motor_120_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

                    if (adc_sw_trigger_method_check)
                    {
                        /* Set callback function for TOM CM0 interrupt if trigger ADC by software */
                        p_gtm_instance[gtm_submodule]->p_api->callbackSet(p_gtm_instance[gtm_submodule]->p_ctrl,
                                                                          rm_motor_120_driver_adc_trigger,
                                                                          p_instance_ctrl,
                                                                          &(p_instance_ctrl->timer_callback_args));
                    }
                }
            }
        }

        /* Start timer */
        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_api->enable(p_gtm_instance[
                                                                              MOTOR_120_DRIVER_GTM_SUBMODULE_SPE]->p_ctrl);
        rm_motor_120_driver_ctrl_stop(p_instance_ctrl);

        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_U]->p_api->start(p_gtm_instance[
                                                                                     MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_U]->p_ctrl);
        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_V]->p_api->start(p_gtm_instance[
                                                                                     MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_V]->p_ctrl);
        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_W]->p_api->start(p_gtm_instance[
                                                                                     MOTOR_120_DRIVER_GTM_SUBMODULE_TIM_PHASE_W]->p_ctrl);

        p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U]->p_api->start(p_gtm_instance[
                                                                                     MOTOR_120_DRIVER_GTM_SUBMODULE_TOM_PHASE_U]->p_ctrl);

        if (NULL != p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U])
        {
            p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_api->start(p_gtm_instance[
                                                                                          MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_ctrl);
            p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_api->start(p_gtm_instance[
                                                                                          MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_ctrl);
            p_gtm_instance[MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_api->start(p_gtm_instance[
                                                                                          MOTOR_120_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_ctrl);
        }
    }

    return err;
}                                      /* End of function rm_motor_120_driver_gtm_open() */

#endif                                 /* End of #if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM */

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_tsg3_open
 * Description   : Open operation with TSG3 module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : error propagated from the underlying driver instances.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_120_driver_tsg3_open (motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                                motor_120_driver_cfg_t const * const p_cfg)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg = (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;

    motor_120_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
        (motor_120_driver_adc_sg_cfg_t const *) p_extended_cfg->p_adc_instance->p_scan_group_cfg;
    timer_instance_t const * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    fsp_err_t err = FSP_SUCCESS;

    if (NULL != p_tsg3_instance)
    {
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)

        /* Get motor pin peripheral configuration from table */
        p_instance_ctrl->u4_up_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_up);
        p_instance_ctrl->u4_un_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_un);
        p_instance_ctrl->u4_vp_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_vp);
        p_instance_ctrl->u4_vn_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_vn);
        p_instance_ctrl->u4_wp_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_wp);
        p_instance_ctrl->u4_wn_peripheral_cfg = rm_motor_120_driver_get_peripheral_cfg(p_extended_cfg->port_wn);

        /* Return an error if a configured motor output pin has no peripheral mapping. */
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_up) ||
                                      (0U != p_instance_ctrl->u4_up_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_un) ||
                                      (0U != p_instance_ctrl->u4_un_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vp) ||
                                      (0U != p_instance_ctrl->u4_vp_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vn) ||
                                      (0U != p_instance_ctrl->u4_vn_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wp) ||
                                      (0U != p_instance_ctrl->u4_wp_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_120_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wn) ||
                                      (0U != p_instance_ctrl->u4_wn_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
 #endif

        /* Store generated TSG3 config to perform switching operation mode */
        (void) memcpy((timer_cfg_t *) p_extended_cfg->tsg3_cpy_cfg,
                      (timer_cfg_t const *) p_tsg3_instance->p_cfg,
                      sizeof(*p_extended_cfg->tsg3_cpy_cfg));
        p_extended_cfg->tsg3_cpy_cfg->p_extend = p_extended_cfg->tsg3_cpy_extended_cfg;

        (void) memcpy((tsg3_extended_cfg_t *) p_extended_cfg->tsg3_cpy_extended_cfg,
                      (tsg3_extended_cfg_t const *) p_tsg3_instance->p_cfg->p_extend,
                      sizeof(*p_extended_cfg->tsg3_cpy_extended_cfg));

        err = rm_motor_120_driver_tsg3_operation_mode_update(p_instance_ctrl, p_cfg, TSG3_OPERATION_MODE_HT_PWM);

        if (FSP_SUCCESS != err)
        {
            return err;
        }

        if (NULL != p_extended_cfg->p_adc_instance)
        {
            /* Check if trigger ADC by hardware or software */
            bool adc_sw_trigger_method_check = rm_motor_120_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

            if (adc_sw_trigger_method_check)
            {
                /* Set callback function for TSG3 peak/valley interrupt if trigger ADC by software */
                p_tsg3_instance->p_api->callbackSet(p_tsg3_instance->p_ctrl,
                                                    rm_motor_120_driver_adc_trigger,
                                                    p_instance_ctrl,
                                                    &(p_instance_ctrl->timer_callback_args));
            }
        }

        rm_motor_120_driver_ctrl_stop(p_instance_ctrl);

        /* Call Start API of Three Phase output module */
        p_tsg3_instance->p_api->start(p_tsg3_instance->p_ctrl);
    }

    return err;
}                                      /* End of function rm_motor_120_driver_tsg3_open() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_tsg3_operation_mode_update
 * Description   : Used to switch operation mode of TSG3.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 *               : mode            - TSG3 operation mode
 * Return Value  : None
 * Note          : This function would temporary close TSG3 driver if it has been opened.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_120_driver_tsg3_operation_mode_update (motor_120_driver_instance_ctrl_t   * p_instance_ctrl,
                                                                 motor_120_driver_cfg_t const * const p_cfg,
                                                                 tsg3_operation_mode_t                mode)
{
    FSP_PARAMETER_NOT_USED(p_instance_ctrl);

    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_cfg->p_extend;
    timer_instance_t const     * p_tsg3_instance      = p_extended_cfg->p_tsg3_three_phase_instance;
    tsg3_instance_ctrl_t const * p_tsg3_instance_ctrl = p_tsg3_instance->p_ctrl; /* PRQA S 0317 # Advisory R-11.5 */
    timer_status_t               temp_status          =
    {
        .state = TIMER_STATE_STOPPED,
    };
    fsp_err_t err = FSP_SUCCESS;

    if (mode != p_extended_cfg->tsg3_cpy_extended_cfg->operation_mode)
    {
        p_extended_cfg->tsg3_cpy_extended_cfg->operation_mode = mode;

        if (0U != p_tsg3_instance_ctrl->open)
        {
            p_tsg3_instance->p_api->statusGet(p_tsg3_instance->p_ctrl, &temp_status);

            if (TIMER_STATE_COUNTING == temp_status.state)
            {
                p_tsg3_instance->p_api->close(p_tsg3_instance->p_ctrl);
            }
        }

        /* Initialize the TSG3 module */
        err = p_tsg3_instance->p_api->open(p_tsg3_instance->p_ctrl, p_extended_cfg->tsg3_cpy_cfg);

        if (FSP_SUCCESS != err)
        {
            return err;
        }

        /* Restore timer state */
        if (TIMER_STATE_COUNTING == temp_status.state)
        {
            p_tsg3_instance->p_api->start(p_tsg3_instance->p_ctrl);
        }
    }

    return err;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_tsg3_get_current_hall_pattern
 * Description   : Get Hall pattern value from TSG3 driver
 * Arguments     : p_instance_ctrl - The pointer to instance control
 * Return Value  : Current Hall pattern value
 **********************************************************************************************************************/
static uint8_t rm_motor_120_driver_tsg3_get_current_hall_pattern (motor_120_driver_instance_ctrl_t * p_instance_ctrl)
{
    motor_120_driver_extended_cfg_t const * p_extended_cfg =
        (motor_120_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    timer_instance_t const * p_tsg3_instance      = p_extended_cfg->p_tsg3_three_phase_instance;
    timer_ctrl_t * const     p_tsg3_instance_ctrl = p_tsg3_instance->p_ctrl;

    uint32_t temp_status;
    uint8_t  pattern;

    (void) R_TSG3_StatusFlagsGet(p_tsg3_instance_ctrl, &temp_status);

    /* Get current pattern from TSG3 Status register 1 */
    pattern =
        (uint8_t) ((temp_status & (uint32_t) TSG3_TIMER_OUTPUT_PATTERN_FLAG_MSK) >>
                   (uint32_t) TSG3_TIMER_OUTPUT_PATTERN_FLAG_POS);

    return pattern;
}

#endif                                 /* End of #if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_adc_trigger
 * Description   : Cyclic trigger for adc scan (Call at peak or trough interrupt)
 * Arguments     : p_args - The pointer to arguments peak/trough interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_120_driver_adc_trigger (timer_callback_args_t * p_args)
{
    motor_120_driver_instance_ctrl_t const * p_120_driver_instance =
        (motor_120_driver_instance_ctrl_t const *) p_args->p_context;

    FSP_PARAMETER_NOT_USED(p_args);

    if (MOTOR_120_DRIVER_OPEN == p_120_driver_instance->open)
    {
        motor_120_driver_cfg_t const          * p_120_driver_cfg    = p_120_driver_instance->p_cfg;
        motor_120_driver_extended_cfg_t const * p_120_driver_extend = p_120_driver_cfg->p_extend;            /* PRQA S 0317 # Advisory R-11.5 */

        motor_120_driver_adc_sg_status_t sg_status      = ADC_SG_STATUS_ACTIVE;                              /* PRQA S 4342 # Advisory R-10.5 */
        adc_instance_t const           * p_adc_instance = p_120_driver_extend->p_adc_instance;

        /* Start ADC Scan group by SW scan */
        (void) R_ADC_ScanGroupStatusGet(p_adc_instance->p_ctrl, p_120_driver_extend->adc_group, &sg_status); /* PRQA S 3469 # Advisory D-4.9 */

        /* If last scan request is stuck, abort it to start new scan */
        if (sg_status == ADC_SG_STATUS_ACTIVE)                                                               /* PRQA S 4342 # Advisory R-10.5 */
        {
            /* Stop if any ADC Scan group is stuck or pending to start new scan request */
            (void) R_ADC_ScanGroupStop(p_adc_instance->p_ctrl, p_120_driver_extend->adc_group);              /* PRQA S 3469 # Advisory D-4.9 */
        }

        p_adc_instance->p_api->scanGroupStart(p_adc_instance->p_ctrl, p_120_driver_extend->adc_group);
    }
}                                                              /* End of function rm_motor_120_driver_adc_trigger() */

/***********************************************************************************************************************
 * Function Name : rm_motor_120_driver_cyclic
 * Description   : Cyclic process for driver access (Call at A/D conversion finish interrupt)
 * Arguments     : p_args - The pointer to arguments of A/D conversion finish interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_120_driver_cyclic (adc_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_120_driver_instance_ctrl_t * p_instance_ctrl = (motor_120_driver_instance_ctrl_t *) p_args->p_context;
    motor_120_driver_callback_args_t   temp_args_t;

    /* Check NULL pointer */
    if ((NULL != p_instance_ctrl) && (MOTOR_120_DRIVER_OPEN == p_instance_ctrl->open))
    {
        /* Get A/D converted data (Phase current & main line voltage) */
        rm_motor_120_driver_current_get(p_instance_ctrl);

#if MOTOR_120_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
        motor_120_driver_extended_cfg_t const * p_extended_cfg =
            (motor_120_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
        if (NULL != p_extended_cfg->p_tsg3_three_phase_instance)
        {
            /* Get pattern information to check the moment pattern change, that used for calculating motor speed */
            if (MOTOR_120_DRIVER_TYPE_HALL == p_extended_cfg->motor_120_type)
            {
                p_instance_ctrl->u1_previous_pattern = p_instance_ctrl->u1_current_pattern;
                p_instance_ctrl->u1_current_pattern  =
                    rm_motor_120_driver_tsg3_get_current_hall_pattern(p_instance_ctrl);
            }

            /* Create complementary waveform by switching duty between pin High and pin Low */
            if (0x0U != (uint32_t) p_extended_cfg->compare_register_used_2)
            {
                if (1U == p_instance_ctrl->u1_flag_switch)
                {
                    p_extended_cfg->p_tsg3_three_phase_instance->p_api->compareMatchSet(
                        p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl,
                        0U,
                        p_extended_cfg->compare_register_used_2);
                    p_extended_cfg->p_tsg3_three_phase_instance->p_api->compareMatchSet(
                        p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl,
                        p_instance_ctrl->u4_duty_buffer,
                        p_extended_cfg->compare_register_used_1);
                }
                else
                {
                    p_extended_cfg->p_tsg3_three_phase_instance->p_api->compareMatchSet(
                        p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl,
                        p_instance_ctrl->u4_duty_buffer,
                        p_extended_cfg->compare_register_used_2);
                    p_extended_cfg->p_tsg3_three_phase_instance->p_api->compareMatchSet(
                        p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl,
                        0U,
                        p_extended_cfg->compare_register_used_1);
                }

                p_instance_ctrl->u1_flag_switch ^= 1U;
            }
        }
#endif

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_120_DRIVER_EVENT_FORWARD;
            temp_args_t.p_context = p_instance_ctrl->p_cfg->p_context;
            (p_instance_ctrl->p_cfg->p_callback)(&temp_args_t);
        }

        if (NULL != p_instance_ctrl->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_120_DRIVER_EVENT_120_CONTROL;
            temp_args_t.p_context = p_instance_ctrl->p_cfg->p_context;
            (p_instance_ctrl->p_cfg->p_callback)(&temp_args_t);
        }

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance_ctrl->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_120_DRIVER_EVENT_BACKWARD;
            temp_args_t.p_context = p_instance_ctrl->p_cfg->p_context;
            (p_instance_ctrl->p_cfg->p_callback)(&temp_args_t);
        }
    }
}                                      /* End of function rm_motor_120_driver_cyclic() */
