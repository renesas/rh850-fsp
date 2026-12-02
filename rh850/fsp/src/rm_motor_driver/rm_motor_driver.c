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
#include "rm_motor_driver.h"           /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#ifndef MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
 #define MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE       (0)
#endif

/* "MDRA" in ASCII, used to determine if channel is open */
#define MOTOR_DRIVER_OPEN                             (0X4D445241U)
#define MOTOR_DRIVER_CLOSE                            (0U)

#define MOTOR_DRIVER_FLG_CLR                          (0U)    /* For flag clear */
#define MOTOR_DRIVER_FLG_SET                          (1U)    /* For flag set */

#define MOTOR_DRIVER_KHZ_TRANS                        (1000U) /* x1000 */

#define MOTOR_DRIVER_DEF_HALF                         (0.5F)
#define MOTOR_DRIVER_MULTIPLE_TWO                     (2.0F)

#define MOTOR_DRIVER_TSG3_VALID_COMPARE_VALUE_MASK    (0x3FFFEU) /* PRQA S 1534 EOF # Advisory R-2.5 */

/* Select SVPWM as default method when MOD_METHOD is undefined */
#define MOTOR_DRIVER_METHOD_SPWM                      (0U)       /* Sinusoidal pulse-width-modulation */
#define MOTOR_DRIVER_METHOD_SVPWM                     (1U)       /* Space vector pulse-width-modulation */
#define MOTOR_DRIVER_SATFLAG_BITU                     (1U << 0U) /* Saturation flag bit for U phase */
#define MOTOR_DRIVER_SATFLAG_BITV                     (1U << 1U) /* Saturation flag bit for V phase */
#define MOTOR_DRIVER_SATFLAG_BITW                     (1U << 2U) /* Saturation flag bit for W phase */

/*
 * Vamax in this module is calculated by the following equation
 *   SVPWM :  Vdc * (MOD_VDC_TO_VAMAX_MULT) * (Max duty - Min duty) * (MOD_SVPWM_MULT)
 *   SPWM  :  Vdc * (MOD_VDC_TO_VAMAX_MULT) * (Max duty - Min duty)
 */
#define MOTOR_DRIVER_VDC_TO_VAMAX_MULT                (0.6124F)  /* The basic coefficient used to convert Vdc to Vamax, sqrt(3/2) / 2 */
#define MOTOR_DRIVER_SVPWM_MULT                       (1.155F)   /* The usable voltage is multiplied by sqrt(4/3) when using SVPWM */

#ifndef MOTOR_DRIVER_ERROR_RETURN
 #define MOTOR_DRIVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)
 #define MOTOR_DRIVER_IO_PORT_MASK              (BSP_IO_PORT_GROUP_MASK | BSP_IO_PORT_TYPE_MASK | BSP_IO_PORT_PWE_MASK)

 #define MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE    ((uint32_t) IOPORT_CFG_PORT_DIRECTION_INPUT)
 #define MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE     (~(uint32_t) IOPORT_CFG_PORT_DIRECTION_INPUT)

/* Mask for pin to operate as a GPIO pin */
 #define MOTOR_DRIVER_IO_PORT_GPIO_MASK         (~(uint32_t) IOPORT_CFG_PERIPHERAL_PIN)
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Migrate ADCK and ADCJ to be generic ADC that Motor Driver uses */
#if (1U == BSP_FEATURE_ADCJ_HWIP_SUPPORT)
typedef adcj_sg_status_t motor_driver_adc_sg_status_t;
typedef adcj_sg_cfg_t    motor_driver_adc_sg_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCJ_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3469, 3472 # Advisory D-4.9, Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCJ_ScanGroupStop(__VA_ARGS__)      /* PRQA S 3469, 3472 # Advisory D-4.9, Advisory D-4.9 */

 #define ADC_NUMBER_OF_SG            (ADCJ_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCJ_SG_TRIGGER_METHOD_SW)
#endif
#if (1U == BSP_FEATURE_ADCK_HWIP_SUPPORT)
typedef adck_sg_status_t motor_driver_adc_sg_status_t;
typedef adck_sg_cfg_t    motor_driver_adc_sg_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCK_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3469, 3472 # Advisory D-4.9, Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCK_ScanGroupStop(__VA_ARGS__)      /* PRQA S 3469, 3472 # Advisory D-4.9, Advisory D-4.9 */

 #define ADC_NUMBER_OF_SG            (ADCK_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCK_SG_TRIGGER_METHOD_SW)
#endif

/** The status of scan group in ADC */
#define ADC_SG_STATUS_ACTIVE         ((motor_driver_adc_sg_status_t) 1U) ///< Scan group is in active state

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void        rm_motor_driver_cyclic(adc_callback_args_t * p_args);
void        rm_motor_driver_adc_trigger(timer_callback_args_t * p_args);
static bool rm_motor_driver_adc_sw_trigger_method_check(motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg);

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
static fsp_err_t rm_motor_driver_tsg3_open(motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                           motor_driver_cfg_t const * const     p_cfg);

#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P)
static fsp_err_t rm_motor_driver_taud3p_open(motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                             motor_driver_cfg_t const * const     p_cfg);

#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
static fsp_err_t rm_motor_driver_adc_sw_trigger_callback_set(motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                             motor_driver_adc_sg_cfg_t const    * p_adc_sg_cfg,
                                                             timer_instance_t const             * p_timer_instance);

static fsp_err_t rm_motor_driver_gtm_open(motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                          motor_driver_cfg_t const * const     p_cfg);

#endif

static fsp_err_t rm_motor_driver_adc_open(motor_driver_cfg_t const * const p_cfg);

static fsp_err_t rm_motor_driver_adc_close(motor_driver_instance_ctrl_t * const p_instance_ctrl);

static void rm_motor_driver_reset(motor_driver_instance_ctrl_t * const p_ctrl);         /* PRQA S 1710 # Advisory D-4.5 */

static void rm_motor_driver_set_uvw_duty(motor_driver_instance_ctrl_t * const p_ctrl,
                                         float                                f_duty_u, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                         float                                f_duty_v,
                                         float                                f_duty_w);

static void rm_motor_driver_current_get(motor_driver_instance_ctrl_t * const p_ctrl);   /* PRQA S 1710 # Advisory D-4.5 */
static void rm_motor_driver_modulation(motor_driver_instance_ctrl_t * const p_ctrl);

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
void        rm_motor_driver_1shunt_adc_get(adc_callback_args_t * p_args);
void        rm_motor_driver_1shunt_adc_measurement_cyclic(timer_callback_args_t * p_args);
void        rm_motor_driver_1shunt_cyclic(motor_driver_instance_ctrl_t * const p_instance);
static void rm_motor_driver_1shunt_current_get(motor_driver_instance_ctrl_t * const p_ctrl);
static void rm_motor_driver_1shunt_modulation(motor_driver_instance_ctrl_t * const p_ctrl);

#endif

#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)
static void rm_motor_driver_pin_cfg(bsp_io_port_pin_t pin, uint32_t cfg);
static void rm_motor_driver_get_pin_peripheral_cfg(bsp_io_port_pin_t pin, uint32_t * cfg);

static void rm_motor_driver_io_output_config(motor_driver_instance_ctrl_t * const p_ctrl, bool en_flag);

#endif
static void rm_motor_driver_output_enable(motor_driver_instance_ctrl_t * const p_ctrl);
static void rm_motor_driver_output_disable(motor_driver_instance_ctrl_t * const p_ctrl);

/* Modulation functions */
static void rm_motor_driver_mod_run(motor_driver_instance_ctrl_t * const p_ctrl,
                                    const float                        * p_f4_v_in,
                                    float                              * p_f4_duty_out);
static void  rm_motor_driver_mod_set_max_duty(motor_driver_modulation_t * p_mod, float f4_max_duty);
static void  rm_motor_driver_mod_set_min_duty(motor_driver_modulation_t * p_mod, float f4_min_duty);
static float rm_motor_driver_mod_get_vamax(motor_driver_modulation_t const * p_mod, uint8_t u1_method);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)

/* DTM configuration that set output pins to Low */
static gtm_dtm_shadow_register_t motor_driver_dtm_disable_cfg = /* PRQA S 3218 # Advisory R-8.9 */
{
    .dead_time_path_output_0   = GTM_DTM_DEAD_TIME_PATH_ENABLE,
    .dead_time_path_output_1   = GTM_DTM_DEAD_TIME_PATH_ENABLE,
    .polarity_output_0         = GTM_DTM_POLARITY_OUTPUT_NOT_INVERTED,
    .polarity_output_1         = GTM_DTM_POLARITY_OUTPUT_NOT_INVERTED,
    .output_0_mode_control     = GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT,
    .output_1_mode_control     = GTM_DTM_OUTPUT_MODE_CONTROL_CONSTANT_OUTPUT,
    .output_0_signal_level_1st = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
    .output_1_signal_level_1st = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
    .output_0_signal_level_2nd = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
    .output_1_signal_level_2nd = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
};

/* DTM configuration that set output pins generate PWM */
static gtm_dtm_shadow_register_t motor_driver_dtm_enable_cfg = /* PRQA S 3218 # Advisory R-8.9 */
{
    .dead_time_path_output_0   = GTM_DTM_DEAD_TIME_PATH_ENABLE,
    .dead_time_path_output_1   = GTM_DTM_DEAD_TIME_PATH_ENABLE,
    .polarity_output_0         = GTM_DTM_POLARITY_OUTPUT_NOT_INVERTED,
    .polarity_output_1         = GTM_DTM_POLARITY_OUTPUT_NOT_INVERTED,
    .output_0_mode_control     = GTM_DTM_OUTPUT_MODE_CONTROL_FUNCTIONAL_OUTPUT,
    .output_1_mode_control     = GTM_DTM_OUTPUT_MODE_CONTROL_FUNCTIONAL_OUTPUT,
    .output_0_signal_level_1st = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
    .output_1_signal_level_1st = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
    .output_0_signal_level_2nd = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
    .output_1_signal_level_2nd = GTM_DTM_OUTPUT_SIGNAL_LEVEL_0,
};

#endif

#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)
static const uint32_t motor_driver_io_port_peri_cfg[][2] = /* PRQA S 3218 # Advisory R-8.9 */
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
     (uint32_t) MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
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
     (uint32_t) MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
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
     (uint32_t) MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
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
     (uint32_t) MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE}, /* Dummy - End of table */
 #endif
};

