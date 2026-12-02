/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_TOM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_GTM_TOM_H
#define R_GTM_TOM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_tom_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_TOM_ISR_MAX_ENTRIES    (80U)                                                    // 16 channels per instance, up to 5 instances.

/** Check if the operation mode is valid */
#define GTM_TOM_IS_VALID_OPERATION_MODE(mode)    ((mode) <= ONE_SHOT_COUNTING_UP_DOWN_MODE) /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Specifies the duty cycle values. */
typedef enum e_gtm_tom_duty_cycle_count                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TOM_DUTY_CYCLE_COUNT_MAX = 0xFFFFU,                            ///< Maximum duty cycle count.
    GTM_TOM_DUTY_CYCLE_COUNT_MIN = 0x0U,                               ///< Minimum duty cycle count.
} gtm_tom_duty_cycle_count_t;                                          /* PRQA S 1535 # Advisory R-2.3 */

/** Specifies the period cycle values. */
typedef enum e_gtm_tom_period_cycle_count                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TOM_CM0_MIN_VALID = 2U,                                        ///< Minimum Value.
    GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_MODE      = 65535U,  ///< Maximum value for up mode.
    GTM_TOM_PERIOD_COUNT_MAX_FUNCTION_COUNTING_UP_DOWN_MODE = 131068U, ///< Maximum value for up down mode.
} gtm_tom_period_cycle_count_t;                                        /* PRQA S 1535 # Advisory R-2.3 */

/** Optional TOM mode setting */
typedef enum e_tom_timer_mode                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    CONTINUOUS_COUNTING_UP_MODE      = 0,
    CONTINUOUS_COUNTING_UP_DOWN_MODE = 1,
    ONE_SHOT_COUNTING_UP_MODE        = 2,
    ONE_SHOT_COUNTING_UP_DOWN_MODE   = 3,
} tom_mode_t;

/** \brief TOM Up-Down Counter Mode (UDMODE) */
typedef enum e_tom_udmode                             /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_UDMODE_UPDOWN_UPDATE_AT_ZERO = 1U,            /**< Update at zero */

    TOM_UDMODE_UPDOWN_UPDATE_AT_CM0_OR_TRIG = 2U,     /**< Update at CM0 or trigger */

    TOM_UDMODE_UPDOWN_UPDATE_AT_ZERO_CM0_OR_TRIG = 3U /**< Update at zero and CM0 or trigger */
} tom_udmode_t;

/** TOM CCU0 reset source configuration */
typedef enum e_tom_ccu0_reset_src                     /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_CCU0_RESET_ON_COMPARE_MATCH = 0U,             /**< Reset CN0 on CM0 compare match */
    TOM_CCU0_RESET_ON_TRIGGER       = 1U,             /**< Reset CN0 on trigger input */
} tom_ccu0_reset_src_t;

/** TOM channel clock source selection */
typedef enum e_tom_clk_src                            /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_CLK_SRC_FXCLK_0      = 0x0U,                  /**< CCM[i]_FXCLK_RES[0] */
    TOM_CLK_SRC_FXCLK_1      = 0x1U,                  /**< CCM[i]_FXCLK_RES[1] */
    TOM_CLK_SRC_FXCLK_2      = 0x2U,                  /**< CCM[i]_FXCLK_RES[2] */
    TOM_CLK_SRC_FXCLK_3      = 0x3U,                  /**< CCM[i]_FXCLK_RES[3] */
    TOM_CLK_SRC_FXCLK_4      = 0x4U,                  /**< CCM[i]_FXCLK_RES[4] */
    TOM_CLK_SRC_DISABLED     = 0xCU,                  /**< Functional operation stopped */
    TOM_CLK_SRC_TRIGOUT_PREV = 0xDU,                  /**< TOM_CH_TRIGOUT[x-1] */
    TOM_CLK_SRC_EXT_TRIGIN   = 0xEU,                  /**< TOM_EXT_TRIGIN[x] */

    /* 0xF : Prohibited */
} tom_clk_src_t;

