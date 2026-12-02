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
#include "rm_stepper_motor_driver.h"   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SMDR" in ASCII, used to determine if channel is open */
#define STEPPER_MOTOR_DRIVER_OPEN            (0x534D4452U)
#define STEPPER_MOTOR_DRIVER_CLOSE           (0U)

#define STEPPER_MOTOR_DRIVER_FLG_CLR         (0U)    /* For flag clear */
#define STEPPER_MOTOR_DRIVER_FLG_SET         (1U)    /* For flag set */

#define STEPPER_MOTOR_DRIVER_KHZ_TRANS       (1000U) /* x1000 */

#define STEPPER_MOTOR_DRIVER_DEF_HALF        (0.5F)  /* PRQA S 1534 EOF # Advisory R-2.5 */
#define STEPPER_MOTOR_DRIVER_MULTIPLE_TWO    (2.0F)

#ifndef STEPPER_MOTOR_DRIVER_ERROR_RETURN
 #define STEPPER_MOTOR_DRIVER_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT == (1)) /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
 #define STEPPER_MOTOR_DRIVER_IO_PORT_MASK              (BSP_IO_PORT_GROUP_MASK | BSP_IO_PORT_TYPE_MASK | \
                                                         BSP_IO_PORT_PWE_MASK)

 #define STEPPER_MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE    ((uint32_t) IOPORT_CFG_PORT_DIRECTION_INPUT)
 #define STEPPER_MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE     (~((uint32_t) IOPORT_CFG_PORT_DIRECTION_INPUT))

/* Mask for pin to operate as a GPIO pin */
 #define STEPPER_MOTOR_DRIVER_IO_PORT_GPIO_MASK         (~((uint32_t) IOPORT_CFG_PERIPHERAL_PIN))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Migrate ADCK and ADCJ to be generic ADC that Stepper Motor Driver uses */
#if (1U == BSP_FEATURE_ADCJ_HWIP_SUPPORT)
typedef adcj_sg_status_t      stepper_motor_driver_adc_sg_status_t;
typedef adcj_sg_cfg_t         stepper_motor_driver_adc_sg_cfg_t;
typedef adcj_sg_generic_cfg_t stepper_motor_driver_adc_sg_generic_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCJ_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3472 EOF # Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCJ_ScanGroupStop(__VA_ARGS__)

 #define ADC_NUMBER_OF_SG            (ADCJ_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW    (ADCJ_SG_TRIGGER_METHOD_SW)
#endif
#if (1U == BSP_FEATURE_ADCK_HWIP_SUPPORT)
typedef adck_sg_status_t      stepper_motor_driver_adc_sg_status_t;
typedef adck_sg_cfg_t         stepper_motor_driver_adc_sg_cfg_t;
typedef adck_sg_generic_cfg_t stepper_motor_driver_adc_sg_generic_cfg_t;

 #define R_ADC_ScanGroupStatusGet(...)    R_ADCK_ScanGroupStatusGet(__VA_ARGS__) /* PRQA S 3472 EOF # Advisory D-4.9 */
 #define R_ADC_ScanGroupStop(...)         R_ADCK_ScanGroupStop(__VA_ARGS__)

 #define ADC_NUMBER_OF_SG                                  (ADCK_NUMBER_OF_SG)
 #define ADC_SG_TRIGGER_METHOD_SW                          (ADCK_SG_TRIGGER_METHOD_SW)
#endif

/** The status of scan group in ADC */
#define ADC_SG_STATUS_ACTIVE                               ((stepper_motor_driver_adc_sg_status_t) 1U) ///< Scan group is in active state
#define STEPPER_MOTOR_DRIVER_ADC_GROUP_MASK_TO_INDEX(mask) \
    (((mask) == ADC_GROUP_MASK_0) ? 0U :                   \
     ((mask) == ADC_GROUP_MASK_1) ? 1U :                   \
     ((mask) == ADC_GROUP_MASK_2) ? 2U :                   \
     ((mask) == ADC_GROUP_MASK_3) ? 3U : 4U)

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
 #define STEPPER_MOTOR_DRIVER_SECONDS_PER_MINUTE           (60U)
 #define STEPPER_MOTOR_DRIVER_FULL_STEP_SEQUENCE_LENGTH    (4U)
 #define STEPPER_MOTOR_DRIVER_HALF_STEP_SEQUENCE_LENGTH    (8U)
 #define STEPPER_MOTOR_DRIVER_PERIOD_MIN                   (1U)
#endif

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void rm_stepper_motor_driver_cyclic(adc_callback_args_t * p_args);

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
void rm_stepper_motor_driver_step_cyclic(timer_callback_args_t * p_args);

#endif

void        rm_stepper_motor_driver_adc_trigger(timer_callback_args_t * p_args);
static bool rm_stepper_motor_driver_adc_sw_trigger_method_check(
    stepper_motor_driver_adc_sg_generic_cfg_t const * p_adc_sg_cfg);

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
static fsp_err_t rm_stepper_motor_driver_tsg3_open(stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                   stepper_motor_driver_cfg_t const * const     p_cfg);

#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
static fsp_err_t rm_stepper_motor_driver_gtm_open(stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                  stepper_motor_driver_cfg_t const * const     p_cfg);
static fsp_err_t rm_stepper_motor_driver_adc_sw_trigger_callback_set(
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    stepper_motor_driver_adc_sg_cfg_t const    * p_adc_sg_cfg,
    timer_instance_t const                     * p_timer_instance);

#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
static fsp_err_t rm_stepper_motor_driver_taud_open(stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                   stepper_motor_driver_cfg_t const * const     p_cfg);

#endif

static fsp_err_t rm_stepper_motor_driver_adc_open(stepper_motor_driver_cfg_t const * const p_cfg);

static void rm_stepper_motor_driver_reset(stepper_motor_driver_instance_ctrl_t * const p_ctrl);     /* PRQA S 1710 EOF # Advisory D-4.5 */

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
static void rm_stepper_motor_driver_set_duty(stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                             float                                        f_duty_a, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                             float                                        f_duty_b);
static void rm_stepper_motor_driver_modulation(stepper_motor_driver_instance_ctrl_t * const p_ctrl);

/* Modulation functions */
static void rm_stepper_motor_driver_mod_run(stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                            const float                                * p_f4_v_in,
                                            float                                      * p_f4_duty_out);
static void rm_stepper_motor_driver_mod_set_max_duty(stepper_motor_driver_modulation_t * p_mod, float f4_max_duty);
static void rm_stepper_motor_driver_mod_set_min_duty(stepper_motor_driver_modulation_t * p_mod, float f4_min_duty);

static float rm_stepper_motor_driver_mod_get_vamax(stepper_motor_driver_modulation_t const * p_mod);
static float rm_stepper_motor_driver_mod_get_voltage_multiplier(stepper_motor_driver_modulation_t const * p_mod);

#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
static void rm_stepper_motor_driver_open_loop_tsg3_set_duty(
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    uint8_t const                              * p_sequence,
    float                                        duty_cycle_a,
    /* PRQA S 5209 EOF # Advisory D-4.6 */
    float duty_cycle_b);

 #endif
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
static void rm_stepper_motor_driver_open_loop_gtm_set_duty(stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                           uint8_t const                              * p_sequence,
                                                           float                                        duty_cycle_a, /* PRQA S 5209 EOF # Advisory D-4.6 */
                                                           float                                        duty_cycle_b);

 #endif
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
static void rm_stepper_motor_driver_open_loop_taud_set_duty(
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    uint8_t const                              * p_sequence,
    float                                        duty_cycle_a,
    /* PRQA S 5209 EOF # Advisory D-4.6 */
    float duty_cycle_b);

 #endif
static void rm_stepper_motor_driver_open_loop_set_all_duty(stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                           uint8_t const                              * p_sequence,
                                                           float                                        duty_cycle_a,
                                                           float                                        duty_cycle_b);

#endif

static void rm_stepper_motor_driver_current_get(stepper_motor_driver_instance_ctrl_t * const p_ctrl);

#if (STEPPER_MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT == (1))
static void      rm_stepper_motor_driver_pin_cfg(bsp_io_port_pin_t pin, uint32_t cfg);
static fsp_err_t rm_stepper_motor_driver_get_pin_peripheral_cfg(ioport_cfg_t const * p_pin_table,
                                                                bsp_io_port_pin_t    pin,
                                                                uint32_t           * p_cfg);
static void rm_stepper_motor_driver_pin_list_get(stepper_motor_driver_extended_cfg_t const * p_ext,
                                                 bsp_io_port_pin_t                           pins[STEPPER_MOTOR_DRIVER_PIN_NUM]);
static fsp_err_t rm_stepper_motor_driver_pin_cfg_load(stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                                      stepper_motor_driver_extended_cfg_t const  * p_ext);

static void rm_stepper_motor_driver_io_output_config(stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                                     bool                                         enable_flag);

#endif
static void rm_stepper_motor_driver_output_enable(stepper_motor_driver_instance_ctrl_t * const p_ctrl);
static void rm_stepper_motor_driver_output_disable(stepper_motor_driver_instance_ctrl_t * const p_ctrl);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))

static const uint8_t g_neutral_sequence[4] =
{
    1, 1, 1, 1
};

static const uint8_t g_full_step_sequence[4][4] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {1, 0, 1, 0},                                 // Step 0: AP BP
    {0, 1, 1, 0},                                 // Step 1: AN BP
    {0, 1, 0, 1},                                 // Step 2: AN BN
    {1, 0, 0, 1},                                 // Step 3: AP BN
};

static const uint8_t g_half_step_sequence[8][4] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {1, 0, 0, 0},                                 // Step 0: AP
    {1, 0, 1, 0},                                 // Step 1: AP BP
    {0, 0, 1, 0},                                 // Step 2: BP
    {0, 1, 1, 0},                                 // Step 3: AN BP
    {0, 1, 0, 0},                                 // Step 4: AN
    {0, 1, 0, 1},                                 // Step 5: AN BN
    {0, 0, 0, 1},                                 // Step 6: BN
    {1, 0, 0, 1},                                 // Step 7: AP BN
};
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))

/* DTM configuration that set output pins to Low */
static gtm_dtm_shadow_register_t stepper_motor_driver_dtm_disable_cfg = /* PRQA S 3218 # Advisory R-8.9 */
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
static gtm_dtm_shadow_register_t stepper_motor_driver_dtm_enable_cfg = /* PRQA S 3218 # Advisory R-8.9 */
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

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const stepper_motor_driver_api_t g_stepper_motor_driver_on_stepper_motor_driver = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                 = RM_STEPPER_MOTOR_DRIVER_Open,                         /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                = RM_STEPPER_MOTOR_DRIVER_Close,
    .reset                = RM_STEPPER_MOTOR_DRIVER_Reset,
    .phaseVoltageSet      = RM_STEPPER_MOTOR_DRIVER_PhaseVoltageSet,
    .currentGet           = RM_STEPPER_MOTOR_DRIVER_CurrentGet,
    .flagCurrentOffsetGet = RM_STEPPER_MOTOR_DRIVER_FlagCurrentOffsetGet,
    .currentOffsetRestart = RM_STEPPER_MOTOR_DRIVER_CurrentOffsetRestart,
    .parameterUpdate      = RM_STEPPER_MOTOR_DRIVER_ParameterUpdate,
    .speedSet             = RM_STEPPER_MOTOR_DRIVER_SpeedSet,
    .stepSet              = RM_STEPPER_MOTOR_DRIVER_StepSet,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup STEPPER_MOTOR_DRIVER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Stepper Motor Driver module. Implements @ref stepper_motor_driver_api_t::open.
 *
 * @retval FSP_SUCCESS              Stepper Motor Driver successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_Open (stepper_motor_driver_ctrl_t * const      p_ctrl,                            /* PRQA S 1505 EOF # Advisory R-8.7 */
                                        stepper_motor_driver_cfg_t const * const p_cfg)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
#endif

    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    fsp_err_t err = FSP_SUCCESS;

    p_instance_ctrl->p_cfg = p_cfg;

#if (STEPPER_MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT == (1))

    /* Port pin configuration load */
    if (0U != ((uint32_t) p_extended_cfg->pin_ap_h))
    {
        err = rm_stepper_motor_driver_pin_cfg_load(p_ctrl, p_extended_cfg); /* PRQA S 0317 # Advisory R-11.5 */
    }
