/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 1534 EOF # Advisory R-2.5 */ #ifndef RM_PMIC_RAA271082_REGS_H
#define RM_PMIC_RAA271082_REGS_H

#include "bsp_api.h"
#include <stddef.h>

FSP_HEADER

/***********************************************************************************************************************
 * Register Address Map
 **********************************************************************************************************************/

/* Device ID / Revision */
#define RAA271082_REG_DEV_ID_LO_BYTE          (0x060U)
#define RAA271082_REG_DEV_ID_HI_BYTE          (0x061U)
#define RAA271082_REG_DEV_REV_LO_BYTE         (0x062U)
#define RAA271082_REG_DEV_REV_HI_BYTE         (0x063U)

/* Buck/LDO status and control */
#define RAA271082_REG_BUCK_LDO_STATUS1        (0x064U)
#define RAA271082_REG_BUCK_LDO_STATUS2        (0x065U)
#define RAA271082_REG_BUCK_LDO_REG_STATE      (0x066U)
#define RAA271082_REG_BUCK_LDO_EN             (0x067U)

/* OTP / option registers */
#define RAA271082_REG_VIN1_UV_THRESH_OPT      (0x070U)
#define RAA271082_REG_VOUT1_VOLTAGE_OPT       (0x071U)
#define RAA271082_REG_VOUT1_THRESH_OPT        (0x072U)
#define RAA271082_REG_VOUT2_VOLTAGE_OPT       (0x073U)
#define RAA271082_REG_VOUT2_THRESH_OPT        (0x074U)
#define RAA271082_REG_VOUT3_VOLTAGE_OPT       (0x075U)
#define RAA271082_REG_VOUT3_THRESH_OPT        (0x076U)
#define RAA271082_REG_VOUT4_VOLTAGE_OPT       (0x077U)
#define RAA271082_REG_VOUT4_THRESH_OPT        (0x078U)
#define RAA271082_REG_SEQUENCE_OPT            (0x079U)
#define RAA271082_REG_SS_OPT                  (0x07AU)
#define RAA271082_REG_MISC1_OPT               (0x07BU)
#define RAA271082_REG_MISC2_OPT               (0x07CU)
#define RAA271082_REG_MISC3_OPT               (0x07DU)
#define RAA271082_REG_TRIM_CRC_LOW            (0x07EU)
#define RAA271082_REG_TRIM_CRC_HIGH           (0x07FU)

/* Fault status and response */
#define RAA271082_REG_FLT_STATUS_1            (0x080U)
#define RAA271082_REG_FLT_STATUS_2            (0x081U)
#define RAA271082_REG_FLT_STATUS_3            (0x082U)
#define RAA271082_REG_FLT_STATUS_4            (0x083U)
#define RAA271082_REG_FLT_LATCHOFF_RESTART    (0x084U)
#define RAA271082_REG_FLT_RESP_MASK1          (0x085U)
#define RAA271082_REG_FLT_RESP_MASK2          (0x086U)
#define RAA271082_REG_FLT_RESP_MASK3          (0x087U)

#define RAA271082_REG_FLT_GPIO_EN1            (0x08AU)
#define RAA271082_REG_FLT_GPIO_EN2            (0x08BU)
#define RAA271082_REG_FLT_GPIO_EN3            (0x08CU)
#define RAA271082_REG_FLT_RSTB_EN             (0x08DU)

/* Window watchdog / GPIO / RSTB */
#define RAA271082_REG_WWDT_CFG                (0x0A0U)
#define RAA271082_REG_WWDT_ULW                (0x0A1U)
#define RAA271082_REG_WWDT_LLW                (0x0A2U)
#define RAA271082_REG_KICK_REG                (0x0A3U)
#define RAA271082_REG_GPIO_CTRL               (0x0A4U)
#define RAA271082_REG_RSTB_CTRL               (0x0A5U)

/* CRC result */
#define RAA271082_REG_CRC_RESULT_LO_BIT       (0x0B6U)
#define RAA271082_REG_CRC_RESULT_HI_BITS      (0x0B7U)

/* Trim misc */
#define RAA271082_REG_TRIM_MISC               (0x0FEU)

/***********************************************************************************************************************
 * Register default values
 **********************************************************************************************************************/

#define RAA271082_DEV_ID_LO_BYTE_DEFAULT      (0x82U)
#define RAA271082_DEV_ID_HI_BYTE_DEFAULT      (0x10U)
#define RAA271082_DEV_REV_LO_BYTE_DEFAULT     (0x01U)
#define RAA271082_DEV_REV_HI_BYTE_DEFAULT     (0xCCU)

/***********************************************************************************************************************
 * Common field helpers
 **********************************************************************************************************************/

#define RAA271082_BIT(n)    (1U << (n))

/***********************************************************************************************************************
 * BUCK_LDO_STATUS1 - 0x64
 **********************************************************************************************************************/

#define RAA271082_BUCK_LDO_STATUS1_LDO4_PGOOD_Pos         (7U)
#define RAA271082_BUCK_LDO_STATUS1_LDO4_PGOOD_Msk         (0x80U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK3_PGOOD_Pos        (6U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK3_PGOOD_Msk        (0x40U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK2_PGOOD_Pos        (5U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK2_PGOOD_Msk        (0x20U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK1_PGOOD_Pos        (4U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK1_PGOOD_Msk        (0x10U)
#define RAA271082_BUCK_LDO_STATUS1_LDO4_ENABLED_Pos       (3U)
#define RAA271082_BUCK_LDO_STATUS1_LDO4_ENABLED_Msk       (0x08U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK3_ENABLED_Pos      (2U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK3_ENABLED_Msk      (0x04U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK2_ENABLED_Pos      (1U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK2_ENABLED_Msk      (0x02U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK1_ENABLED_Pos      (0U)
#define RAA271082_BUCK_LDO_STATUS1_BUCK1_ENABLED_Msk      (0x01U)

/***********************************************************************************************************************
 * BUCK_LDO_STATUS2 - 0x65
 **********************************************************************************************************************/

#define RAA271082_BUCK_LDO_STATUS2_RESTART_LOCKOUT_Pos    (0U)
#define RAA271082_BUCK_LDO_STATUS2_RESTART_LOCKOUT_Msk    (0x01U)

/***********************************************************************************************************************
 * BUCK_LDO_REG_STATE - 0x66
 **********************************************************************************************************************/

