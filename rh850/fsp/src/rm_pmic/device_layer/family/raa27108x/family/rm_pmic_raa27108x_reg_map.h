/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef PMIC_RAA27108X_REG_MAP_H
#define PMIC_RAA27108X_REG_MAP_H

/* DEV_ID_LO_BYTE */
#define PMIC_RAA27108X_DEV_ID_LO_BYTE                                          0X000u
#define PMIC_RAA27108X_DEV_ID_LO_BYTE_ID_LO_BYTE_POS                           0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DEV_ID_LO_BYTE_ID_LO_BYTE_MSK                           0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* DEV_ID_HI_BYTE */
#define PMIC_RAA27108X_DEV_ID_HI_BYTE                                          0X001u
#define PMIC_RAA27108X_DEV_ID_HI_BYTE_ID_HI_BYTE_POS                           0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DEV_ID_HI_BYTE_ID_HI_BYTE_MSK                           0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* DEV_REV_LO_BYTE */
#define PMIC_RAA27108X_DEV_REV_LO_BYTE                                         0X002u
#define PMIC_RAA27108X_DEV_REV_LO_BYTE_REV_LO_BYTE_POS                         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DEV_REV_LO_BYTE_REV_LO_BYTE_MSK                         0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* DEV_REV_HI_BYTE */
#define PMIC_RAA27108X_DEV_REV_HI_BYTE                                         0X003u
#define PMIC_RAA27108X_DEV_REV_HI_BYTE_REV_HI_BYTE_POS                         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DEV_REV_HI_BYTE_REV_HI_BYTE_MSK                         0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* SEQ_STATUS */
#define PMIC_RAA27108X_SEQ_STATUS                                              0X004u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO4_ENABLED_POS                             5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO4_ENABLED_MSK                             0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO3_ENABLED_POS                             4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO3_ENABLED_MSK                             0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO2_ENABLED_POS                             3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO2_ENABLED_MSK                             0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO1_ENABLED_POS                             2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_LDO1_ENABLED_MSK                             0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_DCDC2_ENABLED_POS                            1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_DCDC2_ENABLED_MSK                            0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_DCDC1_ENABLED_POS                            0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEQ_STATUS_DCDC1_ENABLED_MSK                            0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* PG_STATUS */
#define PMIC_RAA27108X_PG_STATUS                                               0X005u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO0_PG_POS                                   6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO0_PG_MSK                                   0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO4_PG_POS                                   5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO4_PG_MSK                                   0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO3_PG_POS                                   4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO3_PG_MSK                                   0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO2_PG_POS                                   3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO2_PG_MSK                                   0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO1_PG_POS                                   2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_LDO1_PG_MSK                                   0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_DCDC2_PG_POS                                  1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_DCDC2_PG_MSK                                  0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_DCDC1_PG_POS                                  0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PG_STATUS_DCDC1_PG_MSK                                  0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* DCDC_STATE */
#define PMIC_RAA27108X_DCDC_STATE                                              0X008u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_STATE_DCDC2_STATE_POS                              2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_STATE_DCDC2_STATE_MSK                              0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_STATE_DCDC1_STATE_POS                              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_STATE_DCDC1_STATE_MSK                              0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* LDO_STATE */
#define PMIC_RAA27108X_LDO_STATE                                               0X009u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO4_STATE_POS                                6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO4_STATE_MSK                                0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO3_STATE_POS                                4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO3_STATE_MSK                                0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO2_STATE_POS                                2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO2_STATE_MSK                                0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO1_STATE_POS                                0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_STATE_LDO1_STATE_MSK                                0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* CONTROLLER_STATE */
#define PMIC_RAA27108X_CONTROLLER_STATE                                        0X00Au
#define PMIC_RAA27108X_CONTROLLER_STATE_SEQUENCER_STATE_POS                    4u
#define PMIC_RAA27108X_CONTROLLER_STATE_SEQUENCER_STATE_MSK                    0xF0u
#define PMIC_RAA27108X_CONTROLLER_STATE_INIT_STATE_POS                         0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_CONTROLLER_STATE_INIT_STATE_MSK                         0x07u /* PRQA S 1534 # Advisory R-2.5 */

/* FUSA_STATE */
#define PMIC_RAA27108X_FUSA_STATE                                              0X00Bu
#define PMIC_RAA27108X_FUSA_STATE_FUSA_EN_POS                                  4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FUSA_STATE_FUSA_EN_MSK                                  0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FUSA_STATE_FUSA_STATE_POS                               0u
#define PMIC_RAA27108X_FUSA_STATE_FUSA_STATE_MSK                               0x07u

/* OPT_SEQ_CTRL */
#define PMIC_RAA27108X_OPT_SEQ_CTRL                                            0X010u
#define PMIC_RAA27108X_OPT_SEQ_CTRL_OPT_EN_DS_SLOT_POS                         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SEQ_CTRL_OPT_EN_DS_SLOT_MSK                         0x10u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SLOT_TIME */
#define PMIC_RAA27108X_OPT_SLOT_TIME                                           0X011u
#define PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT3_TIME_POS                        4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT3_TIME_MSK                        0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT2_TIME_POS                        2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT2_TIME_MSK                        0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT1_TIME_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT1_TIME_MSK                        0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SLOT_DCDC */
#define PMIC_RAA27108X_OPT_SLOT_DCDC                                           0X012u
#define PMIC_RAA27108X_OPT_SLOT_DCDC_OPT_SLOT_DCDC2_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_DCDC_OPT_SLOT_DCDC2_MSK                        0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SLOT_LDO */
#define PMIC_RAA27108X_OPT_SLOT_LDO                                            0X013u
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO4_POS                          6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO4_MSK                          0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO3_POS                          4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO3_MSK                          0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO2_POS                          2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO2_MSK                          0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO1_POS                          0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO1_MSK                          0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_HP */
#define PMIC_RAA27108X_OPT_HP                                                  0X014u
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO4_DIS_POS                              5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO4_DIS_MSK                              0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO3_DIS_POS                              4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO3_DIS_MSK                              0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO2_DIS_POS                              3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO2_DIS_MSK                              0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO1_DIS_POS                              2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_LDO1_DIS_MSK                              0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_DCDC2_DIS_POS                             1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_HP_OPT_HP_DCDC2_DIS_MSK                             0x02u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_DS */
#define PMIC_RAA27108X_OPT_DS                                                  0X015u
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO4_DIS_POS                              5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO4_DIS_MSK                              0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO3_DIS_POS                              4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO3_DIS_MSK                              0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO2_DIS_POS                              3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO2_DIS_MSK                              0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO1_DIS_POS                              2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_LDO1_DIS_MSK                              0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_DCDC2_EN_POS                              1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DS_OPT_DS_DCDC2_EN_MSK                              0x02u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_TOFF_TIME */
#define PMIC_RAA27108X_OPT_TOFF_TIME                                           0X016u
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO4_POS                     5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO4_MSK                     0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO3_POS                     4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO3_MSK                     0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO2_POS                     3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO2_MSK                     0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO1_POS                     2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO1_MSK                     0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_DCDC2_POS                    1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_DCDC2_MSK                    0x02u  /* PRQA S 1534 # Advisory R-2.5 */