#endif
    p_instance_ctrl->u2_carrier_base =
        (uint16_t) (p_extended_cfg->u2_pwm_timer_freq * STEPPER_MOTOR_DRIVER_KHZ_TRANS /
                    p_extended_cfg->u2_pwm_carrier_freq / (uint16_t) STEPPER_MOTOR_DRIVER_MULTIPLE_TWO);
    p_instance_ctrl->u2_deadtime_count = p_extended_cfg->u2_deadtime;

    rm_stepper_motor_driver_reset(p_instance_ctrl);

    p_instance_ctrl->st_modulation = p_extended_cfg->mod_param;

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
    if (FSP_SUCCESS == err)
    {
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation),
                                                     p_extended_cfg->mod_param.f4_max_duty);
            rm_stepper_motor_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation),
                                                     p_extended_cfg->mod_param.f4_min_duty);
        }
    }
#endif
    if (FSP_SUCCESS == err)
    {
        /* Open ADC module */
        err = rm_stepper_motor_driver_adc_open(p_cfg);

        /* ADC first scan completed, read and process initial value */
        rm_stepper_motor_driver_current_get(p_instance_ctrl);
    }

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
    if (FSP_SUCCESS == err)
    {
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
        {
            /* Open Timer module */
            if (NULL != p_extended_cfg->p_timer_instance)
            {
                err = p_extended_cfg->p_timer_instance->p_api->open(p_extended_cfg->p_timer_instance->p_ctrl,
                                                                    p_extended_cfg->p_timer_instance->p_cfg);
            }
        }
    }
#endif

    /* Open Three Phase output module */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
    if (FSP_SUCCESS == err)
    {
        if ((NULL != p_extended_cfg->p_tsg3_three_phase_a_instance) &&
            (NULL != p_extended_cfg->p_tsg3_three_phase_b_instance))
        {
            err = rm_stepper_motor_driver_tsg3_open(p_instance_ctrl, p_cfg);
        }
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_gtm_pwm_instance)
        {
            err = rm_stepper_motor_driver_gtm_open(p_instance_ctrl, p_cfg);
        }
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_taud_pwm_instance)
        {
            err = rm_stepper_motor_driver_taud_open(p_instance_ctrl, p_cfg);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_set_duty(p_instance_ctrl,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty);
        }
#endif
#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_open_loop_set_all_duty(p_instance_ctrl,
                                                           g_neutral_sequence,
                                                           p_instance_ctrl->st_modulation.f4_neutral_duty,
                                                           p_instance_ctrl->st_modulation.f4_neutral_duty);
        }
#endif

        /* Prevents the PWM control signal from being generated prematurely when configuration is not yet complete */
        /* Avoids the phenomenon of the motor starting unexpectedly while the system is in an unready state */
        rm_stepper_motor_driver_output_disable(p_instance_ctrl);

        /* Initialize the PIC module */
        /* Open PIC module that also synchronous start for both TGS3 channel */

        if (NULL != p_extended_cfg->p_pic_instance)
        {
            err = p_extended_cfg->p_pic_instance->p_api->open(p_extended_cfg->p_pic_instance->p_ctrl,
                                                              p_extended_cfg->p_pic_instance->p_cfg);
        }
    }

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_gtm_pwm_instance)
        {
            err =
                p_extended_cfg->p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_api->
                start(p_extended_cfg->p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_ctrl);
        }
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_taud_pwm_instance)
        {
            err =
                p_extended_cfg->p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->
                start(p_extended_cfg->p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl);
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_output_enable(p_instance_ctrl);
        }
#endif

        /* Mark driver as open */
        p_instance_ctrl->open = STEPPER_MOTOR_DRIVER_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Stepper Motor Driver Module. Implements @ref stepper_motor_driver_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_Close (stepper_motor_driver_ctrl_t * const p_ctrl)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_driver_cfg_t const * p_cfg =
        (stepper_motor_driver_cfg_t const *) p_instance_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    fsp_err_t err = FSP_SUCCESS;

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    timer_instance_t const * const * p_gtm_instance = p_extended_cfg->p_gtm_pwm_instance;
    uint8_t gtm_submodule;
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))

    /* Pointer for TAUD instance pointer array */
    timer_instance_t const * const * p_taud_instance = p_extended_cfg->p_taud_pwm_instance;

    /* Pointer for TAPA support module */
    tapa_instance_t const * p_tapa_instance = p_extended_cfg->p_taud_tapa;
