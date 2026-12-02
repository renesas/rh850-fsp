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
#include "rm_motor_180_control_hall.h"                              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_180_CONTROL_HALL_OPEN               (0x31383048U) /* "180H" in ASCII */
#define     MOTOR_180_CONTROL_HALL_CLOSE              (0U)

#define     MOTOR_180_CONTROL_HALL_TWOPI              (3.14159265358979F * 2.0F)

/* To translate (rpm) => (rad/s) */
#define     MOTOR_180_CONTROL_HALL_TWOPI_DIV_60       (MOTOR_180_CONTROL_HALL_TWOPI / 60.0F)

#define     MOTOR_180_CONTROL_HALL_HZ_TRANS           (1000U) /* x1000 */
#define     MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE    (720U)
#define     MOTOR_180_CONTROL_HALL_PHASE_SHIFT_120    (240U)
#define     MOTOR_180_CONTROL_HALL_PHASE_SHIFT_240    (480U)
#define     MOTOR_180_CONTROL_HALL_SINE_AMPLITUDE     (1024.0F)

#ifndef MOTOR_180_CONTROL_HALL_ERROR_RETURN

 #define MOTOR_180_CONTROL_HALL_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void rm_motor_180_control_hall_speed_cyclic(timer_callback_args_t * p_args);
void rm_motor_180_control_hall_driver_callback(motor_180_driver_callback_args_t * p_args);