#define RAA271082_BUCK_LDO_REG_STATE_LDO4_STATE_Pos       (6U)
#define RAA271082_BUCK_LDO_REG_STATE_LDO4_STATE_Msk       (0xC0U)
#define RAA271082_BUCK_LDO_REG_STATE_BUCK3_STATE_Pos      (4U)
#define RAA271082_BUCK_LDO_REG_STATE_BUCK3_STATE_Msk      (0x30U)
#define RAA271082_BUCK_LDO_REG_STATE_BUCK2_STATE_Pos      (2U)
#define RAA271082_BUCK_LDO_REG_STATE_BUCK2_STATE_Msk      (0x0CU)
#define RAA271082_BUCK_LDO_REG_STATE_BUCK1_STATE_Pos      (0U)
#define RAA271082_BUCK_LDO_REG_STATE_BUCK1_STATE_Msk      (0x03U)

#define RAA271082_REGULATOR_STATE_DISABLED                (0x00U)
#define RAA271082_REGULATOR_STATE_SOFT_START              (0x01U)
#define RAA271082_REGULATOR_STATE_HICCUP_OR_LATCHOFF      (0x02U)
#define RAA271082_REGULATOR_STATE_ENABLED                 (0x03U)

/***********************************************************************************************************************
 * BUCK_LDO_EN - 0x67
 **********************************************************************************************************************/

#define RAA271082_BUCK_LDO_EN_REG_DIRECT_EN_Pos           (7U)
#define RAA271082_BUCK_LDO_EN_REG_DIRECT_EN_Msk           (0x80U)
#define RAA271082_BUCK_LDO_EN_REG_LV_PDEN_Pos             (4U)
#define RAA271082_BUCK_LDO_EN_REG_LV_PDEN_Msk             (0x10U)
#define RAA271082_BUCK_LDO_EN_REG_LDO4_EN_Pos             (3U)
#define RAA271082_BUCK_LDO_EN_REG_LDO4_EN_Msk             (0x08U)
#define RAA271082_BUCK_LDO_EN_REG_BUCK3_EN_Pos            (2U)
#define RAA271082_BUCK_LDO_EN_REG_BUCK3_EN_Msk            (0x04U)
#define RAA271082_BUCK_LDO_EN_REG_BUCK2_EN_Pos            (1U)
#define RAA271082_BUCK_LDO_EN_REG_BUCK2_EN_Msk            (0x02U)
#define RAA271082_BUCK_LDO_EN_REG_BUCK1_EN_Pos            (0U)
#define RAA271082_BUCK_LDO_EN_REG_BUCK1_EN_Msk            (0x01U)

/***********************************************************************************************************************
 * VIN1_UV_THRESH_OPT - 0x70
 **********************************************************************************************************************/

#define RAA271082_VIN1_UV_THRESH_OPT_Pos                  (0U)
#define RAA271082_VIN1_UV_THRESH_OPT_Msk                  (0x03U)

#define RAA271082_VIN1_UV_THRESH_4P5V                     (0U)
#define RAA271082_VIN1_UV_THRESH_5P0V                     (1U)
#define RAA271082_VIN1_UV_THRESH_6P5V                     (2U)
#define RAA271082_VIN1_UV_THRESH_7P0V                     (3U)

/***********************************************************************************************************************
 * VOUT voltage option registers
 **********************************************************************************************************************/

#define RAA271082_VOUT1_VOLTAGE_OPT_Pos                   (0U)
#define RAA271082_VOUT1_VOLTAGE_OPT_Msk                   (0x1FU)

#define RAA271082_VOUT2_VOLTAGE_OPT_Pos                   (0U)
#define RAA271082_VOUT2_VOLTAGE_OPT_Msk                   (0x3FU)

#define RAA271082_VOUT3_VOLTAGE_OPT_Pos                   (0U)
#define RAA271082_VOUT3_VOLTAGE_OPT_Msk                   (0x3FU)

#define RAA271082_VOUT4_VOLTAGE_OPT_Pos                   (0U)
#define RAA271082_VOUT4_VOLTAGE_OPT_Msk                   (0x0FU)

/* VOUT1 option codes */
#define RAA271082_VOUT1_OPT_3P60V_DEFAULT                 (0x00U)
#define RAA271082_VOUT1_OPT_2P80V                         (0x01U)
#define RAA271082_VOUT1_OPT_2P85V                         (0x02U)
#define RAA271082_VOUT1_OPT_2P90V                         (0x03U)
#define RAA271082_VOUT1_OPT_2P95V                         (0x04U)
#define RAA271082_VOUT1_OPT_3P00V                         (0x05U)
#define RAA271082_VOUT1_OPT_3P05V                         (0x06U)
#define RAA271082_VOUT1_OPT_3P10V                         (0x07U)
#define RAA271082_VOUT1_OPT_3P15V                         (0x08U)
#define RAA271082_VOUT1_OPT_3P20V                         (0x09U)
#define RAA271082_VOUT1_OPT_3P25V                         (0x0AU)
#define RAA271082_VOUT1_OPT_3P30V                         (0x0BU)
#define RAA271082_VOUT1_OPT_3P35V                         (0x0CU)
#define RAA271082_VOUT1_OPT_3P40V                         (0x0DU)
#define RAA271082_VOUT1_OPT_3P50V                         (0x0EU)
#define RAA271082_VOUT1_OPT_3P60V                         (0x0FU)
#define RAA271082_VOUT1_OPT_3P70V                         (0x10U)
#define RAA271082_VOUT1_OPT_3P80V                         (0x11U)
#define RAA271082_VOUT1_OPT_5P00V                         (0x12U)
#define RAA271082_VOUT1_OPT_5P05V                         (0x13U)