#endif

    rm_stepper_motor_driver_output_disable(p_instance_ctrl);

    rm_stepper_motor_driver_reset(p_instance_ctrl);

    /* Close ADC module */
    if (NULL != p_cfg->p_adc_instance)
    {
        err = p_cfg->p_adc_instance->p_api->close(p_cfg->p_adc_instance->p_ctrl);
    }

    /* Close the PIC module */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_extended_cfg->p_pic_instance)
        {
            err = p_extended_cfg->p_pic_instance->p_api->close(p_extended_cfg->p_pic_instance->p_ctrl);
        }
    }

    /* Close Timer PWM module */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
    if (FSP_SUCCESS == err)
    {
        if ((NULL != p_extended_cfg->p_tsg3_three_phase_a_instance) &&
            (NULL != p_extended_cfg->p_tsg3_three_phase_b_instance))
        {
            err = p_extended_cfg->p_tsg3_three_phase_a_instance->p_api->close(
                p_extended_cfg->p_tsg3_three_phase_a_instance->p_ctrl);

            if (FSP_SUCCESS == err)
            {
                err = p_extended_cfg->p_tsg3_three_phase_b_instance->p_api->close(
                    p_extended_cfg->p_tsg3_three_phase_b_instance->p_ctrl);
            }
        }
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_gtm_instance)
        {
            for (gtm_submodule = 0U;
                 gtm_submodule < (uint8_t) STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_NUMBER; /* PRQA S 4342 EOF # Advisory R-10.5 */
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
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_taud_instance)
        {
            err =
                p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->close(p_taud_instance[
                                                                                                   STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl);
        }
    }

    if (FSP_SUCCESS == err)
    {
        if (NULL != p_tapa_instance)
        {
            err = p_tapa_instance->p_api->close(p_tapa_instance->p_ctrl);
        }
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
    {
        if (FSP_SUCCESS == err)
        {
            if (NULL != p_extended_cfg->p_timer_instance)
            {
                err = p_extended_cfg->p_timer_instance->p_api->close(p_extended_cfg->p_timer_instance->p_ctrl);
            }
        }
    }
#endif

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = STEPPER_MOTOR_DRIVER_CLOSE;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Stepper Motor Driver Module. Implements @ref stepper_motor_driver_api_t::reset.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_Reset (stepper_motor_driver_ctrl_t * const p_ctrl)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;
    fsp_err_t err = FSP_SUCCESS;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_driver_cfg_t const * p_cfg =
        (stepper_motor_driver_cfg_t const *) p_instance_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
    {
        rm_stepper_motor_driver_open_loop_set_all_duty(p_instance_ctrl,
                                                       g_neutral_sequence,
                                                       p_instance_ctrl->st_modulation.f4_neutral_duty,
                                                       p_instance_ctrl->st_modulation.f4_neutral_duty);

        /* Stop timer */
        err = p_extended_cfg->p_timer_instance->p_api->stop(p_extended_cfg->p_timer_instance->p_ctrl);
    }
#endif

    if (FSP_SUCCESS == err)
    {
#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_set_duty(p_instance_ctrl,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty);
        }
#endif
        rm_stepper_motor_driver_output_disable(p_instance_ctrl);

        rm_stepper_motor_driver_reset(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set Phase Voltage Data to calculate PWM duty. Implements @ref stepper_motor_driver_api_t::phaseVoltageSet
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_INVALID_STATE    API not valid in the current state.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_PhaseVoltageSet (stepper_motor_driver_ctrl_t * const p_ctrl,
                                                   float const                         a_voltage,
                                                   float const                         b_voltage)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Return error if motor is running */
    if ((STEPPER_MOTOR_DRIVER_FLG_SET == p_instance_ctrl->u1_active) &&
        (STEPPER_MOTOR_DRIVER_FLG_SET == p_instance_ctrl->u1_flag_offset_calc))
    {
        return FSP_ERR_INVALID_STATE;
    }

    /* Check phase A input voltage */
    if (a_voltage > p_instance_ctrl->f_vdc_ad)
    {
        p_instance_ctrl->f_v_ref_a = p_instance_ctrl->f_vdc_ad;
    }
    else
    {
        p_instance_ctrl->f_v_ref_a = a_voltage;
    }

    /* Check phase B input voltage */
    if (b_voltage > p_instance_ctrl->f_vdc_ad)
    {
        p_instance_ctrl->f_v_ref_b = p_instance_ctrl->f_vdc_ad;
    }
    else
    {
        p_instance_ctrl->f_v_ref_b = b_voltage;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get calculated phase Current, Vdc & Va_max data. Implements @ref stepper_motor_driver_api_t::currentGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_CurrentGet (stepper_motor_driver_ctrl_t * const        p_ctrl, /* PRQA S 3673 EOF # Advisory R-8.13 */
                                              stepper_motor_driver_current_get_t * const p_current_get)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl =                               /* PRQA S 3678 EOF # Advisory R-8.13 */
                                                                   (stepper_motor_driver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(NULL != p_current_get, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_current_get->ia = p_instance_ctrl->f_ia_ad;
    p_current_get->ib = p_instance_ctrl->f_ib_ad;

    p_current_get->vdc = p_instance_ctrl->f_vdc_ad;

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
    stepper_motor_driver_cfg_t const * p_cfg =
        (stepper_motor_driver_cfg_t const *) p_instance_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
    {
        p_current_get->va_max = rm_stepper_motor_driver_mod_get_vamax(&(p_instance_ctrl->st_modulation));
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get the flag of finish current offset detection. Implements @ref stepper_motor_driver_api_t::flagCurrentOffsetGet
 *
 * @retval FSP_SUCCESS              Successful data get.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_FlagCurrentOffsetGet (stepper_motor_driver_ctrl_t * const p_ctrl,
                                                        uint8_t * const                     p_flag_offset)
{
    uint16_t u2_temp_offset_count = 0U;
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(NULL != p_flag_offset, FSP_ERR_INVALID_ARGUMENT);
#endif

    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Enable PWM output */
    if (STEPPER_MOTOR_DRIVER_FLG_SET == p_instance_ctrl->u1_flag_port_enable)
    {
        rm_stepper_motor_driver_output_enable(p_instance_ctrl);
    }

    /* Measure current A/D offset */
    if (STEPPER_MOTOR_DRIVER_FLG_CLR == p_instance_ctrl->u1_flag_offset_calc)
    {
        /* Output neutral PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_set_duty(p_instance_ctrl,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty,
                                             p_instance_ctrl->st_modulation.f4_neutral_duty);
        }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
        if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
        {
            rm_stepper_motor_driver_open_loop_set_all_duty(p_instance_ctrl,
                                                           g_neutral_sequence,
                                                           p_instance_ctrl->st_modulation.f4_neutral_duty,
                                                           p_instance_ctrl->st_modulation.f4_neutral_duty);
        }
#endif
        if (p_instance_ctrl->u2_skip_offset_sample > p_extended_cfg->u2_offset_initial_skip_count)
        {
            u2_temp_offset_count = p_extended_cfg->u2_offset_calc_count;

            if (p_instance_ctrl->u2_offset_calc_times < u2_temp_offset_count)
            {
                p_instance_ctrl->f_sum_ia_ad += p_instance_ctrl->f_ia_raw_ad;
                p_instance_ctrl->f_sum_ib_ad += p_instance_ctrl->f_ib_raw_ad;

                p_instance_ctrl->u2_offset_calc_times++;
            }
            else
            {
                p_instance_ctrl->f_offset_ia = p_instance_ctrl->f_sum_ia_ad / (float) u2_temp_offset_count;
                p_instance_ctrl->f_offset_ib = p_instance_ctrl->f_sum_ib_ad / (float) u2_temp_offset_count;

                p_instance_ctrl->u1_flag_offset_calc = STEPPER_MOTOR_DRIVER_FLG_SET;
            }
        }
        else
        {
            p_instance_ctrl->u2_skip_offset_sample++;
        }
    }

    *p_flag_offset = p_instance_ctrl->u1_flag_offset_calc;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Restart the current offset detection. Implements @ref stepper_motor_driver_api_t::currentOffsetRestart
 *
 * @retval FSP_SUCCESS              Successfully restarted.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_CurrentOffsetRestart (stepper_motor_driver_ctrl_t * const p_ctrl)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->u1_flag_offset_calc  = STEPPER_MOTOR_DRIVER_FLG_CLR;
    p_instance_ctrl->u2_offset_calc_times = 0U;

    p_instance_ctrl->f_offset_ia = 0.0F;
    p_instance_ctrl->f_offset_ib = 0.0F;

    p_instance_ctrl->f_sum_ia_ad = 0.0F;
    p_instance_ctrl->f_sum_ib_ad = 0.0F;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Stepper Driver Module. Implements @ref stepper_motor_driver_api_t::parameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_ParameterUpdate (stepper_motor_driver_ctrl_t * const      p_ctrl,
                                                   stepper_motor_driver_cfg_t const * const p_cfg)
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->u2_carrier_base =
        (uint16_t) (p_extended_cfg->u2_pwm_timer_freq * STEPPER_MOTOR_DRIVER_KHZ_TRANS /
                    p_extended_cfg->u2_pwm_carrier_freq / (uint16_t) STEPPER_MOTOR_DRIVER_MULTIPLE_TWO);
    p_instance_ctrl->u2_deadtime_count = p_extended_cfg->u2_deadtime;

    p_instance_ctrl->st_modulation = p_extended_cfg->mod_param;

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
    {
        rm_stepper_motor_driver_mod_set_max_duty(&(p_instance_ctrl->st_modulation),
                                                 p_extended_cfg->mod_param.f4_max_duty);
        rm_stepper_motor_driver_mod_set_min_duty(&(p_instance_ctrl->st_modulation),
                                                 p_extended_cfg->mod_param.f4_min_duty);
    }
#endif

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Set speed value. Implements @ref stepper_motor_driver_api_t::speedSet
 *
 * @retval FSP_SUCCESS              Successfully set speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_STATE    API not valid in the current state.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_SpeedSet (stepper_motor_driver_ctrl_t * const p_ctrl, float const speed_rpm)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;
#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
    {
        timer_instance_t const * p_timer = p_extended_cfg->p_timer_instance;

        uint32_t     counts_per_step      = 0U;
        float        counts_per_step_f    = 0.0F;
        uint32_t     clock_frequency      = 0U;
        float        steps_per_second     = 0.0F;
        float        temp_speed           = 0.0F;
        uint16_t     steps_per_revolution = p_extended_cfg->steps_per_rev;
        timer_info_t info;

        /* Return error if motor is running */
        if (p_instance_ctrl->u1_active == STEPPER_MOTOR_DRIVER_FLG_SET)
        {
            return FSP_ERR_INVALID_STATE;
        }

        /* Determine rotation direction */
        if (speed_rpm > 0.0F)
        {
            p_instance_ctrl->direction = STEPPER_MOTOR_DRIVER_DIRECTION_CW;
            temp_speed                 = speed_rpm;
        }
        else if (speed_rpm < 0.0F)
        {
            p_instance_ctrl->direction = STEPPER_MOTOR_DRIVER_DIRECTION_CCW;
            temp_speed                 = -speed_rpm;
        }
        else
        {
            p_instance_ctrl->u1_speed_valid = STEPPER_MOTOR_DRIVER_FLG_CLR;

            return FSP_SUCCESS;
        }

        p_instance_ctrl->u1_speed_valid = STEPPER_MOTOR_DRIVER_FLG_SET;

        /* Calculate steps per revolution when apply half-step mode */
        if (STEPPER_MOTOR_DRIVER_MODE_HALFSTEP == p_extended_cfg->control_mode)
        {
            steps_per_revolution = steps_per_revolution * 2U;
        }

        /* Get clock frequency */
        p_timer->p_api->infoGet(p_timer->p_ctrl, &info);

        clock_frequency = info.clock_frequency;

        /* Calculate period count */
        steps_per_second =
            (temp_speed * (float) steps_per_revolution) / (float) STEPPER_MOTOR_DRIVER_SECONDS_PER_MINUTE;

        counts_per_step_f = ((float) clock_frequency) / steps_per_second;

        counts_per_step = (uint32_t) counts_per_step_f;

        if (counts_per_step < STEPPER_MOTOR_DRIVER_PERIOD_MIN)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }

        p_instance_ctrl->u4_period_count = counts_per_step;

        p_timer->p_api->periodSet(p_timer->p_ctrl, p_instance_ctrl->u4_period_count);

        err = FSP_SUCCESS;
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
    {
        FSP_PARAMETER_NOT_USED(p_ctrl);
        FSP_PARAMETER_NOT_USED(speed_rpm);

        err = FSP_ERR_UNSUPPORTED;
    }
#endif

    return err;
}                                      /* End of function RM_STEPPER_MOTOR_DRIVER_SpeedSet */

/*******************************************************************************************************************//**
 * @brief Set the number of steps to move. Implements @ref stepper_motor_driver_api_t::stepSet
 *
 * @retval FSP_SUCCESS              Successfully set the number of steps.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_STATE    API not valid in the current state.
 * @retval FSP_ERR_UNSUPPORTED      Function not supported in current operation mode.
 **********************************************************************************************************************/
fsp_err_t RM_STEPPER_MOTOR_DRIVER_StepSet (stepper_motor_driver_ctrl_t * const p_ctrl, uint32_t step_num)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl = (stepper_motor_driver_instance_ctrl_t *) p_ctrl;
#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    STEPPER_MOTOR_DRIVER_ERROR_RETURN(STEPPER_MOTOR_DRIVER_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if STEPPER_MOTOR_DRIVER_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extended_cfg);
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
    {
        /* Return error if motor is running */
        if (p_instance_ctrl->u1_active == STEPPER_MOTOR_DRIVER_FLG_SET)
        {
            return FSP_ERR_INVALID_STATE;
        }

        p_instance_ctrl->u4_step_num = step_num;

        /* Start motor only when the speed is valid */
        if (p_instance_ctrl->u1_speed_valid == STEPPER_MOTOR_DRIVER_FLG_SET)
        {
            /* Start timer */
            p_extended_cfg->p_timer_instance->p_api->start(p_extended_cfg->p_timer_instance->p_ctrl);

            /* Set motor active */
            p_instance_ctrl->u1_active = STEPPER_MOTOR_DRIVER_FLG_SET;
        }

        err = FSP_SUCCESS;
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
    {
        FSP_PARAMETER_NOT_USED(p_ctrl);
        FSP_PARAMETER_NOT_USED(step_num);

        err = FSP_ERR_UNSUPPORTED;
    }
#endif

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup STEPPER_MOTOR_DRIVER)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_reset (stepper_motor_driver_instance_ctrl_t * const p_ctrl)
{
    p_ctrl->f_ia_ad  = 0.0F;
    p_ctrl->f_ib_ad  = 0.0F;
    p_ctrl->f_vdc_ad = 0.0F;

    stepper_motor_driver_cfg_t const          * p_cfg          = (stepper_motor_driver_cfg_t const *) p_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_FOC == p_extended_cfg->control_algorithm)
    {
        p_ctrl->f_v_ref_a = 0.0F;
        p_ctrl->f_v_ref_b = 0.0F;
    }
#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
    if (STEPPER_MOTOR_DRIVER_ALGORITHM_OPEN_LOOP == p_extended_cfg->control_algorithm)
    {
        p_ctrl->f_v_ref_a = p_extended_cfg->f_v_ref_a;
        p_ctrl->f_v_ref_b = p_extended_cfg->f_v_ref_b;
    }
#endif

    p_ctrl->u1_flag_offset_calc   = STEPPER_MOTOR_DRIVER_FLG_CLR;
    p_ctrl->u2_offset_calc_times  = 0U;
    p_ctrl->u2_skip_offset_sample = 0U;

    p_ctrl->f_offset_ia = 0.0F;
    p_ctrl->f_offset_ib = 0.0F;

    p_ctrl->f_sum_ia_ad = 0.0F;
    p_ctrl->f_sum_ib_ad = 0.0F;

    p_ctrl->f_ia_raw_ad = 0.0F;
    p_ctrl->f_ib_raw_ad = 0.0F;

    p_ctrl->u1_active           = STEPPER_MOTOR_DRIVER_FLG_CLR;
    p_ctrl->u1_speed_valid      = STEPPER_MOTOR_DRIVER_FLG_CLR;
    p_ctrl->u1_flag_port_enable = 1U;
    p_ctrl->u1_sequence_index   = 0U;
    p_ctrl->u4_step_num         = 0U;
    p_ctrl->u4_period_count     = 0U;
    p_ctrl->u4_step_moved       = 0U;
}                                      /* End of function rm_stepper_motor_driver_reset() */

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_set_ab_duty
 * Description   : PWM duty setting
 * Arguments     : p_instance - Pointer to Motor Driver instance
 *                 f_duty_a - The duty cycle of Phase-U (0.0 - 1.0)
 *                 f_duty_b - The duty cycle of Phase-V (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_set_duty (stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                              float                                        f_duty_a,
                                              float                                        f_duty_b)
{
    uint32_t u4_duty_ap = 0U;
    uint32_t u4_duty_an = 0U;
    uint32_t u4_duty_bp = 0U;
    uint32_t u4_duty_bn = 0U;

    stepper_motor_driver_extended_cfg_t const * p_extend =
        (stepper_motor_driver_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
    timer_instance_t const * p_tsg3_three_phase_a = p_extend->p_tsg3_three_phase_a_instance;
    timer_instance_t const * p_tsg3_three_phase_b = p_extend->p_tsg3_three_phase_b_instance;

    if ((NULL != p_tsg3_three_phase_a) && (NULL != p_tsg3_three_phase_b))
    {
        tsg3_extended_cfg_t const * p_tsg3_extend_a =
            (tsg3_extended_cfg_t const *) p_tsg3_three_phase_a->p_cfg->p_extend;
        tsg3_extended_cfg_t const * p_tsg3_extend_b =
            (tsg3_extended_cfg_t const *) p_tsg3_three_phase_b->p_cfg->p_extend;

        /* Covert to duty raw counts for TSG3 three-phase */
        /* Total period counts (converted to float explicitly to avoid mixed-type arithmetic) */
        uint32_t u4_total_raw_a = p_tsg3_extend_a->period_counts +
                                  p_tsg3_extend_a->deadtime_forward +
                                  p_tsg3_extend_a->deadtime_reverse;
        float f4_total_count_a = (float) u4_total_raw_a;

        uint32_t u4_total_raw_b = p_tsg3_extend_b->period_counts +
                                  p_tsg3_extend_b->deadtime_forward +
                                  p_tsg3_extend_b->deadtime_reverse;
        float f4_total_count_b = (float) u4_total_raw_b;

        /* Convert to duty raw counts for TSG3 three-phase */
        float f4_duty_raw_ap = (1.0F - f_duty_a) * f4_total_count_a;
        u4_duty_ap = (uint32_t) f4_duty_raw_ap;

        float f4_duty_raw_an = f_duty_a * f4_total_count_a;
        u4_duty_an = (uint32_t) f4_duty_raw_an;

        float f4_duty_raw_bp = (1.0F - f_duty_b) * f4_total_count_b;
        u4_duty_bp = (uint32_t) f4_duty_raw_bp;

        float f4_duty_raw_bn = f_duty_b * f4_total_count_b;
        u4_duty_bn = (uint32_t) f4_duty_raw_bn;

        p_tsg3_three_phase_a->p_api->dutyCycleSet(p_tsg3_three_phase_a->p_ctrl, u4_duty_an,
                                                  (uint32_t) TSG3_PWM_PHASE_V);
        p_tsg3_three_phase_a->p_api->dutyCycleSet(p_tsg3_three_phase_a->p_ctrl, u4_duty_ap,
                                                  (uint32_t) TSG3_PWM_PHASE_U);

        p_tsg3_three_phase_b->p_api->dutyCycleSet(p_tsg3_three_phase_b->p_ctrl, u4_duty_bn,
                                                  (uint32_t) TSG3_PWM_PHASE_V);
        p_tsg3_three_phase_b->p_api->dutyCycleSet(p_tsg3_three_phase_b->p_ctrl, u4_duty_bp,
                                                  (uint32_t) TSG3_PWM_PHASE_U);
    }
 #endif

 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    timer_instance_t const * const * p_gtm_pwm_instance = p_extend->p_gtm_pwm_instance;

    if ((NULL != p_gtm_pwm_instance) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL]) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL]))
    {
        gtm_atom_extended_cfg_t const * p_atom_extend =
            (gtm_atom_extended_cfg_t const *) p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->
            p_cfg
            ->
            p_extend;

        /* Period of each ATOM channel */
        float f4_total_count_a =
            (float) p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_cfg->period_counts;
        float f4_total_count_b =
            (float) p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]->p_cfg->period_counts;

        /* Temporary variable for raw compare value of each channel in float type */
        float f4_duty_raw_ap = 0.0F;
        float f4_duty_raw_an = 0.0F;
        float f4_duty_raw_bp = 0.0F;
        float f4_duty_raw_bn = 0.0F;

        /* Convert duty cycle percent to raw counts */
        if (GTM_ATOM_ACTIVE_STATE_HIGH == p_atom_extend->gtm_atom_active_state)
        {
            f4_duty_raw_ap = f_duty_a * f4_total_count_a;
            u4_duty_ap     = (uint32_t) f4_duty_raw_ap;

            f4_duty_raw_an = (1.0F - f_duty_a) * f4_total_count_a;
            u4_duty_an     = (uint32_t) f4_duty_raw_an;

            f4_duty_raw_bp = f_duty_b * f4_total_count_b;
            u4_duty_bp     = (uint32_t) f4_duty_raw_bp;

            f4_duty_raw_bn = (1.0F - f_duty_b) * f4_total_count_b;
            u4_duty_bn     = (uint32_t) f4_duty_raw_bn;
        }
        else
        {
            f4_duty_raw_ap = (1.0F - f_duty_a) * f4_total_count_a;
            u4_duty_ap     = (uint32_t) f4_duty_raw_ap;

            f4_duty_raw_an = f_duty_a * f4_total_count_a;
            u4_duty_an     = (uint32_t) f4_duty_raw_an;

            f4_duty_raw_bp = (1.0F - f_duty_b) * f4_total_count_b;
            u4_duty_bp     = (uint32_t) f4_duty_raw_bp;

            f4_duty_raw_bn = f_duty_b * f4_total_count_b;
            u4_duty_bn     = (uint32_t) f4_duty_raw_bn;
        }

        /* Assign compare value for each phase */
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_api->dutyCycleSet(p_gtm_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_ctrl,
                                                                                                  u4_duty_ap,
                                                                                                  0U);
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL]->p_api->dutyCycleSet(p_gtm_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL]->p_ctrl,
                                                                                                  u4_duty_an,
                                                                                                  0U);
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]->p_api->dutyCycleSet(p_gtm_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]->p_ctrl,
                                                                                                  u4_duty_bp,
                                                                                                  0U);
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL]->p_api->dutyCycleSet(p_gtm_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL]->p_ctrl,
                                                                                                  u4_duty_bn,
                                                                                                  0U);
    }
 #endif

 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))

    /* Pointer for TAUD instance pointer array */
    timer_instance_t const * const * p_taud_instance = p_extend->p_taud_pwm_instance;
    if (NULL != p_taud_instance)
    {
        if ((NULL != p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]) &&
            (NULL != p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]) &&
            (NULL != p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AL]) &&
            (NULL != p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BH]) &&
            (NULL != p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BL]))
        {
            /* TAUD master total count */
            float f4_total_count =
                (float) p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_cfg->period_counts;

            /* Temporary variable for raw compare value of each channel in float type */
            float f4_duty_raw_ap = 0.0F;
            float f4_duty_raw_an = 0.0F;
            float f4_duty_raw_bp = 0.0F;
            float f4_duty_raw_bn = 0.0F;

            /* Convert duty cycle percent to raw counts */
            taud_extended_cfg_t const * p_taud_extended =
                (taud_extended_cfg_t const *) p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]->p_cfg
                ->
                p_extend;

            if (TAUD_OUTPUT_LOGIC_NEGATIVE == p_taud_extended->output_logic)
            {
                f4_duty_raw_ap = (1.0F - f_duty_a) * f4_total_count;
                u4_duty_ap     = (uint32_t) f4_duty_raw_ap;

                f4_duty_raw_an = f_duty_a * f4_total_count;
                u4_duty_an     = (uint32_t) f4_duty_raw_an;

                f4_duty_raw_bp = (1.0F - f_duty_b) * f4_total_count;
                u4_duty_bp     = (uint32_t) f4_duty_raw_bp;

                f4_duty_raw_bn = f_duty_b * f4_total_count;
                u4_duty_bn     = (uint32_t) f4_duty_raw_bn;
            }
            else
            {
                f4_duty_raw_ap = f_duty_a * f4_total_count;
                u4_duty_ap     = (uint32_t) f4_duty_raw_ap;

                f4_duty_raw_an = (1.0F - f_duty_a) * f4_total_count;
                u4_duty_an     = (uint32_t) f4_duty_raw_an;

                f4_duty_raw_bp = f_duty_b * f4_total_count;
                u4_duty_bp     = (uint32_t) f4_duty_raw_bp;

                f4_duty_raw_bn = (1.0F - f_duty_b) * f4_total_count;
                u4_duty_bn     = (uint32_t) f4_duty_raw_bn;
            }

            p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_ap,
                                                                                                  p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]->p_cfg->channel);
            p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_an,
                                                                                                  p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AL]->p_cfg->channel);
            p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_bp,
                                                                                                  p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BH]->p_cfg->channel);
            p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_bn,
                                                                                                  p_taud_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BL]->p_cfg->channel);
        }
    }
 #endif
}                                      /* End of function rm_stepper_motor_driver_set_duty() */