static void rm_motor_180_control_hall_ctrl_reset(motor_180_control_hall_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_hall_speed_calc(motor_180_control_hall_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_hall_wait_motorstop(motor_180_control_hall_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_hall_angle_update(motor_180_control_hall_instance_ctrl_t * p_ctrl);
static void rm_motor_180_control_hall_sine_modulation(motor_180_control_hall_instance_ctrl_t * p_ctrl,
                                                      motor_180_driver_instance_t const      * p_driver);

static void  rm_motor_180_control_hall_speed_ref_set(motor_180_control_hall_instance_ctrl_t * const p_ctrl);
static void  rm_motor_180_control_hall_voltage_ref_set(motor_180_control_hall_instance_ctrl_t * const p_ctrl);
static float rm_motor_180_control_hall_pi_ctrl(motor_180_control_hall_instance_ctrl_t * p_ctrl); /* PRQA S 5209 EOF # Advisory D-4.6 */
static void  rm_motor_180_control_hall_check_timeout_error(motor_180_control_hall_instance_ctrl_t * p_ctrl,
                                                           uint32_t                                 u4_timeout_limit);
static float rm_motor_180_control_hall_lpff(float f4_lpf_input, float f4_pre_lpf_output, float f4_lpf_k);
static float rm_motor_180_control_hall_limitf(float f4_value, float f4_max, float f4_min);
static float rm_motor_180_control_hall_limitf_h(float f4_value, float f4_max);
static float rm_motor_180_control_hall_limitf_l(float f4_value, float f4_min);
static float rm_motor_180_control_hall_limitf_abs(float f4_value, float f4_limit_value);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* Sine lookup table: 720 points, 0.5 deg/point, range [-1024, +1024]
 * g_sine_table[i] = (int16_t)(sinf(i * 2 * PI / 720) * 1024) */
static const int16_t g_sine_table[MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE] = /* PRQA S 3218 # Advisory R-8.9 */
{
    0,     9,      18,      27,     36,    45,     54,     63,    71,    80,
    89,    98,     107,     116,    125,   134,    143,    151,   160,   169,
    178,   187,    195,     204,    213,   222,    230,    239,   248,   256,
    265,   274,    282,     291,    299,   308,    316,    325,   333,   342,
    350,   359,    367,     375,    384,   392,    400,    408,   416,   425,
    433,   441,    449,     457,    465,   473,    481,    489,   496,   504,
    512,   520,    527,     535,    543,   550,    558,    565,   573,   580,
    587,   595,    602,     609,    616,   623,    630,    637,   644,   651,
    658,   665,    672,     679,    685,   692,    698,    705,   711,   718,
    724,   730,    737,     743,    749,   755,    761,    767,   773,   779,
    784,   790,    796,     801,    807,   812,    818,    823,   828,   834,
    839,   844,    849,     854,    859,   864,    868,    873,   878,   882,
    887,   891,    896,     900,    904,   908,    912,    916,   920,   924,
    928,   932,    935,     939,    943,   946,    949,    953,   956,   959,
    962,   965,    968,     971,    974,   977,    979,    982,   984,   987,
    989,   991,    994,     996,    998,   1000,   1002,   1003,  1005,  1007,
    1008,  1010,   1011,    1013,   1014,  1015,   1016,   1017,  1018,  1019,
    1020,  1021,   1022,    1022,   1023,  1023,   1023,   1024,  1024,  1024,
    1024,  1024,   1024,    1024,   1023,  1023,   1023,   1022,  1022,  1021,
    1020,  1019,   1018,    1017,   1016,  1015,   1014,   1013,  1011,  1010,
    1008,  1007,   1005,    1003,   1002,  1000,   998,    996,   994,   991,
    989,   987,    984,     982,    979,   977,    974,    971,   968,   965,
    962,   959,    956,     953,    949,   946,    943,    939,   935,   932,
    928,   924,    920,     916,    912,   908,    904,    900,   896,   891,
    887,   882,    878,     873,    868,   864,    859,    854,   849,   844,
    839,   834,    828,     823,    818,   812,    807,    801,   796,   790,
    784,   779,    773,     767,    761,   755,    749,    743,   737,   730,
    724,   718,    711,     705,    698,   692,    685,    679,   672,   665,
    658,   651,    644,     637,    630,   623,    616,    609,   602,   595,
    587,   580,    573,     565,    558,   550,    543,    535,   527,   520,
    512,   504,    496,     489,    481,   473,    465,    457,   449,   441,
    433,   425,    416,     408,    400,   392,    384,    375,   367,   359,
    350,   342,    333,     325,    316,   308,    299,    291,   282,   274,
    265,   256,    248,     239,    230,   222,    213,    204,   195,   187,
    178,   169,    160,     151,    143,   134,    125,    116,   107,   98,
    89,    80,     71,      63,     54,    45,     36,     27,    18,    9,
    0,     -9,     -18,     -27,    -36,   -45,    -54,    -63,   -71,   -80,
    -89,   -98,    -107,    -116,   -125,  -134,   -143,   -151,  -160,  -169,
    -178,  -187,   -195,    -204,   -213,  -222,   -230,   -239,  -248,  -256,
    -265,  -274,   -282,    -291,   -299,  -308,   -316,   -325,  -333,  -342,
    -350,  -359,   -367,    -375,   -384,  -392,   -400,   -408,  -416,  -425,
    -433,  -441,   -449,    -457,   -465,  -473,   -481,   -489,  -496,  -504,
    -512,  -520,   -527,    -535,   -543,  -550,   -558,   -565,  -573,  -580,
    -587,  -595,   -602,    -609,   -616,  -623,   -630,   -637,  -644,  -651,
    -658,  -665,   -672,    -679,   -685,  -692,   -698,   -705,  -711,  -718,
    -724,  -730,   -737,    -743,   -749,  -755,   -761,   -767,  -773,  -779,
    -784,  -790,   -796,    -801,   -807,  -812,   -818,   -823,  -828,  -834,
    -839,  -844,   -849,    -854,   -859,  -864,   -868,   -873,  -878,  -882,
    -887,  -891,   -896,    -900,   -904,  -908,   -912,   -916,  -920,  -924,
    -928,  -932,   -935,    -939,   -943,  -946,   -949,   -953,  -956,  -959,
    -962,  -965,   -968,    -971,   -974,  -977,   -979,   -982,  -984,  -987,
    -989,  -991,   -994,    -996,   -998,  -1000,  -1002,  -1003, -1005, -1007,
    -1008, -1010,  -1011,   -1013,  -1014, -1015,  -1016,  -1017, -1018, -1019,
    -1020, -1021,  -1022,   -1022,  -1023, -1023,  -1023,  -1024, -1024, -1024,
    -1024, -1024,  -1024,   -1024,  -1023, -1023,  -1023,  -1022, -1022, -1021,
    -1020, -1019,  -1018,   -1017,  -1016, -1015,  -1014,  -1013, -1011, -1010,
    -1008, -1007,  -1005,   -1003,  -1002, -1000,  -998,   -996,  -994,  -991,
    -989,  -987,   -984,    -982,   -979,  -977,   -974,   -971,  -968,  -965,
    -962,  -959,   -956,    -953,   -949,  -946,   -943,   -939,  -935,  -932,
    -928,  -924,   -920,    -916,   -912,  -908,   -904,   -900,  -896,  -891,
    -887,  -882,   -878,    -873,   -868,  -864,   -859,   -854,  -849,  -844,
    -839,  -834,   -828,    -823,   -818,  -812,   -807,   -801,  -796,  -790,
    -784,  -779,   -773,    -767,   -761,  -755,   -749,   -743,  -737,  -730,
    -724,  -718,   -711,    -705,   -698,  -692,   -685,   -679,  -672,  -665,
    -658,  -651,   -644,    -637,   -630,  -623,   -616,   -609,  -602,  -595,
    -587,  -580,   -573,    -565,   -558,  -550,   -543,   -535,  -527,  -520,
    -512,  -504,   -496,    -489,   -481,  -473,   -465,   -457,  -449,  -441,
    -433,  -425,   -416,    -408,   -400,  -392,   -384,   -375,  -367,  -359,
    -350,  -342,   -333,    -325,   -316,  -308,   -299,   -291,  -282,  -274,
    -265,  -256,   -248,    -239,   -230,  -222,   -213,   -204,  -195,  -187,
    -178,  -169,   -160,    -151,   -143,  -134,   -125,   -116,  -107,  -98,
    -89,   -80,    -71,     -63,    -54,   -45,    -36,    -27,   -18,   -9,
};

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_180_control_api_t g_motor_180_control_on_motor_180_control_hall = /* PRQA S 1514, 1712 EOF # Advisory R-8.7 & Advisory R-8.9, DP_MSR_R-5.1_UC1 */
{
    .open                = &RM_MOTOR_180_CONTROL_HALL_Open,
    .close               = &RM_MOTOR_180_CONTROL_HALL_Close,
    .run                 = &RM_MOTOR_180_CONTROL_HALL_Run,
    .stop                = &RM_MOTOR_180_CONTROL_HALL_Stop,
    .reset               = &RM_MOTOR_180_CONTROL_HALL_Reset,
    .speedSet            = &RM_MOTOR_180_CONTROL_HALL_SpeedSet,
    .speedGet            = &RM_MOTOR_180_CONTROL_HALL_SpeedGet,
    .currentGet          = &RM_MOTOR_180_CONTROL_HALL_CurrentGet,
    .waitStopFlagGet     = &RM_MOTOR_180_CONTROL_HALL_WaitStopFlagGet,
    .timeoutErrorFlagGet = &RM_MOTOR_180_CONTROL_HALL_TimeoutErrorFlagGet,
    .patternErrorFlagGet = &RM_MOTOR_180_CONTROL_HALL_PatternErrorFlagGet,
    .voltageRefGet       = &RM_MOTOR_180_CONTROL_HALL_VoltageRefGet,
    .parameterUpdate     = &RM_MOTOR_180_CONTROL_HALL_ParameterUpdate,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_180_CONTROL_HALL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the motor hall 180 detection module. Implements @ref motor_180_control_api_t::open.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 * @param[in]     p_cfg  Pointer to the Hall control configuration.
 *
 * @retval FSP_SUCCESS              Motor 180 control hall successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer or invalid configuration.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open. This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_Open (motor_180_control_ctrl_t * const      p_ctrl,                           /* PRQA S 1505 EOF # Advisory R-8.7 */
                                          motor_180_control_cfg_t const * const p_cfg)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_cfg));
    FSP_ASSERT((NULL != p_cfg->p_extend));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN != p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);
#endif

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_cfg->p_extend;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((0U != p_cfg->motor_param.u4_motor_pp), FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((NULL != p_extended_cfg->p_motor_180_driver_instance),
                                        FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((NULL != p_extended_cfg->p_speed_cyclic_timer_instance),
                                        FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((NULL != p_extended_cfg->p_speed_calc_timer_instance),
                                        FSP_ERR_INVALID_ARGUMENT);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((NULL != p_extended_cfg->p_hall_angle_table), FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t    err = FSP_SUCCESS;
    timer_info_t timer_info;

    p_instance_ctrl->p_cfg = p_cfg;

    rm_motor_180_control_hall_ctrl_reset(p_instance_ctrl);

    p_instance_ctrl->f4_rpm2rad = (float) (p_instance_ctrl->p_cfg->motor_param.u4_motor_pp) *
                                  MOTOR_180_CONTROL_HALL_TWOPI_DIV_60;
    p_instance_ctrl->f4_speed_calc_base =
        MOTOR_180_CONTROL_HALL_TWOPI * (float) p_instance_ctrl->p_cfg->u4_free_run_timer_freq *
        (float) MOTOR_180_CONTROL_HALL_HZ_TRANS * (float) MOTOR_180_CONTROL_HALL_HZ_TRANS;

    /* Open motor 180 driver access module */
    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        err = p_extended_cfg->p_motor_180_driver_instance->p_api->open(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl,
            p_extended_cfg->p_motor_180_driver_instance->p_cfg);
    }

    if (FSP_SUCCESS == err)
    {
        /* Open speed cyclic timer module */
        if (NULL != p_extended_cfg->p_speed_cyclic_timer_instance)
        {
            err = p_extended_cfg->p_speed_cyclic_timer_instance->p_api->open(
                p_extended_cfg->p_speed_cyclic_timer_instance->p_ctrl,
                p_extended_cfg->p_speed_cyclic_timer_instance->p_cfg);

            if (FSP_SUCCESS == err)
            {
                err = p_extended_cfg->p_speed_cyclic_timer_instance->p_api->start(
                    p_extended_cfg->p_speed_cyclic_timer_instance->p_ctrl);
            }
        }
    }

    if (FSP_SUCCESS == err)
    {
        /* Open speed calculation timer module */
        if (NULL != p_extended_cfg->p_speed_calc_timer_instance)
        {
            err = p_extended_cfg->p_speed_calc_timer_instance->p_api->open(
                p_extended_cfg->p_speed_calc_timer_instance->p_ctrl,
                p_extended_cfg->p_speed_calc_timer_instance->p_cfg);

            if (FSP_SUCCESS == err)
            {
                err = p_extended_cfg->p_speed_calc_timer_instance->p_api->start(
                    p_extended_cfg->p_speed_calc_timer_instance->p_ctrl);
            }

            if (FSP_SUCCESS == err)
            {
                err = p_extended_cfg->p_speed_calc_timer_instance->p_api->infoGet(
                    p_extended_cfg->p_speed_calc_timer_instance->p_ctrl,
                    &timer_info);

                p_instance_ctrl->timer_direction = timer_info.count_direction;
            }
        }
    }

    /* Mark driver as open */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = MOTOR_180_CONTROL_HALL_OPEN;
    }
    else
    {
        (void) g_motor_180_control_on_motor_180_control_hall.close(p_instance_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified motor hall 180 detection module. Implements @ref motor_180_control_api_t::close.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_Close (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    fsp_err_t err_close        = FSP_SUCCESS;
    fsp_err_t err_driver       = FSP_SUCCESS;
    fsp_err_t err_cyclic_timer = FSP_SUCCESS;
    fsp_err_t err_calc_timer   = FSP_SUCCESS;

    rm_motor_180_control_hall_ctrl_reset(p_instance_ctrl);

    /* Close motor 180 driver access */
    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        err_driver = p_extended_cfg->p_motor_180_driver_instance->p_api->close(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl);

        if ((FSP_SUCCESS == err_close) && (FSP_SUCCESS != err_driver))
        {
            err_close = err_driver;
        }
    }

    /* Close speed cyclic timer module */
    if (NULL != p_extended_cfg->p_speed_cyclic_timer_instance)
    {
        err_cyclic_timer = p_extended_cfg->p_speed_cyclic_timer_instance->p_api->close(
            p_extended_cfg->p_speed_cyclic_timer_instance->p_ctrl);

        if ((FSP_SUCCESS == err_close) && (FSP_SUCCESS != err_cyclic_timer))
        {
            err_close = err_cyclic_timer;
        }
    }

    /* Close speed calculation timer module */
    if (NULL != p_extended_cfg->p_speed_calc_timer_instance)
    {
        err_calc_timer = p_extended_cfg->p_speed_calc_timer_instance->p_api->close(
            p_extended_cfg->p_speed_calc_timer_instance->p_ctrl);

        if ((FSP_SUCCESS == err_close) && (FSP_SUCCESS != err_calc_timer))
        {
            err_close = err_calc_timer;
        }
    }

    if (FSP_SUCCESS == err_close)
    {
        p_instance_ctrl->open = MOTOR_180_CONTROL_HALL_CLOSE;
    }

    return err_close;
}

/*******************************************************************************************************************//**
 * @brief Run motor (Start motor rotation). Implements @ref motor_180_control_api_t::run.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully started.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_Run (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    p_instance_ctrl->active = MOTOR_180_CONTROL_STATUS_ACTIVE;

    /* Read Hall GPIO immediately to initialize f4_angle_u to the actual rotor sector.
     * Without this, the first sine output is always at 0-degree regardless of rotor position,
     * which may produce braking torque if the rotor is near 180-degree. */
    uint32_t u4_level;
    uint8_t  u1_signal = 0U;
    uint8_t  u1_dir;

    u4_level   = (uint32_t) R_BSP_PinRead(p_extended_cfg->port_hall_sensor_u);
    u1_signal  = (uint8_t) (u4_level << 2U);
    u4_level   = (uint32_t) R_BSP_PinRead(p_extended_cfg->port_hall_sensor_v);
    u1_signal |= (uint8_t) (u4_level << 1U);
    u4_level   = (uint32_t) R_BSP_PinRead(p_extended_cfg->port_hall_sensor_w);
    u1_signal |= (uint8_t) (u4_level);

    if (MOTOR_180_CONTROL_HALL_CURRENT_DIRECTION_REVERSE == p_extended_cfg->current_direction)
    {
        u1_signal = (uint8_t) (~u1_signal) & 0x7U;
    }

    u1_dir = (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_instance_ctrl->direction) ? 0U : 1U;

    /* Only snap angle if Hall state is valid (not 0x00 all-LOW or 0x07 all-HIGH) */
    if ((0x00U != u1_signal) && (0x07U != u1_signal))
    {
        p_instance_ctrl->f4_angle_u          = (float) p_extended_cfg->p_hall_angle_table[u1_dir][u1_signal & 0x7U];
        p_instance_ctrl->u1_last_hall_signal = u1_signal;
    }

    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        p_extended_cfg->p_motor_180_driver_instance->p_api->run(p_extended_cfg->p_motor_180_driver_instance->p_ctrl);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_180_control_api_t::stop.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully stopped.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_Stop (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    rm_motor_180_control_hall_ctrl_reset(p_instance_ctrl);

    /* Re-arm the wait-stop countdown after reset (reset clears it) so that
     * the next Run() waits for the motor to spin down before restarting */
    p_instance_ctrl->flag_wait_stop = MOTOR_180_CONTROL_WAIT_STOP_FLAG_SET;

    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        p_extended_cfg->p_motor_180_driver_instance->p_api->stop(p_extended_cfg->p_motor_180_driver_instance->p_ctrl);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of motor hall 180 detection module. Implements @ref motor_180_control_api_t::reset.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Also returns any error propagated from the underlying driver or middleware instances.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_Reset (motor_180_control_ctrl_t * const p_ctrl)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    fsp_err_t err = FSP_SUCCESS;

    rm_motor_180_control_hall_ctrl_reset(p_instance_ctrl);

    /* Re-arm the wait-stop countdown after reset */
    p_instance_ctrl->flag_wait_stop = MOTOR_180_CONTROL_WAIT_STOP_FLAG_SET;

    /* reset motor 180 driver access */
    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        err = p_extended_cfg->p_motor_180_driver_instance->p_api->reset(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set speed[rpm]. Implements @ref motor_180_control_api_t::speedSet.
 *
 * @param[in,out] p_ctrl    Pointer to the Hall control instance control block.
 * @param[in]     speed_rpm Speed reference in rpm.
 *
 * @retval FSP_SUCCESS              Successfully set speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_SpeedSet (motor_180_control_ctrl_t * const p_ctrl, float const speed_rpm)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
#endif
    motor_180_control_rotation_direction_t new_direction;

    if (0.0F <= speed_rpm)
    {
        new_direction = MOTOR_180_CONTROL_ROTATION_DIRECTION_CW;
        p_instance_ctrl->f4_ref_speed_rad = speed_rpm * p_instance_ctrl->f4_rpm2rad;
    }
    else
    {
        new_direction = MOTOR_180_CONTROL_ROTATION_DIRECTION_CCW;
        p_instance_ctrl->f4_ref_speed_rad = (-speed_rpm) * p_instance_ctrl->f4_rpm2rad;
    }

    /* When the direction changes, reset the speed state
     * to prevent the PI controller from being confused by speed measurements from the previous direction
     */
    if (new_direction != p_instance_ctrl->direction)
    {
        p_instance_ctrl->direction             = new_direction;
        p_instance_ctrl->f4_speed_rad          = 0.0F;
        p_instance_ctrl->f4_pi_ctrl_refi       = 0.0F;
        p_instance_ctrl->f4_pi_ctrl_err        = 0.0F;
        p_instance_ctrl->f4_ref_speed_rad_ctrl = 0.0F;
        p_instance_ctrl->f4_pseudo_speed_rad   = 0.0F;
        p_instance_ctrl->u4_hall_intr_cnt      = 0U;
        p_instance_ctrl->u1_speed_buf_filled   = 0U;
        p_instance_ctrl->u4_timer_cnt_ave      = 0U;
        p_instance_ctrl->u1_last_hall_signal   = 0U;

        for (uint8_t u8_buffer_index = 0U; u8_buffer_index < MOTOR_180_CONTROL_HALL_TIMES; u8_buffer_index++)
        {
            p_instance_ctrl->u4_timer_cnt_buf[u8_buffer_index] = 0U;
        }

        p_instance_ctrl->u4_timer_cnt_num = 0U;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get speed. Implements @ref motor_180_control_api_t::speedGet.
 *
 * @param[in,out] p_ctrl      Pointer to the Hall control instance control block.
 * @param[out]    p_speed_rpm Pointer to store the signed speed in rpm.
 *
 * @retval FSP_SUCCESS              Successfully got speed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_SpeedGet (motor_180_control_ctrl_t * const p_ctrl, float * const p_speed_rpm) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((p_speed_rpm != NULL), FSP_ERR_INVALID_ARGUMENT);
#endif

    if (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_instance_ctrl->direction)
    {
        *p_speed_rpm = p_instance_ctrl->f4_speed_rad / p_instance_ctrl->f4_rpm2rad;
    }
    else
    {
        *p_speed_rpm = (-p_instance_ctrl->f4_speed_rad) / p_instance_ctrl->f4_rpm2rad;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get current. Implements @ref motor_180_control_api_t::currentGet.
 *
 * @param[in,out] p_ctrl           Pointer to the Hall control instance control block.
 * @param[out]    p_current_status Pointer to store measured phase current status.
 *
 * @retval FSP_SUCCESS              Successfully got current.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_CurrentGet (motor_180_control_ctrl_t * const          p_ctrl,
                                                motor_180_driver_current_status_t * const p_current_status)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((NULL != p_current_status), FSP_ERR_INVALID_ARGUMENT);
#endif

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    if (NULL != p_extended_cfg->p_motor_180_driver_instance)
    {
        p_extended_cfg->p_motor_180_driver_instance->p_api->currentGet(
            p_extended_cfg->p_motor_180_driver_instance->p_ctrl,
            p_current_status);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref motor_180_control_api_t::waitStopFlagGet.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 * @param[out]    p_flag Pointer to store the wait-stop flag.
 *
 * @retval FSP_SUCCESS              Successfully got wait stop flag.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_WaitStopFlagGet (motor_180_control_ctrl_t * const           p_ctrl,
                                                     motor_180_control_wait_stop_flag_t * const p_flag)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((p_flag != NULL), FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_flag = p_instance_ctrl->flag_wait_stop;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get timeout error flag. Implements @ref motor_180_control_api_t::timeoutErrorFlagGet.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 * @param[out]    p_timeout_error_flag Pointer to store the timeout error flag.
 *
 * @retval FSP_SUCCESS              Successfully got timeout error flag.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_TimeoutErrorFlagGet (motor_180_control_ctrl_t * const               p_ctrl,
                                                         motor_180_control_timeout_error_flag_t * const p_timeout_error_flag)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((p_timeout_error_flag != NULL), FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_timeout_error_flag = p_instance_ctrl->timeout_error_flag;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get pattern error flag. Implements @ref motor_180_control_api_t::patternErrorFlagGet.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 * @param[out]    p_pattern_error_flag Pointer to store the pattern error flag.
 *
 * @retval FSP_SUCCESS              Successfully got pattern error flag.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_PatternErrorFlagGet (motor_180_control_ctrl_t * const               p_ctrl,
                                                         motor_180_control_pattern_error_flag_t * const p_pattern_error_flag)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((p_pattern_error_flag != NULL), FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_pattern_error_flag = p_instance_ctrl->pattern_error_flag;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get voltage ref. Implements @ref motor_180_control_api_t::voltageRefGet.
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 * @param[out]    p_voltage_ref Pointer to store the voltage reference mode.
 *
 * @retval FSP_SUCCESS              Successfully got voltage ref.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_VoltageRefGet (motor_180_control_ctrl_t * const        p_ctrl,
                                                   motor_180_control_voltage_ref_t * const p_voltage_ref)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((p_voltage_ref != NULL), FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_voltage_ref = p_instance_ctrl->flag_voltage_ref;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of hall 180 detection module. Implements @ref motor_180_control_api_t::parameterUpdate
 *
 * @param[in,out] p_ctrl Pointer to the Hall control instance control block.
 * @param[in]     p_cfg  Pointer to the updated Hall control configuration.
 *
 * @retval FSP_SUCCESS              Successfully updated the parameters.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_180_CONTROL_HALL_ParameterUpdate (motor_180_control_ctrl_t * const      p_ctrl,
                                                     motor_180_control_cfg_t const * const p_cfg)
{
    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl = (motor_180_control_hall_instance_ctrl_t *) p_ctrl;

#if MOTOR_180_CONTROL_HALL_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT((NULL != p_instance_ctrl));
    FSP_ASSERT((NULL != p_cfg));
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((MOTOR_180_CONTROL_HALL_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    MOTOR_180_CONTROL_HALL_ERROR_RETURN((p_cfg->motor_param.u4_motor_pp != 0U), FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->f4_rpm2rad = (float) (p_instance_ctrl->p_cfg->motor_param.u4_motor_pp) *
                                  MOTOR_180_CONTROL_HALL_TWOPI_DIV_60;

    p_instance_ctrl->f4_speed_calc_base =
        MOTOR_180_CONTROL_HALL_TWOPI * (float) p_instance_ctrl->p_cfg->u4_free_run_timer_freq *
        (float) MOTOR_180_CONTROL_HALL_HZ_TRANS * (float) MOTOR_180_CONTROL_HALL_HZ_TRANS;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_180_CONTROL_HALL)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_speed_cyclic
 * Description   : Cyclic process of speed control (Call at timer interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_control_hall_speed_cyclic (timer_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_180_control_instance_t const * p_instance = (motor_180_control_instance_t const *) p_args->p_context;

    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_hall_instance_ctrl_t *) p_instance->p_ctrl;

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_180_driver_instance_t const * p_driver_instance = p_extended_cfg->p_motor_180_driver_instance;

    motor_180_driver_flag_offset_calc_t u1_temp_flag_offset;

    motor_180_control_callback_args_t temp_args_t;

    if (NULL != p_instance->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_CONTROL_EVENT_CYCLE_FORWARD;
        temp_args_t.p_context = p_instance->p_cfg->p_context;
        (p_instance->p_cfg->p_callback)(&temp_args_t);
    }

    if (MOTOR_180_CONTROL_STATUS_ACTIVE == p_instance_ctrl->active)
    {
        /* RUN mode state management */
        switch (p_instance_ctrl->run_mode)
        {
            /* Init state */
            case MOTOR_180_CONTROL_RUN_MODE_INIT:
            {
                p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl, &u1_temp_flag_offset);

                /* When offset calibration finished and motor stopped, transition directly to 180-degree DRIVE */
                if ((MOTOR_180_DRIVER_FLAG_OFFSET_CALC_ALL_FINISH == u1_temp_flag_offset) &&
                    (MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR == p_instance_ctrl->flag_wait_stop))
                {
                    /* Initialize PI integrator and enter 180-degree SPWM DRIVE mode */
                    p_instance_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_CONST;
                    p_instance_ctrl->run_mode         = MOTOR_180_CONTROL_RUN_MODE_DRIVE;
                }

                break;
            }

            /* Normal drive (PI control) state */
            case MOTOR_180_CONTROL_RUN_MODE_DRIVE:
            {
                /* Set speed reference */
                rm_motor_180_control_hall_speed_ref_set(p_instance_ctrl);

                /* Set voltage reference (f4_v_ref updated here, used by sine_modulation in ADC callback) */
                rm_motor_180_control_hall_voltage_ref_set(p_instance_ctrl);

                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }

        /* Timeout error handling */
        /* Check run mode */
        if (MOTOR_180_CONTROL_RUN_MODE_INIT != p_instance_ctrl->run_mode)
        {
            if (p_instance_ctrl->u4_cnt_timeout < p_instance->p_cfg->u4_timeout_cnt)
            {
                p_instance_ctrl->u4_cnt_timeout++;
            }
        }
        else
        {
            p_instance_ctrl->u4_cnt_timeout = 0;
        }
    }

    if (NULL != p_instance->p_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_180_CONTROL_EVENT_CYCLE_BACKWARD;
        temp_args_t.p_context = p_instance->p_cfg->p_context;
        (p_instance->p_cfg->p_callback)(&temp_args_t);
    }
}                                                                                          /* End of function rm_motor_180_control_hall_speed_cyclic() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_driver_callback
 * Description   : Cyclic process for driver access (Call at A/D conversion finish interrupt)
 * Arguments     : p_args - The pointer to used arguments
 * Return Value  : None
 **********************************************************************************************************************/
void rm_motor_180_control_hall_driver_callback (motor_180_driver_callback_args_t * p_args) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    motor_180_control_instance_t * p_instance = (motor_180_control_instance_t *) p_args->p_context;

    motor_180_control_hall_instance_ctrl_t * p_instance_ctrl =
        (motor_180_control_hall_instance_ctrl_t *) p_instance->p_ctrl;

    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    motor_180_driver_instance_t const * p_driver_instance = p_extended_cfg->p_motor_180_driver_instance;

    motor_180_control_callback_args_t temp_args_t;

    switch (p_args->event)
    {
        case MOTOR_180_DRIVER_EVENT_FORWARD:
        {
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_180_CONTROL_EVENT_ADC_FORWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        case MOTOR_180_DRIVER_EVENT_180_CONTROL:
        {
            p_driver_instance->p_api->currentOffsetCalc(p_driver_instance->p_ctrl);

            /* Wait motor stop */
            rm_motor_180_control_hall_wait_motorstop(p_instance_ctrl);

            rm_motor_180_control_hall_check_timeout_error(p_instance_ctrl, p_instance->p_cfg->u4_timeout_cnt);

            /* Decay f4_speed_rad to zero when Hall timeout is active */
            if (MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_SET == p_instance_ctrl->timeout_error_flag)
            {
                p_instance_ctrl->f4_speed_rad    = 0.0F;
                p_instance_ctrl->f4_pi_ctrl_refi = 0.0F;
            }

            if (MOTOR_180_CONTROL_STATUS_ACTIVE == p_instance_ctrl->active)
            {
                {
                    uint32_t u4_level;
                    uint8_t  u1_signal = 0U;
                    uint8_t  u1_dir;

                    /* Read Hall sensor GPIO pins: Hu=bit2, Hv=bit1, Hw=bit0 */
                    u4_level   = (uint32_t) R_BSP_PinRead(p_extended_cfg->port_hall_sensor_u);
                    u1_signal  = (uint8_t) (u4_level << 2U);
                    u4_level   = (uint32_t) R_BSP_PinRead(p_extended_cfg->port_hall_sensor_v);
                    u1_signal |= (uint8_t) (u4_level << 1U);
                    u4_level   = (uint32_t) R_BSP_PinRead(p_extended_cfg->port_hall_sensor_w);
                    u1_signal |= (uint8_t) (u4_level);

                    /* Apply current direction inversion if configured */
                    if (MOTOR_180_CONTROL_HALL_CURRENT_DIRECTION_REVERSE == p_extended_cfg->current_direction)
                    {
                        u1_signal = (uint8_t) (~u1_signal) & 0x7U;
                    }

                    /* Determine direction index: 0 = CW, 1 = CCW */
                    u1_dir = (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_instance_ctrl->direction) ? 0U : 1U;

                    if (u1_signal != p_instance_ctrl->u1_last_hall_signal)
                    {
                        /* Validate Hall pattern: reject all-LOW (0x00) and all-HIGH (0x07) */
                        if ((0x00U != u1_signal) && (0x07U != u1_signal))
                        {
                            /* Snap electrical angle to sector boundary from Hall table */
                            p_instance_ctrl->f4_angle_u =
                                (float) p_extended_cfg->p_hall_angle_table[u1_dir][u1_signal & 0x7U];

                            /* Calculate speed from inter-edge timer interval */
                            rm_motor_180_control_hall_speed_calc(p_instance_ctrl);

                            /* Advance the Hall interrupt counter used for startup sequencing.
                             * Only incremented on valid edges while motor is active,
                             * preventing premature speed calculation with invalid buffer data. */
                            if (p_instance_ctrl->u4_hall_intr_cnt < (p_extended_cfg->u4_hall_wait_cnt + 1U))
                            {
                                p_instance_ctrl->u4_hall_intr_cnt++;
                            }

                            /* Reset timeout counter on valid Hall edge (DRIVE mode only) */
                            if (MOTOR_180_CONTROL_RUN_MODE_INIT != p_instance_ctrl->run_mode)
                            {
                                p_instance_ctrl->u4_cnt_timeout = 0U;
                            }

                            /* Clear any latched pattern error */
                            p_instance_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR;
                        }
                        else
                        {
                            /* Invalid Hall pattern (all-LOW or all-HIGH): latch error flag */
                            p_instance_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_SET;
                        }

                        /* Update last-seen Hall state regardless of validity so that
                         * a subsequent valid transition is always detected */
                        p_instance_ctrl->u1_last_hall_signal = u1_signal;
                    }
                }

                if (MOTOR_180_CONTROL_RUN_MODE_DRIVE == p_instance_ctrl->run_mode)
                {
                    rm_motor_180_control_hall_angle_update(p_instance_ctrl);
                    rm_motor_180_control_hall_sine_modulation(p_instance_ctrl, p_driver_instance);

                    p_driver_instance->p_api->phasePatternSet(p_driver_instance->p_ctrl,
                                                              MOTOR_180_DRIVER_PHASE_PATTERN_SINE_ALL);
                }
            }

            break;
        }

        case MOTOR_180_DRIVER_EVENT_BACKWARD:
        {
            if (NULL != p_instance->p_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_180_CONTROL_EVENT_ADC_BACKWARD;
                temp_args_t.p_context = p_instance->p_cfg->p_context;
                (p_instance->p_cfg->p_callback)(&temp_args_t);
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_180_control_hall_driver_callback() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_ctrl_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_ctrl_reset (motor_180_control_hall_instance_ctrl_t * p_ctrl)
{
    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    uint8_t u8_loop_cnt;

    p_ctrl->active             = MOTOR_180_CONTROL_STATUS_INACTIVE;
    p_ctrl->run_mode           = MOTOR_180_CONTROL_RUN_MODE_INIT;
    p_ctrl->timeout_error_flag = MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_CLEAR;
    p_ctrl->pattern_error_flag = MOTOR_180_CONTROL_PATTERN_ERROR_FLAG_CLEAR;

    p_ctrl->direction             = MOTOR_180_CONTROL_ROTATION_DIRECTION_CW;
    p_ctrl->f4_v_ref              = 0.0F;
    p_ctrl->f4_pi_ctrl_refi       = 0.0F;
    p_ctrl->f4_pi_ctrl_err        = 0.0F;
    p_ctrl->f4_angle_u            = 0.0F;
    p_ctrl->f4_ref_speed_rad      = 0.0F;
    p_ctrl->f4_ref_speed_rad_ctrl = 0.0F;
    p_ctrl->u4_cnt_speed_pi       = 0U;
    p_ctrl->flag_wait_stop        = MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR;
    p_ctrl->f4_speed_rad          = 0.0F;
    p_ctrl->flag_speed_ref        = MOTOR_180_CONTROL_SPEED_REF_ZERO_CONST;
    p_ctrl->flag_voltage_ref      = MOTOR_180_CONTROL_VOLTAGE_REF_ZERO_CONST;
    p_ctrl->u4_cnt_timeout        = 0U;
    p_ctrl->u4_hall_timer_cnt     = 0U;
    p_ctrl->u4_pre_hall_timer_cnt = 0U;
    p_ctrl->u4_timer_cnt_ave      = 0U;
    for (u8_loop_cnt = 0; u8_loop_cnt < MOTOR_180_CONTROL_HALL_TIMES; u8_loop_cnt++)
    {
        p_ctrl->u4_timer_cnt_buf[u8_loop_cnt] = 0U;
    }

    p_ctrl->u4_timer_cnt_num    = 0U;
    p_ctrl->u1_speed_buf_filled = 0U;
    p_ctrl->u4_cnt_wait_stop    = p_extended_cfg->u4_stop_judge_time;

    p_ctrl->u4_hall_intr_cnt = 0U;

    p_ctrl->u1_last_hall_signal = 0U;
    p_ctrl->f4_pseudo_speed_rad = 0.0F;
    p_ctrl->u4_const_v_cnt      = 0U;
}                                      /* End of function rm_motor_180_control_hall_ctrl_reset() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_speed_calc
 * Description   : Calculate motor speed
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_speed_calc (motor_180_control_hall_instance_ctrl_t * p_ctrl)
{
    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    uint32_t       u4_temp;
    float          f4_temp_speed_rad;
    timer_status_t taud_timer_status;

    /* Get value of timer counter */
    p_extended_cfg->p_speed_calc_timer_instance->p_api->statusGet(p_extended_cfg->p_speed_calc_timer_instance->p_ctrl,
                                                                  &taud_timer_status);
    p_ctrl->u4_hall_timer_cnt = taud_timer_status.counter;

    /* The first Hall edge after reset/open only initializes the previous counter.
     * It is not an inter-edge interval, so do not add it into the moving average buffer. */
    if ((0U == p_ctrl->u1_speed_buf_filled) && (0U == p_ctrl->u4_hall_intr_cnt))
    {
        p_ctrl->u4_pre_hall_timer_cnt = p_ctrl->u4_hall_timer_cnt;

        return;
    }

    if (TIMER_DIRECTION_UP == p_ctrl->timer_direction)
    {
        if (0U != p_ctrl->u4_pre_hall_timer_cnt)
        {
            if (p_ctrl->u4_hall_timer_cnt >= p_ctrl->u4_pre_hall_timer_cnt)
            {
                /* Calculate timer count in 60 degrees */
                u4_temp = (p_ctrl->u4_hall_timer_cnt - p_ctrl->u4_pre_hall_timer_cnt);
            }
            else
            {
                u4_temp = ((p_extended_cfg->p_speed_calc_timer_instance->p_cfg->period_counts - 1U) -
                           p_ctrl->u4_pre_hall_timer_cnt) + p_ctrl->u4_hall_timer_cnt;
            }
        }
        else
        {
            u4_temp = p_ctrl->u4_hall_timer_cnt;
        }
    }
    else
    {
        if (0U != p_ctrl->u4_pre_hall_timer_cnt)
        {
            if (p_ctrl->u4_hall_timer_cnt <= p_ctrl->u4_pre_hall_timer_cnt)
            {
                /* Calculate timer count in 60 degrees */
                u4_temp = (p_ctrl->u4_pre_hall_timer_cnt - p_ctrl->u4_hall_timer_cnt);
            }
            else
            {
                u4_temp = ((p_extended_cfg->p_speed_calc_timer_instance->p_cfg->period_counts - 1U) -
                           p_ctrl->u4_hall_timer_cnt) + p_ctrl->u4_pre_hall_timer_cnt;
            }
        }
        else
        {
            u4_temp = p_ctrl->u4_hall_timer_cnt;
        }
    }

    /* Average 6 times of motor speed timer */
    p_ctrl->u4_timer_cnt_ave -= p_ctrl->u4_timer_cnt_buf[p_ctrl->u4_timer_cnt_num];
    p_ctrl->u4_timer_cnt_buf[p_ctrl->u4_timer_cnt_num] = u4_temp;
    p_ctrl->u4_timer_cnt_ave += u4_temp;

    p_ctrl->u4_timer_cnt_num++;
    if (p_ctrl->u4_timer_cnt_num >= MOTOR_180_CONTROL_HALL_TIMES)
    {
        p_ctrl->u4_timer_cnt_num = 0;
    }

    /* Track how many slots have been filled with real measurements.
     * Speed is only valid once all 6 slots contain real Hall-edge intervals.
     */
    if (p_ctrl->u1_speed_buf_filled < MOTOR_180_CONTROL_HALL_TIMES)
    {
        p_ctrl->u1_speed_buf_filled++;
    }

    /* Calculate motor speed */

    /* Check start calculation: require all 6 buffer slots to be filled with real
     * measurements before computing speed. This prevents the 6 overestimate
     * that occurs when only 1-5 slots are filled */
    if ((p_ctrl->u4_hall_intr_cnt > p_extended_cfg->u4_hall_wait_cnt) &&
        (p_ctrl->u1_speed_buf_filled >= MOTOR_180_CONTROL_HALL_TIMES))
    {
        /* Avoid zero divide */
        if (0U != p_ctrl->u4_timer_cnt_ave)
        {
            f4_temp_speed_rad = p_ctrl->f4_speed_calc_base / (float) p_ctrl->u4_timer_cnt_ave;
        }
        else
        {
            f4_temp_speed_rad = 0.0F;
        }

        p_ctrl->f4_speed_rad = rm_motor_180_control_hall_lpff(f4_temp_speed_rad,
                                                              p_ctrl->f4_speed_rad,
                                                              p_ctrl->p_cfg->f4_speed_lpf_k);
    }

    /* Keep timer counter value */
    p_ctrl->u4_pre_hall_timer_cnt = p_ctrl->u4_hall_timer_cnt;
}                                      /* End of function rm_motor_180_control_hall_speed_calc() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_wait_motorstop
 * Description   : Wait for motor stop
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_wait_motorstop (motor_180_control_hall_instance_ctrl_t * p_ctrl)
{
    /* Wait motor stop */
    if (MOTOR_180_CONTROL_WAIT_STOP_FLAG_SET == p_ctrl->flag_wait_stop)
    {
        /* Guard against uint32_t underflow when u4_stop_judge_time = 0 */
        if (0U == p_ctrl->u4_cnt_wait_stop)
        {
            p_ctrl->flag_wait_stop = MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR;
        }
        else
        {
            p_ctrl->u4_cnt_wait_stop--;

            if (0U == p_ctrl->u4_cnt_wait_stop)
            {
                p_ctrl->flag_wait_stop = MOTOR_180_CONTROL_WAIT_STOP_FLAG_CLEAR;
            }
        }
    }
}                                      /* End of function rm_motor_180_control_hall_wait_motorstop() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_angle_update
 * Description   : Interpolate electrical angle each ADC interrupt between Hall edges
 * Arguments     : p_ctrl - The pointer to the motor 180 control hall instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_angle_update (motor_180_control_hall_instance_ctrl_t * p_ctrl)
{
    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_speed_for_interp;
    float f4_delta;

    /* Pseudo-speed startup injection.
     * while the measured speed is below the startup threshold,
     * ramp a synthetic pseudo-speed toward f4_target_pseudo_speed_rad and
     * use it for angle interpolation.  Once a real Hall edge arrives and
     * f4_speed_rad rises above the threshold, the pseudo-speed is zeroed
     * and the real measured speed takes over seamlessly.
     */
    float f4_abs_speed_rad     = fabsf(p_ctrl->f4_speed_rad);
    float f4_abs_ref_speed_rad = fabsf(p_ctrl->f4_ref_speed_rad);

    if ((f4_abs_speed_rad < p_extended_cfg->f4_startup_speed_threshold_rad) &&
        (f4_abs_ref_speed_rad > 0.0F))
    {
        /* Ramp pseudo-speed toward target only while a non-zero speed is commanded. */
        p_ctrl->f4_pseudo_speed_rad += p_extended_cfg->f4_pseudo_speed_step_rad;
        if (p_ctrl->f4_pseudo_speed_rad > p_extended_cfg->f4_target_pseudo_speed_rad)
        {
            p_ctrl->f4_pseudo_speed_rad = p_extended_cfg->f4_target_pseudo_speed_rad;
        }

        f4_speed_for_interp = p_ctrl->f4_pseudo_speed_rad;
    }
    else
    {
        /* Real speed is available, or zero speed is commanded: clear pseudo-speed and use measured value. */
        p_ctrl->f4_pseudo_speed_rad = 0.0F;
        f4_speed_for_interp         = p_ctrl->f4_speed_rad;
    }

    /* delta [0.5-electrical-deg units] per ADC interrupt:
     *   f4_speed_for_interp / (2pi) = electrical_freq [Hz]
     *   x f4_adc_period_s [s]       = electrical radians per ADC step
     *   x 360 x 2 / (2pi)           = convert to 0.5-deg table units
     * Result: table index units advanced per ADC interrupt */
    f4_delta = (fabsf(f4_speed_for_interp) / MOTOR_180_CONTROL_HALL_TWOPI) *
               ((float) MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE) * p_extended_cfg->f4_adc_period_s;

    if (MOTOR_180_CONTROL_ROTATION_DIRECTION_CW == p_ctrl->direction)
    {
        p_ctrl->f4_angle_u += f4_delta;
    }
    else
    {
        p_ctrl->f4_angle_u -= f4_delta;
    }

    /* Wrap to [0.0, 720.0) */
    if (p_ctrl->f4_angle_u >= (float) MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE)
    {
        p_ctrl->f4_angle_u -= (float) MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE;
    }

    if (p_ctrl->f4_angle_u < 0.0F)
    {
        p_ctrl->f4_angle_u += (float) MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE;
    }
}                                      /* End of function rm_motor_180_control_hall_angle_update() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_sine_modulation
 * Description   : Compute 3-phase sinusoidal voltage references and output via phaseVoltageSet
 * Arguments     : p_ctrl   - The pointer to the motor 180 control hall instance
 *               : p_driver - The pointer to the motor 180 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_sine_modulation (motor_180_control_hall_instance_ctrl_t * p_ctrl,
                                                       motor_180_driver_instance_t const      * p_driver)
{
    uint16_t angle_u;
    uint16_t angle_v;
    uint16_t angle_w;

    float f_ref_u;                     /* PRQA S 1710 # Advisory D-4.5 */
    float f_ref_v;                     /* PRQA S 1710 # Advisory D-4.5 */
    float f_ref_w;                     /* PRQA S 1710 # Advisory D-4.5 */

    angle_u = (uint16_t) p_ctrl->f4_angle_u;

    /* Phase sequence is the same for both directions */
    angle_v = (uint16_t) ((angle_u + MOTOR_180_CONTROL_HALL_PHASE_SHIFT_120) % MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE);
    angle_w = (uint16_t) ((angle_u + MOTOR_180_CONTROL_HALL_PHASE_SHIFT_240) % MOTOR_180_CONTROL_HALL_SINE_TABLE_SIZE);

    /* g_sine_table: [-1024, +1024] integer
     * phaseVoltageSet expects bipolar voltage [V]; Layer 3 adds neutral_duty internally */
    f_ref_u = ((float) g_sine_table[angle_u] * p_ctrl->f4_v_ref) / MOTOR_180_CONTROL_HALL_SINE_AMPLITUDE;
    f_ref_v = ((float) g_sine_table[angle_v] * p_ctrl->f4_v_ref) / MOTOR_180_CONTROL_HALL_SINE_AMPLITUDE;
    f_ref_w = ((float) g_sine_table[angle_w] * p_ctrl->f4_v_ref) / MOTOR_180_CONTROL_HALL_SINE_AMPLITUDE;

    p_driver->p_api->phaseVoltageSet(p_driver->p_ctrl, f_ref_u, f_ref_v, f_ref_w);
}                                      /* End of function rm_motor_180_control_hall_sine_modulation() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_speed_ref_set
 * Description   : Set speed reference
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_speed_ref_set (motor_180_control_hall_instance_ctrl_t * const p_ctrl)
{
    float f4_ref_speed_rad_buff;
    float f4_limit_speed_change;

    f4_ref_speed_rad_buff = p_ctrl->f4_ref_speed_rad_ctrl;

    switch (p_ctrl->flag_speed_ref)
    {
        case MOTOR_180_CONTROL_SPEED_REF_ZERO_CONST:
        {
            if (MOTOR_180_CONTROL_RUN_MODE_DRIVE == p_ctrl->run_mode)
            {
                /* Set PI control parameter for start */
                f4_ref_speed_rad_buff  = 0.0F;
                p_ctrl->flag_speed_ref = MOTOR_180_CONTROL_SPEED_REF_CHANGE;
            }

            break;
        }

        case MOTOR_180_CONTROL_SPEED_REF_CHANGE:
        {
            f4_limit_speed_change = p_ctrl->p_cfg->f4_limit_speed_change;

            if (p_ctrl->f4_ref_speed_rad > f4_ref_speed_rad_buff)
            {
                f4_ref_speed_rad_buff += f4_limit_speed_change;
                f4_ref_speed_rad_buff  = rm_motor_180_control_hall_limitf_h(f4_ref_speed_rad_buff,
                                                                            p_ctrl->f4_ref_speed_rad);
            }
            else if (p_ctrl->f4_ref_speed_rad < f4_ref_speed_rad_buff)
            {
                f4_ref_speed_rad_buff -= f4_limit_speed_change;
                f4_ref_speed_rad_buff  = rm_motor_180_control_hall_limitf_l(f4_ref_speed_rad_buff,
                                                                            p_ctrl->f4_ref_speed_rad);
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    p_ctrl->f4_ref_speed_rad_ctrl = f4_ref_speed_rad_buff;
}                                      /* End of function rm_motor_180_control_hall_speed_ref_set() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_voltage_ref_set
 * Description   : Set voltage reference
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_voltage_ref_set (motor_180_control_hall_instance_ctrl_t * const p_ctrl)
{
    motor_180_control_hall_extended_cfg_t const * p_extended_cfg =
        (motor_180_control_hall_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    float f4_temp;

    switch (p_ctrl->flag_voltage_ref)
    {
        case MOTOR_180_CONTROL_VOLTAGE_REF_CONST:
        {
            /* Apply f4_start_refv and warm-start PI integrator and then immediately hand off to PI_OUTPUT */
            p_ctrl->f4_v_ref = p_extended_cfg->f4_start_refv;
            p_ctrl->u4_const_v_cnt++;

            if (p_ctrl->u4_const_v_cnt >= p_extended_cfg->u4_const_v_hold_cnt)
            {
                p_ctrl->u4_const_v_cnt   = 0U;
                p_ctrl->f4_pi_ctrl_refi  = p_ctrl->f4_v_ref;
                p_ctrl->flag_voltage_ref = MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT;
            }

            break;
        }

        case MOTOR_180_CONTROL_VOLTAGE_REF_PI_OUTPUT:
        {
            /* PI control */
            p_ctrl->u4_cnt_speed_pi++;

            /* Check PI period  */
            if (p_ctrl->p_cfg->u4_speed_pi_decimation < p_ctrl->u4_cnt_speed_pi)
            {
                p_ctrl->u4_cnt_speed_pi = 0;

                p_ctrl->f4_pi_ctrl_err = p_ctrl->f4_ref_speed_rad_ctrl - p_ctrl->f4_speed_rad;
                f4_temp                = rm_motor_180_control_hall_pi_ctrl(p_ctrl);

                /* Limit voltage */
                p_ctrl->f4_v_ref = rm_motor_180_control_hall_limitf(f4_temp,
                                                                    p_ctrl->p_cfg->f4_max_drive_v,
                                                                    p_ctrl->p_cfg->f4_min_drive_v);
            }

            break;
        }

        case MOTOR_180_CONTROL_VOLTAGE_REF_ZERO_CONST:
        {
            /* This state is set by reset and persists during INIT mode */
            p_ctrl->f4_v_ref = 0.0F;

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_180_control_hall_voltage_ref_set() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_pi_ctrl
 * Description   : PI control
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance,
 * Return Value  : PI control output value
 **********************************************************************************************************************/
static float rm_motor_180_control_hall_pi_ctrl (motor_180_control_hall_instance_ctrl_t * p_ctrl)
{
    float f4_err    = 0.0F;
    float f4_kp     = 0.0F;
    float f4_ki     = 0.0F;
    float f4_refp   = 0.0F;
    float f4_refi   = 0.0F;
    float f4_ref    = 0.0F;
    float f4_ilimit = 0.0F;

    f4_err    = p_ctrl->f4_pi_ctrl_err;
    f4_kp     = p_ctrl->p_cfg->f4_pi_ctrl_kp;
    f4_ki     = p_ctrl->p_cfg->f4_pi_ctrl_ki;
    f4_refi   = p_ctrl->f4_pi_ctrl_refi;
    f4_ilimit = p_ctrl->p_cfg->f4_pi_ctrl_ilimit;

    /* Proportional part */
    f4_refp = f4_err * f4_kp;

    /* Integral part */
    f4_refi += f4_err * f4_ki;

    /* Integral part limit */
    f4_refi                 = rm_motor_180_control_hall_limitf_abs(f4_refi, f4_ilimit);
    p_ctrl->f4_pi_ctrl_refi = f4_refi;

    /* PI output */
    f4_ref = f4_refp + f4_refi;

    return f4_ref;
}                                      /* End of function rm_motor_180_control_hall_pi_ctrl() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_check_timeout_error
 * Description   : Check timeout error
 * Arguments     : p_ctrl - The pointer to the motor 180 driver module instance,
 *               : u2_timeout_limit - Hall timeout error detection time,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_180_control_hall_check_timeout_error (motor_180_control_hall_instance_ctrl_t * p_ctrl,
                                                           uint32_t                                 u4_timeout_limit)
{
    if (p_ctrl->u4_cnt_timeout > u4_timeout_limit)
    {
        /* Hall timeout error */
        p_ctrl->timeout_error_flag = MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_SET;
    }
    else
    {
        p_ctrl->timeout_error_flag = MOTOR_180_CONTROL_TIMEOUT_ERROR_FLAG_CLEAR;
    }
}                                      /* End of function rm_motor_180_control_hall_check_timeout_error() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_lpff
 * Description   : LPF process
 * Arguments     : f4_lpf_input      - LPF input value,
 *               : f4_pre_lpf_output - Previous LPF output value,
 *               : f4_lpf_k          - LPF parameter
 * Return Value  : LPF output value
 **********************************************************************************************************************/
static float rm_motor_180_control_hall_lpff (float f4_lpf_input, float f4_pre_lpf_output, float f4_lpf_k)
{
    float f4_temp;

    f4_temp = f4_pre_lpf_output + (f4_lpf_k * (f4_lpf_input - f4_pre_lpf_output));

    return f4_temp;
}                                      /* End of function rm_motor_180_control_hall_lpff() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_limitf
 * Description   : Limit with max limit value and minimum limit value
 * Arguments     : f4_value - Target value,
 *               : f4_max   - Max limit value,
 *               : f4_min   - Minimum limit value
 * Return Value  : limited target value
 **********************************************************************************************************************/
static float rm_motor_180_control_hall_limitf (float f4_value, float f4_max, float f4_min)
{
    float f4_temp;

    f4_temp = f4_value;
    if (f4_value > f4_max)
    {
        f4_temp = f4_max;
    }
    else if (f4_value < f4_min)
    {
        f4_temp = f4_min;
    }
    else
    {
        /* Do nothing */
    }

    return f4_temp;
}                                      /* End of function rm_motor_180_control_hall_limitf() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_limitf_h
 * Description   : Limit with max limit value and minimum limit value
 * Arguments     : f4_value - Target value, f4_max - Max limit value
 * Return Value  : limited target value
 **********************************************************************************************************************/
static float rm_motor_180_control_hall_limitf_h (float f4_value, float f4_max)
{
    float f4_temp;
    f4_temp = f4_value;

    if (f4_value > f4_max)
    {
        f4_temp = f4_max;
    }

    return f4_temp;
}                                      /* End of function rm_motor_180_control_hall_limitf_h() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_limitf_l
 * Description   : Limit with minimum limit value
 * Arguments     : f4_value - Target value, f4_min - Minimum limit value
 * Return Value  : limited target value
 **********************************************************************************************************************/
static float rm_motor_180_control_hall_limitf_l (float f4_value, float f4_min)
{
    float f4_temp;
    f4_temp = f4_value;

    if (f4_value < f4_min)
    {
        f4_temp = f4_min;
    }

    return f4_temp;
}                                      /* End of function rm_motor_180_control_hall_limitf_l() */

/***********************************************************************************************************************
 * Function Name : rm_motor_180_control_hall_limitf_abs
 * Description   : Limit with absolute value
 * Arguments     : f4_value - Target value, f4_limit_value - Limit value
 * Return Value  : limited value
 **********************************************************************************************************************/
static float rm_motor_180_control_hall_limitf_abs (float f4_value, float f4_limit_value)
{
    float f4_temp0;
    float f4_limited_value = f4_value;

    f4_temp0 = fabsf(f4_value);

    if (f4_temp0 > f4_limit_value)
    {
        f4_limited_value = copysignf(f4_limit_value, f4_value);
    }

    return f4_limited_value;
}                                      /* End of function rm_motor_180_control_hall_limitf_abs() */
