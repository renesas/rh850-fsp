/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 3108 EOF # Required R-3.1 */    /* PRQA S 0499 EOF # Required R-12.2 */    /* PRQA S 0292 EOF # Required R-1.1 */
#ifndef RM_PMIC_RAA271082_H
#define RM_PMIC_RAA271082_H

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_RAA271082 RAA271082 PMIC Device
 * @ingroup RM_PMIC_SUPPORTED_DEVICES
 *
 * @brief PMIC device implementation for RAA271082.
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "bsp_api.h"
#include "rm_pmic_device.h"
#include "r_i2c_master_api.h"
#include "r_timer_api.h"
#include "rm_pmic_raa271082_map.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum e_pmic_raa271082_rail_thresh /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RAIL_THRESH_4PCT  = 0,
    PMIC_RAA271082_RAIL_THRESH_6PCT  = 1,
    PMIC_RAA271082_RAIL_THRESH_8PCT  = 2,
    PMIC_RAA271082_RAIL_THRESH_12PCT = 3,
} pmic_raa271082_rail_thresh_t;           /* PRQA S 1535 # Advisory R-2.3 */

typedef enum e_pmic_raa271082_target_rail /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_TARGET_RAIL_1 = 0,
    PMIC_RAA271082_TARGET_RAIL_2 = 1,
    PMIC_RAA271082_TARGET_RAIL_3 = 2,
    PMIC_RAA271082_TARGET_RAIL_4 = 3,
} pmic_raa271082_target_rail_t;         /* PRQA S 1535 # Advisory R-2.3 */

typedef enum e_pmic_raa271082_pull_down /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_PULL_DOWN_VOUT2_DIS = (1U << 0U),
    PMIC_RAA271082_PULL_DOWN_VOUT2_EN  = (1U << 1U),
    PMIC_RAA271082_PULL_DOWN_VOUT3_DIS = (1U << 2U),
    PMIC_RAA271082_PULL_DOWN_VOUT3_EN  = (1U << 3U),
    PMIC_RAA271082_PULL_DOWN_VOUT4_DIS = (1U << 4U),
    PMIC_RAA271082_PULL_DOWN_VOUT4_EN  = (1U << 5U),
} pmic_raa271082_pull_down_t;                    /* PRQA S 1535 # Advisory R-2.3 */

typedef enum e_pmic_raa271082_sub_group_id_wdt_t /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_SUB_GROUP_ID_WDT_CFG = 0,
    PMIC_RAA271082_SUB_GROUP_ID_WDT_ULW,
    PMIC_RAA271082_SUB_GROUP_ID_WDT_LLW,
    PMIC_RAA271082_SUB_GROUP_ID_WDT_KICK,
} pmic_raa271082_sub_group_id_wdt_t;    /* PRQA S 1535 # Advisory R-2.3 */

typedef enum e_pmic_raa271082_rstb_mode /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RSTB_MODE_RST_FAULT = 0,
    PMIC_RAA271082_RSTB_MODE_RST_TRIGGER,
} pmic_raa271082_rstb_mode_t;
typedef enum e_pmic_raa271082_gpio_mode /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_GPIO_MODE_OUT_INITIALIZATION_MODE = 0,
    PMIC_RAA271082_GPIO_MODE_OUT_LOW_MODE,
    PMIC_RAA271082_GPIO_MODE_OUT_HIGH_MODE,
    PMIC_RAA271082_GPIO_MODE_OUT_FAULT_MODE,
    PMIC_RAA271082_GPIO_MODE_OUT_CLOCK_MODE,
    PMIC_RAA271082_GPIO_MODE_IN_KICK_WWDT_MODE
} pmic_raa271082_gpio_mode_t;

/** PMIC WDT kick select mode */
typedef enum  e_pmic_raa271082_wdt_kick_select_mode /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_WDT_GPIO_FALLING_MODE = 0x00,    ///< WDT operates in GPIO falling-edge trigger mode.
    PMIC_RAA271082_WDT_GPIO_RISING_MODE  = 0x01,    ///< WDT operates in GPIO rising-edge trigger mode.
    PMIC_RAA271082_WDT_IIC_KICK_MODE     = 0x03     ///< WDT operates in I2C kick mode.
} pmic_wdt_kick_select_mode_t;                      /* PRQA S 1535 # Advisory R-2.3 */
typedef enum e_pmic_raa271082_wdt_output_shutdown   /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_WDT_OUTPUT_SHUTDOWN_ALL = 0x0,             ///< WDT causes all output shutdown.
    PMIC_WDT_OUTPUT_SHUTDOWN_LV  = 0x1              ///< WDT causes only LV output shutdown.
} pmic_raa271082_wdt_output_shutdown_t;             /* PRQA S 1535 # Advisory R-2.3 */

