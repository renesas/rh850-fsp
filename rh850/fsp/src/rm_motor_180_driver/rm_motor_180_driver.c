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
#include "rm_motor_180_driver.h"                                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_180_DRIVER_OPEN                      (0x31383044U) /* "180D" in ASCII */
#define MOTOR_180_DRIVER_CLOSE                     (0U)

#define MOTOR_180_DRIVER_DEV_HALF                  (0.5F)        /* 1/2 */

#define MOTOR_180_DRIVER_KHZ_TRANS                 (1000U)       /* x1000 */

#define MOTOR_180_DRIVER_IO_PORT_MASK              /* PRQA S 1534 # Advisory R-2.5 */ (BSP_IO_PORT_GROUP_MASK | \
                                                                                       BSP_IO_PORT_TYPE_MASK |  \
                                                                                       BSP_IO_PORT_PWE_MASK)

#define MOTOR_180_DRIVER_GENERAL_IO_PORT_L         /* PRQA S 1534 # Advisory R-2.5 */ (IOPORT_CFG_PORT_DIRECTION_OUTPUT \
                                                                                       | IOPORT_CFG_PORT_OUTPUT_LOW)
#define MOTOR_180_DRIVER_GENERAL_IO_PORT_H         /* PRQA S 1534 # Advisory R-2.5 */ (IOPORT_CFG_PORT_DIRECTION_OUTPUT \
                                                                                       | IOPORT_CFG_PORT_OUTPUT_HIGH)

#define MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE    /* PRQA S 1534 # Advisory R-2.5 */ ( \
        MOTOR_180_DRIVER_GENERAL_IO_PORT_L)

/* Minimum DC bus voltage threshold for duty calculation */
#define MOTOR_180_DRIVER_MIN_VDC_THRESHOLD         (1.0F)

/* ADC wait timing constants were derived from a release-build cycle measurement on the target RH850
 * toolchain. MOTOR_180_DRIVER_ADC_SCAN_CYCLE is the measured scanStatusGet() call cost; the additional
 * 6 cycles account for wait-loop compare/subtract overhead. Re-measure if compiler optimization,
 * BSP clocking, or ADC driver implementation changes. */
#define MOTOR_180_DRIVER_ADC_SCAN_CYCLE            (130U)
#define MOTOR_180_DRIVER_TIMEOUT_COUNTER_CYCLE     (6U + MOTOR_180_DRIVER_ADC_SCAN_CYCLE)

/* ADC scan timeout after 5 PWM periods */
#define MOTOR_180_DRIVER_ADC_TIMEOUT_PERIODS       (5U)

#ifndef MOTOR_180_DRIVER_ERROR_RETURN

 #define    MOTOR_180_DRIVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Migrate ADCK and ADCJ to be generic ADC that Motor 180 Driver uses */
#if (1U == BSP_FEATURE_ADCJ_HWIP_SUPPORT)
typedef adcj_sg_status_t motor_180_driver_adc_sg_status_t;
typedef adcj_sg_cfg_t    motor_180_driver_adc_sg_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCJ_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3472 # Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCJ_ScanGroupStop(__VA_ARGS__)      /* PRQA S 3472 # Advisory D-4.9 */

 #define ADC_NUMBER_OF_SG            (ADCJ_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCJ_SG_TRIGGER_METHOD_SW)
#endif

#if (1U == BSP_FEATURE_ADCK_HWIP_SUPPORT)
typedef adck_sg_status_t motor_180_driver_adc_sg_status_t;
typedef adck_sg_cfg_t    motor_180_driver_adc_sg_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCK_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3472 # Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCK_ScanGroupStop(__VA_ARGS__)      /* PRQA S 3472 # Advisory D-4.9 */

 #define ADC_NUMBER_OF_SG            (ADCK_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCK_SG_TRIGGER_METHOD_SW)
#endif

/** The status of scan group in ADC */
#define ADC_SG_STATUS_IDLE           ((motor_180_driver_adc_sg_status_t) 0U) /* PRQA S 1534 # Advisory R-2.5 */ ///< Scan group is in idle state
#define ADC_SG_STATUS_ACTIVE         ((motor_180_driver_adc_sg_status_t) 1U)                                    ///< Scan group is in active state

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void rm_motor_180_driver_cyclic(adc_callback_args_t * p_args);

static void rm_motor_180_driver_ctrl_reset(motor_180_driver_instance_ctrl_t * p_ctrl);
static void rm_motor_180_driver_output_pwm(motor_180_driver_instance_ctrl_t * p_ctrl);
static void rm_motor_180_driver_ctrl_start(motor_180_driver_instance_ctrl_t * p_ctrl);
static void rm_motor_180_driver_ctrl_stop(motor_180_driver_instance_ctrl_t * p_ctrl);

static void rm_motor_180_driver_adc_sample(motor_180_driver_instance_ctrl_t * p_ctrl);

#if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT
static void     rm_motor_180_driver_pin_cfg(bsp_io_port_pin_t pin, uint32_t cfg);
static uint32_t rm_motor_180_driver_get_peripheral_cfg(bsp_io_port_pin_t pin);

#endif
void        rm_motor_180_driver_adc_trigger(timer_callback_args_t * p_args);
static bool rm_motor_180_driver_adc_sw_trigger_method_check(motor_180_driver_adc_sg_cfg_t const * p_adc_sg_cfg);

/* Modulation functions */
static void rm_motor_180_driver_mod_set_max_duty(motor_180_driver_modulation_t * p_mod, float f4_max_duty); /* PRQA S 5209 EOF # Advisory D-4.6 */
static void rm_motor_180_driver_mod_set_min_duty(motor_180_driver_modulation_t * p_mod, float f4_min_duty);

static void rm_motor_180_driver_set_uvw_duty(motor_180_driver_instance_ctrl_t * p_ctrl,
                                             float                              f_duty_u,
                                             float                              f_duty_v,
                                             float                              f_duty_w);

#if MOTOR_180_DRIVER_CFG_DT_COMPENSATION_ENABLE
static float rm_motor_180_driver_dt_comp(float f4_i_phase, float f4_dt_comp_duty, float f4_dt_comp_i_thr);

#endif

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
static fsp_err_t rm_motor_180_driver_taud3p_open(motor_180_driver_instance_ctrl_t   * p_instance_ctrl,
                                                 motor_180_driver_cfg_t const * const p_cfg);

#endif
#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
static fsp_err_t rm_motor_180_driver_tsg3_open(motor_180_driver_instance_ctrl_t   * p_instance_ctrl,
                                               motor_180_driver_cfg_t const * const p_cfg);

#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
#if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT
 #if !(BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
  #error "Unsupported MCU variant for rm_motor_180_driver: BSP_FEATURE_MOTOR_SUPPORTED_VARIANT is not defined or zero"
 #endif