/** TOM output signal level for pulse width */
typedef enum e_tom_signal_level                                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_SIGNAL_LEVEL_LOW  = 0U,                                                              /**< Low signal level */
    TOM_SIGNAL_LEVEL_HIGH = 1U,                                                              /**< High signal level */
} tom_signal_level_t;

/** \brief TOM interrupt mode. */
typedef enum e_tom_irq_mode                                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_IRQ_MODE_LEVEL        = 0U,                                                          ///< Level interrupt mode.
    TOM_IRQ_MODE_PULSE        = 1U,                                                          ///< Pulse interrupt mode.
    TOM_IRQ_MODE_PULSE_NOTIFY = 2U,                                                          ///< Pulse notify interrupt mode.
    TOM_IRQ_MODE_SINGLE_PULSE = 3U                                                           ///< Single pulse interrupt mode.
} tom_irq_mode_t;

/** \brief TOM trigger source selection for EXT_TRIG bit */
typedef enum e_tom_ext_trig                                                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_TRIG_SRC_INTERNAL = 0U,                                                              /**<
                                                                                              * Select TOM_CH_TRIGIN[x:x] as trigger.
                                                                                              * Used to reset CN0 or start single pulse
                                                                                              * when RST_CCU0 = 1.
                                                                                              */
    TOM_TRIG_SRC_EXTERNAL = 1U                                                               /**<
                                                                                              * Select TOM_EXT_TRIGIN[x:x] as trigger.
                                                                                              * Used to reset CN0 or start single pulse
                                                                                              * when RST_CCU0 = 1.
                                                                                              */
} tom_ext_trig_t;

/** \brief TOM trigger output selection */
typedef enum e_tom_trigout_sel                                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_TRIGOUT_FROM_TRIGIN = 0U,                                                            /**<
                                                                                              * TOM_CH_TRIGOUT[x:x] follows
                                                                                              * TOM_CH_TRIGIN[x:x] or TOM_EXT_TRIGIN[x:x].
                                                                                              */
    TOM_TRIGOUT_FROM_CCU0   = 1U                                                             /**<
                                                                                              * TOM_CH_TRIGOUT[x:x] is TRIG_CCU0.
                                                                                              */
} tom_trigout_sel_t;

/** \brief TOM external trigger output selection */
typedef enum e_tom_exttrigout_sel                                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_EXTTRIGOUT_INTERNAL = 0U,                                                            /**<
                                                                                              * TOM_CH_TRIGIN[x:x] is selected as
                                                                                              * TOM_CH_TRIGOUT[x:x] when TRIGOUT = 0.
                                                                                              */
    TOM_EXTTRIGOUT_EXTERNAL = 1U                                                             /**<
                                                                                              * TOM_EXT_TRIGIN[x:x] (after synchronization)
                                                                                              * is selected as TOM_CH_TRIGOUT[x:x]
                                                                                              * when TRIGOUT = 0.
                                                                                              */
} tom_exttrigout_sel_t;

/** \brief TOM SPE output mode enable */
typedef enum e_tom_spem_mode                                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_SPE_MODE_DISABLED = 0U,                                                              /**<
                                                                                              * SPE output mode disabled.
                                                                                              * TOM_OUT[x:x] is defined by
                                                                                              * TOM[i]_CH[x]_SOUR register.
                                                                                              */
    TOM_SPE_MODE_ENABLED  = 1U                                                               /**<
                                                                                              * SPE output mode enabled.
                                                                                              * TOM_OUT[x:x] is defined by
                                                                                              * TOM[i]_SPE_OUT[x:x].
                                                                                              */
} tom_spem_mode_t;

typedef enum e_tom_freeze_mode                                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_FREEZE_MODE_DISABLED = 0U,                                                           /**< Freeze mode disabled */
    TOM_FREEZE_MODE_ENABLED  = 1U                                                            /**< Freeze mode enabled */
} tom_freeze_mode_t;

typedef enum e_tom_bldc_support_mode                                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_BLDC_SUPPORT_DISABLED = 0U,                                                          /**< BLDC Support mode disabled */
    TOM_BLDC_SUPPORT_ENABLED  = 1U                                                           /**< BLDC Support mode enabled */
} tom_bldc_support_mode_t;