/* DCDC_CTRL */
#define PMIC_RAA27108X_DCDC_CTRL                                               0X020u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC2_STOP_POS                                3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC2_STOP_MSK                                0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC2_START_POS                               2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC2_START_MSK                               0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC1_STOP_POS                                1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC1_STOP_MSK                                0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC1_START_POS                               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DCDC_CTRL_DCDC1_START_MSK                               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* LDO_CTRL */
#define PMIC_RAA27108X_LDO_CTRL                                                0X021u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO4_STOP_POS                                  7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO4_STOP_MSK                                  0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO4_START_POS                                 6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO4_START_MSK                                 0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO3_STOP_POS                                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO3_STOP_MSK                                  0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO3_START_POS                                 4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO3_START_MSK                                 0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO2_STOP_POS                                  3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO2_STOP_MSK                                  0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO2_START_POS                                 2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO2_START_MSK                                 0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO1_STOP_POS                                  1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO1_STOP_MSK                                  0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO1_START_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_LDO_CTRL_LDO1_START_MSK                                 0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_ERRB_CTRL1 */
#define PMIC_RAA27108X_OPT_ERRB_CTRL1                                          0X030u
#define PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_POS                        6u
#define PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_MSK                        0xC0u
#define PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_POS                        0u
#define PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_MSK                        0x1Fu

/* OPT_VMONB_CTRL1 */
#define PMIC_RAA27108X_OPT_VMONB_CTRL1                                         0X031u
#define PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_RSTB_WAIT_POS                 7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_RSTB_WAIT_MSK                 0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_POS                      0u
#define PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_MSK                      0x1Fu

/* AMUX_SEL */
#define PMIC_RAA27108X_AMUX_SEL                                                0X032u
#define PMIC_RAA27108X_AMUX_SEL_AMUX_OD_SEL_POS                                7u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_AMUX_SEL_AMUX_OD_SEL_MSK                                0x80u
#define PMIC_RAA27108X_AMUX_SEL_AMUX_SEL_POS                                   0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_AMUX_SEL_AMUX_SEL_MSK                                   0x1Fu

/* ERRB_CTRL2 */
#define PMIC_RAA27108X_ERRB_CTRL2                                              0X034u
#define PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER_USED_POS                            7u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER_USED_MSK                            0x80u
#define PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_POS                                0u
#define PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_MSK                                0x1Fu

/* VMONB_CTRL2 */
#define PMIC_RAA27108X_VMONB_CTRL2                                             0X035u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER_USED_POS                          7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER_USED_MSK                          0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_POS                              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_MSK                              0x1Fu  /* PRQA S 1534 # Advisory R-2.5 */

/* WAKE_PIN_CTRL */
#define PMIC_RAA27108X_WAKE_PIN_CTRL                                           0X040u
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_LATCHED_POS                      7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_LATCHED_MSK                      0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_MODE_POS                            5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_MODE_MSK                            0x60u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_POS                              4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_MSK                              0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_LATCHED_POS                      3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_LATCHED_MSK                      0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_MODE_POS                            1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_MODE_MSK                            0x06u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_POS                              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_MSK                              0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* PWR_PIN_CTRL */
#define PMIC_RAA27108X_PWR_PIN_CTRL                                            0X041u
#define PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_LATCHED_POS                      7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_LATCHED_MSK                      0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_MODE_POS                            5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_MODE_MSK                            0x60u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_POS                              4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_MSK                              0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_LATCHED_POS                    3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_LATCHED_MSK                    0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_MODE_POS                          1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_MODE_MSK                          0x06u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_POS                            0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_MSK                            0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* INTB_PIN_CTRL */
#define PMIC_RAA27108X_INTB_PIN_CTRL                                           0X042u
#define PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_DATA_POS                        3u
#define PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_DATA_MSK                        0x08u
#define PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_EN_POS                          2u
#define PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_EN_MSK                          0x04u
#define PMIC_RAA27108X_INTB_PIN_CTRL_INTB_SENSED_POS                           0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_PIN_CTRL_INTB_SENSED_MSK                           0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* VMONOUT_PIN_CTRL */
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL                                        0X043u
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_LATCHED_POS                 3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_LATCHED_MSK                 0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_MODE_POS                       1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_MODE_MSK                       0x06u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_POS                         0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_MSK                         0x01u

/* ERRB_PIN_CTRL */
#define PMIC_RAA27108X_ERRB_PIN_CTRL                                           0X044u
#define PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_LATCHED_POS                       3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_LATCHED_MSK                       0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_MODE_POS                             1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_MODE_MSK                             0x06u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_POS                               0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_MSK                               0x01u

/* RSTB_PIN_CTRL */
#define PMIC_RAA27108X_RSTB_PIN_CTRL                                           0X045u
#define PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_DATA_POS                        3u
#define PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_DATA_MSK                        0x08u
#define PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_EN_POS                          2u
#define PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_EN_MSK                          0x04u
#define PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_SENSED_POS                           0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_SENSED_MSK                           0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* SSPB_PIN_CTRL */
#define PMIC_RAA27108X_SSPB_PIN_CTRL                                           0X046u
#define PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_DATA_POS                        3u
#define PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_DATA_MSK                        0x08u
#define PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_EN_POS                          2u
#define PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_EN_MSK                          0x04u
#define PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_SENSED_POS                           0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_SENSED_MSK                           0x01u

/* WDENB_PIN_CTRL */
#define PMIC_RAA27108X_WDENB_PIN_CTRL                                          0X047u
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_DATA_POS                           7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_DATA_MSK                           0x80u
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_SEL_POS                            5u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_SEL_MSK                            0x20u
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_OD_POS                             4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_OD_MSK                             0x10u
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_LATCHED_POS                     3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_LATCHED_MSK                     0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_MODE_POS                           1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_MODE_MSK                           0x06u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_POS                             0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_MSK                             0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* PWR_MODE_CTRL */
#define PMIC_RAA27108X_PWR_MODE_CTRL                                           0X048u
#define PMIC_RAA27108X_PWR_MODE_CTRL_WAKE2_CTRL_POS                            4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_MODE_CTRL_WAKE2_CTRL_MSK                            0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_POS                              0u
#define PMIC_RAA27108X_PWR_MODE_CTRL_PMIC_OFF_MSK                              0x01u

/* EOT_CTRL1 */
#define PMIC_RAA27108X_EOT_CTRL1                                               0X060u
#define PMIC_RAA27108X_EOT_CTRL1_CD_SPEEDUP_POS                                7u
#define PMIC_RAA27108X_EOT_CTRL1_CD_SPEEDUP_MSK                                0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_CD_STOP_POS                                   6u
#define PMIC_RAA27108X_EOT_CTRL1_CD_STOP_MSK                                   0x40u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_CD_SET_POS                                    5u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_CD_SET_MSK                                    0x20u
#define PMIC_RAA27108X_EOT_CTRL1_CD_ENABLE_POS                                 4u
#define PMIC_RAA27108X_EOT_CTRL1_CD_ENABLE_MSK                                 0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_EOT_SPEEDUP_POS                               3u
#define PMIC_RAA27108X_EOT_CTRL1_EOT_SPEEDUP_MSK                               0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_EOT_STOP_POS                                  2u
#define PMIC_RAA27108X_EOT_CTRL1_EOT_STOP_MSK                                  0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_EOT_RST_POS                                   1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL1_EOT_RST_MSK                                   0x02u
#define PMIC_RAA27108X_EOT_CTRL1_EOT_ENABLE_POS                                0u
#define PMIC_RAA27108X_EOT_CTRL1_EOT_ENABLE_MSK                                0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_CTRL2 */
#define PMIC_RAA27108X_EOT_CTRL2                                               0X061u
#define PMIC_RAA27108X_EOT_CTRL2_CD_RUNNING_POS                                7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL2_CD_RUNNING_MSK                                0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL2_CD_ALARM_EN_POS                               4u
#define PMIC_RAA27108X_EOT_CTRL2_CD_ALARM_EN_MSK                               0x10u
#define PMIC_RAA27108X_EOT_CTRL2_EOT_RUNNING_POS                               3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL2_EOT_RUNNING_MSK                               0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CTRL2_OVF_ALARM_EN_POS                              2u
#define PMIC_RAA27108X_EOT_CTRL2_OVF_ALARM_EN_MSK                              0x04u
#define PMIC_RAA27108X_EOT_CTRL2_PD_ALARM_EN_POS                               1u
#define PMIC_RAA27108X_EOT_CTRL2_PD_ALARM_EN_MSK                               0x02u
#define PMIC_RAA27108X_EOT_CTRL2_WU_ALARM_EN_POS                               0u
#define PMIC_RAA27108X_EOT_CTRL2_WU_ALARM_EN_MSK                               0x01u