#endif

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_open_loop_tsg3_set_duty
 * Description   : Calculate compare values of the four half-bridge legs (AH, AL, BH, BL) from the step sequence and
 *                 write them to the two TSG3 instances. Each TSG3 register is written exactly once per call.
 *                 Write order: phase V first, phase U last. R_TSG3_DutyCycleSet() may trigger the reload when
 *                 phase U is written, and rejects any further write while the reload request is pending, so the
 *                 new phase V value must already be in the buffer when phase U is written.
 * Arguments     : p_instance_ctrl - Pointer to Stepper Motor Driver instance control
 *                 p_sequence      - Pointer to phase sequence (index: AH, AL, BH, BL; 1 = leg enabled)
 *                 duty_cycle_a    - Duty cycle of phase A (0.0 - 1.0)
 *                 duty_cycle_b    - Duty cycle of phase B (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_open_loop_tsg3_set_duty (
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    uint8_t const                              * p_sequence,
    float                                        duty_cycle_a,
    float                                        duty_cycle_b)
{
    stepper_motor_driver_extended_cfg_t const * p_extend_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    timer_instance_t const * p_tsg3_three_phase_a = p_extend_cfg->p_tsg3_three_phase_a_instance;
    timer_instance_t const * p_tsg3_three_phase_b = p_extend_cfg->p_tsg3_three_phase_b_instance;

    uint32_t u4_duty_a = 0U;
    uint32_t u4_duty_b = 0U;

    uint32_t u4_duty_ah = 0U;
    uint32_t u4_duty_al = 0U;
    uint32_t u4_duty_bh = 0U;
    uint32_t u4_duty_bl = 0U;

    /*
     * Phase A:
     * TSG3x_Oa (L) | TSG3x_Ob (H) -> A+ L | A+ H    [AH]
     * TSG3x_Oc (L) | TSG3x_Od (H) -> A- L | A- H    [AL]
     *
     * Phase B:
     * TSG3y_Oa (L) | TSG3y_Ob (H) -> B+ L | B+ H    [BH]
     * TSG3y_Oc (L) | TSG3y_Od (H) -> B- L | B- H    [BL]
     *//* Check which phase receive new duty cycle */
    if ((NULL != p_tsg3_three_phase_a) && (NULL != p_tsg3_three_phase_b))
    {
        tsg3_extended_cfg_t const * p_tsg3_extend_a =
            (tsg3_extended_cfg_t const *) p_tsg3_three_phase_a->p_cfg->p_extend;

        /* Total period counts (converted to float explicitly to avoid mixed-type arithmetic) */
        uint32_t u4_total_raw = p_tsg3_extend_a->period_counts +
                                p_tsg3_extend_a->deadtime_forward +
                                p_tsg3_extend_a->deadtime_reverse;
        float f4_total_count = (float) u4_total_raw;

        /* Convert to duty raw counts for TSG3 */
        float f4_duty_raw_a = duty_cycle_a * f4_total_count;
        u4_duty_a = (uint32_t) f4_duty_raw_a;

        float f4_duty_raw_b = duty_cycle_b * f4_total_count;
        u4_duty_b = (uint32_t) f4_duty_raw_b;

        /* Compare value of each leg: duty when the leg is enabled in the sequence, 0 otherwise */
        u4_duty_ah = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_A_HIGH]) ? u4_duty_a : 0U;
        u4_duty_al = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_A_LOW]) ? u4_duty_a : 0U;
        u4_duty_bh = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_B_HIGH]) ? u4_duty_b : 0U;
        u4_duty_bl = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_B_LOW]) ? u4_duty_b : 0U;

        p_tsg3_three_phase_a->p_api->dutyCycleSet(p_tsg3_three_phase_a->p_ctrl, u4_duty_al,
                                                  (uint32_t) TSG3_PWM_PHASE_V);
        p_tsg3_three_phase_a->p_api->dutyCycleSet(p_tsg3_three_phase_a->p_ctrl, u4_duty_ah,
                                                  (uint32_t) TSG3_PWM_PHASE_U);

        p_tsg3_three_phase_b->p_api->dutyCycleSet(p_tsg3_three_phase_b->p_ctrl, u4_duty_bl,
                                                  (uint32_t) TSG3_PWM_PHASE_V);
        p_tsg3_three_phase_b->p_api->dutyCycleSet(p_tsg3_three_phase_b->p_ctrl, u4_duty_bh,
                                                  (uint32_t) TSG3_PWM_PHASE_U);
    }
}                                      /* End of function rm_stepper_motor_driver_open_loop_tsg3_set_duty() */

 #endif

 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_open_loop_gtm_set_duty
 * Description   : Calculate compare values of the four half-bridge legs (AH, AL, BH, BL) from the step sequence and
 *                 write them to the specific ATOM instances.
 * Arguments     : p_instance_ctrl - Pointer to Stepper Motor Driver instance control
 *                 p_sequence      - Pointer to phase sequence (index: AH, AL, BH, BL; 1 = leg enabled)
 *                 duty_cycle_a    - Duty cycle of phase A (0.0 - 1.0)
 *                 duty_cycle_b    - Duty cycle of phase B (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_open_loop_gtm_set_duty (
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    uint8_t const                              * p_sequence,
    float                                        duty_cycle_a,
    float                                        duty_cycle_b)
{
    stepper_motor_driver_extended_cfg_t const * p_extend_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    timer_instance_t const * const * p_gtm_pwm_instance = p_extend_cfg->p_gtm_pwm_instance;

    uint32_t u4_duty_a = 0U;
    uint32_t u4_duty_b = 0U;

    uint32_t u4_duty_ah = 0U;
    uint32_t u4_duty_al = 0U;
    uint32_t u4_duty_bh = 0U;
    uint32_t u4_duty_bl = 0U;

    if ((NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL]) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]) &&
        (NULL != p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL]))
    {
        /* Phase connection */

        /*
         * Phase A:
         * ATOMx_a (L) | ATOMx_aN (H) -> A+ L | A+ H    [AH]
         * ATOMx_b (L) | ATOMx_bN (H) -> A- L | A- H    [AL]
         *
         * Phase B:
         * ATOMx_c (L) | ATOMx_cN (H) -> B+ L | B+ H    [BH]
         * ATOMx_d (L) | ATOMx_dN (H) -> B- L | B- H    [BL]
         *//* Setup Channel GTM ATOM and DTM
         * GTM Master | GTM ATOM (AH) | GTM DTM (AH) | GTM ATOM (AL) | GTM DTM (AL) | GTM ATOM (BH) | GTM DTM (BH) | GTM ATOM (BL) | GTM DTM (BL) |
         *     0      |       1       |       2      |       3       |       4      |        5      |       6      |        7      |       8      |
         *//* Check which phase receive new duty cycle */
        gtm_atom_extended_cfg_t const * p_atom_extend =
            (gtm_atom_extended_cfg_t const *) p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->
            p_cfg->p_extend;

        /* Period counts of all ATOM instance */
        float f4_period_count =
            (float) p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_cfg->period_counts;

        /* Check if ATOM active state is correct */
        if (GTM_ATOM_ACTIVE_STATE_LOW == p_atom_extend->gtm_atom_active_state)
        {
            /* Calculate raw duty for ATOM active low */
            float f4_duty_raw_a = duty_cycle_a * f4_period_count;
            u4_duty_a = (uint32_t) f4_duty_raw_a;
            float f4_duty_raw_b = duty_cycle_b * f4_period_count;
            u4_duty_b = (uint32_t) f4_duty_raw_b;

            /* Compare value of each leg: duty when the leg is enabled in the sequence, 0 otherwise */
            u4_duty_ah = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_A_HIGH]) ? u4_duty_a : 0U;
            u4_duty_al = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_A_LOW]) ? u4_duty_a : 0U;
            u4_duty_bh = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_B_HIGH]) ? u4_duty_b : 0U;
            u4_duty_bl = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_B_LOW]) ? u4_duty_b : 0U;
        }
        else
        {
            /* Output neutral duty for safety */
            float f4_duty_raw_a = f4_period_count * p_extend_cfg->mod_param.f4_neutral_duty;
            u4_duty_a = (uint32_t) f4_duty_raw_a;
            float f4_duty_raw_b = f4_period_count * p_extend_cfg->mod_param.f4_neutral_duty;
            u4_duty_b = (uint32_t) f4_duty_raw_b;

            u4_duty_ah = u4_duty_a;
            u4_duty_al = u4_duty_a;
            u4_duty_bh = u4_duty_b;
            u4_duty_bl = u4_duty_b;
        }

        /* Assign compare value specific phase */
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_api->
        dutyCycleSet(p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]->p_ctrl, u4_duty_ah, 0U);
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL]->p_api->
        dutyCycleSet(p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AL]->p_ctrl, u4_duty_al, 0U);
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]->p_api->
        dutyCycleSet(p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BH]->p_ctrl, u4_duty_bh, 0U);
        p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL]->p_api->
        dutyCycleSet(p_gtm_pwm_instance[STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_BL]->p_ctrl, u4_duty_bl, 0U);
    }
}                                      /* End of function rm_stepper_motor_driver_open_loop_gtm_set_duty() */

 #endif

 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_open_loop_taud_set_duty
 * Description   : Calculate compare values of the four half-bridge legs (AH, AL, BH, BL) from the step sequence and
 *                 write them to the specific TAUD channel.
 * Arguments     : p_instance_ctrl - Pointer to Stepper Motor Driver instance control
 *                 p_sequence      - Pointer to phase sequence (index: AH, AL, BH, BL; 1 = leg enabled)
 *                 duty_cycle_a    - Duty cycle of phase A (0.0 - 1.0)
 *                 duty_cycle_b    - Duty cycle of phase B (0.0 - 1.0)
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_open_loop_taud_set_duty (
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    uint8_t const                              * p_sequence,
    float                                        duty_cycle_a,
    float                                        duty_cycle_b)
{
    stepper_motor_driver_extended_cfg_t const * p_extend_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    timer_instance_t const * const * p_taud_pwm_instance = p_extend_cfg->p_taud_pwm_instance;

    uint32_t u4_duty_a = 0U;
    uint32_t u4_duty_b = 0U;

    uint32_t u4_duty_ah = 0U;
    uint32_t u4_duty_al = 0U;
    uint32_t u4_duty_bh = 0U;
    uint32_t u4_duty_bl = 0U;

    if ((NULL != p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]) &&
        (NULL != p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AL]) &&
        (NULL != p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BH]) &&
        (NULL != p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BL]))
    {
        /* Phase connection */

        /*
         * Phase A:
         * TAUD_a (L) | TAUD_b (H) -> A+ L | A+ H    [AH]
         * TAUD_c (L) | TAUD_d (H) -> A- L | A- H    [AL]
         *
         * Phase B:
         * TAUD_e (L) | TAUD_f (H) -> B+ L | B+ H    [BH]
         * TAUD_g (L) | TAUD_h (H) -> B- L | B- H    [BL]
         *//* Setup Channel TAUD
         * TAUD Master | TAUD_a (AH) | TAUD_b (AH) | TAUD_c (AL) | TAUD_d (AL) | TAUD_e (BH) | TAUD_f (BH) | TAUD_g (BL) | TAUD_h (BL) |
         *      0      |      1      |      2      |      3      |      4      |      5      |      6      |      7      |      8      |
         *//* Check which phase receive new duty cycle */
        taud_extended_cfg_t const * p_taud_extended =
            (taud_extended_cfg_t const *) p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]->p_cfg
            ->
            p_extend;

        /* Period counts of all TAUD channel */
        float f4_period_count =
            (float) p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]->p_cfg->period_counts;

        if (TAUD_OUTPUT_LOGIC_NEGATIVE == p_taud_extended->output_logic)
        {
            /* Calculate raw duty for TAUD output logic level negative */
            float f4_duty_raw_a = duty_cycle_a * f4_period_count;
            u4_duty_a = (uint32_t) f4_duty_raw_a;
            float f4_duty_raw_b = duty_cycle_b * f4_period_count;
            u4_duty_b = (uint32_t) f4_duty_raw_b;

            /* Compare value of each leg: duty when the leg is enabled in the sequence, 0 otherwise */
            u4_duty_ah = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_A_HIGH]) ? u4_duty_a : 0U;
            u4_duty_al = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_A_LOW]) ? u4_duty_a : 0U;
            u4_duty_bh = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_B_HIGH]) ? u4_duty_b : 0U;
            u4_duty_bl = (1U == p_sequence[STEPPER_MOTOR_DRIVER_PHASE_B_LOW]) ? u4_duty_b : 0U;
        }
        else
        {
            /* Output neutral duty for safety */
            float f4_duty_raw_a = f4_period_count * p_extend_cfg->mod_param.f4_neutral_duty;
            u4_duty_a = (uint32_t) f4_duty_raw_a;
            float f4_duty_raw_b = f4_period_count * p_extend_cfg->mod_param.f4_neutral_duty;
            u4_duty_b = (uint32_t) f4_duty_raw_b;

            u4_duty_ah = u4_duty_a;
            u4_duty_al = u4_duty_a;
            u4_duty_bh = u4_duty_b;
            u4_duty_bl = u4_duty_b;
        }

        /* Assign compare value specific phase */
        p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_ah,
                                                                                                  p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AH]->p_cfg->channel);
        p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_al,
                                                                                                  p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_AL]->p_cfg->channel);
        p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_bh,
                                                                                                  p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BH]->p_cfg->channel);
        p_taud_pwm_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->dutyCycleSet(p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                                  u4_duty_bl,
                                                                                                  p_taud_pwm_instance[
                                                                                                      STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_PHASE_BL]->p_cfg->channel);
    }
}                                      /* End of function rm_stepper_motor_driver_open_loop_taud_set_duty() */

 #endif

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_open_loop_set_all_duty
 * Description   : Update duty cycle for all phases
 * Arguments     : p_instance_ctrl  - Pointer to Motor Driver instance control
 *                 p_sequence       - Pointer to phase sequence
 *                 duty_cycle_a     - Duty cycle phase a
 *                 duty_cycle_b     - Duty cycle phase b
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_open_loop_set_all_duty (
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    uint8_t const                              * p_sequence,
    float                                        duty_cycle_a,
    float                                        duty_cycle_b)
{
    /* TSG3 PWM */
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
    rm_stepper_motor_driver_open_loop_tsg3_set_duty(p_instance_ctrl, p_sequence, duty_cycle_a, duty_cycle_b);
 #endif

    /* GTM PWM */
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    rm_stepper_motor_driver_open_loop_gtm_set_duty(p_instance_ctrl, p_sequence, duty_cycle_a, duty_cycle_b);
 #endif

    /* TAUD PWM */
 #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
    rm_stepper_motor_driver_open_loop_taud_set_duty(p_instance_ctrl, p_sequence, duty_cycle_a, duty_cycle_b);
 #endif
}                                      /* End of function rm_stepper_motor_driver_open_loop_set_all_duty() */