typedef enum e_tom_bldc_support_commutation_delay_mode                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_BLDC_SUPPORT_COMMUTATION_DELAY_DISABLED = 0U,                                        /**< BLDC Support commutation delay disabled */
    TOM_BLDC_SUPPORT_COMMUTATION_DELAY_ENABLED  = 1U                                         /**< BLDC Support commutation delay enabled */
} tom_bldc_support_commutation_delay_mode_t;

typedef enum e_tom_gated_counter_mode                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_GATED_COUNTER_MODE_DISABLED = 0U,                                                    /**< Gated counter mode disabled */
    TOM_GATED_COUNTER_MODE_ENABLED  = 1U                                                     /**< Gated counter mode enabled */
} tom_gated_counter_mode_t;

/** \brief TOM SPE trigger selection for CN0 reset */
typedef enum e_tom_spe_trig_sel                                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_SPE_TRIG_BY_CFG  = 0U,                                                               /**<
                                                                                              * CN0 reset is defined by configuration of
                                                                                              * TOM[i]_CH[x]_CTRL.RST_CCU0.
                                                                                              *
                                                                                              * NOTE:
                                                                                              * - When SPEM = 0 (and x = 2,6,7,8,9):
                                                                                              *   This disables reset via TOM_SPE_NIPD.
                                                                                              * - When SPEM = 1 (and x = 2,6,7,8,9):
                                                                                              *   This enables reset via TOM_SPE_NIPD.
                                                                                              */
    TOM_SPE_TRIG_BY_NIPD = 1U                                                                /**<
                                                                                              * CN0 reset is triggered by signal
                                                                                              * TOM[i]_SPE_NIPD and depends on RST_CCU0.
                                                                                              *
                                                                                              * NOTE:
                                                                                              * - When SPEM = 0 (and x = 2,6,7,8,9):
                                                                                              *   This enables reset via TOM_SPE_NIPD.
                                                                                              * - When SPEM = 1 (and x = 2,6,7,8,9):
                                                                                              *   This disables reset via TOM_SPE_NIPD.
                                                                                              */
} tom_spe_trig_sel_t;

/** \brief TOM TGC update enable control */
typedef enum e_tom_upen_ctrl                                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_UPEN_CTRL_NO_CHANGE = 0x0U,                                                          /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change UPEN_CTRL[c] bits.
                                                                                              */
    TOM_UPEN_CTRL_DISABLE   = 0x1U,                                                          /**<
                                                                                              * 0b01:
                                                                                              * Disable update from SR to active registers.
                                                                                              */
    TOM_UPEN_CTRL_ENABLE    = 0x2U                                                           /**<
                                                                                              * 0b10:
                                                                                              * Enable update from SR to active registers.
                                                                                              */
} tom_upen_ctrl_t;

/** \brief TOM TGC channel enable/disable control (update-triggered) */
typedef enum e_tom_endis_ctrl                                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_ENDIS_CTRL_NO_CHANGE = 0x0U,                                                         /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change ENDIS_STAT[c]
                                                                                              * on update trigger.
                                                                                              */
    TOM_ENDIS_CTRL_DISABLE   = 0x1U,                                                         /**<
                                                                                              * 0b01:
                                                                                              * Disable channel on update trigger.
                                                                                              */
    TOM_ENDIS_CTRL_ENABLE    = 0x2U                                                          /**<
                                                                                              * 0b10:
                                                                                              * Enable channel on update trigger.
                                                                                              */
} tom_endis_ctrl_t;

/** \brief TOM TGC channel enable/disable direct control */
typedef enum e_tom_endis_stat_ctrl                                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_ENDIS_STAT_NO_CHANGE = 0x0U,                                                         /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change channel state.
                                                                                              */
    TOM_ENDIS_STAT_DISABLE   = 0x1U,                                                         /**<
                                                                                              * 0b01:
                                                                                              * Disable channel immediately.
                                                                                              */
    TOM_ENDIS_STAT_ENABLE    = 0x2U                                                          /**<
                                                                                              * 0b10:
                                                                                              * Enable channel immediately.
                                                                                              */
} tom_endis_stat_ctrl_t;