/* EOT_CTRL3 */
#define PMIC_RAA27108X_EOT_CTRL3                                               0X062u
#define PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_POS                               4u
#define PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_MSK                               0x30u
#define PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_POS                               2u
#define PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_MSK                               0x0Cu
#define PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_POS                               0u
#define PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_MSK                               0x03u

/* EOT_PD0 */
#define PMIC_RAA27108X_EOT_PD0                                                 0X063u
#define PMIC_RAA27108X_EOT_PD0_EOT_PD0_POS                                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_PD0_EOT_PD0_MSK                                     0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_PD1 */
#define PMIC_RAA27108X_EOT_PD1                                                 0X064u
#define PMIC_RAA27108X_EOT_PD1_EOT_PD1_POS                                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_PD1_EOT_PD1_MSK                                     0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WU0 */
#define PMIC_RAA27108X_EOT_WU0                                                 0X065u
#define PMIC_RAA27108X_EOT_WU0_EOT_WU0_POS                                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WU0_EOT_WU0_MSK                                     0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WU1 */
#define PMIC_RAA27108X_EOT_WU1                                                 0X066u
#define PMIC_RAA27108X_EOT_WU1_EOT_WU1_POS                                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WU1_EOT_WU1_MSK                                     0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WU2 */
#define PMIC_RAA27108X_EOT_WU2                                                 0X067u
#define PMIC_RAA27108X_EOT_WU2_EOT_WU2_POS                                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WU2_EOT_WU2_MSK                                     0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_TMR0 */
#define PMIC_RAA27108X_EOT_TMR0                                                0X068u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_TMR0_EOT_TMR0_POS                                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_TMR0_EOT_TMR0_MSK                                   0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_TMR1 */
#define PMIC_RAA27108X_EOT_TMR1                                                0X069u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_TMR1_EOT_TMR1_POS                                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_TMR1_EOT_TMR1_MSK                                   0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_TMR2 */
#define PMIC_RAA27108X_EOT_TMR2                                                0X06Au /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_TMR2_EOT_TMR2_POS                                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_TMR2_EOT_TMR2_MSK                                   0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_CD */
#define PMIC_RAA27108X_EOT_CD                                                  0X06Bu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CD_EOT_CD_POS                                       0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_CD_EOT_CD_MSK                                       0x3Fu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_PDDB0 */
#define PMIC_RAA27108X_EOT_PDDB0                                               0X06Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_PDDB0_EOT_PDDB0_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_PDDB0_EOT_PDDB0_MSK                                 0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WUDB0 */
#define PMIC_RAA27108X_EOT_WUDB0                                               0X06Du /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WUDB0_EOT_WUDB0_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WUDB0_EOT_WUDB0_MSK                                 0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WUDB1 */
#define PMIC_RAA27108X_EOT_WUDB1                                               0X06Eu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WUDB1_EOT_WUDB1_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_EOT_WUDB1_EOT_WUDB1_MSK                                 0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_CTRL1 */
#define PMIC_RAA27108X_WDT_CTRL1                                               0X080u
#define PMIC_RAA27108X_WDT_CTRL1_WDT_RUNNING_POS                               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CTRL1_WDT_RUNNING_MSK                               0x10u
#define PMIC_RAA27108X_WDT_CTRL1_WDT_START_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CTRL1_WDT_START_MSK                                 0x01u

/* WDT_CTRL2 */
#define PMIC_RAA27108X_WDT_CTRL2                                               0X081u
#define PMIC_RAA27108X_WDT_CTRL2_WDT_STOP_POS                                  0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CTRL2_WDT_STOP_MSK                                  0x01u

/* OPT_WDT_CONFIG1 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1                                         0X082u
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_POS                    7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_MSK                    0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_POS                 4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_MSK                 0x70u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_POS                        2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_MSK                        0x0Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_POS                  1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_MSK                  0x02u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_WDENB_CTRL_POS                  0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_WDENB_CTRL_MSK                  0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_CONFIG2 */
#define PMIC_RAA27108X_WDT_CONFIG2                                             0X083u
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_EDGE_POS                       5u
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_EDGE_MSK                       0x60u
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_CTRL_POS                       4u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_PIN_KICK_CTRL_MSK                       0x10u
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_TOACC_FAULT_RESP_POS                    2u
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_TOACC_FAULT_RESP_MSK                    0x0Cu
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_ACC_FAULT_RESP_POS                      0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CONFIG2_WDT_ACC_FAULT_RESP_MSK                      0x03u

/* WDT_CONFIG3 */
#define PMIC_RAA27108X_WDT_CONFIG3                                             0X084u
#define PMIC_RAA27108X_WDT_CONFIG3_WDT_DIS_LFSR_POS                            4u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CONFIG3_WDT_DIS_LFSR_MSK                            0x10u
#define PMIC_RAA27108X_WDT_CONFIG3_WDT_ANS_IDX_POS                             2u
#define PMIC_RAA27108X_WDT_CONFIG3_WDT_ANS_IDX_MSK                             0x0Cu
#define PMIC_RAA27108X_WDT_CONFIG3_WDT_MODE_POS                                0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_CONFIG3_WDT_MODE_MSK                                0x03u

/* WDT_SST */
#define PMIC_RAA27108X_WDT_SST                                                 0X085u
#define PMIC_RAA27108X_WDT_SST_SST_RUNNING_POS                                 4u
#define PMIC_RAA27108X_WDT_SST_SST_RUNNING_MSK                                 0x10u
#define PMIC_RAA27108X_WDT_SST_EXIT_SST_POS                                    0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_SST_EXIT_SST_MSK                                    0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_KICK_REG */
#define PMIC_RAA27108X_WDT_KICK_REG                                            0X086u
#define PMIC_RAA27108X_WDT_KICK_REG_WDT_KICK_REG_POS                           0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_KICK_REG_WDT_KICK_REG_MSK                           0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_LFSR */
#define PMIC_RAA27108X_WDT_LFSR                                                0X087u
#define PMIC_RAA27108X_WDT_LFSR_WDT_LFSR_POS                                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_LFSR_WDT_LFSR_MSK                                   0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ACC_THRESH */
#define PMIC_RAA27108X_WDT_ACC_THRESH                                          0X088u
#define PMIC_RAA27108X_WDT_ACC_THRESH_WDT_ACC_THRESH_POS                       0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_ACC_THRESH_WDT_ACC_THRESH_MSK                       0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ACC */
#define PMIC_RAA27108X_WDT_ACC                                                 0X089u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_ACC_WDT_ACC_POS                                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_ACC_WDT_ACC_MSK                                     0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ACC_CLEAR */
#define PMIC_RAA27108X_WDT_ACC_CLEAR                                           0X08Au
#define PMIC_RAA27108X_WDT_ACC_CLEAR_WDT_ACC_CLEAR_POS                         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_ACC_CLEAR_WDT_ACC_CLEAR_MSK                         0x01u