#endif

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_driver_api_t g_motor_driver_on_motor_driver = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                 = RM_MOTOR_DRIVER_Open,         /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                = RM_MOTOR_DRIVER_Close,
    .reset                = RM_MOTOR_DRIVER_Reset,
    .phaseVoltageSet      = RM_MOTOR_DRIVER_PhaseVoltageSet,
    .currentGet           = RM_MOTOR_DRIVER_CurrentGet,
    .flagCurrentOffsetGet = RM_MOTOR_DRIVER_FlagCurrentOffsetGet,
    .currentOffsetRestart = RM_MOTOR_DRIVER_CurrentOffsetRestart,
    .parameterUpdate      = RM_MOTOR_DRIVER_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Motor Driver module. Implements @ref motor_driver_api_t::open.
 *
 * @retval FSP_SUCCESS              Motor Driver successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_Open (motor_driver_ctrl_t * const p_ctrl, motor_driver_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    FSP_ASSERT((NULL) != (p_cfg));
    FSP_ERROR_RETURN(MOTOR_DRIVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_driver_extended_cfg_t const * p_extended_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_extended_cfg));
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->u2_carrier_base =
        (uint16_t) (p_extended_cfg->u2_pwm_timer_freq * MOTOR_DRIVER_KHZ_TRANS /
                    p_extended_cfg->u2_pwm_carrier_freq / (uint16_t) MOTOR_DRIVER_MULTIPLE_TWO);
    p_instance_ctrl->u2_deadtime_count = p_extended_cfg->u2_deadtime;

    rm_motor_driver_reset(p_instance_ctrl);

    p_instance_ctrl->st_modulation = p_extended_cfg->mod_param;
    rm_motor_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_max_duty);
    rm_motor_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_min_duty);

    /* Initialize the PIC module */
    if (NULL != p_extended_cfg->p_pic_instance)
    {
        err = p_extended_cfg->p_pic_instance->p_api->open(p_extended_cfg->p_pic_instance->p_ctrl,
                                                          p_extended_cfg->p_pic_instance->p_cfg);
    }

    /* Open ADC module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_adc_instance)
        {
            err = rm_motor_driver_adc_open(p_cfg);
        }
    }

    /* Open Three Phase output module */
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_tsg3_three_phase_instance)
        {
            err = rm_motor_driver_tsg3_open(p_instance_ctrl, p_cfg);
        }
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_instance_ctrl->p_cfg->p_three_phase_instance)
        {
            err = rm_motor_driver_taud3p_open(p_instance_ctrl, p_cfg);
        }
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_gtm_three_phase_instance)
        {
            err = rm_motor_driver_gtm_open(p_instance_ctrl, p_cfg);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        rm_motor_driver_set_uvw_duty(p_instance_ctrl,
                                     p_instance_ctrl->st_modulation.f4_neutral_duty,
                                     p_instance_ctrl->st_modulation.f4_neutral_duty,
                                     p_instance_ctrl->st_modulation.f4_neutral_duty);

        /* Prevents the PWM control signal from being generated prematurely when configuration is not yet complete */
        /* Avoids the phenomenon of the motor starting unexpectedly while the system is in an unready state */
        rm_motor_driver_output_disable(p_instance_ctrl);
    }

    /* Call Start API of Three Phase output module */
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_tsg3_three_phase_instance)
        {
            err = p_extended_cfg->p_tsg3_three_phase_instance->p_api->start(
                p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl);
        }
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_three_phase_instance)
        {
            err = p_cfg->p_three_phase_instance->p_api->start(p_cfg->p_three_phase_instance->p_ctrl);
        }
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_gtm_three_phase_instance)
        {
            err = p_extended_cfg->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_api->start(
                p_extended_cfg->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_ctrl);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        /* Mark driver as open */
        p_instance_ctrl->open = MOTOR_DRIVER_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Motor Driver Module. Implements @ref motor_driver_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_Close (motor_driver_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_driver_cfg_t const          * p_cfg          = (motor_driver_cfg_t const *) p_instance_ctrl->p_cfg;
    motor_driver_extended_cfg_t const * p_extended_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    timer_instance_t const * const * p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;
    uint8_t gtm_submodule;
#endif

    rm_motor_driver_output_disable(p_instance_ctrl);

    rm_motor_driver_reset(p_instance_ctrl);

    /* Close ADC module */
    if (NULL != p_cfg->p_adc_instance)
    {
        err = rm_motor_driver_adc_close(p_instance_ctrl);
    }

    /* Close the PIC module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_pic_instance)
        {
            err = p_extended_cfg->p_pic_instance->p_api->close(p_extended_cfg->p_pic_instance->p_ctrl);
        }
    }

    /* Close three phase module */
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_tsg3_three_phase_instance)
        {
            err = p_extended_cfg->p_tsg3_three_phase_instance->p_api->close(
                p_extended_cfg->p_tsg3_three_phase_instance->p_ctrl);
        }
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P)
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_three_phase_instance)
        {
            err = p_cfg->p_three_phase_instance->p_api->close(p_cfg->p_three_phase_instance->p_ctrl);
        }
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    if (NULL != p_gtm_instance)
    {
        for (gtm_submodule = 0U;
             gtm_submodule < (uint8_t) MOTOR_DRIVER_GTM_SUBMODULE_NUMBER; /* PRQA S 4342 EOF # Advisory R-10.5*/
             gtm_submodule++)
        {
            if (FSP_SUCCESS == err)
            {
                if (NULL != p_gtm_instance[gtm_submodule])
                {
                    err = p_gtm_instance[gtm_submodule]->p_api->close(p_gtm_instance[gtm_submodule]->p_ctrl);
                }
            }
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_DRIVER_CLOSE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Motor Driver Module. Implements @ref motor_driver_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_Reset (motor_driver_ctrl_t * const p_ctrl) /* PRQA S 1710 # Advisory D-4.5 */
{
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_refu = p_instance_ctrl->st_modulation.f4_neutral_duty;
    p_instance_ctrl->f_refv = p_instance_ctrl->st_modulation.f4_neutral_duty;
    p_instance_ctrl->f_refw = p_instance_ctrl->st_modulation.f4_neutral_duty;

    rm_motor_driver_set_uvw_duty(p_instance_ctrl,
                                 p_instance_ctrl->st_modulation.f4_neutral_duty,
                                 p_instance_ctrl->st_modulation.f4_neutral_duty,
                                 p_instance_ctrl->st_modulation.f4_neutral_duty);

    rm_motor_driver_output_disable(p_instance_ctrl);

    rm_motor_driver_reset(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set Phase Voltage Data to calculate PWM duty. Implements @ref motor_driver_api_t::phaseVoltageSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/

fsp_err_t RM_MOTOR_DRIVER_PhaseVoltageSet (motor_driver_ctrl_t * const p_ctrl,
                                           float const                 u_voltage,
                                           float const                 v_voltage,
                                           float const                 w_voltage)

{
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->f_refu = u_voltage;
    p_instance_ctrl->f_refv = v_voltage;
    p_instance_ctrl->f_refw = w_voltage;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get calculated phase Current, Vdc & Va_max data. Implements @ref motor_driver_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_CurrentGet (motor_driver_ctrl_t * const        p_ctrl,                    /* PRQA S 3673 EOF # Advisory R-8.13 */
                                      motor_driver_current_get_t * const p_current_get)
{
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 # Advisory R-8.13 */

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_DRIVER_ERROR_RETURN(NULL != p_current_get, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_driver_extended_cfg_t const * p_extended_cfg =
        (motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_current_get->iu = p_instance_ctrl->f_iu_ad;
    p_current_get->iv = p_instance_ctrl->f_iv_ad;
    p_current_get->iw = p_instance_ctrl->f_iw_ad;

    p_current_get->vdc    = p_instance_ctrl->f_vdc_ad;
    p_current_get->va_max = rm_motor_driver_mod_get_vamax(&(p_instance_ctrl->st_modulation),
                                                          (uint8_t) p_extended_cfg->modulation_method);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get the flag of finish current offset detection. Implements @ref motor_driver_api_t::flagCurrentOffsetGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_FlagCurrentOffsetGet (motor_driver_ctrl_t * const p_ctrl, uint8_t * const p_flag_offset)
{
    uint16_t u2_temp_offset_count = 0U;
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_DRIVER_ERROR_RETURN(NULL != p_flag_offset, FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_driver_extended_cfg_t const * p_extended_cfg =
        (motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Enable PWM output */
    if (1U == p_instance_ctrl->u1_flag_port_enable)
    {
        rm_motor_driver_output_enable(p_instance_ctrl);
    }

    /* Measure current A/D offset */
    if (MOTOR_DRIVER_FLG_CLR == p_instance_ctrl->u1_flag_offset_calc)
    {
        /* 2 or 3 shunt */
        if ((MOTOR_DRIVER_SHUNT_TYPE_2_SHUNT == p_instance_ctrl->p_cfg->shunt) ||
            (MOTOR_DRIVER_SHUNT_TYPE_3_SHUNT == p_instance_ctrl->p_cfg->shunt))
        {
            /* Output neutral PWM */
            rm_motor_driver_set_uvw_duty(p_instance_ctrl,
                                         p_instance_ctrl->st_modulation.f4_neutral_duty,
                                         p_instance_ctrl->st_modulation.f4_neutral_duty,
                                         p_instance_ctrl->st_modulation.f4_neutral_duty);

            u2_temp_offset_count = p_extended_cfg->u2_offset_calc_count;

            if (p_instance_ctrl->u2_offset_calc_times < u2_temp_offset_count)
            {
                p_instance_ctrl->f_sum_iu_ad += p_instance_ctrl->f_u_raw_ad;
                p_instance_ctrl->f_sum_iv_ad += p_instance_ctrl->f_v_raw_ad;
                p_instance_ctrl->f_sum_iw_ad += p_instance_ctrl->f_w_raw_ad;
                p_instance_ctrl->u2_offset_calc_times++;
            }
            else
            {
                p_instance_ctrl->f_offset_iu         = p_instance_ctrl->f_sum_iu_ad / (float) u2_temp_offset_count;
                p_instance_ctrl->f_offset_iv         = p_instance_ctrl->f_sum_iv_ad / (float) u2_temp_offset_count;
                p_instance_ctrl->f_offset_iw         = p_instance_ctrl->f_sum_iw_ad / (float) u2_temp_offset_count;
                p_instance_ctrl->u1_flag_offset_calc = MOTOR_DRIVER_FLG_SET;
            }
        }
        /* 1 shunt offset calculation */
        else
        {
            u2_temp_offset_count = p_extended_cfg->u2_offset_calc_count;
            if (p_instance_ctrl->u2_offset_calc_times < u2_temp_offset_count)
            {
                p_instance_ctrl->f_sum_iu_ad += p_instance_ctrl->f_u_raw_ad;
                p_instance_ctrl->f_sum_iw_ad += p_instance_ctrl->f_w_raw_ad;
                p_instance_ctrl->u2_offset_calc_times++;
            }
            else
            {
                p_instance_ctrl->f_offset_iu         = p_instance_ctrl->f_sum_iu_ad / (float) u2_temp_offset_count;
                p_instance_ctrl->f_offset_iw         = p_instance_ctrl->f_sum_iw_ad / (float) u2_temp_offset_count;
                p_instance_ctrl->u1_flag_offset_calc = MOTOR_DRIVER_FLG_SET;
            }
        }
    }

    *p_flag_offset = p_instance_ctrl->u1_flag_offset_calc;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Restart the current offset detection. Implements @ref motor_driver_api_t::currentOffsetRestart
 *
 * @retval FSP_SUCCESS              Successfully restarted.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_CurrentOffsetRestart (motor_driver_ctrl_t * const p_ctrl)
{
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_flag_offset_calc  = MOTOR_DRIVER_FLG_CLR;
    p_instance_ctrl->u2_offset_calc_times = 0U;

    p_instance_ctrl->f_offset_iu = 0.0F;
    p_instance_ctrl->f_offset_iv = 0.0F;
    p_instance_ctrl->f_offset_iw = 0.0F;

    p_instance_ctrl->f_sum_iu_ad = 0.0F;
    p_instance_ctrl->f_sum_iv_ad = 0.0F;
    p_instance_ctrl->f_sum_iw_ad = 0.0F;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Driver Module. Implements @ref motor_driver_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_DRIVER_ParameterUpdate (motor_driver_ctrl_t * const p_ctrl, motor_driver_cfg_t const * const p_cfg)
{
    motor_driver_instance_ctrl_t * const p_instance_ctrl = (motor_driver_instance_ctrl_t *) p_ctrl;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL) != (p_instance_ctrl));
    MOTOR_DRIVER_ERROR_RETURN(MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT((NULL) != (p_cfg));
#endif

    motor_driver_extended_cfg_t const * p_extended_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != (p_extended_cfg));
#endif
    uint32_t u4_carrier_base;

    p_instance_ctrl->p_cfg = p_cfg;

    u4_carrier_base = ((uint32_t) p_extended_cfg->u2_pwm_timer_freq * MOTOR_DRIVER_KHZ_TRANS) /
                      (uint32_t) p_extended_cfg->u2_pwm_carrier_freq /
                      (uint16_t) MOTOR_DRIVER_MULTIPLE_TWO;

    p_instance_ctrl->u2_carrier_base = (uint16_t) u4_carrier_base;

    p_instance_ctrl->st_modulation = p_extended_cfg->mod_param;
    rm_motor_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_max_duty);
    rm_motor_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation), p_extended_cfg->mod_param.f4_min_duty);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_DRIVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_reset (motor_driver_instance_ctrl_t * const p_ctrl) /* PRQA S 1710 # Advisory D-4.5 */
{
    p_ctrl->f_iu_ad  = 0.0F;
    p_ctrl->f_iv_ad  = 0.0F;
    p_ctrl->f_iw_ad  = 0.0F;
    p_ctrl->f_vdc_ad = 0.0F;
    p_ctrl->f_refu   = 0.0F;
    p_ctrl->f_refv   = 0.0F;
    p_ctrl->f_refw   = 0.0F;

    p_ctrl->u1_flag_offset_calc  = MOTOR_DRIVER_FLG_CLR;
    p_ctrl->u2_offset_calc_times = 0U;
    p_ctrl->f_offset_iu          = 0.0F;
    p_ctrl->f_offset_iv          = 0.0F;
    p_ctrl->f_offset_iw          = 0.0F;
    p_ctrl->f_sum_iu_ad          = 0.0F;
    p_ctrl->f_sum_iv_ad          = 0.0F;
    p_ctrl->f_sum_iw_ad          = 0.0F;
    p_ctrl->f_u_raw_ad           = 0.0F;
    p_ctrl->f_v_raw_ad           = 0.0F;
    p_ctrl->f_w_raw_ad           = 0.0F;

    p_ctrl->st_modulation.u1_sat_flag = 0U;

    p_ctrl->u1_flag_port_enable = 1U;
}                                      /* End of function rm_motor_driver_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_set_uvw_duty
 * Description   : PWM duty setting
 * Arguments     : p_instance - Pointer to Motor Driver instance
 *                 f_duty_u - The duty cycle of Phase-U (0.0 - 1.0)
 *                 f_duty_v - The duty cycle of Phase-V (0.0 - 1.0)
 *                 f_duty_w - The duty cycle of Phase-W (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/

static void rm_motor_driver_set_uvw_duty (motor_driver_instance_ctrl_t * const p_ctrl,
                                          float                                f_duty_u,
                                          float                                f_duty_v,
                                          float                                f_duty_w)

{
    uint32_t u4_duty_u    = 0U;
    uint32_t u4_duty_v    = 0U;
    uint32_t u4_duty_w    = 0U;
    float    f_duty_count = 0.0F;      /* PRQA S 3205 # Advisory D-2.3 & Advisory D-2.8 */

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)
    motor_driver_extended_cfg_t const * p_extend_cfg =
        (motor_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    timer_instance_t const * p_tsg3_three_phase = p_extend_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_three_phase)
    {
        tsg3_extended_cfg_t const * p_tsg3_extend = (tsg3_extended_cfg_t const *) p_tsg3_three_phase->p_cfg->p_extend;

        uint32_t u4_period_count;

        u4_period_count = p_tsg3_extend->period_counts +
                          p_tsg3_extend->deadtime_forward +
                          p_tsg3_extend->deadtime_reverse;

        /* Covert to duty raw counts for TSG3 three-phase */
        f_duty_count = (1.0F - f_duty_u) * (float) u4_period_count;

        u4_duty_u = (uint32_t) f_duty_count;

        f_duty_count = (1.0F - f_duty_v) * (float) u4_period_count;

        u4_duty_v = (uint32_t) f_duty_count;

        f_duty_count = (1.0F - f_duty_w) * (float) u4_period_count;

        u4_duty_w = (uint32_t) f_duty_count;

        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_duty_v, (uint32_t) TSG3_PWM_PHASE_V);
        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_duty_w, (uint32_t) TSG3_PWM_PHASE_W);
        p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl, u4_duty_u, (uint32_t) TSG3_PWM_PHASE_U);
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P)
    three_phase_instance_t const * p_three_phase = p_ctrl->p_cfg->p_three_phase_instance;
    three_phase_duty_cycle_t       temp_duty;

    if (NULL != p_three_phase)
    {
        /* Convert to duty percent (%) for TAUD three-phase */
        f_duty_count = f_duty_u * 100.0F;
        u4_duty_u    = (uint32_t) f_duty_count;

        f_duty_count = f_duty_v * 100.0F;
        u4_duty_v    = (uint32_t) f_duty_count;

        f_duty_count = f_duty_w * 100.0F;
        u4_duty_w    = (uint32_t) f_duty_count;

        temp_duty.duty[0] = u4_duty_u;
        temp_duty.duty[1] = u4_duty_v;
        temp_duty.duty[2] = u4_duty_w;

        p_three_phase->p_api->dutyCycleSet(p_three_phase->p_ctrl, &temp_duty);
    }
#endif
#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    motor_driver_extended_cfg_t const * p_extend =
        (motor_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    timer_instance_t const * const * p_gtm_three_phase = p_extend->p_gtm_three_phase_instance;

    if ((NULL != p_gtm_three_phase) &&
        (NULL != p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]) &&
        (NULL != p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]) &&
        (NULL != p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]))
    {
        gtm_atom_extended_cfg_t const * p_atom_extend =
            (gtm_atom_extended_cfg_t const *) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->
            p_extend;

        /* Convert duty cycle percent to raw counts */
        if (GTM_ATOM_ACTIVE_STATE_HIGH == p_atom_extend->gtm_atom_active_state)
        {
            f_duty_count = f_duty_u *
                           (float) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->period_counts;

            u4_duty_u = (uint32_t) f_duty_count;

            f_duty_count = f_duty_v *
                           (float) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->period_counts;

            u4_duty_v = (uint32_t) f_duty_count;

            f_duty_count = f_duty_w *
                           (float) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->period_counts;

            u4_duty_w = (uint32_t) f_duty_count;
        }
        else
        {
            f_duty_count = (1.0F - f_duty_u) *
                           (float) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->period_counts;

            u4_duty_u = (uint32_t) f_duty_count;

            f_duty_count = (1.0F - f_duty_v) *
                           (float) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->period_counts;

            u4_duty_v = (uint32_t) f_duty_count;

            f_duty_count = (1.0F - f_duty_w) *
                           (float) p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_cfg->period_counts;

            u4_duty_w = (uint32_t) f_duty_count;
        }

        p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_api->dutyCycleSet(p_gtm_three_phase[
                                                                                            MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]->p_ctrl,
                                                                                        u4_duty_u,
                                                                                        0U);
        p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_api->dutyCycleSet(p_gtm_three_phase[
                                                                                            MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_V]->p_ctrl,
                                                                                        u4_duty_v,
                                                                                        0U);
        p_gtm_three_phase[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_api->dutyCycleSet(p_gtm_three_phase[
                                                                                            MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_W]->p_ctrl,
                                                                                        u4_duty_w,
                                                                                        0U);
    }
#endif
}                                                                                     /* End of function rm_motor_driver_set_uvw_duty() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_current_get
 * Description   : Get Iu/Iw & Vdc process
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_current_get (motor_driver_instance_ctrl_t * const p_ctrl) /* PRQA S 1710 # Advisory D-4.5 */
{
    uint16_t u2_addata[4] = {0U, 0U, 0U, 0U};
    float    f_addata[3]  = {0.0F, 0.0F, 0.0F};
    motor_driver_cfg_t const          * p_cfg        = p_ctrl->p_cfg;
    motor_driver_extended_cfg_t const * p_extend_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    adc_instance_t const * p_adc_instance;
    float f_current_cov_gain = p_extend_cfg->f_current_range / p_extend_cfg->f_ad_resolution;

    p_adc_instance = p_cfg->p_adc_instance;
    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->iu_ad_ch, &u2_addata[0]);

    if (MOTOR_DRIVER_SHUNT_TYPE_3_SHUNT == p_cfg->shunt)
    {
        p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->iv_ad_ch, &u2_addata[1]);
    }
    else
    {
        u2_addata[1] = 0U;
    }

    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->iw_ad_ch, &u2_addata[2]);
    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->vdc_ad_ch, &u2_addata[3]);

    f_addata[0] = (float) u2_addata[0];
    f_addata[1] = (float) u2_addata[1];
    f_addata[2] = (float) u2_addata[2];

    p_ctrl->f_u_raw_ad = f_addata[0];
    p_ctrl->f_v_raw_ad = f_addata[1];
    p_ctrl->f_w_raw_ad = f_addata[2];

    if (1U == p_ctrl->u1_flag_offset_calc)
    {
        f_addata[0] = f_addata[0] - p_ctrl->f_offset_iu;
        f_addata[1] = f_addata[1] - p_ctrl->f_offset_iv;
        f_addata[2] = f_addata[2] - p_ctrl->f_offset_iw;

        p_ctrl->f_iu_ad = -(f_addata[0]) * (f_current_cov_gain);
        p_ctrl->f_iv_ad = -(f_addata[1]) * (f_current_cov_gain);
        p_ctrl->f_iw_ad = -(f_addata[2]) * (f_current_cov_gain);
    }

    p_ctrl->f_vdc_ad = (float) u2_addata[3] * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                       p_extend_cfg->f_ad_voltage_conversion;
}                                      /* End of function rm_motor_driver_current_get() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_modulation
 * Description   : Perform PWM modulation
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_modulation (motor_driver_instance_ctrl_t * const p_ctrl)
{
    float f_v_in[3]    = {0.0F, 0.0F, 0.0F};
    float f_mod_out[3] = {0.0F, 0.0F, 0.0F};

    p_ctrl->st_modulation.f4_vdc       = p_ctrl->f_vdc_ad;
    p_ctrl->st_modulation.f4_1_div_vdc = 1.0F / p_ctrl->f_vdc_ad;

    f_v_in[0] = p_ctrl->f_refu;
    f_v_in[1] = p_ctrl->f_refv;
    f_v_in[2] = p_ctrl->f_refw;

    rm_motor_driver_mod_run(p_ctrl, &(f_v_in[0]), &(f_mod_out[0]));

    rm_motor_driver_set_uvw_duty(p_ctrl, f_mod_out[0], f_mod_out[1], f_mod_out[2]);
}                                      /* End of function rm_motor_driver_modulation() */

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_1shunt_adc_get
 * Description   : Events of ADC for 1 shunt ADC measurement
 * Arguments     : p_args - The pointer to arguments of ADC interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_driver_1shunt_adc_get (adc_callback_args_t * p_args) /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
{
    motor_driver_instance_ctrl_t * const p_instance = (motor_driver_instance_ctrl_t *) (void *) p_args->p_context;

    /* Check NULL pointer */
    if (NULL != p_instance)
    {
        motor_driver_extended_cfg_t const * p_extended_cfg =
            (motor_driver_extended_cfg_t const *) p_instance->p_cfg->p_extend;
        timer_instance_t const * p_tsg3_three_phase = p_extended_cfg->p_tsg3_three_phase_instance;

        motor_driver_cfg_t const * p_cfg          = p_instance->p_cfg;
        adc_instance_t const     * p_adc_instance = p_cfg->p_adc_instance;
        uint16_t u2_temp_adc_value                = 0U;

        timer_info_t tsg3_info;

        uint32_t u4_compare_match;

        u4_compare_match = ((uint32_t) p_extended_cfg->cyclic_handling_timer[
                                MOTOR_DRIVER_1SHUNT_PERIOD_FIRST_SAMPLE].cmp_register |
                            (uint32_t) p_extended_cfg->cyclic_handling_timer[
                                MOTOR_DRIVER_1SHUNT_PERIOD_SECOND_SAMPLE].cmp_register);

        if (MOTOR_DRIVER_OPEN == p_instance->open)
        {
            /* Check which sampling is occuring by checking TSG3 counter direction */
            p_tsg3_three_phase->p_api->infoGet(p_tsg3_three_phase->p_ctrl, &tsg3_info);

            switch (tsg3_info.count_direction)
            {
                /* Get ADC value at the first sampling */
                case TIMER_DIRECTION_UP:
                {
                    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->iu_ad_ch, &u2_temp_adc_value);
                    p_instance->f_u_raw_ad = (float) u2_temp_adc_value;

                    /* Set trigger timing for PWM modulation calculation */
                    p_tsg3_three_phase->p_api->compareMatchSet(p_tsg3_three_phase->p_ctrl,
                                                               (p_extended_cfg->u2_deadtime &
                                                                MOTOR_DRIVER_TSG3_VALID_COMPARE_VALUE_MASK),
                                                               p_extended_cfg->cyclic_handling_timer[
                                                                   MOTOR_DRIVER_1SHUNT_PERIOD_CONTROL_PROCESSING].cmp_register);

                    /* Disable trigger ADC measurement in normal period */
                    p_tsg3_three_phase->p_api->compareMatchSet(p_tsg3_three_phase->p_ctrl,
                                                               0U,
                                                               (timer_compare_match_t) u4_compare_match);

                    /* Reset modulated duty cycle value in normal period */
                    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                                            p_instance->duty_buffer.duty[2],
                                                            (uint32_t) TSG3_PWM_PHASE_W);
                    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                                            p_instance->duty_buffer.duty[1],
                                                            (uint32_t) TSG3_PWM_PHASE_V);
                    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                                            p_instance->duty_buffer.duty[0],
                                                            (uint32_t) TSG3_PWM_PHASE_U);
                    break;
                }

                /* Get ADC value at the second sampling */
                case TIMER_DIRECTION_DOWN:
                {
                    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->iu_ad_ch, &u2_temp_adc_value);
                    p_instance->f_w_raw_ad = (float) u2_temp_adc_value;
                    break;
                }

                default:
                {
                    /* Do nothing */
                    break;
                }
            }
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_1shunt_adc_measurement_cyclic
 * Description   : Events of TSG3 for 1 shunt ADC measurement
 * Arguments     : p_args - The pointer to arguments of TSG3 interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_driver_1shunt_adc_measurement_cyclic (timer_callback_args_t * p_args)
{
    motor_driver_instance_ctrl_t * const p_instance = (motor_driver_instance_ctrl_t *) p_args->p_context; /* PRQA S 0311 EOF # DP_MSR_R-11.8_UC1 */

    /* Check NULL pointer */
    if (NULL != p_instance)
    {
        motor_driver_extended_cfg_t const * p_extended_cfg =
            (motor_driver_extended_cfg_t const *) p_instance->p_cfg->p_extend;
        timer_instance_t const * p_tsg3_three_phase = p_extended_cfg->p_tsg3_three_phase_instance;

        uint8_t current_period;
        motor_driver_1shunt_period_t event;

        if ((MOTOR_DRIVER_OPEN == p_instance->open) && (NULL != p_extended_cfg->cyclic_handling_timer))
        {
            for (current_period = (uint8_t) MOTOR_DRIVER_1SHUNT_PERIOD_CONTROL_PROCESSING;
                 current_period < (uint8_t) MOTOR_DRIVER_1SHUNT_PERIOD_NUMBER;
                 current_period++)
            {
                if (p_args->event == p_extended_cfg->cyclic_handling_timer[current_period].timer_event)
                {
                    event = (motor_driver_1shunt_period_t) current_period; /* PRQA S 4342 # Advisory R-10.5 */
                }
            }

            switch (event)
            {
                /* Setting modified PWM duty cycle to ensure gap for ADC measurement */
                case MOTOR_DRIVER_1SHUNT_PERIOD_MODIFIED:
                {
                    /* Modify PWM space to trigger measure ADC */
                    p_tsg3_three_phase->p_api->compareMatchSet(p_tsg3_three_phase->p_ctrl,
                                                               (p_instance->u4_ad_trigger_time[0] &
                                                                MOTOR_DRIVER_TSG3_VALID_COMPARE_VALUE_MASK),
                                                               p_extended_cfg->cyclic_handling_timer[
                                                                   MOTOR_DRIVER_1SHUNT_PERIOD_FIRST_SAMPLE].cmp_register);
                    p_tsg3_three_phase->p_api->compareMatchSet(p_tsg3_three_phase->p_ctrl,
                                                               (p_instance->u4_ad_trigger_time[1] &
                                                                MOTOR_DRIVER_TSG3_VALID_COMPARE_VALUE_MASK),
                                                               p_extended_cfg->cyclic_handling_timer[
                                                                   MOTOR_DRIVER_1SHUNT_PERIOD_SECOND_SAMPLE].cmp_register);

                    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                                            p_instance->duty_buffer.duty_buffer[2],
                                                            (uint32_t) TSG3_PWM_PHASE_W);
                    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                                            p_instance->duty_buffer.duty_buffer[1],
                                                            (uint32_t) TSG3_PWM_PHASE_V);
                    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                                            p_instance->duty_buffer.duty_buffer[0],
                                                            (uint32_t) TSG3_PWM_PHASE_U);
                    break;
                }

                case MOTOR_DRIVER_1SHUNT_PERIOD_CONTROL_PROCESSING:
                {
                    /* Process new control period and calculate PWM modulation */
                    rm_motor_driver_1shunt_cyclic(p_instance);
                    break;
                }

                default:
                {
                    /* Do nothing */
                    break;
                }
            }
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_1shunt_cyclic
 * Description   : Cyclic process for driver accsess
 * Arguments     : p_instance - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_driver_1shunt_cyclic (motor_driver_instance_ctrl_t * const p_instance)
{
    motor_driver_callback_args_t temp_args_t;

    if (MOTOR_DRIVER_OPEN == p_instance->open)
    {
        /* Get A/D converted data (Phase current & main line voltage) */
        rm_motor_driver_1shunt_current_get(p_instance);

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_DRIVER_EVENT_FORWARD;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }

        /* Perform current control process (if set) */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_DRIVER_EVENT_CURRENT;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }

        /* PWM modulation */
        if (MOTOR_DRIVER_FLG_SET == p_instance->u1_flag_offset_calc)
        {
            rm_motor_driver_1shunt_modulation(p_instance);
        }
        else
        {
            p_instance->f_refu = 0.0F;
            p_instance->f_refv = 0.0F;
            p_instance->f_refw = 0.0F;
            rm_motor_driver_1shunt_modulation(p_instance);
        }

        /* Invoke the callback function if it is set. */
        if (NULL != p_instance->p_cfg->p_callback)
        {
            temp_args_t.event     = MOTOR_DRIVER_EVENT_BACKWARD;
            temp_args_t.p_context = p_instance->p_cfg->p_context;
            (p_instance->p_cfg->p_callback)(&temp_args_t);
        }
    }
}                                      /* End of function rm_motor_driver_1shunt_cyclic */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_1shunt_current_get
 * Description   : Get Iu/Iw & Vdc process for 1shunt
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_1shunt_current_get (motor_driver_instance_ctrl_t * const p_ctrl)
{
    uint16_t u2_vdc_raw  = 0U;
    float    f_Iac_raw0  = 0.0F;
    float    f_Iac_raw1  = 0.0F;
    float    f_Iac_ad[2] = {0.0F, 0.0F};
    float    f_addata[3] = {0.0F, 0.0F, 0.0F};
    float    f_Iac_ad2   = 0.0F;

    motor_driver_cfg_t const          * p_cfg        = p_ctrl->p_cfg;
    motor_driver_extended_cfg_t const * p_extend_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    adc_instance_t const * p_adc_instance;

    p_adc_instance = p_cfg->p_adc_instance;

    if (NULL != p_adc_instance)
    {
        p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->vdc_ad_ch, &u2_vdc_raw);
    }

    f_Iac_raw0 = p_ctrl->f_u_raw_ad;
    f_Iac_raw1 = p_ctrl->f_w_raw_ad;

    /* Get main line voltage */
    p_ctrl->f_vdc_ad = (float) u2_vdc_raw * (p_extend_cfg->f_vdc_range / p_extend_cfg->f_ad_resolution) *
                       p_extend_cfg->f_ad_voltage_conversion;

    if (MOTOR_DRIVER_FLG_SET == p_ctrl->u1_flag_offset_calc)
    {
        /* Translate double buffer A/D data to 3 phase currents */
        f_Iac_ad[0] = f_Iac_raw0 - p_ctrl->f_offset_iu;
        f_Iac_ad[1] = f_Iac_raw1 - p_ctrl->f_offset_iw;

        f_Iac_ad[0] = (f_Iac_ad[0]) * (p_extend_cfg->f_current_range / p_extend_cfg->f_ad_resolution);
        f_Iac_ad[1] = -(f_Iac_ad[1]) * (p_extend_cfg->f_current_range / p_extend_cfg->f_ad_resolution);

        f_Iac_ad2 = -(f_Iac_ad[0] + f_Iac_ad[1]);

        switch (p_ctrl->min_phase)
        {
            case MOTOR_DRIVER_PHASE_U_PHASE:
            {
                f_addata[0] = f_Iac_ad[0];
                if (MOTOR_DRIVER_PHASE_V_PHASE == p_ctrl->mid_phase)
                {
                    f_addata[2] = f_Iac_ad[1];
                    f_addata[1] = f_Iac_ad2;
                }
                else
                {
                    f_addata[1] = f_Iac_ad[1];
                    f_addata[2] = f_Iac_ad2;
                }

                break;
            }

            case MOTOR_DRIVER_PHASE_V_PHASE:
            {
                f_addata[1] = f_Iac_ad[0];
                if (MOTOR_DRIVER_PHASE_W_PHASE == p_ctrl->mid_phase)
                {
                    f_addata[0] = f_Iac_ad[1];
                    f_addata[2] = f_Iac_ad2;
                }
                else
                {
                    f_addata[2] = f_Iac_ad[1];
                    f_addata[0] = f_Iac_ad2;
                }

                break;
            }

            case MOTOR_DRIVER_PHASE_W_PHASE:
            {
                f_addata[2] = f_Iac_ad[0];
                if (MOTOR_DRIVER_PHASE_U_PHASE == p_ctrl->mid_phase)
                {
                    f_addata[1] = f_Iac_ad[1];
                    f_addata[0] = f_Iac_ad2;
                }
                else
                {
                    f_addata[0] = f_Iac_ad[1];
                    f_addata[1] = f_Iac_ad2;
                }

                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }

        p_ctrl->f_iu_ad = f_addata[0];
        p_ctrl->f_iv_ad = f_addata[1];
        p_ctrl->f_iw_ad = f_addata[2];
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_driver_1shunt_current_get */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_1shunt_modulation
 * Description   : Perform PWM modulation for 1shunt
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_1shunt_modulation (motor_driver_instance_ctrl_t * const p_ctrl)
{
    float   f_v_in[3]        = {0.0F, 0.0F, 0.0F};
    float   f_mod_out[3]     = {0.0F, 0.0F, 0.0F};
    int32_t s4_period_counts = 0;

    int32_t s4_ref_max  = 0;
    int32_t s4_ref_max1 = 0;
    int32_t s4_ref_max2 = 0;
    int32_t s4_ref_mid  = 0;
    int32_t s4_ref_mid1 = 0;
    int32_t s4_ref_mid2 = 0;
    int32_t s4_ref_min  = 0;
    int32_t s4_ref_temp = 0;

    float f_ref_max;
    float f_ref_mid;
    float f_ref_min;

    int32_t s4_mu_ref1 = 0;
    int32_t s4_mu_ref2 = 0;
    int32_t s4_mv_ref1 = 0;
    int32_t s4_mv_ref2 = 0;
    int32_t s4_mw_ref1 = 0;
    int32_t s4_mw_ref2 = 0;

    motor_driver_phase_t max_phase;
    motor_driver_phase_t temp_phase;

    uint32_t period_counts;

    uint32_t u4_compare_match;

    motor_driver_extended_cfg_t const * p_extended_cfg =
        (motor_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    timer_instance_t const * p_tsg3_three_phase = p_extended_cfg->p_tsg3_three_phase_instance;

    tsg3_extended_cfg_t const * p_tsg3_extend = (tsg3_extended_cfg_t const *) p_tsg3_three_phase->p_cfg->p_extend;

    p_ctrl->st_modulation.f4_vdc       = p_ctrl->f_vdc_ad;
    p_ctrl->st_modulation.f4_1_div_vdc = 1.0F / p_ctrl->f_vdc_ad;
    f_v_in[0] = p_ctrl->f_refu;
    f_v_in[1] = p_ctrl->f_refv;
    f_v_in[2] = p_ctrl->f_refw;

    rm_motor_driver_mod_run(p_ctrl, &(f_v_in[0]), &(f_mod_out[0]));

    period_counts = p_tsg3_extend->period_counts +
                    p_tsg3_extend->deadtime_forward +
                    p_tsg3_extend->deadtime_reverse;

    s4_period_counts = (int32_t) period_counts;

    /* Covert to duty raw counts for TSG3 three-phase */
    f_ref_max = f_mod_out[0] * (float) s4_period_counts;
    f_ref_mid = f_mod_out[1] * (float) s4_period_counts;
    f_ref_min = f_mod_out[2] * (float) s4_period_counts;

    s4_ref_max = (int32_t) f_ref_max;
    s4_ref_mid = (int32_t) f_ref_mid;
    s4_ref_min = (int32_t) f_ref_min;

    max_phase         = MOTOR_DRIVER_PHASE_U_PHASE;
    p_ctrl->mid_phase = MOTOR_DRIVER_PHASE_V_PHASE;
    p_ctrl->min_phase = MOTOR_DRIVER_PHASE_W_PHASE;

    /* Judge the phase value */
    if (s4_ref_max < s4_ref_mid)
    {
        s4_ref_temp       = s4_ref_max;
        s4_ref_max        = s4_ref_mid;
        s4_ref_mid        = s4_ref_temp;
        temp_phase        = max_phase;
        max_phase         = p_ctrl->mid_phase;
        p_ctrl->mid_phase = temp_phase;
    }

    if (s4_ref_max < s4_ref_min)
    {
        s4_ref_temp       = s4_ref_max;
        s4_ref_max        = s4_ref_min;
        s4_ref_min        = s4_ref_temp;
        temp_phase        = max_phase;
        max_phase         = p_ctrl->min_phase;
        p_ctrl->min_phase = temp_phase;
    }

    if (s4_ref_mid < s4_ref_min)
    {
        s4_ref_temp       = s4_ref_mid;
        s4_ref_mid        = s4_ref_min;
        s4_ref_min        = s4_ref_temp;
        temp_phase        = p_ctrl->mid_phase;
        p_ctrl->mid_phase = p_ctrl->min_phase;
        p_ctrl->min_phase = temp_phase;
    }

    /* Adjust middle PWM timing */
    if ((s4_ref_mid - s4_ref_min) < p_extended_cfg->s4_difference_minimum)
    {
        s4_ref_mid1 = s4_ref_min + p_extended_cfg->s4_difference_minimum;
        if (s4_ref_mid1 > s4_period_counts)
        {
            s4_ref_mid1 = s4_period_counts;
        }

        s4_ref_mid2 = s4_ref_mid;
    }
    else
    {
        s4_ref_mid1 = s4_ref_mid;
        s4_ref_mid2 = s4_ref_mid;
    }

    /* Adjust maximum PWM timing */
    if ((s4_ref_max - s4_ref_mid1) < p_extended_cfg->s4_difference_minimum)
    {
        s4_ref_max1 = s4_ref_mid1 + p_extended_cfg->s4_difference_minimum;
        if (s4_ref_max1 > s4_period_counts)
        {
            s4_ref_max1 = s4_period_counts;
        }

        s4_ref_max2 = s4_ref_max;
    }
    else
    {
        s4_ref_max1 = s4_ref_max;
        s4_ref_max2 = s4_ref_max;
    }

    /* Shift limit */
    if (s4_ref_mid2 < 2)
    {
        s4_ref_mid2 = 2;
    }

    if (s4_ref_max2 < 2)
    {
        s4_ref_max2 = 2;
    }

    /* Set A/D trigger timing */
    int32_t temp_trigger_time_calc = s4_period_counts -
                                     (s4_ref_mid1 +
                                      (p_extended_cfg->s4_difference_minimum -
                                       (int32_t) p_tsg3_extend->deadtime_forward +
                                       p_extended_cfg->s4_adjust_adc_delay));
    if (((int32_t) p_tsg3_extend->deadtime_forward + (int32_t) p_tsg3_extend->deadtime_reverse + 2) <
        temp_trigger_time_calc)
    {
        p_ctrl->u4_ad_trigger_time[0] = (uint32_t) temp_trigger_time_calc;
    }
    else
    {
        p_ctrl->u4_ad_trigger_time[0] = (uint32_t) p_tsg3_extend->deadtime_forward +
                                        (uint32_t) p_tsg3_extend->deadtime_reverse +
                                        2U;
    }

    temp_trigger_time_calc = s4_period_counts -
                             (s4_ref_mid1 -
                              (p_extended_cfg->s4_difference_minimum - (int32_t) p_tsg3_extend->deadtime_reverse +
                               p_extended_cfg->s4_adjust_adc_delay));
    if (((int32_t) p_tsg3_extend->deadtime_forward + (int32_t) p_tsg3_extend->deadtime_reverse + 2) <
        temp_trigger_time_calc)
    {
        p_ctrl->u4_ad_trigger_time[1] = (uint32_t) temp_trigger_time_calc;
    }
    else
    {
        p_ctrl->u4_ad_trigger_time[1] = (uint32_t) p_tsg3_extend->deadtime_forward +
                                        (uint32_t) p_tsg3_extend->deadtime_reverse +
                                        2U;
    }

    switch (p_ctrl->min_phase)
    {
        case MOTOR_DRIVER_PHASE_U_PHASE:
        {
            s4_mu_ref1 = s4_ref_min;
            s4_mu_ref2 = s4_ref_min;
            break;
        }

        case MOTOR_DRIVER_PHASE_V_PHASE:
        {
            s4_mv_ref1 = s4_ref_min;
            s4_mv_ref2 = s4_ref_min;
            break;
        }

        case MOTOR_DRIVER_PHASE_W_PHASE:
        {
            s4_mw_ref1 = s4_ref_min;
            s4_mw_ref2 = s4_ref_min;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    switch (p_ctrl->mid_phase)
    {
        case MOTOR_DRIVER_PHASE_U_PHASE:
        {
            s4_mu_ref1 = s4_ref_mid1;
            s4_mu_ref2 = s4_ref_mid2;
            break;
        }

        case MOTOR_DRIVER_PHASE_V_PHASE:
        {
            s4_mv_ref1 = s4_ref_mid1;
            s4_mv_ref2 = s4_ref_mid2;
            break;
        }

        case MOTOR_DRIVER_PHASE_W_PHASE:
        {
            s4_mw_ref1 = s4_ref_mid1;
            s4_mw_ref2 = s4_ref_mid2;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    switch (max_phase)
    {
        case MOTOR_DRIVER_PHASE_U_PHASE:
        {
            s4_mu_ref1 = s4_ref_max1;
            s4_mu_ref2 = s4_ref_max2;
            break;
        }

        case MOTOR_DRIVER_PHASE_V_PHASE:
        {
            s4_mv_ref1 = s4_ref_max1;
            s4_mv_ref2 = s4_ref_max2;
            break;
        }

        case MOTOR_DRIVER_PHASE_W_PHASE:
        {
            s4_mw_ref1 = s4_ref_max1;
            s4_mw_ref2 = s4_ref_max2;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Actual duty cycle */
    int32_t temp_duty_calc = (s4_period_counts - s4_mu_ref2);
    if (0 < temp_duty_calc)
    {
        p_ctrl->duty_buffer.duty[0] = (uint32_t) temp_duty_calc;
    }
    else
    {
        p_ctrl->duty_buffer.duty[0] = (uint32_t) s4_period_counts - 2U;
    }

    temp_duty_calc = (s4_period_counts - s4_mv_ref2);
    if (0 < temp_duty_calc)
    {
        p_ctrl->duty_buffer.duty[1] = (uint32_t) temp_duty_calc;
    }
    else
    {
        p_ctrl->duty_buffer.duty[1] = (uint32_t) s4_period_counts - 2U;
    }

    temp_duty_calc = (s4_period_counts - s4_mw_ref2);
    if (0 < temp_duty_calc)
    {
        p_ctrl->duty_buffer.duty[2] = (uint32_t) temp_duty_calc;
    }
    else
    {
        p_ctrl->duty_buffer.duty[2] = (uint32_t) s4_period_counts - 2U;
    }

    /* Modified duty cycle for ADC measurement */
    temp_duty_calc = (s4_period_counts - s4_mu_ref1);
    if (0 < temp_duty_calc)
    {
        p_ctrl->duty_buffer.duty_buffer[0] = (uint32_t) temp_duty_calc;
    }
    else
    {
        p_ctrl->duty_buffer.duty_buffer[0] = (uint32_t) s4_period_counts - 2U;
    }

    temp_duty_calc = (s4_period_counts - s4_mv_ref1);
    if (0 < temp_duty_calc)
    {
        p_ctrl->duty_buffer.duty_buffer[1] = (uint32_t) temp_duty_calc;
    }
    else
    {
        p_ctrl->duty_buffer.duty_buffer[1] = (uint32_t) s4_period_counts - 2U;
    }

    temp_duty_calc = (s4_period_counts - s4_mw_ref1);
    if (0 < temp_duty_calc)
    {
        p_ctrl->duty_buffer.duty_buffer[2] = (uint32_t) temp_duty_calc;
    }
    else
    {
        p_ctrl->duty_buffer.duty_buffer[2] = (uint32_t) s4_period_counts - 2U;
    }

    u4_compare_match = ((uint32_t) p_extended_cfg->cyclic_handling_timer[
                            MOTOR_DRIVER_1SHUNT_PERIOD_FIRST_SAMPLE].cmp_register |
                        (uint32_t) p_extended_cfg->cyclic_handling_timer[
                            MOTOR_DRIVER_1SHUNT_PERIOD_SECOND_SAMPLE].cmp_register |
                        (uint32_t) p_extended_cfg->cyclic_handling_timer[
                            MOTOR_DRIVER_1SHUNT_PERIOD_CONTROL_PROCESSING].cmp_register);

    /* Disable trigger ADC measurement in normal period */
    p_tsg3_three_phase->p_api->compareMatchSet(p_tsg3_three_phase->p_ctrl, 0U,
                                               (timer_compare_match_t) u4_compare_match);

    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                            p_ctrl->duty_buffer.duty[2],
                                            (uint32_t) TSG3_PWM_PHASE_W);
    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                            p_ctrl->duty_buffer.duty[1],
                                            (uint32_t) TSG3_PWM_PHASE_V);
    p_tsg3_three_phase->p_api->dutyCycleSet(p_tsg3_three_phase->p_ctrl,
                                            p_ctrl->duty_buffer.duty[0],
                                            (uint32_t) TSG3_PWM_PHASE_U);
}                                      /* End of function rm_motor_driver_1shunt_modulation */

#endif

#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_pin_cfg
 * Description  : Configure a pin
 * Arguments    : pin - The pin
 *                cfg - Configuration for the pin (PCRm_n register setting)
 * Return Value : None
 **********************************************************************************************************************/
static void rm_motor_driver_pin_cfg (bsp_io_port_pin_t pin, uint32_t cfg)
{
    uint32_t port = (uint32_t) pin & MOTOR_DRIVER_IO_PORT_MASK;

    R_BSP_PinAccessEnable();
    R_BSP_PortWriteEnable((bsp_io_port_t) port);

    R_BSP_PinCfg(pin, cfg);

    R_BSP_PortWriteDisable((bsp_io_port_t) port);
    R_BSP_PinAccessDisable();
}                                      /* End of function rm_motor_driver_pin_cfg() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_get_pin_peripheral_cfg
 * Description  : Get peripheral configuration of a motor pin
 * Arguments    : pin - The target pin
 *                cfg - Peripheral configuration for the pin (PCRm_n register setting)
 * Return Value : None
 **********************************************************************************************************************/
static void rm_motor_driver_get_pin_peripheral_cfg (bsp_io_port_pin_t pin, uint32_t * cfg)
{
    uint8_t pin_index = 0;

    /* Check motor config pin from table motor_driver_io_port_peri_cfg */
    for (pin_index = 0; motor_driver_io_port_peri_cfg[pin_index][0] != 0x00UL; pin_index++)
    {
        if (motor_driver_io_port_peri_cfg[pin_index][0] == (uint32_t) pin)
        {
            *cfg |= motor_driver_io_port_peri_cfg[pin_index][1];
            break;
        }
    }
}                                      /* End of function rm_motor_driver_get_pin_peripheral_cfg() */

#endif
#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_io_output_config
 * Description   : Enable/Disable PWM output pin
 * Arguments     : p_ctrl  - The pointer to the motor driver module instance
 *                 en_flag - Flag indicates whether output pins are enabled or disabled
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_io_output_config (motor_driver_instance_ctrl_t * const p_ctrl, bool en_flag)
{
    motor_driver_cfg_t const          * p_cfg      = (motor_driver_cfg_t const *) p_ctrl->p_cfg;
    motor_driver_extended_cfg_t const * p_extended = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    /* Set pin configuration as Output Enable */
    if ((bsp_io_port_pin_t) 0U != p_extended->port_up)
    {
        if (true == en_flag)
        {
            p_ctrl->u4_top_up_cfg &= MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;
            p_ctrl->u4_top_un_cfg &= MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;
            p_ctrl->u4_top_vp_cfg &= MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;
            p_ctrl->u4_top_vn_cfg &= MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;
            p_ctrl->u4_top_wp_cfg &= MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;
            p_ctrl->u4_top_wn_cfg &= MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;

            /* Get motor pin configuration */
            rm_motor_driver_get_pin_peripheral_cfg(p_extended->port_up, &p_ctrl->u4_top_up_cfg);
            rm_motor_driver_get_pin_peripheral_cfg(p_extended->port_un, &p_ctrl->u4_top_un_cfg);
            rm_motor_driver_get_pin_peripheral_cfg(p_extended->port_vp, &p_ctrl->u4_top_vp_cfg);
            rm_motor_driver_get_pin_peripheral_cfg(p_extended->port_vn, &p_ctrl->u4_top_vn_cfg);
            rm_motor_driver_get_pin_peripheral_cfg(p_extended->port_wp, &p_ctrl->u4_top_wp_cfg);
            rm_motor_driver_get_pin_peripheral_cfg(p_extended->port_wn, &p_ctrl->u4_top_wn_cfg);

            /* Set pin function */
            rm_motor_driver_pin_cfg(p_extended->port_up, p_ctrl->u4_top_up_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_un, p_ctrl->u4_top_un_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_vp, p_ctrl->u4_top_vp_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_vn, p_ctrl->u4_top_vn_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_wp, p_ctrl->u4_top_wp_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_wn, p_ctrl->u4_top_wn_cfg);
        }
        else
        {
            /* Set pin configuration as GPIO mode */
            p_ctrl->u4_top_up_cfg &= MOTOR_DRIVER_IO_PORT_GPIO_MASK;
            p_ctrl->u4_top_un_cfg &= MOTOR_DRIVER_IO_PORT_GPIO_MASK;
            p_ctrl->u4_top_vp_cfg &= MOTOR_DRIVER_IO_PORT_GPIO_MASK;
            p_ctrl->u4_top_vn_cfg &= MOTOR_DRIVER_IO_PORT_GPIO_MASK;
            p_ctrl->u4_top_wp_cfg &= MOTOR_DRIVER_IO_PORT_GPIO_MASK;
            p_ctrl->u4_top_wn_cfg &= MOTOR_DRIVER_IO_PORT_GPIO_MASK;

            /* Set pin configuration as Output Disable */
            p_ctrl->u4_top_up_cfg |= MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;
            p_ctrl->u4_top_un_cfg |= MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;
            p_ctrl->u4_top_vp_cfg |= MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;
            p_ctrl->u4_top_vn_cfg |= MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;
            p_ctrl->u4_top_wp_cfg |= MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;
            p_ctrl->u4_top_wn_cfg |= MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;

            rm_motor_driver_pin_cfg(p_extended->port_up, p_ctrl->u4_top_up_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_un, p_ctrl->u4_top_un_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_vp, p_ctrl->u4_top_vp_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_vn, p_ctrl->u4_top_vn_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_wp, p_ctrl->u4_top_wp_cfg);
            rm_motor_driver_pin_cfg(p_extended->port_wn, p_ctrl->u4_top_wn_cfg);
        }
    }
}                                      /* End of function rm_motor_driver_io_output_config() */

#endif

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_output_enable
 * Description   : Enable PWM output
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_output_enable (motor_driver_instance_ctrl_t * const p_ctrl)
{
    motor_driver_cfg_t const          * p_cfg      = (motor_driver_cfg_t const *) p_ctrl->p_cfg;
    motor_driver_extended_cfg_t const * p_extended = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;
#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)
    if (NULL != p_cfg->p_three_phase_instance)
    {
        /* Set TAUD3P pin configuration as Output Enable */
        rm_motor_driver_io_output_config(p_ctrl, true);
    }
#endif
#if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
    if (NULL != p_extended->p_tsg3_three_phase_instance)
    {
        /* Set TSG3 pin configuration as Output Enable */
        rm_motor_driver_io_output_config(p_ctrl, true);
    }

#else
    if (NULL != p_extended->p_tsg3_three_phase_instance)
    {
        /* Enable TSG3 output pins (TSG3nO1-6) */
        p_extended->p_tsg3_three_phase_instance->p_api->enable(p_extended->p_tsg3_three_phase_instance->p_ctrl);
    }
#endif

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    if (NULL != p_extended->p_gtm_three_phase_instance)
    {
        /* Enable DTM output pins */
        (void) R_GTM_DTM_SynchronousUpdate(
            p_extended->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_U]->p_ctrl,
            &motor_driver_dtm_enable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(
            p_extended->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_V]->p_ctrl,
            &motor_driver_dtm_enable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(
            p_extended->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_W]->p_ctrl,
            &motor_driver_dtm_enable_cfg);
    }
#endif

    p_ctrl->u1_flag_port_enable = 0U;
}                                      /* End of function rm_motor_driver_output_enable() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_output_disable
 * Description   : Disable PWM output
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_driver_output_disable (motor_driver_instance_ctrl_t * const p_ctrl)
{
    motor_driver_cfg_t const          * p_cfg      = (motor_driver_cfg_t const *) p_ctrl->p_cfg;
    motor_driver_extended_cfg_t const * p_extended = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;
#if (MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT)
    if (NULL != p_cfg->p_three_phase_instance)
    {
        /* Set TAUD3P pin configuration as Output Disable */
        rm_motor_driver_io_output_config(p_ctrl, false);
    }
#endif
#if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
    if (NULL != p_extended->p_tsg3_three_phase_instance)
    {
        /* Set TSG3 pin configuration as Output Disable */
        rm_motor_driver_io_output_config(p_ctrl, false);
    }

#else
    if (NULL != p_extended->p_tsg3_three_phase_instance)
    {
        /* Disable TSG3 output pins (TSG3nO1-6) */
        p_extended->p_tsg3_three_phase_instance->p_api->disable(p_extended->p_tsg3_three_phase_instance->p_ctrl);
    }
#endif

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)
    if (NULL != p_extended->p_gtm_three_phase_instance)
    {
        /* Disable DTM output pins */
        (void) R_GTM_DTM_SynchronousUpdate(
            p_extended->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_U]->p_ctrl,
            &motor_driver_dtm_disable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(
            p_extended->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_V]->p_ctrl,
            &motor_driver_dtm_disable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(
            p_extended->p_gtm_three_phase_instance[MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_W]->p_ctrl,
            &motor_driver_dtm_disable_cfg);
    }
#endif

    p_ctrl->u1_flag_port_enable = 1U;
}                                      /* End of function rm_motor_driver_output_disable() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_svpwm
 * Description  : Space vector modulation
 * Arguments    : p_f4_v_in  - Input data, in an array [Vu,Vv,Vw]
 *                p_f4_v_out - Where to store output data, in an array [Vu,Vv,Vw]
 * Return Value : None
 **********************************************************************************************************************/
static void rm_motor_driver_mod_svpwm (const float * p_f4_v_in, float * p_f4_v_out)
{
    float f4_v_max;
    float f4_v_min;
    float f4_v_com;

    /* Sort vu vv vw */
    if (p_f4_v_in[0] > p_f4_v_in[1])
    {
        f4_v_max = p_f4_v_in[0];
        f4_v_min = p_f4_v_in[1];
    }
    else
    {
        f4_v_max = p_f4_v_in[1];
        f4_v_min = p_f4_v_in[0];
    }

    /* Vcom = (Vmin + Vmax)/2 */
    if (p_f4_v_in[2] > f4_v_max)
    {
        f4_v_com = (p_f4_v_in[2] + f4_v_min) * MOTOR_DRIVER_DEF_HALF;
    }
    else if (p_f4_v_in[2] < f4_v_min)
    {
        f4_v_com = (f4_v_max + p_f4_v_in[2]) * MOTOR_DRIVER_DEF_HALF;
    }
    else
    {
        f4_v_com = (f4_v_max + f4_v_min) * MOTOR_DRIVER_DEF_HALF;
    }

    p_f4_v_out[0] = p_f4_v_in[0] - f4_v_com;
    p_f4_v_out[1] = p_f4_v_in[1] - f4_v_com;
    p_f4_v_out[2] = p_f4_v_in[2] - f4_v_com;
}                                      /* End of function rm_motor_driver_mod_svpwm() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_limit
 * Description  : Limits the duty cycle, and detect saturation (if function enabled)
 * Arguments    : p_mod     - Pointer to the modulation data structure
 *                p_f4_duty - Pointer to the input and output duty cycle array, array length = 3
 * Return Value : None
 **********************************************************************************************************************/
static inline void rm_motor_driver_mod_limit (motor_driver_modulation_t const * p_mod, float * p_f4_duty)
{
    float f4_min_duty = p_mod->f4_min_duty;
    float f4_max_duty = p_mod->f4_max_duty;

    if (p_f4_duty[0] > f4_max_duty)
    {
        p_f4_duty[0] = f4_max_duty;
    }
    else if (p_f4_duty[0] < f4_min_duty)
    {
        p_f4_duty[0] = f4_min_duty;
    }
    else
    {
        /* Do nothing */
    }

    if (p_f4_duty[1] > f4_max_duty)
    {
        p_f4_duty[1] = f4_max_duty;
    }
    else if (p_f4_duty[1] < f4_min_duty)
    {
        p_f4_duty[1] = f4_min_duty;
    }
    else
    {
        /* Do nothing */
    }

    if (p_f4_duty[2] > f4_max_duty)
    {
        p_f4_duty[2] = f4_max_duty;
    }
    else if (p_f4_duty[2] < f4_min_duty)
    {
        p_f4_duty[2] = f4_min_duty;
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_driver_mod_limit() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_run
 * Description  : Calculates duty cycle from input 3-phase voltage (bipolar)
 * Arguments    : p_ctrl        - Pointer to the motor driver module valuables
 *              : p_f4_v_in     - Pointer to the 3-phase input voltage
 *              : p_f4_duty_out - Where to store the 3-phase output duty cycle
 * Return Value : None
 **********************************************************************************************************************/
static void rm_motor_driver_mod_run (motor_driver_instance_ctrl_t * const p_ctrl,
                                     const float                        * p_f4_v_in,
                                     float                              * p_f4_duty_out)
{
    float f4_v_out[3];

    motor_driver_extended_cfg_t const * p_extended_cfg = (motor_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    if (MOTOR_DRIVER_MODULATION_METHOD_SVPWM == p_extended_cfg->modulation_method)
    {
        rm_motor_driver_mod_svpwm(p_f4_v_in, f4_v_out);
    }
    else
    {
        f4_v_out[0] = p_f4_v_in[0];
        f4_v_out[1] = p_f4_v_in[1];
        f4_v_out[2] = p_f4_v_in[2];
    }

    p_f4_duty_out[0] = (f4_v_out[0] * p_ctrl->st_modulation.f4_1_div_vdc) + p_ctrl->st_modulation.f4_neutral_duty;
    p_f4_duty_out[1] = (f4_v_out[1] * p_ctrl->st_modulation.f4_1_div_vdc) + p_ctrl->st_modulation.f4_neutral_duty;
    p_f4_duty_out[2] = (f4_v_out[2] * p_ctrl->st_modulation.f4_1_div_vdc) + p_ctrl->st_modulation.f4_neutral_duty;

    rm_motor_driver_mod_limit(&(p_ctrl->st_modulation), p_f4_duty_out);
}                                      /* End of function rm_motor_driver_mod_run() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_set_max_duty
 * Description  : Sets the maximum duty cycle
 * Arguments    : p_mod       - Pointer to the modulation data structure
 *                f4_max_duty - Maximum duty cycle to set
 * Return Value : None
 **********************************************************************************************************************/
static void rm_motor_driver_mod_set_max_duty (motor_driver_modulation_t * p_mod, float f4_max_duty)
{
    if ((NULL != p_mod) && ((f4_max_duty > 0.0F) && (f4_max_duty <= 1.0F)))
    {
        p_mod->f4_max_duty     = f4_max_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * MOTOR_DRIVER_DEF_HALF;
    }
}                                      /* End of function rm_motor_driver_mod_set_max_duty() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_set_min_duty
 * Description  : Sets the minimum duty cycle
 * Arguments    : p_mod       - Pointer to the modulation data structure
 *                f4_max_duty - Minimum duty cycle to set
 * Return Value : None
 **********************************************************************************************************************/
static void rm_motor_driver_mod_set_min_duty (motor_driver_modulation_t * p_mod, float f4_min_duty)
{
    if ((NULL != p_mod) && (f4_min_duty > 0.0F))
    {
        p_mod->f4_min_duty     = f4_min_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * MOTOR_DRIVER_DEF_HALF;
    }
}                                      /* End of function rm_motor_driver_mod_set_min_duty() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_get_voltage_multiplier
 * Description  : Gets the voltage multiplier
 * Arguments    : p_mod     - Pointer to the modulation data structure
 *                u1_method - Modulation method (SPWM or SVPWM)
 * Return Value : Voltage multiplier
 **********************************************************************************************************************/
static float rm_motor_driver_mod_get_voltage_multiplier (motor_driver_modulation_t const * p_mod, uint8_t u1_method)
{
    float f4_usable_duty_cycle;

    f4_usable_duty_cycle = (p_mod->f4_max_duty - p_mod->f4_min_duty) -
                           (MOTOR_DRIVER_MULTIPLE_TWO * p_mod->f4_voltage_error_ratio);

    if (MOTOR_DRIVER_METHOD_SVPWM == u1_method)
    {
        f4_usable_duty_cycle = f4_usable_duty_cycle * MOTOR_DRIVER_SVPWM_MULT;
    }

    return f4_usable_duty_cycle;
}                                      /* End of function rm_motor_driver_mod_get_voltage_multiplier() */

/***********************************************************************************************************************
 * Function Name: rm_motor_driver_mod_get_vamax
 * Description  : Gets the maximum magnitude of voltage vector
 * Arguments    : p_mod     - The pointer to the modulation data structure
 *                u1_method - Modulation method (SPWM or SVPWM)
 * Return Value : The maximum magnitude of voltage vector
 **********************************************************************************************************************/
static float rm_motor_driver_mod_get_vamax (motor_driver_modulation_t const * p_mod, uint8_t u1_method)
{
    float ret = (MOTOR_DRIVER_VDC_TO_VAMAX_MULT * p_mod->f4_vdc);

    ret *= rm_motor_driver_mod_get_voltage_multiplier(p_mod, u1_method);

    return ret;
}                                      /* End of function rm_motor_driver_mod_get_vamax() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_cyclic
 * Description   : Cyclic process for driver accsess (Call at A/D conversion finish interrupt)
 * Arguments     : p_args - The pointer to arguments of A/D conversion finish intterupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_driver_cyclic (adc_callback_args_t * p_args)
{
    motor_driver_instance_ctrl_t * const p_instance = (motor_driver_instance_ctrl_t *) (void *) p_args->p_context;
    motor_driver_callback_args_t         temp_args_t;

    /* Check NULL pointer */
    if (NULL != p_instance)
    {
        /* Get A/D converted data (Phase current & main line voltage) */
        rm_motor_driver_current_get(p_instance);

        if (MOTOR_DRIVER_OPEN == p_instance->open)
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_DRIVER_EVENT_FORWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            /* Perform current control process (if set) */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_DRIVER_EVENT_CURRENT;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            /* PWM modulation */
            if (MOTOR_DRIVER_FLG_SET == p_instance->u1_flag_offset_calc)
            {
                rm_motor_driver_modulation(p_instance);
            }

            /* Invoke the callback function if it is set. */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_DRIVER_EVENT_BACKWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }
        }
    }
}                                      /* End of function rm_motor_driver_cyclic() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_adc_open
 * Description   : Open operation with adc_b module
 * Arguments     : p_cfg           - The pointer to configuration data
 * Return Value  : FSP_SUCCESS - ADC dirver has been opened successfully.
 *               : Others      - Error returned from the ADC driver.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_driver_adc_open (motor_driver_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_driver_extended_cfg_t const * p_extended_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    /* Start ADC module */
    if (NULL != p_cfg->p_adc_instance)
    {
        err = p_cfg->p_adc_instance->p_api->open(p_cfg->p_adc_instance->p_ctrl, p_cfg->p_adc_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            /* Config virtual ADC channels */
            err = p_cfg->p_adc_instance->p_api->scanCfg(p_cfg->p_adc_instance->p_ctrl,
                                                        p_cfg->p_adc_instance->p_scan_group_cfg);
        }

        if (FSP_SUCCESS == err)
        {
            /* Start scan group for measuring phase current value in case 1-shunt
             *  and for phase current and VDC in case 2/3-shunts */
            err =
                p_cfg->p_adc_instance->p_api->scanGroupStart(p_cfg->p_adc_instance->p_ctrl, p_extended_cfg->adc_group);
        }

        if (FSP_SUCCESS == err)
        {
            if (MOTOR_DRIVER_SHUNT_TYPE_1_SHUNT == p_cfg->shunt)
            {
                /* Start scan group for measuring VDC value in case 1-shunt */
                err = p_cfg->p_adc_instance->p_api->scanGroupStart(p_cfg->p_adc_instance->p_ctrl,
                                                                   p_extended_cfg->adc_group_continuous);
            }
        }
    }

    return err;
}                                      /* End of function rm_motor_driver_adc_open() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_adc_close
 * Description   : Close operation with adc_b module
 * Arguments     : p_instance_ctrl - The pointer to instance control
 * Return Value  : FSP_SUCCESS - ADC dirver has been closed successfully.
 *               : Others      - Error returned from the ADC driver.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_driver_adc_close (motor_driver_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_driver_cfg_t const * p_cfg = (motor_driver_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Close ADC module */
    if (NULL != p_cfg->p_adc_instance)
    {
        err = p_cfg->p_adc_instance->p_api->close(p_cfg->p_adc_instance->p_ctrl);
    }

    return err;
}                                      /* End of function rm_motor_driver_adc_close() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_adc_trigger
 * Description   : Cyclic trigger for adc scan (Call at peak or trough interrupt)
 * Arguments     : p_args - The pointer to arguments of peak/trough interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_driver_adc_trigger (timer_callback_args_t * p_args)
{
    motor_driver_instance_ctrl_t * const p_driver_instance = /* PRQA S 3678 # Advisory R-8.13 */
                                                             (motor_driver_instance_ctrl_t *) (void *) p_args->p_context;

    FSP_PARAMETER_NOT_USED(p_args);

    if (MOTOR_DRIVER_OPEN == p_driver_instance->open)
    {
        motor_driver_adc_sg_status_t        sg_status       = ADC_SG_STATUS_ACTIVE;
        adc_instance_t const              * p_adc_instance  = p_driver_instance->p_cfg->p_adc_instance;
        motor_driver_extended_cfg_t const * p_driver_extend =
            (motor_driver_extended_cfg_t const *) p_driver_instance->p_cfg->p_extend;

        /* Start ADC Scan group by SW scan */
        (void) R_ADC_ScanGroupStatusGet(p_adc_instance->p_ctrl, p_driver_extend->adc_group, &sg_status); /* PRQA S 3469 # Advisory D-4.9 */

        /* If last scan request is stuck, abort it to start new scan */
        if (sg_status == ADC_SG_STATUS_ACTIVE)
        {
            /* Stop if any ADC Scan group is stuck or pending to start new scan request */
            (void) R_ADC_ScanGroupStop(p_adc_instance->p_ctrl, p_driver_extend->adc_group); /* PRQA S 3469 # Advisory D-4.9 */
        }

        p_adc_instance->p_api->scanGroupStart(p_adc_instance->p_ctrl, p_driver_extend->adc_group);
    }
}                                      /* End of function rm_motor_driver_adc_trigger() */

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_adc_sw_trigger_method_check
 * Description   : Checking if ADC is triggered by software.
 * Arguments     : p_adc_sg_cfg - The pointer to scan groups of ADC
 * Return Value  : ADC software trigger information.
 **********************************************************************************************************************/