static const uint32_t motor_180_driver_io_port_peri_cfg[][2] = /* PRQA S 3218 # Advisory R-8.9 */
{
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
  #if (176 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P02_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P02_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P02_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O1 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O2 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O3 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O4 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_8,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O5 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_9,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG30O6 */
    {(uint32_t) BSP_IO_PORT_P24_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #endif

  #if (0U == BSP_FEATURE_MOTOR_TAUD_THREE_PHASE_SUPPORT)

    /* No things */
  #else

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #if (516 == BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_11,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_12,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P23_PIN_13,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_12,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_13,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT6 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #endif
  #endif

    /* TSG31O1 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O2 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O3 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O4 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O5 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TSG31O6 */
    {(uint32_t) BSP_IO_PORT_P10_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT5 | (uint32_t) IOPORT_CFG_DRIVE_MEDIUM |
                 (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #endif

 #if (0x0010U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P12_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P12_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P12_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P12_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P12_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P12_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT1 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #if (292 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P14_PIN_11,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P14_PIN_12,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P14_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P14_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P14_PIN_9,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P14_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT7 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #endif

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_9,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_8,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P11_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O10 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O11 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_9,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O12 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_8,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O13 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O14 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O15 */
    {(uint32_t) BSP_IO_PORT_P22_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT4 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #endif

 #if (0x0100U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
  #if (0U == BSP_FEATURE_MOTOR_TAUD_THREE_PHASE_SUPPORT)
  #else

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P34_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P33_PIN_15,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P33_PIN_8,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P33_PIN_11,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P33_PIN_12,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P33_PIN_13,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT15 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_15,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_11,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_14,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P34_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P33_PIN_8,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #if (292 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAUD2O10 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O11 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_11,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O12 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_12,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O13 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_13,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O14 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_14,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD2O15 */
    {(uint32_t) BSP_IO_PORT_P30_PIN_15,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT16 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
   #endif
  #endif

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #endif

 #if (0x1000U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P06_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P20_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P06_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P06_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT12 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P06_PIN_8,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P06_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT12 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P20_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P06_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT12 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P06_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    {(uint32_t) BSP_IO_PORT_P20_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P20_PIN_12,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P24_PIN_10,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P20_PIN_13,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P02_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P21_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P02_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P21_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P21_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

  #if (100 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    {(uint32_t) BSP_IO_PORT_P02_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P10_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P24_PIN_13,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P10_PIN_3,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
    {(uint32_t) BSP_IO_PORT_P17_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT9 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P10_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    {(uint32_t) BSP_IO_PORT_P10_PIN_5,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WP */
    {(uint32_t) BSP_IO_PORT_P10_PIN_6,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0WN */
    {(uint32_t) BSP_IO_PORT_P10_PIN_7,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT13 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O10 */
    /* TAUD1O11 */
    /* TAUD1O12 */
    /* TAUD1O13 */
    {(uint32_t) BSP_IO_PORT_P04_PIN_4,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O14 */
    /* TAUD1O15 */
  #endif

  #if (144 < BSP_FEATURE_MOTOR_IOPORT_PIN_NUMBER)

    /* TAPA0UP */
    /* TAPA0UN */
    {(uint32_t) BSP_IO_PORT_P03_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VP */
    {(uint32_t) BSP_IO_PORT_P08_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT8 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAPA0VN */
    /* TAPA0WP */
    /* TAPA0WN */

    /* TAUD1O10 */
    /* TAUD1O11 */
    {(uint32_t) BSP_IO_PORT_P04_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O12 */
    {(uint32_t) BSP_IO_PORT_P04_PIN_0,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT10 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O13 */
    /* TAUD1O14 */
    {(uint32_t) BSP_IO_PORT_P08_PIN_1,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},

    /* TAUD1O15 */
    {(uint32_t) BSP_IO_PORT_P08_PIN_2,
     (uint32_t) ((uint32_t) IOPORT_ALT_OUT11 | (uint32_t) IOPORT_CFG_PERIPHERAL_PIN |
                 (uint32_t) IOPORT_CFG_PIPC_PERIPHERAL)},
  #endif

    {(uint32_t) 0x00000000UL,
     (uint32_t) MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE},             /* Dummy - End of table */
 #endif
};

#endif                                                                /* End of #if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_180_driver_api_t g_motor_180_driver_on_motor_180_driver = /* PRQA S 1514 # Advisory R-8.7 & Advisory R-8.9 */
{
    .open                 = &RM_MOTOR_180_DRIVER_Open,
    .close                = &RM_MOTOR_180_DRIVER_Close,
    .run                  = &RM_MOTOR_180_DRIVER_Run,
    .stop                 = &RM_MOTOR_180_DRIVER_Stop,
    .reset                = &RM_MOTOR_180_DRIVER_Reset,
    .phaseVoltageSet      = &RM_MOTOR_180_DRIVER_PhaseVoltageSet,
    .phasePatternSet      = &RM_MOTOR_180_DRIVER_PhasePatternSet,
    .currentGet           = &RM_MOTOR_180_DRIVER_CurrentGet,
    .currentOffsetCalc    = &RM_MOTOR_180_DRIVER_CurrentOffsetCalc,
    .flagCurrentOffsetGet = &RM_MOTOR_180_DRIVER_FlagCurrentOffsetGet,
    .parameterUpdate      = &RM_MOTOR_180_DRIVER_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the motor 180 driver module. Implements @ref motor_180_driver_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor 180 driver successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 * @retval FSP_ERR_TIMEOUT          ADC scan did not complete within the expected wait count.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_Open (motor_180_driver_ctrl_t * const p_ctrl, motor_180_driver_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_180_driver_extended_cfg_t const * p_extended_cfg = (motor_180_driver_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_pwm_carrier_freq > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->f_ad_resolution > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_deadtime > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_pwm_timer_freq > 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t err = FSP_SUCCESS;
    p_instance_ctrl->p_cfg = p_cfg;

    /* u4_carrier_base support setting pwm duty for TAUD3P */
    p_instance_ctrl->u4_carrier_base =
        (uint32_t) ((float) p_extended_cfg->u4_pwm_timer_freq * (float) MOTOR_180_DRIVER_KHZ_TRANS / /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
                    (float) p_extended_cfg->u4_pwm_carrier_freq * MOTOR_180_DRIVER_DEV_HALF);

    p_instance_ctrl->u4_deadtime_count = p_extended_cfg->u4_deadtime;
    p_instance_ctrl->st_modulation     = p_extended_cfg->mod_param;

    rm_motor_180_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_max_duty);
    rm_motor_180_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_min_duty);

    /* Initialize the PIC module */
    if (NULL != p_extended_cfg->p_pic_instance)
    {
        /* Capture PIC open() return and propagate failure */
        err = p_extended_cfg->p_pic_instance->p_api->open(p_extended_cfg->p_pic_instance->p_ctrl,
                                                          p_extended_cfg->p_pic_instance->p_cfg);
    }

    /* Open Three Phase output module */
#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    if (FSP_SUCCESS == err)
    {
        /* Capture TAUD3P open() return and propagate failure */
        err = rm_motor_180_driver_taud3p_open(p_instance_ctrl, p_cfg);
    }
#endif

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    if (FSP_SUCCESS == err)
    {
        /* Capture TSG3 open() return and propagate failure */
        err = rm_motor_180_driver_tsg3_open(p_instance_ctrl, p_cfg);
    }
#endif

    /* Start ADC module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_adc_instance)
        {
            adc_status_t status = {.state = ADC_STATE_SCAN_IN_PROGRESS};

            /* Capture ADC open() return */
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

            /* Guard the busy-wait with a timeout so a stuck ADC (hardware fault
             * or misconfiguration) does not hang Open() indefinitely in a blocking spin loop */

            /* Get system clock and convert Hz to MHz */
            uint64_t system_clock = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_CPU);
            system_clock = system_clock / (MOTOR_180_DRIVER_KHZ_TRANS * MOTOR_180_DRIVER_KHZ_TRANS);

            /* Total CPU cycles allowed while waiting for the ADC scan to complete */
            uint32_t u4_adc_wait_cnt =
                (uint32_t) (((float) MOTOR_180_DRIVER_KHZ_TRANS / (float) p_extended_cfg->u4_pwm_carrier_freq) * /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
                            (float) system_clock) * MOTOR_180_DRIVER_ADC_TIMEOUT_PERIODS;

            if (FSP_SUCCESS == err)
            {
                do
                {
                    p_extended_cfg->p_adc_instance->p_api->scanStatusGet(p_extended_cfg->p_adc_instance->p_ctrl,
                                                                         &status);
                    if (u4_adc_wait_cnt > MOTOR_180_DRIVER_TIMEOUT_COUNTER_CYCLE)
                    {
                        u4_adc_wait_cnt -= MOTOR_180_DRIVER_TIMEOUT_COUNTER_CYCLE;
                    }
                    else
                    {
                        u4_adc_wait_cnt = 0U;
                    }
                } while ((ADC_STATE_IDLE != status.state) && (0U != u4_adc_wait_cnt));

                if (ADC_STATE_IDLE != status.state)
                {
                    /* Clean up ALL modules opened earlier in this function
                     * before returning the error. Without this, PIC and TAUD3P/TSG3 remain
                     * open after the timeout, causing FSP_ERR_ALREADY_OPEN on the next
                     * Open() call and leaving the system in an unrecoverable state.
                     */
                    (void) g_motor_180_driver_on_motor_180_driver.close(p_instance_ctrl);

                    return FSP_ERR_TIMEOUT;
                }
            }
        }
    }

    if (FSP_SUCCESS == err)
    {
        rm_motor_180_driver_ctrl_reset(p_instance_ctrl);

        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_180_DRIVER_OPEN;
    }
    else
    {
        /* Close all modules if any module open fail */
        (void) g_motor_180_driver_on_motor_180_driver.close(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified motor 180 driver module. Implements @ref motor_180_driver_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_Close (motor_180_driver_ctrl_t * const p_ctrl)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_180_driver_cfg_t const          * p_cfg          = p_instance_ctrl->p_cfg;
    motor_180_driver_extended_cfg_t const * p_extended_cfg = (motor_180_driver_extended_cfg_t const *) p_cfg->p_extend;

    rm_motor_180_driver_ctrl_reset(p_instance_ctrl);

    fsp_err_t err = FSP_SUCCESS;

    /* Close ADC module */
    if (NULL != p_extended_cfg->p_adc_instance)
    {
        err = p_extended_cfg->p_adc_instance->p_api->close(p_extended_cfg->p_adc_instance->p_ctrl);
    }

    /* Close Timer three phase module */
#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_taud_three_phase_instance)
        {
            err = p_extended_cfg->p_taud_three_phase_instance->p_api->close(
                p_extended_cfg->p_taud_three_phase_instance->p_ctrl);
        }
    }
#endif

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_tsg3_three_phase_instance)
        {
            err = p_extended_cfg->p_tsg3_three_phase_instance->p_api->close(
                p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl);
        }
    }
#endif

    /* Close the PIC module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_pic_instance)
        {
            err = p_extended_cfg->p_pic_instance->p_api->close(p_extended_cfg->p_pic_instance->p_ctrl);
        }
    }

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_180_DRIVER_CLOSE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Run motor (Start motor rotation). Implements @ref motor_180_driver_api_t::run.
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_Run (motor_180_driver_ctrl_t * const p_ctrl)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_180_DRIVER_STATUS_ACTIVE;

    rm_motor_180_driver_ctrl_start(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_180_driver_api_t::stop.
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_Stop (motor_180_driver_ctrl_t * const p_ctrl)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_active = MOTOR_180_DRIVER_STATUS_INACTIVE;

    p_instance_ctrl->f_iu_ad = 0.0F;
    p_instance_ctrl->f_iw_ad = 0.0F;
    p_instance_ctrl->f_refu  = 0.0F;
    p_instance_ctrl->f_refv  = 0.0F;
    p_instance_ctrl->f_refw  = 0.0F;
    p_instance_ctrl->f_vu_ad = 0.0F;
    p_instance_ctrl->f_vv_ad = 0.0F;
    p_instance_ctrl->f_vw_ad = 0.0F;

    rm_motor_180_driver_ctrl_stop(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of motor 180 driver module. Implements @ref motor_180_driver_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_Reset (motor_180_driver_ctrl_t * const p_ctrl)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_180_driver_ctrl_reset(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set phase voltage data to calculate PWM duty. Implements @ref motor_180_driver_api_t::phaseVoltageSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_PhaseVoltageSet (motor_180_driver_ctrl_t * const p_ctrl,
                                               float const                     u_voltage,
                                               float const                     v_voltage,
                                               float const                     w_voltage)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_refu = u_voltage;
    p_instance_ctrl->f_refv = v_voltage;
    p_instance_ctrl->f_refw = w_voltage;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set phase voltage pattern. Implements @ref motor_180_driver_api_t::phasePatternSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Unsupported phase voltage pattern.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_PhasePatternSet (motor_180_driver_ctrl_t * const        p_ctrl,
                                               motor_180_driver_phase_pattern_t const pattern)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Only the 180 degree SPWM pattern is supported */
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_PHASE_PATTERN_SINE_ALL == pattern, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_180_driver_extended_cfg_t const * p_extended_cfg =
        (motor_180_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    three_phase_instance_t const * p_three_phase = p_extended_cfg->p_taud_three_phase_instance;
    if (NULL != p_three_phase)
    {
        three_phase_cfg_t const               * p_three_phase_cfg           = p_three_phase->p_cfg;
        taud_three_phase_extended_cfg_t const * p_taud_three_phase_extended =
            (taud_three_phase_extended_cfg_t const *) p_three_phase_cfg->p_extend;

        timer_instance_t const * p_u_phase_taud  = p_taud_three_phase_extended->p_taud_slave_pwm[0];
        timer_instance_t const * p_ub_phase_taud = p_taud_three_phase_extended->p_taud_slave_pwm[1];
        timer_instance_t const * p_v_phase_taud  = p_taud_three_phase_extended->p_taud_slave_pwm[2];
        timer_instance_t const * p_vb_phase_taud = p_taud_three_phase_extended->p_taud_slave_pwm[3];
        timer_instance_t const * p_w_phase_taud  = p_taud_three_phase_extended->p_taud_slave_pwm[4];
        timer_instance_t const * p_wb_phase_taud = p_taud_three_phase_extended->p_taud_slave_pwm[5];

        if ((NULL != p_u_phase_taud) && (NULL != p_ub_phase_taud) && (NULL != p_v_phase_taud) &&
            (NULL != p_vb_phase_taud) && (NULL != p_w_phase_taud) && (NULL != p_wb_phase_taud))
        {
            /* 180-degree SPWM: all 6 pins peripheral, bipolar sine duty - handled with early return */

            if (MOTOR_180_DRIVER_PHASE_PATTERN_SINE_ALL == pattern)
            {
                /* Switch all 6 PWM pins to peripheral mode */
                if (0U == p_instance_ctrl->u1_pins_in_peripheral_mode)
                {
                    rm_motor_180_driver_pin_cfg(p_extended_cfg->port_up, p_instance_ctrl->u4_up_peripheral_cfg);
                    rm_motor_180_driver_pin_cfg(p_extended_cfg->port_un, p_instance_ctrl->u4_un_peripheral_cfg);
                    rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vp, p_instance_ctrl->u4_vp_peripheral_cfg);
                    rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vn, p_instance_ctrl->u4_vn_peripheral_cfg);
                    rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wp, p_instance_ctrl->u4_wp_peripheral_cfg);
                    rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wn, p_instance_ctrl->u4_wn_peripheral_cfg);
                    p_instance_ctrl->u1_pins_in_peripheral_mode = 1U;
                }

                /* Compute bipolar sine duty and write to TAUD3P via set_uvw_duty() */
                if (p_instance_ctrl->f_vdc_ad > MOTOR_180_DRIVER_MIN_VDC_THRESHOLD)
                {
                    float f_neutral  = p_instance_ctrl->st_modulation.f4_neutral_duty;
                    float f_max_duty = p_instance_ctrl->st_modulation.f4_max_duty;
                    float f_min_duty = p_instance_ctrl->st_modulation.f4_min_duty;
                    float f_inv_vdc  = 1.0F / p_instance_ctrl->f_vdc_ad;

                    float f_duty_u = (p_instance_ctrl->f_refu * f_inv_vdc) + f_neutral;
                    float f_duty_v = (p_instance_ctrl->f_refv * f_inv_vdc) + f_neutral;
                    float f_duty_w = (p_instance_ctrl->f_refw * f_inv_vdc) + f_neutral;

 #if MOTOR_180_DRIVER_CFG_DT_COMPENSATION_ENABLE

                    /* Dead-time compensation by per-phase current sign (iv = -(iu + iw)) */
                    float f4_iu = p_instance_ctrl->f_iu_ad - p_instance_ctrl->f_offset_iu;
                    float f4_iw = p_instance_ctrl->f_iw_ad - p_instance_ctrl->f_offset_iw;
                    float f4_iv = -(f4_iu + f4_iw);

                    f_duty_u += rm_motor_180_driver_dt_comp(f4_iu,
                                                            p_extended_cfg->f_dt_comp_duty,
                                                            p_extended_cfg->f_dt_comp_i_thr);
                    f_duty_v += rm_motor_180_driver_dt_comp(f4_iv,
                                                            p_extended_cfg->f_dt_comp_duty,
                                                            p_extended_cfg->f_dt_comp_i_thr);
                    f_duty_w += rm_motor_180_driver_dt_comp(f4_iw,
                                                            p_extended_cfg->f_dt_comp_duty,
                                                            p_extended_cfg->f_dt_comp_i_thr);
 #endif

                    /* Clamp to valid duty range */
                    f_duty_u = (f_duty_u > f_max_duty) ? f_max_duty : ((f_duty_u < f_min_duty) ? f_min_duty : f_duty_u);
                    f_duty_v = (f_duty_v > f_max_duty) ? f_max_duty : ((f_duty_v < f_min_duty) ? f_min_duty : f_duty_v);
                    f_duty_w = (f_duty_w > f_max_duty) ? f_max_duty : ((f_duty_w < f_min_duty) ? f_min_duty : f_duty_w);

                    /* Delegate to set_uvw_duty */
                    rm_motor_180_driver_set_uvw_duty(p_instance_ctrl, f_duty_u, f_duty_v, f_duty_w);
                }

                return FSP_SUCCESS;    /* 180-degree SPWM output complete */
            }
        }
    }
#endif

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3

    /* Guard on pattern == SINE_ALL so that future non-SINE patterns are not silently converted to sinusoidal output */
    if ((MOTOR_180_DRIVER_PHASE_PATTERN_SINE_ALL == pattern) &&
        (NULL != p_extended_cfg->p_tsg3_three_phase_instance))
    {
        if (0U == p_instance_ctrl->u1_pins_in_peripheral_mode)
        {
            rm_motor_180_driver_output_pwm(p_instance_ctrl);
            p_instance_ctrl->u1_pins_in_peripheral_mode = 1U;
        }

        if (p_instance_ctrl->f_vdc_ad > MOTOR_180_DRIVER_MIN_VDC_THRESHOLD)
        {
            float f_max_duty = p_instance_ctrl->st_modulation.f4_max_duty;
            float f_min_duty = p_instance_ctrl->st_modulation.f4_min_duty;
            float f_neutral  = p_instance_ctrl->st_modulation.f4_neutral_duty;
            float f_inv_vdc  = 1.0F / p_instance_ctrl->f_vdc_ad;

            float f_duty_u = (p_instance_ctrl->f_refu * f_inv_vdc) + f_neutral;
            float f_duty_v = (p_instance_ctrl->f_refv * f_inv_vdc) + f_neutral;
            float f_duty_w = (p_instance_ctrl->f_refw * f_inv_vdc) + f_neutral;

 #if MOTOR_180_DRIVER_CFG_DT_COMPENSATION_ENABLE

            /* Dead-time compensation: add back the volt-seconds the dead-time removes, per phase,
             * according to the measured (offset-compensated) phase-current sign. iv = -(iu + iw). */
            float f4_iu = p_instance_ctrl->f_iu_ad - p_instance_ctrl->f_offset_iu;
            float f4_iw = p_instance_ctrl->f_iw_ad - p_instance_ctrl->f_offset_iw;
            float f4_iv = -(f4_iu + f4_iw);

            f_duty_u += rm_motor_180_driver_dt_comp(f4_iu,
                                                    p_extended_cfg->f_dt_comp_duty,
                                                    p_extended_cfg->f_dt_comp_i_thr);
            f_duty_v += rm_motor_180_driver_dt_comp(f4_iv,
                                                    p_extended_cfg->f_dt_comp_duty,
                                                    p_extended_cfg->f_dt_comp_i_thr);
            f_duty_w += rm_motor_180_driver_dt_comp(f4_iw,
                                                    p_extended_cfg->f_dt_comp_duty,
                                                    p_extended_cfg->f_dt_comp_i_thr);
 #endif

            /* Clamp duty to valid range */
            f_duty_u = (f_duty_u > f_max_duty) ? f_max_duty : ((f_duty_u < f_min_duty) ? f_min_duty : f_duty_u);
            f_duty_v = (f_duty_v > f_max_duty) ? f_max_duty : ((f_duty_v < f_min_duty) ? f_min_duty : f_duty_v);
            f_duty_w = (f_duty_w > f_max_duty) ? f_max_duty : ((f_duty_w < f_min_duty) ? f_min_duty : f_duty_w);

            rm_motor_180_driver_set_uvw_duty(p_instance_ctrl, f_duty_u, f_duty_v, f_duty_w);
        }
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get calculated phase current, Vdc & Va_max data. Implements @ref motor_180_driver_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_CurrentGet (motor_180_driver_ctrl_t * const           p_ctrl,           /* PRQA S 3673 EOF # Advisory R-8.13 */
                                          motor_180_driver_current_status_t * const p_current_status)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_180_DRIVER_ERROR_RETURN(NULL != p_current_status, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_current_status->iu  = p_instance_ctrl->f_iu_ad - p_instance_ctrl->f_offset_iu;
    p_current_status->iw  = p_instance_ctrl->f_iw_ad - p_instance_ctrl->f_offset_iw;
    p_current_status->iv  = -(p_current_status->iu + p_current_status->iw);
    p_current_status->vdc = p_instance_ctrl->f_vdc_ad;

    if (MOTOR_180_DRIVER_STATUS_ACTIVE == p_instance_ctrl->u1_active)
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
 * @brief Current offset detection. Implements @ref motor_180_driver_api_t::currentOffsetCalc
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_CurrentOffsetCalc (motor_180_driver_ctrl_t * const p_ctrl)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_180_driver_extended_cfg_t const * p_extended_cfg =
        (motor_180_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_offset_calc_count != 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Measure current A/D offset */
    uint32_t u4_temp_offset_count = p_extended_cfg->u4_offset_calc_count;

    if (MOTOR_180_DRIVER_FLAG_OFFSET_CALC_CLEAR == p_instance_ctrl->u1_flag_offset_calc)
    {
        if (0U == p_instance_ctrl->u4_offset_calc_times)
        {
            /* Output neutral PWM - switch pins to peripheral mode ONCE */
            rm_motor_180_driver_set_uvw_duty(p_instance_ctrl,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty);
            rm_motor_180_driver_output_pwm(p_instance_ctrl);
        }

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

            p_instance_ctrl->u4_offset_calc_times = 0;

            if (MOTOR_180_DRIVER_TYPE_SENSORLESS == p_extended_cfg->motor_180_type)
            {
                p_instance_ctrl->u1_flag_offset_calc = MOTOR_180_DRIVER_FLAG_OFFSET_CALC_OFF_FINISH;
                rm_motor_180_driver_ctrl_start(p_instance_ctrl);
            }
            else
            {
                p_instance_ctrl->u1_flag_offset_calc = MOTOR_180_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH;
            }
        }
    }
    else if (MOTOR_180_DRIVER_FLAG_OFFSET_CALC_OFF_FINISH == p_instance_ctrl->u1_flag_offset_calc)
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
            p_instance_ctrl->u1_flag_offset_calc = MOTOR_180_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH;

            p_instance_ctrl->f_offset_vu = p_instance_ctrl->f_sum_vu_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_vv = p_instance_ctrl->f_sum_vv_ad / (float) u4_temp_offset_count;
            p_instance_ctrl->f_offset_vw = p_instance_ctrl->f_sum_vw_ad / (float) u4_temp_offset_count;

            if (MOTOR_180_DRIVER_TYPE_SENSORLESS == p_extended_cfg->motor_180_type)
            {
                rm_motor_180_driver_ctrl_stop(p_instance_ctrl);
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
 * @brief Get the flag of finish current offset detection. Implements @ref motor_180_driver_api_t::flagCurrentOffsetGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_FlagCurrentOffsetGet (motor_180_driver_ctrl_t * const             p_ctrl,
                                                    motor_180_driver_flag_offset_calc_t * const p_flag_offset)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_180_DRIVER_ERROR_RETURN(NULL != p_flag_offset, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_flag_offset = p_instance_ctrl->u1_flag_offset_calc;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of 180 driver module. Implements @ref motor_180_driver_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_DRIVER_ParameterUpdate (motor_180_driver_ctrl_t * const      p_ctrl,
                                               motor_180_driver_cfg_t const * const p_cfg)
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_180_DRIVER_ERROR_RETURN(MOTOR_180_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_180_driver_extended_cfg_t const * p_extended_cfg = (motor_180_driver_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_180_DRIVER_CFG_PARAM_CHECKING_ENABLE
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_pwm_carrier_freq > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->f_ad_resolution > 0.0F, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_deadtime > 0U, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_DRIVER_ERROR_RETURN(p_extended_cfg->u4_pwm_timer_freq > 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    /* u4_carrier_base support setting pwm duty for TAUD3P */
    p_instance_ctrl->u4_carrier_base =
        (uint32_t) ((float) p_extended_cfg->u4_pwm_timer_freq * (float) MOTOR_180_DRIVER_KHZ_TRANS / /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
                    (float) p_extended_cfg->u4_pwm_carrier_freq * MOTOR_180_DRIVER_DEV_HALF);
    p_instance_ctrl->u4_deadtime_count = p_extended_cfg->u4_deadtime;

    p_instance_ctrl->st_modulation = p_extended_cfg->mod_param;
    rm_motor_180_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_max_duty);
    rm_motor_180_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_min_duty);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_DRIVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_ctrl_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_ctrl_reset (motor_180_driver_instance_ctrl_t * p_ctrl)
{
    rm_motor_180_driver_ctrl_stop(p_ctrl);

    p_ctrl->u1_active = MOTOR_180_DRIVER_STATUS_INACTIVE;

    p_ctrl->f_iu_ad  = 0.0F;
    p_ctrl->f_iw_ad  = 0.0F;
    p_ctrl->f_vdc_ad = 0.0F;
    p_ctrl->f_refu   = 0.0F;
    p_ctrl->f_refv   = 0.0F;
    p_ctrl->f_refw   = 0.0F;
    p_ctrl->f_vu_ad  = 0.0F;
    p_ctrl->f_vv_ad  = 0.0F;
    p_ctrl->f_vw_ad  = 0.0F;

    p_ctrl->u1_flag_offset_calc  = MOTOR_180_DRIVER_FLAG_OFFSET_CALC_CLEAR;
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

    p_ctrl->u1_pins_in_peripheral_mode = 0U;
}                                      /* End of function rm_motor_180_driver_ctrl_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_output_pwm
 * Description   : PWM output start as Peripheral function for motor control
 * Arguments     : p_ctrl - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_output_pwm (motor_180_driver_instance_ctrl_t * p_ctrl)
{
    motor_180_driver_extended_cfg_t const * p_extended_cfg =
        (motor_180_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    /* TSG3 on non-U2Ax MCU: activate output via TSG3 enable API */
    if (NULL != p_tsg3_instance)
    {
        p_tsg3_instance->p_api->enable(p_tsg3_instance->p_ctrl);
    }
#endif

#if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT

    /* TAUD3P or U2Ax+TSG3: activate output by switching pins to peripheral mode */
    if ((0U != p_ctrl->u4_up_peripheral_cfg) && (0U != (uint32_t) p_extended_cfg->port_up))
    {
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_up, p_ctrl->u4_up_peripheral_cfg);
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_un, p_ctrl->u4_un_peripheral_cfg);
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vp, p_ctrl->u4_vp_peripheral_cfg);
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vn, p_ctrl->u4_vn_peripheral_cfg);
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wp, p_ctrl->u4_wp_peripheral_cfg);
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wn, p_ctrl->u4_wn_peripheral_cfg);
    }
#endif
}                                      /* End of function rm_motor_180_driver_output_pwm() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_ctrl_start
 * Description   : PWM output enable as GPIO active configuration for motor control start
 * Arguments     : p_ctrl - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_ctrl_start (motor_180_driver_instance_ctrl_t * p_ctrl)
{
    motor_180_driver_extended_cfg_t const * p_extended_cfg =
        (motor_180_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    /* Set all phase duty to neutral before enabling output */
    rm_motor_180_driver_set_uvw_duty(p_ctrl,
                                     p_ctrl->st_modulation.f4_neutral_duty,
                                     p_ctrl->st_modulation.f4_neutral_duty,
                                     p_ctrl->st_modulation.f4_neutral_duty);

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    /* TSG3 on non-U2Ax MCU: activate output via TSG3 enable API */
    if (NULL != p_tsg3_instance)
    {
        p_tsg3_instance->p_api->enable(p_tsg3_instance->p_ctrl);
    }
#endif

#if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT

    /* TAUD3P or U2Ax+TSG3: activate output by switching pins to GPIO output-low / output-high */
    if ((0U != p_ctrl->u4_up_peripheral_cfg) && (0U != (uint32_t) p_extended_cfg->port_up))
    {
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_180_DRIVER_GENERAL_IO_PORT_L); /* Up = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_180_DRIVER_GENERAL_IO_PORT_H); /* Un = "H" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_180_DRIVER_GENERAL_IO_PORT_L); /* Vp = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_180_DRIVER_GENERAL_IO_PORT_H); /* Vn = "H" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_180_DRIVER_GENERAL_IO_PORT_L); /* Wp = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_180_DRIVER_GENERAL_IO_PORT_H); /* Wn = "H" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
    }
#endif
}                                                                                                 /* End of function rm_motor_180_driver_ctrl_start() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_ctrl_stop
 * Description   : PWM output disable as GPIO low level configuration for motor control stop
 * Arguments     : p_ctrl - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_ctrl_stop (motor_180_driver_instance_ctrl_t * p_ctrl)
{
    motor_180_driver_extended_cfg_t const * p_extended_cfg =
        (motor_180_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    /* TSG3 on non-U2Ax MCU: activate output via TSG3 disable API */
    if (NULL != p_tsg3_instance)
    {
        p_tsg3_instance->p_api->disable(p_tsg3_instance->p_ctrl);
        p_ctrl->u1_pins_in_peripheral_mode = 0U;
    }
#endif

#if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT

    /* TAUD3P or U2Ax+TSG3: deactivate output by switching pins to high-impedance input */
    if ((0U != p_ctrl->u4_up_peripheral_cfg) && (0U != (uint32_t) p_extended_cfg->port_up))
    {
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_up, MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Up = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_un, MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Un = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vp, MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Vp = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_vn, MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Vn = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wp, MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Wp = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        rm_motor_180_driver_pin_cfg(p_extended_cfg->port_wn, MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE); /* Wn = "L" */ /* PRQA S 4522 # DP_MSR_R-10.1_UC1 */
        p_ctrl->u1_pins_in_peripheral_mode = 0U;
    }
#endif
}                                                                                                      /* End of function rm_motor_180_driver_ctrl_stop() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_set_uvw_duty
 * Description   : PWM duty setting
 * Arguments     : p_instance - Pointer to motor 180 driver instance
 *                 f_duty_u - The duty cycle of Phase-U (0.0 - 1.0)
 *                 f_duty_v - The duty cycle of Phase-V (0.0 - 1.0)
 *                 f_duty_w - The duty cycle of Phase-W (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_set_uvw_duty (motor_180_driver_instance_ctrl_t * p_ctrl,
                                              float                              f_duty_u,
                                              float                              f_duty_v,
                                              float                              f_duty_w)
{
    motor_180_driver_extended_cfg_t const * p_extended_cfg =
        (motor_180_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    uint32_t u4_count_u = 0U;
    uint32_t u4_count_v = 0U;
    uint32_t u4_count_w = 0U;

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3
    timer_instance_t const * p_tsg3_three_phase = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_three_phase)
    {
        tsg3_extended_cfg_t const * p_tsg3_extend = (tsg3_extended_cfg_t const *) p_tsg3_three_phase->p_cfg->p_extend;

        /* Covert to duty raw counts for TSG3 three-phase */
        float const f4_period_counts    = (float) p_tsg3_extend->period_counts;
        float const f4_deadtime_forward = (float) p_tsg3_extend->deadtime_forward;
        float const f4_deadtime_reverse = (float) p_tsg3_extend->deadtime_reverse;
        float const f4_period_total     = f4_period_counts + f4_deadtime_forward + f4_deadtime_reverse;

        u4_count_u = (uint32_t) ((1.0F - f_duty_u) * f4_period_total);                                     /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
        u4_count_v = (uint32_t) ((1.0F - f_duty_v) * f4_period_total);                                     /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
        u4_count_w = (uint32_t) ((1.0F - f_duty_w) * f4_period_total);                                     /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */

        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_count_v, TSG3_PWM_PHASE_V); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_count_w, TSG3_PWM_PHASE_W); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_count_u, TSG3_PWM_PHASE_U); /* PRQA S 4424 # DP_MSR_R-10.3_UC1 */
    }
#endif
#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P
    three_phase_instance_t const * p_three_phase = p_extended_cfg->p_taud_three_phase_instance;

    three_phase_duty_cycle_t temp_duty;

    u4_count_u = (uint32_t) (f_duty_u * 100.0F); /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
    u4_count_v = (uint32_t) (f_duty_v * 100.0F); /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */
    u4_count_w = (uint32_t) (f_duty_w * 100.0F); /* PRQA S 4395 # DP_MSR_R-10.8_UC1 */

    temp_duty.duty[0] = u4_count_u;
    temp_duty.duty[1] = u4_count_v;
    temp_duty.duty[2] = u4_count_w;

    if (NULL != p_three_phase)
    {
        p_three_phase->p_api->dutyCycleSet(p_three_phase->p_ctrl, &temp_duty);
    }
#endif
}                                      /* End of function rm_motor_180_driver_set_uvw_duty() */