/** \brief TOM TGC time-base trigger request */
typedef enum e_tom_tb_trig                                                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_TB_TRIG_NONE = 0U,                                                                   /**<
                                                                                              * No trigger request.
                                                                                              */
    TOM_TB_TRIG_SET  = 1U                                                                    /**<
                                                                                              * Set time-base trigger request.
                                                                                              * Bit is cleared automatically after
                                                                                              * ACT_TB is reached and update is triggered.
                                                                                              */
} tom_tb_trig_t;

/** \brief TOM time base unit selection */
typedef enum e_tom_tbu_sel                                                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_TBU_SEL_TS0     = 0x0U,                                                              /**< CCM[i]_TBU_TS0 selected */
    TOM_TBU_SEL_TS1     = 0x1U,                                                              /**< CCM[i]_TBU_TS1 selected */
    TOM_TBU_SEL_TS2     = 0x2U,                                                              /**< CCM[i]_TBU_TS2 selected */
    TOM_TBU_SEL_TS0_ALT = 0x3U                                                               /**< Same as TS0 (alias) */
} tom_tbu_sel_t;

/** \brief TOM TGC channel output enable control (update-triggered) */
typedef enum e_tom_outen_ctrl                                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_OUTEN_CTRL_NO_CHANGE = 0x0U,                                                         /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change OUTEN_STAT[c]
                                                                                              * on update trigger.
                                                                                              */
    TOM_OUTEN_CTRL_DISABLE   = 0x1U,                                                         /**<
                                                                                              * 0b01:
                                                                                              * Disable channel output on update trigger.
                                                                                              */
    TOM_OUTEN_CTRL_ENABLE    = 0x2U                                                          /**<
                                                                                              * 0b10:
                                                                                              * Enable channel output on update trigger.
                                                                                              */
} tom_outen_ctrl_t;

/** \brief TOM TGC channel output enable/disable direct control */
typedef enum e_tom_outen_stat_ctrl                                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_OUTEN_STAT_NO_CHANGE = 0x0U,                                                         /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change output state.
                                                                                              */
    TOM_OUTEN_STAT_DISABLE   = 0x1U,                                                         /**<
                                                                                              * 0b01:
                                                                                              * Disable channel output immediately.
                                                                                              */
    TOM_OUTEN_STAT_ENABLE    = 0x2U                                                          /**<
                                                                                              * 0b10:
                                                                                              * Enable channel output immediately.
                                                                                              */
} tom_outen_stat_ctrl_t;

/** \brief TOM TGC force update control */
typedef enum e_tom_fupd_ctrl                                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_FUPD_CTRL_NO_CHANGE = 0x0U,                                                          /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change force update setting.
                                                                                              */
    TOM_FUPD_CTRL_DISABLE   = 0x1U,                                                          /**<
                                                                                              * 0b01:
                                                                                              * Disable force update.
                                                                                              */
    TOM_FUPD_CTRL_ENABLE    = 0x2U                                                           /**<
                                                                                              * 0b10:
                                                                                              * Enable force update.
                                                                                              */
} tom_fupd_ctrl_t;

/** \brief TOM TGC reset CN0 on force update control */
typedef enum e_tom_rstcn0_ctrl                                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_RSTCN0_NO_CHANGE = 0x0U,                                                             /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change CN0 reset behavior.
                                                                                              */
    TOM_RSTCN0_NO_RESET  = 0x1U,                                                             /**<
                                                                                              * 0b01:
                                                                                              * Do not reset CN0 on forced update.
                                                                                              */
    TOM_RSTCN0_RESET     = 0x2U                                                              /**<
                                                                                              * 0b10:
                                                                                              * Reset CN0 on forced update.
                                                                                              */
} tom_rstcn0_ctrl_t;