typedef enum e_pmic_raa271082_state                 /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_STATE_STANDBY_DISABLE = 0,
    PMIC_RAA271082_STATE_STANDBY_ENABLE,
    PMIC_RAA271082_STATE_RESET,
} pmic_raa271082_state_t;

typedef enum  e_pmic_raa271082_stb_en  /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_STB_DIS = 0,        ///< Standby disable.
    PMIC_RAA271082_STB_EN  = 1         ///< Standby enable.
} pmic_raa271082_stb_en_t;             /* PRQA S 1535 # Advisory R-2.3 */

/* LDO1 output voltage selection */
typedef enum e_pmic_raa271082_rail1    /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RAIL1_V2_80 = 0U,
    PMIC_RAA271082_RAIL1_V2_85 = 1U,
    PMIC_RAA271082_RAIL1_V2_90 = 2U,
    PMIC_RAA271082_RAIL1_V2_95 = 3U,
    PMIC_RAA271082_RAIL1_V3_00 = 4U,
    PMIC_RAA271082_RAIL1_V3_05 = 5U,
    PMIC_RAA271082_RAIL1_V3_10 = 6U,
    PMIC_RAA271082_RAIL1_V3_15 = 7U,
    PMIC_RAA271082_RAIL1_V3_20 = 8U,
    PMIC_RAA271082_RAIL1_V3_25 = 9U,
    PMIC_RAA271082_RAIL1_V3_30 = 10U,
    PMIC_RAA271082_RAIL1_V3_35 = 11U,
    PMIC_RAA271082_RAIL1_V3_40 = 12U,
    PMIC_RAA271082_RAIL1_V3_50 = 13U,
    PMIC_RAA271082_RAIL1_V3_60 = 14U,
    PMIC_RAA271082_RAIL1_V3_70 = 15U,
    PMIC_RAA271082_RAIL1_V3_80 = 16U,
    PMIC_RAA271082_RAIL1_V5_00 = 17U,
    PMIC_RAA271082_RAIL1_V5_05 = 18U
} pmic_raa271082_rail1_t;              /* PRQA S 1535 # Advisory R-2.3 */

/* Sub-group 1: LDO2 (0.85V.. 3.30V) */
typedef enum e_pmic_raa271082_rail2    /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RAIL2_V0_85 = 0U,
    PMIC_RAA271082_RAIL2_V0_90 = 1U,
    PMIC_RAA271082_RAIL2_V0_95 = 2U,
    PMIC_RAA271082_RAIL2_V1_00 = 3U,
    PMIC_RAA271082_RAIL2_V1_05 = 4U,
    PMIC_RAA271082_RAIL2_V1_10 = 5U,
    PMIC_RAA271082_RAIL2_V1_15 = 6U,
    PMIC_RAA271082_RAIL2_V1_20 = 7U,
    PMIC_RAA271082_RAIL2_V1_25 = 8U,
    PMIC_RAA271082_RAIL2_V1_30 = 9U,
    PMIC_RAA271082_RAIL2_V1_35 = 10U,
    PMIC_RAA271082_RAIL2_V1_40 = 11U,
    PMIC_RAA271082_RAIL2_V1_45 = 12U,
    PMIC_RAA271082_RAIL2_V1_50 = 13U,
    PMIC_RAA271082_RAIL2_V1_55 = 14U,
    PMIC_RAA271082_RAIL2_V1_60 = 15U,
    PMIC_RAA271082_RAIL2_V1_65 = 16U,
    PMIC_RAA271082_RAIL2_V1_70 = 17U,
    PMIC_RAA271082_RAIL2_V1_75 = 18U,
    PMIC_RAA271082_RAIL2_V1_80 = 19U,
    PMIC_RAA271082_RAIL2_V1_85 = 20U,
    PMIC_RAA271082_RAIL2_V1_90 = 21U,
    PMIC_RAA271082_RAIL2_V1_95 = 22U,
    PMIC_RAA271082_RAIL2_V2_00 = 23U,
    PMIC_RAA271082_RAIL2_V2_05 = 24U,
    PMIC_RAA271082_RAIL2_V2_10 = 25U,
    PMIC_RAA271082_RAIL2_V2_20 = 26U,
    PMIC_RAA271082_RAIL2_V2_30 = 27U,
    PMIC_RAA271082_RAIL2_V2_40 = 28U,
    PMIC_RAA271082_RAIL2_V2_45 = 29U,
    PMIC_RAA271082_RAIL2_V2_50 = 30U,
    PMIC_RAA271082_RAIL2_V2_55 = 31U,
    PMIC_RAA271082_RAIL2_V2_80 = 32U,
    PMIC_RAA271082_RAIL2_V3_30 = 33U
} pmic_raa271082_rail2_t;              /* PRQA S 1535 # Advisory R-2.3 */

