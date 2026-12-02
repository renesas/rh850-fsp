/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_PWM_DIAG_H
#define R_PWM_DIAG_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup PWM_DIAG
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_timer_api.h"
#include "r_pwm_diag_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* General enable macro used in PWM-Diag driver */
#define PWM_DIAG_ENABLE                    (1U) /* PRQA S 1534 # Advisory R-2.5 */

/* General disable macro used in PWM-Diag driver */
#define PWM_DIAG_DISABLE                   (0U) /* PRQA S 1534 # Advisory R-2.5 */

/* Total number of prescalers for PWMCLKm */
#define PWM_DIAG_PWBA_NUM_OF_PRESCALER     (4U)

/* Total number of periods configurable in PWM-Diag */
#define PWM_DIAG_SLPWGC_NUM_OF_PERIOD      (4U)

/* Total number of interrupt factor groups in PWM-Diag */
#define PWM_DIAG_PWGC_NUM_OF_INTF          (3U)

/* Total number of interrupt factor units in PWM-Diag */
#define PWM_DIAG_PWGC_NUM_OF_INTF_UNIT     (4U)

/* Value of maximum duty cycle in PWM-Diag driver */
#define PWM_DIAG_DUTY_CYCLE_MAX            (0x8000U)

/* Value of maximum A/D trigger delay in PWM-Diag driver */
#define PWM_DIAG_AD_TRIGGER_DELAY_MAX      (PWM_DIAG_DUTY_CYCLE_MAX) /* PRQA S 1534 # Advisory R-2.5 */

/* Sentinel value for channel in timer_callback_args_t when the event is not associated with any specific channel */
#define PWM_DIAG_CHANNEL_NOT_APPLICABLE    (0xFFFFFFFFU)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** PWGC channel period select options */
typedef enum e_pwm_diag_pwgc_period                       /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWGC_PERIOD_0 = 0x0U,                        ///< PWGCPRD0 is selected as channel period.
    PWM_DIAG_PWGC_PERIOD_1 = 0x1U,                        ///< PWGCPRD1 is selected as channel period.
    PWM_DIAG_PWGC_PERIOD_2 = 0x2U,                        ///< PWGCPRD2 is selected as channel period.
    PWM_DIAG_PWGC_PERIOD_3 = 0x3U,                        ///< PWGCPRD3 is selected as channel period.
} pwm_diag_pwgc_period_t;                                 /* PRQA S 1535 # Advisory R-2.3 */

/** PWGC channel count clock options */
typedef enum e_pwm_diag_pwgc_count_clk                    /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWGC_COUNT_CLK_PWMCLK0 = 0x0U,               ///< Select PWMCLK0 as channel count clock.
    PWM_DIAG_PWGC_COUNT_CLK_PWMCLK1 = 0x1U,               ///< Select PWMCLK1 as channel count clock.
    PWM_DIAG_PWGC_COUNT_CLK_PWMCLK2 = 0x2U,               ///< Select PWMCLK2 as channel count clock.
    PWM_DIAG_PWGC_COUNT_CLK_PWMCLK3 = 0x3U,               ///< Select PWMCLK3 as channel count clock.
} pwm_diag_pwgc_count_clk_t;                              /* PRQA S 1535 # Advisory R-2.3 */

/** PWGCnTCR buffer register update timing */
typedef enum e_pwm_diag_pwgc_tcbr_update                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWGC_TCBR_UPDATE_DISABLED            = 0x0U, ///< TCBR update is disabled.
    PWM_DIAG_PWGC_TCBR_UPDATE_OUTPUT_RISING_EDGE  = 0x1U, ///< TCBR is updated at rising edge of channel output.
    PWM_DIAG_PWGC_TCBR_UPDATE_OUTPUT_FALLING_EDGE = 0x2U, ///< TCBR is updated at falling edge of channel output.
    PWM_DIAG_PWGC_TCBR_UPDATE_IMMEDIATELY         = 0x3U, ///< TCBR is updated immediately.
} pwm_diag_pwgc_tcbr_update_t;

/**
 * PWGC interrupt factor output conditions.
 * Bitmask: bit0 = PWGCnTRIE (rising edge, CNT==CSBR),
 *          bit1 = PWGCnTFIE (falling edge, CNT==CRBR).
 */