/* VOUT2 / VOUT3 shared option codes */
#define RAA271082_VOUT23_OPT_1P80V_DEFAULT                (0x00U)
#define RAA271082_VOUT23_OPT_0P85V                        (0x01U)
#define RAA271082_VOUT23_OPT_0P90V                        (0x02U)
#define RAA271082_VOUT23_OPT_0P95V                        (0x03U)
#define RAA271082_VOUT23_OPT_1P00V                        (0x04U)
#define RAA271082_VOUT23_OPT_1P05V                        (0x05U)
#define RAA271082_VOUT23_OPT_1P10V                        (0x06U)
#define RAA271082_VOUT23_OPT_1P15V                        (0x07U)
#define RAA271082_VOUT23_OPT_1P20V                        (0x08U)
#define RAA271082_VOUT23_OPT_1P25V                        (0x09U)
#define RAA271082_VOUT23_OPT_1P30V                        (0x0AU)
#define RAA271082_VOUT23_OPT_1P35V                        (0x0BU)
#define RAA271082_VOUT23_OPT_1P40V                        (0x0CU)
#define RAA271082_VOUT23_OPT_1P45V                        (0x0DU)
#define RAA271082_VOUT23_OPT_1P50V                        (0x0EU)
#define RAA271082_VOUT23_OPT_1P55V                        (0x0FU)
#define RAA271082_VOUT23_OPT_1P60V                        (0x10U)
#define RAA271082_VOUT23_OPT_1P65V                        (0x11U)
#define RAA271082_VOUT23_OPT_1P70V                        (0x12U)
#define RAA271082_VOUT23_OPT_1P75V                        (0x13U)
#define RAA271082_VOUT23_OPT_1P80V                        (0x14U)
#define RAA271082_VOUT23_OPT_1P85V                        (0x15U)
#define RAA271082_VOUT23_OPT_1P90V                        (0x16U)
#define RAA271082_VOUT23_OPT_1P95V                        (0x17U)
#define RAA271082_VOUT23_OPT_2P00V                        (0x18U)
#define RAA271082_VOUT23_OPT_2P05V                        (0x19U)
#define RAA271082_VOUT23_OPT_2P10V                        (0x1AU)
#define RAA271082_VOUT23_OPT_2P20V                        (0x1BU)
#define RAA271082_VOUT23_OPT_2P30V                        (0x1CU)
#define RAA271082_VOUT23_OPT_2P40V                        (0x1DU)
#define RAA271082_VOUT23_OPT_2P45V                        (0x1EU)
#define RAA271082_VOUT23_OPT_2P50V                        (0x1FU)
#define RAA271082_VOUT23_OPT_2P55V                        (0x20U)
#define RAA271082_VOUT23_OPT_2P80V                        (0x21U)
#define RAA271082_VOUT23_OPT_3P30V                        (0x22U)

/* VOUT4 / LDO4 option codes */
#define RAA271082_VOUT4_OPT_3P30V_DEFAULT                 (0x00U)
#define RAA271082_VOUT4_OPT_2P70V                         (0x01U)
#define RAA271082_VOUT4_OPT_2P75V                         (0x02U)
#define RAA271082_VOUT4_OPT_2P80V                         (0x03U)
#define RAA271082_VOUT4_OPT_2P85V                         (0x04U)
#define RAA271082_VOUT4_OPT_2P90V                         (0x05U)
#define RAA271082_VOUT4_OPT_2P95V                         (0x06U)
#define RAA271082_VOUT4_OPT_3P00V                         (0x07U)
#define RAA271082_VOUT4_OPT_3P10V                         (0x08U)
#define RAA271082_VOUT4_OPT_3P20V                         (0x09U)
#define RAA271082_VOUT4_OPT_3P25V                         (0x0AU)
#define RAA271082_VOUT4_OPT_3P30V                         (0x0BU)
#define RAA271082_VOUT4_OPT_3P35V                         (0x0CU)
#define RAA271082_VOUT4_OPT_3P40V                         (0x0DU)

/***********************************************************************************************************************
 * VOUT threshold option registers - 0x72, 0x74, 0x76, 0x78
 **********************************************************************************************************************/

#define RAA271082_VOUT_THRESH_UV_Pos                      (4U)
#define RAA271082_VOUT_THRESH_UV_Msk                      (0x30U)
#define RAA271082_VOUT_THRESH_OV_Pos                      (0U)
#define RAA271082_VOUT_THRESH_OV_Msk                      (0x03U)

#define RAA271082_VOUT_UV_THRESH_MINUS_4_PERCENT          (0U)
#define RAA271082_VOUT_UV_THRESH_MINUS_6_PERCENT          (1U)
#define RAA271082_VOUT_UV_THRESH_MINUS_8_PERCENT          (2U)
#define RAA271082_VOUT_UV_THRESH_MINUS_12_PERCENT         (3U)

#define RAA271082_VOUT_OV_THRESH_PLUS_4_PERCENT           (0U)
#define RAA271082_VOUT_OV_THRESH_PLUS_6_PERCENT           (1U)
#define RAA271082_VOUT_OV_THRESH_PLUS_8_PERCENT           (2U)
#define RAA271082_VOUT_OV_THRESH_PLUS_12_PERCENT          (3U)

#define RAA271082_VOUT1_THRESH_UV_Pos                     RAA271082_VOUT_THRESH_UV_Pos
#define RAA271082_VOUT1_THRESH_UV_Msk                     RAA271082_VOUT_THRESH_UV_Msk
#define RAA271082_VOUT1_THRESH_OV_Pos                     RAA271082_VOUT_THRESH_OV_Pos
#define RAA271082_VOUT1_THRESH_OV_Msk                     RAA271082_VOUT_THRESH_OV_Msk

#define RAA271082_VOUT2_THRESH_UV_Pos                     RAA271082_VOUT_THRESH_UV_Pos
#define RAA271082_VOUT2_THRESH_UV_Msk                     RAA271082_VOUT_THRESH_UV_Msk
#define RAA271082_VOUT2_THRESH_OV_Pos                     RAA271082_VOUT_THRESH_OV_Pos
#define RAA271082_VOUT2_THRESH_OV_Msk                     RAA271082_VOUT_THRESH_OV_Msk

#define RAA271082_VOUT3_THRESH_UV_Pos                     RAA271082_VOUT_THRESH_UV_Pos
#define RAA271082_VOUT3_THRESH_UV_Msk                     RAA271082_VOUT_THRESH_UV_Msk
#define RAA271082_VOUT3_THRESH_OV_Pos                     RAA271082_VOUT_THRESH_OV_Pos
#define RAA271082_VOUT3_THRESH_OV_Msk                     RAA271082_VOUT_THRESH_OV_Msk

#define RAA271082_VOUT4_THRESH_UV_Pos                     RAA271082_VOUT_THRESH_UV_Pos
#define RAA271082_VOUT4_THRESH_UV_Msk                     RAA271082_VOUT_THRESH_UV_Msk
#define RAA271082_VOUT4_THRESH_OV_Pos                     RAA271082_VOUT_THRESH_OV_Pos
#define RAA271082_VOUT4_THRESH_OV_Msk                     RAA271082_VOUT_THRESH_OV_Msk

/***********************************************************************************************************************
 * SEQUENCE_OPT - 0x79
 **********************************************************************************************************************/