/* WDT_TOACC_THRESH */
#define PMIC_RAA27108X_WDT_TOACC_THRESH                                        0X08Bu
#define PMIC_RAA27108X_WDT_TOACC_THRESH_WDT_TOACC_THRESH_POS                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_TOACC_THRESH_WDT_TOACC_THRESH_MSK                   0x07u

/* WDT_TOACC */
#define PMIC_RAA27108X_WDT_TOACC                                               0X08Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_TOACC_WDT_TOACC_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_TOACC_WDT_TOACC_MSK                                 0x07u  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_TOACC_CLEAR */
#define PMIC_RAA27108X_WDT_TOACC_CLEAR                                         0X08Du
#define PMIC_RAA27108X_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_POS                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_MSK                     0x01u

/* WDT_TICK */
#define PMIC_RAA27108X_WDT_TICK                                                0X08Eu
#define PMIC_RAA27108X_WDT_TICK_WDT_ULTICK_POS                                 4u
#define PMIC_RAA27108X_WDT_TICK_WDT_ULTICK_MSK                                 0x70u
#define PMIC_RAA27108X_WDT_TICK_WDT_LLTICK_POS                                 0u
#define PMIC_RAA27108X_WDT_TICK_WDT_LLTICK_MSK                                 0x07u

/* WDT_LLCNT */
#define PMIC_RAA27108X_WDT_LLCNT                                               0X08Fu
#define PMIC_RAA27108X_WDT_LLCNT_WDT_LLCNT_POS                                 0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_LLCNT_WDT_LLCNT_MSK                                 0x7Fu

/* WDT_ULCNT */
#define PMIC_RAA27108X_WDT_ULCNT                                               0X090u
#define PMIC_RAA27108X_WDT_ULCNT_WDT_ULCNT_POS                                 0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_ULCNT_WDT_ULCNT_MSK                                 0x7Fu

/* WDT_TOTICK */
#define PMIC_RAA27108X_WDT_TOTICK                                              0X091u
#define PMIC_RAA27108X_WDT_TOTICK_WDT_TOTICK_POS                               0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_TOTICK_WDT_TOTICK_MSK                               0x07u

/* WDT_TOCNT */
#define PMIC_RAA27108X_WDT_TOCNT                                               0X092u
#define PMIC_RAA27108X_WDT_TOCNT_WDT_TOCNT_POS                                 0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_WDT_TOCNT_WDT_TOCNT_MSK                                 0x7Fu /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_1 */
#define PMIC_RAA27108X_FAULT_STATUS_1                                          0X100u
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_OV_FAULT_RECORD_POS           7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_OV_FAULT_RECORD_MSK           0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_UV_FAULT_RECORD_POS           6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_UV_FAULT_RECORD_MSK           0x40u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_OV_FAULT_RECORD_POS             5u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_OV_FAULT_RECORD_MSK             0x20u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_UV_FAULT_RECORD_POS             4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_UV_FAULT_RECORD_MSK             0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_OV_FAULT_RECORD_POS           3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_OV_FAULT_RECORD_MSK           0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_UV_FAULT_RECORD_POS           2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_UV_FAULT_RECORD_MSK           0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_OV_FAULT_RECORD_POS             1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_OV_FAULT_RECORD_MSK             0x02u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_UV_FAULT_RECORD_POS             0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_UV_FAULT_RECORD_MSK             0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_2 */
#define PMIC_RAA27108X_FAULT_STATUS_2                                          0X101u
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_OV_FAULT_RECORD_POS          7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_OV_FAULT_RECORD_MSK          0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_UV_FAULT_RECORD_POS          6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_UV_FAULT_RECORD_MSK          0x40u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_OV_FAULT_RECORD_POS            5u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_OV_FAULT_RECORD_MSK            0x20u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_UV_FAULT_RECORD_POS            4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_UV_FAULT_RECORD_MSK            0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_OV_FAULT_RECORD_POS          3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_OV_FAULT_RECORD_MSK          0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_UV_FAULT_RECORD_POS          2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_UV_FAULT_RECORD_MSK          0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_OV_FAULT_RECORD_POS            1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_OV_FAULT_RECORD_MSK            0x02u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_UV_FAULT_RECORD_POS            0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_UV_FAULT_RECORD_MSK            0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_3 */
#define PMIC_RAA27108X_FAULT_STATUS_3                                          0X102u
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_OV_FAULT_RECORD_POS          7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_OV_FAULT_RECORD_MSK          0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_UV_FAULT_RECORD_POS          6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_UV_FAULT_RECORD_MSK          0x40u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_OV_FAULT_RECORD_POS            5u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_OV_FAULT_RECORD_MSK            0x20u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_UV_FAULT_RECORD_POS            4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_UV_FAULT_RECORD_MSK            0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_OV_FAULT_RECORD_POS          3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_OV_FAULT_RECORD_MSK          0x08u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_UV_FAULT_RECORD_POS          2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_UV_FAULT_RECORD_MSK          0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_OV_FAULT_RECORD_POS            1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_OV_FAULT_RECORD_MSK            0x02u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_UV_FAULT_RECORD_POS            0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_UV_FAULT_RECORD_MSK            0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_4 */
#define PMIC_RAA27108X_FAULT_STATUS_4                                          0X103u
#define PMIC_RAA27108X_FAULT_STATUS_4_CLK_OVER_FREQ_FAULT_RECORD_POS           7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_CLK_OVER_FREQ_FAULT_RECORD_MSK           0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_CLK_UNDER_FREQ_FAULT_RECORD_POS          6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_CLK_UNDER_FREQ_FAULT_RECORD_MSK          0x40u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_VMONB_FAULT_RECORD_POS                   5u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_VMONB_FAULT_RECORD_MSK                   0x20u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_ERRB_FAULT_RECORD_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_ERRB_FAULT_RECORD_MSK                    0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_POS       3u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_MSK       0x08u
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_POS       2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_MSK       0x04u
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_POS         1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_MSK         0x02u
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_POS         0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_MSK         0x01u