/** \brief TOM TGC internal trigger selection */
typedef enum e_tom_int_trig_ctrl                                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_INT_TRIG_NO_CHANGE = 0x0U,                                                           /**<
                                                                                              * 0b00 / 0b11:
                                                                                              * Do not change internal trigger selection.
                                                                                              */
    TOM_INT_TRIG_DISABLE   = 0x1U,                                                           /**<
                                                                                              * 0b01:
                                                                                              * Do not use internal trigger from
                                                                                              * TOM_CH_TRIGOUT[x:x].
                                                                                              */
    TOM_INT_TRIG_ENABLE    = 0x2U                                                            /**<
                                                                                              * 0b10:
                                                                                              * Use internal trigger from
                                                                                              * TOM_CH_TRIGOUT[x:x].
                                                                                              */
} tom_int_trig_ctrl_t;

typedef enum e_gtm_tom_sr0_trig                                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_SR0_TRIG_DISABLED = 0,                                                               ///< SR0 used as shadow register for CM0
    TOM_SR0_TRIG_ENABLED  = 1                                                                ///< SR0 compared with CN0 to generate trigger pulse
} gtm_tom_sr0_trig_t;

typedef enum e_gtm_tom_trig_pulse                                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    TOM_TRIG_PULSE_LEVEL  = 0,                                                               ///< Output stays high while CN0 == SR0
    TOM_TRIG_PULSE_SINGLE = 1                                                                ///< Output is a one clock cycle pulse when CN0 == SR0
} gtm_tom_trig_pulse_t;

/** \brief TOM interrupt type. */
typedef enum e_gtm_tom_intr_type                                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TOM_INTR_TYPE_CCU0TC_IRQ_EN = 0U,                                                    ///< TOM_CCU0TC[x]_IRQ interrupt enable.
    GTM_TOM_INTR_TYPE_CCU1TC_IRQ_EN = 1U,                                                    ///< TOM_CCU1TC[x]_IRQ interrupt enable.
} gtm_tom_intr_type_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_tom_instance_ctrl                                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                           open;                                                 ///< Whether or not channel is open.
    const timer_cfg_t                * p_cfg;                                                ///< Pointer to initial configurations.
    volatile R_GTM0_TOM_Type         * p_reg;                                                ///< Base register for this channel.
    volatile R_GTM0_TOM_CLS_TGC_Type * p_tom_tgc;                                            ///< Cached pointer to TOM Unit register block for the configured unit.
    volatile R_GTM0_TOM_CLS_CH_Type  * p_tom_channel;                                        ///< Cached pointer to mapped TOM channel register block for the configured channel.
    void (* p_callback)(timer_callback_args_t * p_arg);                                      ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                                               ///< Pointer to pre-allocated callback argument.
    void const            * p_context;                                                       ///< Pointer to context to be passed into callback function.
} gtm_tom_instance_ctrl_t;