typedef enum e_pwm_diag_pwgc_intf_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWGC_INTF_CFG_DISABLED            = 0x0U,    ///< TFIE=0, TRIE=0: disabled.
    PWM_DIAG_PWGC_INTF_CFG_OUTPUT_RISING_EDGE  = 0x1U,    ///< TFIE=0, TRIE=1: interrupt at rising edge.
    PWM_DIAG_PWGC_INTF_CFG_OUTPUT_FALLING_EDGE = 0x2U,    ///< TFIE=1, TRIE=0: interrupt at falling edge.
    PWM_DIAG_PWGC_INTF_CFG_OUTPUT_BOTH_EDGE    = 0x3U,    ///< TFIE=1, TRIE=1: interrupt at both edge.
} pwm_diag_pwgc_intf_cfg_t;

/** PWSD upper/lower limit table select options */
typedef enum e_pwm_diag_pwsd_limit_table                  /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWSD_LIMIT_TABLE_DISABLED = 0x0U,            ///< Upper/Lower limit function is disabled.
    PWM_DIAG_PWSD_LIMIT_TABLE_0        = 0x1U,            ///< Select upper/lower limit table 0.
    PWM_DIAG_PWSD_LIMIT_TABLE_1        = 0x2U,            ///< Select upper/lower limit table 1.
    PWM_DIAG_PWSD_LIMIT_TABLE_2        = 0x3U,            ///< Select upper/lower limit table 2.
    PWM_DIAG_PWSD_LIMIT_TABLE_3        = 0x4U,            ///< Select upper/lower limit table 3.
    PWM_DIAG_PWSD_LIMIT_TABLE_4        = 0x5U,            ///< Select upper/lower limit table 4.
    PWM_DIAG_PWSD_LIMIT_TABLE_5        = 0x6U,            ///< Select upper/lower limit table 5.
    PWM_DIAG_PWSD_LIMIT_TABLE_6        = 0x7U,            ///< Select upper/lower limit table 6.
    PWM_DIAG_PWSD_LIMIT_TABLE_7        = 0x8U,            ///< Select upper/lower limit table 7.
} pwm_diag_pwsd_limit_table_t;                            /* PRQA S 1535 # Advisory R-2.3 */

/** PWSD wait time table select options */
typedef enum e_pwm_diag_pwsd_wait_time_table              /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_DISABLED = 0x0U,        ///< Wait time is not added.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_0        = 0x1U,        ///< Select wait time table 0.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_1        = 0x2U,        ///< Select wait time table 1.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_2        = 0x3U,        ///< Select wait time table 2.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_3        = 0x4U,        ///< Select wait time table 3.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_4        = 0x5U,        ///< Select wait time table 4.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_5        = 0x6U,        ///< Select wait time table 5.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_6        = 0x7U,        ///< Select wait time table 6.
    PWM_DIAG_PWSD_WAIT_TIME_TABLE_7        = 0x8U,        ///< Select wait time table 7.
} pwm_diag_pwsd_wait_time_table_t;                        /* PRQA S 1535 # Advisory R-2.3 */

/** Forced output level options for R_PWM_DIAG_ForceOutputSet */
typedef enum e_pwm_diag_output_level                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_OUTPUT_LEVEL_LOW  = 0U,                      ///< Force PWGC_TOUTn output to low level.
    PWM_DIAG_OUTPUT_LEVEL_HIGH = 1U,                      ///< Force PWGC_TOUTn output to high level.
} pwm_diag_output_level_t;

/** PWM polarity options */
typedef enum e_pwm_diag_pwm_polarity                      /* PRQA S 1536 # Advisory R-2.4 */
{
    PWM_DIAG_PWM_POLARITY_HIGH = 0U,                      ///< PWM output active high.
    PWM_DIAG_PWM_POLARITY_LOW  = 1U,                      ///< PWM output active low.
} pwm_diag_pwm_polarity_t;

/** PWSD ADC conversion informations */
/* PRQA S 0750 ++ # Advisory R-19.2 */
typedef union u_pwm_diag_pwsd_adc_cfg  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t pvcr;                     ///< PWSDnPVCRx register configuration value.

    /** PWSD ADC conversion informations */
    struct
    {
        uint32_t gctrl     : 6;        ///< Analog input pin.
        uint32_t slad      : 2;        ///< ADCK/J unit select.
        uint32_t vcullmtbs : 4;        ///< Upper/Lower limit table select.
        uint32_t mpxv      : 3;        ///< MPX value when MPX is used.
        uint32_t mpxe      : 1;        ///< Enable or disable MPX function.
        uint32_t wtts      : 4;        ///< Wait time table select.
    } pvcr_b;
} pwm_diag_pwsd_adc_cfg_t;

/* PRQA S 0750 -- */