/* FAULT_STATUS_5 */
#define PMIC_RAA27108X_FAULT_STATUS_5                                          0X104u
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_OV_FAULT_RECORD_POS          7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_OV_FAULT_RECORD_MSK          0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_UV_FAULT_RECORD_POS          6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_UV_FAULT_RECORD_MSK          0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_OV_FAULT_RECORD_POS            5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_OV_FAULT_RECORD_MSK            0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_UV_FAULT_RECORD_POS            4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_UV_FAULT_RECORD_MSK            0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_DGND_FAULT_RECORD_POS                    3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_DGND_FAULT_RECORD_MSK                    0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_AGND_FAULT_RECORD_POS                    2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_AGND_FAULT_RECORD_MSK                    0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_VBG_OV_FAULT_RECORD_POS                  1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_VBG_OV_FAULT_RECORD_MSK                  0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_VBG_UV_FAULT_RECORD_POS                  0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_5_VBG_UV_FAULT_RECORD_MSK                  0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_6 */
#define PMIC_RAA27108X_FAULT_STATUS_6                                          0X105u
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_CD_ALRM_RECORD_POS                   7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_CD_ALRM_RECORD_MSK                   0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_OVF_ALRM_RECORD_POS                  6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_OVF_ALRM_RECORD_MSK                  0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_PD_ALRM_RECORD_POS                   5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_PD_ALRM_RECORD_MSK                   0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_WU_ALRM_RECORD_POS                   4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_EOT_WU_ALRM_RECORD_MSK                   0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_DCDC2_OC2_FAULT_RECORD_POS               3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_DCDC2_OC2_FAULT_RECORD_MSK               0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_POS             2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_MSK             0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_CRC_FAULT_RECORD_POS                 1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_CRC_FAULT_RECORD_MSK                 0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_WRITE_FAULT_RECORD_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_6_SPI_WRITE_FAULT_RECORD_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_7 */
#define PMIC_RAA27108X_FAULT_STATUS_7                                          0X106u
#define PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_RECORD_POS                  7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_RECORD_MSK                  0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_REG1_BUCKBOOST_MODE_RECORD_POS           6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_REG1_BUCKBOOST_MODE_RECORD_MSK           0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_VBAT_BELOW_2P5V_FAULT_RECORD_POS         5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_VBAT_BELOW_2P5V_FAULT_RECORD_MSK         0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_DCDC1_OC1_FAULT_RECORD_POS               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_DCDC1_OC1_FAULT_RECORD_MSK               0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_SSPB_PIN_FAULT_RECORD_POS                3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_SSPB_PIN_FAULT_RECORD_MSK                0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_RSTB_PIN_FAULT_RECORD_POS                2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_RSTB_PIN_FAULT_RECORD_MSK                0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_TSD_FUSA_FAULT_RECORD_POS                1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_TSD_FUSA_FAULT_RECORD_MSK                0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_TSD_LDO34_FAULT_RECORD_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_7_TSD_LDO34_FAULT_RECORD_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_8 */
#define PMIC_RAA27108X_FAULT_STATUS_8                                          0X107u
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_SST_FAULT_RECORD_POS                 6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_SST_FAULT_RECORD_MSK                 0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_TOACC_FAULT_RECORD_POS               5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_TOACC_FAULT_RECORD_MSK               0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_TO_FAULT_RECORD_POS                  4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_TO_FAULT_RECORD_MSK                  0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_ACC_FAULT_RECORD_POS                 3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_ACC_FAULT_RECORD_MSK                 0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_ANS_FAULT_RECORD_POS                 2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_ANS_FAULT_RECORD_MSK                 0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_LATE_FAULT_RECORD_POS                1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_LATE_FAULT_RECORD_MSK                0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_EARLY_FAULT_RECORD_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_8_WDT_EARLY_FAULT_RECORD_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_9 */
#define PMIC_RAA27108X_FAULT_STATUS_9                                          0X108u
#define PMIC_RAA27108X_FAULT_STATUS_9_VDDIO_OK_FAULT_RECORD_POS                3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_9_VDDIO_OK_FAULT_RECORD_MSK                0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_POS               2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_MSK               0x04u
#define PMIC_RAA27108X_FAULT_STATUS_9_MANUAL_FAULT_RECORD_POS                  1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_9_MANUAL_FAULT_RECORD_MSK                  0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_9_FUSA_HKOK_FAULT_RECORD_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_STATUS_9_FUSA_HKOK_FAULT_RECORD_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP1 */
#define PMIC_RAA27108X_OPT_FLT_RESP1                                           0X120u
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VBAT_BELOW_2P5V_FLT_RESP_POS          7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VBAT_BELOW_2P5V_FLT_RESP_MSK          0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_REG_CHK_FLT_RESP_POS                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_REG_CHK_FLT_RESP_MSK                  0x60u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_SYSCLK_RESP_POS                       4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_SYSCLK_RESP_MSK                       0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_ERRB_RESP_POS                         2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_ERRB_RESP_MSK                         0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VMONB_RESP_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VMONB_RESP_MSK                        0x03u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VMONOUT_RESP_POS                      0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP1_OPT_VMONOUT_RESP_MSK                      0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP2 */
#define PMIC_RAA27108X_OPT_FLT_RESP2                                           0X121u
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_POS                    6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_MSK                    0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_POS                    4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_MSK                    0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_POS               2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_MSK               0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_POS              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_MSK              0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP3 */
#define PMIC_RAA27108X_OPT_FLT_RESP3                                           0X122u
#define PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_POS               2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_MSK               0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_POS              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_MSK              0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP4 */
#define PMIC_RAA27108X_OPT_FLT_RESP4                                           0X123u
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_POS                6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_MSK                0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_POS               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_MSK               0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_POS                2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_MSK                0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5                                           0X124u
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_POS                6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_MSK                0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_POS               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_MSK               0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_POS                2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_MSK                0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP6 */
#define PMIC_RAA27108X_OPT_FLT_RESP6                                           0X125u
#define PMIC_RAA27108X_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_POS                     4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_MSK                     0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_POS                    2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_MSK                    0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_POS                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_MSK                 0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP7 */
#define PMIC_RAA27108X_OPT_FLT_RESP7                                           0X126u
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_POS               6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_MSK               0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_POS               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_MSK               0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_POS                   2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_MSK                   0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_POS                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_MSK                   0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP8 */
#define PMIC_RAA27108X_OPT_FLT_RESP8                                           0X127u
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_POS                6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_MSK                0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_POS               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_MSK               0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_POS                     2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_MSK                     0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_POS                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_MSK                     0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_SHDN1 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1                                           0X128u
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_POS                     5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_MSK                     0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_POS                     4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_MSK                     0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_POS               1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_MSK               0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_POS              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_MSK              0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_SHDN2 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2                                           0X129u
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_POS                7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_MSK                0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_POS               6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_MSK               0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_POS                5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_MSK                0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_POS               4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_MSK               0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_POS                3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_MSK                0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_POS               2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_MSK               0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_POS                1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_MSK                0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_RESP9 */
#define PMIC_RAA27108X_FAULT_RESP9                                             0X12Au /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_POS                            2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_MSK                            0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_POS                       0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_MSK                       0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK1 */
#define PMIC_RAA27108X_OPT_INTB_MASK1                                          0X140u
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC2_POS              7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC2_MSK              0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD34_POS                  6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD34_MSK                  0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD_POS                    5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD_MSK                    0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_SYS_OSC_POS                4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_SYS_OSC_MSK                0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_SPI_FAULT_POS                   3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_SPI_FAULT_MSK                   0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC1_POS              2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC1_MSK              0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_VBAT_BELOW_2P5V_POS        1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_VBAT_BELOW_2P5V_MSK        0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_REG_FAULT_POS              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_REG_FAULT_MSK              0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK2 */
#define PMIC_RAA27108X_OPT_INTB_MASK2                                          0X141u
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_VDDIO_FAULT_POS            7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_VDDIO_FAULT_MSK            0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_SST_FAULT_POS              6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_SST_FAULT_MSK              0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_REG1_BUCKBOOST_MODE_POS    5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_REG1_BUCKBOOST_MODE_MSK    0x20u  /* PRQA S 0791, 0793, 1534 # Required R-5.4, Required R-1.1, Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_PIN_FAULT_POS              4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_PIN_FAULT_MSK              0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_SEV_POS           3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_SEV_MSK           0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_WARN_POS          2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_WARN_MSK          0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_SEV_POS           1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_SEV_MSK           0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_WARN_POS          0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_WARN_MSK          0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK3 */
#define PMIC_RAA27108X_OPT_INTB_MASK3                                          0X142u
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_SEV_POS          7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_SEV_MSK          0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_WARN_POS         6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_WARN_MSK         0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_SEV_POS          5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_SEV_MSK          0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_WARN_POS         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_WARN_MSK         0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_SEV_POS          3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_SEV_MSK          0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_WARN_POS         2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_WARN_MSK         0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_SEV_POS          1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_SEV_MSK          0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_WARN_POS         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_WARN_MSK         0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK4 */
#define PMIC_RAA27108X_OPT_INTB_MASK4                                          0X143u
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_SEV_POS         7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_SEV_MSK         0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_WARN_POS        6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_WARN_MSK        0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_ERRB_FAULT_POS                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_ERRB_FAULT_MSK                  0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_VMONB_FAULT_POS                 4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_VMONB_FAULT_MSK                 0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_SEV_POS          3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_SEV_MSK          0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_WARN_POS         2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_WARN_MSK         0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_DCDC2_OC_POS               1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_DCDC2_OC_MSK               0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_ARCHMON_FAULT_POS          0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_ARCHMON_FAULT_MSK          0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* INTB_MASK5 */
#define PMIC_RAA27108X_INTB_MASK5                                              0X144u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_CD_ZERO_POS                        7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_CD_ZERO_MSK                        0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_OVF_POS                        6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_OVF_MSK                        0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_PD_POS                         5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_PD_MSK                         0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_WU_POS                         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_WU_MSK                         0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TOACC_FAULT_POS                    3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TOACC_FAULT_MSK                    0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TO_FAULT_POS                       2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TO_FAULT_MSK                       0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_ACC_FAULT_POS                      1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_ACC_FAULT_MSK                      0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_WDT_FAULT_POS                      0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK5_INTB_MASK_WDT_FAULT_MSK                      0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* INTB_MASK6 */
#define PMIC_RAA27108X_INTB_MASK6                                              0X145u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK6_INTB_MASK_MANUAL_FAULT_POS                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_INTB_MASK6_INTB_MASK_MANUAL_FAULT_MSK                   0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK1 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1                                          0X148u
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_REG_FAULT_POS              7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_REG_FAULT_MSK              0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD34_POS                  6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD34_MSK                  0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD_POS                    5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD_MSK                    0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_SYS_OSC_POS                4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_SYS_OSC_MSK                0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_SEV_POS           3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_SEV_MSK           0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_WARN_POS          2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_WARN_MSK          0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_SEV_POS           1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_SEV_MSK           0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_WARN_POS          0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_WARN_MSK          0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK2 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2                                          0X149u
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_SEV_POS          7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_SEV_MSK          0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_WARN_POS         6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_WARN_MSK         0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_SEV_POS          5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_SEV_MSK          0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_WARN_POS         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_WARN_MSK         0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_SEV_POS          3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_SEV_MSK          0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_WARN_POS         2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_WARN_MSK         0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_SEV_POS          1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_SEV_MSK          0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_WARN_POS         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_WARN_MSK         0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK3 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3                                          0X14Au
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_SEV_POS         7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_SEV_MSK         0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_WARN_POS        6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_WARN_MSK        0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_ERRB_FAULT_POS                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_ERRB_FAULT_MSK                  0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_VMONB_FAULT_POS                 4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_VMONB_FAULT_MSK                 0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_SEV_POS          3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_SEV_MSK          0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_WARN_POS         2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_WARN_MSK         0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_DCDC2_OC2_POS              1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_DCDC2_OC2_MSK              0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_ARCHMON_FAULT_POS          0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_ARCHMON_FAULT_MSK          0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* SSPB_MASK4 */
#define PMIC_RAA27108X_SSPB_MASK4                                              0X14Bu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TOACC_FAULT_POS                    3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TOACC_FAULT_MSK                    0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TO_FAULT_POS                       2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TO_FAULT_MSK                       0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_ACC_FAULT_POS                      1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_ACC_FAULT_MSK                      0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_WDT_FAULT_POS                      0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_WDT_FAULT_MSK                      0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* SSPB_CTRL */
#define PMIC_RAA27108X_SSPB_CTRL                                               0X14Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_CTRL_FORCE_SSPB_OFF_POS                            0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SSPB_CTRL_FORCE_SSPB_OFF_MSK                            0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK5                                          0X14Du
#define PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_VDDIO_FAULT_POS            1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_VDDIO_FAULT_MSK            0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_DCDC1_OC2_POS              0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_DCDC1_OC2_MSK              0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_VOUT */
#define PMIC_RAA27108X_OPT_VOUT                                                0X150u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_POS                              5u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_MSK                              0x20u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_POS                              4u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_MSK                              0x10u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_POS                              3u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_MSK                              0x08u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_POS                              2u
#define PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_MSK                              0x04u