typedef enum e_pmic_raa271082_rail3    /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RAIL3_V0_85 = 0U,
    PMIC_RAA271082_RAIL3_V0_90 = 1U,
    PMIC_RAA271082_RAIL3_V0_95 = 2U,
    PMIC_RAA271082_RAIL3_V1_00 = 3U,
    PMIC_RAA271082_RAIL3_V1_05 = 4U,
    PMIC_RAA271082_RAIL3_V1_10 = 5U,
    PMIC_RAA271082_RAIL3_V1_15 = 6U,
    PMIC_RAA271082_RAIL3_V1_20 = 7U,
    PMIC_RAA271082_RAIL3_V1_25 = 8U,
    PMIC_RAA271082_RAIL3_V1_30 = 9U,
    PMIC_RAA271082_RAIL3_V1_35 = 10U,
    PMIC_RAA271082_RAIL3_V1_40 = 11U,
    PMIC_RAA271082_RAIL3_V1_45 = 12U,
    PMIC_RAA271082_RAIL3_V1_50 = 13U,
    PMIC_RAA271082_RAIL3_V1_55 = 14U,
    PMIC_RAA271082_RAIL3_V1_60 = 15U,
    PMIC_RAA271082_RAIL3_V1_65 = 16U,
    PMIC_RAA271082_RAIL3_V1_70 = 17U,
    PMIC_RAA271082_RAIL3_V1_75 = 18U,
    PMIC_RAA271082_RAIL3_V1_80 = 19U,
    PMIC_RAA271082_RAIL3_V1_85 = 20U,
    PMIC_RAA271082_RAIL3_V1_90 = 21U,
    PMIC_RAA271082_RAIL3_V1_95 = 22U,
    PMIC_RAA271082_RAIL3_V2_00 = 23U,
    PMIC_RAA271082_RAIL3_V2_05 = 24U,
    PMIC_RAA271082_RAIL3_V2_10 = 25U,
    PMIC_RAA271082_RAIL3_V2_20 = 26U,
    PMIC_RAA271082_RAIL3_V2_30 = 27U,
    PMIC_RAA271082_RAIL3_V2_40 = 28U,
    PMIC_RAA271082_RAIL3_V2_45 = 29U,
    PMIC_RAA271082_RAIL3_V2_50 = 30U,
    PMIC_RAA271082_RAIL3_V2_55 = 31U,
    PMIC_RAA271082_RAIL3_V2_80 = 32U,
    PMIC_RAA271082_RAIL3_V3_30 = 33U
} pmic_raa271082_rail3_t;              /* PRQA S 1535 # Advisory R-2.3 */