static bool rm_motor_driver_adc_sw_trigger_method_check (motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg)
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

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3)

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_tsg3_open
 * Description   : Open operation with TSG3 module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : FSP_SUCCESS - TSG3 dirver has been opened successfully.
 *               : Others      - Error returned from the TSG3 driver.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_driver_tsg3_open (motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                            motor_driver_cfg_t const * const     p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_driver_extended_cfg_t const * p_extended_cfg  = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;
    timer_instance_t const            * p_tsg3_instance = p_extended_cfg->p_tsg3_three_phase_instance;

    if (NULL != p_tsg3_instance)
    {
        /* Initialize the TSG3 module */
        err = p_tsg3_instance->p_api->open(p_tsg3_instance->p_ctrl, p_tsg3_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            if (NULL != p_cfg->p_adc_instance)
            {
                motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
                    (motor_driver_adc_sg_cfg_t const *) p_cfg->p_adc_instance->p_scan_group_cfg;

                /* Check if trigger ADC by hardware or software */
                bool adc_sw_trigger_method_check = rm_motor_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

                if ((adc_sw_trigger_method_check) && (MOTOR_DRIVER_SHUNT_TYPE_1_SHUNT != p_instance_ctrl->p_cfg->shunt))
                {
                    /* Set callback function for TSG3 peak/valley interrupt if trigger ADC by software */
                    err = p_tsg3_instance->p_api->callbackSet(p_tsg3_instance->p_ctrl,
                                                              &rm_motor_driver_adc_trigger,
                                                              p_instance_ctrl,
                                                              &(p_instance_ctrl->timer_callback_args));
                }

                if ((MOTOR_DRIVER_SHUNT_TYPE_1_SHUNT == p_instance_ctrl->p_cfg->shunt) &&
                    (!adc_sw_trigger_method_check))
                {
                    err = p_tsg3_instance->p_api->callbackSet(p_tsg3_instance->p_ctrl,
                                                              &rm_motor_driver_1shunt_adc_measurement_cyclic,
                                                              p_instance_ctrl,
                                                              &(p_instance_ctrl->timer_callback_args));
                }
            }
        }
    }

    return err;
}                                      /* End of function rm_motor_driver_tsg3_open() */