/* OPT_FB1_THRESH */
#define PMIC_RAA27108X_OPT_FB1_THRESH                                          0X151u
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FB2_THRESH */
#define PMIC_RAA27108X_OPT_FB2_THRESH                                          0X152u
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO1_THRESH */
#define PMIC_RAA27108X_OPT_LDO1_THRESH                                         0X153u
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO2_THRESH */
#define PMIC_RAA27108X_OPT_LDO2_THRESH                                         0X154u
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO3_THRESH */
#define PMIC_RAA27108X_OPT_LDO3_THRESH                                         0X155u
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO4_THRESH */
#define PMIC_RAA27108X_OPT_LDO4_THRESH                                         0X156u
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_COREMON_THRESH */
#define PMIC_RAA27108X_OPT_COREMON_THRESH                                      0X157u
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_OV_POS              6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_OV_MSK              0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_UV_POS              4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_UV_MSK              0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_OV_POS               2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_OV_MSK               0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_UV_POS               0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_UV_MSK               0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO0_THRESH */
#define PMIC_RAA27108X_OPT_LDO0_THRESH                                         0X158u
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_OV_POS                    6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_OV_MSK                    0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_UV_POS                    4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_UV_MSK                    0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_OV_POS                     2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_OV_MSK                     0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_UV_POS                     0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_UV_MSK                     0x01u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY1 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1                                          0X160u
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_SEV_OVUV_DLY_FILT_POS          6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_SEV_OVUV_DLY_FILT_MSK          0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_WARN_OVUV_DLY_FILT_POS         4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_WARN_OVUV_DLY_FILT_MSK         0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_SEV_OVUV_DLY_FILT_POS          2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_SEV_OVUV_DLY_FILT_MSK          0x0Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_WARN_OVUV_DLY_FILT_POS         0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_WARN_OVUV_DLY_FILT_MSK         0x03u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY2 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2                                          0X161u
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_SEV_OVUV_DLY_FILT_POS           6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_SEV_OVUV_DLY_FILT_MSK           0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_WARN_OVUV_DLY_FILT_POS          4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_WARN_OVUV_DLY_FILT_MSK          0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_SEV_OVUV_DLY_FILT_POS           2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_SEV_OVUV_DLY_FILT_MSK           0x0Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_WARN_OVUV_DLY_FILT_POS          0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_WARN_OVUV_DLY_FILT_MSK          0x03u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY3 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3                                          0X162u
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_SEV_OVUV_DLY_FILT_POS           6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_SEV_OVUV_DLY_FILT_MSK           0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_WARN_OVUV_DLY_FILT_POS          4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_WARN_OVUV_DLY_FILT_MSK          0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_SEV_OVUV_DLY_FILT_POS           2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_SEV_OVUV_DLY_FILT_MSK           0x0Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_WARN_OVUV_DLY_FILT_POS          0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_WARN_OVUV_DLY_FILT_MSK          0x03u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY4 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4                                          0X163u
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_UV_DLY_FILT_POS          6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_UV_DLY_FILT_MSK          0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_UV_DLY_FILT_POS         4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_UV_DLY_FILT_MSK         0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_OV_DLY_FILT_POS          2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_OV_DLY_FILT_MSK          0x0Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_OV_DLY_FILT_POS         0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_OV_DLY_FILT_MSK         0x03u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5                                          0X164u
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_SEV_OVUV_DLY_FILT_POS           6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_SEV_OVUV_DLY_FILT_MSK           0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_WARN_OVUV_DLY_FILT_POS          4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_WARN_OVUV_DLY_FILT_MSK          0x30u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_ARCH_MON_DLY_FILT_POS                2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_ARCH_MON_DLY_FILT_MSK                0x0Cu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_TSD_FUSA_DLY_FILT_POS                0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_TSD_FUSA_DLY_FILT_MSK                0x03u /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_DEV_MODE1 */
#define PMIC_RAA27108X_OPT_DEV_MODE1                                           0X200u
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_PSTBY0_IN_DS_POS                      7u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_PSTBY0_IN_DS_MSK                      0x80u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_POS                        6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK                        0x40u
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_POS                         5u
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_MSK                         0x20u
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_POS                         4u
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_MSK                         0x10u
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_HIZ_POS                           2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_HIZ_MSK                           0x04u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SSPB_INV_POS                          1u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SSPB_INV_MSK                          0x02u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_POS                           0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK                           0x01u