#endif

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_current_get
 * Description   : Get Ia/Ib & Vdc process
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_current_get (stepper_motor_driver_instance_ctrl_t * const p_ctrl)
{
    uint16_t u2_addata[3] = {0U, 0U, 0U};
    float    f_addata[2]  = {0.0F, 0.0F};
    stepper_motor_driver_cfg_t const          * p_cfg        = p_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extend_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    adc_instance_t const * p_adc_instance;

    /* Original ADC module support */
    p_adc_instance = p_cfg->p_adc_instance;
    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->ia_ad_ch, &u2_addata[0]);
    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->ib_ad_ch, &u2_addata[1]);
    p_adc_instance->p_api->read(p_adc_instance->p_ctrl, p_cfg->vdc_ad_ch, &u2_addata[2]);

    f_addata[0] = (float) u2_addata[0];
    f_addata[1] = (float) u2_addata[1];

    p_ctrl->f_ia_raw_ad = f_addata[0];
    p_ctrl->f_ib_raw_ad = f_addata[1];

    if (STEPPER_MOTOR_DRIVER_FLG_SET == p_ctrl->u1_flag_offset_calc)
    {
        f_addata[0] = f_addata[0] - p_ctrl->f_offset_ia;
        f_addata[1] = f_addata[1] - p_ctrl->f_offset_ib;

        p_ctrl->f_ia_ad = -(f_addata[0]) * (p_extend_cfg->f4_ad_crnt_per_digit);
        p_ctrl->f_ib_ad = -(f_addata[1]) * (p_extend_cfg->f4_ad_crnt_per_digit);
    }

    p_ctrl->f_vdc_ad = (float) u2_addata[2] * (p_extend_cfg->f4_ad_volt_per_digit);
}                                      /* End of function rm_stepper_motor_driver_current_get() */

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_modulation
 * Description   : Perform PWM modulation
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_modulation (stepper_motor_driver_instance_ctrl_t * const p_ctrl)
{
    float f_v_in[2]    = {0.0F, 0.0F};
    float f_mod_out[2] = {0.0F, 0.0F};

    p_ctrl->st_modulation.f4_vdc       = p_ctrl->f_vdc_ad;
    p_ctrl->st_modulation.f4_1_div_vdc = 1.0F / p_ctrl->f_vdc_ad;

    f_v_in[0] = p_ctrl->f_v_ref_a;
    f_v_in[1] = p_ctrl->f_v_ref_b;

    rm_stepper_motor_driver_mod_run(p_ctrl, &(f_v_in[0]), &(f_mod_out[0]));

    rm_stepper_motor_driver_set_duty(p_ctrl, f_mod_out[0], f_mod_out[1]);
}                                      /* End of function rm_stepper_motor_driver_modulation() */

#endif