#endif                                 /* End of #if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3) */

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P)

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_taud3p_open
 * Description   : Open operation of TAUD3P module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : FSP_SUCCESS - TAUD three phase dirver has been opened successfully.
 *               : Others      - Error returned from the TAUD three phase driver.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_driver_taud3p_open (motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                              motor_driver_cfg_t const * const     p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    three_phase_instance_t const          * p_three_phase               = p_cfg->p_three_phase_instance;
    taud_three_phase_extended_cfg_t const * p_taud_three_phase_extended =
        (taud_three_phase_extended_cfg_t const *) p_three_phase->p_cfg->p_extend;

    /* TAUD three phase module */
    if (NULL != p_cfg->p_three_phase_instance)
    {
        /* Call Open API of TAUD Three Phase */
        err = p_cfg->p_three_phase_instance->p_api->open(p_cfg->p_three_phase_instance->p_ctrl,
                                                         p_cfg->p_three_phase_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            if (NULL != p_cfg->p_adc_instance)
            {
                motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
                    (motor_driver_adc_sg_cfg_t const *) p_cfg->p_adc_instance->p_scan_group_cfg;

                if ((MOTOR_DRIVER_SHUNT_TYPE_2_SHUNT == p_cfg->shunt) ||
                    (MOTOR_DRIVER_SHUNT_TYPE_3_SHUNT == p_cfg->shunt))
                {
                    /* Check if trigger ADC by hardware or software */
                    bool adc_sw_trigger_method_check = rm_motor_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

                    if (adc_sw_trigger_method_check)
                    {
                        /* Set callback function for peak/trough interrupt if trigger ADC by software */
                        err = p_taud_three_phase_extended->p_tapa_taud->p_api->callbackSet(
                            p_taud_three_phase_extended->p_tapa_taud->p_ctrl,
                            &rm_motor_driver_adc_trigger,
                            p_instance_ctrl,
                            &(p_instance_ctrl->timer_callback_args));
                    }
                }
            }
        }
    }

    return err;
}                                      /* End of function rm_motor_driver_taud3p_open() */