/* Sub-group 3: LDO4 (2.70V.. 3.40V) */
typedef enum e_pmic_raa271082_rail4    /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RAIL4_V2_70 = 0U,
    PMIC_RAA271082_RAIL4_V2_75 = 1U,
    PMIC_RAA271082_RAIL4_V2_80 = 2U,
    PMIC_RAA271082_RAIL4_V2_85 = 3U,
    PMIC_RAA271082_RAIL4_V2_90 = 4U,
    PMIC_RAA271082_RAIL4_V2_95 = 5U,
    PMIC_RAA271082_RAIL4_V3_00 = 6U,
    PMIC_RAA271082_RAIL4_V3_10 = 7U,
    PMIC_RAA271082_RAIL4_V3_20 = 8U,
    PMIC_RAA271082_RAIL4_V3_25 = 9U,
    PMIC_RAA271082_RAIL4_V3_30 = 10U,
    PMIC_RAA271082_RAIL4_V3_35 = 11U,
    PMIC_RAA271082_RAIL4_V3_40 = 12U
} pmic_raa271082_rail4_t;                       /* PRQA S 1535 # Advisory R-2.3 */

/* RSTB Enable configuration bitmask */
typedef enum e_pmic_raa271082_rstb_en           /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_RSTB_EN_NONE        = 0x00U, ///< RSTB disabled for all faults.
    PMIC_RAA271082_RSTB_EN_WDT_FAST    = 0x01U, ///< Assert RSTB on WDT fast fault.
    PMIC_RAA271082_RSTB_EN_WDT_SLOW    = 0x02U, ///< Assert RSTB on WDT slow fault.
    PMIC_RAA271082_RSTB_EN_WDT_RESTART = 0x04U, ///< Assert RSTB on WDT restart fault.
    PMIC_RAA271082_RSTB_EN_SEQ_FAULT   = 0x08U, ///< Assert RSTB on sequence fault.
} pmic_raa271082_rstb_en_t;                     /* PRQA S 1535 # Advisory R-2.3 */

/** PMIC thresh config*/
typedef enum e_pmic_raa271082_thresh            /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_THRESH_4PCT  = 0,            ///< Threshold at 4% below nominal voltage
    PMIC_RAA271082_THRESH_6PCT  = 1,            ///< Threshold at 6% below nominal voltage
    PMIC_RAA271082_THRESH_8PCT  = 2,            ///< Threshold at 8% below nominal voltage
    PMIC_RAA271082_THRESH_12PCT = 3,            ///< Threshold at 12% below nominal voltage
} pmic_raa271082_thresh_t;                      /* PRQA S 1535 # Advisory R-2.3 */

/** Power sequence order (Register 0x79, Bit 7) */
typedef enum e_pmic_raa271082_power_seq         /* PRQA S 1536 # Advisory R-2.4 */
{
    /** Startup:  Buck2 -> Buck3 -> LDO4
     *  Shutdown: LDO4  -> Buck3 -> Buck2 */
    PMIC_RAA271082_POWER_SEQ_BUCK2_BUCK3_LDO4 = 0U,

    /** Startup:  LDO4  -> Buck2 -> Buck3
     *  Shutdown: Buck3 -> Buck2 -> LDO4  */
    PMIC_RAA271082_POWER_SEQ_LDO4_BUCK2_BUCK3 = 1U,
} pmic_raa271082_power_seq_t;

/** tON Delay options (Register 0x79, Bits 2:0) */
typedef enum e_pmic_raa271082_delay        /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_DELAY_0MS   = 0U,       ///< 0 ms
    PMIC_RAA271082_DELAY_0_5MS = 1U,       ///< 0.5 ms
    PMIC_RAA271082_DELAY_1MS   = 2U,       ///< 1 ms
    PMIC_RAA271082_DELAY_2MS   = 3U,       ///< 2 ms
    PMIC_RAA271082_DELAY_4MS   = 4U,       ///< 4 ms
    PMIC_RAA271082_DELAY_8MS   = 5U,       ///< 8 ms
    PMIC_RAA271082_DELAY_16MS  = 6U,       ///< 16 ms
    PMIC_RAA271082_DELAY_32MS  = 7U,       ///< 32 ms
} pmic_raa271082_delay_t;

typedef enum e_pmic_raa271082_fault_status /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_FAULT_STATUS_1 = 0,
    PMIC_RAA271082_FAULT_STATUS_2 = 1,
    PMIC_RAA271082_FAULT_STATUS_3 = 2,
    PMIC_RAA271082_FAULT_STATUS_4 = 3,
} pmic_raa271082_fault_status_t;       /* PRQA S 1535 # Advisory R-2.3 */

/** GPIO fault enable mask that selects which faults drive GPIO low. */