#define RAA271082_SEQUENCE_OPT_SEQ_Pos                    (7U)
#define RAA271082_SEQUENCE_OPT_SEQ_Msk                    (0x80U)
#define RAA271082_SEQUENCE_OPT_TOFF_DELAY_Pos             (3U)
#define RAA271082_SEQUENCE_OPT_TOFF_DELAY_Msk             (0x38U)
#define RAA271082_SEQUENCE_OPT_TON_DELAY_Pos              (0U)
#define RAA271082_SEQUENCE_OPT_TON_DELAY_Msk              (0x07U)

#define RAA271082_SEQUENCE_BUCK1_BUCK2_BUCK3_LDO4         (0U)
#define RAA271082_SEQUENCE_BUCK1_LDO4_BUCK2_BUCK3         (1U)

#define RAA271082_SEQUENCE_DELAY_0MS                      (0U)
#define RAA271082_SEQUENCE_DELAY_0P5MS                    (1U)
#define RAA271082_SEQUENCE_DELAY_1MS                      (2U)
#define RAA271082_SEQUENCE_DELAY_2MS                      (3U)
#define RAA271082_SEQUENCE_DELAY_4MS                      (4U)
#define RAA271082_SEQUENCE_DELAY_8MS                      (5U)
#define RAA271082_SEQUENCE_DELAY_16MS                     (6U)
#define RAA271082_SEQUENCE_DELAY_32MS                     (7U)

/***********************************************************************************************************************
 * SS_OPT - 0x7A
 **********************************************************************************************************************/

#define RAA271082_SS_OPT_ALGORITHM_Pos                    (0U)
#define RAA271082_SS_OPT_ALGORITHM_Msk                    (0x07U)

#define RAA271082_SS_ALGORITHM_DISABLED                   (0U)
#define RAA271082_SS_ALGORITHM_TWO_SLOPE_9P13KHZ          (1U)
#define RAA271082_SS_ALGORITHM_PR_RANDOM_1_TO_8           (2U)
#define RAA271082_SS_ALGORITHM_PR_RANDOM_4_TO_32          (3U)
#define RAA271082_SS_ALGORITHM_TRIANGULAR_8P85KHZ         (4U)
#define RAA271082_SS_ALGORITHM_FIXED_DWELL_4              (5U)
#define RAA271082_SS_ALGORITHM_FIXED_DWELL_8              (6U)
#define RAA271082_SS_ALGORITHM_FIXED_DWELL_24             (7U)

/***********************************************************************************************************************
 * MISC1_OPT - 0x7B
 **********************************************************************************************************************/

#define RAA271082_MISC1_OPT_HICN_LAT_Pos                  (6U)
#define RAA271082_MISC1_OPT_HICN_LAT_Msk                  (0xC0U)
#define RAA271082_MISC1_OPT_EN_UV_PREFILT_Pos             (4U)
#define RAA271082_MISC1_OPT_EN_UV_PREFILT_Msk             (0x30U)
#define RAA271082_MISC1_OPT_DIS_PD_LDO4_Pos               (3U)
#define RAA271082_MISC1_OPT_DIS_PD_LDO4_Msk               (0x08U)
#define RAA271082_MISC1_OPT_DIS_PD_BUCK3_Pos              (2U)
#define RAA271082_MISC1_OPT_DIS_PD_BUCK3_Msk              (0x04U)
#define RAA271082_MISC1_OPT_DIS_PD_BUCK2_Pos              (1U)
#define RAA271082_MISC1_OPT_DIS_PD_BUCK2_Msk              (0x02U)
#define RAA271082_MISC1_OPT_PHASE180_BUCK3_Pos            (0U)
#define RAA271082_MISC1_OPT_PHASE180_BUCK3_Msk            (0x01U)

#define RAA271082_FAULT_RESP_HICCUP_INDEFINITE            (0U)
#define RAA271082_FAULT_RESP_HICCUP_5_THEN_LATCHOFF       (1U)
#define RAA271082_FAULT_RESP_HICCUP_10_THEN_LATCHOFF      (2U)
#define RAA271082_FAULT_RESP_LATCHOFF                     (3U)

#define RAA271082_UV_PREFILT_NONE                         (0U)
#define RAA271082_UV_PREFILT_10US                         (1U)
#define RAA271082_UV_PREFILT_25US                         (2U)
#define RAA271082_UV_PREFILT_45US                         (3U)

/***********************************************************************************************************************
 * MISC2_OPT - 0x7C
 **********************************************************************************************************************/

#define RAA271082_MISC2_OPT_I2C_ADDR_Pos                  (7U)
#define RAA271082_MISC2_OPT_I2C_ADDR_Msk                  (0x80U)
#define RAA271082_MISC2_OPT_EN_MANUAL_Pos                 (6U)
#define RAA271082_MISC2_OPT_EN_MANUAL_Msk                 (0x40U)
#define RAA271082_MISC2_OPT_EN_UVOV_PGFILT_Pos            (5U)
#define RAA271082_MISC2_OPT_EN_UVOV_PGFILT_Msk            (0x20U)
#define RAA271082_MISC2_OPT_USE_I2C_CRC_Pos               (4U)
#define RAA271082_MISC2_OPT_USE_I2C_CRC_Msk               (0x10U)
#define RAA271082_MISC2_OPT_SHORT_FAULT_WAIT_Pos          (3U)
#define RAA271082_MISC2_OPT_SHORT_FAULT_WAIT_Msk          (0x08U)
#define RAA271082_MISC2_OPT_NOC_LIM_HIGH_Pos              (2U)
#define RAA271082_MISC2_OPT_NOC_LIM_HIGH_Msk              (0x04U)
#define RAA271082_MISC2_OPT_OC1_LIM_HIGH_Pos              (1U)
#define RAA271082_MISC2_OPT_OC1_LIM_HIGH_Msk              (0x02U)
#define RAA271082_MISC2_OPT_OC1_LIM_LOW_Pos               (0U)
#define RAA271082_MISC2_OPT_OC1_LIM_LOW_Msk               (0x01U)
#define RAA271082_MISC2_OPT_OC1_LIM_Msk                   (0x03U)

#define RAA271082_I2C_ADDRESS_DEFAULT                     (0x4DU)
#define RAA271082_I2C_ADDRESS_ALT                         (0x4EU)

#define RAA271082_BUCK1_OC1_LIMIT_1P50A                   (0U)
#define RAA271082_BUCK1_OC1_LIMIT_1P20A                   (1U)
#define RAA271082_BUCK1_OC1_LIMIT_1P75A                   (2U)

/***********************************************************************************************************************
 * MISC3_OPT - 0x7D
 **********************************************************************************************************************/