#if (STEPPER_MOTOR_DRIVER_CFG_CONTROL_PINOUT_BY_IO_PORT == (1))

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_pin_cfg
 * Description  : Configure a pin
 * Arguments    : pin - The pin
 *                cfg - Configuration for the pin (PCRm_n register setting)
 * Return Value : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_pin_cfg (bsp_io_port_pin_t pin, uint32_t cfg)
{
    uint32_t port = (uint32_t) pin & STEPPER_MOTOR_DRIVER_IO_PORT_MASK;

    R_BSP_PinAccessEnable();
    R_BSP_PortWriteEnable((bsp_io_port_t) port);

    R_BSP_PinCfg(pin, cfg);

    R_BSP_PortWriteDisable((bsp_io_port_t) port);
    R_BSP_PinAccessDisable();
}                                      /* End of function rm_stepper_motor_driver_pin_cfg() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_get_pin_peripheral_cfg
 * Description  : Search a PWM pin in the pin configuration table and get its peripheral configuration.
 *                The pin must be configured as a peripheral pin in the table.
 * Arguments    : p_pin_table - Pointer to the pin configuration table (name set in "Generate data" of
 *                              Pin Configuration)
 *                pin         - The target pin
 *                p_cfg       - Pointer to store the pin configuration (PCRn_m register format)
 * Return Value : FSP_SUCCESS                - Pin found and configured as a peripheral pin
 *                FSP_ERR_NOT_FOUND          - Pin is not in the pin configuration table
 *                FSP_ERR_INVALID_ARGUMENT   - Pin is in the table but not configured as a peripheral pin
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_get_pin_peripheral_cfg (ioport_cfg_t const * p_pin_table,
                                                                 bsp_io_port_pin_t    pin,
                                                                 uint32_t           * p_cfg)
{
    fsp_err_t                err     = FSP_ERR_NOT_FOUND;
    ioport_pin_cfg_t const * p_data  = p_pin_table->p_pin_cfg_data;
    uint16_t                 pin_num = p_pin_table->number_of_pins;

    for (uint16_t u2_index = 0U; u2_index < pin_num; u2_index++)
    {
        if (p_data[u2_index].pin == pin)
        {
            /* Pin must be configured as peripheral in the pin table */
            if (0U != (p_data[u2_index].pin_cfg & (uint32_t) IOPORT_CFG_PERIPHERAL_PIN))
            {
                *p_cfg = p_data[u2_index].pin_cfg;
                err    = FSP_SUCCESS;
            }
            else
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }

            break;
        }
    }

    return err;
}                                      /* End of function rm_stepper_motor_driver_get_pin_peripheral_cfg() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_pin_list_get
 * Description  : Get the PWM pin list from the extended configuration. The array order follows
 *                stepper_motor_driver_pin_index_t.
 * Arguments    : p_ext - Pointer to the stepper driver's extended configuration structure
 *                pins  - Array to store the PWM pins, indexed by stepper_motor_driver_pin_index_t
 * Return Value : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_pin_list_get (stepper_motor_driver_extended_cfg_t const * p_ext,
                                                  bsp_io_port_pin_t                           pins[STEPPER_MOTOR_DRIVER_PIN_NUM])
{
    pins[STEPPER_MOTOR_DRIVER_PIN_AP]      = p_ext->pin_ap_h;
    pins[STEPPER_MOTOR_DRIVER_PIN_AP_COMP] = p_ext->pin_ap_l;
    pins[STEPPER_MOTOR_DRIVER_PIN_AN]      = p_ext->pin_an_h;
    pins[STEPPER_MOTOR_DRIVER_PIN_AN_COMP] = p_ext->pin_an_l;
    pins[STEPPER_MOTOR_DRIVER_PIN_BP]      = p_ext->pin_bp_h;
    pins[STEPPER_MOTOR_DRIVER_PIN_BP_COMP] = p_ext->pin_bp_l;
    pins[STEPPER_MOTOR_DRIVER_PIN_BN]      = p_ext->pin_bn_h;
    pins[STEPPER_MOTOR_DRIVER_PIN_BN_COMP] = p_ext->pin_bn_l;
}                                      /* End of function rm_stepper_motor_driver_pin_list_get() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_pin_cfg_load
 * Description  : Load the peripheral configuration of every PWM pin from the pin configuration table into the
 *                instance control structure. The output-disable bit is cleared, so each stored value represents
 *                the output-enabled state.
 * Arguments    : p_ctrl - Pointer to the stepper driver's instance control structure
 *                p_ext  - Pointer to the stepper driver's extended configuration structure
 * Return Value : FSP_SUCCESS - All PWM pin configurations are loaded
 *                Others      - Error code returned from rm_stepper_motor_driver_get_pin_peripheral_cfg()
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_pin_cfg_load (stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                                       stepper_motor_driver_extended_cfg_t const  * p_ext)
{
    fsp_err_t         err = FSP_SUCCESS;
    bsp_io_port_pin_t pins[STEPPER_MOTOR_DRIVER_PIN_NUM];

    rm_stepper_motor_driver_pin_list_get(p_ext, pins);

    for (uint32_t u4_pin_num_index = 0U; u4_pin_num_index < (uint32_t) STEPPER_MOTOR_DRIVER_PIN_NUM; u4_pin_num_index++)
    {
        /* Search pin in user pin table, take its configure (must be peripheral mode) */
        err = rm_stepper_motor_driver_get_pin_peripheral_cfg(p_ext->p_pin_cfg,
                                                             pins[u4_pin_num_index],
                                                             &p_ctrl->u4_pin_cfg_peri[u4_pin_num_index]);
        if (FSP_SUCCESS != err)
        {
            break;
        }

        /* Normalize once: clear output-disable bit so this value is a pure "enabled" configure */
        p_ctrl->u4_pin_cfg_peri[u4_pin_num_index] &= STEPPER_MOTOR_DRIVER_IO_PORT_OUTPUT_ENABLE;
    }

    return err;
}                                      /* End of function rm_stepper_motor_driver_pin_cfg_load() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_io_output_config
 * Description   : Enable/Disable PWM output pin
 * Arguments     : p_ctrl  - The pointer to the motor driver module instance
 *                 enable_flag - Flag indicates whether output pins are enabled or disabled
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_io_output_config (stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                                      bool                                         enable_flag)
{
    stepper_motor_driver_cfg_t const          * p_cfg      = (stepper_motor_driver_cfg_t const *) p_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;
    bsp_io_port_pin_t pins[STEPPER_MOTOR_DRIVER_PIN_NUM];

    if ((bsp_io_port_pin_t) 0U != p_extended->pin_ap_h)
    {
        rm_stepper_motor_driver_pin_list_get(p_extended, pins);

        for (uint32_t u4_pin_index = 0U; u4_pin_index < (uint32_t) STEPPER_MOTOR_DRIVER_PIN_NUM; u4_pin_index++)
        {
            /* Work on a local copy, never modify the stored original */
            uint32_t cfg = p_ctrl->u4_pin_cfg_peri[u4_pin_index];

            if (false == enable_flag)
            {
                /* GPIO mode and output disable */
                cfg &= STEPPER_MOTOR_DRIVER_IO_PORT_GPIO_MASK;
                cfg |= STEPPER_MOTOR_DRIVER_IO_PORT_OUTPUT_DISABLE;
            }

            rm_stepper_motor_driver_pin_cfg(pins[u4_pin_index], cfg);
        }
    }
}                                      /* End of function rm_stepper_motor_driver_io_output_config() */

#endif

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_output_enable
 * Description   : Enable PWM output
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_output_enable (stepper_motor_driver_instance_ctrl_t * const p_ctrl)
{
    stepper_motor_driver_cfg_t const          * p_cfg      = (stepper_motor_driver_cfg_t const *) p_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

/* Special IO Port configuration supported variant */
    /* TSG3 PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
    if ((NULL != p_extended->p_tsg3_three_phase_a_instance) && (NULL != p_extended->p_tsg3_three_phase_b_instance))
    {
        /* Set TSG3 pin configuration as Output Enable */
        rm_stepper_motor_driver_io_output_config(p_ctrl, true);
    }

 #else                                 /* Normal IO Port configuration supported variant */
    if ((NULL != p_extended->p_tsg3_three_phase_a_instance) && (NULL != p_extended->p_tsg3_three_phase_b_instance))
    {
        /* Enable TSG3 output pins (TSG3nO1-6) */
        p_extended->p_tsg3_three_phase_a_instance->p_api->enable(p_extended->p_tsg3_three_phase_a_instance->p_ctrl);
        p_extended->p_tsg3_three_phase_b_instance->p_api->enable(p_extended->p_tsg3_three_phase_b_instance->p_ctrl);
    }
 #endif
#endif

    /* GTM PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    if (NULL != p_extended->p_gtm_pwm_instance)
    {
        /* Enable DTM output pins */
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_AH]->p_ctrl,
                                           &stepper_motor_driver_dtm_enable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_AL]->p_ctrl,
                                           &stepper_motor_driver_dtm_enable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_BH]->p_ctrl,
                                           &stepper_motor_driver_dtm_enable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_BL]->p_ctrl,
                                           &stepper_motor_driver_dtm_enable_cfg);
    }
#endif

    /* TAUD PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
    if (NULL != p_extended->p_taud_pwm_instance)
    {
        /* Set TAUD pin configuration as Output Enable */
        rm_stepper_motor_driver_io_output_config(p_ctrl, true);
    }
#endif

    p_ctrl->u1_flag_port_enable = STEPPER_MOTOR_DRIVER_FLG_CLR;
}                                      /* End of function rm_stepper_motor_driver_output_enable() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_output_disable
 * Description   : Disable PWM output
 * Arguments     : p_ctrl - The pointer to the motor driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_output_disable (stepper_motor_driver_instance_ctrl_t * const p_ctrl)
{
    stepper_motor_driver_cfg_t const          * p_cfg      = (stepper_motor_driver_cfg_t const *) p_ctrl->p_cfg;
    stepper_motor_driver_extended_cfg_t const * p_extended =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

/* TSG3 PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))

/* Special IO Port configuration supported variant */
 #if (0x0001U == BSP_FEATURE_MOTOR_SUPPORTED_VARIANT)
    if ((NULL != p_extended->p_tsg3_three_phase_a_instance) && (NULL != p_extended->p_tsg3_three_phase_b_instance))
    {
        /* Set TSG3 pin configuration as Output Disable */
        rm_stepper_motor_driver_io_output_config(p_ctrl, false);
    }

 #else
    if ((NULL != p_extended->p_tsg3_three_phase_a_instance) && (NULL != p_extended->p_tsg3_three_phase_b_instance))
    {
        /* Disable TSG3 output pins */
        p_extended->p_tsg3_three_phase_a_instance->p_api->disable(p_extended->p_tsg3_three_phase_a_instance->p_ctrl);
        p_extended->p_tsg3_three_phase_b_instance->p_api->disable(p_extended->p_tsg3_three_phase_b_instance->p_ctrl);
    }
 #endif
#endif

    /* GTM PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))
    if (NULL != p_extended->p_gtm_pwm_instance)
    {
        /* Enable DTM output pins */
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_AH]->p_ctrl,
                                           &stepper_motor_driver_dtm_disable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_AL]->p_ctrl,
                                           &stepper_motor_driver_dtm_disable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_BH]->p_ctrl,
                                           &stepper_motor_driver_dtm_disable_cfg);
        (void) R_GTM_DTM_SynchronousUpdate(p_extended->p_gtm_pwm_instance[
                                               STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_DTM_PHASE_BL]->p_ctrl,
                                           &stepper_motor_driver_dtm_disable_cfg);
    }
#endif

    /* TAUD PWM */
#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))
    if (NULL != p_extended->p_taud_pwm_instance)
    {
        /* Set TAUD pin configuration as Output disable */
        rm_stepper_motor_driver_io_output_config(p_ctrl, false);
    }
#endif

    p_ctrl->u1_flag_port_enable = STEPPER_MOTOR_DRIVER_FLG_SET;
}                                      /* End of function rm_stepper_motor_driver_output_disable() */

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_mod_limit
 * Description  : Limits the duty cycle
 * Arguments    : p_mod     - Pointer to the modulation data structure
 *                p_f4_duty - Pointer to the input and output duty cycle array, array length = 2
 * Return Value : None
 **********************************************************************************************************************/