#if MOTOR_180_DRIVER_CFG_DT_COMPENSATION_ENABLE

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_dt_comp
 * Description   : Dead-time compensation duty offset for one phase, from its current.
 *                 Returns sign(i)*dt_comp_duty, but with a LINEAR region of width +/-dt_comp_i_thr
 *                 through zero instead of a hard sign step - this avoids the comp toggling (and the
 *                 audible/torque noise it would create) when the phase current is near zero-crossing.
 * Arguments     : f4_i_phase - measured (offset-compensated) phase current [A]
 * Return Value  : duty offset to ADD to the phase duty [-dt_comp_duty .. +dt_comp_duty]
 **********************************************************************************************************************/
static float rm_motor_180_driver_dt_comp (float f4_i_phase, float f4_dt_comp_duty, float f4_dt_comp_i_thr)
{
    /* Guard against division by zero if threshold is misconfigured */
    if (f4_dt_comp_i_thr < 0.001F)
    {
        return 0.0F;
    }

    float f4_ratio = f4_i_phase / f4_dt_comp_i_thr;

    if (f4_ratio > 1.0F)
    {
        f4_ratio = 1.0F;
    }
    else if (f4_ratio < -1.0F)
    {
        f4_ratio = -1.0F;
    }
    else
    {
        /* linear region near zero current */
    }

    return f4_dt_comp_duty * f4_ratio;
}                                      /* End of function rm_motor_180_driver_dt_comp() */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_adc_sample
 * Description   : Get Iu/Iw & Vdc process
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_adc_sample (motor_180_driver_instance_ctrl_t * p_ctrl)
{
    motor_180_driver_cfg_t const          * p_cfg        = p_ctrl->p_cfg;
    motor_180_driver_extended_cfg_t const * p_extend_cfg = (motor_180_driver_extended_cfg_t const *) p_cfg->p_extend;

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

    /* Phase-voltage feedback uses the same ADC divider/full-scale as Vdc on this hardware,
     * so f_vdc_range is intentionally reused for vu/vv/vw scaling. */
    p_ctrl->f_vu_ad = (float) u2_addata[3] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                      p_extend_cfg->f_ad_voltage_conversion;
    p_ctrl->f_vv_ad = (float) u2_addata[4] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                      p_extend_cfg->f_ad_voltage_conversion;
    p_ctrl->f_vw_ad = (float) u2_addata[5] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                      p_extend_cfg->f_ad_voltage_conversion;
}                                      /* End of function rm_motor_180_driver_adc_sample() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_mod_set_max_duty
 * Description   : Sets the maximum duty cycle
 * Arguments     : p_mod - Pointer to the modulation data structure
 *                 f4_max_duty - Maximum duty cycle to set
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_mod_set_max_duty (motor_180_driver_modulation_t * p_mod, float f4_max_duty)
{
    if ((NULL != p_mod) && ((f4_max_duty > 0.0F) && (f4_max_duty <= 1.0F)))
    {
        p_mod->f4_max_duty     = f4_max_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * MOTOR_180_DRIVER_DEV_HALF;
    }
}                                      /* End of function rm_motor_180_driver_mod_set_max_duty() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_mod_set_min_duty
 * Description   : Sets the minimum duty cycle
 * Arguments     : p_mod - Pointer to the modulation data structure
 *                 f4_min_duty - Minimum duty cycle to set
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_mod_set_min_duty (motor_180_driver_modulation_t * p_mod, float f4_min_duty)
{
    /* Guard that min_duty < max_duty so neutral_duty stays valid.
     * Without this check, setting min >= max would produce a neutral_duty >= max_duty,
     * and the duty clamping in PhasePatternSet would force all duties to max, preventing
     * any sinusoidal modulation. */
    if ((NULL != p_mod) && (f4_min_duty > 0.0F) && (f4_min_duty < p_mod->f4_max_duty))
    {
        p_mod->f4_min_duty     = f4_min_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * MOTOR_180_DRIVER_DEV_HALF;
    }
}                                      /* End of function rm_motor_180_driver_mod_set_min_duty() */

