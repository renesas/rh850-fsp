/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 EOF # Required R-1.1 */    /**
 * @file    rm_pmic_raa271082_map.h
 * @brief   PMIC RAA271082 - ID and Group ID definitions
 *
 * @details This header defines:
 *           - PMIC Group IDs (top-level functional groups)
 *           - PMIC IDs (specific fields/values within each group)
 *           - Public APIs for register-map lookup
 *
 * @note    Auto-generated from PMIC ID Map table.
 */

#ifndef RM_PMIC_RAA271082_MAP_H
#define RM_PMIC_RAA271082_MAP_H

/* Includes */
#include "bsp_api.h"
#include "rm_pmic_cfg.h"
#include "rm_pmic_raa271082_regs.h"

/* Fault status registers */
#define PMIC_RAA271082_ID_FLT_STATUS_1                         (0U)
#define PMIC_RAA271082_ID_FLT_STATUS_2                         (1U)
#define PMIC_RAA271082_ID_FLT_STATUS_3                         (2U)
#define PMIC_RAA271082_ID_FLT_STATUS_4                         (3U)

/* GPIO control modes */
#define PMIC_RAA271082_ID_GPIO_CTRL_OUT_INITIALIZATION_MODE    (0U)
#define PMIC_RAA271082_ID_GPIO_CTRL_OUT_LOW_MODE               (1U)
#define PMIC_RAA271082_ID_GPIO_CTRL_OUT_HIGH_MODE              (2U)
#define PMIC_RAA271082_ID_GPIO_CTRL_OUT_FAULT_MODE             (3U)
#define PMIC_RAA271082_ID_GPIO_CTRL_OUT_CLOCK_MODE             (4U)
#define PMIC_RAA271082_ID_GPIO_CTRL_IN_KICK_WWDT_MODE          (5U)

/* Power-up sequence selection */
#define PMIC_RAA271082_ID_POWER_SEQ_BUCK2_BUCK3_LDO4           (0U)
#define PMIC_RAA271082_ID_POWER_SEQ_LDO4_BUCK2_BUCK3           (1U)

/* GPIO fault enable, BUCK1 and over-temperature */
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_UV_FAULT              (0U)
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_OV_FAULT              (1U)
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_OC1_FAULT             (2U)
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_OC2_FAULT             (3U)
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_NOC_FAULT             (4U)
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_SEV_OV_FAULT          (5U)
#define PMIC_RAA271082_ID_GPIO_EN1_BUCK1_SEV_UV_FAULT          (6U)
#define PMIC_RAA271082_ID_GPIO_EN1_OT_FAULT                    (7U)