#define RAA271082_MISC3_OPT_LVBOC_BUCK3_Pos               (6U)
#define RAA271082_MISC3_OPT_LVBOC_BUCK3_Msk               (0xC0U)
#define RAA271082_MISC3_OPT_LVBOC_BUCK2_Pos               (4U)
#define RAA271082_MISC3_OPT_LVBOC_BUCK2_Msk               (0x30U)
#define RAA271082_MISC3_OPT_PG_RSTB_Pos                   (0U)
#define RAA271082_MISC3_OPT_PG_RSTB_Msk                   (0x03U)

#define RAA271082_LV_BUCK_OC_LIMIT_1P20A                  (0U)
#define RAA271082_LV_BUCK_OC_LIMIT_0P96A                  (2U)
#define RAA271082_LV_BUCK_OC_LIMIT_1P56A                  (3U)

/***********************************************************************************************************************
 * TRIM_CRC_LOW / HIGH - 0x7E / 0x7F
 **********************************************************************************************************************/

#define RAA271082_TRIM_CRC_LOW_BIT_Pos                    (7U)
#define RAA271082_TRIM_CRC_LOW_BIT_Msk                    (0x80U)
#define RAA271082_TRIM_CRC_HIGH_BITS_Pos                  (0U)
#define RAA271082_TRIM_CRC_HIGH_BITS_Msk                  (0xFFU)

/***********************************************************************************************************************
 * FLT_STATUS_1 - 0x80
 **********************************************************************************************************************/

#define RAA271082_FLT_STATUS_1_OT_FAULT_Pos               (7U)
#define RAA271082_FLT_STATUS_1_OT_FAULT_Msk               (0x80U)
#define RAA271082_FLT_STATUS_1_BUCK1_SEVERE_UV_Pos        (6U)
#define RAA271082_FLT_STATUS_1_BUCK1_SEVERE_UV_Msk        (0x40U)
#define RAA271082_FLT_STATUS_1_BUCK1_SEVERE_OV_Pos        (5U)
#define RAA271082_FLT_STATUS_1_BUCK1_SEVERE_OV_Msk        (0x20U)
#define RAA271082_FLT_STATUS_1_BUCK1_NOC_Pos              (4U)
#define RAA271082_FLT_STATUS_1_BUCK1_NOC_Msk              (0x10U)
#define RAA271082_FLT_STATUS_1_BUCK1_OC2_Pos              (3U)
#define RAA271082_FLT_STATUS_1_BUCK1_OC2_Msk              (0x08U)
#define RAA271082_FLT_STATUS_1_BUCK1_OC1_Pos              (2U)
#define RAA271082_FLT_STATUS_1_BUCK1_OC1_Msk              (0x04U)
#define RAA271082_FLT_STATUS_1_BUCK1_OV_Pos               (1U)
#define RAA271082_FLT_STATUS_1_BUCK1_OV_Msk               (0x02U)
#define RAA271082_FLT_STATUS_1_BUCK1_UV_Pos               (0U)
#define RAA271082_FLT_STATUS_1_BUCK1_UV_Msk               (0x01U)

/***********************************************************************************************************************
 * FLT_STATUS_2 - 0x81
 **********************************************************************************************************************/

#define RAA271082_FLT_STATUS_2_BUCK3_NOC_Pos              (7U)
#define RAA271082_FLT_STATUS_2_BUCK3_NOC_Msk              (0x80U)
#define RAA271082_FLT_STATUS_2_BUCK3_OC_Pos               (6U)
#define RAA271082_FLT_STATUS_2_BUCK3_OC_Msk               (0x40U)
#define RAA271082_FLT_STATUS_2_BUCK3_OV_Pos               (5U)
#define RAA271082_FLT_STATUS_2_BUCK3_OV_Msk               (0x20U)
#define RAA271082_FLT_STATUS_2_BUCK3_UV_Pos               (4U)
#define RAA271082_FLT_STATUS_2_BUCK3_UV_Msk               (0x10U)
#define RAA271082_FLT_STATUS_2_BUCK2_NOC_Pos              (3U)
#define RAA271082_FLT_STATUS_2_BUCK2_NOC_Msk              (0x08U)
#define RAA271082_FLT_STATUS_2_BUCK2_OC_Pos               (2U)
#define RAA271082_FLT_STATUS_2_BUCK2_OC_Msk               (0x04U)
#define RAA271082_FLT_STATUS_2_BUCK2_OV_Pos               (1U)
#define RAA271082_FLT_STATUS_2_BUCK2_OV_Msk               (0x02U)
#define RAA271082_FLT_STATUS_2_BUCK2_UV_Pos               (0U)
#define RAA271082_FLT_STATUS_2_BUCK2_UV_Msk               (0x01U)

/***********************************************************************************************************************
 * FLT_STATUS_3 - 0x82
 **********************************************************************************************************************/

#define RAA271082_FLT_STATUS_3_BIST_FAIL_Pos              (3U)
#define RAA271082_FLT_STATUS_3_BIST_FAIL_Msk              (0x08U)
#define RAA271082_FLT_STATUS_3_LDO4_OC_Pos                (2U)
#define RAA271082_FLT_STATUS_3_LDO4_OC_Msk                (0x04U)
#define RAA271082_FLT_STATUS_3_LDO4_OV_Pos                (1U)
#define RAA271082_FLT_STATUS_3_LDO4_OV_Msk                (0x02U)
#define RAA271082_FLT_STATUS_3_LDO4_UV_Pos                (0U)
#define RAA271082_FLT_STATUS_3_LDO4_UV_Msk                (0x01U)

/***********************************************************************************************************************
 * FLT_STATUS_4 - 0x83
 **********************************************************************************************************************/

#define RAA271082_FLT_STATUS_4_VDAC21_GT90_Pos            (7U)
#define RAA271082_FLT_STATUS_4_VDAC21_GT90_Msk            (0x80U)
#define RAA271082_FLT_STATUS_4_VDAC12_GT90_Pos            (6U)
#define RAA271082_FLT_STATUS_4_VDAC12_GT90_Msk            (0x40U)
#define RAA271082_FLT_STATUS_4_I2C_CRC_Pos                (5U)
#define RAA271082_FLT_STATUS_4_I2C_CRC_Msk                (0x20U)
#define RAA271082_FLT_STATUS_4_CRC_RECHECK_Pos            (4U)
#define RAA271082_FLT_STATUS_4_CRC_RECHECK_Msk            (0x10U)
#define RAA271082_FLT_STATUS_4_SEQ_Pos                    (3U)
#define RAA271082_FLT_STATUS_4_SEQ_Msk                    (0x08U)
#define RAA271082_FLT_STATUS_4_WDT_RESTART_Pos            (2U)
#define RAA271082_FLT_STATUS_4_WDT_RESTART_Msk            (0x04U)
#define RAA271082_FLT_STATUS_4_WDT_SLOW_Pos               (1U)
#define RAA271082_FLT_STATUS_4_WDT_SLOW_Msk               (0x02U)
#define RAA271082_FLT_STATUS_4_WDT_FAST_Pos               (0U)
#define RAA271082_FLT_STATUS_4_WDT_FAST_Msk               (0x01U)