/** PWGC control setting */
/* PRQA S 0750 ++ # Advisory R-19.2 */
typedef union u_pwm_diag_pwgc_control  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t ctrl;                     ///< PWGCnCTL register configuration value.

    /** PWGC control setting */
    struct
    {
        /* PRQA S 0635 ++ # DP_MSR_R-6.1_UC1 & DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        uint16_t cks      : 2;         ///< Channel count clock select.
        uint16_t          : 2;         ///< Reserved, should be 0.
        uint16_t tcut     : 2;         ///< TCBR update timing.
        uint16_t          : 8;         ///< Reserved, should be 0 (bit [6], bit [9-13]). Bits [7] (OCL) and [8] (FOS) are functional but managed internally by the driver.
        uint16_t intf_cfg : 2;         ///< Select condition to output interrupt factor.

        /* PRQA S 0635 -- */
    } ctrl_b;
} pwm_diag_pwgc_control_t;

/* PRQA S 0750 -- */

/** PWM-Diag extend configuration structure */
typedef struct st_pwm_diag_extended_cfg                       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t pwsa_prescalers[PWM_DIAG_PWBA_NUM_OF_PRESCALER]; ///< PWMCLKm prescalers configurations.
    uint16_t slpw_periods[PWM_DIAG_SLPWGC_NUM_OF_PERIOD];     ///< PWGC period settings.
    uint8_t  ch_period_select;                                ///< Period selections for channel.

    IRQn_Type qwsd_queue_full_irq;                            ///< QWSD queue full IRQ number.
    uint8_t   qwsd_queue_full_ipl;                            ///< QWSD queue full interrupt priority.

    IRQn_Type pwgc_int_irq[PWM_DIAG_PWGC_NUM_OF_INTF_UNIT];   ///< Array of PWGC interrupt factors IRQ.
    uint8_t   pwgc_int_ipl[PWM_DIAG_PWGC_NUM_OF_INTF_UNIT];   ///< Array of PWGC interrupt factors interrupt.

    pwm_diag_pwsd_adc_cfg_t pwsd_adc_cfg;                     ///< ADC conversion information.
    uint16_t                default_duty_cycle;               ///< Default PWM duty cycle.
    uint16_t                default_ad_trigger_delay;         ///< Default A/D trigger delay.
    uint16_t                default_offset;                   ///< Default PWM offset.
    pwm_diag_pwgc_control_t pwgc_control;                     ///< PWGCnCTL settings.
    uint8_t                 pwm_polarity;                     ///< Setting the PWM output polarity.
} pwm_diag_extended_cfg_t;

/** PWM-Diag instance control block. */
typedef struct st_pwm_diag_instance_ctrl                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                                 ///< Store open status of channel.
    timer_cfg_t const * p_cfg;                                ///< Pointer to the configuration structure.
    R_PWGC0_Type      * p_pwgc_reg;                           ///< PWGC register base address for this channel.

    /* Store runtime data of channel */
    uint16_t duty_cycle;                                      ///< Runtime PWM duty cycle.
    uint16_t ad_trigger_delay;                                ///< Runtime A/D trigger delay.
    uint16_t offset;                                          ///< Runtime PWM offset.

    /** Per-channel callback (initialized from p_cfg at Open, updated via R_PWM_DIAG_CallbackSet). */
    void (* p_callback)(timer_callback_args_t * p_args);      ///< User callback function for this channel.
    void * p_context;                                         ///< User context for this channel's callback.
    timer_callback_args_t * p_callback_memory;                ///< Optional user-allocated callback args memory.
} pwm_diag_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this instance. */
extern const timer_api_t g_timer_on_pwm_diag;

/** @endcond */

fsp_err_t R_PWM_DIAG_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_PWM_DIAG_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period);
fsp_err_t R_PWM_DIAG_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_PWM_DIAG_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                     uint32_t const              compare_match_value,
                                     timer_compare_match_t const match_channel);

fsp_err_t R_PWM_DIAG_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_PWM_DIAG_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_PWM_DIAG_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                 void (                      * p_callback)(timer_callback_args_t * p_args),
                                 void * const                  p_context,
                                 timer_callback_args_t * const p_callback_memory);
fsp_err_t R_PWM_DIAG_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_OffsetSet(timer_ctrl_t * const p_ctrl, const uint16_t offset);
fsp_err_t R_PWM_DIAG_OutputIdleSet(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_ForceOutputSet(timer_ctrl_t * const p_ctrl, pwm_diag_output_level_t level);
fsp_err_t R_PWM_DIAG_TriggerDelaySet(timer_ctrl_t * const p_ctrl, const uint16_t delay);
fsp_err_t R_PWM_DIAG_ADTriggerEnable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_ADTriggerDisable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_PWM_DIAG_ADConvResultRead(timer_ctrl_t * const p_ctrl, uint16_t * const p_result);

/*******************************************************************************************************************//**
 * @} (end addtogroup PWM_DIAG)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