#if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_pin_cfg
 * Description   : Configure a pin
 * Arguments     : pin - The pin
 *                 cfg - Configuration for the pin (PCRm_n register setting)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_driver_pin_cfg (bsp_io_port_pin_t pin, uint32_t cfg)
{
    uint32_t port = (uint32_t) pin & MOTOR_180_DRIVER_IO_PORT_MASK;

    R_BSP_PinAccessEnable();
    R_BSP_PortWriteEnable((bsp_io_port_t) port);  /* PRQA S 4342 # Advisory R-10.5 */

    R_BSP_PinCfg(pin, cfg);

    R_BSP_PortWriteDisable((bsp_io_port_t) port); /* PRQA S 4342 # Advisory R-10.5 */
    R_BSP_PinAccessDisable();
}                                                 /* End of function rm_motor_180_driver_pin_cfg() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_get_peripheral_cfg
 * Description   : Get peripheral configuration for specific pin from lookup table
 * Arguments     : pin - The pin to look up
 * Return Value  : Peripheral configuration value, or 0 if pin not found (indicates configuration error)
 **********************************************************************************************************************/
static uint32_t rm_motor_180_driver_get_peripheral_cfg (bsp_io_port_pin_t pin)
{
    uint32_t peripheral_cfg = 0U;
    uint32_t index          = 0U;

    /* Search for matching pin in the configuration table */
    while ((motor_180_driver_io_port_peri_cfg[index][0] != 0U) ||
           (motor_180_driver_io_port_peri_cfg[index][1] != MOTOR_180_DRIVER_IO_PORT_OUTPUT_DISABLE))
    {
        if ((bsp_io_port_pin_t) motor_180_driver_io_port_peri_cfg[index][0] == pin) /* PRQA S 4342 # Advisory R-10.5 */
        {
            peripheral_cfg = motor_180_driver_io_port_peri_cfg[index][1];
            break;
        }

        index++;
    }

    return peripheral_cfg;
}                                      /* End of function rm_motor_180_driver_get_peripheral_cfg() */