/***********************************************************************************************************************
 * FLT_LATCHOFF_RESTART - 0x84
 **********************************************************************************************************************/

#define RAA271082_FLT_LATCHOFF_RESTART_LO_FLT_LV_Pos      (4U)
#define RAA271082_FLT_LATCHOFF_RESTART_LO_FLT_LV_Msk      (0x10U)
#define RAA271082_FLT_LATCHOFF_RESTART_LO_FLT_HV_Pos      (0U)
#define RAA271082_FLT_LATCHOFF_RESTART_LO_FLT_HV_Msk      (0x01U)

/***********************************************************************************************************************
 * FLT_RESP_MASK1 - 0x85
 **********************************************************************************************************************/

#define RAA271082_FLT_RESP_MASK1_BUCK1_SEVERE_UV_Pos      (6U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_SEVERE_UV_Msk      (0x40U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_SEVERE_OV_Pos      (5U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_SEVERE_OV_Msk      (0x20U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_NOC_Pos            (4U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_NOC_Msk            (0x10U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_OC2_Pos            (3U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_OC2_Msk            (0x08U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_OC1_Pos            (2U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_OC1_Msk            (0x04U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_OV_Pos             (1U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_OV_Msk             (0x02U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_UV_Pos             (0U)
#define RAA271082_FLT_RESP_MASK1_BUCK1_UV_Msk             (0x01U)

/***********************************************************************************************************************
 * FLT_RESP_MASK2 - 0x86
 **********************************************************************************************************************/

#define RAA271082_FLT_RESP_MASK2_BUCK3_NOC_Pos            (7U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_NOC_Msk            (0x80U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_OC_Pos             (6U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_OC_Msk             (0x40U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_OV_Pos             (5U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_OV_Msk             (0x20U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_UV_Pos             (4U)
#define RAA271082_FLT_RESP_MASK2_BUCK3_UV_Msk             (0x10U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_NOC_Pos            (3U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_NOC_Msk            (0x08U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_OC_Pos             (2U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_OC_Msk             (0x04U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_OV_Pos             (1U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_OV_Msk             (0x02U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_UV_Pos             (0U)
#define RAA271082_FLT_RESP_MASK2_BUCK2_UV_Msk             (0x01U)

/***********************************************************************************************************************
 * FLT_RESP_MASK3 - 0x87
 **********************************************************************************************************************/

#define RAA271082_FLT_RESP_MASK3_LDO4_OC_Pos              (2U)
#define RAA271082_FLT_RESP_MASK3_LDO4_OC_Msk              (0x04U)
#define RAA271082_FLT_RESP_MASK3_LDO4_OV_Pos              (1U)
#define RAA271082_FLT_RESP_MASK3_LDO4_OV_Msk              (0x02U)
#define RAA271082_FLT_RESP_MASK3_LDO4_UV_Pos              (0U)
#define RAA271082_FLT_RESP_MASK3_LDO4_UV_Msk              (0x01U)

/***********************************************************************************************************************
 * FLT_GPIO_EN1 - 0x8A
 **********************************************************************************************************************/

#define RAA271082_FLT_GPIO_EN1_OT_FAULT_Pos               (7U)
#define RAA271082_FLT_GPIO_EN1_OT_FAULT_Msk               (0x80U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_SEVERE_UV_Pos        (6U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_SEVERE_UV_Msk        (0x40U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_SEVERE_OV_Pos        (5U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_SEVERE_OV_Msk        (0x20U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_NOC_Pos              (4U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_NOC_Msk              (0x10U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_OC2_Pos              (3U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_OC2_Msk              (0x08U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_OC1_Pos              (2U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_OC1_Msk              (0x04U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_OV_Pos               (1U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_OV_Msk               (0x02U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_UV_Pos               (0U)
#define RAA271082_FLT_GPIO_EN1_BUCK1_UV_Msk               (0x01U)

/***********************************************************************************************************************
 * FLT_GPIO_EN2 - 0x8B
 **********************************************************************************************************************/

#define RAA271082_FLT_GPIO_EN2_BUCK3_NOC_Pos              (7U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_NOC_Msk              (0x80U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_OC_Pos               (6U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_OC_Msk               (0x40U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_OV_Pos               (5U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_OV_Msk               (0x20U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_UV_Pos               (4U)
#define RAA271082_FLT_GPIO_EN2_BUCK3_UV_Msk               (0x10U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_NOC_Pos              (3U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_NOC_Msk              (0x08U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_OC_Pos               (2U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_OC_Msk               (0x04U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_OV_Pos               (1U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_OV_Msk               (0x02U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_UV_Pos               (0U)
#define RAA271082_FLT_GPIO_EN2_BUCK2_UV_Msk               (0x01U)

/***********************************************************************************************************************
 * FLT_GPIO_EN3 - 0x8C
 **********************************************************************************************************************/

#define RAA271082_FLT_GPIO_EN3_I2C_CRC_Pos                (7U)
#define RAA271082_FLT_GPIO_EN3_I2C_CRC_Msk                (0x80U)
#define RAA271082_FLT_GPIO_EN3_WDT_RESTART_Pos            (6U)
#define RAA271082_FLT_GPIO_EN3_WDT_RESTART_Msk            (0x40U)
#define RAA271082_FLT_GPIO_EN3_WDT_SLOW_Pos               (5U)
#define RAA271082_FLT_GPIO_EN3_WDT_SLOW_Msk               (0x20U)
#define RAA271082_FLT_GPIO_EN3_WDT_FAST_Pos               (4U)
#define RAA271082_FLT_GPIO_EN3_WDT_FAST_Msk               (0x10U)
#define RAA271082_FLT_GPIO_EN3_CRC_RECHECK_Pos            (3U)
#define RAA271082_FLT_GPIO_EN3_CRC_RECHECK_Msk            (0x08U)
#define RAA271082_FLT_GPIO_EN3_LDO4_OC_Pos                (2U)
#define RAA271082_FLT_GPIO_EN3_LDO4_OC_Msk                (0x04U)
#define RAA271082_FLT_GPIO_EN3_LDO4_OV_Pos                (1U)
#define RAA271082_FLT_GPIO_EN3_LDO4_OV_Msk                (0x02U)
#define RAA271082_FLT_GPIO_EN3_LDO4_UV_Pos                (0U)
#define RAA271082_FLT_GPIO_EN3_LDO4_UV_Msk                (0x01U)