/* Sub-group 1: FLT_GPIO_EN2 - BUCK2 + BUCK3 faults */
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK2_UV_FAULT              (0U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK2_OV_FAULT              (1U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK2_OC_FAULT              (2U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK2_NOC_FAULT             (3U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK3_UV_FAULT              (4U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK3_OV_FAULT              (5U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK3_OC_FAULT              (6U)
#define PMIC_RAA271082_ID_GPIO_EN2_BUCK3_NOC_FAULT             (7U)

/* Sub-group 2: FLT_GPIO_EN3 - LDO4, CRC, WDT, I2C faults */
#define PMIC_RAA271082_ID_GPIO_EN3_LDO4_UV_FAULT               (0U)
#define PMIC_RAA271082_ID_GPIO_EN3_LDO4_OV_FAULT               (1U)
#define PMIC_RAA271082_ID_GPIO_EN3_LDO4_OC_FAULT               (2U)
#define PMIC_RAA271082_ID_GPIO_EN3_CRC_RECHECK_FAULT           (3U)
#define PMIC_RAA271082_ID_GPIO_EN3_WDT_FAST_FAULT              (4U)
#define PMIC_RAA271082_ID_GPIO_EN3_WDT_SLOW_FAULT              (5U)
#define PMIC_RAA271082_ID_GPIO_EN3_WDT_RESTART_FAULT           (6U)
#define PMIC_RAA271082_ID_GPIO_EN3_I2C_CRC_FAULT               (7U)

/* Device ID */
#define PMIC_RAA271082_ID_DEV_ID_LO_BYTE                       (0U)
#define PMIC_RAA271082_ID_DEV_ID_HI_BYTE                       (1U)
#define PMIC_RAA271082_ID_DEV_REV_LO_BYTE                      (2U)
#define PMIC_RAA271082_ID_DEV_REV_HI_BYTE                      (3U)

/* LDO1 output voltage selection */
#define PMIC_RAA271082_ID_LDO1_VOUT_V2_80                      (0U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V2_85                      (1U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V2_90                      (2U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V2_95                      (3U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_00                      (4U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_05                      (5U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_10                      (6U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_15                      (7U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_20                      (8U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_25                      (9U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_30                      (10U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_35                      (11U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_40                      (12U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_50                      (13U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_60                      (14U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_70                      (15U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V3_80                      (16U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V5_00                      (17U)
#define PMIC_RAA271082_ID_LDO1_VOUT_V5_05                      (18U)

/* Sub-group 1: LDO2 (0.85V.. 3.30V) */
#define PMIC_RAA271082_ID_LDO2_VOUT_V0_85                      (0U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V0_90                      (1U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V0_95                      (2U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_00                      (3U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_05                      (4U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_10                      (5U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_15                      (6U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_20                      (7U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_25                      (8U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_30                      (9U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_35                      (10U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_40                      (11U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_45                      (12U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_50                      (13U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_55                      (14U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_60                      (15U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_65                      (16U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_70                      (17U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_75                      (18U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_80                      (19U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_85                      (20U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_90                      (21U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V1_95                      (22U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_00                      (23U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_05                      (24U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_10                      (25U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_20                      (26U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_30                      (27U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_40                      (28U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_45                      (29U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_50                      (30U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_55                      (31U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V2_80                      (32U)
#define PMIC_RAA271082_ID_LDO2_VOUT_V3_30                      (33U)

/* Sub-group 2: LDO3 (0.85V.. 3.30V) - same range as LDO2 */
#define PMIC_RAA271082_ID_LDO3_VOUT_V0_85                      (0U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V0_90                      (1U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V0_95                      (2U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_00                      (3U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_05                      (4U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_10                      (5U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_15                      (6U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_20                      (7U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_25                      (8U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_30                      (9U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_35                      (10U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_40                      (11U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_45                      (12U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_50                      (13U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_55                      (14U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_60                      (15U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_65                      (16U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_70                      (17U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_75                      (18U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_80                      (19U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_85                      (20U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_90                      (21U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V1_95                      (22U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_00                      (23U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_05                      (24U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_10                      (25U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_20                      (26U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_30                      (27U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_40                      (28U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_45                      (29U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_50                      (30U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_55                      (31U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V2_80                      (32U)
#define PMIC_RAA271082_ID_LDO3_VOUT_V3_30                      (33U)

/* Sub-group 3: LDO4 (2.70V.. 3.40V) */
#define PMIC_RAA271082_ID_LDO4_VOUT_V2_70                      (0U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V2_75                      (1U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V2_80                      (2U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V2_85                      (3U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V2_90                      (4U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V2_95                      (5U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_00                      (6U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_10                      (7U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_20                      (8U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_25                      (9U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_30                      (10U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_35                      (11U)
#define PMIC_RAA271082_ID_LDO4_VOUT_V3_40                      (12U)

/* LDO UV/OV thresholds */
#define PMIC_RAA271082_ID_LDO_UV_THRES_M4                      (0U) /**< Under-Voltage  -4%  */
#define PMIC_RAA271082_ID_LDO_UV_THRES_M6                      (1U) /**< Under-Voltage  -6%  */
#define PMIC_RAA271082_ID_LDO_UV_THRES_M8                      (2U) /**< Under-Voltage  -8%  */
#define PMIC_RAA271082_ID_LDO_UV_THRES_M12                     (3U) /**< Under-Voltage -12%  */
#define PMIC_RAA271082_ID_LDO_OV_THRES_P4                      (4U) /**< Over-Voltage   +4%  */
#define PMIC_RAA271082_ID_LDO_OV_THRES_P6                      (5U) /**< Over-Voltage   +6%  */
#define PMIC_RAA271082_ID_LDO_OV_THRES_P8                      (6U) /**< Over-Voltage   +8%  */
#define PMIC_RAA271082_ID_LDO_OV_THRES_P12                     (7U) /**< Over-Voltage  +12%  */

/* CRC check */
#define PMIC_RAA271082_ID_TRIM_CRC_LOW                         (0U)
#define PMIC_RAA271082_ID_TRIM_CRC_HIGH                        (1U)
#define PMIC_RAA271082_ID_CRC_RESULT_LO_BIT                    (0U)
#define PMIC_RAA271082_ID_CRC_RESULT_HI_BIT                    (1U)

/* RSTB control */
#define PMIC_RAA271082_ID_RSTB_MOE_FAULT                       (0U)
#define PMIC_RAA271082_ID_RSTB_MOE_TRIGGER                     (1U)

/* Watchdog configuration */
#define PMIC_RAA271082_ID_WDT_CFG_KICK_SELECT                  (0U)
#define PMIC_RAA271082_ID_WDT_CFG_LOCKOUT                      (1U)
#define PMIC_RAA271082_ID_WDT_CFG_REG_DIS_SEL                  (2U)
#define PMIC_RAA271082_ID_WDT_CFG_REG_DIS                      (3U)
#define PMIC_RAA271082_ID_WDT_CFG_ENABLE                       (4U)

/* Pull-down control */
#define PMIC_RAA271082_ID_PULLDOWN_LDO2                        (0U)
#define PMIC_RAA271082_ID_PULLDOWN_LDO3                        (1U)
#define PMIC_RAA271082_ID_PULLDOWN_LDO4                        (2U)

/* Power-up sequence register */

/* Sub-group 0: opt_seq - Power Sequence Order (Bit 7) is defined in the PMIC_SEQ_STATUS block above. */

/* Sub-group 1: opt_ton_delay - tON Delay (Bits 2:0) */
#define PMIC_RAA271082_ID_TON_DELAY_0MS       (2U)
#define PMIC_RAA271082_ID_TON_DELAY_0_5MS     (3U)
#define PMIC_RAA271082_ID_TON_DELAY_1MS       (4U)
#define PMIC_RAA271082_ID_TON_DELAY_2MS       (5U)
#define PMIC_RAA271082_ID_TON_DELAY_4MS       (6U)
#define PMIC_RAA271082_ID_TON_DELAY_8MS       (7U)
#define PMIC_RAA271082_ID_TON_DELAY_16MS      (8U)
#define PMIC_RAA271082_ID_TON_DELAY_32MS      (9U)

/* Sub-group 2: opt_toff_delay - tOFF Delay (Bits 5:3) */
#define PMIC_RAA271082_ID_TOFF_DELAY_0MS      (10U)
#define PMIC_RAA271082_ID_TOFF_DELAY_0_5MS    (11U)
#define PMIC_RAA271082_ID_TOFF_DELAY_1MS      (12U)
#define PMIC_RAA271082_ID_TOFF_DELAY_2MS      (13U)
#define PMIC_RAA271082_ID_TOFF_DELAY_4MS      (14U)
#define PMIC_RAA271082_ID_TOFF_DELAY_8MS      (15U)
#define PMIC_RAA271082_ID_TOFF_DELAY_16MS     (16U)
#define PMIC_RAA271082_ID_TOFF_DELAY_32MS     (17U)

/* PMIC group IDs */
typedef enum e_pmic_group_id                /* PRQA S 1536 # Advisory R-2.4: tag is part of published API; referenced by application code outside this project. */
{
    PMIC_GROUP_ID_PMIC_FAULT       = 0x01U, /**< Fault status group           */
    PMIC_GROUP_ID_PMIC_PIN         = 0x02U, /**< Pin control group            */
    PMIC_GROUP_ID_PMIC_RESET       = 0x03U, /**< Reset control group          */
    PMIC_GROUP_ID_PMIC_REGULATOR   = 0x04U, /**< Regulator enable/disable     */
    PMIC_GROUP_ID_PMIC_PG          = 0x05U, /**< Power Good status            */
    PMIC_GROUP_ID_PMIC_SEQ_STATUS  = 0x06U, /**< Power sequence status        */
    PMIC_GROUP_ID_PMIC_REG_STATE   = 0x07U, /**< Regulator state machine      */
    PMIC_GROUP_ID_PMIC_SST         = 0x08U, /**< System Self-Test             */
    PMIC_GROUP_ID_PMIC_EOT         = 0x09U, /**< End-of-Timer / wakeup        */
    PMIC_GROUP_ID_PMIC_COREMON     = 0x0AU, /**< Core voltage monitor         */
    PMIC_GROUP_ID_BIST_DIAGNOSTIC  = 0x0BU, /**< Built-In Self-Test results   */
    PMIC_GROUP_ID_PMIC_WDT_SERVICE = 0x0CU, /**< Watchdog service             */
    PMIC_GROUP_ID_GPIO_MODE_FAULT  = 0x0DU, /**< GPIO fault indicator config  */
    PMIC_GROUP_ID_PMIC_DEVICE_ID   = 0x0EU, /**< Device ID / revision         */
    PMIC_GROUP_ID_VOUT_SET_DCDC1   = 0x0FU, /**< DCDC1 output voltage set     */
    PMIC_GROUP_ID_VOUT_SET_DCDC2   = 0x10U, /**< DCDC2 output voltage set     */
    PMIC_GROUP_ID_VOUT_SET_DCDC3   = 0x11U, /**< DCDC3 output voltage set     */
    PMIC_GROUP_ID_VOUT_SET_ADCLDO  = 0x12U, /**< ADC LDO output voltage set   */
    PMIC_GROUP_ID_VOUT_SET_STBYLDO = 0x13U, /**< Standby LDO output voltage   */
    PMIC_GROUP_ID_LDO              = 0x14U, /**< LDO1..4 output voltage       */
    PMIC_GROUP_ID_LDO_THRESHOLD    = 0x15U, /**< LDO UV/OV thresholds         */
    PMIC_GROUP_ID_CRC_CHECK        = 0x16U, /**< CRC trim / result            */
    PMIC_GROUP_ID_SPREAD_SPECTRUM  = 0x17U, /**< Spread-spectrum control      */
    PMIC_GROUP_ID_PULLDOWN         = 0x18U, /**< Output pulldown enable       */
} pmic_group_id_t;

/* PMIC field IDs used as table indices. Values restart from 0 in each sub-group. */
typedef uint8_t pmic_raa271082_id_t;

typedef struct st_pmic_raa271082_id_field /* PRQA S 1536 # Advisory R-2.4: tag is part of published API. */
{
    uint16_t reg;
    uint8_t  mask;
    uint8_t  value;
} pmic_raa271082_id_field_t;

typedef pmic_raa271082_id_field_t pmic_reg_field_subgroup_t;

/* Public types */

/**
 * @brief List of PMIC IDs to be combined (OR-ed) by the lookup helper.
 *
 * @details The bit-mask indicates which entries in @c p_list_id are active:
 *           - mask = 0x1 -> 1 ID
 *           - mask = 0x3 -> 2 IDs (bits 0,1)
 *           - mask = 0x7 -> 3 IDs (bits 0,1,2)
 */
typedef struct st_pmic_raa271082_id_list /* PRQA S 1536 # Advisory R-2.4: tag is part of published API. */
{
    pmic_raa271082_id_t * p_list_id;     /**< Pointer to array of pmic_raa271082_id_t             */
    uint8_t               mask;          /**< Active-ID bit-mask (see description)    */
} pmic_raa271082_id_list_t;

/* Public APIs */

/**
 * @brief  Get only the register address of a (group, sub_group) pair.
 * @param[in]  group     PMIC group ID.
 * @param[in]  sub_group Sub-group index within the group.
 * @param[out] reg_info  Output register info (only @c reg field is filled).
 * @return FSP_SUCCESS on success.
 */
fsp_err_t rm_pmic_find_only_reg(pmic_group_id_t group, uint8_t sub_group, pmic_raa271082_id_field_t * reg_info);

/**
 * @brief  Build a register field value by OR-ing one or more PMIC IDs.
 * @param[in]  group     PMIC group ID.
 * @param[in]  sub_group Sub-group index within the group.
 * @param[in]  id        List of IDs (with mask) to be combined.
 * @param[out] reg_info  Output register info (reg, mask, value all filled).
 * @return FSP_SUCCESS on success.
 */
fsp_err_t rm_pmic_reg_map_find(pmic_group_id_t             group,
                               uint8_t                     sub_group,
                               pmic_raa271082_id_list_t  * id,
                               pmic_raa271082_id_field_t * reg_info);

#endif                                 /* RM_PMIC_RAA271082_MAP_H */