/** Optional TOM extension configuration structure */
typedef struct st_gtm_tom_extended_cfg                                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t unit;                                                                            ///< TOM unit index.

    tom_signal_level_t tom_signal_level;                                                     ///< Signal level for pulse width.
    tom_signal_level_t tom_signal_level_shadow;                                              ///< Signal level for pulse width.

    tom_clk_src_t tom_clk_src;                                                               ///< Clock source for TOM channel.
    tom_clk_src_t tom_clk_src_shadow;                                                        ///< Clock source shadow for TOM channel.

    tom_upen_ctrl_t tom_upen_ctrl;                                                           ///< Enable update of register

    tom_endis_ctrl_t      tom_endis_ctrl;                                                    ///< Enable/disable control register.
    tom_endis_stat_ctrl_t tom_endis_stat_ctrl;                                               ///< Enable/disable status register
    uint32_t              tom_action_time_base;                                              ///< Action time base.
    tom_tb_trig_t         tom_tb_trig;                                                       ///< TOM TGC time-base trigger request
    tom_tbu_sel_t         tom_tbu_sel;                                                       ///< Selection of time base used for comparison
    tom_outen_ctrl_t      tom_outen_ctrl;                                                    ///< TOM TGC channel output enable control
    tom_outen_stat_ctrl_t tom_outen_stat_ctrl;                                               ///< TOM TGC channel output enable/disable direct control

    tom_fupd_ctrl_t   tom_fupd_ctrl;                                                         ///< Force update ctrl
    tom_rstcn0_ctrl_t tom_rstcn0_ctrl;                                                       ///< Reset CN0 on force update control

    tom_int_trig_ctrl_t tom_int_trig_ctrl;                                                   ///< Select input signal TOM_CH_TRIGOUT[x:x] as a trigger source for TGC[g] (x=c + g*8)
    uint8_t             tom_int_channel_trig;                                                ///< Select channel to trigger TGC when using internal trigger

    tom_mode_t   mode;                                                                       ///< TOM mode selection
    tom_udmode_t udmode;                                                                     ///< Up/down counter mode.

    tom_ccu0_reset_src_t ccu0_reset_src;                                                     ///< OSM != true
    tom_ext_trig_t       tom_ext_trig;                                                       ///< Select TOM_EXT_TRIGIN or TOM_CH_TRIGIN as trigger signal to reset CN0 if ccu0_reset_src == 1

    tom_exttrigout_sel_t tom_exttrigout_sel;                                                 ///< Signal TOM_CH_TRIGIN or TOM_EXT_TRIGIN is selected as output on TOM_CH_TRIGOUT if tom_trigout_sel == 0
    tom_trigout_sel_t    tom_trigout_sel;                                                    ///< Trigger output selection TOM_CH_TRIGIN/TOM_EXT_TRIGIN or TRIG_CCU0

    tom_spem_mode_t tom_spem_mode;                                                           ///< SPE output mode enable for channel.

    tom_spe_trig_sel_t tom_spe_trig_sel;                                                     ///< SPE trigger to reset

    uint32_t tom_sr0_init;                                                                   ///< SR0
    uint32_t tom_sr1_init;                                                                   ///< SR1

    bool tom_osm_trigger;                                                                    ///< One shot pulse generation enabled by the selected trigger signal

    uint32_t tom_cn0_init;                                                                   ///< Init CN0

    bool tom_pcm_ctrl;                                                                       ///< Enable/disable PCM for channel 15 . UDmode = 0

    gtm_tom_sr0_trig_t   tom_sr0_trigger;                                                    ///< TOM[i]_CH[x]_SR0 is used to generate a trigger on output TOM_OUT_T[x:x] if equal to TOM[i]_CH[x]_CN0.
    gtm_tom_trig_pulse_t tom_trigger_pulse;                                                  ///< Trigger output pulse length of one cluster clock period

    tom_freeze_mode_t gtm_tom_freeze_mode_enable;                                            ///< enable freeze mode.

    tom_gated_counter_mode_t gtm_tom_gated_counter_mode_enable;                              ///< enable gated counter mode.

    tom_bldc_support_mode_t gtm_tom_bldc_support_enable;                                     ///< enable bldc support.

    tom_bldc_support_commutation_delay_mode_t gtm_tom_bldc_support_commutation_delay_enable; ///< enable bldc support commutation delay.

    tom_irq_mode_t tom_irq_mode;                                                             ///< Interrupt mode.
    bool           tom_interrupt_ccu0_enabled;                                               ///< Enable interrupt CCU0.
    bool           tom_interrupt_ccu1_enabled;                                               ///< Enable interrupt CCU1.
} gtm_tom_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_tom_isr_context[GTM_TOM_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_tom;

/** @endcond */

fsp_err_t R_GTM_TOM_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TOM_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_TOM_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_TOM_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                    uint32_t const              compare_match_value,
                                    timer_compare_match_t const match_channel);
fsp_err_t R_GTM_TOM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TOM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TOM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TOM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TOM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_TOM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_TOM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TOM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_TOM_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                void (                      * p_callback)(timer_callback_args_t * const p_args),
                                void * const                  p_context,
                                timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_TOM_GeneratePseudoIntr(timer_ctrl_t * const p_ctrl, gtm_tom_intr_type_t intr_source);
fsp_err_t R_GTM_TOM_Clear(timer_ctrl_t * const p_ctrl);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_TOM_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_TOM)
 **********************************************************************************************************************/