#endif                                 /* End of #if MOTOR_180_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_adc_sw_trigger_method_check
 * Description   : Checking if ADC is triggered by software.
 * Arguments     : p_adc_sg_cfg - The pointer to scan groups of ADC
 * Return Value  : ADC software trigger information.
 **********************************************************************************************************************/
static bool rm_motor_180_driver_adc_sw_trigger_method_check (motor_180_driver_adc_sg_cfg_t const * p_adc_sg_cfg)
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

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_taud3p_open
 * Description   : Open operation of TAUD3P module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : error propagated from the underlying driver instances.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_180_driver_taud3p_open (motor_180_driver_instance_ctrl_t   * p_instance_ctrl,
                                                  motor_180_driver_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_driver_extended_cfg_t const * p_extended_cfg = (motor_180_driver_extended_cfg_t const *) p_cfg->p_extend;
    adc_instance_t const                * p_adc_inst       = p_extended_cfg->p_adc_instance;
    motor_180_driver_adc_sg_cfg_t const * p_adc_sg_cfg     =
        (motor_180_driver_adc_sg_cfg_t const *) p_adc_inst->p_scan_group_cfg;

    three_phase_instance_t const * p_three_phase = p_extended_cfg->p_taud_three_phase_instance;

    /* TAUD three phase module */
    if (NULL != p_three_phase)
    {
        taud_three_phase_extended_cfg_t const * p_taud_three_phase_extended =
            (taud_three_phase_extended_cfg_t const *) p_three_phase->p_cfg->p_extend;

        /* Call Open API of TAUD Three Phase */
        /* Capture open() return and propagate failure */
        err = p_three_phase->p_api->open(p_three_phase->p_ctrl, p_three_phase->p_cfg);

        if (FSP_SUCCESS == err)
        {
            /* Get motor pin peripheral configuration from table */
            p_instance_ctrl->u4_up_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_up);
            p_instance_ctrl->u4_un_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_un);
            p_instance_ctrl->u4_vp_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_vp);
            p_instance_ctrl->u4_vn_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_vn);
            p_instance_ctrl->u4_wp_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_wp);
            p_instance_ctrl->u4_wn_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_wn);

            /* Return an error if a configured motor output pin has no peripheral mapping. */
            MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_up) ||
                                          (0U != p_instance_ctrl->u4_up_peripheral_cfg),
                                          FSP_ERR_INVALID_ARGUMENT);
            MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_un) ||
                                          (0U != p_instance_ctrl->u4_un_peripheral_cfg),
                                          FSP_ERR_INVALID_ARGUMENT);
            MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vp) ||
                                          (0U != p_instance_ctrl->u4_vp_peripheral_cfg),
                                          FSP_ERR_INVALID_ARGUMENT);
            MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vn) ||
                                          (0U != p_instance_ctrl->u4_vn_peripheral_cfg),
                                          FSP_ERR_INVALID_ARGUMENT);
            MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wp) ||
                                          (0U != p_instance_ctrl->u4_wp_peripheral_cfg),
                                          FSP_ERR_INVALID_ARGUMENT);
            MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wn) ||
                                          (0U != p_instance_ctrl->u4_wn_peripheral_cfg),
                                          FSP_ERR_INVALID_ARGUMENT);

            if (NULL != p_extended_cfg->p_adc_instance)
            {
                /* Check if trigger ADC by hardware or software */
                bool adc_sw_trigger_method_check = rm_motor_180_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

                if (adc_sw_trigger_method_check)
                {
                    /* Set callback function for peak/trough interrupt if trigger ADC by software */
                    err = p_taud_three_phase_extended->p_tapa_taud->p_api->callbackSet(
                        p_taud_three_phase_extended->p_tapa_taud->p_ctrl,
                        &rm_motor_180_driver_adc_trigger,
                        p_instance_ctrl,
                        &(p_instance_ctrl->timer_callback_args));
                }
            }
        }

        if (FSP_SUCCESS == err)
        {
            rm_motor_180_driver_ctrl_stop(p_instance_ctrl);

            /* Call Start API of Three Phase output module */
            err = p_three_phase->p_api->start(p_three_phase->p_ctrl);
        }
    }

    return err;
}                                      /* End of function rm_motor_180_driver_taud3p_open() */