#endif                                 /* End of #if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD3P) */

#if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM)

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_adc_sw_trigger_callback_set
 * Description   : Assigning ADC software trigger to callack of a timer interrupt.
 * Arguments     : p_instance_ctrl  - The pointer to motor driver instance control.
 *               : p_adc_sg_cfg     - The pointer to scan groups of ADC.
 *               : p_timer_instance - The pointer to timer instance that trigger interrupt.
 * Return Value  : FSP_SUCCESS - Callback is set successfully or it is ADC hardware trigger.
 *               : Others      - Error returned from the underlying driver.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_driver_adc_sw_trigger_callback_set (motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                              motor_driver_adc_sg_cfg_t const    * p_adc_sg_cfg,
                                                              timer_instance_t const             * p_timer_instance)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Check if trigger ADC by hardware or software */
    bool adc_sw_trigger_method_check = rm_motor_driver_adc_sw_trigger_method_check(p_adc_sg_cfg);

    if (adc_sw_trigger_method_check)
    {
        /* If it is ADC scan trigger by software, assign ADC trigger to callback of PWM timer interrupt */
        err = p_timer_instance->p_api->callbackSet(p_timer_instance->p_ctrl,
                                                   &rm_motor_driver_adc_trigger,
                                                   p_instance_ctrl,
                                                   &(p_instance_ctrl->timer_callback_args));
    }
    else
    {
        /* If it is hardware trigger, skip setting callback to timer interrupt */
    }

    return err;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_driver_gtm_open
 * Description   : Open operation of GTM module (Sub-module: ATOM, DTM)
 *                  and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : FSP_SUCCESS - GTM and sub-modules dirver has been opened successfully.
 *               : Others      - Error returned from the GTM driver or one of GTM sub-modules.
 **********************************************************************************************************************/