static inline void rm_stepper_motor_driver_mod_limit (stepper_motor_driver_modulation_t * p_mod, float * p_f4_duty)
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
}                                      /* End of function rm_stepper_motor_driver_mod_limit() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_mod_run
 * Description  : Calculates duty cycle from input 2-phase voltage (bipolar)
 * Arguments    : p_ctrl        - Pointer to the motor driver module valuables
 *              : p_f4_v_in     - Pointer to the 2-phase input voltage
 *              : p_f4_duty_out - Where to store the 2-phase output duty cycle
 * Return Value : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_mod_run (stepper_motor_driver_instance_ctrl_t * const p_ctrl,
                                             const float                                * p_f4_v_in,
                                             float                                      * p_f4_duty_out)
{
    float f4_v_out[2] = {0.0F, 0.0F};

    f4_v_out[0] = p_f4_v_in[0];
    f4_v_out[1] = p_f4_v_in[1];

    p_f4_duty_out[0] = (f4_v_out[0] * p_ctrl->st_modulation.f4_1_div_vdc) + p_ctrl->st_modulation.f4_neutral_duty;
    p_f4_duty_out[1] = (f4_v_out[1] * p_ctrl->st_modulation.f4_1_div_vdc) + p_ctrl->st_modulation.f4_neutral_duty;

    rm_stepper_motor_driver_mod_limit(&(p_ctrl->st_modulation), p_f4_duty_out);
}                                      /* End of function rm_stepper_motor_driver_mod_run() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_mod_set_max_duty
 * Description  : Sets the maximum duty cycle
 * Arguments    : p_mod       - Pointer to the modulation data structure
 *                f4_max_duty - Maximum duty cycle to set
 * Return Value : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_mod_set_max_duty (stepper_motor_driver_modulation_t * p_mod, float f4_max_duty)
{
    if ((NULL != p_mod) && ((f4_max_duty > 0.0F) && (f4_max_duty <= 1.0F)))
    {
        p_mod->f4_max_duty     = f4_max_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * STEPPER_MOTOR_DRIVER_DEF_HALF;
    }
}                                      /* End of function rm_stepper_motor_driver_mod_set_max_duty() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_mod_set_min_duty
 * Description  : Sets the minimum duty cycle
 * Arguments    : p_mod       - Pointer to the modulation data structure
 *                f4_max_duty - Minimum duty cycle to set
 * Return Value : None
 **********************************************************************************************************************/
static void rm_stepper_motor_driver_mod_set_min_duty (stepper_motor_driver_modulation_t * p_mod, float f4_min_duty)
{
    if ((NULL != p_mod) && (f4_min_duty > 0.0F))
    {
        p_mod->f4_min_duty     = f4_min_duty;
        p_mod->f4_neutral_duty = (p_mod->f4_max_duty + p_mod->f4_min_duty) * STEPPER_MOTOR_DRIVER_DEF_HALF;
    }
}                                      /* End of function rm_stepper_motor_driver_mod_set_min_duty() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_mod_get_voltage_multiplier
 * Description  : Gets the voltage multiplier
 * Arguments    : p_mod     - Pointer to the modulation data structure
 * Return Value : Voltage multiplier
 **********************************************************************************************************************/
static float rm_stepper_motor_driver_mod_get_voltage_multiplier (stepper_motor_driver_modulation_t const * p_mod)
{
    float f4_usable_duty_cycle;

    f4_usable_duty_cycle = (p_mod->f4_max_duty - p_mod->f4_min_duty) -
                           (STEPPER_MOTOR_DRIVER_MULTIPLE_TWO * p_mod->f4_voltage_error_ratio);

    return f4_usable_duty_cycle;
}                                      /* End of function rm_stepper_motor_driver_mod_get_voltage_multiplier() */

/***********************************************************************************************************************
 * Function Name: rm_stepper_motor_driver_mod_get_vamax
 * Description  : Gets the maximum magnitude of voltage vector
 * Arguments    : p_mod     - The pointer to the modulation data structure
 * Return Value : The maximum magnitude of voltage vector
 **********************************************************************************************************************/
static float rm_stepper_motor_driver_mod_get_vamax (stepper_motor_driver_modulation_t const * p_mod)
{
    float ret;
    ret = rm_stepper_motor_driver_mod_get_voltage_multiplier(p_mod) * (p_mod->f4_vdc);

    return ret;
}                                      /* End of function rm_stepper_motor_driver_mod_get_vamax() */

#endif

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_cyclic
 * Description   : Cyclic process for driver access (Call at A/D conversion finish interrupt)
 * Arguments     : p_args - The pointer to arguments of A/D conversion finish interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_driver_cyclic (adc_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_driver_instance_ctrl_t * const p_instance =
        (stepper_motor_driver_instance_ctrl_t *) p_args->p_context;
    stepper_motor_driver_callback_args_t temp_args_t;

    if (NULL != p_instance)
    {
        /* Get A/D converted data (Phase current & main line voltage) */
        rm_stepper_motor_driver_current_get(p_instance);

        if (STEPPER_MOTOR_DRIVER_OPEN == p_instance->open)
        {
            /* Invoke the callback function if it is set. */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = STEPPER_MOTOR_DRIVER_EVENT_FORWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            /* Perform current control process (if set) */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = STEPPER_MOTOR_DRIVER_EVENT_CURRENT;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_FOC == (1))

            /* PWM modulation */
            if (STEPPER_MOTOR_DRIVER_FLG_SET == p_instance->u1_flag_offset_calc)
            {
                rm_stepper_motor_driver_modulation(p_instance);
            }
#endif

            /* Invoke the callback function if it is set. */
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = STEPPER_MOTOR_DRIVER_EVENT_BACKWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }
        }
    }
}                                      /* End of function rm_stepper_motor_driver_cyclic() */