#endif                                 /* End of #if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P */

#if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_tsg3_open
 * Description   : Open operation with TSG3 module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : error propagated from the underlying driver instances.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_180_driver_tsg3_open (motor_180_driver_instance_ctrl_t   * p_instance_ctrl,
                                                motor_180_driver_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_180_driver_extended_cfg_t const * p_extended_cfg  = (motor_180_driver_extended_cfg_t const *) p_cfg->p_extend;
    timer_instance_t const                * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_instance)
    {
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)

        /* Get motor pin peripheral configuration from table */
        p_instance_ctrl->u4_up_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_up);
        p_instance_ctrl->u4_un_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_un);
        p_instance_ctrl->u4_vp_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_vp);
        p_instance_ctrl->u4_vn_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_vn);
        p_instance_ctrl->u4_wp_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_wp);
        p_instance_ctrl->u4_wn_peripheral_cfg = rm_motor_180_driver_get_peripheral_cfg(p_extended_cfg->port_wn);

        /* Return an error if a configured motor output pin has no peripheral mapping. */
        MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_up) ||
                                      (0U != p_instance_ctrl->u4_up_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_un) ||
                                      (0U != p_instance_ctrl->u4_un_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vp) ||
                                      (0U != p_instance_ctrl->u4_vp_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_vn) ||
                                      (0U != p_instance_ctrl->u4_vn_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wp) ||
                                      (0U != p_instance_ctrl->u4_wp_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
        MOTOR_180_DRIVER_ERROR_RETURN((0U == (uint32_t) p_extended_cfg->port_wn) ||
                                      (0U != p_instance_ctrl->u4_wn_peripheral_cfg),
                                      FSP_ERR_INVALID_ARGUMENT);
 #endif

        /* Capture open() return and propagate failure */
        err = p_tsg3_instance->p_api->open(p_tsg3_instance->p_ctrl, p_tsg3_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            if (NULL != p_extended_cfg->p_adc_instance)
            {
                motor_180_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
                    (motor_180_driver_adc_sg_cfg_t const *) p_extended_cfg->p_adc_instance->p_scan_group_cfg;

                /* Check if trigger ADC by hardware or software */
                bool adc_sw_trigger_method_check = rm_motor_180_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

                if (adc_sw_trigger_method_check)
                {
                    /* Set callback function for TSG3 peak/valley interrupt if trigger ADC by software */
                    err = p_tsg3_instance->p_api->callbackSet(p_tsg3_instance->p_ctrl,
                                                              &rm_motor_180_driver_adc_trigger,
                                                              p_instance_ctrl,
                                                              &(p_instance_ctrl->timer_callback_args));
                }
            }
        }

        if (FSP_SUCCESS == err)
        {
            rm_motor_180_driver_ctrl_stop(p_instance_ctrl);

            /* Call Start API of Three Phase output module */
            err = p_tsg3_instance->p_api->start(p_tsg3_instance->p_ctrl);
        }
    }

    return err;
}                                      /* End of function rm_motor_180_driver_tsg3_open() */