/***********************************************************************************************************************
 * FLT_RSTB_EN - 0x8D
 **********************************************************************************************************************/

#define RAA271082_FLT_RSTB_EN_SEQ_FAULT_Pos               (3U)
#define RAA271082_FLT_RSTB_EN_SEQ_FAULT_Msk               (0x08U)
#define RAA271082_FLT_RSTB_EN_WDT_RESTART_Pos             (2U)
#define RAA271082_FLT_RSTB_EN_WDT_RESTART_Msk             (0x04U)
#define RAA271082_FLT_RSTB_EN_WDT_SLOW_Pos                (1U)
#define RAA271082_FLT_RSTB_EN_WDT_SLOW_Msk                (0x02U)
#define RAA271082_FLT_RSTB_EN_WDT_FAST_Pos                (0U)
#define RAA271082_FLT_RSTB_EN_WDT_FAST_Msk                (0x01U)

/***********************************************************************************************************************
 * WWDT_CFG - 0xA0
 **********************************************************************************************************************/

#define RAA271082_WWDT_CFG_WWDT_ENABLE_Pos                (7U)
#define RAA271082_WWDT_CFG_WWDT_ENABLE_Msk                (0x80U)
#define RAA271082_WWDT_CFG_WWDT_REG_DIS_Pos               (4U)
#define RAA271082_WWDT_CFG_WWDT_REG_DIS_Msk               (0x70U)
#define RAA271082_WWDT_CFG_WWDT_REG_DIS_SEL_Pos           (3U)
#define RAA271082_WWDT_CFG_WWDT_REG_DIS_SEL_Msk           (0x08U)
#define RAA271082_WWDT_CFG_WWDT_LOCKOUT_Pos               (2U)
#define RAA271082_WWDT_CFG_WWDT_LOCKOUT_Msk               (0x04U)
#define RAA271082_WWDT_CFG_KICK_SELECT_Pos                (0U)
#define RAA271082_WWDT_CFG_KICK_SELECT_Msk                (0x03U)

#define RAA271082_WWDT_REG_DIS_RESTART_FAULT_Msk          (0x40U)
#define RAA271082_WWDT_REG_DIS_SLOW_FAULT_Msk             (0x20U)
#define RAA271082_WWDT_REG_DIS_FAST_FAULT_Msk             (0x10U)

#define RAA271082_WWDT_KICK_SELECT_GPIO_NEG_OR_I2C        (0U)
#define RAA271082_WWDT_KICK_SELECT_GPIO_POS_OR_I2C_1      (1U)
#define RAA271082_WWDT_KICK_SELECT_GPIO_POS_OR_I2C_2      (2U)
#define RAA271082_WWDT_KICK_SELECT_I2C_ONLY               (3U)

/***********************************************************************************************************************
 * WWDT_ULW - 0xA1
 **********************************************************************************************************************/

#define RAA271082_WWDT_ULW_ULTICK_Pos                     (4U)
#define RAA271082_WWDT_ULW_ULTICK_Msk                     (0x70U)
#define RAA271082_WWDT_ULW_ULCNT_Pos                      (0U)
#define RAA271082_WWDT_ULW_ULCNT_Msk                      (0x0FU)

/***********************************************************************************************************************
 * WWDT_LLW - 0xA2
 **********************************************************************************************************************/

#define RAA271082_WWDT_LLW_LLTICK_Pos                     (4U)
#define RAA271082_WWDT_LLW_LLTICK_Msk                     (0x70U)
#define RAA271082_WWDT_LLW_LLCNT_Pos                      (0U)
#define RAA271082_WWDT_LLW_LLCNT_Msk                      (0x0FU)

/* WWDT tick selections */
#define RAA271082_WWDT_TICK_DISABLED_0                    (0U)
#define RAA271082_WWDT_TICK_10US                          (1U)
#define RAA271082_WWDT_TICK_100US                         (2U)
#define RAA271082_WWDT_TICK_1MS                           (3U)
#define RAA271082_WWDT_TICK_10MS                          (4U)
#define RAA271082_WWDT_TICK_100MS                         (5U)
#define RAA271082_WWDT_TICK_1S                            (6U)
#define RAA271082_WWDT_TICK_DISABLED_7                    (7U)

/***********************************************************************************************************************
 * KICK_REG - 0xA3
 **********************************************************************************************************************/

#define RAA271082_KICK_REG_KICK_Pos                       (0U)
#define RAA271082_KICK_REG_KICK_Msk                       (0xFFU)
#define RAA271082_WWDT_KICK_VALUE                         (0x2AU)

/***********************************************************************************************************************
 * GPIO_CTRL - 0xA4
 **********************************************************************************************************************/

#define RAA271082_GPIO_CTRL_GPIO_IN_Pos                   (7U)
#define RAA271082_GPIO_CTRL_GPIO_IN_Msk                   (0x80U)
#define RAA271082_GPIO_CTRL_GPIO_OUT_Pos                  (6U)
#define RAA271082_GPIO_CTRL_GPIO_OUT_Msk                  (0x40U)
#define RAA271082_GPIO_CTRL_GPIO_DOUT_Pos                 (4U)
#define RAA271082_GPIO_CTRL_GPIO_DOUT_Msk                 (0x10U)
#define RAA271082_GPIO_CTRL_GPIO_DIR_Pos                  (2U)
#define RAA271082_GPIO_CTRL_GPIO_DIR_Msk                  (0x04U)
#define RAA271082_GPIO_CTRL_GPIO_OUT_SEL_Pos              (0U)
#define RAA271082_GPIO_CTRL_GPIO_OUT_SEL_Msk              (0x03U)

#define RAA271082_GPIO_DIR_OPEN_DRAIN_OUTPUT              (0U)
#define RAA271082_GPIO_DIR_INPUT                          (1U)