/* PRQA S 0499 ++ # Advisory R-12.2 */
typedef enum e_pmic_raa271082_gpio_fault_en /* PRQA S 1536 # Advisory R-2.4 */
{
    PMIC_RAA271082_GPIO_FAULT_EN_NONE = 0U,

    /* FLT_GPIO_EN1 - Byte 0 [9] */
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_UV     = (1U << 0U), ///< Buck1 UV     - EN1 Bit0 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_OV     = (1U << 1U), ///< Buck1 OV     - EN1 Bit1 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_OC1    = (1U << 2U), ///< Buck1 OC1    - EN1 Bit2 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_OC2    = (1U << 3U), ///< Buck1 OC2    - EN1 Bit3 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_NOC    = (1U << 4U), ///< Buck1 NOC    - EN1 Bit4 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_SEV_OV = (1U << 5U), ///< Buck1 Sev OV - EN1 Bit5 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK1_SEV_UV = (1U << 6U), ///< Buck1 Sev UV - EN1 Bit6 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_OT           = (1U << 7U), ///< Over Temp    - EN1 Bit7 [9]

    /* FLT_GPIO_EN2 - Byte 1 [9] */
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK2_UV  = (1U << 8U),    ///< Buck2 UV     - EN2 Bit0 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK2_OV  = (1U << 9U),    ///< Buck2 OV     - EN2 Bit1 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK2_OC  = (1U << 10U),   ///< Buck2 OC     - EN2 Bit2 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK2_NOC = (1U << 11U),   ///< Buck2 NOC    - EN2 Bit3 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK3_UV  = (1U << 12U),   ///< Buck3 UV     - EN2 Bit4 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK3_OV  = (1U << 13U),   ///< Buck3 OV     - EN2 Bit5 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK3_OC  = (1U << 14U),   ///< Buck3 OC     - EN2 Bit6 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_BUCK3_NOC = (1U << 15U),   ///< Buck3 NOC    - EN2 Bit7 [9]

    /* FLT_GPIO_EN3 - Byte 2 [9] */
    PMIC_RAA271082_GPIO_FAULT_EN_LDO4_UV     = (1U << 16U), ///< LDO4 UV      - EN3 Bit0 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_LDO4_OV     = (1U << 17U), ///< LDO4 OV      - EN3 Bit1 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_LDO4_OC     = (1U << 18U), ///< LDO4 OC      - EN3 Bit2 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_CRC         = (1U << 19U), ///< CRC Recheck  - EN3 Bit3 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_WDT_FAST    = (1U << 20U), ///< WDT Fast     - EN3 Bit4 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_WDT_SLOW    = (1U << 21U), ///< WDT Slow     - EN3 Bit5 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_WDT_RESTART = (1U << 22U), ///< WDT Restart  - EN3 Bit6 [9]
    PMIC_RAA271082_GPIO_FAULT_EN_I2C_CRC     = (1U << 23U), ///< I2C CRC      - EN3 Bit7 [9]
} pmic_raa271082_gpio_fault_en_t;                           /* PRQA S 1535 # Advisory R-2.3 */
/* PRQA S 0499 -- */
/** RAA271082 extended configuration. */
typedef struct st_pmic_raa271082_extend                     /* PRQA S 1536 # Advisory R-2.4 */
{
    pmic_transport_instance_t const * p_transport_instance;
    timer_instance_t const          * p_timer_instance;

    const pmic_raa271082_power_seq_t power_seq_order;
    const pmic_raa271082_delay_t     ton_delay;
    const pmic_raa271082_delay_t     toff_delay;

    bool const wdt_fast_fault_shutdown;                     ///< Enable fast fault shutdown event.
    bool const wdt_slow_fault_shutdown;                     ///< Enable low fault shutdown event.
    bool const wdt_restart_fault_shutdown;                  ///< Enable restart fault shutdown event.

    const uint8_t                wdt_kick_select_mode;      ///< Select WDT kick select mode.
    const pmic_wdt_timing_mode_t wdt_timing_fast_kick_mode; ///< Select Watchdog counts tick.
    const pmic_wdt_timing_mode_t wdt_timing_slow_kick_mode; ///< Select Watchdog counts tick.

    const uint8_t wdt_select_shutdown_mode;                 ///< Select output shutdown mode.

    bool const wdt_lock_param_config;                       ///< Lock WWDT parameters.

    const uint8_t reset_rstb_en;                            ///< Select RSTB mode.

    const uint32_t gpio_fault_en;                           ///< Select fault detection to assert GPIO low.
} pmic_raa271082_extend_t;