#endif                                 /* End of #if MOTOR_180_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_adc_trigger
 * Description   : Cyclic trigger for adc scan (Call at peak or trough interrupt)
 * Arguments     : p_args - The pointer to arguments peak/trough interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_driver_adc_trigger (timer_callback_args_t * p_args)
{
    motor_180_driver_instance_ctrl_t const * p_180_driver_instance =
        (motor_180_driver_instance_ctrl_t const *) p_args->p_context;

    FSP_PARAMETER_NOT_USED(p_args);

    if (MOTOR_180_DRIVER_OPEN == p_180_driver_instance->open)
    {
        motor_180_driver_cfg_t const          * p_180_driver_cfg    = p_180_driver_instance->p_cfg;
        motor_180_driver_extended_cfg_t const * p_180_driver_extend =
            (motor_180_driver_extended_cfg_t const *) p_180_driver_cfg->p_extend;

        motor_180_driver_adc_sg_status_t sg_status      = ADC_SG_STATUS_ACTIVE;                              /* PRQA S 4342 # Advisory R-10.5 */
        adc_instance_t const           * p_adc_instance = p_180_driver_extend->p_adc_instance;

        /* Start ADC Scan group by SW scan */
        (void) R_ADC_ScanGroupStatusGet(p_adc_instance->p_ctrl, p_180_driver_extend->adc_group, &sg_status); /* PRQA S 3469 # Advisory D-4.9 */

        /* If last scan request is stuck, abort it to start new scan */
        if (sg_status == ADC_SG_STATUS_ACTIVE)                                                               /* PRQA S 4342 # Advisory R-10.5 */
        {
            /* Stop if any ADC Scan group is stuck or pending to start new scan request */
            (void) R_ADC_ScanGroupStop(p_adc_instance->p_ctrl, p_180_driver_extend->adc_group);              /* PRQA S 3469 # Advisory D-4.9 */
        }

        p_adc_instance->p_api->scanGroupStart(p_adc_instance->p_ctrl, p_180_driver_extend->adc_group);
    }
}                                                              /* End of function rm_motor_180_driver_adc_trigger() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_driver_cyclic
 * Description   : Cyclic process for driver access (Call at A/D conversion finish interrupt)
 * Arguments     : p_args - The pointer to arguments of A/D conversion finish interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_driver_cyclic (adc_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_180_driver_instance_ctrl_t * p_instance_ctrl = (motor_180_driver_instance_ctrl_t *) p_args->p_context;
    motor_180_driver_callback_args_t   temp_args_t;

    /* Guard against ISR firing after Close() */
    if (MOTOR_180_DRIVER_OPEN != p_instance_ctrl->open)
    {
        return;
    }

    /* Get A/D converted data (Phase current & main line voltage) */
    rm_motor_180_driver_adc_sample(p_instance_ctrl);

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_DRIVER_EVENT_FORWARD;
        temp_args_t.p_context = p_instance_ctrl->p_cfg->p_context;
        (p_instance_ctrl->p_cfg->p_callback)(&temp_args_t);
    }

    if (NULL != p_instance_ctrl->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_DRIVER_EVENT_180_CONTROL;
        temp_args_t.p_context = p_instance_ctrl->p_cfg->p_context;
        (p_instance_ctrl->p_cfg->p_callback)(&temp_args_t);
    }

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_DRIVER_EVENT_BACKWARD;
        temp_args_t.p_context = p_instance_ctrl->p_cfg->p_context;
        (p_instance_ctrl->p_cfg->p_callback)(&temp_args_t);
    }
}                                      /* End of function rm_motor_180_driver_cyclic() */