/* OPT_DEV_MODE2 */
#define PMIC_RAA27108X_OPT_DEV_MODE2                                           0X201u
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_WAIT_VTR_POS                          7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_WAIT_VTR_MSK                          0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_INTB_OD_POS                           6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_INTB_OD_MSK                           0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_RSTB_DLY_POS                          4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_RSTB_DLY_MSK                          0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC2_SS_RATE_POS                     2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC2_SS_RATE_MSK                     0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC1_SS_RATE_POS                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC1_SS_RATE_MSK                     0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_DEV_MODE3 */
#define PMIC_RAA27108X_OPT_DEV_MODE3                                           0X202u
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO4_SS_RATE_POS                      6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO4_SS_RATE_MSK                      0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO3_SS_RATE_POS                      4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO3_SS_RATE_MSK                      0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO2_SS_RATE_POS                      2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO2_SS_RATE_MSK                      0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO1_SS_RATE_POS                      0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO1_SS_RATE_MSK                      0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* SEL_DEV_MODE1 */
#define PMIC_RAA27108X_SEL_DEV_MODE1                                           0X203u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_POS                         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_MSK                         0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_POS                         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_MSK                         0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_WAIT_DISCHG1 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG1                                        0X204u
#define PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC2_WAIT_DISCG_POS               2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC2_WAIT_DISCG_MSK               0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC1_WAIT_DISCG_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC1_WAIT_DISCG_MSK               0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_WAIT_DISCHG2 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2                                        0X205u
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO4_WAIT_DISCG_POS                6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO4_WAIT_DISCG_MSK                0xC0u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO3_WAIT_DISCG_POS                4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO3_WAIT_DISCG_MSK                0x30u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO2_WAIT_DISCG_POS                2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO2_WAIT_DISCG_MSK                0x0Cu  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO1_WAIT_DISCG_POS                0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO1_WAIT_DISCG_MSK                0x03u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_PD_CTRL */
#define PMIC_RAA27108X_OPT_PD_CTRL                                             0X206u
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO4_POS                         5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO4_MSK                         0x20u
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO3_POS                         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO3_MSK                         0x10u
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO2_POS                         3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO2_MSK                         0x08u
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO1_POS                         2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO1_MSK                         0x04u
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_POS                        1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_MSK                        0x02u
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_MSK                        0x01u

/* OPT_STATE_CTRL */
#define PMIC_RAA27108X_OPT_STATE_CTRL                                          0X207u
#define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FLT_HIC_CNT_POS                      6u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FLT_HIC_CNT_MSK                      0xC0u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_POS                     4u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK                     0x10u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FAULTED_RELEASE_POS                  2u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FAULTED_RELEASE_MSK                  0x0Cu /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SS */
#define PMIC_RAA27108X_OPT_SS                                                  0X208u
#define PMIC_RAA27108X_OPT_SS_OPT_SPREAD_SPECTRUM_POS                          0u    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_SS_OPT_SPREAD_SPECTRUM_MSK                          0x07u

/* OPT_WDENB_CTRL */
#define PMIC_RAA27108X_OPT_WDENB_CTRL                                          0X209u
#define PMIC_RAA27108X_OPT_WDENB_CTRL_OPT_WDENB_OE_POS                         0u
#define PMIC_RAA27108X_OPT_WDENB_CTRL_OPT_WDENB_OE_MSK                         0x01u

/* COREMON_CTRL */
#define PMIC_RAA27108X_COREMON_CTRL                                            0X20Au
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_OV_EN_POS                      3u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_OV_EN_MSK                      0x08u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_UV_EN_POS                      2u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_UV_EN_MSK                      0x04u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_OV_EN_POS                     1u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_OV_EN_MSK                     0x02u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_UV_EN_POS                     0u
#define PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_UV_EN_MSK                     0x01u

/* OPT_PG_CTRL */
#define PMIC_RAA27108X_OPT_PG_CTRL                                             0X20Bu
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO4_POS                         6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO4_MSK                         0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO3_POS                         5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO3_MSK                         0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO2_POS                         4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO2_MSK                         0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO1_POS                         3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO1_MSK                         0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC2_POS                        2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC2_MSK                        0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC1_POS                        1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC1_MSK                        0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO0_POS                         0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO0_MSK                         0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_AMUX_BUF_OFFSET */
#define PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET                                     0X20Cu
#define PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_POS             0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_MSK             0x3Fu  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_CALIB_OSC32K */
#define PMIC_RAA27108X_OPT_CALIB_OSC32K                                        0X20Du
#define PMIC_RAA27108X_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_POS                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_MSK                   0x07u  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_VDDIO */
#define PMIC_RAA27108X_OPT_VDDIO                                               0X20Eu
#define PMIC_RAA27108X_OPT_VDDIO_OPT_VDDIO_SEL_POS                             0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_OPT_VDDIO_OPT_VDDIO_SEL_MSK                             0x3Fu  /* PRQA S 1534 # Advisory R-2.5 */