typedef pmic_device_cfg_t pmic_raa271082_cfg_t;

/** RAA271082 instance control block. */
typedef struct st_pmic_raa271082_instance_ctrl    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                ///< Open flag.
    pmic_raa271082_cfg_t const * p_cfg;           ///< Pointer to device configuration.

    i2c_master_instance_t const * p_i2c_instance; ///< Pointer to I2C Master instance
    volatile uint32_t             timer_count;    ///< Variable used to count the cycle end event.
    bsp_io_port_pin_t             standby_pin;    ///< Variable used to check the standby pin status.
    bool standby_en;                              ///< Variable used to check the standby status.
} pmic_raa271082_instance_ctrl_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** RAA271082 implementation of the PMIC device interface. */
extern pmic_device_api_t const g_pmic_device_on_raa271082;

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

/* PRQA S 1712 ++ # Required R-5.1 */
fsp_err_t RM_PMIC_RAA271082_Open(pmic_device_ctrl_t * const p_api_ctrl, pmic_device_cfg_t const * const p_cfg);

fsp_err_t RM_PMIC_RAA271082_Close(pmic_device_ctrl_t * const p_api_ctrl);

fsp_err_t RM_PMIC_RAA271082_OutputVoltageSet(pmic_device_ctrl_t * const              p_api_ctrl,
                                             pmic_output_voltage_cfg_t const * const p_config);

fsp_err_t RM_PMIC_RAA271082_OutputVoltageGet(pmic_device_ctrl_t * const        p_api_ctrl,
                                             pmic_output_voltage_cfg_t * const p_config);

fsp_err_t RM_PMIC_RAA271082_StateSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_state_cfg_t const * const p_config);

fsp_err_t RM_PMIC_RAA271082_PinConfig(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_config_t const * const p_config);

fsp_err_t RM_PMIC_RAA271082_PinStatusGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_pin_status_t * const p_status);

fsp_err_t RM_PMIC_RAA271082_AMUXGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_offset_t * const p_amux);

fsp_err_t RM_PMIC_RAA271082_PowerGoodStatusGet(pmic_device_ctrl_t * const       p_api_ctrl,
                                               pmic_power_good_status_t * const p_status);
fsp_err_t RM_PMIC_RAA271082_StateGet(pmic_device_ctrl_t * const p_api_ctrl, uint32_t * const p_state);

fsp_err_t RM_PMIC_RAA271082_FaultStatusGet(pmic_device_ctrl_t * const p_api_ctrl, pmic_fault_status_t * const p_status);

fsp_err_t RM_PMIC_RAA271082_ClearFaultsStatus(pmic_device_ctrl_t * const  p_api_ctrl,
                                              pmic_fault_status_t * const p_status);

fsp_err_t RM_PMIC_RAA271082_ConfigureWDT(pmic_device_ctrl_t * const p_api_ctrl, pmic_wdt_mode_t * const p_config);

fsp_err_t RM_PMIC_RAA271082_TriggerWWDT(pmic_device_ctrl_t * const p_api_ctrl);

fsp_err_t RM_PMIC_RAA271082_SpreadSpectrumSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_algorithm_t mode);

fsp_err_t RM_PMIC_RAA271082_OutputPullDownSet(pmic_device_ctrl_t * const        p_api_ctrl,
                                              pmic_output_pull_down_cfg_t const config);

fsp_err_t RM_PMIC_RAA271082_Read(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t * const p_data);

fsp_err_t RM_PMIC_RAA271082_Write(pmic_device_ctrl_t * const p_api_ctrl, uint16_t const reg, uint8_t const data);

fsp_err_t RM_PMIC_RAA271082_ThresholdSet(pmic_device_ctrl_t * const p_api_ctrl, pmic_threshold_t const * const p_list);

/* PRQA S 1712 -- */

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_PMIC_RAA271082_H */

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_RAA271082)
 **********************************************************************************************************************/