#if (STEPPER_MOTOR_DRIVER_CFG_ALGORITHM_OPEN_LOOP == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_step_cyclic
 * Description   : Cyclic process for driver accsess
 * Arguments     : p_args - The pointer to arguments of timer callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_driver_step_cyclic (timer_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl =
        (stepper_motor_driver_instance_ctrl_t *) p_args->p_context;       /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */
    if (NULL != p_instance_ctrl)
    {
        stepper_motor_driver_extended_cfg_t const * p_extended =
            (stepper_motor_driver_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

        uint8_t sequence_length = STEPPER_MOTOR_DRIVER_FULL_STEP_SEQUENCE_LENGTH;
        uint8_t step_index      = 0U;

        if (STEPPER_MOTOR_DRIVER_FLG_SET == p_instance_ctrl->u1_flag_offset_calc)
        {
            if (p_instance_ctrl->u4_step_num == 0U)
            {
                /* Generate neutral PWM */
                rm_stepper_motor_driver_open_loop_set_all_duty(p_instance_ctrl,
                                                               g_neutral_sequence,
                                                               p_instance_ctrl->st_modulation.f4_neutral_duty,
                                                               p_instance_ctrl->st_modulation.f4_neutral_duty);

                /* Stop timer */
                p_extended->p_timer_instance->p_api->stop(p_extended->p_timer_instance->p_ctrl);

                /* Set motor inactive */
                p_instance_ctrl->u1_active = STEPPER_MOTOR_DRIVER_FLG_CLR;
            }
            else if (p_instance_ctrl->u4_step_moved <= p_instance_ctrl->u4_step_num)
            {
                if (p_instance_ctrl->f_vdc_ad > 0.0F)
                {
                    /* Calculate duty cycle */
                    p_instance_ctrl->f_duty_cycle_a = p_instance_ctrl->f_v_ref_a / p_instance_ctrl->f_vdc_ad;
                    p_instance_ctrl->f_duty_cycle_b = p_instance_ctrl->f_v_ref_b / p_instance_ctrl->f_vdc_ad;

                    /* Limit duty cycle */
                    if (p_instance_ctrl->f_duty_cycle_a < 0.0F)
                    {
                        p_instance_ctrl->f_duty_cycle_a = 0.0F;
                    }
                    else if (p_instance_ctrl->f_duty_cycle_a > 1.0F)
                    {
                        p_instance_ctrl->f_duty_cycle_a = 1.0F;
                    }
                    else
                    {
                        /* Do nothing */
                    }

                    if (p_instance_ctrl->f_duty_cycle_b < 0.0F)
                    {
                        p_instance_ctrl->f_duty_cycle_b = 0.0F;
                    }
                    else if (p_instance_ctrl->f_duty_cycle_b > 1.0F)
                    {
                        p_instance_ctrl->f_duty_cycle_b = 1.0F;
                    }
                    else
                    {
                        /* Do nothing */
                    }
                }
                else
                {
                    p_instance_ctrl->f_duty_cycle_a = 0.0F;
                    p_instance_ctrl->f_duty_cycle_b = 0.0F;
                }

                if (STEPPER_MOTOR_DRIVER_MODE_FULLSTEP == p_extended->control_mode)
                {
                    sequence_length = STEPPER_MOTOR_DRIVER_FULL_STEP_SEQUENCE_LENGTH;
                }
                else if (STEPPER_MOTOR_DRIVER_MODE_HALFSTEP == p_extended->control_mode)
                {
                    sequence_length = STEPPER_MOTOR_DRIVER_HALF_STEP_SEQUENCE_LENGTH;
                }
                else
                {
                    /* Do nothing */
                }

                /* Calculate the step index based on the rotation direction */
                if (STEPPER_MOTOR_DRIVER_DIRECTION_CW == p_instance_ctrl->direction)
                {
                    /* Clockwise rotation (CW) */
                    step_index =
                        (uint8_t) (((uint32_t) p_instance_ctrl->u1_sequence_index + p_instance_ctrl->u4_step_moved) %
                                   (uint32_t) sequence_length);
                }
                else if (STEPPER_MOTOR_DRIVER_DIRECTION_CCW == p_instance_ctrl->direction)
                {
                    /* Counterclockwise rotation (CCW) */
                    step_index = (uint8_t) (((uint32_t) p_instance_ctrl->u1_sequence_index +
                                             (uint32_t) sequence_length -
                                             (p_instance_ctrl->u4_step_moved % (uint32_t) sequence_length)) %
                                            (uint32_t) sequence_length);
                }
                else
                {
                    /* Do nothing */
                }

                if (STEPPER_MOTOR_DRIVER_MODE_FULLSTEP == p_extended->control_mode)
                {
                    rm_stepper_motor_driver_open_loop_set_all_duty(p_instance_ctrl,
                                                                   g_full_step_sequence[step_index],
                                                                   p_instance_ctrl->f_duty_cycle_a,
                                                                   p_instance_ctrl->f_duty_cycle_b);
                }
                else if (STEPPER_MOTOR_DRIVER_MODE_HALFSTEP == p_extended->control_mode)
                {
                    rm_stepper_motor_driver_open_loop_set_all_duty(p_instance_ctrl,
                                                                   g_half_step_sequence[step_index],
                                                                   p_instance_ctrl->f_duty_cycle_a,
                                                                   p_instance_ctrl->f_duty_cycle_b);
                }
                else
                {
                    /* Do nothing */
                }

                /* Increase step */
                p_instance_ctrl->u4_step_moved++;

                if (p_instance_ctrl->u4_step_moved > p_instance_ctrl->u4_step_num)
                {
                    /* Save sequence index */
                    p_instance_ctrl->u1_sequence_index = step_index;

                    /* Clear step */
                    p_instance_ctrl->u4_step_moved = 0U;
                    p_instance_ctrl->u4_step_num   = 0U;
                }
            }
            else
            {
                /* Do nothing */
            }
        }
    }
}                                      /* End of function rm_stepper_motor_driver_step_cyclic() */

#endif

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_adc_open
 * Description   : Open operation with adc module
 * Arguments     : p_cfg           - The pointer to configuration data
 * @retval FSP_SUCCESS               Open successfully
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_adc_open (stepper_motor_driver_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Start ADC module */
    if (NULL != p_cfg->p_adc_instance)
    {
        err = p_cfg->p_adc_instance->p_api->open(p_cfg->p_adc_instance->p_ctrl, p_cfg->p_adc_instance->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err = p_cfg->p_adc_instance->p_api->scanCfg(p_cfg->p_adc_instance->p_ctrl,
                                                        p_cfg->p_adc_instance
                                                        ->p_scan_group_cfg);
        }

        if (FSP_SUCCESS == err)
        {
            stepper_motor_driver_adc_sg_status_t sg_status = ADC_SG_STATUS_ACTIVE;                       /* PRQA S 4342 # Advisory R-10.5 */

            /* Start ADC Scan group by SW scan */
            err = R_ADC_ScanGroupStatusGet(p_cfg->p_adc_instance->p_ctrl, p_cfg->adc_group, &sg_status); /* PRQA S 3469 # Advisory D-4.9 */

            /* If last scan request is stuck, abort it to start new scan */
            if ((sg_status == ADC_SG_STATUS_ACTIVE) && (FSP_SUCCESS == err))                             /* PRQA S 4342 # Advisory R-10.5 */
            {
                /* Stop if any ADC Scan group is stuck or pending to start new scan request */
                err = R_ADC_ScanGroupStop(p_cfg->p_adc_instance->p_ctrl, p_cfg->adc_group);              /* PRQA S 3469 # Advisory D-4.9 */
            }

            if (FSP_SUCCESS == err)
            {
                err = p_cfg->p_adc_instance->p_api->scanGroupStart(p_cfg->p_adc_instance->p_ctrl, p_cfg->adc_group);

                /* Delay for ADC scan group to conversion */
                R_BSP_SoftwareDelay(200, BSP_DELAY_UNITS_MICROSECONDS);
            }
        }
    }

    return err;
}                                      /* End of function rm_stepper_motor_driver_adc_open() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_adc_trigger
 * Description   : Cyclic trigger for adc scan (Call at peak or trough interrupt)
 * Arguments     : p_args - The pointer to arguments of peak/trough interrupt callback
 * Return Value  : None
 **********************************************************************************************************************/
void rm_stepper_motor_driver_adc_trigger (timer_callback_args_t * p_args)
{
    stepper_motor_driver_instance_ctrl_t const * const p_driver_instance =
        (stepper_motor_driver_instance_ctrl_t const *) p_args->p_context;
    stepper_motor_driver_cfg_t const * p_driver_cfg =
        (stepper_motor_driver_cfg_t const *) p_driver_instance->p_cfg;

    FSP_PARAMETER_NOT_USED(p_args);

    if (STEPPER_MOTOR_DRIVER_OPEN == p_driver_instance->open)
    {
        stepper_motor_driver_adc_sg_status_t sg_status      = ADC_SG_STATUS_ACTIVE;                   /* PRQA S 4342 # Advisory R-10.5 */
        adc_instance_t const               * p_adc_instance = p_driver_instance->p_cfg->p_adc_instance;

        /* Start ADC Scan group by SW scan */
        (void) R_ADC_ScanGroupStatusGet(p_adc_instance->p_ctrl, p_driver_cfg->adc_group, &sg_status); /* PRQA S 3469 # Advisory D-4.9 */

        /* If last scan request is stuck, abort it to start new scan */
        if (sg_status == ADC_SG_STATUS_ACTIVE)                                                        /* PRQA S 4342 # Advisory R-10.5 */
        {
            /* Stop if any ADC Scan group is stuck or pending to start new scan request */
            (void) R_ADC_ScanGroupStop(p_adc_instance->p_ctrl, p_driver_cfg->adc_group);              /* PRQA S 3469 # Advisory D-4.9 */
        }

        p_adc_instance->p_api->scanGroupStart(p_adc_instance->p_ctrl, p_driver_cfg->adc_group);
    }
}                                      /* End of function rm_stepper_motor_driver_adc_trigger() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_adc_sw_trigger_method_check
 * Description   : Checking if ADC is triggered by software.
 * Arguments     : p_adc_sg_cfg - The pointer to scan groups of ADC
 * Return Value  : ADC software trigger information.
 **********************************************************************************************************************/
static bool rm_stepper_motor_driver_adc_sw_trigger_method_check (
    stepper_motor_driver_adc_sg_generic_cfg_t const * p_adc_sg_cfg)
{
    /* Check if trigger ADC by hardware or software */
    if (NULL != p_adc_sg_cfg)
    {
        if (ADC_SG_TRIGGER_METHOD_SW == p_adc_sg_cfg->trigger_method)
        {
            return true;
        }
    }

    return false;
}

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_tsg3_open
 * Description   : Open operation with TSG3 module and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * @retval FSP_SUCCESS               Open successfully
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_tsg3_open (stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                    stepper_motor_driver_cfg_t const * const     p_cfg)
{
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    stepper_motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
        (stepper_motor_driver_adc_sg_cfg_t const *) p_cfg->p_adc_instance->p_scan_group_cfg;
    timer_instance_t const * p_tsg3_instance_a = p_extended_cfg->p_tsg3_three_phase_a_instance;
    timer_instance_t const * p_tsg3_instance_b = p_extended_cfg->p_tsg3_three_phase_b_instance;

    fsp_err_t err = FSP_SUCCESS;

    if ((NULL != p_tsg3_instance_a) && (NULL != p_tsg3_instance_b))
    {
        /* Initialize the TSG3 module */
        err = p_tsg3_instance_a->p_api->open(p_tsg3_instance_a->p_ctrl, p_tsg3_instance_a->p_cfg);

        if (FSP_SUCCESS == err)
        {
            err = p_tsg3_instance_b->p_api->open(p_tsg3_instance_b->p_ctrl, p_tsg3_instance_b->p_cfg);
        }

        if (FSP_SUCCESS == err)
        {
            if (NULL != p_cfg->p_adc_instance)
            {
                /* Check if trigger ADC by hardware or software */
                uint8_t adc_group_index             = STEPPER_MOTOR_DRIVER_ADC_GROUP_MASK_TO_INDEX(p_cfg->adc_group); /* PRQA S 3391, 3469 # Advisory R-12.1, Advisory D-4.9 */
                bool    adc_sw_trigger_method_check = rm_stepper_motor_driver_adc_sw_trigger_method_check(
                    p_adc_sg_cfg->p_sg_cfg[adc_group_index]);

                if (adc_sw_trigger_method_check)
                {
                    /* Set callback function for TSG3 peak/valley interrupt if trigger ADC by software */
                    err = p_tsg3_instance_a->p_api->callbackSet(p_tsg3_instance_a->p_ctrl,
                                                                rm_stepper_motor_driver_adc_trigger,
                                                                p_instance_ctrl,
                                                                &(p_instance_ctrl->timer_callback_args));
                }
            }
        }
    }

    return err;
}                                      /* End of function rm_stepper_motor_driver_tsg3_open() */

#endif                                 /* End of #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TSG3 == (1)) */

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_gtm_open
 * Description   : Open operation of GTM module (Sub-module: ATOM, DTM)
 *                  and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : FSP_SUCCESS - GTM and sub-modules driver has been opened successfully.
 *               : Others      - Error returned from the GTM driver or one of GTM sub-modules.
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_gtm_open (stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                   stepper_motor_driver_cfg_t const * const     p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;
    timer_instance_t const * const * p_gtm_instance = p_extended_cfg->p_gtm_pwm_instance;
    uint8_t gtm_submodule;

    if (NULL != p_gtm_instance)
    {
        for (gtm_submodule = (uint8_t) STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_GTM;
             gtm_submodule < (uint8_t) STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_NUMBER;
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

        /* Used ATOM channel phase AH to trigger ADC by software */
        if ((FSP_SUCCESS == err) && (NULL != p_cfg->p_adc_instance))
        {
            stepper_motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
                (stepper_motor_driver_adc_sg_cfg_t const *) p_cfg->p_adc_instance->p_scan_group_cfg;

            err =
                rm_stepper_motor_driver_adc_sw_trigger_callback_set(p_instance_ctrl,
                                                                    p_adc_sg_cfg,
                                                                    p_gtm_instance[
                                                                        STEPPER_MOTOR_DRIVER_GTM_SUBMODULE_ATOM_PHASE_AH]);
        }
    }

    return err;
}                                      /* End of function rm_stepper_motor_driver_gtm_open() */

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_adc_sw_trigger_callback_set
 * Description   : Assigning ADC software trigger to callback of a timer interrupt.
 * Arguments     : p_instance_ctrl  - The pointer to motor driver instance control.
 *               : p_adc_sg_cfg     - The pointer to scan groups of ADC.
 *               : p_timer_instance - The pointer to timer instance that trigger interrupt.
 * Return Value  : FSP_SUCCESS - Callback is set successfully or it is ADC hardware trigger.
 *               : Others      - Error returned from the underlying driver.
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_adc_sw_trigger_callback_set (
    stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
    stepper_motor_driver_adc_sg_cfg_t const    * p_adc_sg_cfg,
    timer_instance_t const                     * p_timer_instance)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Check if trigger ADC by hardware or software */
    uint8_t adc_group_index = STEPPER_MOTOR_DRIVER_ADC_GROUP_MASK_TO_INDEX(p_instance_ctrl->p_cfg->adc_group); /* PRQA S 3391, 3469 # Advisory R-12.1, Advisory D-4.9 */

    bool adc_sw_trigger_method_check =
        rm_stepper_motor_driver_adc_sw_trigger_method_check(p_adc_sg_cfg->p_sg_cfg[adc_group_index]);

    if (adc_sw_trigger_method_check)
    {
        /* If it is ADC scan trigger by software, assign ADC trigger to callback of PWM timer interrupt */
        err = p_timer_instance->p_api->callbackSet(p_timer_instance->p_ctrl,
                                                   rm_stepper_motor_driver_adc_trigger,
                                                   p_instance_ctrl,
                                                   &(p_instance_ctrl->timer_callback_args));
    }
    else
    {
        /* If it is hardware trigger, skip setting callback to timer interrupt */
    }

    return err;
}

#endif                                 /* End of #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_GTM == (1)) */

#if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1))

/***********************************************************************************************************************
 * Function Name : rm_stepper_motor_driver_taud_open
 * Description   : Open operation of TAUD module
 *                  and set callback function if trigger ADC by software.
 * Arguments     : p_instance_ctrl - The pointer to instance control
 *               : p_cfg           - The pointer to configuration data
 * Return Value  : FSP_SUCCESS - TAUD sub-modules driver has been opened successfully.
 *               : Others      - Error returned from one of TAUD sub-modules.
 **********************************************************************************************************************/
static fsp_err_t rm_stepper_motor_driver_taud_open (stepper_motor_driver_instance_ctrl_t * const p_instance_ctrl,
                                                    stepper_motor_driver_cfg_t const * const     p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    stepper_motor_driver_extended_cfg_t const * p_extended_cfg =
        (stepper_motor_driver_extended_cfg_t const *) p_cfg->p_extend;

    /* Pointer for TAUD instance pointer array */
    timer_instance_t const * const * p_taud_instance = p_extended_cfg->p_taud_pwm_instance;

    /* Pointer for TAPA support module */
    tapa_instance_t const * p_tapa_instance = p_extended_cfg->p_taud_tapa;

    /* Initialize Triangle PWM Output With Dead Time */
    /* Open Master channel */
    if (FSP_SUCCESS == err)
    {
        err =
            p_taud_instance[STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_api->open(p_taud_instance[
                                                                                              STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_ctrl,
                                                                                          p_taud_instance[
                                                                                              STEPPER_MOTOR_DRIVER_TAUD_SUBMODULE_TAUD_MASTER]->p_cfg);
    }

    /* Initialize TAPA support module for AD conversion trigger */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_tapa_instance)
        {
            err = p_tapa_instance->p_api->open(p_tapa_instance->p_ctrl, p_tapa_instance->p_cfg);
        }
    }

    /* Use TAPA ISR for peak or trough trigger ADC Scan process */
    if (FSP_SUCCESS == err)
    {
        if (NULL != p_cfg->p_adc_instance)
        {
            stepper_motor_driver_adc_sg_cfg_t const * p_adc_sg_cfg =
                (stepper_motor_driver_adc_sg_cfg_t const *) p_cfg->p_adc_instance->p_scan_group_cfg;

            /* Check if trigger ADC by hardware or software */
            uint8_t adc_group_index = STEPPER_MOTOR_DRIVER_ADC_GROUP_MASK_TO_INDEX(p_cfg->adc_group); /* PRQA S 3391, 3469 # Advisory R-12.1, Advisory D-4.9 */

            bool adc_sw_trigger_method_check = rm_stepper_motor_driver_adc_sw_trigger_method_check(
                p_adc_sg_cfg->p_sg_cfg[adc_group_index]);

            if (adc_sw_trigger_method_check)
            {
                /* Set callback function for peak/trough interrupt if trigger ADC by software */
                err = p_tapa_instance->p_api->callbackSet(p_tapa_instance->p_ctrl,
                                                          rm_stepper_motor_driver_adc_trigger,
                                                          p_instance_ctrl,
                                                          &(p_instance_ctrl->timer_callback_args));
            }
        }
    }

    return err;
}                                      /* End of function rm_stepper_motor_driver_taud_open() */

#endif                                 /* End of #if (STEPPER_MOTOR_DRIVER_CFG_PWM_OUTPUT_MODULE_TAUD == (1)) */