static fsp_err_t rm_motor_driver_gtm_open (motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                           motor_driver_cfg_t const * const     p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_driver_extended_cfg_t const * p_extended_cfg = (motor_driver_extended_cfg_t const *) p_cfg->p_extend;
    timer_instance_t const * const    * p_gtm_instance = p_extended_cfg->p_gtm_three_phase_instance;
    uint8_t gtm_submodule;

    if (NULL != p_gtm_instance)
    {
        for (gtm_submodule = (uint8_t) MOTOR_DRIVER_GTM_SUBMODULE_GTM;
             gtm_submodule < (uint8_t) MOTOR_DRIVER_GTM_SUBMODULE_NUMBER;
             gtm_submodule++)
        {
            if (NULL != p_gtm_instance[gtm_submodule])
            {
                if (FSP_SUCCESS == err)
                {
                    err =
                        p_gtm_instance[gtm_submodule]->p_api->open(p_gtm_instance[gtm_submodule]->p_ctrl,
                                                                   p_gtm_instance[gtm_submodule]->p_cfg);
                }
            }
        }

        /* Used ATOM channel phase U to trigger ADC by software */
        if ((FSP_SUCCESS == err) && (NULL != p_cfg->p_adc_instance))
        {
            motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
                (motor_driver_adc_sg_cfg_t const *) p_cfg->p_adc_instance->p_scan_group_cfg;

            err =
                rm_motor_driver_adc_sw_trigger_callback_set(p_instance_ctrl, p_adc_sg_cfg,
                                                            p_gtm_instance[MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_U]);
        }
    }

    return err;
}                                      /* End of function rm_motor_driver_gtm_open() */

#endif                                 /* End of #if (1 == MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM) */