#define RAA271082_GPIO_OUT_SEL_INIT_STATUS                (0U)
#define RAA271082_GPIO_OUT_SEL_FAULT_GPIO_ENABLE          (1U)
#define RAA271082_GPIO_OUT_SEL_DIRECT_GPIO_DOUT           (2U)
#define RAA271082_GPIO_OUT_SEL_SYNC_2P2MHZ                (3U)

/***********************************************************************************************************************
 * RSTB_CTRL - 0xA5
 **********************************************************************************************************************/

#define RAA271082_RSTB_CTRL_RSTB_OUT_Pos                  (6U)
#define RAA271082_RSTB_CTRL_RSTB_OUT_Msk                  (0x40U)
#define RAA271082_RSTB_CTRL_RSTB_GEN_PULSE_Pos            (3U)
#define RAA271082_RSTB_CTRL_RSTB_GEN_PULSE_Msk            (0x08U)

/***********************************************************************************************************************
 * CRC_RESULT_LO_BIT / CRC_RESULT_HI_BITS - 0xB6 / 0xB7
 **********************************************************************************************************************/

#define RAA271082_CRC_RESULT_LO_BIT_Pos                   (7U)
#define RAA271082_CRC_RESULT_LO_BIT_Msk                   (0x80U)
#define RAA271082_CRC_RESULT_HI_BITS_Pos                  (0U)
#define RAA271082_CRC_RESULT_HI_BITS_Msk                  (0xFFU)

/***********************************************************************************************************************
 * TRIM_MISC - 0xFE
 **********************************************************************************************************************/

#define RAA271082_TRIM_MISC_LDO_SS_Pos                    (4U)
#define RAA271082_TRIM_MISC_LDO_SS_Msk                    (0x30U)
#define RAA271082_TRIM_MISC_HV_SS_Pos                     (2U)
#define RAA271082_TRIM_MISC_HV_SS_Msk                     (0x0CU)
#define RAA271082_TRIM_MISC_LV_SS_Pos                     (0U)
#define RAA271082_TRIM_MISC_LV_SS_Msk                     (0x03U)

#define RAA271082_SOFT_START_20US_PER_STEP                (0U)
#define RAA271082_SOFT_START_40US_PER_STEP                (1U)
#define RAA271082_SOFT_START_100US_PER_STEP               (2U)
#define RAA271082_SOFT_START_10US_PER_STEP                (3U)

/***********************************************************************************************************************
 * Convenience masks / aliases
 **********************************************************************************************************************/

/* PGOOD mask */
#define RAA271082_BUCK_LDO_STATUS1_PGOOD_ALL_Msk  \
    (RAA271082_BUCK_LDO_STATUS1_BUCK1_PGOOD_Msk | \
     RAA271082_BUCK_LDO_STATUS1_BUCK2_PGOOD_Msk | \
     RAA271082_BUCK_LDO_STATUS1_BUCK3_PGOOD_Msk | \
     RAA271082_BUCK_LDO_STATUS1_LDO4_PGOOD_Msk)

/* Enabled mask */
#define RAA271082_BUCK_LDO_STATUS1_ENABLED_ALL_Msk  \
    (RAA271082_BUCK_LDO_STATUS1_BUCK1_ENABLED_Msk | \
     RAA271082_BUCK_LDO_STATUS1_BUCK2_ENABLED_Msk | \
     RAA271082_BUCK_LDO_STATUS1_BUCK3_ENABLED_Msk | \
     RAA271082_BUCK_LDO_STATUS1_LDO4_ENABLED_Msk)

/* BUCK/LDO enable all */
#define RAA271082_BUCK_LDO_EN_ALL_OUTPUTS_Msk \
    (RAA271082_BUCK_LDO_EN_REG_BUCK1_EN_Msk | \
     RAA271082_BUCK_LDO_EN_REG_BUCK2_EN_Msk | \
     RAA271082_BUCK_LDO_EN_REG_BUCK3_EN_Msk | \
     RAA271082_BUCK_LDO_EN_REG_LDO4_EN_Msk)

/* Fault status masks */
#define RAA271082_FLT_STATUS_1_BUCK1_ALL_Msk      \
    (RAA271082_FLT_STATUS_1_BUCK1_UV_Msk |        \
     RAA271082_FLT_STATUS_1_BUCK1_OV_Msk |        \
     RAA271082_FLT_STATUS_1_BUCK1_OC1_Msk |       \
     RAA271082_FLT_STATUS_1_BUCK1_OC2_Msk |       \
     RAA271082_FLT_STATUS_1_BUCK1_NOC_Msk |       \
     RAA271082_FLT_STATUS_1_BUCK1_SEVERE_OV_Msk | \
     RAA271082_FLT_STATUS_1_BUCK1_SEVERE_UV_Msk)

#define RAA271082_FLT_STATUS_2_BUCK2_ALL_Msk \
    (RAA271082_FLT_STATUS_2_BUCK2_UV_Msk |   \
     RAA271082_FLT_STATUS_2_BUCK2_OV_Msk |   \
     RAA271082_FLT_STATUS_2_BUCK2_OC_Msk |   \
     RAA271082_FLT_STATUS_2_BUCK2_NOC_Msk)

#define RAA271082_FLT_STATUS_2_BUCK3_ALL_Msk \
    (RAA271082_FLT_STATUS_2_BUCK3_UV_Msk |   \
     RAA271082_FLT_STATUS_2_BUCK3_OV_Msk |   \
     RAA271082_FLT_STATUS_2_BUCK3_OC_Msk |   \
     RAA271082_FLT_STATUS_2_BUCK3_NOC_Msk)

#define RAA271082_FLT_STATUS_3_LDO4_ALL_Msk \
    (RAA271082_FLT_STATUS_3_LDO4_UV_Msk |   \
     RAA271082_FLT_STATUS_3_LDO4_OV_Msk |   \
     RAA271082_FLT_STATUS_3_LDO4_OC_Msk)

#define RAA271082_FLT_STATUS_4_WWDT_ALL_Msk \
    (RAA271082_FLT_STATUS_4_WDT_FAST_Msk |  \
     RAA271082_FLT_STATUS_4_WDT_SLOW_Msk |  \
     RAA271082_FLT_STATUS_4_WDT_RESTART_Msk)

#define RAA271082_FLT_STATUS_4_CRC_ALL_Msk    \
    (RAA271082_FLT_STATUS_4_CRC_RECHECK_Msk | \
     RAA271082_FLT_STATUS_4_I2C_CRC_Msk)

FSP_FOOTER

#endif                                 /* RM_PMIC_RAA271082_REGS_H */