/* DATA_STORE */
#define PMIC_RAA27108X_DATA_STORE                                              0X20Fu /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DATA_STORE_DATA_BYTE_POS                                0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_DATA_STORE_DATA_BYTE_MSK                                0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* HOST_MSGCNT */
#define PMIC_RAA27108X_HOST_MSGCNT                                             0X210u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_HOST_MSGCNT_MSG_CNT_POS                                 0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_HOST_MSGCNT_MSG_CNT_MSK                                 0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* SECURE_KEY */
#define PMIC_RAA27108X_SECURE_KEY                                              0X211u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SECURE_KEY_KEY_POS                                      0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SECURE_KEY_KEY_MSK                                      0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_1 */
#define PMIC_RAA27108X_BIST_DIAG_1                                             0X220u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_UV_POS                    7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_UV_MSK                    0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_OV_POS                    6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_OV_MSK                    0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_UV_POS                   5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_UV_MSK                   0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_OV_POS                   4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_OV_MSK                   0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_UV_POS                    3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_UV_MSK                    0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_OV_POS                    2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_OV_MSK                    0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_UV_POS                   1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_UV_MSK                   0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_OV_POS                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_OV_MSK                   0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_2 */
#define PMIC_RAA27108X_BIST_DIAG_2                                             0X221u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_UV_POS                   7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_UV_MSK                   0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_OV_POS                   6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_OV_MSK                   0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_UV_POS                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_UV_MSK                  0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_OV_POS                  4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_OV_MSK                  0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_UV_POS                   3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_UV_MSK                   0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_OV_POS                   2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_OV_MSK                   0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_UV_POS                  1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_UV_MSK                  0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_OV_POS                  0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_OV_MSK                  0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_3 */
#define PMIC_RAA27108X_BIST_DIAG_3                                             0X222u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_UV_POS                   7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_UV_MSK                   0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_OV_POS                   6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_OV_MSK                   0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_UV_POS                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_UV_MSK                  0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_OV_POS                  4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_OV_MSK                  0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_UV_POS                   3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_UV_MSK                   0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_OV_POS                   2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_OV_MSK                   0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_UV_POS                  1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_UV_MSK                  0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_OV_POS                  0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_OV_MSK                  0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_4 */
#define PMIC_RAA27108X_BIST_DIAG_4                                             0X223u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_UV_POS                   7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_UV_MSK                   0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_OV_POS                   6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_OV_MSK                   0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_UV_POS                  5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_UV_MSK                  0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_OV_POS                  4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_OV_MSK                  0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_UV_POS                3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_UV_MSK                0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_OV_POS                2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_OV_MSK                0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_UV_POS               1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_UV_MSK               0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_OV_POS               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_OV_MSK               0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_5 */
#define PMIC_RAA27108X_BIST_DIAG_5                                             0X224u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_FUSA_POS                      7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_FUSA_MSK                      0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_REG_POS                       6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_REG_MSK                       0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_UNF_POS                   5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_UNF_MSK                   0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_OVF_POS                   4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_OVF_MSK                   0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_UV_POS                        3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_UV_MSK                        0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_OV_POS                        2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_OV_MSK                        0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_DGND_POS                          1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_DGND_MSK                          0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_AGND_POS                          0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_AGND_MSK                          0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_6 */
#define PMIC_RAA27108X_BIST_DIAG_6                                             0X225u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_AZ_POS                            5u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_AZ_MSK                            0x20u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSA_HKOK_POS                     4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSA_HKOK_MSK                     0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSE_INIT_POS                     3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSE_INIT_MSK                     0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_SSPB_POS                          2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_SSPB_MSK                          0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_RSTB_POS                          1u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_RSTB_MSK                          0x02u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_TSD_LDO34_POS                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_TSD_LDO34_MSK                     0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_7 */
#define PMIC_RAA27108X_BIST_DIAG_7                                             0X226u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_POS                            7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_MSK                            0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_POS                              6u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_MSK                              0x40u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_POS                      4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_MSK                      0x10u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_POS                            3u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_MSK                            0x08u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_POS                              2u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_MSK                              0x04u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_CLEAR_ABIST_STATUS_POS                      0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_BIST_DIAG_7_CLEAR_ABIST_STATUS_MSK                      0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* SLOT_MON_DCDC */
#define PMIC_RAA27108X_SLOT_MON_DCDC                                           0X230u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC2_SLOT_POS                        4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC2_SLOT_MSK                        0x70u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC1_SLOT_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC1_SLOT_MSK                        0x07u  /* PRQA S 1534 # Advisory R-2.5 */

/* SLOT_MON_LDO12 */
#define PMIC_RAA27108X_SLOT_MON_LDO12                                          0X231u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO2_SLOT_POS                        4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO2_SLOT_MSK                        0x70u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO1_SLOT_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO1_SLOT_MSK                        0x07u  /* PRQA S 1534 # Advisory R-2.5 */

/* SLOT_MON_LDO34 */
#define PMIC_RAA27108X_SLOT_MON_LDO34                                          0X232u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO4_SLOT_POS                        4u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO4_SLOT_MSK                        0x70u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO3_SLOT_POS                        0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO3_SLOT_MSK                        0x07u  /* PRQA S 1534 # Advisory R-2.5 */

/* MON_SLOT1_TIME */
#define PMIC_RAA27108X_MON_SLOT1_TIME                                          0X233u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_SLOT1_TIME_MON_SLOT1_TIME_POS                       0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_SLOT1_TIME_MON_SLOT1_TIME_MSK                       0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* MON_SLOT2_TIME */
#define PMIC_RAA27108X_MON_SLOT2_TIME                                          0X234u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_SLOT2_TIME_MON_SLOT2_TIME_POS                       0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_SLOT2_TIME_MON_SLOT2_TIME_MSK                       0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* MON_SLOT3_TIME */
#define PMIC_RAA27108X_MON_SLOT3_TIME                                          0X235u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_SLOT3_TIME_MON_SLOT3_TIME_POS                       0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_SLOT3_TIME_MON_SLOT3_TIME_MSK                       0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* MON_TEST */
#define PMIC_RAA27108X_MON_TEST                                                0X240u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_TEST_PARITY_REGS_FORCE_FAIL_POS                     0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_MON_TEST_PARITY_REGS_FORCE_FAIL_MSK                     0x01u  /* PRQA S 1534 # Advisory R-2.5 */

/* SOFT_RESET */
#define PMIC_RAA27108X_SOFT_RESET                                              0X280u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SOFT_RESET_SOFT_RESET_POS                               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_SOFT_RESET_SOFT_RESET_MSK                               0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* HARD_RESET */
#define PMIC_RAA27108X_HARD_RESET                                              0X281u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_HARD_RESET_HARD_RESET_POS                               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_HARD_RESET_HARD_RESET_MSK                               0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* PMIC_RESET */
#define PMIC_RAA27108X_PMIC_RESET                                              0X282u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PMIC_RESET_PMIC_RESET_POS                               0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_PMIC_RESET_PMIC_RESET_MSK                               0xFFu  /* PRQA S 1534 # Advisory R-2.5 */

/* RSTB_CNT */
#define PMIC_RAA27108X_RSTB_CNT                                                0X283u /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_CLR_POS                               7u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_CLR_MSK                               0x80u  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_POS                                   0u     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_MSK                                   0x7Fu  /* PRQA S 1534 # Advisory R-2.5 */

#endif                                                                                /* PMIC_RAA27108X_REG_MAP_H */
